#include "LongqiXR.h"
#include "JadeField.h"
#include "JadeScenery.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/WorldSettings.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "MotionControllerComponent.h"
#include "IXRTrackingSystem.h"
#include "IHeadMountedDisplay.h"
#include "VariableRateShadingImageManager.h"
#include "Misc/CoreDelegates.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "UnrealClient.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHIStats.h"
#if PLATFORM_ANDROID && !UE_BUILD_SHIPPING
#include "ContentStreaming.h"
#include "RHIGlobals.h"
#include <sys/system_properties.h>
#endif
#include "XRBrush.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

namespace {
void ConfigureLightRoute(bool enable){
#if !PLATFORM_ANDROID
 if(GMaxRHIFeatureLevel<ERHIFeatureLevel::SM5)return;
 const FName tag(TEXT("LongqiLightRoute"));
 // These levels use vertex lighting, analytic water and an unlit sky.
 // Avoid running unrelated screen passes in each eye. Restore the original
 // source of each setting on level unload, including in the desktop editor.
 const struct {const TCHAR* Key; int32 Value;} settings[]={
   {TEXT("r.Lumen.DiffuseIndirect.Allow"),0},{TEXT("r.Lumen.Reflections.Allow"),0},
   {TEXT("r.AmbientOcclusionLevels"),0},{TEXT("r.SSR.Quality"),0},
   {TEXT("r.Tonemapper.Quality"),1},{TEXT("r.BloomQuality"),0},{TEXT("r.ShadowQuality"),0},
   {TEXT("r.AntiAliasingMethod"),2}
 };
 for(const auto& it:settings){
    if(auto* v=IConsoleManager::Get().FindConsoleVariable(it.Key)){
       if(enable)v->Set(it.Value,ECVF_SetByCode,tag);
       else v->Unset(ECVF_SetByCode,tag);
    }
 }
#endif
}
// The island keeps the original materials and atmosphere. Scope the GPU
// budget to this one map, leaving desktop and the other VR maps alone.
void SetIslandBudget(bool active){
#if !PLATFORM_ANDROID
 if(!FParse::Param(FCommandLine::Get(),TEXT("XRBalanced")))return;
 const FName tag(TEXT("LongqiStereoIsland"));
 const struct {const TCHAR* Name; const TCHAR* Budget;} profile[]={
   {TEXT("r.Lumen.DiffuseIndirect.Allow"),TEXT("0")},
   {TEXT("r.Lumen.Reflections.Allow"),TEXT("0")},
   {TEXT("r.VolumetricFog"),TEXT("0")},
   {TEXT("r.SSR.Quality"),TEXT("0")},
   {TEXT("r.AmbientOcclusionLevels"),TEXT("0")},
   {TEXT("r.AntiAliasingMethod"),TEXT("2")},
   {TEXT("r.Tonemapper.Quality"),TEXT("2")},
   {TEXT("r.BloomQuality"),TEXT("2")},
   {TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"),TEXT("6")},
   {TEXT("r.VolumetricCloud.ShadowMap"),TEXT("0")},
   {TEXT("r.VolumetricCloud.SkyAO"),TEXT("0")},
   {TEXT("r.VolumetricCloud.ReflectionRaySampleMaxCount"),TEXT("8")},
   {TEXT("r.Water.SingleLayer.Reflection"),TEXT("0")},
   {TEXT("r.ContactShadows"),TEXT("0")},
   {TEXT("r.ShadowQuality"),TEXT("0")},
   {TEXT("r.SkyLight.RealTimeReflectionCapture"),TEXT("0")},
   {TEXT("r.ViewDistanceScale"),TEXT("0.4")},
   {TEXT("foliage.CullDistanceScale"),TEXT("0.42")},
   {TEXT("r.Nanite.MaxPixelsPerEdge"),TEXT("6.0")},
   {TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),TEXT("12")},
   {TEXT("r.SkyAtmosphere.AerialPerspectiveLUT.DepthResolution"),TEXT("12")},
   {TEXT("r.SkyAtmosphere.AerialPerspectiveLUT.Width"),TEXT("16")},
   {TEXT("r.SkyAtmosphere.AerialPerspectiveLUT.Depth"),TEXT("48")},
   {TEXT("r.ScreenPercentage"),TEXT("62")}
 };
 int32 resolved=0;
 for(const auto& field:profile){
    if(auto* option=IConsoleManager::Get().FindConsoleVariable(field.Name)){
       if(active)option->Set(field.Budget,ECVF_SetByCode,tag);
       else option->Unset(ECVF_SetByCode,tag);
       resolved++;
    }
 }
 UE_LOG(LogTemp,Display,TEXT("XR_ISLAND_PROFILE balanced=%d settings=%d eyePolicy=runtime"),active,resolved);
#endif
}
bool TrackedHead(){
 // UE keeps the last VALID pose across tracking gaps. A live headset must
 // have both the orientation and position TRACKED bits as well.
 return GEngine&&GEngine->XRSystem.IsValid()&&GEngine->XRSystem->IsTracking(IXRTrackingSystem::HMDDeviceId)
     &&UHeadMountedDisplayFunctionLibrary::HasValidTrackingPosition();
}
double RiderDeadzone(double x,double dz){
 return FMath::Sign(x)*FMath::Clamp((FMath::Abs(x)-dz)/(1.-dz),0.,1.);
}
double BankInput(const FVector& span){
 return FMath::RadiansToDegrees(FMath::Atan2(-span.Z,FMath::Max(.001,span.Size2D())));
}
double CommandTurn(double angle,double centre){
 return FMath::Sign(angle-centre)*FMath::Clamp((FMath::Abs(angle-centre)-4.)/21.,0.,1.);
}
double LagCommand(double from,double target,double dt){
 return target+(from-target)*FMath::Exp(-dt/.08);
}
}
ALongqiXRMode::ALongqiXRMode(){
 PlayerControllerClass=ACapePilot::StaticClass();DefaultPawnClass=ALongqiXR::StaticClass();HUDClass=nullptr;
}
ALongqiXR::ALongqiXR(){
 Seat=CreateDefaultSubobject<USceneComponent>(TEXT("Saddle"));
 Seat->SetupAttachment(FlightFrame);
 Origin=CreateDefaultSubobject<USceneComponent>(TEXT("TrackingAnchor"));
 Origin->SetupAttachment(Seat);
 Lens->SetupAttachment(Origin);
 Lens->bLockToHmd=true;
 Lens->bUsePawnControlRotation=false;
 Lens->bConstrainAspectRatio=false;
 LeftHand=CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftRein"));
 LeftHand->SetupAttachment(Origin);LeftHand->SetTrackingMotionSource(TEXT("LeftGrip"));
 RightHand=CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightRein"));
 RightHand->SetupAttachment(Origin);RightHand->SetTrackingMotionSource(TEXT("RightGrip"));
 PrimaryActorTick.bTickEvenWhenPaused=true;
}
void ALongqiXR::SetupPlayerInputComponent(UInputComponent* inputComponent){
 Super::SetupPlayerInputComponent(inputComponent);
 Pad=CastChecked<UEnhancedInputComponent>(inputComponent);
 RiderMap=LoadObject<UInputMappingContext>(nullptr,TEXT("/Game/XRKit/IMC_Longqi.IMC_Longqi"));
 const TCHAR* names[]={TEXT("Yaw"),TEXT("Climb"),TEXT("Drive"),TEXT("Brake"),TEXT("LeftHorn"),TEXT("RightHorn"),
   TEXT("Align"),TEXT("Hold"),TEXT("Home"),TEXT("HornMode"),TEXT("Dash"),TEXT("Guide")};
 static_assert(UE_ARRAY_COUNT(names)==ActionCount);
 auto* pc=Cast<APlayerController>(GetController());
 auto* sub=pc?ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(pc->GetLocalPlayer()):nullptr;
 if(!RiderMap||!sub){UE_LOG(LogTemp,Error,TEXT("XR_INPUT missing local context"));return;}
 const bool pre=sub->HasMappingContext(RiderMap);
 if(!pre)sub->AddMappingContext(RiderMap,20);
 Inputs.Reset();
 for(auto* label:names){
    auto id=FString::Printf(TEXT("/Game/XRKit/IA_%s.IA_%s"),label,label);
    UInputAction* action=LoadObject<UInputAction>(nullptr,*id);
    Inputs.Add(action);
    if(action)Pad->BindActionValue(action);
    else UE_LOG(LogTemp,Error,TEXT("XR_INPUT missing %s"),label);
 }
 UE_LOG(LogTemp,Display,TEXT("XR_INPUT pre_session=%d registered=%d values=%d mappings=%d"),
    pre,sub->HasMappingContext(RiderMap),Inputs.Num(),RiderMap->GetMappings().Num());
}
float ALongqiXR::Input(EAxis axis)const{
 if(!Pad||!Inputs.IsValidIndex(axis)||!Inputs[axis])return 0.f;
 const FInputActionValue value=Pad->GetBoundActionValue(Inputs[axis]);
 // UE 5.7 returns a signed scalar from GetMagnitude on a 1D action.
 // Use the components directly, so down and left remain negative.
 return axis<=GripRight?value.Get<float>():(value.Get<bool>()?1.f:0.f);
}
void ALongqiXR::BeginPlay(){
 const FString map=GetWorld()->GetMapName();
 Full=map.EndsWith(TEXT("XR_Island"));
 Empty=map.EndsWith(TEXT("XR_Smoke"));
 Atlas=map.EndsWith(TEXT("XR_World"));
 Journey=map.EndsWith(TEXT("XR_Voyage"));
#if PLATFORM_ANDROID
 Full=false;
#endif
 const auto* args=FCommandLine::Get();
 Checking=FParse::Param(args,TEXT("XRCheck"));
 GConfig->GetBool(TEXT("Longqi.XR"),TEXT("HornInput26"),HornInput26,GEngineIni);
#if WITH_EDITOR
 GripDemo26=Checking&&FParse::Param(args,TEXT("XRHandDemo26"));
 Probe27=Checking&&FParse::Param(args,TEXT("XRMotion27"));
 RouteTest27=Checking&&FParse::Param(args,TEXT("XRMenu27"));
#endif
 if(Full)HornInput26=false;
 if(HornInput26){
    if(!Checking){
       GConfig->GetInt(TEXT("Longqi.Riding"),TEXT("ControlMode"),InputMode27,GGameUserSettingsIni);
       GConfig->GetInt(TEXT("Longqi.Riding"),TEXT("GesturePace"),GesturePace31,GGameUserSettingsIni);
    }
    if(auto* game=GetWorld()->GetAuthGameMode()){
       const FString mode=UGameplayStatics::ParseOption(game->OptionsString,TEXT("Controls27"));
       if(!mode.IsEmpty())InputMode27=FCString::Atoi(*mode);
       const FString pace=UGameplayStatics::ParseOption(game->OptionsString,TEXT("Pace31"));
       if(!pace.IsEmpty())GesturePace31=FCString::Atoi(*pace);
    }
    InputMode27=FMath::Clamp(InputMode27,0,2);
    GesturePace31=FMath::Clamp(GesturePace31,0,2);
    UE_LOG(LogTemp,Display,TEXT("XR_PACE31 initial=%d"),GesturePace31);
    UE_LOG(LogTemp,Display,TEXT("XR_SOURCE27 initial=%d"),InputMode27);
 }
 RuntimeTest=Checking&&FParse::Param(args,TEXT("XRLab"));
 RequireHmd=PLATFORM_ANDROID||FParse::Param(args,TEXT("XRStrictHMD"))||RuntimeTest;
 if(Checking)FParse::Value(args,TEXT("XRWallHz="),ThrottleHz);
 Simulate=Checking&&!RequireHmd&&!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
 MenuCheck=Simulate&&FParse::Param(args,TEXT("XRSwitchTest"));
 TourTest=Checking&&FParse::Param(args,TEXT("XRRequireRoute"));
 LoopRoute=FParse::Param(args,TEXT("XRLoop"));
 Leisure=FParse::Param(args,TEXT("XRSlow"));
 LowMotion22=FParse::Param(args,TEXT("XRCalm22"));
 // Complete boots directly into the real survey. 0..5 remain free sites.
 if(Atlas)SpawnPoint=6;
 FParse::Value(args,TEXT("XRStop="),SpawnPoint);
 // The exhibition profile defaults to the full portable scenery.
 // Desktop defaults to standard detail, and can use the same control.
 CompactPreset=false;
 GConfig->GetBool(TEXT("Longqi.XR"),TEXT("CompactOnStart"),CompactPreset,GEngineIni);
 if(FParse::Param(args,TEXT("XRCompact")))CompactPreset=true;
 if(FParse::Param(args,TEXT("XRStandard")))CompactPreset=false;
 if(auto* gm=GetWorld()->GetAuthGameMode()){
    const auto spot=UGameplayStatics::ParseOption(gm->OptionsString,TEXT("Landing"));
    if(!spot.IsEmpty())SpawnPoint=FMath::Clamp(FCString::Atoi(*spot),0,28);
    if(UGameplayStatics::HasOption(gm->OptionsString,TEXT("Calm22")))LowMotion22=UGameplayStatics::ParseOption(gm->OptionsString,TEXT("Calm22"))==TEXT("1");
    MenuTestStart=!UGameplayStatics::HasOption(gm->OptionsString,TEXT("Cabin"));
    if(!MenuTestStart)Intro=false;
    if(UGameplayStatics::HasOption(gm->OptionsString,TEXT("Compact")))CompactPreset=UGameplayStatics::ParseOption(gm->OptionsString,TEXT("Compact"))==TEXT("1");
 }
 if(Atlas)Journey=SpawnPoint==6;
 DoMetrics=FParse::Param(args,TEXT("XRStats"));
 Record=FParse::Param(args,TEXT("XRRecord"))||Checking;
#if PLATFORM_ANDROID
 // Keep timing in memory during flight. Only export the two numeric/phase
 // columns at pause, restart or exit. The cabin can switch this off.
 bool captureDefault=false;
 GConfig->GetBool(TEXT("Longqi.XR"),TEXT("CaptureFlightIntervals"),captureDefault,GEngineIni);
 Record=Record||(captureDefault&&!FParse::Param(args,TEXT("XRNoRecord")));
 UE_LOG(LogTemp,Display,TEXT("XR_RECORD enabled=%d"),int(Record));
#if !UE_BUILD_SHIPPING
 // The tracking fixture is available only on the named virtual device.
 // Do not alter user settings, enable it on a headset or replay after travel.
 if(!Checking&&Atlas&&SpawnPoint==1&&HornInput26&&InputMode27==0&&Record&&
    FParse::Param(args,TEXT("SpaceProof"))&&
    (FParse::Param(args,TEXT("SpaceCabinProof"))||FParse::Param(args,TEXT("SpaceVisitProof")))&&
    FParse::Param(args,TEXT("XRDirect"))){
    char model[PROP_VALUE_MAX]={};
    __system_property_get("ro.product.device",model);
    const bool emulated=FCStringAnsi::Strcmp(model,"pico_spaceos_emulator_x86_64")==0;
    VisitProof=emulated&&FParse::Param(args,TEXT("SpaceVisitProof"));
    CabinProof=emulated&&!VisitProof&&FParse::Param(args,TEXT("SpaceCabinProof"));
    if(CabinProof)UE_LOG(LogTemp,Display,TEXT("SPACE_CABIN input=synthetic_joints device=emulator"));
 }
#endif
#endif
 WantCapture=FParse::Param(args,TEXT("XRShots"));
 if(Record)Intervals.Reserve(100000);
 EndFrame=Empty?164:Full?186:360;
 FParse::Value(args,TEXT("XRFrames="),EndFrame);
 if(Full){
    SetIslandBudget(true);
    Super::BeginPlay();
    if(!Spirit){UE_LOG(LogTemp,Error,TEXT("XR_NO_FULL_ISLAND"));return;}
 }else{
    APawn::BeginPlay();
    ConfigureLightRoute(true);
    SetActorTransform(FTransform::Identity);
    Loong->SetVisibility(false);
    Ink=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/XRKit/M_Handpaint.M_Handpaint"));
    if(!Ink){UE_LOG(LogTemp,Error,TEXT("XR_NO_INK"));return;}
    if(HornInput26)InitGloves26();
    if(Empty)MakeStage();
    else {
       Spirit=MakeShared<Eastern::FCloudDragon>();
       Spirit->Mesh=Loong;Spirit->Lens=Lens;Spirit->Portable=true;
       Spirit->InHeadset=true;
       Spirit->Ride.Enabled=(PLATFORM_ANDROID||Simulate)&&!FParse::Param(args,TEXT("XRLegacySeat"));
       Spirit->BodyScale=Eastern::FCloudDragon::RiderSpan/Eastern::FCloudDragon::Length;
       Spirit->TailInsert=Eastern::FCloudDragon::RiderTail/Spirit->BodyScale;
       Spirit->Joints.SetNum(Eastern::FCloudDragon::Links+1);
       StartPortable();
       StartPassages();
    }
 }
 GetWorld()->GetWorldSettings()->WorldToMeters=100.f;
 if(UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled())
    UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Local);
 if(auto* pc=Cast<ACapePilot>(GetController())){
    pc->AllowPhotoLook(true);pc->bShowMouseCursor=false;
    pc->SetInputMode(FInputModeGameOnly());
 }
 Lens->bLockToHmd=true;Lens->SetFieldOfView(94.f);Lens->SetRelativeTransform(FTransform::Identity);
 Lens->PostProcessSettings.bOverride_MotionBlurAmount=true;
 Lens->PostProcessSettings.MotionBlurAmount=0;
 if(!Full){
    auto& fx=Lens->PostProcessSettings;
    fx.bOverride_AutoExposureMethod=true;fx.AutoExposureMethod=AEM_Manual;
    fx.bOverride_AutoExposureApplyPhysicalCameraExposure=true;fx.AutoExposureApplyPhysicalCameraExposure=false;
    fx.bOverride_AutoExposureBias=true;fx.AutoExposureBias=.02f;
    fx.bOverride_BloomIntensity=true;fx.BloomIntensity=0.f;
 }
 if(Spirit){
    Spirit->InHeadset=true;SetTourSpeed();
    UE_LOG(LogTemp,Display,TEXT("XR_RIDER21 spine_m=%.2f eye_m=%s neck_mount=%d world_scale=100"),Spirit->SkinSpan()*Spirit->BodyScale,*Spirit->RiderEye().ToString(),int(Spirit->Ride.Enabled));
 }
 SetupCabin();
 const bool quote32=Checking&&Simulate&&FParse::Param(args,TEXT("XRPrologue32"));
 if(HornInput26&&Intro&&!Empty&&!FParse::Param(args,TEXT("XRDirect"))&&(quote32||
    ((!Checking||RuntimeTest)&&(RequireHmd||UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()))))SetupVerse32();
 // Set eye density on initial entry. Map or menu travel preserves the
 // currently selected density, including a deliberate change to 100%.
#if PLATFORM_ANDROID
 if(!Empty&&MenuTestStart)BufferTest(!FParse::Param(args,TEXT("XRNativeEyes")));
#else
 if(Full&&FParse::Param(args,TEXT("XRBalanced"))&&!FParse::Param(args,TEXT("XRNativeEyes")))BufferTest(true);
#endif
 FCoreDelegates::VRHeadsetRemovedFromHead.AddUObject(this,&ALongqiXR::PauseAfterLoss);
 FCoreDelegates::VRHeadsetLost.AddUObject(this,&ALongqiXR::PauseAfterLoss);
 FCoreDelegates::VRHeadsetPutOnHead.AddUObject(this,&ALongqiXR::ReturnAfterLoss);
 FCoreDelegates::VRHeadsetReconnected.AddUObject(this,&ALongqiXR::ReturnAfterLoss);
 FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddUObject(this,&ALongqiXR::BeginBackground);
 FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddUObject(this,&ALongqiXR::ReturnForeground);
 FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(this,&ALongqiXR::BeginBackground);
 FCoreDelegates::ApplicationHasReactivatedDelegate.AddUObject(this,&ALongqiXR::ReturnForeground);
 BeginRun();
 if(RequireHmd&&!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()){
    AwaitFirstPose=true;
    SetHold(true);
 }
#if WITH_EDITOR
 // Do not compare preview frames while shaders are still being produced.
 // Cooked applications already contain the shaders and never run this.
 if(Checking&&WantCapture)FAssetCompilingManager::Get().FinishAllCompilation();
 // Offline proof only. Never capture a player's headset or desktop.
 if(Simulate&&WantCapture&&FParse::Param(args,TEXT("XRFilm"))&&FParse::Param(args,TEXT("RenderOffscreen"))){
    const FString path=FPaths::ProjectSavedDir()/TEXT("Flight.bgra");
    Film.Reset(IFileManager::Get().CreateFileWriter(*path));
    if(!Film){AnyFailed=true;UE_LOG(LogTemp,Error,TEXT("XR_FILM failed to open output"));}
    else FilmHandle=UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,
       [this](int32 w,int32 h,const TArray<FColor>& pixels){
          if(!Film)return;
          if(FramesWritten==0){FilmWidth=w;FilmHeight=h;}
          if(w!=FilmWidth||h!=FilmHeight||pixels.Num()!=w*h){AnyFailed=true;return;}
          Film->Serialize(const_cast<FColor*>(pixels.GetData()),pixels.Num()*int64(sizeof(FColor)));
          ++FramesWritten;
       });
 }
#endif
 auto property=[](const TCHAR* id){auto* v=IConsoleManager::Get().FindConsoleVariable(id);return v?v->GetInt():-1;};
 UE_LOG(LogTemp,Display,TEXT("XR_DEVICE compact=%d floatPrecision=%d VulkanBlocked=%d MaxFPS=%d"),
    CompactPreset,property(TEXT("r.Mobile.FloatPrecisionMode")),property(TEXT("r.Android.DisableVulkanSupport")),property(TEXT("t.MaxFPS")));
 UE_LOG(LogTemp,Display,TEXT("XR_READY level=%s pawn=%s hmd=%d check=%d synthetic=%d gameInjector=%d world=100 hands=%s,%s shader=%d HDR=%d MV=%d IS=%d AA=%d MSAA=%d loaderGate=%d"),
    *map,*GetName(),UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled(),Checking,Simulate||RuntimeTest,Simulate,*LeftHand->MotionSource.ToString(),
    *RightHand->MotionSource.ToString(),int(GetWorld()->GetFeatureLevel()),property(TEXT("r.MobileHDR")),property(TEXT("vr.MobileMultiView")),
    property(TEXT("vr.InstancedStereo")),property(TEXT("r.Mobile.AntiAliasing")),property(TEXT("r.MSAACount")),property(TEXT("xr.DisableOpenXROnAndroidWithoutOculus")));
}
void ALongqiXR::BeginRun(){
 ForgetClasp26();
 Filter.Center();ClearLook();
 if(Held)SetHold(false);
 if(ResetCount>0&&Record&&!LoopRoute)SaveTimings();
 if(ResetCount&&LoopRoute)TraceSegment=TEXT("Restart");
 else TraceAt=0.;
 Steer=Loss=0.;Under=LastStrike=false;PilotTime=SegmentTime=0.;Moment=0;ResetCount++;
 Guided=!Empty&&!Full&&(!Atlas||Journey)&&!FParse::Param(FCommandLine::Get(),TEXT("XRFree"));
 if(Full&&Spirit){
    if(ResetCount>1)Spirit->Place({-4950.,-1725.,1926.},18.,-5.);
    Spirit->LookPitch=0.;Spirit->Speed=Spirit->Desired=22.;Spirit->Cut(0);
    Spirit->Rider=Eastern::FControls{};Spirit->RiderStrike=false;
    Spirit->Pose();
    Segment=TEXT("Island");
 }else if(Empty){
    Seat->SetRelativeLocationAndRotation(FVector(0,0,142),FRotator::ZeroRotator);
    Segment=TEXT("Smoke");
 }else if(Spirit){
    StepPortable(0.);
 }
 if(Spirit){
    YawFilter=Spirit->Yaw;CheckStart=Spirit->Head;CheckHeading=Spirit->Yaw;
    MountAfterFlight();
    if(!Full)DrawPortable(0.);
 }
 UE_LOG(LogTemp,Display,TEXT("XR_REPLAY %d guided=%d segment=%s start=%s yaw=%.2f"),ResetCount,Guided,*Segment.ToString(),*CheckStart.ToString(),CheckHeading);
}
void ALongqiXR::AlignEyes(){
 FRotator look=FRotator::ZeroRotator;FVector point=FVector::ZeroVector;
 if(UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()){
    if(!TrackedHead())return;
    UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(look,point);
 }
 FQuat inv=FRotator(0.,-look.Yaw,0.).Quaternion();
 Origin->SetRelativeLocationAndRotation(-inv.RotateVector(point),inv);
 Aligned=true;Filter.Center();ForgetClasp26();
 HasNeutral=Tracking;
 Neutral=HasNeutral?BankInput(RightHand->GetRelativeLocation()-LeftHand->GetRelativeLocation()):0.;
 Steer=Loss=0.;
 UE_LOG(LogTemp,Display,TEXT("XR_RECENTER local_yaw=%.1f neutral=%.1f grips=%d"),look.Yaw,Neutral,HasNeutral);
}
void ALongqiXR::MountAfterFlight(){
 if(!Spirit)return;
 auto& dragon=*Spirit;
 // Only move the vehicle reference. The local 6DoF tracking origin is
 // recentered on explicit alignment, never on yaw, dive, or takeoff.
 const auto& s=dragon.Ride;
 const bool riding=s.Enabled&&s.Valid;
 const FRotator course=riding?FRotator(s.Elevation,s.Heading,0.):FRotator(0.,dragon.Yaw,0.);
 const FVector centre=dragon.Portable?dragon.Head-JadeField::DrawOrigin(dragon.Head):dragon.Head;
 FVector eye=centre+(riding?s.Eye:course.RotateVector(dragon.RiderEye()));
 if(dragon.CourtClear32&&eye.Z< -28.)dragon.CourtClear32(eye,1.5);
 const bool lunarLab=RuntimeTest&&SpawnPoint==25&&JadeField::Lunar()&&FParse::Param(FCommandLine::Get(),TEXT("XRLimb35"));
 Seat->SetRelativeLocationAndRotation(eye*100.,lunarLab?FRotator(-54.,course.Yaw+82.,0.):course);
 if(Crown&&Crown->IsVisible())Crown->SetWorldLocationAndRotation((centre+(riding?s.Nose:FVector::ZeroVector))*100.,riding?s.Skull:course.Quaternion());
 if(riding&&Crown&&!HiddenSkull22.IsEmpty()&&Crown->IsVisible()){
    const auto local=Crown->GetComponentTransform().InverseTransformPosition(Lens->GetComponentLocation())/(100.*dragon.BodyScale);
    // Leave more than 15 cm for IPD and late tracking updates and restore
    // all triangles before either eye can leave the calibrated cone.
    const double pad=RearView22?.0:.21;
    const bool safe=local.X> -7.21+pad&&local.X< -3.97-pad&&FMath::Abs(local.Y)<2.95-pad&&
                    local.Z>1.84+pad&&local.Z<6.83-pad;
    if(RearView22!=safe){
       RearView22=safe;
       for(int group:HiddenSkull22)Crown->ShowBatch(group,!safe);
    }
    if((Record||Checking)&&CheckFrame%120==27)
       UE_LOG(LogTemp,Display,TEXT("XR_SIGHT22 f=%d culled=%d eye=%s"),CheckFrame,safe,*local.ToString());
 }
 if(riding&&Record&&CheckFrame%160==37){
    UE_LOG(LogTemp,Display,TEXT("XR_RIDE21 dragon_yaw=%.2f seat_yaw=%.2f seat_pitch=%.2f skull_yaw=%.2f skull_pitch=%.2f roll=%.2f"),
       dragon.Yaw,s.Heading,s.Elevation,s.Skull.Rotator().Yaw,s.Skull.Rotator().Pitch,Seat->GetRelativeRotation().Roll);
 }
 // Make one decision in the shared eye frame. The original visibility
 // manager still hides land below the surface, and may swap the shader.
 if(Full&&IslandAlternates.Num()){
    const FVector sight=Seat->GetComponentLocation();
    for(auto& link:IslandAlternates){
       auto* part=link.Component.Get();if(!part)continue;
       if(part->GetMaterial(1)!=part->GetMaterial(0))part->SetMaterial(1,part->GetMaterial(0));
       const auto& b=part->Bounds;
       const FVector dist=((sight-b.Origin).GetAbs()-b.BoxExtent).ComponentMax(FVector::ZeroVector);
       const bool far=dist.SizeSquared()>FMath::Square(link.Distant?91500.:116500.);
       if(link.Distant!=far){
          part->SetMeshSectionVisible(0,!far);
          part->SetMeshSectionVisible(1,far);
          link.Distant=far;
       }
    }
 }

 if(!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()&&!Simulate)
    Lens->SetRelativeTransform(FTransform::Identity);
}
void ALongqiXR::MakeStage(){
 using namespace Jade;
 FBrush stage;
 const double sky=92.;
 // Hand-painted sky and horizon on a closed cylinder. No directional light
 // or desktop sky plugin is required to see the test when disconnected.
 for(int i=0;i<64;i++){
    auto point=[&](int j,double z){const double t=j*UE_DOUBLE_PI/32.;return FVector(sky*FMath::Cos(t),sky*FMath::Sin(t),z);};
    const int k=stage.V(point(i,0.),Paint(0xc5dfe0));
    stage.V(point(i+1,0.),Paint(0xc5dfe0));stage.V(point(i+1,110.),Paint(0x376d8e));stage.V(point(i,110.),Paint(0x376d8e));
    stage.Quad(k,k+1,k+2,k+3);
    stage.Face(point(i,0.),point(i+1,0.),point(i+1,.45),point(i,.45),Paint(0xf8dcab));
 }
 stage.Block({0,0,-.02},{96,96,.02},Paint(0x41565a));
 stage.Block({0,0,110},{96,96,.02},Paint(0x376d8e));
 for(int i=0;i<=30;i++){
   double d=i*.5;
   stage.Block({d,0,.004},{.008,i%10==0?2.6:i%2==0?1.28:.74,.003},Paint(i%10==0?0xe1b566:0x96b4ae));
 }
 for(double side:{-1.,1.}){
    stage.Block({7.5,.57*side,.005},{7.5,.006,.003},Paint(0x92aca5));
    for(int k=0;k<20;k++){
       const FVector pole(2.65,1.18*side,.05+.1*k);
       stage.Block(pole,{.03,.021,.05},Paint(k%2==0?0x24444b:0xe8ece3));
       if(k%5==0)stage.Block(pole-FVector(0,.059*side,.05),{.031,.08,.009},Paint(0xeec581));
    }
 }
 stage.Build(this,RootComponent,Ink);
 auto marker=[this](USceneComponent* parent,uint32 rgb){
    FBrush obj;
    obj.Frustum({0,0,-.075},{0,0,.055},.023,.031,Paint(rgb),10);
    obj.Frustum({0.,0,.038},{.11,0,.038},.023,.004,Paint(0xfff6da),9);
    obj.Block({.0,.0,.066},{.022,.022,.011},Paint(rgb));
    return obj.Build(this,parent,Ink);
 };
 LeftMarker=marker(LeftHand,0x22ddf2);
 RightMarker=marker(RightHand,0xff9238);
 LeftMarker->SetVisibility(false);RightMarker->SetVisibility(false);
 for(int i=0;i<2;i++){
    FBrush cube;
    cube.Block({2.45,0,1.41},{.16,.16,.16},Paint(i?0x51ee9b:0xc38144));
    CalibrationBox=cube.Build(this,RootComponent,Ink,i,CalibrationBox);
 }
 CalibrationBox->SetMeshSectionVisible(1,false);
 FBrush level;
 level.Block({0,.0,.0},{.018,.036,.027},Paint(0xffedbd));
 Indicators=level.Build(this,RootComponent,Ink);
}
void ALongqiXR::MoveIndicators(){
 if(!CalibrationBox)return;
 const bool active=Raw[Accelerate]>.25||Raw[Decelerate]>.25||Raw[GripRight]>.5||Raw[GripLeft]>.5||
   Raw[Align]>.5||Raw[Home]>.5||Raw[Switch]>.5||Raw[Guide]>.5||Raw[Strike]>.5||Held;
 CalibrationBox->SetMeshSectionVisible(0,!active);
 CalibrationBox->SetMeshSectionVisible(1,active);
 LeftMarker->SetVisibility(LeftHand->IsTracked()||Simulate);
 RightMarker->SetVisibility(RightHand->IsTracked()||Simulate);
 Indicators->SetRelativeLocation(FVector(2.42,Steer*.81,.98+Raw[ClimbAxis]*.18)*100.);
 if((Checking&&CheckFrame%30==0)||(DoMetrics&&StartTime-LastLog>.66)){
    UE_LOG(LogTemp,Display,TEXT("XR_HAND l=%d r=%d valid=%d calibrated=%d angle=%.2f x=%.2f y=%.2f right=%.2f left=%.2f turn=%.3f active=%d"),
       LeftHand->IsTracked(),RightHand->IsTracked(),Tracking,HasNeutral,LastTwist,Raw[YawAxis],Raw[ClimbAxis],
       Raw[Accelerate],Raw[Decelerate],Steer,active);
    LastLog=StartTime;
 }
}
void ALongqiXR::SetHold(bool hold){
 if(Held==hold)return;
 Held=hold;TraceAt=0.;Steer=0.;Feedback(false);
 if(hold)CancelCasting();
 ForgetClasp26();
 ClearLook();Filter.Center();
 if(!Held)Welcome=false;
 if(Spirit){Spirit->Rider={};Spirit->RiderStrike=false;}
 if(auto* pc=Cast<APlayerController>(GetController()))pc->SetPause(Held);
 if(Record&&Held)SaveTimings();
 if(Held)OpenCabin();
 else if(Panel)Panel->SetVisibility(false);
 UE_LOG(LogTemp,Display,TEXT("XR_HOLD requested=%d world=%d"),Held,UGameplayStatics::IsGamePaused(this));
}
void ALongqiXR::BeginBackground(){
 if(!Background){
    Background=true;SetHold(true);HasNeutral=false;TraceAt=0.;
 }
}
void ALongqiXR::ReturnForeground(){
 Background=false;TraceAt=0.;
 if(Held)OpenCabin();
 // Stay paused until the rider explicitly resumes, without moving the dragon.
}
void ALongqiXR::Feedback(bool play){
 if(play&&(!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()||Held||Background))return;
 if(!play&&BuzzEnd==0.)return;
 if(auto* pc=Cast<APlayerController>(GetController())){
    for(auto h:{EControllerHand::Left,EControllerHand::Right})pc->SetHapticsByValue(play?.56f:0.f,play?.28f:0.f,h);
    BuzzEnd=play?FPlatformTime::Seconds()+.052:0.;
 }
}
void ALongqiXR::RestrictPads27(){
 if(!HandsOnly27()||Held)return;
 // Pausing is always available. All movement, guide, alignment and reset
 // shortcuts from a physical controller are disarmed during hand-only flight.
 for(int i=0;i<ActionCount;++i)if(i!=Hold&&i!=Switch){
    Raw[i]=0.f;Tap[i]=Buttons[i]=false;
 }
}
void ALongqiXR::FlightCommand(Eastern::FControls& c,double dt){
 NominalStep27=dt;
 auto* pc=Cast<APlayerController>(GetController());
 if(!pc)return;
 for(int i=0;i<ActionCount;i++){
    Raw[i]=Input(static_cast<EAxis>(i));
    Tap[i]=!Buttons[i]&&Raw[i]>.52f;Buttons[i]=Raw[i]>.44f;
 }
 RestrictPads27();
 const bool sample=Simulate&&(Empty||Full);
 if(sample){
    const bool press=CheckFrame>=52&&CheckFrame<112;
    const double dz=press?-21.:0.;
    LeftHand->SetRelativeLocation({52.,-20.,-19.});
    RightHand->SetRelativeLocation({52.,20.,-19.+dz});
    if(CheckFrame>=125)RightHand->SetRelativeLocation({52.,-12.,-19.});
    Lens->SetRelativeRotation(FRotator(0.,!MenuCheck&&CheckFrame>11&&CheckFrame<45?55.:0.,0.));
    if(CheckFrame==2)TwoHand=true;
 }
 const FVector span=RightHand->GetRelativeLocation()-LeftHand->GetRelativeLocation();
 Tracking=(sample||(LeftHand->IsTracked()&&RightHand->IsTracked()&&
   LeftHand->CurrentTrackingStatus==ETrackingStatus::Tracked&&RightHand->CurrentTrackingStatus==ETrackingStatus::Tracked))
   &&!span.ContainsNaN()&&span.Size2D()>=14.&&span.Size()<155.&&span.Y>7.;
 LastTwist=Tracking?BankInput(span):0.;
 if(Background||HeadsetOff){VerseLast32=FPlatformTime::Seconds();Steer=0.;ForgetClasp26();return;}
 // A headset can appear after BeginPlay. Never consume a missing first
 // pose as a calibration, or start the course while the runtime warms up.
 const bool hmd=UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
 if(hmd&&!SessionDetected){
    SessionDetected=true;Aligned=false;
    UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::Local);
 }
 if(RequireHmd||SessionDetected){
    if(!hmd||!TrackedHead()){
       if(!Aligned){AwaitFirstPose=true;SetHold(true);}
       else{
          if(LostSince<=0.){
             LostSince=StartTime;
             UE_LOG(LogTemp,Display,TEXT("XR_TRACKING lost start=%.3f"),PilotTime);
          }
          if(StartTime-LostSince>.24){
             SetHold(true);HasNeutral=false;
          }
       }
       if(!LockSkills)CancelCasting();
       Filter.Center();ForgetClasp26();Steer=0.;return;
    }
    if(LostSince>0.){
       if(Held){OpenCabin();AwaitRelease=true;}
       UE_LOG(LogTemp,Display,TEXT("XR_TRACKING restored gap=%.3f held=%d"),StartTime-LostSince,Held);
       LostSince=0.;
    }
 }
 if(!Aligned){
    AlignEyes();
    if(!Aligned)return;
    const bool greet=Intro&&!Empty&&!FParse::Param(FCommandLine::Get(),TEXT("XRDirect"))&&
       (((!Checking||RuntimeTest)&&hmd)||(Checking&&Simulate&&VersePanel32));
    Intro=false;
    if(AwaitFirstPose||greet){
       AwaitFirstPose=false;
       SetHold(greet);
       if(greet){
          Welcome=true;OpenCabin();AwaitRelease=true;
          if(VersePanel32&&Panel){
             FRotator forward=Panel->GetRelativeRotation();
             const FVector centre=Panel->GetRelativeLocation()-forward.Vector()*165.;
             forward.Pitch+=3.;
             VersePanel32->SetRelativeLocationAndRotation(centre,forward);
             VerseAt32=0.;VerseLast32=FPlatformTime::Seconds();
             UE_LOG(LogTemp,Display,TEXT("XR_PROLOGUE32 aligned"));
          }
          return;
       }
    }
 }
 if(VerseAt32>=0.&&TickVerse32(dt))return;
 bool useTracking=hmd||GripDemo26;
#if WITH_EDITOR
 useTracking|=Probe27||RouteTest27;
#endif
 SampleReins(dt,useTracking);
 const bool single=Adapt&&!PairOwns26&&Filter.Single();
 const bool leftOnly=single&&Filter.Source==Reins::ESource::Left;
 const bool modifier=single&&Buttons[leftOnly?GripLeft:GripRight];
 const bool singleHigh=leftOnly&&Tap[Switch];
 if(AwaitRelease){
    if(!Buttons[Align]&&!Buttons[Home]&&!Buttons[Hold]&&!Buttons[Switch])AwaitRelease=false;
    else return;
 }
 if(Tap[Hold]||singleHigh||(HornInput26&&Tap[Switch])||Intent.Menu||pc->WasInputKeyJustPressed(EKeys::P)){
    if(Held&&HornInput26&&Page!=0)ReturnPage27();
    else SetHold(!Held);
    return;
 }
 if(Held){DoCabinInput(pc);return;}
 if((Tap[Home]&&!leftOnly&&(!Adapt||Filter.Source==Reins::ESource::Bar))||pc->WasInputKeyJustPressed(EKeys::Home)||(!Full&&pc->WasInputKeyJustPressed(EKeys::R))){BeginRun();return;}
 if(((Tap[Align]||(leftOnly&&Tap[Home]))&&!modifier)||pc->WasInputKeyJustPressed(EKeys::BackSpace))AlignEyes();
 if((!HornInput26&&Tap[Switch]&&(!Adapt||Filter.Source==Reins::ESource::Bar))||pc->WasInputKeyJustPressed(EKeys::U)){
    TwoHand=!TwoHand;HasNeutral=Tracking;Neutral=LastTwist;Filter.Center();
    UE_LOG(LogTemp,Display,TEXT("XR_HORNS enabled=%d neutral=%.1f valid=%d"),TwoHand,Neutral,HasNeutral);
 }
 const bool pair=Buttons[GripLeft]&&Buttons[GripRight];
 if(Tracking&&!HasNeutral){Neutral=LastTwist;HasNeutral=true;}
 if(Background||Held){Steer=0.;return;}
 const bool use=pair||TwoHand;
 const bool valid=Tracking&&HasNeutral;
 Loss=use&&!valid?Loss+dt:0.;
 double stick=RiderDeadzone(Raw[YawAxis],.12);
 const double bank=Adapt?Intent.Yaw:(use&&valid?CommandTurn(LastTwist,Neutral):0.);
 const double goal=FMath::Abs(stick)>.045?stick:bank;
 if(Adapt&&!Full&&!Intent.Lost){
    const auto aim=PairOwns26?FVector2D(Intent.Yaw,Intent.Climb):
       Filter.Arbitrate25(Raw[YawAxis],Raw[ClimbAxis],dt,Intent);
    // Motion has already passed through the pose stabiliser. Keep a short
    // release so the nose does not coast after the player stops banking.
    const double rate=FMath::Abs(aim.X)<FMath::Abs(Steer)?.034:.056;
    Steer=Reins::Blend(Steer,aim.X,FMath::Min(dt,.066),rate);
    c.Steer=Steer;c.Pitch=aim.Y;
    if(Guided&&Filter.Takeover25(c.Steer,c.Pitch,dt)){
       Guided=false;Filter.UserTime25=0.;
       UE_LOG(LogTemp,Display,TEXT("XR_TAKEOVER25 mode=%s x=%.3f y=%.3f"),Reins::Name(Filter.Source),c.Steer,c.Pitch);
    }
    // Keep both axes on the same system until there is unambiguous intent.
    if(Guided){c.Steer=0.;c.Pitch=0.;}
 }else{
    Steer=LagCommand(Steer,goal,dt);
    c.Steer=Steer;
    c.Pitch=RiderDeadzone(Raw[ClimbAxis],.12);
    if(Adapt&&FMath::Abs(c.Pitch)<.044)c.Pitch=Intent.Climb;
 }
 c.Throttle=FMath::Clamp(double(Raw[Accelerate]-Raw[Decelerate]),-1.,1.);
 c.Slow=Raw[Decelerate]>.94;
 c.Boost=Raw[Accelerate]>.93&&Raw[Decelerate]<.04;
 if(single){
    const double drive=Raw[leftOnly?Decelerate:Accelerate];
    const bool skillKey=(Buttons[leftOnly?Guide:Strike]||Buttons[leftOnly?Home:Align]);
    c.Slow=modifier&&!skillKey;
    c.Throttle=c.Slow?-1.:drive;
    c.Boost=drive>.927&&!modifier;
 }else if(Adapt&&(Filter.Hands()||PairOwns26)){
    c.Throttle=Intent.Throttle;c.Slow=Intent.Brake;c.Boost=Intent.Boost;
 }
 if(Adapt&&Intent.Lost){
    c={};Steer=0.;if(Spirit)Spirit->Rider=c;
    return;
 }
 // A tracked controller is optional. A missing second hand never brakes a guided flight.
 if(!Full){
    const auto down=[pc](FKey k){return pc->IsInputKeyDown(k)?1.:0.;};
    c.Steer=FMath::Clamp(c.Steer+down(EKeys::D)-down(EKeys::A),-1.,1.);
    c.Pitch=FMath::Clamp(c.Pitch+down(EKeys::E)-down(EKeys::X),-1.,1.);
    c.Throttle=FMath::Clamp(c.Throttle+down(EKeys::W)-down(EKeys::S),-1.,1.);
    c.Slow|=pc->IsInputKeyDown(EKeys::LeftControl);
    c.Boost|=pc->IsInputKeyDown(EKeys::LeftShift);
    if((!Atlas||Journey)&&((Tap[Guide]&&!Buttons[GripLeft]&&!single)||pc->WasInputKeyJustPressed(EKeys::G)))Guided=!Guided;
    if(!Empty&&Guided)GuidePortable(c,dt);
 }
 if(Spirit){
    if(HornInput26&&!Guided&&PairOwns26&&!PadsOnly27()&&Clasp26.Stage==Reins::EClasp26::Held&&Clasp26.Loose<=0.){
       c.Grip27=true;c.Weave27=Clasp26.Weave.Energy;
       c.GripPace31=Leisure?0:uint8(GesturePace31);
       c.GripStart31=Clasp26.Grabbed;
    }
    Spirit->Rider=c;
    if(HornInput26&&PairOwns26){
       // A bare grip is a flight command. Triggers and the stick still own pad skills.
       Spirit->VoxPressed=Spirit->RiderVox=Spirit->SlashPressed=Spirit->RiderSlash=Spirit->RiderStrike=false;
       return;
    }
    const bool enabled=!Adapt||!LockSkills;
    const bool horn=Buttons[GripLeft]&&!Buttons[GripRight];
    const bool key=Buttons[leftOnly?Guide:Strike];
    const bool voice=enabled&&(single?(modifier&&Buttons[leftOnly?Home:Align]):horn&&Buttons[Guide]);
    if(!key)BladeKey=false;
    else if(enabled&&Tap[leftOnly?Guide:Strike])BladeKey=single?modifier:horn;
    const bool blade=(enabled&&BladeKey&&key)||(!Full&&pc->IsInputKeyDown(EKeys::Y));
    Spirit->VoxPressed=voice&&!Spirit->RiderVox;Spirit->RiderVox=voice;
    Spirit->SlashPressed=blade&&!Spirit->RiderSlash;Spirit->RiderSlash=blade;
    Spirit->RiderStrike=(!blade&&enabled&&(key||Intent.Thunder))||(!Full&&pc->IsInputKeyDown(EKeys::T));
 }
}
void ALongqiXR::Tick(float seconds){
 if(!Empty&&!Spirit)return;
 ++CheckFrame;
 const double dt=FMath::Clamp(double(seconds),.00001,.075);
 StartTime=FPlatformTime::Seconds();
 // Frame pressure alone must not move the horizon. Keep intermediate
 // terrain visible; only change mesh density on genuinely low system RAM.
 if(Scenery&&!Scenery->Compact&&!Scenery->Tight&&!Held&&!Background&&PilotTime>2.&&
    StartTime-LastMemoryAt>1.){
    LastMemoryAt=StartTime;
    const uint64 remaining=FPlatformMemory::GetStats().AvailablePhysical;
    if(remaining>0&&remaining<936ull*1024ull*1024ull){
       Scenery->Tight=true;Scenery->CurrentCell={-1000,-1000};
       UE_LOG(LogTemp,Warning,TEXT("XR_BUDGET low system memory %llu MiB, retain horizon with lighter innermost mesh"),remaining/(1024ull*1024ull));
    }
 }
 if(Scenery&&Atlas){
    auto& scenery22=*Scenery;
    if(Held||Background||LastBudgetAt<=0.)scenery22.FlightBudget22.Pause();
    else if(PLATFORM_ANDROID||FParse::Param(FCommandLine::Get(),TEXT("XRAutoBudget22"))){
       const int band=Under?1:Spirit->Head.Z<2850.?0:Spirit->Head.Z<14280.?2:3;
       scenery22.Grade22=scenery22.FlightBudget22.Push(band,(StartTime-LastBudgetAt)*1000.);
    }
#if WITH_EDITOR
    if(Checking&&Simulate){
       FParse::Value(FCommandLine::Get(),TEXT("XRStress22="),scenery22.Grade22);
       scenery22.Grade22=FMath::Clamp(scenery22.Grade22,0,2);
    }
#endif
 }
 LastBudgetAt=StartTime;
 if(BuzzEnd>0.&&StartTime>=BuzzEnd)Feedback(false);
 auto* pc=Cast<APlayerController>(GetController());
 if(!pc)return;
#if PLATFORM_ANDROID && !UE_BUILD_SHIPPING
 // Track actual headroom, including the fixed atlases. Keep the counters
 // off the render path and sample at the menu as well as during travel.
 if(Record&&!Background&&CheckFrame%240==87){
    auto& streams=IStreamingManager::Get();
    if(streams.IsTextureStreamingEnabled()){
       const auto& manager=streams.GetTextureStreamingManager();
       const uint64 resident=GRHIGlobals.NonStreamingTextureMemorySizeInKB;
       const uint64 streamed=GRHIGlobals.StreamingTextureMemorySizeInKB;
       UE_LOG(LogTemp,Display,TEXT("XR_POOL29 frame=%d stage=%s limit=%lld need=%lld over=%lld fixed_kib=%llu streamed_kib=%llu"),
          CheckFrame,Held?TEXT("Menu"):*Segment.ToString(),(long long)manager.GetPoolSize(),
          (long long)manager.GetRequiredPoolSize(),(long long)manager.GetMemoryOverBudget(),
          (unsigned long long)resident,(unsigned long long)streamed);
    }
 }
#endif
 if(Record)NoteTiming();
 const bool sampleFrame=WITH_EDITOR&&Checking?CheckFrame%12==7:CheckFrame%96==47;
 if((DoMetrics||Checking||Record)&&!Held&&!Background&&sampleFrame&&GDynamicRHI){
    // Matches stat unit/RHI. These values may include waits. GPU zero
    // means unavailable, never a "zero millisecond" measurement.
    const uint32 gpu=RHIGetGPUFrameCycles();
#if WITH_EDITOR
    if(CheckFrame==127&&GEngine&&GEngine->GameViewport&&GEngine->GameViewport->Viewport){
       const auto dims=GEngine->GameViewport->Viewport->GetSizeXY();
       UE_LOG(LogTemp,Display,TEXT("BENCH21 width=%d height=%d stereo=%d"),dims.X,dims.Y,int(GEngine->IsStereoscopic3D()));
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("XR_SAMPLE section=%s game_ms=%.3f draw_ms=%.3f rhi_ms=%.3f gpu_ms=%.3f calls=%d prim=%d"),
       *Segment.ToString(),FPlatformTime::ToMilliseconds(GGameThreadTime),
       FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(GRHIThreadTime),
       gpu?FPlatformTime::ToMilliseconds(gpu):-1.f,GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0]);
 }
 if(Record&&!Held&&!Background&&(CheckFrame==11||CheckFrame%384==123)){
    auto value=[](const TCHAR* n)->float{auto* v=IConsoleManager::Get().FindConsoleVariable(n);return v?v->GetFloat():-1.f;};
    UE_LOG(LogTemp,Display,TEXT("XR_OPT20 frame=%d map=%s eye_pct=%.1f ffr_request=%.0f vrs=%.0f vrs_attachment=%d fractional=%d"),
        CheckFrame,*GetWorld()->GetMapName(),value(TEXT("xr.SecondaryScreenPercentage.HMDRenderTarget")),value(TEXT("xr.OpenXRFBFoveationLevel")),value(TEXT("r.VRS.Enable")),
        int(GRHISupportsAttachmentVariableRateShading),int(GRHIVariableRateShadingImageDataType==VRSImage_Fractional));
    if(GEngine && GEngine->XRSystem.IsValid()){
       if(auto* hmd=GEngine->XRSystem->GetHMDDevice()){
          const auto ideal=hmd->GetIdealRenderTargetSize();
          const float density=hmd->GetPixelDenity();
          const int32 tick=CheckFrame;
          ENQUEUE_RENDER_COMMAND(JadeSampleVRS20)([tick,ideal,density](FRHICommandListImmediate&){
              UE_LOG(LogTemp,Display,TEXT("XR_HMD20 frame=%d ideal=%dx%d runtime_density=%.3f attachment_enabled=%d hardware_frame=%d"),
                 tick,ideal.X,ideal.Y,density,int(GVRSImageManager.IsAttachmentVRSEnabled()),int(GVRSImageManager.IsHardwareVRSEnabledForFrame()));
          });
       }
    }
 }
 if(!Checking&&StartTime-LastInfo>3.0){
    const bool noHmd=!UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();
    if(noHmd&&RequireHmd&&!SessionDetected){
       if(NoFocusTime==0.)NoFocusTime=StartTime;
       else if(StartTime-NoFocusTime>9.){
          UE_LOG(LogTemp,Error,TEXT("XR_HEADSET_REQUIRED No active OpenXR HMD. Connect the headset before launching."));
          FPlatformMisc::RequestExit(false);
       }
    }else NoFocusTime=0.;
    LastInfo=StartTime;
 }
 if(pc->WasInputKeyJustPressed(EKeys::F10))DoMetrics=!DoMetrics;
 if(Showing!=DoMetrics){
    Showing=DoMetrics;
    for(const auto* key:{TEXT("stat unit"),TEXT("stat fps"),TEXT("stat RHI")})pc->ConsoleCommand(key,false);
 }
 if(pc->WasInputKeyJustPressed(EKeys::F11))SetRec(!Record);
 if(DelaySize>0&&!--DelaySize&&GEngine&&GEngine->GameViewport&&GEngine->GameViewport->Viewport){
    const auto sz=GEngine->GameViewport->Viewport->GetSizeXY();
    UE_LOG(LogTemp,Display,TEXT("XR_BUFFER viewport=%dx%d reduced=%d (confirm eye target with device HUD)"),sz.X,sz.Y,Reduced);
 }
 const bool restarting=AutoRepeat&&!Held&&!Background;
 if(restarting){BeginRun();AutoRepeat=false;}
 Eastern::FControls command;
 FlightCommand(command,dt);
#if PLATFORM_ANDROID && !UE_BUILD_SHIPPING
 if(VisitProof&&!Background&&!Held&&CheckFrame>=96){
    // Exercise consecutive long jumps on the same actor, crossing sea,
    // mountains and orbit. Never enabled on an HMD or a normal launch.
    constexpr int32 Sites[]={10,5,11,14,3,0,12,17,2,8,4,16,9,7,15,18,13,19,1,6};
    const int32 step=(CheckFrame-96)/216;
    const int32 offset=(CheckFrame-96)%216;
    if(step<int32(UE_ARRAY_COUNT(Sites))){
       if(offset==0)LoadRoute(TEXT("World"),Sites[step]);
       if(offset==90){
          UE_LOG(LogTemp,Display,TEXT("SPACE_VISIT index=%d stop=%d wet=%d reduced=%d height_m=%.2f f=%d"),
             step,SpawnPoint,int(Under),int(Reduced),Spirit->Head.Z,CheckFrame);
       }
    }else VisitProof=false;
 }
#endif
 if(LoadRequested){ChangeRoute();return;}
 if(Empty)MoveIndicators();
// Publish the authored skyline and the near cells behind the welcome
 // panel on both renderers. Do not simulate flight during this preload.
 if(Held&&Welcome&&!Background&&!HeadsetOff&&Scenery&&Spirit&&!Scenery->Moon33){
    Scenery->Stream(Spirit->Head,Spirit->Yaw);
 }
 if(!Held&&!Background){
    PilotTime+=dt;
    if(Full)Super::Tick(seconds);
    else {
       APawn::Tick(seconds);
       if(!Empty){
          StepPortable(dt);MountAfterFlight();DrawPortable(dt);
       }
       if(pc->WasInputKeyJustPressed(EKeys::Escape))FPlatformMisc::RequestExit(false);
    }
    if(Spirit){
       if(Full&&Under!=Submerged){Under=Submerged;Feedback(true);}
       if(!LastStrike&&Spirit->Storm.Driving())Feedback(true);
       LastStrike=Spirit->Storm.Driving();
    }
 }
 if(HornInput26)DrawGloves26(dt);
 if(!Held&&!Background)TraceSegment=restarting?FName(TEXT("Restart")):Segment;
 if(Checking&&Simulate&&ThrottleHz>=30&&ThrottleHz<=144){
    const double budget=1./ThrottleHz;
    const double remain=LastThrottleAt+budget-FPlatformTime::Seconds();
    if(remain>0.&&remain<budget*1.1)FPlatformProcess::SleepNoStats(float(remain));
    LastThrottleAt=FPlatformTime::Seconds();
 }
 if(Checking)Validate(dt);
}
void ALongqiXR::Snap(int id){
 if(!WantCapture)return;
#if WITH_EDITOR
 // StartPortable can request a still at frame zero before the video
 // delegate has been registered. Only odd simulation frames go to film.
 if(Film||(Simulate&&FParse::Param(FCommandLine::Get(),TEXT("XRFilm"))&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))))return;
#endif
 FString dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("XRProof"));
 IFileManager::Get().MakeDirectory(*dir,true);
 FString tag=GetWorld()->GetMapName();
 FParse::Value(FCommandLine::Get(),TEXT("XRTag="),tag);
 FString name=FPaths::MakeValidFileName(tag);
 FString file=dir/FString::Printf(TEXT("%s_%04d.png"),*name,id);
 FScreenshotRequest::RequestScreenshot(file,false,false);++ShotCount;
 UE_LOG(LogTemp,Display,TEXT("XR_SHOT %d %s"),id,*file);
}
void ALongqiXR::Validate(double dt){
 const int i=CheckFrame;
 auto test=[this](bool ok,const TCHAR* tag){
    if(!ok){UE_LOG(LogTemp,Error,TEXT("XR_CHECK_FAIL %s"),tag);AnyFailed=true;}
    else UE_LOG(LogTemp,Display,TEXT("XR_CHECK_OK %s"),tag);
 };
 if(i==8){
    test(VerifyReins(),TEXT("reins_transfer_gaze_palm_left_right_horns"));
    if(HornInput26)test(CheckClasp26(),TEXT("palm_dual_horns_motion_only_26"));
    test(Inputs.Num()==ActionCount&&RiderMap&&RiderMap->GetMappings().Num()>=36,TEXT("input_map"));
    test(Lens->GetAttachParent()==Origin&&LeftHand->GetAttachParent()==Origin&&RightHand->GetAttachParent()==Origin&&Lens->bLockToHmd,TEXT("tracking_hierarchy"));
    test(FMath::IsNearlyZero(CommandTurn(3.8,0.))&&CommandTurn(25.,0.)==1.&&CommandTurn(-25.,0.)==-1.,TEXT("calibration_curve"));
    double prev=0.;
    for(int rate:{36,72,90,120}){
       double v=0.;for(int k=0;k<rate/2;k++)v=LagCommand(v,.96,1./rate);
       if(prev>0.&&FMath::Abs(v-prev)>.00001)AnyFailed=true;
       prev=v;
    }
    test(FMath::Abs(prev-.958147)<.001,TEXT("80ms_filter_36_72_90_120Hz"));
 }
#if !PLATFORM_ANDROID
 if(Full&&i==170&&FParse::Param(FCommandLine::Get(),TEXT("XRIslandStats"))){
    TArray<UProceduralMeshComponent*> all;
    GetComponents(all);
    TMap<FString,int32> visible;
    int64 total=0;
    for(auto* part:all){
       int32 faces=0;
       for(int k=0;k<part->GetNumSections();++k){
          auto* mesh=part->GetProcMeshSection(k);
          if(!mesh||!mesh->bSectionVisible)continue;
          faces+=mesh->ProcIndexBuffer.Num()/3;
       }
       total+=faces;
       if(!part->IsVisible()||!part->WasRecentlyRendered(.2f))continue;
       auto* mat=part->GetMaterial(0);
       const auto name=mat?GetNameSafe(mat->GetMaterial()):FString(TEXT("none"));
       visible.FindOrAdd(name)+=faces;
    }
    int32 far=0;
    for(const auto& link:IslandAlternates)if(link.Distant)++far;
    UE_LOG(LogTemp,Display,TEXT("XR_PROC components=%d source=%lld lods=%d distant=%d"),all.Num(),total,IslandAlternates.Num(),far);
    visible.ValueSort([](int32 a,int32 b){return a>b;});
    for(auto& entry:visible){
       UE_LOG(LogTemp,Display,TEXT("XR_PROC_RECENT material=%s faces=%d"),*entry.Key,entry.Value);
    }
 }
#endif
 if(Simulate&&!MenuCheck&&(Empty||Full)){
    if(Empty){
       // Simulate the Neo3 trigger through the real Enhanced Input mapping.
       if(auto* pc=Cast<APlayerController>(GetController())){
          const float force=i>=58&&i<99?.83f:0.f;
          pc->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(TEXT("LongqiNeo_Right_Trigger_Axis")),IE_Axis,force,1));
       }
       if(i==86)test(Raw[Accelerate]>.74,TEXT("neo_trigger_to_box"));
       if(i==134||i==137||i==140)if(auto* pc=Cast<APlayerController>(GetController())){
          const float value=i==134?-.83f:i==137?.82f:0.f;
          for(const TCHAR* key:{TEXT("LongqiNeo_Left_Thumbstick_X"),TEXT("LongqiNeo_Left_Thumbstick_Y")})
             pc->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(key),IE_Axis,value,1));
       }
       if(i==135)test(Raw[YawAxis]<-.6&&Raw[ClimbAxis]<-.6,TEXT("stick_left_dive"));
       if(i==138)test(Raw[YawAxis]>.6&&Raw[ClimbAxis]>.6,TEXT("stick_right_climb"));
       if(i==100||i==116){
          if(auto* pc=Cast<APlayerController>(GetController()))
             pc->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(TEXT("LongqiNeo_Right_B_Click")),IE_Pressed,1.f));
       }
       if(i==102||i==118){
          if(auto* pc=Cast<APlayerController>(GetController()))
             pc->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(TEXT("LongqiNeo_Right_B_Click")),IE_Released,0.f));
       }
       if(i==107)test(Held,TEXT("pause"));
       if(i==120)test(!Held,TEXT("resume"));
    }
    if(i==34)test(FMath::Abs(Steer)<.001&&(!Spirit||FMath::Abs(Spirit->Yaw-CheckHeading)<.05),TEXT("free_head_no_yaw"));
    if(i==92)test(Steer>.78&&FMath::Abs(Seat->GetRelativeRotation().Roll)<.05&&(!Spirit||Spirit->Yaw>CheckHeading+1.5),TEXT("right_hand_down_no_roll"));
    if(i==158)test(!Tracking&&FMath::Abs(Steer)<.1,TEXT("tracking_loss"));
 }
 if(MenuCheck)CheckMenu(i);
#if WITH_EDITOR
 if(Probe27||RouteTest27)Trial27(i);
#endif
#if WITH_EDITOR
 if(GripDemo26&&Spirit){
    const auto& c=Spirit->Rider;
    if(i==52)test(Clasp26.Mask()==0&&Gloves26&&Gloves26->IsVisible(),TEXT("tracked_hands_without_grip"));
    if(i==84)test(Clasp26.Mask()==1&&!Clasp26.Firm()&&!Intent.Yaw&&!Intent.Climb&&!Intent.Throttle,TEXT("one_free_one_docked"));
    if(i==126)test(Clasp26.Firm()&&!Guided&&Gloves26&&Gloves26->IsVisible()&&FMath::Abs(c.Steer)<.01,TEXT("grip_takeover_neutral"));
    if(i==188)test(c.Steer>.34,TEXT("grasp_bank_right"));
    if(i==268)test(c.Steer<-.33,TEXT("grasp_bank_left"));
    if(i==351)test(c.Pitch>.30,TEXT("grasp_climb"));
    if(i==419)test(c.Pitch<-.2,TEXT("grasp_dive"));
    if(i==498)test(c.Throttle>.31,TEXT("grasp_forward"));
    if(i==591)test(c.Throttle<-.36,TEXT("grasp_slow"));
    if(i==656)test(Clasp26.Mask()==1&&!Clasp26.Firm()&&c.Steer==0.&&c.Pitch==0.&&c.Throttle==0.,TEXT("single_release_glide"));
    if(i==677)test(Clasp26.Mask()==0&&Gloves26&&Gloves26->IsVisible(),TEXT("release_to_live_hands"));
    if(i==827)test(Gloves26&&!Gloves26->IsVisible(),TEXT("tracking_out_fade"));
    if(Spirit->RiderStrike||Spirit->RiderSlash||Spirit->RiderVox||Intent.Thunder)test(false,TEXT("basic_no_cast"));
 }
 if(GripDemo26&&WantCapture){
    for(int id:{32,52,68,74,79,84,91,96,101,106,110,126,188,245,268,298,351,419,456,498,546,591,637,649,656,664,677,718,769,827})
       if(i==id)Snap(i);
 }
#endif
 if(i==10||i==36||i==86||i==156||(Empty&&i==107)||(RuntimeTest&&(i==28||i==149||i==273)))Snap(i);
 if(Spirit&&(i%72==0||i==EndFrame||i==15)){
    const auto& d=*Spirit;
    UE_LOG(LogTemp,Display,TEXT("XR_FLIGHT f=%d t=%.2f segment=%s p=%s yaw=%.2f pitch=%.2f v=%.2f cmd=%.3f,%.3f,%.3f wet=%d mode=%d"),
       i,PilotTime,*Segment.ToString(),*d.Head.ToString(),d.Yaw,d.Tilt,d.Speed,d.Rider.Steer,d.Rider.Pitch,d.Rider.Throttle,Under,int(d.Mode));
    if(d.Head.ContainsNaN()||d.Joints.Num()!=Eastern::FCloudDragon::Links+1||d.Joints.Last().P.ContainsNaN())test(false,TEXT("dragon_pose"));
 }
#if WITH_EDITOR
 if(Film){
    if(i>=EndFrame){
       const bool ok=Film->Close()&&FramesWritten==EndFrame/2;
       UE_LOG(LogTemp,Display,TEXT("XR_FILM frames=%d w=%d h=%d ok=%d"),FramesWritten,FilmWidth,FilmHeight,ok);
       if(!ok)AnyFailed=true;
       Film.Reset();UGameViewportClient::OnScreenshotCaptured().Remove(FilmHandle);FilmHandle.Reset();
    }else if(i%2==1){
       FScreenshotRequest::RequestScreenshot(false);
       ++ShotCount;
    }
 }
#endif
 if(i>=EndFrame){
    if(RuntimeTest)test(!Simulate&&UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled(),TEXT("runtime_session"));
    if(MenuCheck){
       const bool sites=FParse::Param(FCommandLine::Get(),TEXT("XRSitesTest22"));
       const bool visit=FParse::Param(FCommandLine::Get(),TEXT("XRVisit27"));
       const bool court=FParse::Param(FCommandLine::Get(),TEXT("XRCourtMenu32"));
       const bool moon33=FParse::Param(FCommandLine::Get(),TEXT("XRMoonMenu33"));
       int wildlife=0;
       FParse::Value(FCommandLine::Get(),TEXT("SpaceAnimal="),wildlife);
       int expected=sites?(FParse::Param(FCommandLine::Get(),TEXT("XREstuaryTest"))?12:FParse::Param(FCommandLine::Get(),TEXT("XRForestTest"))?11:10):2;
       if(visit)expected=15;
       if(wildlife)expected=wildlife;
       if(court)expected=19;
       if(moon33)expected=20;
       test(!MenuTestStart&&Atlas&&SpawnPoint==expected&&!Held&&(!sites||LowMotion22),TEXT("select_world_from_controller"));
#if WITH_EDITOR
       if(moon33&&FParse::Param(FCommandLine::Get(),TEXT("XRMoonRide33"))){
          test(Scenery&&Scenery->Moon33&&Spirit&&JadeField::Lunar()&&!Under&&(Spirit->Head-CheckStart).Size()>200.,TEXT("moon33_free_flight"));
       }
       if(court&&FParse::Param(FCommandLine::Get(),TEXT("XRCourtRide32"))){
          const FVector rel=Spirit?Spirit->Head-FVector(-24200.,13000.,0.):FVector::ZeroVector;
          const double run=rel.Y*.9743700647852352-rel.X*.224951054343865;
          test(Spirit&&Spirit->CourtClear32&&run<15.&&FMath::Abs(rel.Z+219.4)<9.,TEXT("passed_jade_oculus"));
          UE_LOG(LogTemp,Display,TEXT("XR_PASS32 y=%.3f z=%.2f"),run,rel.Z);
       }
#endif
    }
    if(TourTest)test(LapNumber>=1&&((Journey&&(Seen&127)==127)||(!Journey&&(Seen&15)==15)||LoopRoute),TEXT("required_route"));
    SaveTimings();
    UE_LOG(LogTemp,Display,TEXT("XR_DONE map=%s frames=%d draws=%d seen=%d failed=%d"),*GetWorld()->GetMapName(),CheckFrame,ShotCount,Seen,AnyFailed);
    FPlatformMisc::RequestExit(false);
 }
}
void ALongqiXR::NoteTiming(){
 if(Held||Background){TraceAt=0.;return;}
 if(TraceAt>0.&&Intervals.Num()<360000){
    Intervals.Add({TraceSegment,float((StartTime-TraceAt)*1000.)});
#if PLATFORM_ANDROID
    // Summarise non-overlapping windows; no file writes in flight. Include
    // stalls before a pause, never the time spent waiting at the menu.
    const int32 n=Intervals.Num();
    if(n%120==0){
       double ms=0.,slowest=0.;
       for(int32 i=n-120;i<n;++i){
          const double frame=Intervals[i].Dt;
          ms+=frame;slowest=FMath::Max(slowest,frame);
       }
       UE_LOG(LogTemp,Display,TEXT("XR_NEO_FLIGHT n=%d segment=%s t=%.2f app_fps=%.2f max_ms=%.2f calls=%d triangles=%d free_mib=%llu"),
          n,*TraceSegment.ToString(),PilotTime,120000./FMath::Max(ms,.001),slowest,
          int(GNumDrawCallsRHI[0]),int(GNumPrimitivesDrawnRHI[0]),
          FPlatformMemory::GetStats().AvailablePhysical/(1024ull*1024ull));
    }
#endif
 }
 TraceAt=StartTime;TraceSegment=Segment;
}
void ALongqiXR::SaveTimings(){
 if(!Intervals.Num())return;
 const FString folder=FPaths::ProjectSavedDir()/TEXT("XRFrames");
 IFileManager::Get().MakeDirectory(*folder,true);
 const FString output=folder/FString::Printf(TEXT("%s-%s-%d.csv"),*GetWorld()->GetMapName(),
    *FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S")),CheckFrame);
 FString lines=TEXT("segment,dt_ms\n");lines.Reserve(Intervals.Num()*28);
 for(auto& sample:Intervals)lines.Appendf(TEXT("%s,%.4f\n"),*sample.At.ToString(),sample.Dt);
 if(FFileHelper::SaveStringToFile(lines,*output,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
    UE_LOG(LogTemp,Display,TEXT("XR_CSV saved=%s count=%d"),*output,Intervals.Num());Intervals.Reset();
 }else UE_LOG(LogTemp,Error,TEXT("XR_CSV cannot save %s"),*output);
 TraceAt=0.;
}
void ALongqiXR::EndPlay(const EEndPlayReason::Type reason){
#if WITH_EDITOR
 if(FilmHandle.IsValid())UGameViewportClient::OnScreenshotCaptured().Remove(FilmHandle);
 Film.Reset();
#endif
#if !PLATFORM_ANDROID
 BufferTest(false);
#endif
 FCoreDelegates::VRHeadsetLost.RemoveAll(this);
 FCoreDelegates::VRHeadsetReconnected.RemoveAll(this);
 FCoreDelegates::VRHeadsetRemovedFromHead.RemoveAll(this);
 FCoreDelegates::VRHeadsetPutOnHead.RemoveAll(this);
 FCoreDelegates::ApplicationWillEnterBackgroundDelegate.RemoveAll(this);
 FCoreDelegates::ApplicationHasEnteredForegroundDelegate.RemoveAll(this);
 FCoreDelegates::ApplicationWillDeactivateDelegate.RemoveAll(this);
 FCoreDelegates::ApplicationHasReactivatedDelegate.RemoveAll(this);
 Feedback(false);SaveTimings();
 if(!Full&&!Empty)StopPortable();
 if(!Full)ConfigureLightRoute(false);
 else SetIslandBudget(false);
 Super::EndPlay(reason);
}
