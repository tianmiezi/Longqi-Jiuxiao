// Editor-only conversion of the largest sculpt into the four buffers used by
// the two LODs and their reflections. The original .lqm remains the authority.
#include "JadeScenery.h"
#include "MeshDescriptionBuilder.h"
#include "StaticMeshAttributes.h"
#include "Engine/StaticMesh.h"
#include "AssetCompilingManager.h"

namespace SpaceIce {
static bool Build(const FJadeLandmark& face,const TArray<uint8>& packed,int pass){
 const FString key=face.PlateName(pass);
 const FString packageName=TEXT("/Game/XRFlight/")+key;
 const bool mirror=pass>=2;
 Jade::FBrush source;
 face.Decode(packed,pass&1,mirror,source);
 if(source.P.IsEmpty()||source.I.IsEmpty())return false;
 auto* material=LoadObject<UMaterialInterface>(nullptr,mirror?
    TEXT("/Game/XRFlight/M_LookingGlass.M_LookingGlass"):TEXT("/Game/XRFlight/M_Buttress.M_Buttress"));
 if(!material)return false;
 FMeshDescription desc;
 FStaticMeshAttributes(desc).Register();
 FMeshDescriptionBuilder writer;
 writer.SetMeshDescription(&desc);
 writer.SetNumUVLayers(1);
 const auto group=writer.AppendPolygonGroup(TEXT("Surface"));
 TArray<FVertexInstanceID> ids;
 ids.Reserve(source.P.Num());
 for(int i=0;i<source.P.Num();++i){
    const auto id=writer.AppendInstance(writer.AppendVertex(source.P[i]-face.Centre*100.));
    ids.Add(id);
    // The mobile shader reads orientation from UV.y, not a generated normal.
    writer.SetInstanceTangentSpace(id,FVector::UpVector,FVector::ForwardVector,1.f);
    // StaticMeshBuilder re-encodes colours with ToFColor(true); match the
    // procedural vertex byte (whose channels are already in shader space).
    const FLinearColor c=FLinearColor::FromSRGBColor(source.C[i]);
    writer.SetInstanceColor(id,FVector4f(c.R,c.G,c.B,1.f));
    writer.SetInstanceUV(id,source.UV[i]);
 }
 for(int i=0;i<source.I.Num();i+=3)
    writer.AppendTriangle(ids[source.I[i]],ids[source.I[i+1]],ids[source.I[i+2]],group);
 const bool exists=FPackageName::DoesPackageExist(packageName);
 UPackage* pack=exists?LoadPackage(nullptr,*packageName,LOAD_None):CreatePackage(*packageName);
 if(!pack)return false;
 pack->FullyLoad();
 UStaticMesh* mesh=exists?FindObject<UStaticMesh>(pack,*key):
    NewObject<UStaticMesh>(pack,*key,RF_Public|RF_Standalone);
 if(!mesh)return false;
 if(exists){
    FAssetCompilingManager::Get().FinishAllCompilation();
    mesh->GetStaticMaterials().Reset();
    mesh->SetNumSourceModels(0);
 }
 mesh->GetStaticMaterials().Add(FStaticMaterial(material,TEXT("Surface"),TEXT("Surface")));
 auto& build=mesh->AddSourceModel().BuildSettings;
 build.bRecomputeNormals=false;build.bRecomputeTangents=false;
 build.bGenerateLightmapUVs=false;build.bUseFullPrecisionUVs=true;
 build.bBuildReversedIndexBuffer=false;
 build.DistanceFieldResolutionScale=0.f;
 FMeshNaniteSettings ns;ns.bEnabled=false;mesh->SetNaniteSettings(ns);
 mesh->CreateMeshDescription(0,MoveTemp(desc));
 mesh->CommitMeshDescription(0);
 mesh->Build(true);
 FAssetCompilingManager::Get().FinishAllCompilation();
 const int32 faces=mesh->GetNumTriangles(0);
 const int32 authored=source.I.Num()/3;
 UE_LOG(LogTemp,Display,TEXT("SPACE_ICE_COOK key=%s source=%d built=%d vertices=%d centre=%s"),
    *key,authored,faces,mesh->GetNumVertices(0),*face.Centre.ToString());
 // StaticMeshBuilder may remove zero-area triangles created by the water cut.
 if(faces<=0||faces>authored||faces<authored*.91)return false;
 mesh->MarkPackageDirty();
 if(!exists)FAssetRegistryModule::AssetCreated(mesh);
 FSavePackageArgs args;
 args.TopLevelFlags=RF_Public|RF_Standalone;
 FString file=FPackageName::LongPackageNameToFilename(packageName,FPackageName::GetAssetPackageExtension());
 return UPackage::SavePackage(pack,mesh,*file,args);
}
static bool Run(){
 auto source=MakeUnique<FJadeScenery>();
 source->Atlas=true;
 if(!source->LoadFeatures())return false;
 int count=0;
 for(const auto& face:source->Sectors){
    if(!face.LargeIce())continue;
    for(int i=0;i<4;++i){
       if(!Build(face,source->Packed,i))return false;
       ++count;
    }
 }
 UE_LOG(LogTemp,Display,TEXT("SPACE_ICE_SAVED count=%d"),count);
 return count==4;
}
}
