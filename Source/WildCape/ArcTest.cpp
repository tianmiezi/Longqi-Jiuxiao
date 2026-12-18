#include "Cape.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

void AExplorer::StudyArc(APlayerController* pc){
 using namespace Eastern;
 auto& d=*Spirit;auto& a=d.Arc;
 if(FParse::Param(FCommandLine::Get(),TEXT("ArcRates"))){
    // Independent high and low cadence checks, including a pitch
    // change and an irregular frame interval. Run without sound.
    constexpr int rates[]={20,24,30,60,90,120,0};
    constexpr double pitch[]={0.,-21.,13.,0.,26.,-34.,4.};
    for(int n=0;n<7;n++){
       d.Place({-620.,-1120.,715.},13.,pitch[n]);
       d.BeginSlice((n%3)-1);a.Held=false;
       double dot=-1.,speed=0.,error=99.,angle=99.;
       for(int j=0;j<500&&a.Flying&&!a.Fired;j++){
          double dt=rates[n]?1./rates[n]:(j%2==0?.049:.012);
          auto prev=d.BrushTip();
          double elapsed=a.Time;
          d.Integrate({},dt);
          if(a.Time<2.69)continue;
          d.Pose();d.PrepareWave();
          if(a.Fired){
             const auto v=d.BrushTip()-prev;
             speed=v.Size()/FMath::Max(.00001,a.Time-elapsed);
             dot=a.Axis|(d.BrushTip()-a.Pivot).GetSafeNormal();
             if(FMath::Abs(a.Axis|v.GetSafeNormal())>.18)++BadKeys;
             error=(d.BrushTip()-a.Launch).Size();
             angle=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(a.Axis|FRotator(pitch[n],13.,0.).Vector(),-1.,1.)));
          }
       }
       if(dot<.99999||speed<105.||error>.001||angle>8.)++BadKeys;
       UE_LOG(LogTemp,Display,TEXT("CIRRUS_RATE hz=%d match=%.8f speed=%.2f offset=%.5f pitch=%.1f deviation=%.3f failed=%d"),rates[n],dot,speed,error,pitch[n],angle,BadKeys);
    }
    UE_LOG(LogTemp,Display,TEXT("CIRRUS_RATES_DONE cases=7 failed=%d"),BadKeys);
    FPlatformMisc::RequestExit(false);return;
 }
 int t=d.Frame,shot=d.Shot;
 constexpr int warm=29,down=49;
 bool water=shot==0;
 int span=water?198:225;
 if(t==0){
    GotoView(1);
    if(shot<2){
       d.Bookmark(11+shot);
       Sun->GetOwner()->SetActorRotation(FRotator(-31.,156.,0.));
    }else{
       d.Place({-790.,1114.,Cape::CloudTop+320.},136.,-17.);d.Cut(1);
       Sun->GetOwner()->SetActorRotation(FRotator(-26.,292.,0.));
       d.Gather(1.,false);
       for(int i=0;i<105;i++)d.Integrate({},1./30.);
    }
    MaxHeadStep=MaxEyeStep=ArcCeil=ArcStill=ArcTip=ArcTwist=ArcPull=0.;
    ArcLo=10000.;MinSpine=100.;
 }
 auto press=[&](FKey key,int start,int stop){
    if(t==start)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Pressed,1.f));
    if(t==stop)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Released,0.f));
 };
 if(shot!=0)press(shot==1?EKeys::A:EKeys::D,down,down+4);
 press(EKeys::Y,down,down+3);
 if(!ArcFilm){press(EKeys::T,down+29,down+31);press(EKeys::Y,down+54,down+56);}
#if WITH_EDITOR
 // Capture the separation at quarter speed. Step the same pose, lens,
 // wave and controllers at 120 Hz, without interpolating video frames.
 if(FParse::Param(FCommandLine::Get(),TEXT("ArcSlow"))){
    if(t<down+25){d.Tick(pc,1./30.);Waterline();++d.Frame;return;}
    int k=t-down-25;
    const auto folder=FPaths::ProjectSavedDir()/TEXT("Quill120");
    const auto prev=d.BrushTip();
    const bool loose=a.Fired;
    d.Tick(pc,1./120.);Waterline();
    if(!loose&&a.Fired){
       double dot=(d.BrushTip()-a.Pivot).GetSafeNormal()|a.Axis;
       if(FMath::Abs((d.BrushTip()-prev).GetSafeNormal()|a.Axis)>.12)++BadKeys;
       if(dot<.99999||FVector::Dist(d.BrushTip(),a.Launch)>.001)++BadKeys;
       UE_LOG(LogTemp,Display,TEXT("QUILL_SEPARATE shot=%d frame=%d match=%.8f"),shot,d.Captures,dot);
    }
    if(k>=16){
       auto file=FPaths::ConvertRelativePathToFull(folder/FString::Printf(TEXT("Spirit-%04d.png"),d.Captures++));
       FScreenshotRequest::RequestScreenshot(file,false,false);
    }
    ++d.Frame;
    if(k==135){
       if(!a.Fired||a.HitSea!=water)++BadKeys;
       d.Frame=0;
       if(++d.Shot>=3){
          UE_LOG(LogTemp,Display,TEXT("QUILL_REPLAY frames=%d failed=%d"),d.Captures,BadKeys);
          FPlatformMisc::RequestExit(false);
       }
    }
    return;
 }
#endif
 press(EKeys::W,down+113,down+148);
 auto old=d.Head;FVector prior=Lens->GetComponentLocation()*.01;
 bool sent=a.Fired;
 const FVector prevTip=d.BrushTip();
 d.Tick(pc,1./30.);Waterline();
 if(t>1){
    MaxHeadStep=FMath::Max(MaxHeadStep,FVector::Distance(d.Head,old));
    MaxEyeStep=FMath::Max(MaxEyeStep,FVector::Distance(Lens->GetComponentLocation()*.01,prior));
 }
 if(t==down+6&&(!a.Flying||a.Side!=(shot==0?0.:shot==1?-1.:1.)||!d.Mist))++BadKeys;
 if(t>down+2&&t<down+103){
    double length=0.;
    for(int k=1;k<=d.Links;k++){
       auto& j=d.Joints[k];auto& last=d.Joints[k-1];
       length+=FVector::Distance(j.P,last.P);
       ArcTwist=FMath::Max(ArcTwist,FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(j.U|last.U,-1.,1.))));
       ArcLo=FMath::Min(ArcLo,d.Head.Z+j.P.Z);
    }
    MinSpine=FMath::Min(MinSpine,length);
    if(a.Flying&&a.Elapsed>.82)ArcStill=FMath::Max(ArcStill,(d.Head-a.Pivot).Size());
    ArcPull=FMath::Max(ArcPull,a.Cam);
    if(a.Flying)ArcCeil=FMath::Max(ArcCeil,d.Head.Z-a.Start.Z);
    if(d.Storm.Busy())++BadKeys;
 }
 if(!sent&&a.Fired){
    const FVector motion=d.BrushTip()-prevTip;
    const double dot=(d.BrushTip()-d.Head).GetSafeNormal()|a.Axis;
    if(FMath::Abs(motion.GetSafeNormal()|a.Axis)>.15)++BadKeys;
    ArcTip=FVector::Distance(a.Launch,d.BrushTip());
    const FVector trail=d.BrushTip()-(d.Head+d.Joints.Last().P);
    UE_LOG(LogTemp,Display,TEXT("CIRRUS_RADIAL scene=%d match=%.8f motion=%.2f quill=%.2f rel=%d"),shot,dot,motion.Size()*30.,trail.Size(),t-down);
    if(dot<.99999||motion.Size()*30.<92.||trail.Size()<6.65||FMath::Abs(a.Axis|a.Span)>.0001)++BadKeys;
 }
 if(t==down+129){
    if(!a.Fired||a.Flying||a.HitSea!=water||d.Mode!=ETravel::Air||a.Cam>.02)++BadKeys;
    if(MinSpine<d.Length-.19||ArcStill>.001||ArcPull>.001||ArcCeil<18.9||ArcTip>.02||MaxHeadStep>3.45||MaxEyeStep>6.5||ArcTwist>15.)++BadKeys;
 }
 int rel=t-down;
 if((rel==15||rel==42||rel==50)&&d.SlashAudio[0]){
    UE_LOG(LogTemp,Display,TEXT("CIRRUS_AUDIO shot=%d time=%d wind=%d ring=%d surf=%d"),shot,rel,
      int(d.SlashAudio[0]->IsPlaying()),int(d.SlashAudio[1]->IsPlaying()),int(d.SlashAudio[2]->IsPlaying()));
 }
 bool take=rel==-4||rel==18||rel==28||rel==37||rel==39||rel==40||rel==41||rel==42||rel==44||rel==47||rel==54||rel==60||rel==92||rel==128||rel==173;
 if(ArcFilm?t>=warm:take){
    FString path=FPaths::ProjectSavedDir()/(ArcFilm?TEXT("ArcReel"):TEXT("ArcFrames"));
    auto file=FPaths::ConvertRelativePathToFull(path/FString::Printf(TEXT("Spirit-%04d.png"),d.Captures+(ArcFilm?0:1)));
    FScreenshotRequest::RequestScreenshot(file,false,false);++d.Captures;
 }
 if(++d.Frame>=warm+span){
    UE_LOG(LogTemp,Display,TEXT("CIRRUS_PASS scene=%d step=%.2f eye=%.2f arc=%.2f drift=%.3f zoom=%.2f twist=%.3f spine=%.3f low=%.2f tip=%.3f wet=%d failed=%d"),shot,MaxHeadStep,MaxEyeStep,ArcCeil,ArcStill,ArcPull,ArcTwist,MinSpine,ArcLo,ArcTip,int(a.HitSea),BadKeys);
    d.Frame=0;
    if(++d.Shot>=3){
       UE_LOG(LogTemp,Display,TEXT("CIRRUS_DONE frames=%d failed=%d"),d.Captures,BadKeys);
       FPlatformMisc::RequestExit(false);
    }
 }
}


// Invoke the ordinary controller path, including both travel shortcuts.
// Only the camera is held still, so the unaffected sky/sea is a control.
namespace { constexpr int ArcFrames=443; }
void AExplorer::ExerciseArc(APlayerController* pc){
 int shot=(Frame-1)/ArcFrames,t=(Frame-1)%ArcFrames;
 auto press=[&](FKey key,int start,int stop){
    if(t==start)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Pressed,1.f));
    if(t==stop)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Released,0.f));
 };
 press(EKeys::LeftShift,5,11);press(shot?EKeys::F6:EKeys::F5,6,9);
 if(shot)press(EKeys::A,45,49);
 press(EKeys::Y,45,48);
 press(EKeys::W,163,413);
}
void AExplorer::WitnessArc(){
 int shot=(Frame-1)/ArcFrames,t=(Frame-1)%ArcFrames;
 const auto& d=*Spirit;const auto& a=d.Arc;
 if(t==19&&(FMath::Abs(d.Head.Z-(shot?Cape::CloudGate:12.))>1.||FMath::Abs(d.Head.X+650.)>64.))++BadKeys;
 if(t==65&&(!a.Flying||a.Side!=(shot?-1.:0.)))++BadKeys;
 if(t==144&&(!a.Fired||a.HitSea!=(shot==0)))++BadKeys;
 if(t==181&&(a.Flying||d.Mode!=Eastern::ETravel::Air))++BadKeys;
 if(t==437&&(a.Fired||a.Flying||d.Blade->IsVisible()))++BadKeys;
 auto from=shot?FVector(-741.,-1132.,Cape::CloudGate-3.):FVector(-558.,-907.,99.);
 auto target=shot?FVector(-278.,-1120.,Cape::CloudGate+7.):FVector(-357.,-1070.,4.);
 Lens->SetWorldLocationAndRotation(from*100.,(target-from).Rotation());
 Lens->SetFieldOfView(shot?73.:74.);
 if(t==39||t==163||t==220||t==284||t==431){
    FString path=FPaths::ProjectSavedDir()/TEXT("ArcProof");
    auto file=FPaths::ConvertRelativePathToFull(path/FString::Printf(TEXT("Spirit-%04d.png"),++Spirit->Captures));
    FScreenshotRequest::RequestScreenshot(file,false,false);
    UE_LOG(LogTemp,Display,TEXT("CIRRUS_PROOF shot=%d frame=%d age=%.3f hitSea=%d"),shot,t,a.Age,int(a.HitSea));
 }
 if(Frame>=2*ArcFrames){
    UE_LOG(LogTemp,Display,TEXT("CIRRUS_KEYS shots=%d failed=%d"),d.Captures,BadKeys);
    FPlatformMisc::RequestExit(false);
 }
}
