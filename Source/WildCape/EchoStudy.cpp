#include "Cape.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// Exercise the real controls. Photo verification includes a still, a dolly,
// a shutter press, and a return to the pre-pause transform.
void AExplorer::EchoInputs(APlayerController* pc){
    auto hold=[&](FKey k,int a,int b){
        if(Frame==a||Frame==b)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,Frame==a?IE_Pressed:IE_Released,Frame==a?1.f:0.f));
    };
    auto jump=[&](FKey k,int t){hold(EKeys::LeftShift,t-1,t+2);hold(k,t,t+1);};
    jump(EKeys::F5,6);
    hold(EKeys::P,45,47);hold(EKeys::P,158,160);
    hold(EKeys::A,98,122);hold(EKeys::E,98,117);
    hold(EKeys::RightMouseButton,118,133);
    if(Frame>=119&&Frame<132)pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,-21.f,1));
    hold(EKeys::MouseScrollUp,134,135);
    if(!EchoFilm)hold(EKeys::Enter,147,148);
    hold(EKeys::Q,177,182);hold(EKeys::Q,242,281);
    jump(EKeys::F3,395);jump(EKeys::F8,451);jump(EKeys::F8,505);
    hold(EKeys::LeftControl,509,945);
    hold(EKeys::Q,547,551);hold(EKeys::Q,675,727);
    hold(EKeys::P,762,764);hold(EKeys::P,806,808);
    hold(EKeys::D,782,793);
}
void AExplorer::InspectEcho(){
    if(!Spirit)return;
    auto& d=*Spirit;
    auto* world=GetWorld();
    const int t=Frame;
    auto requireEcho=[&](bool ok,const TCHAR* name){
        if(!ok){++BadKeys;UE_LOG(LogTemp,Warning,TEXT("ECHO_FAIL f=%d %s"),t,name);}
    };
    if(Composing&&!EchoWasOpen){
        ++EchoShots;
        IceTime=world->GetTimeSeconds();IceClock=d.Clock;IcePose=Lens->GetComponentTransform();
        requireEcho(Composing&&world->IsPaused(),TEXT("pause"));
    }
    if((t>=49&&t<158)||(t>=766&&t<806))
        requireEcho(Composing&&world->IsPaused()&&FMath::Abs(world->GetTimeSeconds()-IceTime)<.0001&&FMath::Abs(d.Clock-IceClock)<.0001,TEXT("time advanced"));
    if(t==142||t==802)requireEcho((IcePose.GetLocation()-Lens->GetComponentLocation()).Size()>(t==142?270.:48.),TEXT("translation"));
    if(t==142)requireEcho(!Lens->GetComponentQuat().Equals(IcePose.GetRotation(),.005)&&Lens->FieldOfView<PhotoFov,TEXT("camera input"));
    if(!Composing&&EchoWasOpen)requireEcho(Lens->GetComponentTransform().Equals(IcePose,.01)&&FMath::IsNearlyEqual(Lens->FieldOfView,PhotoFov),TEXT("restore"));
    EchoWasOpen=Composing;
    if(t==163||t==810)requireEcho(!Composing&&!world->IsPaused()&&world->GetTimeSeconds()>IceTime,TEXT("resume"));
    if(t==199||t==296||t==571||t==725){
        const bool wet=t>=571,large=t==296||t==725;
        const int id=(wet?2:0)+(large?1:0);
        requireEcho(d.VoiceTime<1.65&&d.LongVoice==large&&d.Voice[id]!=nullptr,TEXT("call"));
        requireEcho(Submerged==wet&&(!wet||(d.EchoPower>.1&&d.EchoTime<1.65)),TEXT("echo"));
        UE_LOG(LogTemp,Display,TEXT("ECHO_NOTE id=%d playing=%d jaw=%.3f depth=%.2f"),id,int(d.Voice[id]&&d.Voice[id]->IsPlaying()),d.Act.Jaw,-d.Head.Z);
    }
    const bool still=t==64||t==94||t==143||t==172||t==201||t==298||t==438||t==491||
        t==542||t==562||t==585||t==629||t==672||t==705||t==727||t==760||t==799||t==841||t==900||t==965;
    const bool film=(t>=45&&t<376)||(t>=518&&t<941);
    if(EchoFilm?film:still){
        FString file=FPaths::ProjectSavedDir()/TEXT("EchoStudy")/FString::Printf(TEXT("Call-%04d.png"),EchoFilm?EchoFrames++:t);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
    }
    if(still)UE_LOG(LogTemp,Display,TEXT("ECHO_SHOT %d game=%.4f xyz=%s view=%s z=%.1f age=%.2f amp=%.2f frozen=%d bad=%d"),
        t,world->GetTimeSeconds(),*(Lens->GetComponentLocation()*.01).ToString(),*Lens->GetComponentRotation().ToString(),d.Head.Z,d.EchoTime,d.EchoPower,int(Composing),BadKeys);
    if(t==972){
        requireEcho(EchoShots==2,TEXT("pause count"));
        UE_LOG(LogTemp,Display,TEXT("ECHO_DONE frames=%d bad=%d"),EchoFrames,BadKeys);
        FPlatformMisc::RequestExit(false);
    }
}
