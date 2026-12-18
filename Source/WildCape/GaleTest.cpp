#include "Cape.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Fixed-step replay uses the same controller, view and meshes as the packaged game.
void AExplorer::StudyGale(APlayerController* pc){
 if(FParse::Param(FCommandLine::Get(),TEXT("Slip"))){StudySlip(pc);return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("Whip"))){StudyWhip(pc);return;}
 using namespace Eastern;
 auto& d=*Spirit;
 auto& a=d.Arc;
 int t=d.Frame,shot=d.Shot;
 if(t==0&&shot==0)FParse::Value(FCommandLine::Get(),TEXT("GaleFrom="),shot);
 const int total=16;
 if(shot<0||shot>=total){FPlatformMisc::RequestExit(false);return;}
 d.Shot=shot;
 const bool cast=shot==0||shot==1||shot==14;
 const bool flight=shot<=5||shot==14;
 const bool cloudRun=shot==3&&FParse::Param(FCommandLine::Get(),TEXT("CloudPass"));
 const int laps=shot==0?1:shot==1?3:2;
 const int duration=cast?155+(laps-1)*44:shot==2?125:shot==3?370:shot==4?151:shot==5?138:
      shot==6?117:shot==13?142:GaleFilm?79:31;
 const int down=30;
 if(t==0){
    GotoView(1);
    Riding=flight;Loong->SetVisibility(flight);
    if(!flight)d.Place({-3400.,-4140.,200.},0.);
    Sun->GetOwner()->SetActorRotation(FRotator(-28.,158.,0.));
    if(shot==0)d.Bookmark(11);
    if(shot==1){d.Place({-5480.,370.,814.},73.,-3.);d.Cut(0);}
    if(shot==14){d.Place({-640.,-1120.,Cape::CloudGate},0.,8.);d.Cut(1);}
    if(shot==2){d.Place({-7294.,-9234.,371.},143.,-3.);d.Cut(0);}
    if(shot==3){d.Place({-7620.,2570.,1020.},48.,6.);d.Cut(2);}
    if(cloudRun){
       Sun->GetOwner()->SetActorRotation(FRotator(-26.,293.,0.));
       d.Place({-4890.,-1970.,5220.},12.,5.);d.Cut(0);
    }
    if(shot==4){d.Place({-22720.,12664.,1570.},145.,0.);d.Cut(2);}
    if(shot==5){d.Place({-950.,-1360.,31.},-36.,0.);d.Travel(ETravel::Swim);
       d.Swim=1.;d.Head.Z=1.14;d.Desired=d.Speed=16.;d.Prime();d.Cut(2);}
    if(shot>=7&&shot<13)Fog->SetFogDensity(.0068f);
    GaleSpeed=GaleEye=GaleTip=GaleDrift=0.;GaleLength=100.;
    GaleCrest=-999.;GaleTrough=999.;
 }
 auto hold=[&](FKey key,int start,int stop){
    if(t==start)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Pressed,1.f));
    if(t==stop)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Released,0.f));
 };
 if(cast){
    if(shot==1)hold(EKeys::A,down,down+4);
    hold(EKeys::Y,down,down+(shot==0?3:shot==1?78:24));
 }
 if(shot==2){hold(EKeys::W,20,119);hold(EKeys::LeftShift,20,119);}
 if(shot==3)hold(EKeys::T,down,down+76);
 if(cloudRun){hold(EKeys::D,218,256);hold(EKeys::A,282,307);}
 if(shot==4){hold(EKeys::W,15,37);hold(EKeys::D,41,75);hold(EKeys::A,87,138);}
 if(shot==5)hold(EKeys::W,23,61);
 bool snap=false;
 if(flight){
    const FVector old=d.BrushTip(),previous=d.Head;
    bool loose=a.Fired;
    d.Tick(pc,1./30.);
    if(!loose&&a.Fired){
       GaleTip=a.Axis|(d.BrushTip()-a.Pivot).GetSafeNormal();
       if(FMath::Abs(a.Axis|(d.BrushTip()-old).GetSafeNormal())>.18)++BadKeys;
       if((a.Launch-d.BrushTip()).Size()>.001)++BadKeys;
       UE_LOG(LogTemp,Display,TEXT("GALE_RELEASE laps=%d frame=%d align=%.8f at=%.3f range=%.1f"),a.Laps+1,t,GaleTip,a.Elapsed,a.Range);
    }
    if(t>12){
       double length=0.;
       for(int i=1;i<=d.Links;i++)length+=FVector::Dist(d.Joints[i-1].P,d.Joints[i].P);
       GaleLength=FMath::Min(GaleLength,length);
       GaleSpeed=FMath::Max(GaleSpeed,d.Speed);
       GaleEye=FMath::Max(GaleEye,a.Cam);
       if(cloudRun&&t>=down+76&&t<down+76+241){
          GaleDrift+=FVector::Dist(d.Head,previous);
          if(t==251||t==295){
             if(d.Yaw<39.||d.Speed<675.||FMath::Abs(d.Act.Live.Roll)<719.)++BadKeys;
             UE_LOG(LogTemp,Display,TEXT("CLOUD_TURN t=%d spin=%.1f yaw=%.1f speed=%.1f"),t,d.Act.Live.Roll,d.Yaw,d.Speed);
          }
       }
       if(!cloudRun&&shot==3&&d.Storm.Time>=d.Storm.End()&&d.Storm.Peak>0.&&GaleDrift==0.)GaleDrift=(d.Head-d.Storm.Launch)|d.Storm.Axis;
       if(shot==2&&t==99&&(!d.Condensation->IsVisible()||d.Vapor<.96))++BadKeys;
       if(shot==3&&(t==115||t==136)){
          const double cleared=(d.BrushTip()-d.Storm.Launch)|d.Storm.Axis;
          const bool emit=d.Condensation->IsVisible();
          if((t==115&&emit)||(t==136&&(!emit||d.Plume.Num()<48)))++BadKeys;
          UE_LOG(LogTemp,Display,TEXT("GALE_WAKE t=%d forward=%.2f trail=%d samples=%d"),t,cleared,emit,d.Plume.Num());
       }
       if(shot==5){
          GaleTrough=FMath::Min(GaleTrough,d.Head.Z);
          GaleCrest=FMath::Max(GaleCrest,d.Head.Z);
       }
    }
    snap=cast?(t==26||t==51||t==75||t==105||t==112+(laps-1)*44||t==117+(laps-1)*44||t==126+(laps-1)*44||t==140+(laps-1)*44):
       shot==3?(t==82||t==115||t==136||t==181):t==28||t==58||t==99||t==112;
 }else{
    FVector eye,look;
    double fov=77.;
    if(shot==6){
       eye=FVector(-4160.,453.,6.75);look=FVector(-4280.,593.,-26.);
       snap=t==28||t==48||t==84||t==112;
    }else if(shot==13){
       eye=FVector(134.,-2190.,Cape::CloudGate-330.);look=FVector(-322.,-1120.,Cape::CloudGate-30.);
       snap=t==31||t==133;
    }else if(shot==15){
       eye=FVector(2370.,0.,59800.);look=FVector(2370.,0.,0.);fov=119.;snap=t==28;
    }else{
       const auto q=Cape::WorldIsle(shot-5);
       const FVector lateral=FRotator(0.,q.Angle+90.,0.).Vector();
       Sun->GetOwner()->SetActorRotation(FRotator(-30.,q.Angle+219.,0.));
       look=FVector(q.X,q.Y,q.H*.40);
       eye=FVector(q.X,q.Y,q.H*.59+125.)+lateral*(q.L*1.76);
       if(GaleFilm)eye+=lateral*(-t*4.);
       snap=t==28;
    }
    Lens->SetWorldLocationAndRotation(eye*100.,(look-eye).Rotation());
    Lens->SetFieldOfView(fov);
 }
 Waterline();
 if(cloudRun)snap|=t==147||t==162||t==207||t==250||t==284||t==315||t==349;
 if(GaleFilm?t>=20:snap){
    FString path=FPaths::ProjectSavedDir()/(GaleFilm?TEXT("GaleReel"):TEXT("Gale"));
    if(cloudRun){
       path=FPaths::ProjectSavedDir()/(GaleFilm?TEXT("HighPassFilm"):TEXT("HighPass"));
       if(!d.Captures)IFileManager::Get().MakeDirectory(*path,true);
    }
    FString file=FPaths::ConvertRelativePathToFull(path/FString::Printf(TEXT("Spirit-%04d.png"),GaleFilm?d.Captures:shot*1000+t));
    FScreenshotRequest::RequestScreenshot(file,false,false);++d.Captures;
 }
 if(++d.Frame==duration){
    if(flight&&GaleLength<d.Length-.12)++BadKeys;
    if(cast&&(GaleTip<.99999||a.Laps+1!=laps||(shot==0?GaleEye>0.:GaleEye<.99)))++BadKeys;
    if(shot==2&&(GaleSpeed<FCloudDragon::MaxRun-3.||GaleSpeed>FCloudDragon::MaxRun+1.))++BadKeys;
    if(shot==3&&(GaleSpeed<679.||GaleDrift<4800.))++BadKeys;
    if(shot==5&&(GaleCrest-GaleTrough<.4||d.Mode!=ETravel::Swim))++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("GALE_SHOT id=%d length=%.3f peak=%.2f cam=%.2f dash=%.1f bob=%.2f failed=%d"),shot,GaleLength,GaleSpeed,GaleEye,GaleDrift,shot==5?GaleCrest-GaleTrough:0.,BadKeys);
    d.Frame=0;d.Shot++;
    int last=total-1;
    FParse::Value(FCommandLine::Get(),TEXT("GaleThrough="),last);
    if(shot>=last||d.Shot>=total){
       UE_LOG(LogTemp,Display,TEXT("GALE_DONE failed=%d frames=%d"),BadKeys,d.Captures);
       FPlatformMisc::RequestExit(false);
    }
 }
}
