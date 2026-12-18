#pragma once
#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"
namespace Shoal {
using V=FVector;
const V Up(0,0,1);
struct Mesh {
 TArray<V> P,N;
 TArray<FVector2D> UV;
 TArray<int32> I;
 TArray<FColor> Tint;
 TArray<FProcMeshTangent> Tan;
 int Point(V p,V n,V color,double u=0,double v=0){
    Tint.Add(FLinearColor(color.X,color.Y,color.Z,1).ToFColor(false));
    N.Add(n);UV.Emplace(u,v);
    Tan.Emplace((FMath::Abs(n.Z)>.95?V::RightVector:Up).Cross(n).GetSafeNormal(),false);
    return P.Add(p*100.);
 }
 void Quad(int i,int j,int k,int l){I.Append({i,j,k,i,k,l});}
 void Strip(int i,int stride){Quad(i-stride-1,i-1,i,i-stride);}
 void Build(UProceduralMeshComponent* m,const TCHAR* path,bool shadow=false){
   m->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   m->SetCanEverAffectNavigation(false);
   m->SetCastShadow(shadow);m->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,path));
   m->CreateMeshSection(0,P,I,N,UV,Tint,Tan,false);
 }
 void Ellipse(V center,V size,V shade,int n=8,double type=0,double seed=0,double yaw=0){
   V f(FMath::Cos(yaw),FMath::Sin(yaw),0),r(-f.Y,f.X,0);
   for(int j=0;j<=n/2;j++)for(int i=0;i<=n;i++){
     double a=i*2.*PI/n,b=PI*(double(j)/(n/2)-.5);
     double x=FMath::Cos(b)*FMath::Cos(a),y=FMath::Cos(b)*FMath::Sin(a),z=FMath::Sin(b);
     V normal=(f*(x/size.X)+r*(y/size.Y)+Up*(z/size.Z)).GetSafeNormal();
     double weather=type==0?1.+.11*FMath::Sin(5.*a+3.*b+seed)*FMath::Cos(b)+.077*FMath::Cos(6.*b+seed):1.;
     V pt=center+(f*(x*size.X)+r*(y*size.Y)+Up*(z*size.Z))*weather;
     int k=Point(pt,normal,shade*(.78+.22*z),type,seed);
     if(i&&j)Strip(k,n+1);
   }
 }
};
}
