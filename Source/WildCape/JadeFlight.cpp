#include "LongqiXR.h"
#include "JadeScenery.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Serialization/MemoryReader.h"
#include "Kismet/GameplayStatics.h"
#if !UE_BUILD_SHIPPING
#include "Engine/Texture2D.h"
#include "UObject/UObjectIterator.h"
#include "PixelFormat.h"
#include "ContentStreaming.h"
#include "RHIGlobals.h"
#include "SpacePlate.inl"
#endif

namespace {
using namespace Eastern;
bool DressDragon(FSection& g,const TCHAR* file,bool desktop=false,bool crown=false){
 TArray<uint8> raw;
 if(!FFileHelper::LoadFileToArray(raw,*(FPaths::ProjectContentDir()/(desktop?TEXT("XRDesktop"):TEXT("XRSkin"))/file))||raw.Num()<12)return false;
 FMemoryReader r(raw);
 uint32 magic=0;int32 n=0,m=0;
 r<<magic<<n<<m;
 if(magic!=0x3358524c||n<=0||n>(crown?120000:90000)||m<=0||m>(crown?720000:550000)||m%3||raw.Num()!=12+48*n+4*m)return false;
 g.Bind.Reserve(n);g.Color.Reserve(n);g.UV.Reserve(n);
 for(int i=0;i<n;++i){
    float f[10];uint8 c[4];uint16 quill=0,tag=0;
    r.Serialize(f,sizeof(f));r.Serialize(c,4);r<<quill<<tag;
    FVector3f loc(f[0],f[1],f[2]),nor(f[3],f[4],f[5]);
    if(loc.ContainsNaN()||nor.ContainsNaN()||!(f[6]>=0.f&&f[6]<FCloudDragon::Links)||(c[3]>35&&c[3]!=FCloudDragon::LongWhisker))return false;
    FVector3f tangent=FVector3f(FMath::Abs(nor.X)>.85f?FVector::RightVector:FVector::ForwardVector);
    tangent=(tangent-nor*(tangent|nor)).GetSafeNormal();
    g.Bind.Add(FBind{loc,nor,tangent,f[6],f[7],c[3],0});
    // The sparse shaft replaces raised scales with their underpaint.
    // Fit its irradiance to the shoulder's jade, independent of head angle.
    // Preserve the gold ridge, claws, fur and every desktop bind vertex.
    if(tag&&!desktop&&!crown&&c[1]>c[0]*1.52&&c[2]>c[0]*1.35&&c[1]<126){
       const float mix=FMath::SmoothStep(66.f,152.f,f[6]);
       const float value=FMath::Clamp(34.f+.58f*(float(c[1])-58.f),17.f,63.f);
       const float match[3]={value*.196f,value,value*.935f};
       for(int j=0;j<3;++j)c[j]=uint8(FMath::RoundToInt(FMath::Lerp(float(c[j]),match[j],mix)));
    }
    g.Color.Add(FColor(c[0],c[1],c[2]));
    g.UV.Emplace(f[8]+(tag&&!desktop?120.:0.),f[9]);
 }
 g.Indices.SetNumUninitialized(m);
 r.Serialize(g.Indices.GetData(),m*4);
 for(int k:g.Indices)if(k<0||k>=n)return false;
 g.Position.SetNumZeroed(n);g.Normal.SetNumUninitialized(n);g.Tangent.SetNum(n);
 return !r.IsError();
}
void EquipSound(Eastern::FCloudDragon& d){
 d.InitVoice();
 const TCHAR* names[]={TEXT("S_StormHold"),TEXT("S_StormPass"),TEXT("S_SkyWind"),TEXT("S_SkyRing"),TEXT("S_SkySurf")};
 for(int i=0;i<5;++i){
    auto path=FString::Printf(TEXT("/Game/World/%s.%s"),names[i],names[i]);
    if(auto* wave=LoadObject<USoundWave>(nullptr,*path)){
       auto* speaker=NewObject<UAudioComponent>(d.Mesh->GetOwner());
       speaker->SetupAttachment(d.Mesh);speaker->SetAutoActivate(false);speaker->bAllowSpatialization=false;
       speaker->SetSound(wave);speaker->SetVolumeMultiplier(.55f);speaker->RegisterComponent();
       if(i<2)d.ThunderSound[i]=speaker;else d.SlashAudio[i-2]=speaker;
    }
 }
}
}
bool Eastern::UseStereoRig(FSection& shell,FSection& mane){
 FSection a,b;
 if(!DressDragon(a,TEXT("Dragon.skin"),true)||!DressDragon(b,TEXT("Mane.skin"),true))return false;
 shell=MoveTemp(a);mane=MoveTemp(b);
 return true;
}
#include "JadeTrain20.inl"
bool ALongqiXR::LoadCrown(){
 if(Crown)return true;
 // The first-person skull has a fixed seating transform. Upload the original
 // eye, muzzle, antler and silk surfaces once. Keep the steering feelers in
 // the live pose mesh. Both surfaces meet at link 0, in the same yaw frame.
 TArray<FFlightSurface> baked;
 TArray<uint8> mask22;
 bool rear=Spirit->Ride.Enabled&&!FParse::Param(FCommandLine::Get(),TEXT("XRAllFaces22"))&&
    FFileHelper::LoadFileToArray(mask22,*(FPaths::ProjectContentDir()/TEXT("XRSkin/Sight22.bin")))&&mask22.Num()>=16;
 if(rear){
    const auto* header=reinterpret_cast<const uint32*>(mask22.GetData());
    rear=header[0]==0x32514953u&&header[1]==195888u&&header[2]==55384u&&mask22.Num()==251288&&
       header[3]==FCrc::MemCrc32(mask22.GetData()+16,mask22.Num()-16);
 }
 HiddenSkull22.Reset();RearView22=false;
 int32 vertices=0,faces=0,occluded22=0;
 for(int k=0;k<2;++k){
    Eastern::FSection s;
    if(!DressDragon(s,k?TEXT("CrownMane.skin"):TEXT("CrownDragon.skin"),false,true))return false;
    for(int i=0;i<s.Bind.Num();i++){
       const auto& b=s.Bind[i];
       if(b.Distance!=0.f||b.Control==Eastern::FCloudDragon::LongWhisker)return false;
       FVector p(b.Local);
       FVector n(b.Normal);
       // Same parting as Pose(). Apply the inverse-transpose of the
       // deformation so that the highlights along raised hairs stay smooth.
       if(p.Z>1.02){
          auto gate=[](double u){u=FMath::Clamp(u,0.,1.);return u*u*(3.-2.*u);};
          auto slope=[](double u){return u>0.&&u<1.?6.*u*(1.-u):0.;};
          const double a=(p.X+6.9)/2.4,c=(1.36-p.X)/1.57,y=(FMath::Abs(p.Y)-.70)/.76;
          const double mid=1.-gate(y),depth=p.Z-1.02;
          const double shrink=1.-.895*mid*gate(a)*gate(c);
          const double dx=-.895*mid*(slope(a)/2.4*gate(c)-gate(a)*slope(c)/1.57);
          const double dy=.895*gate(a)*gate(c)*slope(y)*FMath::Sign(p.Y)/.76;
          n.Z/=shrink;n.X-=n.Z*dx*depth;n.Y-=n.Z*dy*depth;
          p.Z=1.02+depth*shrink;
       }
       n=n.GetSafeNormal(1.e-10,FVector::UpVector);
       const FVector t=FMath::Abs(n.X)>.85?FVector::RightVector:FVector::ForwardVector;
       if(k==1&&Spirit->Ride.Enabled){
          const double trim=JadeField::Ease(-.8,-4.23,p.X);
          p.Y*=1.-.42*trim;
          p.Z=FMath::Lerp(p.Z,FMath::Min(p.Z,1.02+.14*(p.Z-1.02)),trim);
          n.Y/=1.-.42*trim;n=n.GetSafeNormal(1.e-10,FVector::UpVector);
       }
       s.Position[i]=p*(100.*Spirit->BodyScale);s.Normal[i]=n;
       s.Tangent[i]=FProcMeshTangent((t-n*(t|n)).GetSafeNormal(),false);
    }
    vertices+=s.Bind.Num();faces+=s.Indices.Num()/3;
    // The normal and full sets share original triangle positions and indices.
    // A single additional batch per material contains every occluded face.
    const bool use=rear&&s.Indices.Num()/3==(k?55384:195888);
    auto clusters=PartitionSurface20(s,7,[&](const int32* tri){
       const int face=int(tri-s.Indices.GetData())/3;
       if(use&&!mask22[16+(k?195888:0)+face])return 6;
       const FVector p=(s.Position[tri[0]]+s.Position[tri[1]]+s.Position[tri[2]])/3.;
       return (p.X>5.?3:0)+(p.Y< -19.?0:p.Y>19.?2:1);
    },true);
    for(int i=0;i<clusters.Num();i++){
       auto& g=clusters[i];if(g.Indices.IsEmpty())continue;
       if(i==6){HiddenSkull22.Add(baked.Num());occluded22+=g.Indices.Num()/3;}
       auto batch=UFlightMeshComponent::Prepare(g.Position,g.Indices,g.Normal,g.UV,g.Color,g.Tangent,nullptr,nullptr,true);
       if(!batch)return false;
       baked.Add(MoveTemp(batch));
    }
 }
 Crown=NewObject<UFlightMeshComponent>(this,TEXT("RiderCrown"));
 Crown->SetupAttachment(RootComponent);
 Crown->SetCollisionEnabled(ECollisionEnabled::NoCollision);Crown->SetCanEverAffectNavigation(false);
 Crown->SetCastShadow(false);Crown->SetVisibility(false);
 Crown->StaticClusterCulling=true;
 for(int i=0;i<baked.Num();i++){Crown->SetMaterial(i,Scenery->Crest);Crown->Publish(i,MoveTemp(baked[i]));}
 Crown->RegisterComponent();
 CrownVerts=vertices;CrownFaces=faces;
 UE_LOG(LogTemp,Display,TEXT("XR_SIGHT22 union=%d extra=%d groups=%d"),faces-occluded22,occluded22,HiddenSkull22.Num());
 UE_LOG(LogTemp,Display,TEXT("XR_CROWN static_vertices=%d static_faces=%d"),vertices,faces);
 return true;
}
bool ALongqiXR::FitPortableRig(bool light){
 if(!Spirit||!Scenery)return false;
 auto& d=*Spirit;
 Eastern::FSection body,hair;
 if(!DressDragon(body,light?TEXT("Light/Dragon.skin"):TEXT("Dragon.skin"))||
    !DressDragon(hair,light?TEXT("Light/Mane.skin"):TEXT("Mane.skin"))){
    UE_LOG(LogTemp,Error,TEXT("XR_SKIN_MISSING light=%d"),light);
    AnyFailed=true;return false;
 }
 if(!light&&!LoadCrown()){
    UE_LOG(LogTemp,Error,TEXT("XR_SKIN_MISSING crown"));AnyFailed=true;return false;
 }
 if(Crown)Crown->SetVisibility(!light&&!Scenery->SkipDragon);
 // Swap both surfaces together while the world is stopped. Always publish
 // their new vertex buffers before a subsequent pose attempts to deform them.
 SplitTrain20(d,body,hair,Scenery->Crest);
 if(Scenery->Born){
    const bool hidden=d.HidePortableSkin;
    d.HidePortableSkin=false;d.Pose(true);d.HidePortableSkin=hidden;
 }
 UE_LOG(LogTemp,Display,TEXT("XR_RIG light=%d verts=%d faces=%d"),light,
     d.MobileVerts+(light?0:CrownVerts),d.MobileFaces+(light?0:CrownFaces));
 return true;
}
void ALongqiXR::StartPortable(){
 Scenery=MakeShared<FJadeScenery>();
 auto& land=*Scenery;
#if WITH_EDITOR
 if(Checking&&!SpaceQA::RefreshPolicy()){AnyFailed=true;UE_LOG(LogTemp,Error,TEXT("XR_CHECK_FAIL refresh policy"));}
#endif
#if PLATFORM_ANDROID
 // The OS report is a budget hint only. OpenXR still owns presentation.
 // Do not change the display rate or either eye buffer from the render loop.
 const int reportedHz=FPlatformMisc::GetNativeDisplayRefreshRate();
 land.FlightBudget22.SetDisplay(reportedHz);
 UE_LOG(LogTemp,Display,TEXT("XR_TARGET native_hz=%d budget_hz=%d"),reportedHz,land.FlightBudget22.Hz);
#endif
 JadeField::Discard();
 const bool lunar33=Atlas&&SpawnPoint>=20&&SpawnPoint<=28;
 JadeField::LunarApproach33=lunar33&&SpawnPoint==27;
 JadeField::Current=lunar33?JadeField::EMap::Luna33:Atlas?JadeField::EMap::Island:Journey?JadeField::EMap::Voyage:JadeField::EMap::River;
 if(Atlas&&!lunar33&&!JadeField::Survey.Load()){
    UE_LOG(LogTemp,Error,TEXT("XR_ATLAS_MISSING: island query file missing or corrupt"));
    AnyFailed=true;
    // A damaged install must never silently replace the island with test hills.
    // Avoid entering gameplay with a missing survey.
    AnyFailed=true;FPlatformMisc::RequestExit(false);
 }
 land.PassageRoute=Journey&&!Atlas;land.Atlas=Atlas;land.Compact=CompactPreset;
 land.Initialize(this,RootComponent,Ink,SavedSurfaces);
 if(lunar33&&!land.Moon33){SpawnPoint=1;AnyFailed=true;}
 auto& d=*Spirit;

 if(!FitPortableRig(CompactPreset)&&(!CompactPreset||!FitPortableRig(false))){
    d.Scales=Eastern::FSection{};d.Silk=Eastern::FSection{};
    land.SkipDragon=true;
 }
 Loong->SetMaterial(0,land.Crest);Loong->SetMaterial(1,land.Crest);
 Loong->SetCollisionEnabled(ECollisionEnabled::NoCollision);Loong->SetCanEverAffectNavigation(false);
 Loong->SetCastShadow(false);Loong->SetVisibility(!land.SkipDragon);
 d.HidePortableSkin=land.SkipDragon;
 EquipSound(d);
 UE_LOG(LogTemp,Display,TEXT("XR_MOBILE rig=%d triangles=%d joints=%d chart=%d foliage=%d water=%d fx=%d"),
   d.MobileVerts+CrownVerts,d.MobileFaces+CrownFaces,d.Joints.Num(),
   JadeField::Survey.Bytes.Num(),!land.SkipFoliage,!land.SkipSurface,!land.SkipFX);
}
void ALongqiXR::StepPortable(double dt){
 using namespace Eastern;
 auto& d=*Spirit;
 auto& land=*Scenery;
 if(dt<=0.){
    land.SkimTime=land.DiveAt=land.FlyAt=land.EndAt=0.;
    land.Complete=false;land.TraceTime=-2.;Seen=0;
    double x=Journey?-865.:-26.;
    FVector start(x,JadeField::Centre(x),JadeField::Stream(x)+(Journey?191.:15.));
    double yaw=FMath::RadiansToDegrees(FMath::Atan2(JadeField::Centre(x+12.)-start.Y,12.));
    if(Atlas){
       // Match the original summit, the 540 m lake, the 3336 m tarn and
       // the sheltered southern meadow, in the island's metre coordinates.
       start={-6775.,-7200.,4120.};yaw=44.;
       int where=SpawnPoint;
       switch(where){
         case 1:start={1060.,420.,562.};yaw=167.;break;
         case 2:start={-5866.,-8375.,3370.};yaw=-116.;break;
         case 3:start={-1840.,10250.,0.};yaw=0.;break;
         case 4:start={19400.,-3525.,39.};yaw=178.;break;
         case 5:start={2370.,0.,325000.};yaw=35.;break;
         case 6:start={1380.,620.,644.};yaw=-150.;break;
         case 7:start={10248.,10108.,19.5};yaw=167.;break;
         case 8:start={-5485.,5594.,773.};yaw=179.;break;
         case 9:start={6656.,1142.,327.5};yaw=180.;break;
         case 10:start={18064.,-3450.,-16.};yaw=180.;break;
         case 11:start={2590.,388.,650.};yaw=-89.;break;
         case 12:start={2992.,1100.,0.};yaw=-11.;break;
         case 13:start={-1854.,10256.,953.};yaw=182.;break;
         case 14:start={19356.,-3537.,-8.6};yaw=180.;break;
         case 15:start={18064.,-3450.,-15.};yaw=202.;break;
         case 16:start={18114.,-3872.,-17.1};yaw=193.;break;
         case 17:start={18324.,-3605.,-24.5};yaw=196.;break;
         case 18:start={10272.,10114.,16.8};yaw=201.;break;
         // PC chamber axis is rotated 13 degrees. Look through the
         // carved disk, with space to accelerate before the opening.
         case 19:start={-24219.19,13118.55,-219.4};yaw=-77.;break;
         case 20:case 21:case 22:case 23:case 24:case 25:case 26:case 27:case 28:{
            // The companion lunar map stores stops as metres above local terrain.
            struct FStop33 { double East,North,Clearance,Bearing; };
            static constexpr FStop33 sites[]={
               {-1362.,-61.,41.,19.5}, {-51000.,-7871.,76.,9.16}, {5730.,1112.,76.,18.},
               {15700.,22350.,962.,-30.}, {11840.,-22520.,834.,-23.}, {-39540.,15042.,201.,18.},
               {-52630.,-8066.,2170.,13.}, {-1362.,-61.,7530000.,19.5}, {-636.,-1368.,1640.,64.}
            };
            const FStop33& site=sites[where-20];
            start=FVector(JadeField::LunarX+site.East,JadeField::LunarY+site.North,0.);
            start.Z=JadeField::Bed(start.X,start.Y)+site.Clearance;
            yaw=site.Bearing;break;
         }
       }
       if(start.Z==0.)start.Z=FMath::Max(JadeField::Water(start.X,start.Y),double(JadeField::Bed(start.X,start.Y)))+13.;
       UE_LOG(LogTemp,Display,TEXT("XR_DEPART stop=%d location=%s surface=%.2f water=%.2f"),
          where,*start.ToString(),JadeField::Bed(start.X,start.Y),JadeField::Water(start.X,start.Y));
    }
    // Explicit XR lab launch only. Begin over the same outer crater
    // as the recorded downlook, without overriding the tracked eye pose.
    if(RuntimeTest&&land.Moon33&&SpawnPoint==25&&FParse::Param(FCommandLine::Get(),TEXT("XRLimb35"))){
       start=FVector(JadeField::LunarX-39982.,JadeField::LunarY+11646.,34877.);
       yaw=-15.;
    }
    double tip=Atlas?(Journey?-10.:0.):Journey?-14.:0.;
#if WITH_EDITOR
    if(Checking&&Simulate&&Atlas){
       int test=0;FParse::Value(FCommandLine::Get(),TEXT("XRView21="),test);
       if(test==1){start={1330.,954.,0.};yaw=65.;}
       if(test==2){start={155.,-133.,514.};yaw=-153.;}
       if(test==3){start={331.,12.,518.};yaw=-135.;}
       if(test==4){start={1685.,-571.,548.};yaw=-34.;}
       if(test==5){start={2590.,388.,650.};yaw=-89.;}
       if(test==6){start={-6775.,-7200.,4120.};yaw=-84.;}
       if(test==7){start={-1290.,-1510.,0.};yaw=-123.;}
       if(test==8){start={-1840.,10250.,0.};yaw=0.;}
       if(test>0){
          if(start.Z==0.)start.Z=FMath::Max(double(JadeField::Bed(start.X,start.Y)),JadeField::Water(start.X,start.Y))+9.;
          double off=0.;FParse::Value(FCommandLine::Get(),TEXT("XRElev21="),off);start.Z+=off;
          FParse::Value(FCommandLine::Get(),TEXT("XRAtX21="),start.X);
          FParse::Value(FCommandLine::Get(),TEXT("XRAtY21="),start.Y);
          FParse::Value(FCommandLine::Get(),TEXT("XRAtZ21="),start.Z);
          FParse::Value(FCommandLine::Get(),TEXT("XRAzim21="),yaw);tip=0.;
#if WITH_EDITOR
          if(FParse::Param(FCommandLine::Get(),TEXT("SpaceStudy")))start.Z+=JadeField::Water(start.X,start.Y);
#endif
          UE_LOG(LogTemp,Display,TEXT("XR_VIEW21 test=%d start=%s bed=%.1f pool=%.1f"),test,*start.ToString(),JadeField::Bed(start.X,start.Y),JadeField::Water(start.X,start.Y));
       }
    }
    if(Checking&&Simulate&&!Atlas){
       int clip=0;
       FParse::Value(FCommandLine::Get(),TEXT("XRClip="),clip);
       if(clip==1){start={674.,JadeField::Centre(674.),17.};yaw=6.;tip=-3.;}
       if(clip==2){start={1228.,-9.,23.};yaw=0.;tip=18.;}
       if(clip==3){start={3720.,-9.,2490.};yaw=0.;tip=41.;}
       if(clip==4){start={6020.,-9.,7740.};yaw=0.;tip=72.;}
       if(clip==5){start={8210.,0.,29000.};yaw=0.;tip=64.;}
       if(clip==6){start={8990.,0.,102000.};yaw=0.;tip=28.;}
       if(clip==7){start={2370.,0.,3890000.};yaw=0.;tip=0.;}
       if(clip==8){start={5320.,-14.,4910.};yaw=0.;tip=65.;}
       if(clip==9){start={6660.,0.,15300.};yaw=0.;tip=61.;}
       if(clip==10){start={8770.,0.,46100.};yaw=0.;tip=59.;}
       if(clip==11){start={2370.,0.,11260000.};yaw=0.;tip=0.;}
    }
#endif
    d.Place(start,yaw,tip);
    if(Atlas&&(SpawnPoint==10||SpawnPoint==19||(SpawnPoint>=14&&SpawnPoint<=17))&&start.Z< -1.){
       d.Travel(ETravel::Dive);d.Swim=d.Sub=1.;d.SeekingDepth=false;
       d.DiveDepth=-start.Z;d.Head=start;
    }
#if WITH_EDITOR
    if(Checking&&Simulate&&Atlas&&start.Z<JadeField::Water(start.X,start.Y)-2.){
       d.Travel(ETravel::Dive);d.Swim=d.Sub=1.;d.SeekingDepth=false;
       d.DiveDepth=JadeField::Water(start.X,start.Y)-start.Z;d.Head=start;
    }
#endif
    d.Cut(0);d.LookPitch=0.;d.Speed=d.Desired=Atlas?33.:34.;
    SetTourSpeed();d.Rider={};d.RiderStrike=d.RiderVox=d.RiderSlash=false;
    Segment=Journey?FName(TEXT("Launch")):Atlas?FName(TEXT("Island")):FName(TEXT("River"));
    const bool hide=d.HidePortableSkin;
    if(!land.Born)d.HidePortableSkin=false;
    d.Ride.Guided22=Guided&&Journey;
    d.Ride.Stable27=HornInput26;
    if(land.Moon33){
       Segment=TEXT("Moon");
       d.Prime();
    }
    if(Atlas&&SpawnPoint==19){
       land.WaterTint=1.;land.WasUnder=true;
       land.UpdateCourt32(d,start,true);
       d.Prime();
    }
#if WITH_EDITOR
    if(Probe27)d.Speed=d.Desired=0.;
#endif
    if(Atlas&&SpawnPoint>=13&&SpawnPoint<=28)d.Speed=d.Desired=0.;
    PitchGuide27=PitchRate27=0.;
    d.SeatMotion(0.,Leisure||LowMotion22);
    d.Pose(!land.Born);
    d.HidePortableSkin=hide;
    if(!land.Moon33&&Atlas&&land.Born){
       // A menu jump has no approach in which to stream the foreground.
       // Prime one central patch. Keep the rest on the normal worker budget.
       land.ArrivalStop=SpawnPoint;
       const bool wet=d.Mode==ETravel::Dive;
       land.WasUnder=land.Submerged=wet;
       land.WaterTint=wet?1.:0.;
       land.FlightBudget22.Pause();land.Prediction22=FVector::ZeroVector;
       land.FreshTree21=true;land.Fast25=false;land.CoarseFlight=false;
       land.LastRing=-1;land.LastFx=-1.;land.NormalTime=0.;land.DarkAdapt22=0.;
    }else if(!land.Moon33)land.Stream(d.Head,d.Yaw,true);
    land.Born=true;
    return;
 }
 auto* pc=Cast<APlayerController>(GetController());
 if(!pc)return;
 d.UpdateAirGain();
 d.Vocalize(pc,dt);
 if(d.SlashPressed&&!d.Arc.Flying)d.BeginSlice(d.Rider.Steer,d.Rider.Throttle<-.35);
 if(!d.RiderSlash)d.Arc.Held=false;
 if(d.RiderStrike&&!d.Storm.Held&&!d.Storm.Busy()&&!d.Arc.Flying)d.ArmStorm();
 if(d.Storm.Held&&(!d.RiderStrike||d.Rider.Slow))d.FireStorm(d.Rider.Slow);
 if(d.Rider.Slow)d.StopStorm();
 // A shallow approach uses the ordinary buoyancy handoff. Leave a
 // deliberate steep dive, a climb or an active skill entirely untouched.
 const bool skim=d.Rider.Skim||(!Guided&&d.Rider.Pitch<-.21&&d.Rider.Pitch>-.47);
 if(skim&&d.Mode==ETravel::Air&&!d.Glide&&d.ClimbOut<=0.&&!d.Storm.Busy()&&!d.Arc.Flying&&
    !d.Rider.Slow&&!d.Rider.Boost&&d.Tilt<5.&&d.Tilt> -28.&&d.Speed>=8.&&d.Speed<62.){
    const auto& p=d.Head;
    const double pool=JadeField::Water(p.X,p.Y);
    const FVector ahead=p+FRotator(0.,d.Yaw,0.).Vector()*FMath::Clamp(d.Speed*.74,14.,36.);
    if(p.Z<pool+7.65&&p.Z>pool-.5&&JadeField::Bed(p.X,p.Y)<pool-5.4&&
       JadeField::Bed(ahead.X,ahead.Y)<JadeField::Water(ahead.X,ahead.Y)-5.4&&
       FMath::Abs(pool-JadeField::Water(ahead.X,ahead.Y))<2.5)d.WaterRequest(false);
 }
 if(pc->WasInputKeyJustPressed(EKeys::B))d.WaterRequest(d.Mode!=ETravel::Dive);
 if(pc->WasInputKeyJustPressed(EKeys::SpaceBar)&&d.Mode!=ETravel::Air)d.Travel(ETravel::Air);
 if(pc->WasInputKeyJustPressed(EKeys::Z))d.Gather(1.,false);
 auto previous=d.Head;
 FControls command=d.Storm.Tracking()&&!d.Storm.Held?FControls{}:d.Rider;
#if WITH_EDITOR
 if(Checking&&Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRSeatTest"))){
    command={};
    if(CheckFrame>=65&&CheckFrame<86)command.Steer=.24;
    if(CheckFrame>=140&&CheckFrame<265)command.Steer=.97;
    if(CheckFrame>=330&&CheckFrame<520)command.Pitch=.96;
    if(CheckFrame>=552&&CheckFrame<787)command.Pitch=-.98;
 }
#endif
#if WITH_EDITOR
 if(Checking&&Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRLongTurn21"))&&CheckFrame>43){
    command={};if(CheckFrame<1040)command.Steer=1.;
    if(CheckFrame%36==0)UE_LOG(LogTemp,Display,TEXT("XR_YAW21 f=%d err=%.3f rate=%.3f"),CheckFrame,FMath::UnwindDegrees(d.Yaw-d.Ride.Heading),d.Ride.YawRate);
 }
#endif
 d.Ride.Guided22=Guided&&Journey;
#if !UE_BUILD_SHIPPING
 if(RuntimeTest&&land.Moon33&&SpawnPoint==25&&FParse::Param(FCommandLine::Get(),TEXT("XRLimb35"))){
    d.Speed=d.Desired=0.;
    const double z=CheckFrame<109?34877.:CheckFrame<202?88780.:CheckFrame<305?233713.:415484.;
    if(z!=d.Head.Z){d.Head.Z=z;d.Prime();}
    if(CheckFrame==338)Snap(CheckFrame);
    if(CheckFrame==86||CheckFrame==156||CheckFrame==273||CheckFrame==338)
       UE_LOG(LogTemp,Display,TEXT("XR_LIMB35 f=%d altitude=%.1f view=%s"),CheckFrame,z,*Lens->GetComponentRotation().ToString());
    d.Clock+=dt;d.SeatMotion(dt,Leisure||LowMotion22);d.Pose();return;
 }
 if(SpaceQA::Paired()){
    // Both passes use the exact same flight, weather time and HMD origin.
    d.Head.Z=SpaceQA::Height(CheckFrame);
    d.Speed=d.Desired=0.;d.Clock=7.;
    d.SeatMotion(dt,Leisure||LowMotion22);d.Pose();return;
 }
#endif
#if WITH_EDITOR
 if(Checking&&Simulate&&land.Moon33&&FParse::Param(FCommandLine::Get(),TEXT("XRMoonRide33"))){
    command={};command.Grip27=CheckFrame>28;command.GripPace31=2;command.GripStart31=CheckFrame==29;
    command.Throttle=CheckFrame>142?.84:0.;
    if(CheckFrame>266&&CheckFrame<331)command.Steer=-.2;
    if(CheckFrame>358&&CheckFrame<413)command.Steer=.21;
    if(CheckFrame>460&&CheckFrame<555)command.Pitch=.37;
    if(WantCapture&&(CheckFrame==301||CheckFrame==459||CheckFrame==573))Snap(CheckFrame);
 }
 if(Checking&&Simulate&&SpawnPoint==19&&FParse::Param(FCommandLine::Get(),TEXT("XRCourtRide32"))){
    command={};
    command.Grip27=CheckFrame>28;command.GripPace31=1;command.GripStart31=CheckFrame==29;
    if(WantCapture&&CheckFrame>216&&CheckFrame%45==0)Snap(CheckFrame);
 }
 if(Checking&&Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRHold22"))){
    d.Speed=d.Desired=0.;d.Clock+=dt;
    if(FParse::Param(FCommandLine::Get(),TEXT("XRColumn22"))){
       const double heights[]={3620.,5150.,7150.,9460.,11000.,14600.,19200.,26500.,40000.,78000.,104000.,142000.};
       d.Head.Z=heights[FMath::Clamp(CheckFrame/84,0,int(UE_ARRAY_COUNT(heights))-1)];
    }
    d.SeatMotion(dt,Leisure||LowMotion22);d.Pose();return;
 }
#endif
 if(HornInput26&&!Cape::MatchFlight104()){
    // Keep pitch continuous through short occlusions and neutral crossings.
    // Thrust and turn still cease immediately. Never filter the HMD pose.
    const double goal=command.Pitch;
    const int count27=FMath::Max(1,FMath::CeilToInt(dt*108.));
    const double h27=dt/count27;
    for(int j=0;j<count27;++j){
       const double drive27=FMath::Clamp(256.*(goal-PitchGuide27)-32.*PitchRate27,-22.,22.);
       PitchRate27=FMath::Clamp(PitchRate27+h27*drive27,-2.42,2.42);
       PitchGuide27=FMath::Clamp(PitchGuide27+PitchRate27*h27,-1.,1.);
    }
    if(FMath::Abs(goal-PitchGuide27)<.001&&FMath::Abs(PitchRate27)<.013){PitchGuide27=goal;PitchRate27=.0;}
    command.Pitch=PitchGuide27;
 }
 d.Integrate(command,dt);
 if(!land.Moon33)d.TravelOrbit(command,dt,previous);
 d.SeatMotion(dt,Leisure||LowMotion22);
 d.Pose();
 if(d.Arc.Flying){d.PrepareWave();if(d.Arc.Coasting)d.RejoinWhip();}
}
void ALongqiXR::GuidePortable(Eastern::FControls& c,double dt){
 using namespace Eastern;
 if((Atlas&&!Journey)||!Spirit||!Scenery)return;
 auto& d=*Spirit;
 auto& land=*Scenery;
 const auto& p=d.Head;
 // The guide issues pitch, turn, throttle and an approach request.
 // The same controls as hand flight drive the head and the body trace.
 if(Atlas&&Journey){
    // Entirely in chart coordinates. The lake surface is at 540 m, with
    // 1.7 km of safe deep water before the western approach to the massif.
    const FVector2D f(-.8660254037844386,-.5),r(.5,-.8660254037844386);
    const FVector2D delta(p.X-1380.,p.Y-620.);
    const double along=delta|f,side=delta|r;
    const auto ease=[](double a,double b,double t){return JadeField::Ease(a,b,t);};
    const double level=JadeField::Water(p.X,p.Y);
    const double agl=p.Z-FMath::Max(level,double(JadeField::Bed(p.X,p.Y)));
    const bool onLake=level>530.&&level<550.;
    const bool swimming=d.Mode==ETravel::Dive||d.Mode==ETravel::Swim;
    const double heading=-150.-FMath::Clamp(side*.062,-17.,17.);
    const bool userBearing=!PairOwns26&&Adapt&&Filter.Source==Reins::ESource::Head&&Filter.Glance>.464&&FMath::Abs(Frame.Head.Yaw)>17.;
    if(!userBearing&&FMath::Abs(c.Steer)<.04&&p.Z<87000.)
       c.Steer=FMath::Clamp(FMath::UnwindDegrees(heading-d.Yaw)*.041,-.48,.48);
    double climb=.0,cruise=35.;
    if(along<1120.&&onLake&&p.Z<910.){
       const double wish=level+1.5+100.*(1.-ease(-75.,418.,along));
       climb=FMath::Clamp((wish-p.Z)*.037,-.47,.52);
       if(along>286.&&!swimming&&agl<9.)c.Skim=true;
       if(d.Mode==ETravel::Swim)climb=.0;
    }else if(along<1590.&&onLake&&p.Z<750.){
       if(d.Mode!=ETravel::Dive&&d.ClimbOut<=0.&&FMath::Abs(c.Pitch)<.04)d.WaterRequest(true);
       const double floor=JadeField::Bed(p.X,p.Y);
       const double goal=FMath::Max(floor+9.,level-23.);
       climb=d.Mode==ETravel::Dive?FMath::Clamp((goal-p.Z)*.065,-.58,.56):-.87;
       cruise=32.;
    }else{
       if(swimming||p.Z-level<9.)climb=.94;
       else{
          climb=(.35+.46*ease(1590.,1900.,along)+.113*ease(Cape::MatchFlight104()?2920.:3540.,Cape::MatchFlight104()?7420.:10500.,p.Z))*(1.-ease(91400.,148000.,p.Z));
          if(agl<118.&&!onLake)climb=FMath::Max(climb,.83);
          if(climb<.035||land.Complete)climb=0.;
          cruise=35.+67.*ease(604.,1090.,p.Z);
          if(!c.Slow&&FMath::Abs(c.Throttle)<.04&&FMath::Abs(c.Pitch)<.04&&p.Z>945.&&!land.Complete){
             c.Throttle=1.;if(p.Z>1400.)c.Boost=true;
          }
       }
    }
    if(FMath::Abs(c.Pitch)<.04)c.Pitch=climb;
    if(!c.Slow&&FMath::Abs(c.Throttle)<.04)c.Throttle=FMath::Clamp((cruise-d.Desired)*.18,-.73,.81);
    return;
 }
 const double x=p.X;
 const bool swim=d.Mode==ETravel::Dive||d.Mode==ETravel::Swim;
 const double look=FMath::Clamp(d.Speed*.93,18.,55.);
 const double y=JadeField::Centre(x+look);
 const double angle=FMath::RadiansToDegrees(FMath::Atan2(y-p.Y,look));
 const double error=FMath::UnwindDegrees(angle-d.Yaw);
 const double target=FMath::Clamp(error*.057,-.64,.64);
 const double level=JadeField::Stream(x+18.);
 const double objective=Journey?718.:645.;
 const double open=Journey?1130.:839.;
 double z=level+11.+4.*FMath::Cos(x*.009);
 if(x< -120.)z+=175.*JadeField::Ease(-303.,-950.,x);
 const bool reach=x>(Journey?-184.:30.)&&x<objective-49.;
 if(reach&&!swim){
    z=FMath::Lerp(z,level+5.33,JadeField::Ease(Journey?-184.:30.,Journey?-43.:137.,x));
    c.Skim=FMath::Abs(c.Pitch)<.04&&!c.Boost&&!c.Slow;
 }
 double climb=FMath::Clamp((z-p.Z)*.038,-.51,.52);
 double cruise=34.;
 if(swim&&x<objective)climb=.0;
 else if(x>objective-68.&&x<objective)climb=FMath::Clamp((level+14.-p.Z)*.04,-.21,.24);
 if(x>=objective&&x<open){
    climb=d.Mode==ETravel::Dive?FMath::Clamp((level-8.5-p.Z)*.074,-.41,.49):-.94;
    cruise=32.;
 }else if(x>=open){
    if(swim||p.Z-level<8.)climb=.95;
    else if(Journey){
       // Same inputs as a pilot climbing on the desktop. The route only
       // holds pitch, throttle and boost. It never moves the camera or planet.
       const double lift=JadeField::Ease(1170.,1440.,x);
       const double height=p.Z;
       climb=FMath::Lerp(.245,.805,lift)+.126*JadeField::Ease(Cape::MatchFlight104()?2920.:3540.,Cape::MatchFlight104()?7420.:10500.,height);
       // Let the native gravity turn take over and then release pitch.
       // TravelOrbit will enter the free coast only once radial drift settles.
       climb*=1.-JadeField::Ease(91400.,148000.,height);
       if(climb<.035||land.Complete)climb=0.;
       cruise=35.+67.*JadeField::Ease(32.,559.,height);
       const bool neutral=!c.Slow&&FMath::Abs(c.Throttle)<.04&&FMath::Abs(c.Pitch)<.04;
       if(neutral&&height>464.&&!land.Complete){
          c.Throttle=1.;
          if(height>935.)c.Boost=true;
       }
    }else{
       climb=FMath::Clamp((18.+level-p.Z)*.036,-.3,.46);
    }
 }
 // The player always owns either axis while using it. The guide never
 // fights braking, rebasing, entering a turn, or exploring in free flight.
 const bool heldBearing=!PairOwns26&&Adapt&&Filter.Source==Reins::ESource::Head&&Filter.Glance>.464&&FMath::Abs(Frame.Head.Yaw)>17.;
 if(!heldBearing&&FMath::Abs(c.Steer)<.04)c.Steer=x<1220.?target:FMath::Clamp(FMath::UnwindDegrees(-d.Yaw)*.037,-.41,.41);
 if(FMath::Abs(c.Pitch)<.04)c.Pitch=climb;
 if(!c.Slow&&FMath::Abs(c.Throttle)<.04)c.Throttle=FMath::Clamp((cruise-d.Desired)*.18,-.73,.81);
 if(land.Complete&&!Journey&&x>1070.&&FMath::Abs(d.Rider.Throttle)<.15){c.Throttle=0.;c.Slow=true;}
}
void ALongqiXR::DrawPortable(double dt){
 auto& d=*Spirit;auto& land=*Scenery;
 land.LocalSpace=d.SpacePath.Basis.Inverse();
 land.ArcTravel=d.SpacePath.Arc;
 land.Remote=d.SpacePath.Remote;
 land.WorldRadial=d.SpacePath.RadiusVector;
 land.LocalOffset=JadeField::DrawOrigin(d.Head);
#if WITH_EDITOR
 // QA only. Match the coordinates and lens from the desktop island survey.
 // Use the local water datum so the altitude above each inlet is unchanged.
 const bool study=Checking&&Simulate&&Atlas&&FParse::Param(FCommandLine::Get(),TEXT("SpaceStudy"));
 FVector surveyPoint;
 FRotator surveyLook=FRotator::ZeroRotator;
 if(study){
    surveyPoint=FVector::ZeroVector;
    FParse::Value(FCommandLine::Get(),TEXT("XRAtX21="),surveyPoint.X);
    FParse::Value(FCommandLine::Get(),TEXT("XRAtY21="),surveyPoint.Y);
    FParse::Value(FCommandLine::Get(),TEXT("XRAtZ21="),surveyPoint.Z);
    FParse::Value(FCommandLine::Get(),TEXT("XRAzim21="),surveyLook.Yaw);
    FParse::Value(FCommandLine::Get(),TEXT("XRLook21="),surveyLook.Pitch);
    surveyPoint.Z+=JadeField::Water(surveyPoint.X,surveyPoint.Y);
    Lens->SetWorldLocation((surveyPoint-land.LocalOffset)*100.);
 }
#endif
 const FVector eye=Lens->GetComponentLocation()*.01+land.LocalOffset;
 const double x=d.Head.X,z=d.Head.Z;
 if(land.Moon33){
    Under=false;
    land.DrawMoon33(eye,d.Head,PilotTime);
#if WITH_EDITOR
    if(Checking&&Simulate){
       double tilt=0.,side=0.;
       if(FParse::Value(FCommandLine::Get(),TEXT("XRLook21="),tilt)){
          FParse::Value(FCommandLine::Get(),TEXT("XRSide21="),side);
          Lens->SetWorldRotation(FRotator(tilt,d.Yaw+side,0.));
       }
       if(CheckFrame%72==0){
          const double radar=d.Head.Z-JadeField::Bed(x,d.Head.Y);
          const double floor=eye.Z-JadeField::Bed(eye.X,eye.Y);
          if(d.Head.ContainsNaN()||eye.ContainsNaN()||floor<.1||radar<1.||d.Sub>.01)AnyFailed=true;
          UE_LOG(LogTemp,Display,TEXT("XR_MOON_RIDE33 f=%d ground=%.2f eyes=%.2f speed=%.1f range=%.1f"),CheckFrame,radar,floor,d.Speed,(d.Head-CheckStart).Size());
       }
    }
#endif
    return;
 }
 const double stage=Cape::LQ::Datum(eye);
 const double crest=stage>0.?stage:JadeField::Tide(eye.X,eye.Y,GetWorld()->GetTimeSeconds());
 const bool wet=eye.Z<crest+(Under?.27:-.20)&&Cape::LQ::LocalBed(eye)<crest-.09;
 if(wet!=Under){
    Under=wet;Feedback(true);
    if(wet)land.DiveAt=PilotTime;
    else if(land.DiveAt>0.)land.FlyAt=PilotTime;
    UE_LOG(LogTemp,Display,TEXT("XR_CROSS t=%.2f wet=%d eye=%.3f water=%.3f"),PilotTime,wet,eye.Z,crest);
 }
 if(FlightSound){
    const auto site=JadeField::Site(d.Head.X,d.Head.Y);
    HearPassages(eye,crest,wet,1.e9,Atlas?2:1,site.Tree/255.f,site.Shade/255.f);
 }
 FName here=TEXT("River");
 const double low=Cape::MatchFlight104()?Cape::CloudBase:Cape::RideCloudBase,high=Cape::MatchFlight104()?Cape::CloudTop:Cape::RideCloudTop,edge=87000.;
 if(land.SurveyMode&&PilotTime-land.TraceTime>=1.){
    land.TraceTime=PilotTime;
    UE_LOG(LogTemp,Display,TEXT("XR_ASCENT t=%.3f x=%.1f y=%.1f h=%.1f vz=%.1f pitch=%.2f speed=%.1f arc=%.8f dtan=%.6f coast=%d sub=%.8f remote=%d"),
       PilotTime,x,d.Head.Y,z,d.VelocityZ,d.Tilt,d.Speed,land.ArcTravel,d.SpacePath.Rate,
       int(d.SpacePath.FreeOrbit),d.SpacePath.FromHome,int(land.Remote));
 }
 if(d.Mode==Eastern::ETravel::Swim&&!Under&&FMath::Abs(d.Head.Z-stage)<2.4){
    if(land.SkimTime==0.&&Checking)UE_LOG(LogTemp,Display,TEXT("XR_SKIM t=%.2f x=%.2f eye=%.2f head=%.2f"),PilotTime,x,eye.Z-stage,d.Head.Z-stage);
    land.SkimTime+=dt;
 }
 if(Under){
    here=TEXT("Underwater");Seen|=4;
 }else if(land.FlyAt>0.&&PilotTime-land.FlyAt<2.65){here=TEXT("Breach");Seen|=8;}
 else if(z>=edge&&(!Journey||d.SpacePath.FreeOrbit||land.Complete)){here=TEXT("Orbit");Seen|=32;}
 else if(z>=30000.)here=TEXT("Insertion");
 else if(z>=11000.)here=TEXT("Stratosphere");
 else if(z>high)here=TEXT("Ascent");
 else if(z>low){here=TEXT("Cloud");Seen|=16;}
 else if(Atlas&&Journey){
    const double along=-(x-1380.)*.8660254037844386-(d.Head.Y-620.)*.5;
    if(d.Mode==Eastern::ETravel::Dive||d.Glide<0||(along>1120.&&along<1590.&&d.Tilt< -19.)){here=TEXT("Dive");Seen|=2;}
    else if(along<335.)here=TEXT("Launch");
    else if(along<775.){here=TEXT("Pools");Seen|=64;}
    else if(along<1610.){here=TEXT("Lake");Seen|=1;}
    else here=TEXT("Island");
 }
 else if(Atlas)here=TEXT("Island");
 else if(x< -585.)here=TEXT("Launch");
 else if(x< -165.){here=TEXT("Pools");Seen|=64;}
 // Surface swimming can start a dive without an airborne plunge.
 // Count the descending head while the tracked eyes are still dry.
 else if(d.Tilt< -19.||d.Glide<0||(d.Mode==Eastern::ETravel::Dive&&d.VelocityZ<-.44&&z<stage+1.65)){
    here=TEXT("Dive");Seen|=2;
 }
 else if(x>1080.)here=TEXT("Sea");
 else Seen|=1;
 if(here!=Segment){
    Segment=here;SegmentTime=PilotTime;
    UE_LOG(LogTemp,Display,TEXT("XR_PHASE %s t=%.2f x=%.2f h=%.2f"),*here.ToString(),PilotTime,x,z);
    if(Checking&&WantCapture)Snap(CheckFrame);
 }
 if((!Atlas||Journey)&&!land.Complete&&(Journey?(Seen&127)==127:(x>=968.&&(Seen&15)==15))){
    land.Complete=true;land.EndAt=PilotTime;LapNumber++;
    UE_LOG(LogTemp,Display,TEXT("XR_FINISH level=%s t=%.2f steps=%d surface_seconds=%.2f"),*GetWorld()->GetMapName(),PilotTime,Seen,land.SkimTime);
#if PLATFORM_ANDROID
    if(Record&&FParse::Param(FCommandLine::Get(),TEXT("SpaceProof")))SaveTimings();
#endif
    if(TourTest&&land.SkimTime<(Journey?8.:3.)&&FParse::Param(FCommandLine::Get(),TEXT("XRRequireSkim"))){
       AnyFailed=true;UE_LOG(LogTemp,Error,TEXT("XR_CHECK_FAIL skim_too_short"));
    }
 }
 if(LoopRoute&&Guided&&land.Complete&&PilotTime>land.EndAt+(Journey?18.:1.4))AutoRepeat=true;
 if(Simulate&&Journey&&(!Atlas?z>48.&&x>1000.:z>1050.)&&!FParse::Param(FCommandLine::Get(),TEXT("XRLevelEyes"))){
    // Only turn the virtual test rig. The real headset always controls gaze.
    const double rise=JadeField::Ease(120.,1840.,z);
    const double glance=JadeField::Ease(3150.,9920.,z);
    const double space=JadeField::Ease(8700.,72000.,z);
    const double tilt=JadeField::Ease(27800.,146000.,z);
    const double look=20.*rise-41.*glance-11.*space+17.*tilt; 
    Lens->SetRelativeRotation(FRotator(look*(Atlas?JadeField::Ease(1050.,1950.,z):1.),7.*rise+48.*glance+52.*space-19.*tilt,0.));
 }
 if(Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRRiverBank"))){
    Lens->SetRelativeRotation(FRotator(-12.,47.,0.));
 }
 if(Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRSeeNose")))Lens->SetRelativeRotation(FRotator(-34.,0.,0.));
 if(Simulate&&Atlas&&SpawnPoint==5)Lens->SetRelativeRotation(FRotator(-32.,-106.,0.));

 if(Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRGlobeDown")))Lens->SetRelativeRotation(FRotator(-80.,.0,.0));
 if(Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRLookUp")))Lens->SetRelativeRotation(FRotator(51.,-26.,.0));
 if(Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRLookBack"))){
    Lens->SetRelativeRotation(FRotator(-14.,161.,0.));
 }
#if WITH_EDITOR
 if(Checking&&Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRSeatTest"))){
    const bool left=CheckFrame>=826&&CheckFrame<899,right=CheckFrame>=899&&CheckFrame<972;
    Lens->SetRelativeLocationAndRotation(FVector(0.,left?-43.:right?43.:0.,0.),FRotator(left||right?-66.:0.,left?-39.:right?39.:0.,0.));
    if(CheckFrame%12==0)UE_LOG(LogTemp,Display,TEXT("XR_SADDLE f=%d yaw=%.3f pitch=%.3f neck=%.3f nod=%.3f seat=%.3f rise=%.3f roll=%.3f lateral=%.2f"),
       CheckFrame,d.Yaw,d.Tilt,d.Ride.Skull.Rotator().Yaw,d.Ride.Skull.Rotator().Pitch,d.Ride.Heading,d.Ride.Elevation,Seat->GetRelativeRotation().Roll,Lens->GetRelativeLocation().Y);
    if(WantCapture&&CheckFrame%48==30)Snap(CheckFrame);
 }
 if(Checking&&Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRHeadSweep19"))){
    // Fixed trajectory, eye turns only. Solar centre, grazing Earth, nadir,
    // deep field, neck and whiskers. No such override exists in the APK.
    FRotator solar=land.LocalSpace.RotateVector((JadeField::Island()?FVector(.34,.706,.628):FVector(.817,-.447,.4)).GetSafeNormal()).Rotation();
    solar.Yaw-=d.Yaw;
    const FRotator samples[]={FRotator(8.,60.,0.),FRotator(-9.,60.,0.),FRotator(-24.,60.,0.),
        FRotator(-70.,-152.,0.),FRotator(65.,56.-d.Yaw,0.),solar,FRotator(-35.,0.,0.),
        FRotator(-34.,151.,0.),FRotator(0.,0.,0.)};
    Lens->SetRelativeRotation(samples[FMath::Clamp((CheckFrame-40)/24,0,8)]);
    if(WantCapture&&CheckFrame>=58&&CheckFrame<260&&(CheckFrame-58)%24==0)Snap(CheckFrame);
 }
 if(Checking&&Simulate&&Atlas){
    int test=0;FParse::Value(FCommandLine::Get(),TEXT("XRView21="),test);
    if(test>0){
       double look=0.,az=0.;
       FParse::Value(FCommandLine::Get(),TEXT("XRLook21="),look);
       FParse::Value(FCommandLine::Get(),TEXT("XRSide21="),az);
       Lens->SetRelativeRotation(FRotator(look,az,0.));
#if WITH_EDITOR
       if(study){
          float field=68.f;FParse::Value(FCommandLine::Get(),TEXT("StudyField="),field);
          Lens->SetFieldOfView(field);Lens->SetWorldRotation(surveyLook);
          if(CheckFrame==96||CheckFrame==166)
             UE_LOG(LogTemp,Display,TEXT("SPACE_COMPARE f=%d xyz=%.4f,%.4f,%.4f datum=%.4f yaw=%.4f pitch=%.4f fov=%.4f err=%.6f"),
                CheckFrame,eye.X,eye.Y,eye.Z,JadeField::Water(eye.X,eye.Y),Lens->GetComponentRotation().Yaw,
                Lens->GetComponentRotation().Pitch,Lens->FieldOfView,(eye-surveyPoint).Size());
       }
#endif
       if(WantCapture&&(CheckFrame==96||CheckFrame==166||CheckFrame==258||CheckFrame==408||CheckFrame==592))Snap(CheckFrame);
    }
 }
 if(Checking&&Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRSpine27")))
    Lens->SetRelativeRotation(FRotator(-23.,174.,0.));
 if(Checking&&Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRColumn22"))){
    const double h22=d.Head.Z;
    const int group22=CheckFrame/84;
    // Test mode only. Capture different altitudes in one process,
    // with a level HMD and world rotation independent of the flight path.
    const FRotator view22[]={FRotator(0.,0.,0.),FRotator(-36.,16.,0.),FRotator(52.,-17.,0.)};
    Lens->SetRelativeRotation(view22[(CheckFrame/28)%3]);
    if(WantCapture&&CheckFrame%28==22){
       UE_LOG(LogTemp,Display,TEXT("XR_COLUMN22 f=%d set=%d h=%.2f"),CheckFrame,group22,h22);
       Snap(CheckFrame);
    }
 }
#endif
 // World-space wake follows the simulated nose, never the eyes.
 const FVector nose=d.Head-land.LocalOffset;
 const FVector axis=FRotator(0.,d.Yaw,0.).Vector();
 const double strength=JadeField::Ease(3.6,.84,FMath::Abs(z-JadeField::Water(x,d.Head.Y)))*
     JadeField::Ease(5.,32.,d.Speed)*(1.-land.WaterTint);
 for(auto* mat:{land.Swell,land.Inland21,land.OuterWater}){
    mat->SetVectorParameterValue(TEXT("Keel"),FLinearColor(float(nose.X),float(nose.Y),float(strength),1.f));
    mat->SetVectorParameterValue(TEXT("Course"),FLinearColor(float(axis.X),float(axis.Y),float(FMath::Min(d.Speed,90.)),1.f));
 }

 land.Look=Lens->GetForwardVector();
 land.Prediction22=axis*FMath::Clamp(d.Speed*1.78,0.,192.)*FMath::Max(.0,FMath::Cos(FMath::DegreesToRadians(d.Tilt)));
 if((Record||Checking)&&CheckFrame%120==27)
    UE_LOG(LogTemp,Display,TEXT("XR_TRAVEL22 t=%.3f phase=%s guided=%d calm=%d mode=%d speed=%.2f z=%.2f x=%.2f y=%.2f eye_pitch=%.2f grade=%d"),
       PilotTime,*Segment.ToString(),d.Ride.Guided22,LowMotion22,int(d.Mode),d.Speed,d.Head.Z,d.Head.X,d.Head.Y,d.Ride.Elevation,land.Grade22);
 if(Record&&CheckFrame%96==47)UE_LOG(LogTemp,Display,TEXT("XR_CULL20 phase=%s visible=%d/%d skinned=%d/%d active_faces=%d/%d"),
    *Segment.ToString(),d.PoseRegions,d.Train.Num(),d.PoseVerts,d.MobileVerts,d.PoseFaces,d.MobileFaces);
 if(land.Atlas)land.UpdateCourt32(d,eye,false);
 double weatherTime=PilotTime;
#if !UE_BUILD_SHIPPING
 if(CheckFrame==152&&SpaceQA::Inventory())SpaceQA::Textures();
 if(CheckFrame%120==74&&(Record||SpaceQA::Paired()||Checking))SpaceQA::Pool(CheckFrame);
 if(SpaceQA::Paired()){
    weatherTime=7.;land.FreezeWeatherQA=true;land.Grade22=2;
    land.SkipWeatherQA=(SpaceQA::Phase(CheckFrame)&1)!=0;
 }
#if WITH_EDITOR
 if(Checking&&SpaceQA::NoDeck())land.SkipWeatherQA=true;
#endif
#endif
 land.Render(eye,d.Yaw,weatherTime,dt,Under);
#if WITH_EDITOR
 // Magnify the real sky shader for material inspection only. The live
 // headset receives its native projection and the orbital angular radius.
 if(Checking&&Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRLunar27"))){
    Lens->SetWorldRotation(land.LunaDir27.Rotation());Lens->SetFieldOfView(12.f);
 }
#endif
 if(!land.SkipFX)land.Effects(d,weatherTime);
#if !UE_BUILD_SHIPPING
 if(SpaceQA::Paired()&&CheckFrame%SpaceQA::Frames==SpaceQA::Hold)
    UE_LOG(LogTemp,Display,TEXT("XR_PLATE id=%d h=%.0f actual=%.2f excluded=%d pass=%d quality=%d eye=(%.1f,%.1f,%.2f) frame=%d"),
       SpaceQA::Phase(CheckFrame),d.Head.Z,eye.Z,land.SkipWeatherQA,
       !land.SkipWeatherQA&&land.Sheets&&land.Sheets->IsVisible(),land.Grade22,eye.X,eye.Y,eye.Z,CheckFrame);
#endif
 if(Checking&&WantCapture&&(!Atlas||Journey)&&((z>105.&&(Atlas||x>1060.)&&CheckFrame%432==0)||(CheckFrame==4340||CheckFrame==4572||CheckFrame==4860)||(CheckFrame==368||CheckFrame==824||CheckFrame==1320||CheckFrame==2002||CheckFrame==2222||CheckFrame==2440||CheckFrame==3150||
     (Journey&&(CheckFrame==2780||CheckFrame==3370||CheckFrame==3793||CheckFrame==4304||CheckFrame==5047||CheckFrame==5757||CheckFrame==6302)))))Snap(CheckFrame);
}
void ALongqiXR::StopPortable(){
 if(Scenery){Scenery->End();Scenery.Reset();}
 JadeField::Discard();
}
