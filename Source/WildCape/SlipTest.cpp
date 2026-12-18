#include "Cape.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Full input path, fixed timestep. -GaleCheck -Slip tests flight and
// visibility. -GaleFilm -Slip records the same action without debug overlays.
void AExplorer::StudySlip(APlayerController* pc){
 using namespace Eastern;
 auto& d=*Spirit;
 const int t=d.Frame;
 if(!t&&!d.Shot)FParse::Value(FCommandLine::Get(),TEXT("GaleFrom="),d.Shot);
 const int i=d.Shot;
 const bool trace=FParse::Param(FCommandLine::Get(),TEXT("WakeStudy"))&&i==0;
 const bool flying=i<=4;
 const int total=i==0?418:i==1?146:i==2?95:i==3?224:i==4?82:38;
 const auto dir=FPaths::ProjectSavedDir()/(trace?(GaleFilm?TEXT("WakeFilm"):TEXT("WakeStudy")):GaleFilm?TEXT("SlipFilm"):TEXT("Slip"));
 auto key=[&](FKey k,int down,int up){
    if(t==down)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Pressed,1.f));
    if(t==up)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Released,0.f));
 };
 if(!t){
    IFileManager::Get().MakeDirectory(*dir,true);
    GotoView(1);
    Sun->GetOwner()->SetActorRotation(FRotator(-30.,156.,0.));
    Riding=flying;Loong->SetVisibility(flying);
    if(i==0){d.Place({-7350.,-9120.,458.},151.,0.);d.Cut(2);}
    if(i==1){d.Place({-12900.,3200.,215.},114.,0.);d.Cut(0);d.Speed=d.Desired=FCloudDragon::CruiseLimit;}
    if(i==2){d.Place({-12900.,3200.,46.},114.,-26.);d.Cut(2);d.Speed=d.Desired=79.;}
    if(i==3){d.Place({-12900.,3200.,88.},114.,0.);d.Cut(2);d.Speed=d.Desired=69.;}
    if(i==4){
       d.Place({1380.,6.,194.},8.,-48.);d.Cut(1);d.Speed=d.Desired=120.;
       if(d.ClearDescent(-48.))++BadKeys;
    }
    if(!flying){
       d.ClearSlip();
       const auto m=Cape::WorldIsle(4);
       double dist=i==5?27300.:i==6?14700.:i==7?9320.:i==8?26000.:37000.;
       double z=i==8?7420.:i==9?7410.:610.;
       auto a=FRotator(0.,m.Angle+90.,0.).Vector();
       FVector centre(m.X,m.Y,0.);
       FVector eye=centre-a*dist+FVector::UpVector*z;
       FVector aim=centre+FVector::UpVector*(i==9?0.:480.);
       if(i==9)eye=FVector(2370.,0.,7410.);
       Lens->SetWorldLocationAndRotation(eye*100.,(aim-eye).Rotation());
       Lens->SetFieldOfView(i==9?91.f:70.f);
    }
    GaleCrest=GaleEye=GaleDrift=GaleTip=GaleSpeed=0.;GaleTrough=d.Head.Z;GaleLength=1.e6;
 }
 if(i==0){
    key(EKeys::W,2,245);key(EKeys::LeftShift,20,245);
    key(EKeys::D,84,107);key(EKeys::A,120,144);
 }
 // The slower air cruise reaches this patch at frame 75. Continue to
 // command a dive for 1.4 seconds after the crossing, then level off.
 if(i==1){key(EKeys::LeftShift,3,92);key(EKeys::X,21,117);}
 if(i==2||i==4)key(EKeys::W,3,total-5);
 if(i==3&&t>=12&&t<18)pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,-95.f,1));
 const double oldZ=d.Head.Z;
 const auto oldMode=d.Mode;
 if(flying)d.Tick(pc,1./30.);
 // Keep the air mass in view while the player flies out of shot.
 if(trace&&t>=153){
    if(t<=245){
       const FVector ahead=FRotator(0.,d.Yaw,0.).Vector();
       HoldPoint=d.Head-ahead*333.;
       PriorHead=HoldPoint+(FVector::UpVector^ahead)*535.+FVector::UpVector*176.-ahead*155.;
    }
    Lens->SetWorldLocationAndRotation(PriorHead*100.,(HoldPoint-PriorHead).Rotation());
    Lens->SetFieldOfView(72.f);
    d.RenderSlip();
 }
 Waterline();
 if(flying){
    GaleSpeed=FMath::Max(GaleSpeed,d.Speed);
    GaleTrough=FMath::Min(GaleTrough,d.Head.Z);
    if(i==0){
       if(t<34&&d.Condensation->IsVisible())++BadKeys;
       if(t==90||t==145){
          if(!d.Condensation->IsVisible()||d.Plume.Num()<48)++BadKeys;
          if(d.Plume.Num()){
             double length=(d.BrushTip()-d.Plume[0].At).Size();
             double headClear=1.e6;
             for(const auto& point:d.Plume)headClear=FMath::Min(headClear,(point.At-d.Head).Size());
             if(length<132.||headClear<57.)++BadKeys;
             UE_LOG(LogTemp,Display,TEXT("PLUME_TEST t=%d run=%.1f headClear=%.1f samples=%d"),t,length,headClear,d.Plume.Num());
          }
       }
       if(t>=245&&d.Condensation->IsVisible())GaleDrift=(t-245)/30.;
       if(t==244){
          double span=0.;
          for(int j=1;j<d.Plume.Num();j++)span+=FVector::Dist(d.Plume[j].At,d.Plume[j-1].At);
          const double trail=FCloudDragon::MaxRun*FCloudDragon::PlumeLife;
          if(span<.93*trail||span>1.084*trail)++BadKeys;
          UE_LOG(LogTemp,Display,TEXT("PLUME_PATH metres=%.1f seconds=%.3f"),span,d.Plume.Num()?d.Clock-d.Plume[0].Born:0.);
       }
       if(t==244||t==275||t==335||t==380||t==389||t==395||t==404){
          double oldest=d.Plume.Num()?d.Clock-d.Plume[0].Born:0.;
          int peak=0;
          if(d.Condensation->IsVisible()){
             if(const auto* fog=d.Condensation->GetProcMeshSection(0))
                for(const auto& v:fog->ProcVertexBuffer)peak=FMath::Max(peak,int(v.Color.G));
          }
          if(oldest>5.001||(t<=380&&peak==0)||(t==244&&oldest<4.95))++BadKeys;
          if(t==404&&(!d.Plume.IsEmpty()||d.Condensation->IsVisible()))++BadKeys;
          UE_LOG(LogTemp,Display,TEXT("PLUME_FADE t=%d after=%.3f oldest=%.3f points=%d peak=%d"),t,(t-245)/30.,oldest,d.Plume.Num(),peak);
       }
    }else{
       if(d.Mode==ETravel::Swim||d.Mode==ETravel::Approach)++BadKeys;
       if(oldMode==ETravel::Air&&d.Mode==ETravel::Dive){
          ++GaleCrest;
          UE_LOG(LogTemp,Display,TEXT("CROSS_HEAD id=%d t=%d z=%.2f pitch=%.2f speed=%.1f dz=%.3f"),i,t,d.Head.Z,d.Tilt,d.Speed,d.Head.Z-oldZ);
          if(d.Tilt> -29.||d.Head.Z>=oldZ||d.Speed<.8*d.EntrySpeed)++BadKeys;
       }
       if((i==1||i==3)&&FMath::Abs(Lens->GetComponentLocation().Z)<2300.)
          UE_LOG(LogTemp,Display,TEXT("DIVE_TRACK id=%d t=%d z=%.2f eye=%.2f speed=%.2f pitch=%.2f wet=%d"),i,t,d.Head.Z,Lens->GetComponentLocation().Z*.01,d.Speed,d.Tilt,int(Submerged));
       if(d.EntryPitch<0.)GaleTip=FMath::Max(GaleTip,-d.EntryPitch);
       if(d.Head.Z<3.&&oldZ> -1.)GaleLength=FMath::Min(GaleLength,oldZ-d.Head.Z);
       if(t>5&&d.Head.Z<Cape::Height(d.Head.X,d.Head.Y)+1.68)++BadKeys;
       if(Submerged)GaleEye=1.;
    }
 }else if(t==25){
    if(!Haze||!HiddenLand||HiddenLand>=Terrain.Num())++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("KITE_RANGE id=%d z=%.1f near=%.1f far=%.1f hidden=%d fading=%d all=%d"),i,Lens->GetComponentLocation().Z*.01,SightBand.R,SightBand.G,HiddenLand,FadingLand,Terrain.Num());
 }
 const bool still=i==0?(t==18||t==80||t==107||t==139||t==244||t==275||t==335||t==380||t==395||t==404):
    i==1?(t==69||t==73||t==74||t==75||t==76||t==77||t==78||t==79||t==90||t==118):
    i==3?(t==44||t==65||t==71||t==78||t==90||t==91||t==92||t==93||t==104||t==129||t==166||t==202):flying?t==74:t==30;
 if(GaleFilm?t>=13:still){
    auto path=dir/FString::Printf(TEXT("Wing-%04d.png"),GaleFilm?d.Captures:i*1000+t);
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(path),false,false);++d.Captures;
 }
 if(++d.Frame>=total){
    if(!i&&(GaleSpeed<FCloudDragon::MaxRun-3.||GaleSpeed>FCloudDragon::MaxRun+1.||GaleDrift<4.82||GaleDrift>5.22))++BadKeys;
    if((i==1||i==3)&&(GaleCrest!=1||GaleTip<31.9||!GaleEye||GaleTrough> -6.||GaleLength<=0.||d.Mode!=ETravel::Dive))++BadKeys;
    if((i==1&&GaleTrough> -40.)||(i==3&&GaleTrough> -14.))++BadKeys;
    if((i==2||i==4)&&(GaleCrest||GaleEye||GaleTrough<4.8))++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("KITE_SHOT id=%d peak=%.2f after=%.3f entries=%.0f pitch=%.2f low=%.2f drop=%.3f wet=%.0f bad=%d"),
           i,GaleSpeed,GaleDrift,GaleCrest,GaleTip,GaleTrough,GaleLength,GaleEye,BadKeys);
    d.Frame=0;++d.Shot;
    int last=9;
    FParse::Value(FCommandLine::Get(),TEXT("GaleThrough="),last);
    if(i>=last||i>=9){
       UE_LOG(LogTemp,Display,TEXT("KITE_DONE frames=%d bad=%d"),d.Captures,BadKeys);
       FPlatformMisc::RequestExit(false);
    }
 }
}
