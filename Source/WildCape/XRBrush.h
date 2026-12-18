#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

// Local points are authored in metres. UE stores the geometry in centimetres.
// Vertex colours are unlit linear irradiance, independent of render path.
namespace Jade {
inline FLinearColor Paint(uint32 rgb,double exposure=1.) {
 return FLinearColor::FromSRGBColor(FColor((rgb>>16)&255,(rgb>>8)&255,rgb&255))*float(exposure);
}
inline FVector SafeUnit(FVector d,FVector fallback=FVector::UpVector){
 return d.GetSafeNormal(1.e-10,fallback);
}
inline FLinearColor Blend(FLinearColor a,FLinearColor b,double t){
 return FMath::Lerp(a,b,float(FMath::Clamp(t,0.,1.)));
}
struct FBrush {
 TArray<FVector> P;
 TArray<FColor> C;
 TArray<FVector2D> UV,SwimXY;
 bool Map=false;
 TArray<int32> I;
 int V(FVector p,FLinearColor c){
    C.Add(c.ToFColor(false));
    if(Map)UV.Add(FVector2D::ZeroVector);
    if(!SwimXY.IsEmpty())SwimXY.Add(FVector2D::ZeroVector);
    return P.Add(p*100.);
 }
 void Tri(int a,int b,int c){I.Add(a);I.Add(b);I.Add(c);}
 void Quad(int a,int b,int c,int d){Tri(a,b,c);Tri(a,c,d);}
 void Face(FVector a,FVector b,FVector c,FVector d,FLinearColor color){
    int i=V(a,color);V(b,color);V(c,color);V(d,color);Quad(i,i+1,i+2,i+3);
 }
 void Block(FVector center,FVector half,FLinearColor tint){
    const FVector x(half.X,0,0),y(0,half.Y,0),z(0,0,half.Z);
    FVector a=center-x-y-z,b=center+x-y-z,c=center+x+y-z,d=center-x+y-z,up=2.*z;
    Face(a,b,c,d,tint*.45f);Face(a+up,b+up,c+up,d+up,tint);
    Face(a,b,b+up,a+up,tint*.71f);Face(c,d,d+up,c+up,tint*.83f);
    Face(b,c,c+up,b+up,tint*.59f);Face(d,a,a+up,d+up,tint*.91f);
 }
 void Frustum(FVector a,FVector b,double r,double s,FLinearColor c,int steps=6,double phase=0.){
    const FVector stem=SafeUnit(b-a);
    FVector f,g;stem.FindBestAxisVectors(f,g);
    int off=P.Num();
    for(int i=0;i<steps;++i){
       const double t=phase+2.*UE_DOUBLE_PI*i/steps;
       const FVector w=FMath::Cos(t)*f+FMath::Sin(t)*g;
       const auto lit=c*float(.76+.23*(w|FVector(-.3,.48,.82)));
       V(a+w*r,lit*.83f);V(b+w*s,lit);
    }
    for(int i=0;i<steps;++i){
       int k=off+2*i,n=off+2*((i+1)%steps);
       Quad(k,k+1,n+1,n);
    }
    for(int i=2;i<steps;++i){Tri(off,off+2*i,off+2*i-2);Tri(off+1,off+2*i-1,off+2*i+1);}
 }
 UProceduralMeshComponent* Build(AActor* owner,USceneComponent* parent,UMaterialInterface* mat,int section=0,UProceduralMeshComponent* component=nullptr)const{
    auto* obj=component;
    if(!obj){
       obj=NewObject<UProceduralMeshComponent>(owner);
       obj->SetupAttachment(parent);
       obj->SetCollisionEnabled(ECollisionEnabled::NoCollision);
       obj->SetGenerateOverlapEvents(false);
       obj->SetCanEverAffectNavigation(false);
       obj->SetCastShadow(false);
       obj->bUseAsOccluder=false;
       obj->SetBoundsScale(1.15f);
    }
    obj->SetMaterial(section,mat);
    if(I.Num()>0)obj->CreateMeshSection(section,P,I,{},UV,SwimXY,{},{},C,{},false);
    if(!component)obj->RegisterComponent();
    return obj;
 }
};
}
