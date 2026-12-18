#pragma once
#include "CoreMinimal.h"
#include "Components/MeshComponent.h"
#include "PackedNormal.h"
#include "ProceduralMeshComponent.h"
#include "FlightMesh.generated.h"

// Keep render resources across visibility, shadow and light channel changes.
// No per-triangle collision. The game queries its terrain and skeletal data.
struct FFlightGeometry;
using FFlightSurface=TSharedPtr<FFlightGeometry,ESPMode::ThreadSafe>;

struct FFlightPose {
 struct FBasis {FPackedNormal X,Z;};
 TArray<FVector3f> P;
 TArray<FBasis> Basis;
 // Only the silk surface opts in. Match three packed half2 UVs in the
 // vertex buffer so static geometry pays no extra per-vertex cost.
 struct FMotionUV {FFloat16 U,V,DX,DY,DZ,Pad;};
 TArray<FMotionUV> MotionUV;
 FORCEINLINE void SetMotion(int i,const FVector2D& uv,const FVector& delta){
    const FVector3f change=delta.SizeSquared()<1000000.?FVector3f(delta):FVector3f::ZeroVector;
    MotionUV[i]={FFloat16(float(uv.X)),FFloat16(float(uv.Y)),
                 FFloat16(change.X),FFloat16(change.Y),FFloat16(change.Z),FFloat16(0.f)};
 }
 FBox Box{ForceInit};
 void Resize(int n){P.SetNumUninitialized(n);Basis.SetNumUninitialized(n);}
 FORCEINLINE void Set(int i,const FVector& pos,const FVector& tangent,const FVector& normal){
    P[i]=FVector3f(pos);
    Basis[i].X=FVector3f(tangent);
    Basis[i].Z=FVector3f(normal);
    Basis[i].Z.Vector.W=127;
 }
};

UCLASS()
class WILDCAPE_API UFlightMeshComponent final : public UMeshComponent {
 GENERATED_BODY()
public:
 using UVList=TArray<FVector2D>;
 // CPU only, safe to prepare on a worker before publishing on the game thread.
 static FFlightSurface Prepare(const TArray<FVector>& p,const TArray<int32>& tri,const TArray<FVector>& normals,
    const UVList& uv,const TArray<FColor>& color,const TArray<FProcMeshTangent>& tangent,
    const UVList* second=nullptr,const UVList* third=nullptr,bool preciseUV=false);
 void Publish(int section,FFlightSurface surface);
 void ShowBatch(int section,bool draw);
 bool StaticClusterCulling=false;
 FFlightPose AcquirePose(int section,int count)const;
 void Deform(int section,FFlightPose&& pose);
 int32 GetNumSections()const{return Parts.Num();}
 int32 GetNumMaterials()const override{return FMath::Max(Parts.Num(),OverrideMaterials.Num());}
 FPrimitiveSceneProxy* CreateSceneProxy() override;
 FBoxSphereBounds CalcBounds(const FTransform& localToWorld)const override;
private:
 TArray<FFlightSurface> Parts;
 TArray<FBox> Boxes;
 void Rebound();
};
