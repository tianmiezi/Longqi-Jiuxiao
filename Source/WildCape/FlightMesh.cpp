#include "FlightMesh.h"
#include "PrimitiveSceneProxy.h"
#include "PrimitiveViewRelevance.h"
#include "PrimitiveUniformShaderParametersBuilder.h"
#include "PrimitiveDrawingUtils.h"
#include "DynamicMeshBuilder.h"
#include "Materials/Material.h"
#include "Materials/MaterialRenderProxy.h"
#include "SceneView.h"
#include "StaticMeshResources.h"
#include "RenderingThread.h"
#include "Containers/Queue.h"

// The proxy and component share a surface. Even a waterline transition that
// replaces the proxy does not re-pack or re-upload the mesh.
struct FFlightGeometry {
 FStaticMeshVertexBuffers Buffers;
 FDynamicMeshIndexBuffer32 Index;
 TUniquePtr<FLocalVertexFactory> Factory;
 // One producer (render thread), one consumer (game thread). Never wait for a frame in flight.
 TQueue<FFlightPose,EQueueMode::Spsc> Recycled;
 FBox Box{ForceInit};
 uint32 Vertices=0,Triangles=0;
 TAtomic<bool> Draw{true};
 void Upload(FRHICommandListBase& cmd){
    if(Factory)return;
    auto& pos=Buffers.PositionVertexBuffer;
    auto& shape=Buffers.StaticMeshVertexBuffer;
    auto& color=Buffers.ColorVertexBuffer;
    pos.InitResource(cmd);shape.InitResource(cmd);color.InitResource(cmd);Index.InitResource(cmd);
    Factory=MakeUnique<FLocalVertexFactory>(GMaxRHIFeatureLevel,"WildCape");
    FLocalVertexFactory::FDataType data;
    pos.BindPositionVertexBuffer(Factory.Get(),data);
    shape.BindTangentVertexBuffer(Factory.Get(),data);
    shape.BindPackedTexCoordVertexBuffer(Factory.Get(),data);
    shape.BindLightMapVertexBuffer(Factory.Get(),data,0);
    color.BindColorVertexBuffer(Factory.Get(),data);
    Factory->SetData(cmd,data);
    Factory->InitResource(cmd);
 }
 void Animate(FRHICommandListBase& cmd,const FFlightPose& pose){
    check(Factory&&uint32(pose.P.Num())==Vertices&&pose.P.Num()==pose.Basis.Num());
    auto copy=[&](FVertexBuffer& stream,const void* data,uint32 bytes){
       check(stream.VertexBufferRHI->GetSize()>=bytes);
       void* target=cmd.LockBuffer(stream.VertexBufferRHI,0,bytes,RLM_WriteOnly);
       FMemory::Memcpy(target,data,bytes);
       cmd.UnlockBuffer(stream.VertexBufferRHI);
    };
    static_assert(sizeof(FFlightPose::FBasis)==sizeof(TStaticMeshVertexTangentDatum<FPackedNormal>));
    copy(Buffers.PositionVertexBuffer,pose.P.GetData(),Vertices*sizeof(FVector3f));
    copy(Buffers.StaticMeshVertexBuffer.TangentsVertexBuffer,pose.Basis.GetData(),Vertices*sizeof(FFlightPose::FBasis));
    if(!pose.MotionUV.IsEmpty()){
       static_assert(sizeof(FFlightPose::FMotionUV)==12);
       check(uint32(pose.MotionUV.Num())==Vertices);
       auto& attributes=Buffers.StaticMeshVertexBuffer;
       check(attributes.GetNumTexCoords()==3&&!attributes.GetUseFullPrecisionUVs());
       copy(attributes.TexCoordVertexBuffer,pose.MotionUV.GetData(),Vertices*sizeof(FFlightPose::FMotionUV));
    }
 }
 static void Retire(FFlightGeometry* mesh){
    // A cancelled tile has never been uploaded. Live buffers may still be
    // referenced by a draw or by an outstanding render command.
    auto release=[mesh](FRHICommandListImmediate&){
       if(mesh->Factory){
          mesh->Factory->ReleaseResource();
          mesh->Index.ReleaseResource();
          mesh->Buffers.ColorVertexBuffer.ReleaseResource();
          mesh->Buffers.StaticMeshVertexBuffer.ReleaseResource();
          mesh->Buffers.PositionVertexBuffer.ReleaseResource();
       }
       delete mesh;
    };
    ENQUEUE_RENDER_COMMAND(RetireFlightMesh)(MoveTemp(release));
 }
};

FFlightSurface UFlightMeshComponent::Prepare(const TArray<FVector>& p,const TArray<int32>& tri,
 const TArray<FVector>& normals,const UVList& uv,const TArray<FColor>& color,
 const TArray<FProcMeshTangent>& tangent,const UVList* second,const UVList* third,bool preciseUV){
 const int n=p.Num();
 if(!n||tri.IsEmpty())return {};
 check(normals.Num()==n&&tangent.Num()==n&&uv.Num()==n&&tri.Num()%3==0);
 check((!second||second->Num()==n)&&(!third||third->Num()==n));
 FFlightSurface mesh(new FFlightGeometry,&FFlightGeometry::Retire);
 mesh->Vertices=n;mesh->Triangles=tri.Num()/3;
 auto& buf=mesh->Buffers;
 auto& shape=buf.StaticMeshVertexBuffer;
 buf.PositionVertexBuffer.Init(n);
 buf.ColorVertexBuffer.Init(n);
 // Use float UVs only for the static metric skin. Silk retains the
 // packed half2 format copied by the dynamic motion vector stream.
 shape.SetUseFullPrecisionUVs(preciseUV);
 shape.Init(n,third?3:second?2:1);
 check(!shape.GetUseHighPrecisionTangentBasis());
 auto* packed=static_cast<TStaticMeshVertexTangentDatum<FPackedNormal>*>(shape.GetTangentData());
 for(int i=0;i<n;++i){
    mesh->Box+=p[i];
    buf.PositionVertexBuffer.VertexPosition(i)=FVector3f(p[i]);
    packed[i].TangentX=FVector3f(tangent[i].TangentX);
    packed[i].TangentZ=FVector3f(normals[i]);
    packed[i].TangentZ.Vector.W=tangent[i].bFlipTangentY?-127:127;
    shape.SetVertexUV(i,0,FVector2f(uv[i]));
    if(second)shape.SetVertexUV(i,1,FVector2f((*second)[i]));
    if(third)shape.SetVertexUV(i,2,FVector2f((*third)[i]));
    buf.ColorVertexBuffer.VertexColor(i)=color.Num()==n?color[i]:FColor::White;
 }
 mesh->Index.Indices.SetNumUninitialized(tri.Num());
 FMemory::Memcpy(mesh->Index.Indices.GetData(),tri.GetData(),tri.Num()*sizeof(int32));
 return mesh;
}

class FFlightProxy final:public FPrimitiveSceneProxy {
 TArray<FFlightSurface> Surfaces;
 TArray<UMaterialInterface*> Shaders;
 FMaterialRelevance Relevance;
 bool CullClusters=false;
public:
 FFlightProxy(UFlightMeshComponent* component,const TArray<FFlightSurface>& parts)
  :FPrimitiveSceneProxy(component),Surfaces(parts),Relevance(component->GetMaterialRelevance(GetScene().GetShaderPlatform())),CullClusters(component->StaticClusterCulling){
    for(int i=0;i<parts.Num();i++){
       auto* shader=component->GetMaterial(i);
       Shaders.Add(shader?shader:UMaterial::GetDefaultMaterial(MD_Surface));
    }
 }
 SIZE_T GetTypeHash()const override{static uint8 tag;return reinterpret_cast<SIZE_T>(&tag);}
 uint32 GetMemoryFootprint()const override{return sizeof(*this)+FPrimitiveSceneProxy::GetAllocatedSize()+Surfaces.GetAllocatedSize()+Shaders.GetAllocatedSize();}
 bool CanBeOccluded()const override{return !Relevance.bDisableDepthTest;}
 FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view)const override{
    FPrimitiveViewRelevance r;
    r.bDrawRelevance=IsShown(view);
    r.bShadowRelevance=IsShadowCast(view);
    r.bDynamicRelevance=true;
    r.bRenderInMainPass=ShouldRenderInMainPass();
    r.bRenderCustomDepth=ShouldRenderCustomDepth();
    r.bUsesLightingChannels=GetLightingChannelMask()!=GetDefaultLightingChannelMask();
    Relevance.SetPrimitiveViewRelevance(r);
    r.bVelocityRelevance=DrawsVelocity()&&r.bOpaque&&r.bRenderInMainPass;
    return r;
 }
 void GetDynamicMeshElements(const TArray<const FSceneView*>& views,const FSceneViewFamily& family,uint32 mask,FMeshElementCollector& collector)const override{
    for(int v=0;v<views.Num();v++){
       if(!(mask&(1u<<v)))continue;
       auto& uniforms=collector.AllocateOneFrameResource<FDynamicPrimitiveUniformBuffer>();
       FPrimitiveUniformShaderParametersBuilder params;
       BuildUniformShaderParameters(params);
       uniforms.Set(collector.GetRHICommandList(),params);
       for(int s=0;s<Surfaces.Num();++s){
          const auto& part=Surfaces[s];
          if(!part||!part->Factory||!part->Draw.Load())continue;
          if(CullClusters){
             const FBox bounds=part->Box.TransformBy(GetLocalToWorld());
             const FVector ex=bounds.GetExtent()+FVector(18.);
             bool any=false;
             for(const FSceneView* eyeView:views)if(eyeView&&eyeView->ViewFrustum.IntersectBox(bounds.GetCenter(),ex)){any=true;break;}
             if(!any)continue;
          }
          auto& batch=collector.AllocateMesh();
          batch.VertexFactory=part->Factory.Get();
          batch.MaterialRenderProxy=Shaders[s]->GetRenderProxy();
          batch.Type=PT_TriangleList;
          batch.ReverseCulling=IsLocalToWorldDeterminantNegative();
          batch.DepthPriorityGroup=SDPG_World;
          auto& draw=batch.Elements[0];
          draw.IndexBuffer=&part->Index;
          draw.PrimitiveUniformBufferResource=&uniforms.UniformBuffer;
          draw.FirstIndex=0;draw.MinVertexIndex=0;
          draw.MaxVertexIndex=part->Vertices-1;
          draw.NumPrimitives=part->Triangles;
          collector.AddMesh(v,batch);
       }
    }
 }
};
FPrimitiveSceneProxy* UFlightMeshComponent::CreateSceneProxy(){
 return Parts.IsEmpty()?nullptr:new FFlightProxy(this,Parts);
}
FBoxSphereBounds UFlightMeshComponent::CalcBounds(const FTransform& transform)const{
 FBox box(ForceInit);
 for(const auto& b:Boxes)if(b.IsValid)box+=b;
 FBoxSphereBounds bounds=box.IsValid?FBoxSphereBounds(box).TransformBy(transform):FBoxSphereBounds(transform.GetLocation(),FVector::ZeroVector,0.);
 bounds.BoxExtent*=BoundsScale;bounds.SphereRadius*=BoundsScale;
 return bounds;
}
void UFlightMeshComponent::Rebound(){
 UpdateBounds();
 MarkRenderTransformDirty();
}
void UFlightMeshComponent::Publish(int section,FFlightSurface surface){
 check(IsInGameThread()&&section>=0&&section<=Parts.Num());
 if(!surface){
    check(section==0);
    Parts.Reset();Boxes.Reset();
 }else{
    if(section==Parts.Num()){Parts.AddDefaulted();Boxes.Emplace(ForceInit);}
    Parts[section]=surface;Boxes[section]=surface->Box;
    ENQUEUE_RENDER_COMMAND(UploadFlightMesh)([surface](FRHICommandListImmediate& cmd){surface->Upload(cmd);});
 }
 Rebound();
 MarkRenderStateDirty();
}
FFlightPose UFlightMeshComponent::AcquirePose(int section,int count)const{
 check(IsInGameThread()&&Parts.IsValidIndex(section));
 FFlightPose pose;
 Parts[section]->Recycled.Dequeue(pose);
 pose.Box.Init();
 pose.Resize(count);
 return pose;
}
void UFlightMeshComponent::ShowBatch(int section,bool draw){
 if(Parts.IsValidIndex(section)&&Parts[section])Parts[section]->Draw.Store(draw);
}
void UFlightMeshComponent::Deform(int section,FFlightPose&& pose){
 check(IsInGameThread()&&Parts.IsValidIndex(section));
 Boxes[section]=pose.Box;
 Rebound();
 ENQUEUE_RENDER_COMMAND(AnimateFlightMesh)([surface=Parts[section],frame=MoveTemp(pose)](FRHICommandListImmediate& cmd) mutable {
    surface->Animate(cmd,frame);
    surface->Recycled.Enqueue(MoveTemp(frame));
 });
}
