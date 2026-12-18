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

// Exercise live controls, the final skinned quill, and the actual player camera.
void AExplorer::StudyWhip(APlayerController* pc){
 using namespace Eastern;
 auto& d=*Spirit;
 auto& a=d.Arc;
 const int t=d.Frame,down=21,rel=t-down;
 int shot=d.Shot;
 if(!shot&&!t)FParse::Value(FCommandLine::Get(),TEXT("WhipFrom="),shot);
 d.Shot=shot;
 const bool tap=shot<2;
 const int laps=tap?0:shot==3?3:2;
 const int duration=down+(tap?92:laps==3?234:178);
 const TCHAR* folder=GaleFilm?TEXT("WhipReel"):TEXT("Whip");
 const FString dest=FPaths::ProjectSavedDir()/folder;
 if(t==0){
    IFileManager::Get().MakeDirectory(*dest,true);
    GotoView(1);Riding=true;Loong->SetVisibility(true);
    Sun->GetOwner()->SetActorRotation(FRotator(-31.,151.,0.));
    if(shot==0)d.Bookmark(11);
    if(shot==1){d.Place({-1710.,-1260.,208.},25.,0.);d.Cut(2);}
    if(shot==2){d.Place({-22720.,12664.,1570.},145.,0.);d.Cut(0);}
    if(shot==3){d.Place({-5480.,370.,814.},73.,-3.);d.Cut(0);}
    if(shot==4){d.Place({-1380.,-1910.,620.},20.,1.);d.Cut(0);}
    if(shot==5){d.Place({-3410.,1830.,552.},158.,0.);d.Cut(0);}
    GaleEye=GaleSpeed=GaleDrift=GaleCrest=0.;GaleLength=100.;GaleTip=-1.;GaleTrough=999.;
 }
 auto hold=[&](FKey key,int start,int stop){
    if(t==start)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Pressed,1.f));
    if(t==stop)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Released,0.f));
 };
 if(shot==3)hold(EKeys::A,down,down+5);
 if(shot==4)hold(EKeys::D,down+2,down+9);
 if(shot==5)hold(EKeys::S,down+4,down+8);
 hold(EKeys::Y,down,down+(tap?3:laps==3?65:19));
 const FVector prev=d.BrushTip();
 const bool wasFired=a.Fired;
 d.Tick(pc,1./30.);
 Waterline();
 const bool now=!wasFired&&a.Fired;
 if(t>=down&&a.Flying){
    const FVector eye=Lens->GetComponentLocation()*.01;
    const FRotator look=Lens->GetComponentRotation();
    const double half=FMath::Tan(FMath::DegreesToRadians(Lens->FieldOfView*.5));
    int visible=0;
    double length=0.;
    for(int i=0;i<=d.Links;i++){
       if(i)length+=(d.Joints[i].P-d.Joints[i-1].P).Size();
       if(i%8)continue;
       const FVector p=look.UnrotateVector(d.Head+d.Joints[i].P-eye);
       if(p.X>.2&&FMath::Abs(p.Y)<half*p.X&&FMath::Abs(p.Z)<.5625*half*p.X)++visible;
    }
    GaleLength=FMath::Min(GaleLength,length);
    GaleTrough=FMath::Min(GaleTrough,double(visible));
    if(visible==0){++BadKeys;UE_LOG(LogTemp,Display,TEXT("WHIP_LOST shot=%d frame=%d"),shot,t);}
    GaleEye=FMath::Max(GaleEye,a.Cam);
    if(tap&&a.Elapsed>=.8)GaleDrift=FMath::Max(GaleDrift,(d.Head-a.Pivot).Size());
    if(!a.Fired&&a.Elapsed>=a.Snap-.115)GaleCrest=FMath::Max(GaleCrest,FMath::Abs((d.BrushTip()-a.Pivot).Size()-(tap?40.42:33.49)));
 }
 if(now){
    const FVector tip=d.BrushTip(),v=(tip-prev).GetSafeNormal();
    const double travel=FMath::Abs(v|a.Axis);
    GaleTip=(tip-a.Pivot).GetSafeNormal()|a.Axis;
    double bank=FMath::RadiansToDegrees(FMath::Atan2(a.Plane|a.Right,a.Plane|(a.Run^a.Right)));
    if(GaleTip<.999999||travel>.18||FVector::Dist(tip,a.Launch)>.001||(a.Axis|a.Run)<.985||GaleCrest>1.15)++BadKeys;
    if(tap?(a.Charged||d.Head.Z-a.Start.Z<18.8):
       (!a.Charged||FMath::Abs(bank-(shot==3?-43.:shot==4?43.:shot==5?90.:0.))>.01))++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("WHIP_OUT id=%d frame=%d seconds=%.3f alignment=%.8f tangent=%.5f tilt=%.2f r=%.2f delta=%.3f range=%.2f aim=%.6f"),
           shot,t,a.Elapsed,GaleTip,travel,bank,(tip-a.Pivot).Size(),GaleCrest,a.Range,a.Axis|a.Run);
 }
 bool snap=t==down+10||rel==21||rel==30||rel==40||rel==50||rel==65||rel==94||
    now||(!a.Fired&&a.Elapsed>=a.Snap-.184&&a.Elapsed<a.Snap-.152)||
    (a.Fired&&a.Age>.129&&a.Age<.162)||t==duration-18;
 if(GaleFilm?t>=10:snap){
    FString file=FPaths::ConvertRelativePathToFull(dest/FString::Printf(TEXT("Spirit-%04d.png"),GaleFilm?d.Captures:shot*1000+t));
    FScreenshotRequest::RequestScreenshot(file,false,false);++d.Captures;
 }
 if(++d.Frame>=duration){
    if(GaleTip<.99999||GaleDrift>.002||GaleLength<d.Length-.16||a.Flying||
         (tap?GaleEye>.001:(GaleEye<.99||a.Laps+1!=laps||FMath::Abs(a.Alpha-2.*PI*laps)>.01))||
         (shot==0&&!a.HitSea))++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("WHIP_CASE id=%d laps=%d cam=%.2f stationary=%.3f spine=%.3f visible=%.0f wet=%d failed=%d"),
           shot,laps,GaleEye,GaleDrift,GaleLength,GaleTrough,int(a.HitSea),BadKeys);
    d.Frame=0;++d.Shot;
    int last=5;
    FParse::Value(FCommandLine::Get(),TEXT("WhipThrough="),last);
    if(shot>=last||d.Shot>5){
       UE_LOG(LogTemp,Display,TEXT("WHIP_DONE failed=%d frames=%d"),BadKeys,d.Captures);
       FPlatformMisc::RequestExit(false);
    }
 }
}
