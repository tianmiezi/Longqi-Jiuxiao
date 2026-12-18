#include "Cape.h"
#include "FlightPaths.h"
#include "CapeField.h"
#include "AlpineFlora.h"
#include "CoastalMesh.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace {
using namespace Cape;
using FList=TArray<FTransform>;
constexpr int ShoreFlora=8,Flora=ShoreFlora+AlpineCount-AlpineTrees;
enum EMeadow { GreenAlder=8,AlpineRose,Bilberry,Gentian,Sedge };
// For ground-level leaves the difference between a height sample and the
// triangle under it is visible. Interpolate the actual rendered grid.
// Thousands of stems in a 54 m patch share the same terrain corners.
// Index by integral metre rather than step so mixed 2/4/5 m tiles agree
// across sector boundaries. Only the active patch owns the cache.
struct FRootGrid {
    static constexpr int Side=72;
    int MinX,MinY;
    float Nodes[Side*Side]{};
    FRootGrid(float x,float y):MinX(int(x)-9),MinY(int(y)-9){}
    float Sample(float x,float y){
        int u=int(x)-MinX,v=int(y)-MinY;
        if(uint32(u)>=Side||uint32(v)>=Side)return Height(x,y);
        float& h=Nodes[v*Side+u];
        if(h==0.f)h=Height(x,y);
        return h;
    }
};
float RootBed(float x,float y,float sample,FRootGrid* grid=nullptr){
    int i=FMath::FloorToInt(x/Tile),j=FMath::FloorToInt(y/Tile);
    if(!AlpineTile(i,j)||sample<25)return sample;
    const float step=(i>=2&&i<=4&&j>=-2&&j<=1)?2.f:(i>=2&&i<=5)?4.f:5.f;
    float a=FMath::FloorToFloat(x/step)*step,b=FMath::FloorToFloat(y/step)*step;
    float u=(x-a)/step,v=(y-b)/step;
    auto corner=[grid](float px,float py){return grid?grid->Sample(px,py):Height(px,py);};
    return corner(a,b)*(1-FMath::Max(u,v))+corner(a+step,b+step)*FMath::Min(u,v)
        +FMath::Abs(u-v)*(u>v?corner(a+step,b):corner(a,b+step));
}
constexpr float PatchSide=54.f;

UInstancedStaticMeshComponent* Stand(AExplorer* owner,UStaticMesh* mesh,const FList& list,int reach,bool small=false){
 if(!mesh||list.IsEmpty())return nullptr;
 auto* group=NewObject<UInstancedStaticMeshComponent>(owner);
 group->SetupAttachment(owner->GetRootComponent());group->SetStaticMesh(mesh);
 group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 group->SetCanEverAffectNavigation(false);
 group->SetCullDistances(reach*.83,reach);
 group->SetWorldPositionOffsetDisableDistance(small?4600:6100);
 if(small)group->bAffectDistanceFieldLighting=false;
 if(small&&reach>=50000)group->SetCastShadow(false);
 group->RegisterComponent();group->AddInstances(list,false,false,false);
 return group;
}
// Cull by the local surface instead of elevation above the ocean. A ridge
// can be close even when the camera is more than a kilometre above sea level.
void PopulatePatch(FIntPoint cell,FList* local){
 const float a=cell.X*PatchSide,b=cell.Y*PatchSide;
 if(LQ::Icefield::Has(a+27.,b+27.)&&(Height(a+27.,b+27.)>1891.f||LQ::Habitat(a+27.,b+27.).Z>.164))return;
 FRootGrid ground(a,b);
 FRandomStream rng(int32(GetTypeHash(cell)^0x27ac77fb));
 auto r=[&](float x,float y){return rng.FRandRange(x,y);};
 auto place=[&](int index,float x,float y,float z,float scale,float aspect){
     local[index].Emplace(FRotator(r(-6,6),r(-180,180),r(-7,7)),M(x,y,z),FVector(scale,scale*r(.73,1.2),scale*aspect));
 };
 // Nurse wood, rocky banks, shaded ferns and small sunlit clearings.
 if(LQ::Active()&&a>5970.&&a<7410.&&b>780.&&b<1750.){
    const bool forest=a>6740.&&b>1285.;
    for(int i=0;i<(forest?241:117);i++){
       float x=a+r(0,PatchSide),y=b+r(0,PatchSide);
       float z=Height(x,y),s=z-LQ::Water(x,y);
       if(s<-.58f||Face(x,y,2.).Z<.72)continue;
       const float cluster=T(x,y,18.f)+.6f*T(y+29,x,5.7f);
       const bool bank=s<4.6f;
       if(!bank&&(!forest||cluster<-.31))continue;
       const float gap=FMath::Abs(y-1454.-.085*(x-7000.));
       const int kind=bank?2:cluster>.51&&gap>8.&&r(0,1)<.36?6:r(0,1)<.42?1:0;
       const int group=bank?7:kind==6?1:rng.RandRange(2,5);
       const double scale=bank?r(1.35,2.7):kind==6?r(1.,2.24):r(.82,2.39);
       for(int k=0;k<group;k++){
          const float xx=x+r(-1.72,1.72),yy=y+r(-1.72,1.72);
          float bed=Height(xx,yy),water=LQ::Water(xx,yy);
          if(bed<water-(bank?.58f:0.f))continue;
          place(kind,xx,yy,bed-.071f*scale,scale*r(.69f,1.23f),r(.76,1.28));
       }
    }
 }
 // Root each shoot at its own ground height, even on sloping beaches.
 // Most samples are clustered. The same seed recovers an exact patch on return.
 for(int i=0;i<296;i++){
    float x=a+r(0,PatchSide),y=b+r(0,PatchSide);
    const float z=Height(x,y);
    if(z< -1.45f||z>1010.f||(LQ::Active()&&z<LQ::Water(x,y)))continue;
    if(z>=28&&(LQ::Active()||Outside(x,y)<=0)){
        auto slope=Face(x,y,2.7);
        if(slope.Z<.604)continue;
        auto site=AlpineSite(x,y,z,slope);
        float turf=site.Soil*Ramp(942,655,z+84*site.Wind-51*site.Moist);
        if(slope.Z<.717||(z>483&&slope.Z<.759))continue;
        if(turf<.08f)continue;
        float vigor=T(x+51,y,9.7f)+.54f*T(y-211,x,4.3f);
        float berry=site.Shade+.37f*site.Moist+.6f*vigor;
        int family=-1;
        if(site.Run>.48f&&site.Moist>.61f&&r(0,1)<.143)family=GreenAlder;
        else if(z>215.f&&site.Cover<.47f&&vigor>.224f&&r(0,1)<.31)family=AlpineRose;
        else if(berry>.26f&&r(0,1)<.55)family=Bilberry;
        else if(z>278.f&&site.Moist<.776f&&site.Cover<.59f&&r(0,1)<.24)family=Gentian;
        int batch=rng.RandRange(4,18);
        if(family==GreenAlder)batch=2;
        if(family==AlpineRose)batch=rng.RandRange(2,6);
        if(r(0,1)<turf&&family>=0){
            for(int k=0;k<batch;k++){
                float q=r(0,6.2832),u=r(.12f,family==Gentian?1.23f:2.72f);
                float xx=x+FMath::Cos(q)*u,yy=y+FMath::Sin(q)*u;
                float h=Height(xx,yy);
                float size=r(.64,1.27)*(.78+.32*site.Moist);
                place(family,xx,yy,RootBed(xx,yy,h,&ground)-.037f*size,size,r(.8,1.19));
            }
        }
        continue;
    }
    const float f=T(x+17,y,7.6f)+.51f*T(y,x+213,21.f);
    const float shade=T(x-380,y,137)+.71f*T(y,x+640,52);
    const float moist=T(x+244,y-76,26)+.63f*shade-.34f*Ramp(120,620,z);
    const auto normal=Face(x,y,1.6);
    const bool sand=z<1.75f+.51f*f;
    const bool rubble=sand||normal.Z<.751||z>611+110*f;
    const float vigor=Ramp(-.46f,.32f,f)*Ramp(740,410,z);
    if(rubble)continue;
    if(vigor<.085f&&r(0,1)<.94f)continue;
    int species;
    if(z<3.f||f<-.13f)species=3;
    else if(moist>.23f&&r(0,1)<.47f)species=rng.RandRange(0,1);
    else if(T(y-18,x,11)>.25f&&r(0,1)<.47f)species=(moist>.07f?5:4);
    else species=(moist<-.23f||T(x+41,y,9)>.14f?3:2);
    const int number=rng.RandRange(3,8);
    for(int j=0;j<number;j++){
       float e=r(-3.1416,3.1416),dist=r(.04,2.52);
       float px=x+dist*FMath::Cos(e),py=y+dist*FMath::Sin(e),h=Height(px,py);
       {
          if(h<1.04f)continue;
          float size=r(.52,1.31)*(.52f+.68f*vigor);
          place(species,px,py,h-.036f*size,size,r(.62,1.36));
       }
    }
 }
 // Vary the low edge under groups of mature trees. A separate stream
 // preserves the ferns, sedges and ground detail of the original island.
 if(LQ::Active()&&!LongqiPaths::Baseline){
    const auto centre=LongqiPaths::Sample(a+27.,b+27.);
    if(centre.Line>=0&&centre.Margin()<63.){
       FRandomStream cluster(int32(GetTypeHash(cell)^0xbac903a3u));
       for(int i=0;i<47;i++){
          const double x=a+cluster.FRand()*PatchSide,y=b+cluster.FRand()*PatchSide;
          const auto lane=LongqiPaths::Sample(x,y);
          if(lane.Line<0||lane.Distance<13.||lane.Margin()>28.)continue;
          const double texture=T(x,y,17.)+.46*T(y,x,4.5);
          if(texture<.02+Ramp(0.,-23.,lane.Margin())*.44)continue;
          const float floor=Height(x,y);
          if(floor<3.+LQ::Water(x,y)||floor>2050.f||Face(x,y,2.).Z<.75)continue;
          const int kind=floor>1000.f?AlpineRose:lane.Group==1||lane.Group==2?
              (texture>.45?GreenAlder:Bilberry):texture>.5?GreenAlder:0;
          int count=kind==GreenAlder?2:7;
          for(int k=0;k<count;k++){
             const double px=x+cluster.FRandRange(-3.f,3.f),py=y+cluster.FRandRange(-3.f,3.f);
             const double z=RootBed(px,py,Height(px,py),&ground);
             const double size=cluster.FRandRange(.68,1.66)*(kind==0?1.4:1.);
             local[kind].Emplace(FRotator(0.,cluster.FRand()*360.,0.),M(px,py,z-.065*size),
                                FVector(size,size,size*cluster.FRandRange(.67f,1.35f)));
          }
       }
    }
 }
 // Fine sward in interlocking tussocks and bare ribs. Keep the detailed
 // models local. The same fall-line mask is shared with the tree scatter.
 if(!LQ::Active()&&Outside(a+27,b+27)>56.f)return;
 for(int q=0;q<589;q++){
    float x=a+r(0,PatchSide),y=b+r(0,PatchSide),z=Height(x,y);
    if(z<22||z>(LQ::Active()?2200:1000)||(LQ::Active()&&z<LQ::Water(x,y)))continue;
    const FVector normal=Face(x,y,1.93);
    if(normal.Z<.67||(z>475&&normal.Z<.73))continue;
    const auto site=AlpineSite(x,y,z,normal);
    float texture=T(x,y,7.f)+.64*T(y-53,x,2.7f)+.3f*T(x,y,.81);
    float vigor=Ramp(-.81,.15,texture+.24*site.Moist-.18*site.Shade);
    float live=site.Soil*Ramp(1000,662,z+55*site.Wind)*(.22+.78*vigor);
    if(LQ::Active())live=(.19+.65*vigor)*Ramp(2200,1790,z);
    if(r(0,1)>live)continue;
    int amount=rng.RandRange(7,18);
    for(int k=0;k<amount;k++){
        float theta=r(0,6.2832),radius=r(.028,2.17);
        float px=x+FMath::Cos(theta)*radius,py=y+FMath::Sin(theta)*radius;
        float h=RootBed(px,py,Height(px,py),&ground);
        float size=r(.58,1.38)*(.63+.52*vigor+.18*site.Moist);
        local[Sedge].Emplace(FQuat::FindBetweenNormals(FVector::UpVector,normal)*FQuat(FVector::UpVector,r(0,6.2832)),
            M(px,py,h-.023*size),FVector(size,size*r(.78,1.27),size*r(.56,1.16)));
    }
 }
}
}

void AExplorer::Littoral(){
 using namespace Cape;
 FList all[Flora];
 for(int i=0;i<Flora;i++){
   FString name=i<ShoreFlora?FString::Printf(TEXT("Thicket_%02d"),i):FloraName(i-ShoreFlora+AlpineTrees);
   UStaticMesh* mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/World/%s.%s"),*name,*name));
   if(!mesh)UE_LOG(LogTemp,Error,TEXT("Missing shore mesh %s"),*name);
   ShoreShapes.Add(mesh);
 }
 if(LQ::Active())return;
 FRandomStream rng(274614);
 auto r=[&](float lo,float hi){return rng.FRandRange(lo,hi);};
 Shoal::Mesh foam;
 TArray<FVector2D> drops;
 FRandomStream brine(41827);
 TSet<FIntPoint> impacts;
 int shrub=0;
 // Only the continuous terrain breaks the waves. Find steep wet edges
 // and move each emitter down the local fall line to the waterline.
 for(int i=0;i<108000;i++){
   const bool bay=i<41000;
   float x=bay?r(-298,909):r(-267,5647),y=bay?r(-531,659):r(-3320,3320);
   const double z=Height(x,y);
   if(z<-.61||z>1.08)continue;
   FVector out=Face(x,y,2.2);
   if(out.Z>.988||T(x,y,72)<-.24)continue;
   out.Z=0.;out.Normalize();
   FVector pt(x,y,.033);
   for(int j=0;j<3;j++)pt+=out*FMath::Clamp((Height(pt.X,pt.Y)+.26)*2.7,-1.43,1.43);
   const FIntPoint cell(FMath::FloorToInt(pt.X/5.4),FMath::FloorToInt(pt.Y/5.4));
   if(impacts.Contains(cell)||Height(pt.X,pt.Y)>-.015||Height(pt.X,pt.Y)<-.71)continue;
   if(Height(pt.X-2.8*out.X,pt.Y-2.8*out.Y)<.16)continue;
   impacts.Add(cell);
   FVector paint=out*.5+FVector(.5,.5,.62);
   for(int l=0;l<57;l++){
      int idx=foam.P.Num();
      FVector2D seed(brine.FRand(),brine.FRand());
      for(int k=0;k<4;k++){
         double u=(k&1),v=k>>1;
         foam.Point(pt+FVector(.001*u,.001*v,0),FVector::UpVector,paint,u,v);
         drops.Add(seed);
      }
      foam.Quad(idx,idx+1,idx+3,idx+2);
   }

 }
 rng.Initialize(846914);
 // Broken scrub belts on forest margins and sheltered terraces. Open
 // pockets of flowers interrupt sedges. Avoid dense hedges on every beach.
 for(int i=0;i<114000;i++){
    bool nearBay=i<28700;
    float x=nearBay?r(-287,774):r(-161,5610),y=nearBay?r(-481,512):r(-3140,3090);
    float z=Height(x,y);
    if(z<1.76||z>856)continue;
    if(z>=29.f&&Outside(x,y)<=0){
       auto normal=Face(x,y,3.2);
       if(normal.Z<.63)continue;
       auto site=AlpineSite(x,y,z,normal);
       float v=T(x+72,y,43)+.43*T(x,y,9);
       bool bank=(site.Run>.24&&site.Moist>.56f)||(v>.217&&site.Moist>.62&&site.Cover<.54);
       if(!bank&&!(site.High>.21f&&v>.174f&&site.Cover<.63f))continue;
       if(r(0,1)>site.Soil*Ramp(849,621,z))continue;
       int count=bank?7:11;
       for(int k=0;k<count;k++){
          float xx=x+r(-7,7),yy=y+r(-3.1,3.1),h=Height(xx,yy);
          if(Face(xx,yy,2.).Z<.61)continue;
          float size=r(.67,1.26);
          int id=bank?GreenAlder:AlpineRose;
          all[id].Emplace(FRotator(r(-4,4),r(-180,180),r(-4,4)),M(xx,yy,RootBed(xx,yy,h)-.08),
                       FVector(size,size*r(.78,1.27),size*r(.618,1.15)));
          ++shrub;
       }
       continue;
    }
    float zone=T(x-33,y,74)+.82f*T(x,y,16)+.23f*T(y,x,5);
    float forest=T(x-380,y,137)+.71f*T(y,x+640,52);
    if(zone<-.06f||forest<-.48f||Face(x,y,2.6).Z<.77)continue;
    int n=rng.RandRange(2,7);
    float stature=r(.49,1.52)*(1.-.69f*Ramp(225,641,z));
    int family=forest>.14f?6:7;
    for(int k=0;k<n;k++){
       float a=x+r(-6.,6.),b=y+r(-4.,4.);
       float h=Height(a,b);
       if(h<1.6f)continue;
       int local=r(0,1)<.74f?family:rng.RandRange(0,5);
       float q=stature*r(.64,1.19);
       if(local<6)q*=1.24f;
       all[local].Emplace(FRotator(r(-7,7),r(-36,48),r(-5,5)),M(a,b,h-.09f),FVector(q*r(.79,1.63),q*r(.76,1.5),q*r(.71,1.21)));
       shrub++;
    }
 }
 for(int i=0;i<Flora;i++){
    int reach=i==AlpineRose?13900:i==GreenAlder?41500:i<6?23300:112000;
    Stand(this,ShoreShapes[i],all[i],reach);
 }
 Spindrift=NewObject<UFlightMeshComponent>(this);
 Spindrift->SetupAttachment(RootComponent);Spindrift->SetCanEverAffectNavigation(false);
 Spindrift->SetCollisionEnabled(ECollisionEnabled::NoCollision);Spindrift->SetCastShadow(false);
 Spindrift->RegisterComponent();Spindrift->SetBoundsScale(1.11f);
 Spindrift->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Spindrift.M_Spindrift")));
 Spindrift->Publish(0,UFlightMeshComponent::Prepare(foam.P,foam.I,foam.N,foam.UV,foam.Tint,foam.Tan,&drops));
 UE_LOG(LogTemp,Display,TEXT("BREAKERS sites=%d particles=%d"),impacts.Num(),foam.P.Num()/4);
 UE_LOG(LogTemp,Display,TEXT("LITTORAL bushes_and_perennials=%d"),shrub);
}

// Keep a sparse perennial layer beyond the individual blades. One coarse
// patch spans 3x3 blade patches; stems persist under the close layer so no
// field swaps or grows underneath the camera when a patch changes level.
void AExplorer::MeadowBands(const FVector& eye){
 using namespace Cape;
 constexpr int stride=162;
 const FIntPoint focus(FMath::FloorToInt32(eye.X/stride),FMath::FloorToInt32(eye.Y/stride));
 const bool out=eye.Z>2780.||eye.Z< -7.;
 for(auto it=HerbTiles.CreateIterator();it;++it){
    auto rel=it.Key()-focus;
    if(!out&&FMath::Max(FMath::Abs(rel.X),FMath::Abs(rel.Y))<=6)continue;
    for(auto& item:it.Value())if(auto* c=item.Get())c->DestroyComponent();
    it.RemoveCurrent();
 }
 if(out||eye.Z-Height(eye.X,eye.Y)>945.)return;
 const auto front=Lens->GetForwardVector().GetSafeNormal2D();
 const double drive=Riding&&Spirit?FMath::Min(250.,Spirit->Speed*1.31):45.;
 const FVector aim=eye+front*drive;
 // Order by distance to both the current eye and the point ahead. Budget
 // generation work instead of constructing a whole 1 km disc in one tick.
 int budget=3;
 while(budget-->0){
    int bestX=0,bestY=0;
    double best=1.e10;
    for(int i=-5;i<=5;i++)for(int j=-5;j<=5;j++){
       auto key=focus+FIntPoint(i,j);
       if(HerbTiles.Contains(key))continue;
       const FVector centre((key.X+.5)*stride,(key.Y+.5)*stride,eye.Z);
       if((centre-eye).SizeSquared()>932.*932.)continue;
       double d=FMath::Min((centre-eye).SizeSquared(),(centre-aim).SizeSquared()+4800.);
       if(d<best){best=d;bestX=key.X;bestY=key.Y;}
    }
    if(best>1.e9)return;
    const FIntPoint cell(bestX,bestY);
    auto& refs=HerbTiles.Add(cell);
    const float ax=bestX*stride,ay=bestY*stride;
    FRandomStream rng(int32(GetTypeHash(cell)^0xb194938fu));
    auto r=[&](float a,float b){return rng.FRandRange(a,b);};
    FList beds[Flora];
    // Offset each neighbourhood and let moisture and exposure break the
    // meadow into drifts. Sightlines through the middle stay below the knee.
    for(int i=0;i<26;i++)for(int j=0;j<26;j++){
       float x=ax+(i+r(.01f,.99f))*stride/26.f,y=ay+(j+r(.01f,.99f))*stride/26.f;
       float z=Height(x,y);
       if(z<1.8f||z>2250.f||z<LQ::Water(x,y)+.69)continue;
       if(LQ::Icefield::Has(x,y)&&(z>1910.f||LQ::Habitat(x,y).Z>.183))continue;
       const float grain=T(x,y,35.f)+.66f*T(y,x,11.f)+.26f*T(x+33,y,89.f);
       if(grain<-.34f||r(0,1)>.51f+.52f*grain)continue;
       const FVector normal=Face(x,y,3.);
       if(normal.Z<.74)continue;
       const auto lane=LongqiPaths::Sample(x,y);
       const bool path=lane.Distance<18.;
       const bool warm=z<635.f,rock=z>1170.f;
       const double patch=T(y-140,x,66.)+.38*T(x,y,16.);
       const bool upright=!path&&grain>.02f&&r(0,1)<.33f;
       const int kind=upright?(warm?(patch>.18?GreenAlder:0):rock?AlpineRose:Bilberry):Sedge;
       const int n=upright?(kind==GreenAlder?2:3):3;
       const float size=upright?(kind==0?1.52f:1.16f):1.84f;
       for(int k=0;k<n;k++){
          const float a=x+r(-2.9,2.9),b=y+r(-1.97,1.97);
          const float foot=RootBed(a,b,Height(a,b),nullptr);
          if(foot<LQ::Water(a,b)+.21f)continue;
          const double h=size*r(.64,1.34);
          const auto turn=FQuat(FVector::UpVector,r(0,6.28318));
          const auto rot=FQuat::FindBetweenNormals(FVector::UpVector,normal)*turn;
          beds[kind].Emplace(rot,M(a,b,foot-.034*h),FVector(h*r(1.14,1.92),h*r(1.05,1.53),h));
       }
    }
    int total=0;
    for(int k=0;k<Flora;k++)if(!beds[k].IsEmpty()){
       auto* part=Stand(this,ShoreShapes[k],beds[k],k==Sedge?66200:80300,true);
       if(part){refs.Add(part);total+=beds[k].Num();}
    }
    if(ReachAudit&&total)UE_LOG(LogTemp,Display,TEXT("FIELD_PATCH x=%d y=%d stems=%d coarse=%d"),bestX,bestY,total,beds[Sedge].Num());
 }
}

void AExplorer::GroundCover(){
 if(ShoreShapes.Num()!=Flora)return;
 const FVector eye=Lens->GetComponentLocation()*.01;
 const bool extend=LQ::Active()&&!NearOnly;
 if(extend)MeadowBands(eye);
 const int reach=extend?5:2;
 const FIntPoint center(FMath::FloorToInt(eye.X/PatchSide),FMath::FloorToInt(eye.Y/PatchSide));
 for(auto it=GroundTiles.CreateIterator();it;++it){
   auto diff=it.Key()-center;
   if(FMath::Max(FMath::Abs(diff.X),FMath::Abs(diff.Y))<=reach)continue;
   for(auto& part:it.Value())if(auto* obj=part.Get())obj->DestroyComponent();
   it.RemoveCurrent();
 }
 if(GroundTiles.Num()==(2*reach+1)*(2*reach+1)||eye.Z>(LQ::Active()?2220.:1170.)||eye.Z< -4.)return;
 if(eye.Z>140.&&eye.Z-Height(eye.X,eye.Y)>(extend?369.:188.))return;
 int work=0;
 for(int ring=0;ring<=reach;ring++)for(int i=-ring;i<=ring;i++)for(int j=-ring;j<=ring;j++){
    if(FMath::Max(FMath::Abs(i),FMath::Abs(j))!=ring)continue;
    FIntPoint tile=center+FIntPoint(i,j);
    if(GroundTiles.Contains(tile))continue;
    auto& components=GroundTiles.Add(tile);
    FList local[Flora];
    PopulatePatch(tile,local);
    #include "IsleMeadowFloor.inl"
    int total=0;
    for(int k=0;k<Flora;k++){
       if(local[k].IsEmpty())continue;
       const int range=extend?(k==Gentian?20600:k==Sedge?24900:26500):(k==Gentian?4100:k==Sedge?6500:10300);
       if(auto* obj=Stand(this,ShoreShapes[k],local[k],range,true)){
          components.Add(obj);total+=local[k].Num();
       }
    }
    if(ring==0&&Probe)UE_LOG(LogTemp,Display,TEXT("UNDERSTORY x=%d y=%d plants=%d"),tile.X,tile.Y,total);
    if(++work>=(extend?3:2))return;
 }
}

// Record the first six player-accessible coast views at a fixed simulation
// step. The lead-in allows shadows, visibility and TSR to settle at each cut.
void AExplorer::RecordCoast(){
 if(FParse::Param(FCommandLine::Get(),TEXT("Massif"))){
    // Five slow camera passes. Settle shadows/TSR before each recording.
    constexpr int leadIn=42,run=120,spanFrames=leadIn+run;
    struct FAngle { int Id; FVector Delta; double Yaw,Pitch; };
    static const FAngle passes[]={
        {7,{345.,190.,120.},-2.6,-.18},
        {0,{-214.,-485.,151.},6.96,-2.3},
        {2,{470.,-168.,291.},4.96,-2.2},
        {4,{-25.,-297.,127.},10.1,-2.9},
        {3,{-386.,-426.,212.},10.2,-3.6}};
    int index=(Frame-1)/spanFrames,elapsed=(Frame-1)%spanFrames;
    if(index>=int(UE_ARRAY_COUNT(passes))){
        UE_LOG(LogTemp,Display,TEXT("MASSIF_DONE %d"),index*run);
        FPlatformMisc::RequestExit(false);return;
    }
    const auto& pass=passes[index];
    if(!elapsed)GotoView(pass.Id);
    if(elapsed<leadIn)return;
    Lens->AddWorldOffset(pass.Delta*(100./run));
    Lens->AddWorldRotation(FRotator(pass.Pitch/run,pass.Yaw/run,0.));
    int seq=index*run+elapsed-leadIn;
    FString path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("MassifFilm")/FString::Printf(TEXT("Wall-%04d.png"),seq));
    FScreenshotRequest::RequestScreenshot(path,false,false);
    return;
 }

 constexpr int lead=28,count=90,span=lead+count;
 int shot=(Frame-1)/span;
 int step=(Frame-1)%span;
 if(shot>=6||shot>=Shots.Num()){
    UE_LOG(LogTemp,Display,TEXT("COAST_DONE %d"),shot*count);
    FPlatformMisc::RequestExit(false);return;
 }
 if(step==0)GotoView(shot);
 if(step<lead)return;
 static const FVector drift[]={{16,4,-.72},{13,3,-1.05},{-5,-6.3,-1.73},{2.3,-1.,1.32},{99.,38.,-41.},{0.,3.4,2.6}};
 static const double yaw[]={-3.,-6.,7.,5.,5.,-3.};
 static const double pitch[]={3.,3.,1.4,-2.,2.,-2.};
 Lens->AddWorldOffset(drift[shot]*(100./count));
 Lens->AddWorldRotation(FRotator(pitch[shot]/count,yaw[shot]/count,0.));
 int k=shot*count+step-lead;
 FString name=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("TideFilm")/FString::Printf(TEXT("Tide-%04d.png"),k));
 FScreenshotRequest::RequestScreenshot(name,false,false);
 if(step==span-1)UE_LOG(LogTemp,Display,TEXT("COAST_CUT %d frames=%d"),shot,k+1);
}
