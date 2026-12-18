#include "Cape.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"

// Pause game time (including material Time) and advance only the camera
// in real time. The gameplay rig and its velocity never follow this lens.
bool AExplorer::FramePhoto(APlayerController* pc){
    auto tap=[pc](FKey k){return pc->WasInputKeyJustPressed(k);};
    auto held=[pc](FKey k){return pc->IsInputKeyDown(k)?1.:0.;};
    const bool toggle=tap(EKeys::P);
    if(!Composing&&!toggle)return false;
    auto* world=GetWorld();
    if(!Composing){
        PhotoStart=PhotoPose=Lens->GetComponentTransform();
        PhotoAngle=PhotoFov=Lens->FieldOfView;
        PhotoPreset=Spirit?Spirit->View:0;
        PhotoPivot=Riding&&Spirit?Spirit->Head:PhotoStart.GetLocation()*.01+Lens->GetForwardVector()*22.;
        WasCameraMobile=world->bIsCameraMoveableWhenPaused;
        if(!pc->SetPause(true))return false;
        Composing=true;
        world->bIsCameraMoveableWhenPaused=true;
        if(auto* pilot=Cast<ACapePilot>(pc))pilot->AllowPhotoLook(true);
        if(Spirit)Spirit->Frozen=true;
        PhotoClock=FPlatformTime::Seconds();
        UE_LOG(LogTemp,Display,TEXT("PHOTO_OPEN game=%.6f"),world->GetTimeSeconds());
    }else if(toggle){
        if(!pc->SetPause(false))return true;
        world->bIsCameraMoveableWhenPaused=WasCameraMobile;
        if(auto* pilot=Cast<ACapePilot>(pc))pilot->AllowPhotoLook(false);
        Lens->SetWorldTransform(PhotoStart);
        Lens->SetFieldOfView(PhotoFov);
        if(Spirit)Spirit->Frozen=false;
        UE_LOG(LogTemp,Display,TEXT("PHOTO_CLOSE game=%.6f"),world->GetTimeSeconds());
        Waterline();Composing=false;
        return true;
    }else{
        const double now=FPlatformTime::Seconds();
        const double dt=EchoReview?1./30.:FMath::Clamp(now-PhotoClock,.0001,.067);
        PhotoClock=now;
        FVector eye=PhotoPose.GetLocation()*.01;
        FRotator look=PhotoPose.Rotator();
        const double dx=pc->PlayerInput?pc->PlayerInput->GetRawKeyValue(EKeys::MouseX):0.;
        const double dy=pc->PlayerInput?pc->PlayerInput->GetRawKeyValue(EKeys::MouseY):0.;
        if(held(EKeys::RightMouseButton)){
            FRotator arm=(eye-PhotoPivot).Rotation();
            arm.Yaw-=dx*.144;
            arm.Pitch=FMath::Clamp(arm.Pitch+dy*.144,-87.,87.);
            eye=PhotoPivot+arm.Vector()*FMath::Max(1.,(eye-PhotoPivot).Size());
            look=(PhotoPivot-eye).Rotation();
        }else{
            look.Yaw+=dx*.116;
            look.Pitch=FMath::Clamp(look.Pitch+dy*.116,-89.5,89.5);
        }
        look.Roll=FMath::UnwindDegrees(look.Roll+dt*34.*(held(EKeys::RightBracket)-held(EKeys::LeftBracket)));
        FVector axis=look.Vector()*(held(EKeys::W)-held(EKeys::S))+
            FRotationMatrix(look).GetUnitAxis(EAxis::Y)*(held(EKeys::D)-held(EKeys::A))+
            FVector::UpVector*(held(EKeys::E)-FMath::Max(held(EKeys::Q),held(EKeys::X)));
        const double velocity=held(EKeys::LeftControl)?1.5:held(EKeys::LeftShift)?62.:12.;
        eye+=axis.GetClampedToMaxSize(1.)*(velocity*dt);
        bool reset=tap(EKeys::Home)||tap(EKeys::R);
        if(tap(EKeys::C)&&Riding&&Spirit){
            PhotoPreset=(PhotoPreset+1)%4;
            FVector ahead=FRotator(0.,Spirit->Yaw,0.).Vector();
            FVector right=FVector::UpVector^ahead;
            const FVector anchor=PhotoPreset==3?Spirit->Head:Spirit->Head+Spirit->Joints[212].P*.82;
            if(PhotoPreset==0)reset=true;
            if(PhotoPreset==1)eye=anchor-ahead*61.+right*25.+FVector::UpVector*18.;
            if(PhotoPreset==2)eye=anchor+right*57.+FVector::UpVector*3.;
            if(PhotoPreset==3)eye=anchor+ahead*11.+right*4.+FVector::UpVector*1.9;
            look=(anchor-eye).Rotation();PhotoAngle=PhotoPreset==3?49.f:73.f;
        }
        if(tap(EKeys::MouseScrollUp))PhotoAngle=FMath::Max(16.f,PhotoAngle-4.f);
        if(tap(EKeys::MouseScrollDown))PhotoAngle=FMath::Min(112.f,PhotoAngle+4.f);
        if(reset){
            eye=PhotoStart.GetLocation()*.01;look=PhotoStart.Rotator();PhotoAngle=PhotoFov;
            if(!tap(EKeys::C))PhotoPreset=Spirit?Spirit->View:0;
        }else if(eye.Z<5600.&&Spirit){
            double floor=FMath::Max(Spirit->LensFloor(eye),-350.);
            eye.Z=FMath::Max(eye.Z,floor+.44);
            eye.Z=Cape::FSeaSpan::Clear(eye,floor,.44);
        }
        PhotoPose=FTransform(look,eye*100.);
        Lens->SetWorldTransform(PhotoPose);
        Lens->SetFieldOfView(PhotoAngle);
        if(tap(EKeys::F9)||tap(EKeys::Enter)){
            const FString dir=FPaths::ProjectSavedDir()/TEXT("Photos");
            IFileManager::Get().MakeDirectory(*dir,true);
            const FString name=FString::Printf(TEXT("WildCape-%s-%06d.png"),*FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S")),Frame);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(dir/name),false,false);
        }
        if(tap(EKeys::Escape))UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);
    }
    Waterline();
    return true;
}
