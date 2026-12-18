#include "FishSchool.h"
#include "Cape.h"
#include "ReefEcology.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"

namespace {
constexpr int SpeciesCount=9;
constexpr int BedSide=Shoal::Width+1;
constexpr int GridSize=16384;
constexpr double GridStep=3.2;
constexpr int SpineSegments=24;
struct FSwimDraw {
 TArray<FTransform> Now,Prev;
 TArray<float> Wave;
};
struct FNeighbor {
 FSwimmer* Animal;
 FPod* Group;
 int Next;
};
FIntVector Bucket(FVector p){
 return FIntVector(FMath::FloorToInt(p.X/GridStep),FMath::FloorToInt(p.Y/GridStep),FMath::FloorToInt(p.Z/GridStep));
}
int Bin(FIntVector c){
 return int(((uint32(c.X)*73856093u)^(uint32(c.Y)*19349663u)^(uint32(c.Z)*83492791u))&(GridSize-1));
}
double BedAt(const FFishPatch& tile,FVector p){
 const double x=FMath::Clamp(p.X-tile.Key.X*Shoal::Width,0.,Shoal::Width-.001);
 const double y=FMath::Clamp(p.Y-tile.Key.Y*Shoal::Width,0.,Shoal::Width-.001);
 const int i=int(x),j=int(y);
 auto* b=tile.Bed.GetData()+i+j*BedSide;
 return FMath::Lerp(FMath::Lerp(double(b[0]),double(b[1]),x-i),FMath::Lerp(double(b[BedSide]),double(b[BedSide+1]),x-i),y-j);
}
constexpr double Ceiling=-2.28;
}

void FFishPatch::Begin(FIntPoint cell,const TArray<FVector>& reef){
 Key=cell;
 Bed.SetNumUninitialized(BedSide*BedSide);
 for(int y=0;y<BedSide;y++)for(int x=0;x<BedSide;x++)
    Bed[x+BedSide*y]=float(reef[(x+y*(Shoal::Garden::Quads+1))*Shoal::Garden::Density].Z*.01);
}

int FFishPatch::Spawn(FVector center,int kind,int count,double length,int seed,double yaw){
 FPod pod;
 pod.Kind=kind;
 pod.Random.Initialize(seed);
 auto range=[&](double low,double high){return pod.Random.FRandRange(low,high);};
 const bool pelagic=kind==3||kind==4;
 const bool bait=count>60;
 pod.Azimuth=yaw<10.?yaw:range(-PI,PI);
 pod.Target=pod.Azimuth;
 pod.Course=Shoal::Horizontal(pod.Azimuth);
 pod.Guide=pod.Home=pod.Mean=center;
 pod.Speed=range(.91,1.14)*(pelagic?1.77:kind==5?1.03:kind==6?.89:.72);
 pod.Decision=range(1.2,3.85);
 pod.Radius=pelagic?18.:kind==6?11.:8.3;
 pod.Spacing=length*(pelagic?1.43:1.78);
 pod.Fish.Reserve(count);
 FVector across=FVector::UpVector^pod.Course;
 // A tapered, bowed school with no regular lattice. Reject overlapping starts.
 const double span=pod.Spacing*FMath::Pow(double(count),.3333)*(bait?2.18:1.38);
 for(int n=0;n<count;n++){
    for(int attempt=0;attempt<12;attempt++){
       double u=range(-1.,1.),v=range(-1.,1.),z=range(-1.,1.);
       if(u*u+v*v+z*z>1.)continue;
       FVector pos=center+span*(pod.Course*u+across*(v*(bait?.399:.68)+.205*FMath::Sin(u*3.6))
                +FVector::UpVector*(z*(bait?.216:.41)+.118*u));
       if(pos.Z>Shoal::Surface(pos)+Ceiling||pos.Z<Shoal::Floor(pos.X,pos.Y)+1.67)continue;
       if(FMath::Abs(Cape::FSeaSpan::Clear(pos,pos.Z-4.,.66)-pos.Z)>.02)continue;
       const double size=length*range(.735,1.193)*(1.+.082*u);
       bool near=false;
       for(const auto& other:pod.Fish){
          FVector d=pos-other.P;
          double minD=.435*(size+other.Size);
          const double axis=pod.Course|d;
          if(d.SizeSquared()-.42*axis*axis<minD*minD){near=true;break;}
       }
       if(near)continue;
       FSwimmer a;
       a.Place=float(u*span);a.Flank=float(v*span*.38);a.Level=float(z*span*.205);
       a.P=pos;a.Size=float(size);a.Nerve=range(.79,1.17);
       a.Personality=range(-PI,PI);a.Beat=range(-PI,PI);
       a.Speed=pod.Speed*range(.87,1.12);
       a.Dir=(pod.Course+across*range(-.144,.144)+FVector::UpVector*range(-.107,.107)).GetSafeNormal();
       pod.Fish.Add(a);
       break;
    }
 }
 const int ready=pod.Fish.Num();
 if(ready)Pods.Add(MoveTemp(pod));
 return ready;
}

struct FFishOcean {
 FFishPatch Tiles[Shoal::Count];
 FSwimDraw Draw[SpeciesCount];
 int Heads[GridSize];
 TArray<FNeighbor> Local;
 FVector Spine[SpineSegments+2];
 int Samples=0;
 double Time=0,LastCost=0;
 bool Visible=false;
 double Bed(FVector p)const{
    auto key=Shoal::Cell(p);
    auto& tile=Tiles[Shoal::Slot(key)];
    if(tile.Key==key)return BedAt(tile,p);
    return -180.; // A background neighbour may still be cooking on a fast cut.
 }
 void Dragon(const Eastern::FCloudDragon& d,bool riding){
    Samples=0;
    if(!riding||d.Joints.Num()<d.Links+1)return;
    const FVector f=FRotator(d.Tilt,d.Yaw,0.).Vector();
    const FVector head=d.Head;
    Spine[Samples++]=head+f*FMath::Clamp(.32*d.Speed,1.2,16.);
    for(int i=0;i<=SpineSegments;i++)Spine[Samples++]=head+d.Joints[d.Links*i/SpineSegments].P;
 }
 void Guide(FPod& pod,double dt){
    pod.Age+=dt;pod.Decision-=dt;
    auto& r=pod.Random;
    if(pod.Decision<=0.){
       const bool scatter=r.FRand()<.19f;
       pod.Decision=r.FRandRange(1.65f,4.75f);
       pod.Target=pod.Azimuth+r.FRandRange(-1.27f,1.27f)*(scatter?1.8:1.);
       pod.Pitch=r.FRandRange(-.29f,.29f);
       pod.Tempo=scatter?1.57:r.FRandRange(.68f,1.22f);
    }
    const auto home=pod.Home-pod.Guide;
    const double d=home.Size2D();
    const double pull=FMath::SmoothStep(.48,1.20,d/pod.Radius);
    double target=pod.Target;
    if(d>.1)target+=FMath::UnwindRadians(FMath::Atan2(home.Y,home.X)-target)*pull;
    pod.Azimuth+=FMath::Clamp(FMath::UnwindRadians(target-pod.Azimuth),-.67*dt,.67*dt);
    FVector aim=Shoal::Horizontal(pod.Azimuth);
    const double ahead=Bed(pod.Guide+aim*4.);
    if(ahead>pod.Guide.Z-2.1){
       pod.Target=pod.Azimuth+(Bed(pod.Guide+FVector(-aim.Y,aim.X,0.)*4.)<ahead?1.6:-1.6);
       pod.Decision=FMath::Max(pod.Decision,.9);
    }
    aim.Z=FMath::Clamp(pod.Pitch+.24*home.Z+.57*FMath::Max(0.,ahead+2.5-pod.Guide.Z),-.54,.54);
    pod.Course=FMath::Lerp(pod.Course,aim.GetSafeNormal(),1.-FMath::Exp(-dt*2.9)).GetSafeNormal();
    const FVector destination=pod.Guide+pod.Course*(pod.Speed*pod.Tempo*dt);
    if(pod.Kind<7||Shoal::Surface(destination)>FMath::Max(Bed(destination)+4.05,pod.Home.Z-1.)){
       pod.Guide=destination;
    }else{
       pod.Target=FMath::Atan2(home.Y,home.X);pod.Decision=.85;
    }
    pod.Guide.Z=FMath::Clamp(pod.Guide.Z,pod.Home.Z-3.3,FMath::Min(Shoal::Surface(pod.Guide)-3.43,pod.Home.Z+3.3));
    pod.Mean=FVector::ZeroVector;
    for(auto& f:pod.Fish)pod.Mean+=f.P;
    pod.Mean/=pod.Fish.Num();
 }
 // Query adjacent buckets in 3D, including across patch boundaries. Read the
 // old state for every fish before advancing any of them.
 void Think(FNeighbor ref,const Eastern::FCloudDragon& dragon){
    auto& a=*ref.Animal;
    auto& pod=*ref.Group;
    const FVector side=FVector::UpVector^a.Dir;
    FVector match=FVector::ZeroVector,gather=match,separate=match;
    double weights=0,alarm=0;
    const FIntVector cell=Bucket(a.P);
    const double range=FMath::Clamp(pod.Spacing*4.7,1.95,GridStep);
    for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int z=-1;z<=1;z++){
       int index=Heads[Bin(cell+FIntVector(x,y,z))];
       for(;index!=INDEX_NONE;index=Local[index].Next){
          const auto& item=Local[index];
          const auto& b=*item.Animal;
          if(&a==&b)continue;
          FVector delta=b.P-a.P;
          const double sq=delta.SizeSquared();
          if(sq>=range*range||sq<.000001)continue;
          const double dist=FMath::Sqrt(sq),front=(delta|a.Dir)/dist;
          // A longer safety envelope along the nose than sideways.
          const double avoid=(a.Size+b.Size)*(.79+.24*FMath::Abs(front));
          if(dist<avoid)separate-=delta*((1.-dist/avoid)/dist);
          if(front<-.72||item.Group->Kind!=pod.Kind)continue;
          double w=(1.-dist/range)*(1.+.34*front);
          if(item.Group!=ref.Group)w*=.28;
          match+=b.Dir*w;gather+=delta*w;weights+=w;
          alarm=FMath::Max(alarm,b.Fear*w*.64);
       }
    }
    if(weights>.001){match/=weights;gather/=weights;}
    // A broad migrating front steers around bends before its trailing end.
    // These are soft lane preferences. Local alignment and avoidance take
    // precedence. No fish is moved directly onto the guide curve.
    const bool run=pod.Fish.Num()>=55;
    const FVector right=FVector::UpVector^pod.Course;
    const double bias=FMath::Clamp(.54+.105*a.Place,.08,1.);
    const double lag=a.Place*.38+pod.Age*.79;
    const double stretch=run?.911+.133*FMath::Sin(.82*pod.Age):.82;
    const FVector offset=pod.Course*(a.Place*stretch+.61*FMath::Sin(.69*Time+a.Personality))
       +right*(a.Flank*(run?.89:.75)+(run?1.53:.492)*FMath::Sin(lag))
       +FVector::UpVector*(a.Level+.42*FMath::Cos(lag*.82+a.Personality*.191));
    const FVector toward=pod.Guide+offset-a.P;
    const double gap=toward.Size();
    FVector urge=pod.Course*(.42+.68*bias)+match*(1.25-.46*bias)+gather*.24
       +separate.GetClampedToMaxSize(1.65)*3.18;
    urge+=toward.GetClampedToMaxSize(9.)*(.37+.24*FMath::SmoothStep(2.,5.2,gap));
    urge+=(pod.Mean-a.P).GetClampedToMaxSize(6.)*.045;
    urge+=side*(.267*FMath::Sin(Time*.97+a.Personality)+.117*FMath::Sin(Time*1.81+a.Personality*4.));
    urge.Z+=.195*FMath::Cos(.71*Time+2.73*a.Personality)+.31*toward.Z;
    // The bow wave and the spine are a moving polyline, not a radial offset.
    double threat=0;
    FVector escape=FVector::ZeroVector;
    for(int k=1;k<Samples;k++){
       const FVector q=Spine[k];
       if((a.P-q).SizeSquared()>(k==1?576.:169.))continue;
       const FVector axis=Spine[k-1]-q;
       const double projection=FMath::Clamp(((a.P-q)|axis)/FMath::Max(.015,axis.SizeSquared()),0.,1.);
       const FVector out=a.P-q-axis*projection;
       const double dist=out.Size();
       const double wake=1.-FMath::SmoothStep(1.8,(k<3?10.4:7.51)*a.Nerve,dist);
       if(wake<=threat)continue;
       threat=wake;
       FVector flank=FVector::UpVector^axis;
       flank.Normalize();
       const double polarity=(out|flank)<0.?-1.:1.;
       escape=out.GetSafeNormal()+flank*(.52*polarity);
       escape.Z+=.57*(a.Personality<0.?-1.:1.);
    }
    a.Alarm=FMath::Max(alarm,threat);
    urge=urge*(1.-.66*threat)+escape*(5.8*threat);
    const FVector scout=a.P+a.Dir*(1.38+a.Speed*.53);
    const double low=FMath::Max(Bed(scout),Bed(a.P))+1.7;
    const double pinch=FMath::SmoothStep(-1.65,.12,low-a.P.Z);
    if(pinch>.001){
       const double better=Bed(scout+side*1.93)<Bed(scout-side*1.93)?1.:-1.;
       urge+=pinch*(FVector::UpVector*3.15+side*(better*2.16)-a.Dir*1.06);
    }
    const double top=Shoal::Surface(a.P);
    if(a.P.Z>top-4.3)urge.Z-=3.76*FMath::SmoothStep(-4.3,Ceiling,a.P.Z-top);
    if(pod.Kind>=7&&Shoal::Surface(scout)<FMath::Max(Bed(scout)+3.73,a.P.Z+1.1))
       urge+=5.3*(pod.Home-scout).GetSafeNormal()-a.Dir*2.6;
    if(a.P.Z< -3.){
       for(const auto& box:dragon.SubseaBanks[Shoal::Slot(Shoal::Cell(scout))]){
          FVector pad=box.GetExtent()+FVector(.78);
          FVector q=(scout-box.GetCenter())/pad;
          if(q.SizeSquared()<1.58)urge+=q.GetSafeNormal()*((1.58-q.SizeSquared())*4.6);
       }
       urge.Z+=FMath::Clamp(Cape::FSeaSpan::Clear(scout,low-1.7,.95)-scout.Z,-4.,4.);
    }
    const double surge=FMath::Max(double(a.Fear),threat);
    const double behind=(toward|pod.Course);
    double drive=1.+FMath::Clamp(.195*behind,-.49,.82)+.28*FMath::SmoothStep(3.,8.,gap);
    a.TargetSpeed=pod.Speed*pod.Tempo*drive*(.97+.054*FMath::Sin(.71*Time+a.Personality))+surge*(3.24+1.22*a.Nerve);
    a.Next=urge.GetSafeNormal(1.e-7,a.Dir);
 }
 void Advance(FNeighbor ref,double dt){
    auto& a=*ref.Animal;
    auto& pod=*ref.Group;
    a.Fear+=float((a.Alarm-a.Fear)*(1.-FMath::Exp(-dt*(a.Alarm>a.Fear?8.6:1.44))));
    const double k=1.-FMath::Exp(-(a.Fear>.21?5.27:2.18)*dt);
    a.Speed=FMath::Lerp(a.Speed,a.TargetSpeed,k);
    const double steer=(2.06+3.31*a.Fear)*a.Nerve;
    const FVector old=a.Dir;
    FVector tangent=a.Next-old*(a.Next|old);
    const double angle=FMath::Min(dt*steer,FMath::Atan2(tangent.Size(),a.Next|old)*(1.-FMath::Exp(-dt*4.4)));
    a.Dir=(old*FMath::Cos(angle)+tangent.GetSafeNormal()*FMath::Sin(angle)).GetSafeNormal();
    a.Dir.Z=FMath::Clamp(a.Dir.Z,-.67,.67);
    a.Dir.Normalize();
    const double yaw=(old^a.Dir).Z/dt;
    a.Bend+=float((FMath::Clamp(-.59*yaw,-.86,.86)-a.Bend)*(1.-FMath::Exp(-dt*7.1)));
    const auto next=a.P+a.Dir*(dt*a.Speed);
    const double cap=Shoal::Surface(next)+Ceiling;
    const double floor=Bed(next);
    if(cap<floor+.87||cap<a.P.Z-.78){
       a.Dir=(-a.Dir+FVector(0.,0.,-.16)).GetSafeNormal();
       return;
    }
    a.P=next;
    a.P.Z=FMath::Clamp(a.P.Z,floor+.84,cap);
    a.P.Z=Cape::FSeaSpan::Clear(a.P,floor,.54);
    const double glide=.5+.5*FMath::Sin(Time*1.76+a.Personality);
    const double rate=1.02+.65*a.Speed/FMath::Max(.29f,a.Size)+.63*a.Fear;
    a.Beat=FMath::Fmod(a.Beat+dt*2.*PI*FMath::Min(5.68,rate)*(.71+.29*glide),PI*4.);
    a.Stride=.045+.042*glide+.074*a.Fear+.011*FMath::Min(2.1,a.Speed/pod.Speed);
 }
 void Tick(FVector eye,double dt,bool ride,const Eastern::FCloudDragon& d){
    Dragon(d,ride);
    Local.Reset();
    FMemory::Memset(Heads,0xff,sizeof(Heads));
    Time+=dt;
    const double wake=Cape::LQ::Active()?145.:95.;
    for(auto& tile:Tiles)for(auto& pod:tile.Pods){
       // An entire school sleeps beyond the visible water column.
       if((eye-pod.Home).SizeSquared()>wake*wake){
          for(auto& a:pod.Fish)a.Seen=false;
          continue;
       }
       Guide(pod,dt);
       for(auto& a:pod.Fish){
          int bin=Bin(Bucket(a.P));
          Heads[bin]=Local.Add(FNeighbor{&a,&pod,Heads[bin]});
       }
    }
    for(auto ref:Local)Think(ref,d);
    for(auto ref:Local)Advance(ref,dt);
 }
 void Scatter(FVector eye,const FVector& forward){
    const double fade=Cape::LQ::Active()?91.:48.,end=Cape::LQ::Active()?124.:65.;
    for(auto& bin:Draw){bin.Now.Reset();bin.Prev.Reset();bin.Wave.Reset();}
    for(auto& ref:Local){
       auto& a=*ref.Animal;
       const double distance=(eye-a.P).SizeSquared();
       // A broad cone retains peripheral schools and nearby shadow casters.
       // Simulation is independent of the camera. Initialise the last pose on re-entry.
       if(distance<1.8*1.8||distance>=end*end || (distance>27.*27.&&((a.P-eye)|forward)<.22*FMath::Sqrt(distance)-4.)){
          a.Seen=false;continue;
       }
       auto& draw=Draw[ref.Group->Kind];
       // School spacing is a behavioural envelope. Keep that envelope stable
       // while varying the actual proportions of each animal.
       constexpr double lengthRatio[]={.57,.64,.72,.84,.82,.86,.70,.84,.91};
       static_assert(UE_ARRAY_COUNT(lengthRatio)==SpeciesCount);
       const double size=lengthRatio[ref.Group->Kind]*a.Size*(1.-FMath::SmoothStep(fade*fade,end*end,distance));
       auto rot=a.Dir.Rotation();rot.Roll=a.Bend*26.;
       const FQuat orient=rot.Quaternion();
       auto& pose=draw.Now.Emplace_GetRef(orient,a.P*100.,FVector(size,size*(1.+.12*FMath::Sin(3.*a.Personality)),size*(1.+.079*FMath::Cos(5.*a.Personality))));
       draw.Prev.Add(a.Seen?a.Last:pose);
       a.Last=pose;a.Seen=true;
       const FVector s=orient.GetRightVector()*(size*100.);
       draw.Wave.Append({float(s.X),float(s.Y),float(s.Z),a.Beat,a.Stride,a.Bend,float(a.Personality)});
    }
 }
};

void AExplorer::BeginShoals(){
 Fisheries=MakeShared<FFishOcean>();
 for(int i=0;i<SpeciesCount;i++){
    const auto name=FString::Printf(TEXT("Fry_%02d"),i);
    auto* mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/World/%s.%s"),*name,*name));
    if(!mesh)UE_LOG(LogTemp,Error,TEXT("Missing fish model %s"),*name);
    auto* batch=NewObject<UInstancedStaticMeshComponent>(this);
    batch->SetupAttachment(RootComponent);batch->SetMobility(EComponentMobility::Movable);
    batch->SetStaticMesh(mesh);
    batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    batch->SetCanEverAffectNavigation(false);
    batch->SetCastShadow(false);
    batch->SetLightingChannels(false,true,false);
    batch->bAffectDistanceFieldLighting=false;
    batch->SetNumCustomDataFloats(7);
    batch->SetHasPerInstancePrevTransforms(true);
    batch->SetVisibility(false);batch->RegisterComponent();
    batch->SetBoundsScale(1.16f);
    Swimmers.Add(batch);
 }
}
void AExplorer::ReserveShoalCell(int slot){Fisheries->Tiles[slot]=FFishPatch{};}
void AExplorer::StockShoalCell(int slot,FFishPatch&& patch){Fisheries->Tiles[slot]=MoveTemp(patch);}
void AExplorer::TickShoals(){
 auto& ocean=*Fisheries;
 const bool visible=Submerged||(ThroughWater&&Lens->GetComponentLocation().Z<100.*(PlaneHeight+97.));
 if(ocean.Visible!=visible){
    for(auto& group:Swimmers)group->SetVisibility(visible);
    ocean.Visible=visible;
 }
 if(!visible){FishTime=0.;FishActive=FishDrawn=0;return;}
 const double start=FPlatformTime::Seconds();
 const FVector eye=Lens->GetComponentLocation()*.01;
 const double dt=FMath::Clamp(double(GetWorld()->GetDeltaSeconds()),.00001,.086);
 const int loops=FMath::CeilToInt(dt/.04167);
 for(int i=0;i<loops;i++)ocean.Tick(eye,dt/loops,Riding,*Spirit);
 ocean.Scatter(eye,Lens->GetForwardVector());
 for(int i=0;i<SpeciesCount;i++){
    auto& draw=ocean.Draw[i];
    auto* group=Swimmers[i].Get();
    group->SetLightingChannels(ThroughWater,!ThroughWater,false);
    const int n=draw.Now.Num(),existing=group->GetInstanceCount();
    if(n<existing){
       TArray<int32> retired;
       for(int j=existing-1;j>=n;--j)retired.Add(j);
       group->RemoveInstances(retired,true);
    }else if(n>existing){
       TArray<FTransform> more(draw.Now.GetData()+existing,n-existing);
       // UE 5.7's bulk AddInstances does not extend the previous transform
       // array. Allocate it at the final size, then write our retained poses.
       group->SetHasPerInstancePrevTransforms(false);
       group->AddInstances(more,false,false,false);
       group->SetHasPerInstancePrevTransforms(true);
    }
    if(n){
       // Carry each individual's previous pose even when the dense list
       // reorders on a cell transition. This avoids spurious TSR streaks.
       group->BatchUpdateInstancesTransforms(0,draw.Now,draw.Prev,false,false,true);
       group->SetCustomData(0,n-1,draw.Wave,false);
       group->MarkRenderInstancesDirty();
    }
 }
 ocean.LastCost=1000.*(FPlatformTime::Seconds()-start);
 if(Measure){
    FishTime=ocean.LastCost;FishActive=ocean.Local.Num();FishDrawn=0;
    for(const auto& b:ocean.Draw)FishDrawn+=b.Now.Num();
 }
}

// Deterministic cameras follow actual schools. The passage uses the playable
// dragon and its full moving spine. Nothing drives the fish from this test.
void AExplorer::StudyFish(){
 auto& d=*Spirit;
 int shot=d.Shot,t=d.Frame;
 bool movie=FParse::Param(FCommandLine::Get(),TEXT("FishFilm"));
 if(!shot&&!t)FParse::Value(FCommandLine::Get(),TEXT("FishFrom="),shot);
 static const FVector home[]={{249.,17.,-10.6},{277.,35.,-13.8},{263.,29.,-9.},
    {-20580.,-8150.,-34.1},{-20580.,-8150.,-34.1},{44119.,-17683.,-115.6},{258.,21.,-9.35},{277.,11.,-7.4}};
 shot=FMath::Clamp(shot,0,7);d.Shot=shot;
 const bool pass=shot==4;
 const bool highlights=movie&&FParse::Param(FCommandLine::Get(),TEXT("FishHighlights"));
 const int span=highlights?(pass?254:shot==3?71:86):pass?388:movie?138:71;
 const auto dir=FPaths::ProjectSavedDir()/(movie?TEXT("FishFilm"):TEXT("Schools"));
 auto& ocean=*Fisheries;
 if(!t){
    IFileManager::Get().MakeDirectory(*dir,true);
    GotoView(1);Riding=pass;Loong->SetVisibility(pass);
    if(pass){
       d.Bookmark(18);
       d.Head={-20612.,-8145.5,-34.55};d.DiveDepth=34.55;
       d.Speed=d.Desired=16.;d.Yaw=d.ViewYaw=d.LookYaw=0.;d.Prime();
    }
 }
 if(pass){Eastern::FControls input;input.Throttle=1.;d.Integrate(input,1./30.);d.Pose();}
 FPod* school=nullptr;
 for(auto& tile:ocean.Tiles)for(auto& pod:tile.Pods)if((pod.Home-home[shot]).Size()<.12)school=&pod;
 FVector pivot=home[shot],dirToFish=FVector::ForwardVector;
 double dist=shot==3?15.:pass?16.:3.52;
 if(school){
    auto& pod=*school;
    pivot=pod.Mean;
    if(shot==0||shot==1||shot==2||shot==7)pivot=pod.Fish[0].P;
    dirToFish=(FVector::UpVector^pod.Course);
    dirToFish=(dirToFish-pod.Course*.272+FVector::UpVector*(.13-.0013*t)).GetSafeNormal();
    if(shot==6)dist=6.4;
    if(shot==5)dist=5.1;
    if(shot==7)dist=1.91;
    if(pass){
       dirToFish={.089,.57,-.817};
       pivot=pod.Mean*.79+pod.Home*.21;
    }
 }
 const bool portrait=FParse::Param(FCommandLine::Get(),TEXT("FishPortrait"))&&!pass;
 if(school&&portrait){
    auto& lead=school->Fish[0];
    pivot=lead.P;
    const double angle=.02+1.14*FMath::Clamp((t-32.)/37.,0.,1.);
    FVector right=(FVector::UpVector^lead.Dir).GetSafeNormal();
    dirToFish=(right*FMath::Cos(angle)-lead.Dir*FMath::Sin(angle)-FVector::UpVector*.083).GetSafeNormal();
    dist=FMath::Max(.42,double(lead.Size)*(shot==7?2.19:shot==1?2.07:1.85));
 }
 if(highlights&&school&&shot!=3&&!pass){
    const auto& lead=school->Fish[0];
    pivot=lead.P;
    // Slow camera arc. Preserve some headroom for the long filament,
    // and leave room to show neighbours on the last two shots.
    const double f=FMath::SmoothStep(7.,95.,double(t));
    const double arc=shot==1?.33-.57*f:shot==0?-.38+1.16*f:shot==2?.68-1.09*f:-.47+.48*f;
    const FVector right=(FVector::UpVector^lead.Dir).GetSafeNormal();
    dirToFish=(right*FMath::Cos(arc)-lead.Dir*FMath::Sin(arc)-FVector::UpVector*(.12-.192*f)).GetSafeNormal();
    const double range=shot==0?1.96:shot==1?2.28:shot==2?2.55:shot==5?2.46:shot==6?3.22:3.7;
    dist=FMath::Max(.51,double(lead.Size)*range*(1.05-.12*f));
 }
 const FVector eye=pivot-dirToFish*dist;
 Lens->SetWorldLocationAndRotation(eye*100.,dirToFish.Rotation());
 Lens->SetFieldOfView(portrait?35.f:pass?68.f:shot==3?61.f:41.f);
 Waterline();
 // Cell replacement invalidates a pointer obtained before Waterline.
 school=nullptr;
 for(auto& tile:ocean.Tiles)for(auto& pod:tile.Pods)if((pod.Home-home[shot]).Size()<.12)school=&pod;
 if(t>=28&&!school)++BadKeys;
 if(school&&(t==32||t==span-2||(pass&&t%15==0))){
    auto& pod=*school;int alert=0,near=0;double radius=0.,clear=1000.;FVector total=FVector::ZeroVector;
    for(const auto& a:pod.Fish){
       if(a.Fear>.25)++alert;
       radius+=(a.P-pod.Mean).SizeSquared();
       total+=a.Dir;
       clear=FMath::Min(clear,a.P.Z-ocean.Bed(a.P));
       if(a.P.ContainsNaN()||a.Dir.ContainsNaN()||FMath::Abs(a.Dir.Size()-1.)>.005||a.P.Z>Shoal::Surface(a.P)-.5)++BadKeys;
       for(int j=0;j<ocean.Samples;j++)if((a.P-ocean.Spine[j]).SizeSquared()<1.32*1.32){++near;break;}
    }
    UE_LOG(LogTemp,Display,TEXT("POD shot=%d t=%d count=%d alarm=%d close=%d spread=%.2f agree=%.3f gap=%.2f cost=%.3f head=%.1f"),
       shot,t,pod.Fish.Num(),alert,near,FMath::Sqrt(radius/pod.Fish.Num()),total.Size()/pod.Fish.Num(),clear,ocean.LastCost,d.Head.X);
 }
 if(movie?t>=18:(t==32||t==span-2||(pass&&t%24==0))){
    FString file=dir/FString::Printf(TEXT("Swim-%04d.png"),movie?d.Captures:500*shot+t);
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
    ++d.Captures;
 }
 if(++d.Frame>=span){
    int end=7;FParse::Value(FCommandLine::Get(),TEXT("FishThrough="),end);
    if(shot>=FMath::Min(7,end)){
       UE_LOG(LogTemp,Display,TEXT("SHOAL_DONE shots=%d bad=%d"),d.Captures,BadKeys);
       FPlatformMisc::RequestExit(false);
    }else{d.Shot++;d.Frame=0;}
 }
}
