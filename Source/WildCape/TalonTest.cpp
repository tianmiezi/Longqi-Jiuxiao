#include "Cape.h"
#include "CapeField.h"
#include "DragonClaw.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// The same input and deform pass as play. Only the lens is moved so
// that the leading toe, palm and shoulder remain large enough to read.
void AExplorer::StudyTalons(APlayerController* pc){
 using namespace Eastern;
 auto& d=*Spirit;
 const int shot=d.Shot,t=d.Frame;
 constexpr int warm=18,span=90;
 const bool ground=shot==2,water=shot>=3,rear=shot==1||shot==5;
 if(!t){
    GotoView(1);
    if(ground){d.Bookmark(5);d.Speed=d.Desired=3.28;}
    else if(water){d.Bookmark(shot==3?2:3);if(shot!=3){d.DiveDepth=7.4;d.Head.Z=-7.4;d.Prime();}}
    else {d.Place({-185.,-113.,151.},60.,-.6);d.Cut(0);}
    Sun->GetOwner()->SetActorRotation(FRotator(ground?-43.:water?-54.:-27.,ground?248.:water?247.:279.,0.));
    MinCurl=MinRack=LoSole=1.;MaxCurl=MaxSlide=PeakLift=0.;MaxRack=HiSole=-2.;Contacts=0;
 }
 auto key=[&](FKey code,int on,int off){
    if(t==on||t==off)pc->InputKey(FInputKeyEventArgs::CreateSimulated(code,t==on?IE_Pressed:IE_Released,t==on?1.f:0.f));
 };
 if(shot==0)key(EKeys::A,38,59);
 if(shot==1)key(EKeys::LeftShift,38,76);
 if(ground)key(EKeys::W,82,85);
 auto previous=d.Feet[rear?3:1];
 d.Tick(pc,1./30.);
 auto& paw=d.Feet[rear?3:1];
 if(t>=warm){
    MinCurl=FMath::Min(MinCurl,paw.Curl);MaxCurl=FMath::Max(MaxCurl,paw.Curl);
    MinRack=FMath::Min(MinRack,paw.Rack);MaxRack=FMath::Max(MaxRack,paw.Rack);
    if(ground){
       double clearance=paw.Wrist.Z-Cape::Height(paw.Wrist.X,paw.Wrist.Y)-FDragonDigit::Sole;
       PeakLift=FMath::Max(PeakLift,clearance);
       if(paw.Set&&previous.Set&&paw.Stride<.53&&paw.Stride>.035){
          ++Contacts;
          MaxSlide=FMath::Max(MaxSlide,FVector::Dist(previous.Wrist,paw.Wrist));
          double bed=10.;
          for(int i=0;i<d.Scales.Bind.Num();i++){
             int code=d.Scales.Bind[i].Control;
             if((code<13||code>=18)&&code!=FDragonDigit::Palm+1)continue;
             FVector p=d.Head+d.Scales.Position[i]*.01;
             if(p.Z>paw.Wrist.Z-.33)continue;
             bed=FMath::Min(bed,p.Z-Cape::Height(p.X,p.Y));
          }
          LoSole=FMath::Min(LoSole,bed);HiSole=FMath::Max(HiSole,bed);
       }
    }
 }
 const auto& joint=d.Joints[rear?int(d.Hind*8):52];
 double u=FMath::Clamp((t-warm)/double(span),0.,1.);
 FVector mount=d.Head+joint.P,up=FVector::UpVector;
 FVector back=mount+joint.R*1.42-joint.U*(rear?1.53:1.81);
 FVector center=FMath::Lerp(back,paw.Wrist,ground?.17:water?.26:.38);
 FVector delta=joint.R*5.+joint.F*(4.2-2.85*u)+up*(1.95-.69*u);
 double fov=44.;
 if(shot==0){center+=joint.F*.21-joint.U*.35;delta*=.94;fov=49.;}
 if(shot==1){center-=joint.F*1.16;delta=joint.R*8.8-joint.F*(.8+2.6*u)+up*1.86;fov=48.;}
 if(ground){
    center.Z=Cape::Height(center.X,center.Y)+1.15;
    delta=joint.R*6.84+joint.F*(2.4-3.3*u)+up*.91;fov=48.;
 }
 if(water){
    delta=joint.R*(shot==3?8.3:6.92)+joint.F*(shot==3?6.5:4.4-3.1*u)-up*(shot==3?1.54:1.07);
    center+=up*(shot==3?1.21:.65);
    if(shot==3)center+=joint.F*2.;
    if(shot==4)center+=joint.F*.27-joint.U*.253;
    fov=51.;
 }
 FVector eye=center+delta;
 Lens->SetWorldLocationAndRotation(eye*100.,(-delta).Rotation());
 Lens->SetFieldOfView(fov);Waterline();
 if(t>=warm&&(TalonFilm||(t-warm)%11==0)){
    FString path=FPaths::ProjectSavedDir()/(TalonFilm?TEXT("TalonReel"):TEXT("Talons"));
    auto file=FPaths::ConvertRelativePathToFull(path/FString::Printf(TEXT("Spirit-%04d.png"),d.Captures+(TalonFilm?0:1)));
    FScreenshotRequest::RequestScreenshot(file,false,false);++d.Captures;
 }
 if(++d.Frame==warm+span){
    if(ground&&(d.Mode!=ETravel::Walk||Contacts<18||MaxSlide>.06||LoSole<-.10||HiSole>.06||PeakLift<.6))++BadKeys;
    if(water&&(d.Mode!=(shot==3?ETravel::Swim:ETravel::Dive)||MaxCurl-MinCurl<.38||MaxRack-MinRack<.18))++BadKeys;
    if(!water&&!ground&&(d.Mode!=ETravel::Air||MaxCurl-MinCurl<.15))++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("TALON_PASS scene=%d mode=%d curl=%.2f..%.2f upright=%.2f..%.2f frames=%d slide=%.4f sole=%.3f..%.3f lift=%.2f failed=%d"),
        shot,int(d.Mode),MinCurl,MaxCurl,MinRack,MaxRack,Contacts,MaxSlide,LoSole,HiSole,PeakLift,BadKeys);
    d.Frame=0;
    if(++d.Shot==6){
       UE_LOG(LogTemp,Display,TEXT("TALON_DONE frames=%d failed=%d"),d.Captures,BadKeys);
       FPlatformMisc::RequestExit(false);
    }
 }
}
