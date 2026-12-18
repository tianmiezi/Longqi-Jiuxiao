// Mobile transfer of the tidal winter palace in the same world coordinates
// as the desktop chamber. Its collider grid is independent of visual LOD.
#include "JadeScenery.h"
#include "FlightMesh.h"
#include "Misc/FileHelper.h"
#include "GameFramework/Actor.h"

namespace Pearl32 {
static constexpr double C=.9743700647852352,S=.224951054343865;
static const FVector X(C,S,0.),Y(-S,C,0.),Base(-24200.,13000.,0.);
static FVector Local(FVector p){p-=Base;return FVector(p|X,p|Y,p.Z);}
struct FPoint {
 float X,Y,Z;
 int8 Nx,Ny,Nz,Pad;
 uint8 R,G,B,Class;
 float Phase;
 FFloat16 U,V;
};
static_assert(sizeof(FPoint)==28);
struct FBlock {
 float X,Y,Z,Width,Length,Height,Cos,Sin,Shape;
};
static_assert(sizeof(FBlock)==36);
struct FGrid {
 TArray<FBlock> obstacles;
 TMap<FIntPoint,TArray<int>> cells;
 static int Cell(double x){return FMath::FloorToInt(x/40.);}
 void Index(){
   for(int i=0;i<obstacles.Num();i++){
      const auto& o=obstacles[i];
      const double r=FMath::Sqrt(o.Width*o.Width+o.Length*o.Length)+5.;
      for(int a=Cell(o.X-r);a<=Cell(o.X+r);a++)
         for(int b=Cell(o.Y-r);b<=Cell(o.Y+r);b++)cells.FindOrAdd(FIntPoint(a,b)).Add(i);
   }
 }
 double Push(FVector& pos,double margin)const{
    if(FMath::Abs(pos.X+24300.)>1890.||FMath::Abs(pos.Y-13400.)>1730.)return 0.;
    FVector p=Local(pos);
    const FVector input=p;
    for(int cycle=0;cycle<3;cycle++){
       const auto* candidates=cells.Find(FIntPoint(Cell(p.X),Cell(p.Y)));
       if(!candidates)break;
       bool moved=false;
       for(int i:*candidates){
          const auto& o=obstacles[i];
          double z=p.Z-o.Z,h=o.Height+margin;
          if(FMath::Abs(z)>=h)continue;
          double x=(p.X-o.X)*o.Cos+(p.Y-o.Y)*o.Sin;
          double y=(p.Y-o.Y)*o.Cos-(p.X-o.X)*o.Sin;
          const double a=o.Width+margin,b=o.Length+margin;
          if(FMath::Abs(x)>=a||FMath::Abs(y)>=b)continue;
          double dx=0.,dy=0.,dz=0.;
          if(o.Shape>.5){
             const double d=x*x/(a*a)+y*y/(b*b);
             if(d>=1.)continue;
             const double v=FMath::Sqrt(d);
             if(h-FMath::Abs(z)<FMath::Min(a,b)*(1.-v))dz=(z>=0.?h:-h)-z;
             else if(v>.000001){dx=x/v-x;dy=y/v-y;}
             else dx=a;
          }else{
             const double u=a-FMath::Abs(x),v=b-FMath::Abs(y);
             if(h-FMath::Abs(z)<FMath::Min(u,v))dz=(z>=0.?h:-h)-z;
             else if(u<v)dx=(x>=0.?a:-a)-x;
             else dy=(y>=0.?b:-b)-y;
          }
          p+=FVector(dx*o.Cos-dy*o.Sin,dx*o.Sin+dy*o.Cos,dz);
          moved=true;
       }
       if(!moved)break;
    }
    const FVector delta=p-input;
    pos+=X*delta.X+Y*delta.Y+FVector(0.,0.,delta.Z);
    return delta.Size();
 }
};
struct FTile {
 FFlightSurface Near,Far;
 FBox Box=FBox(ForceInit);
 float Detail=0.f,Distance=0.f;
 bool Moving=false,HasFar=false;
 int32 Tris=0,Coarse=0,Section=0,Group=0,Draw=-1;
 TWeakObjectPtr<UFlightMeshComponent> Part;
};
struct FBatch {
 TSharedPtr<FGrid,ESPMode::ThreadSafe> Space=MakeShared<FGrid,ESPMode::ThreadSafe>();
 TArray<FTile> Tiles;
 int32 Full=0,Low=0;
};
using FPack=TSharedPtr<FBatch,ESPMode::ThreadSafe>;
static FPack Read(){
 TArray<uint8> data;
 if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("XRAtlas/Court32.lqc")))||data.Num()<16)return {};
 const uint8* src=data.GetData();
 const uint8* end=src+data.Num();
 uint32 header[4];FMemory::Memcpy(header,src,16);src+=16;
 if(FMemory::Memcmp(header,"YC32",4)||header[1]<1||header[1]>512||header[2]<1||header[2]>10000||header[3]!=28)return {};
 auto batch=MakeShared<FBatch,ESPMode::ThreadSafe>();
 const int32 bytes=int32(header[2])*sizeof(FBlock);
 if(end-src<bytes)return {};
 batch->Space->obstacles.SetNumUninitialized(int32(header[2]));
 FMemory::Memcpy(batch->Space->obstacles.GetData(),src,bytes);src+=bytes;
 for(const auto& b:batch->Space->obstacles){
    if(!(b.Width>0.f&&b.Length>0.f&&b.Height>0.f&&b.Width<2000.f&&b.Length<2000.f&&b.Height<2000.f&&
       FMath::Abs(b.X)<10000.f&&FMath::Abs(b.Y)<10000.f&&FMath::Abs(b.Z)<10000.f))return {};
 }
 batch->Space->Index();
 TArray<FVector> pt,nor;TArray<FVector2D> uv,cell;
 TArray<FProcMeshTangent> tangent;TArray<FColor> rgb;TArray<int32> tri;
 auto decode=[&](uint32 n,uint32 q)->FFlightSurface {
    if(n<3||n>600000||q<3||q>3000000||q%3||end-src<int64(n)*28+int64(q)*4)return {};
    const FPoint* v=reinterpret_cast<const FPoint*>(src);src+=28*n;
    pt.SetNumUninitialized(n);nor.SetNumUninitialized(n);uv.SetNumUninitialized(n);
    cell.SetNumUninitialized(n);tangent.Reset(n);rgb.SetNumUninitialized(n);
    for(uint32 j=0;j<n;++j){
       const auto& p=v[j];
       pt[j]=FVector(p.X,p.Y,p.Z)*100.;
       if(pt[j].ContainsNaN())return {};
       const FVector normal=FVector(p.Nx,p.Ny,p.Nz).GetSafeNormal(1.e-6,FVector::UpVector);
       nor[j]=normal;
       tangent.Emplace(FVector::CrossProduct(FMath::Abs(normal.Z)>.82?FVector::RightVector:FVector::UpVector,normal).GetSafeNormal(),false);
       uv[j]=FVector2D(p.Class,p.Phase);
       cell[j]=FVector2D(float(p.U),float(p.V));
       rgb[j]=FColor(p.R,p.G,p.B,uint8(p.Pad));
    }
    tri.SetNumUninitialized(q);FMemory::Memcpy(tri.GetData(),src,q*4);src+=q*4;
    for(int32 i:tri)if(uint32(i)>=n)return {};
    return UFlightMeshComponent::Prepare(pt,tri,nor,uv,rgb,tangent,&cell);
 };
 for(uint32 i=0;i<header[1];i++){
    if(end-src<56)return {};
    uint32 h[6];float s[8];
    FMemory::Memcpy(h,src,24);FMemory::Memcpy(s,src+24,32);src+=56;
    auto& t=batch->Tiles.AddDefaulted_GetRef();
    t.Box=FBox(FVector(s[0],s[1],s[2]),FVector(s[3],s[4],s[5]));
    if(t.Box.Min.ContainsNaN()||t.Box.Max.ContainsNaN()||h[0]>1||s[7]<=0.f||s[7]>3200.f)return {};
    t.Detail=s[6];t.Distance=s[7];t.Moving=h[0]==1;t.Group=h[5];
    t.Near=decode(h[1],h[2]);if(!t.Near)return {};
    t.HasFar=h[3]!=0;
    if(t.HasFar){t.Far=decode(h[3],h[4]);if(!t.Far)return {};}
    t.Tris=h[2]/3;t.Coarse=t.HasFar?h[4]/3:t.Tris;
    batch->Full+=t.Tris;batch->Low+=t.Coarse;
 }
 if(src!=end)return {};
 return batch;
}
}
struct FJadeCourt32 {
 TFuture<Pearl32::FPack> Supply;
 Pearl32::FPack Model;
 TArray<TWeakObjectPtr<UFlightMeshComponent>> Chunks;
 int32 Cursor=0;
 bool Failed=false;
 FVector LastEye=FVector(1.e8);
 double Report=-100.;
 int32 LastQuality=-1;
};
void FJadeScenery::ReleaseCourt32(){
 BasinWeight32=0.f;
 if(!Court32)return;
 if(Court32->Supply.IsValid())Court32->Supply.Wait();
 for(auto part:Court32->Chunks)if(part.IsValid())part->DestroyComponent();
 Court32.Reset();
}
void FJadeScenery::UpdateCourt32(Eastern::FCloudDragon& dragon,const FVector& eye,bool enterNow){
 using namespace Pearl32;
 const bool nearCourt=FMath::Abs(eye.X+24300.)<2400.&&FMath::Abs(eye.Y-13400.)<2250.&&eye.Z<370.;
 if(!nearCourt&&!Court32)return;
 const FVector p=Local(eye);
 const double dist=FVector2D(p.X*1.21,(p.Y-416.)*.84).Size();
 if(!nearCourt&&(dist>3170.||eye.Z>890.)){
    for(auto* ink:{Sky,Mist})if(ink)ink->SetVectorParameterValue(TEXT("Basin32"),FLinearColor::Transparent);
    dragon.CourtClear32=nullptr;ReleaseCourt32();
    UE_LOG(LogTemp,Display,TEXT("XR_COURT32 release"));
    return;
 }
 if(!Court32)Court32=MakeShared<FJadeCourt32>();
 auto& a=*Court32;
 if(a.Failed)return;
 if(!a.Model){
    if(!a.Supply.IsValid())a.Supply=Async(EAsyncExecution::ThreadPool,[](){return Pearl32::Read();});
    // A direct location change is already behind UE's loading transition.
    // During ordinary swimming arrivals, never wait on the asset read.
    if(!a.Supply.IsReady()&&!enterNow)return;
    a.Model=a.Supply.Get();
    if(!a.Model){
       a.Failed=true;UE_LOG(LogTemp,Error,TEXT("XR_COURT32 invalid payload"));return;
    }
    auto space=a.Model->Space;
    dragon.CourtClear32=[space](FVector& body,double gap){space->Push(body,gap);};
    UE_LOG(LogTemp,Display,TEXT("XR_COURT32 loaded tiles=%d near=%d far=%d solids=%d direct=%d"),
       a.Model->Tiles.Num(),a.Model->Full,a.Model->Low,space->obstacles.Num(),enterNow);
 }
 auto& tiles=a.Model->Tiles;
 const bool publishing=a.Cursor<tiles.Num();
 if(publishing){
    do {
       auto* part=NewObject<UFlightMeshComponent>(Owner.Get());
       part->SetupAttachment(Anchor);
       part->SetRelativeLocationAndRotation(Base*100.,FRotator(0.,13.,0.));
       part->SetMobility(EComponentMobility::Movable);
       part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
       part->SetCanEverAffectNavigation(false);part->SetCastShadow(false);
       const bool moving=tiles[a.Cursor].Moving;
       part->StaticClusterCulling=!moving;
       part->SetBoundsScale(moving?1.84f:1.02f);
       int32 section=0;
       do {
          auto& tile=tiles[a.Cursor++];
          tile.Part=part;tile.Section=section;
          auto push=[&](FFlightSurface& geo){
             part->SetMaterial(section,moving?Swim32:Stone32);
             part->Publish(section,MoveTemp(geo));part->ShowBatch(section,false);
             ++section;
          };
          push(tile.Near);if(tile.HasFar)push(tile.Far);
       }while(a.Cursor<tiles.Num()&&section<11&&tiles[a.Cursor].Moving==moving);
       part->RegisterComponent();a.Chunks.Add(part);
    }while(enterNow&&a.Cursor<tiles.Num());
 }
 const bool visible=dist<1740.&&eye.Z<9.;
 const float focus=visible?float((1.-FMath::SmoothStep(700.,1070.,dist))*FMath::SmoothStep(17.,107.,-eye.Z)):0.f;
 BasinWeight32=focus;
 const FLinearColor water(focus,0.f,0.f,0.f);
 for(auto* ink:{Sky,Mist,Stone32,Swim32})if(ink)ink->SetVectorParameterValue(TEXT("Basin32"),water);
 if(visible&&Swim32)Swim32->SetVectorParameterValue(TEXT("Diver32"),FLinearColor(dragon.Head.X,dragon.Head.Y,dragon.Head.Z,1.));
 if(!publishing&&a.LastQuality==Grade22&&(eye-a.LastEye).SizeSquared()<2.25)return;
 a.LastEye=eye;a.LastQuality=Grade22;
 // Cost is bounded before the stereo frustum test. Promote the oculus
 // and nearby structures first, then spend spare detail on the nearest
 // surviving coral and fish. Retain a margin to avoid toggling on turns.
 struct FChoice { int32 Index; double Score; };
 TArray<FChoice,TInlineAllocator<96>> upgrade;
 TArray<uint8,TInlineAllocator<96>> requested;
 requested.SetNumZeroed(a.Cursor);
 const int32 allowance=Grade22>=2?488000:Grade22==1?554000:620000;
 int32 active=0,detail=0,budget=0;
 for(int32 i=0;i<a.Cursor&&visible;++i){
    const auto& tile=tiles[i];
    const double m=FMath::Sqrt(tile.Box.ComputeSquaredDistanceToPoint(p));
    if(m>=tile.Distance+(tile.Draw>0?25.:0.))continue;
    requested[i]=tile.HasFar?1:2;
    budget+=tile.Coarse;
    if(!tile.HasFar)continue;
    const bool disc=tile.Group==1;
    const bool ornament=tile.Group>=15;
    const double scale=disc?1.:(ornament?.59:.86)*(Grade22>=2?.69:Grade22==1?.86:1.);
    const double nearRange=tile.Detail*scale+(tile.Draw==2?12.:0.);
    if(m<nearRange){
       const double rank=m/FMath::Max(1.,nearRange)+(ornament?.13:.0)-(tile.Draw==2?.11:0.)-(disc?2.:0.);
       upgrade.Add({i,rank});
    }
 }
 upgrade.Sort([](const FChoice& lhs,const FChoice& rhs){return lhs.Score<rhs.Score;});
 for(const auto& item:upgrade){
    const auto& tile=tiles[item.Index];
    const int32 extra=tile.Tris-tile.Coarse;
    if(budget+extra<=allowance){
       budget+=extra;requested[item.Index]=2;
    }
 }
 for(int32 i=0;i<a.Cursor;++i){
    auto& tile=tiles[i];auto* part=tile.Part.Get();if(!part)continue;
    const int32 draw=requested[i];
    if(draw!=tile.Draw){
       part->ShowBatch(tile.Section,draw==2);
       if(tile.HasFar)part->ShowBatch(tile.Section+1,draw==1);
       tile.Draw=draw;
    }
    if(draw){++active;detail+=draw==2?1:0;}
 }
 if(enterNow||dragon.Clock-a.Report>=4.){
    a.Report=dragon.Clock;
    UE_LOG(LogTemp,Display,TEXT("XR_COURT32 local=%.1f,%.1f,%.1f focus=%.3f tiles=%d detailed=%d submitted=%d"),p.X,p.Y,p.Z,focus,active,detail,budget);
 }
}
