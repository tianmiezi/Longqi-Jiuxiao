#include "LongqiXR.h"
#include "CabinLabels.h"
#include "Misc/ConfigCacheIni.h"
#include "JadeScenery.h"
#include "Camera/CameraComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "HAL/IConsoleManager.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
namespace Row = CabinLabel;
const TCHAR* ResolutionTarget=TEXT("xr.SecondaryScreenPercentage.HMDRenderTarget");
}
void ALongqiXR::SetupCabin(){
 auto has=[](const TCHAR* id){
    return FPackageName::DoesPackageExist(FString(TEXT("/Game/XR/XR_"))+id);
 };
 CanJourney=has(TEXT("Voyage"));
 CanRiver=has(TEXT("River"));
 CanAtlas=has(TEXT("World"));
 CanSmoke=has(TEXT("Smoke"));
#if !PLATFORM_ANDROID
 CanIsland=has(TEXT("Island"));
#endif
 CabinMat=LoadObject<UMaterialInterface>(nullptr,HornInput26?TEXT("/Game/XRKit/M_Cabin27.M_Cabin27"):TEXT("/Game/XRKit/M_Cabin.M_Cabin"));
 if(!CabinMat){AnyFailed=true;UE_LOG(LogTemp,Error,TEXT("XR_CABIN_MISSING"));return;}
 Panel=NewObject<UProceduralMeshComponent>(this);
 Panel->SetupAttachment(Origin);
 Panel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Panel->SetGenerateOverlapEvents(false);
 Panel->SetCanEverAffectNavigation(false);
 Panel->SetCastShadow(false);Panel->bUseAsOccluder=false;
 Panel->SetTranslucentSortPriority(3000);
 MenuInk=UMaterialInstanceDynamic::Create(CabinMat,this);
 Panel->SetMaterial(0,MenuInk);
 Panel->SetVisibility(false);
 Panel->RegisterComponent();
 if(auto* resolution=IConsoleManager::Get().FindConsoleVariable(ResolutionTarget)){
    InitialScale=FMath::Clamp(double(resolution->GetFloat()),30.,300.);
#if PLATFORM_ANDROID
    // The boot setting is already 80 percent. Never compound it on travel.
    Reduced=InitialScale<90.;InitialScale=100.;
#endif
 }
 UE_LOG(LogTemp,Display,TEXT("XR_CABIN maps=Smoke:%d River:%d Voyage:%d World:%d Island:%d scale=%.1f"),
       CanSmoke,CanRiver,CanJourney,CanAtlas,CanIsland,InitialScale);
}
void ALongqiXR::HomePage(){
 Page=0;Cursor=0;MenuReady=false;ClearLook();
 DrawCabin();
}
void ALongqiXR::OpenCabin(){
 if(!Panel||!Held)return;
 // The pause surface stays still in the tracking space. It does not follow
 // head rotation. At 1.65 m its centre lies slightly below eye level.
 auto facing=Lens->GetRelativeRotation();
 FVector origin=Lens->GetRelativeLocation();
 if(UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()&&UHeadMountedDisplayFunctionLibrary::HasValidTrackingPosition())
    UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(facing,origin);
 facing.Roll=0.;facing.Pitch=FMath::Clamp(facing.Pitch-3.,-26.,20.);
 Panel->SetRelativeLocationAndRotation(origin+facing.Vector()*165.,facing);
 HomePage();
 Panel->SetVisibility(true);
}
#include "Cabin27.inl"
#include "Prologue32.inl"
void ALongqiXR::DrawCabin(){
 if(!Panel||!Held)return;
 if(HornInput26){ProjectMenu27();return;}
 Choices.Reset();
 auto add=[&](uint8 id){Choices.Add(id);};
 uint8 title=Welcome?Row::Welcome:Row::Title;
 const bool journey=!Full&&!Empty&&(!Atlas||Journey);
 switch(Page){
 case 1:
    title=Row::WorldTitle;
    for(uint8 k=Row::Peak;k<=Row::Space;k++)add(k);
    for(uint8 k=Row::Reeds;k<=Row::Coral;k++)add(k);
    add(Row::Return);
    break;
 case 2:
    title=Row::OptionTitle;
    add(Row::Aim);add(TwoHand?Row::HandOn:Row::HandOff);
    if(journey)add(Guided?Row::PilotOn:Row::PilotOff);
    if(Atlas)add(LowMotion22?Row::CalmOn:Row::CalmOff);
    if(!Empty)add(Leisure?Row::ComfortOn:Row::ComfortOff);
    if(journey)add(LoopRoute?Row::LoopOn:Row::LoopOff);
    add(DoMetrics?Row::StatsOn:Row::StatsOff);
    add(Record?Row::RecordOn:Row::RecordOff);
    add(Reduced?Row::Buffer80:Row::Buffer100);
    if(Scenery)add(Row::Quality);
    add(Row::Return);
    break;
 case 3:
    title=Row::HelpTitle;
    add(Row::Return);
    break;
 case 4:
    title=Row::QualityTitle;
    if(Scenery){
       add(Scenery->SkipDragon?Row::DrOff:Row::DrOn);
       add(Scenery->SkipFoliage?Row::FoliageOff:Row::FoliageOn);
       add(Scenery->SkipSurface?Row::WaterOff:Row::WaterOn);
       add(Scenery->SkipFX?Row::FXOff:Row::FXOn);
       add(CompactPreset?Row::CompactOn:Row::CompactOff);
    }
    add(Row::Return);
    break;
 default:
    add(Welcome?Row::Go:Row::Ride);
    if(CanIsland&&!Full)add(Row::Island);
    if(CanAtlas)add(Row::Atlas);
    if((CanJourney||CanAtlas)&&!Journey)add(Row::Journey);
    if(!Empty&&!Welcome)add(Row::Again);
    if(!CanAtlas&&CanRiver&&(Full||Empty||Journey)&&(!Welcome||!CanJourney))add(Row::River);
    if(CanSmoke&&!Empty&&!Welcome)add(Row::Smoke);
    add(Row::Options);add(Row::Keys);add(Row::Quit);
    break;
 }
 Cursor=FMath::Clamp(Cursor,0,Choices.Num()-1);
 TArray<FVector> pos;
 TArray<FVector2D> uv;
 TArray<FColor> colors;
 TArray<int32> idx;
 int offset=0;
 const int rows=Choices.Num()+2+(Page==3?7:0);
 const double width=164.,height=10.25;
 auto stripe=[&](uint8 which,FColor style){
    const double top=(rows*.5-offset)*height;
    const double y=(which%64+.011)/64.,end=(which%64+.989)/64.;
    const double left=(which/64+.001)*.5,right=(which/64+.999)*.5;
    int k=pos.Num();
    pos.Add({0.,-.5*width,top});pos.Add({0.,.5*width,top});
    pos.Add({0.,.5*width,top-height});pos.Add({0.,-.5*width,top-height});
    uv.Emplace(left,y);uv.Emplace(right,y);uv.Emplace(right,end);uv.Emplace(left,end);
    for(int j=0;j<4;j++)colors.Add(style);
    idx.Append({k,k+1,k+2,k,k+2,k+3});
    offset++;
 };
 stripe(title,FColor::Green);
 if(Page==3)for(uint8 k=Row::Key1;k<=Row::Key7;++k)stripe(k,FColor::Black);
 for(int i=0;i<Choices.Num();i++)stripe(Choices[i],i==Cursor?FColor::Red:FColor::Black);
 stripe(Page==3?Row::Apply:Row::Help,FColor::Blue);
 Panel->CreateMeshSection(0,pos,idx,{},uv,colors,{},false);
}
void ALongqiXR::BufferTest(bool reduce){
 if(Reduced==reduce)return;
 auto* cv=IConsoleManager::Get().FindConsoleVariable(ResolutionTarget);
 if(!cv)return;
 cv->Set(float(InitialScale*(reduce?.80:1.)),ECVF_SetByConsole);
 Reduced=reduce;
 DelaySize=60;
 UE_LOG(LogTemp,Display,TEXT("XR_BUFFER request=%.1f effective_setting=%.1f has_hmd=%d"),
   InitialScale*(reduce?.80:1.),cv->GetFloat(),UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled()); 
}
void ALongqiXR::SetRec(bool enable){
 if(Record==enable)return;
 if(Record)SaveTimings();
 TraceAt=0.;Record=enable;
 if(Record)Intervals.Reserve(100000);
 UE_LOG(LogTemp,Display,TEXT("XR_RECORD enabled=%d"),Record);
}
void ALongqiXR::SetTourSpeed(){
 if(Spirit)Spirit->ComfortLimit=Leisure?14.:Full?46.:Atlas?83.:35.;
}
void ALongqiXR::LoadRoute(const TCHAR* target,int stop){
 TargetMap=FString(TEXT("/Game/XR/XR_"))+target;
 if(!FPackageName::DoesPackageExist(TargetMap)){
   UE_LOG(LogTemp,Error,TEXT("XR_MISSING_ROUTE %s"),*TargetMap);AnyFailed=true;return;
 }
 TargetStop=stop;LoadRequested=true;
}
void ALongqiXR::ChangeRoute(){
 LoadRequested=false;
 SaveTimings();Feedback(false);
 UE_LOG(LogTemp,Display,TEXT("XR_TRAVEL destination=%s stop=%d"),*TargetMap,TargetStop);
 // All 20 atlas entries share the same map. Preserve its resident survey,
 // OpenXR swapchain, gesture settings and scene assets when changing sites.
 if(Atlas&&Scenery&&!Scenery->Moon33&&Spirit&&TargetMap==TEXT("/Game/XR/XR_World")&&TargetStop>=0&&TargetStop<=19){
    const double start=FPlatformTime::Seconds();
    SetHold(false);
    SpawnPoint=TargetStop;Journey=SpawnPoint==6;MenuTestStart=false;AutoRepeat=false;
    Welcome=false;Intro=false;AwaitRelease=true;ControllerWindow26=0.;Intent={};
    HasNeutral=false;MenuPinch27=MenuTap27=false;
    LastBudgetAt=0.;LastInfo=0.;TraceAt=0.;LapNumber=0;
#if PLATFORM_ANDROID && !UE_BUILD_SHIPPING
    CabinProof=false;
#endif
    BeginRun();
    TraceSegment=Segment;
    UE_LOG(LogTemp,Display,TEXT("SPACE_ARRIVE stop=%d map_reused=1 underwater=%d reduced=%d game_ms=%.3f"),
       SpawnPoint,int(Under),int(Reduced),1000.*(FPlatformTime::Seconds()-start));
    return;
 }
#if !PLATFORM_ANDROID
 BufferTest(false);
#endif
 SetHold(false);
 const FString opts=FString::Printf(TEXT("Landing=%d?Cabin=1?Compact=%d?Calm22=%d?Controls27=%d?Pace31=%d"),TargetStop,CompactPreset,LowMotion22,InputMode27,GesturePace31);
 UGameplayStatics::OpenLevel(this,FName(*TargetMap),true,opts);
}
void ALongqiXR::Decide(int id){
 UE_LOG(LogTemp,Display,TEXT("XR_CHOICE page=%d index=%d row=%d"),Page,Cursor,id);
 if(HornInput26){
    switch(id){
    case Row::Return:case Row::Cancel27:ReturnPage27();return;
    case Row::Atlas:MenuMode27(1);return;
    case Row::Next27:MenuMode27(5);return;
    case Row::WildSites27:MenuMode27(10);return;
    case Row::Stag27:LoadRoute(TEXT("World"),13);return;
    case Row::Whale27:LoadRoute(TEXT("World"),14);return;
    case Row::Pod27:LoadRoute(TEXT("World"),15);return;
    case Row::Turtle28:LoadRoute(TEXT("World"),16);return;
    case Row::Manta28:LoadRoute(TEXT("World"),17);return;
    case Row::Egret28:LoadRoute(TEXT("World"),18);return;
    case Row::Options:MenuMode27(2);return;
    case Row::CurrentAuto27:case Row::CurrentBare27:case Row::CurrentPad27:MenuMode27(6);return;
    case Row::Auto27:case Row::Bare27:case Row::Pad27:
       FlightSource27(id-Row::Auto27);MenuMode27(2);return;
    case Row::SelectedAuto27:case Row::SelectedBare27:case Row::SelectedPad27:MenuMode27(2);return;
    case Row::PaceSlow31:case Row::PaceMedium31:case Row::PaceFast31:
       if(Page==11){SetGesturePace31(id-Row::PaceSlow31);MenuMode27(2);}
       else MenuMode27(11);
       return;
    case Row::Flight27:MenuMode27(7);return;
    case Row::Display27:MenuMode27(4);return;
    case Row::Detail27:MenuMode27(8);return;
    case Row::Keys:MenuMode27(3);return;
    case Row::Court32:LoadRoute(TEXT("World"),19);return;
    case Row::Estuary27:LoadRoute(TEXT("World"),12);return;
    case Row::Grove:LoadRoute(TEXT("World"),11);return;
    case Row::Moon33:MenuMode27(12);return;
    case Row::MoonHome33:case Row::MoonPlain33:case Row::MoonGorge33:case Row::MoonBasin33:
    case Row::MoonCliff33:case Row::MoonCrater33:case Row::MoonWest33:case Row::MoonFar33:case Row::MoonClaw33:
       LoadRoute(TEXT("World"),20+(id-Row::MoonHome33));return;
    case Row::Quit:MenuMode27(9);return;
    case Row::QuitNow27:id=Row::Quit;break;
    default:break;
    }
 }
 auto open=[&](int page){Page=page;Cursor=0;MenuReady=false;ClearLook();};
 switch(id){
 case Row::Go:case Row::Ride:SetHold(false);return;
 case Row::Again:BeginRun();return;
 case Row::Journey:if(CanAtlas&&!Full)LoadRoute(TEXT("World"),6);else LoadRoute(TEXT("Voyage"));return;
 case Row::River:LoadRoute(TEXT("River"));return;
 case Row::Island:LoadRoute(TEXT("Island"));return;
 case Row::Smoke:LoadRoute(TEXT("Smoke"));return;
 case Row::Atlas:open(1);break;
 case Row::Peak:case Row::Lake:case Row::Ice:case Row::Valley:case Row::Offshore:case Row::Space:
    LoadRoute(TEXT("World"),id-Row::Peak);return;
 case Row::Reeds:case Row::Bath:case Row::Cavern:case Row::Coral:
    LoadRoute(TEXT("World"),7+id-Row::Reeds);return;
 case Row::CalmOn:case Row::CalmOff:
    LowMotion22=!LowMotion22;
    UE_LOG(LogTemp,Display,TEXT("XR_CALM22 enabled=%d"),LowMotion22);break;
 case Row::Options:open(2);break;
 case Row::Keys:open(3);break;
 case Row::Quality:open(4);break;
 case Row::Return:open(Page==4?2:0);break;
 case Row::HandOn:case Row::HandOff:
    TwoHand=!TwoHand;HasNeutral=Tracking;Neutral=LastTwist;Filter.Center();break;
 case Row::Aim:AlignEyes();SetHold(false);return;
 case Row::PilotOn:case Row::PilotOff:Guided=!Guided;break;
 case Row::ComfortOn:case Row::ComfortOff:Leisure=!Leisure;SetTourSpeed();break;
 case Row::LoopOn:case Row::LoopOff:LoopRoute=!LoopRoute;break;
 case Row::StatsOn:case Row::StatsOff:DoMetrics=!DoMetrics;break;
 case Row::RecordOn:case Row::RecordOff:SetRec(!Record);break;
 case Row::Buffer80:case Row::Buffer100:BufferTest(!Reduced);break;
 case Row::DrOn:case Row::DrOff:
    if(Scenery){
       Scenery->SkipDragon=!Scenery->SkipDragon;
       Loong->SetVisibility(!Scenery->SkipDragon);
       if(Crown)Crown->SetVisibility(!Scenery->SkipDragon&&!CompactPreset);
       if(Spirit)Spirit->HidePortableSkin=Scenery->SkipDragon;
    }
    break;
 case Row::CompactOff:case Row::CompactOn:
 case Row::FoliageOn:case Row::FoliageOff:case Row::WaterOn:case Row::WaterOff:
    if(Scenery&&Spirit){
       if(id==Row::CompactOff||id==Row::CompactOn){
          if(!FitPortableRig(!CompactPreset))break;
          CompactPreset=!CompactPreset;Scenery->Compact=CompactPreset;Scenery->Tight=false;Pressure=0.;
          if(Scenery->Moon33)break;
          Scenery->Globe->DestroyComponent();Scenery->Planet();
          Scenery->Layer->DestroyComponent();Scenery->SeaMirror->DestroyComponent();Scenery->Horizon();
          UE_LOG(LogTemp,Display,TEXT("XR_RANGE compact=%d"),CompactPreset);
       }else if(id==Row::WaterOn||id==Row::WaterOff)Scenery->SkipSurface=!Scenery->SkipSurface;
       else Scenery->SkipFoliage=!Scenery->SkipFoliage;
       for(auto& pair:Scenery->Live)pair.Value.Clear();
       Scenery->End();
       Scenery->Stream(Spirit->Head,Spirit->Yaw,true);
       Scenery->Render(Lens->GetComponentLocation()*.01+Scenery->LocalOffset,Spirit->Yaw,PilotTime,.016,Under);
    }
    break;
 case Row::FXOn:case Row::FXOff:
    if(Scenery){
       Scenery->SkipFX=!Scenery->SkipFX;
       if(Scenery->Sparks)Scenery->Sparks->SetVisibility(!Scenery->SkipFX);
    }
    break;
 case Row::Quit:SaveTimings();Feedback(false);FPlatformMisc::RequestExit(false);return;
 default:break;
 }
 DrawCabin();
}
void ALongqiXR::DoCabinInput(APlayerController* pc){
 if(!Panel||!Held||!Choices.Num()||LoadRequested)return;
 const float axis=Raw[ClimbAxis];
 if(FMath::Abs(axis)<.32f)MenuReady=true;
 int move=0;
 if(pc->WasInputKeyJustPressed(EKeys::Up))move=-1;
 if(pc->WasInputKeyJustPressed(EKeys::Down))move=1;
 if(MenuReady&&FMath::Abs(axis)>.64f){move=axis<0.?1:-1;MenuReady=false;}
 if(move){
    ClearLook();
    Cursor=(Cursor+move+Choices.Num())%Choices.Num();
    DrawCabin();
 }
 if(GazeSelect(HornInput26?MenuTap27:Intent.PinchTap,move!=0||FMath::Abs(axis)>.33))return;
 if(Tap[Align]||(HornInput26&&Tap[Home])||(Adapt&&Filter.Source==Reins::ESource::Left&&Tap[Home])||pc->WasInputKeyJustPressed(EKeys::Enter)){
    ClearLook();Decide(Choices[Cursor]);
 }
}
// Exercise the same Neo3 keys a standalone player uses, including inputs
// while the world is paused. No calls to the selection handler from this test.
void ALongqiXR::CheckMenu(int i){
 auto* pc=Cast<APlayerController>(GetController());
 if(!pc||!MenuTestStart)return;
 auto click=[&](const TCHAR* key,int frame){
    if(i==frame||i==frame+2)pc->InputKey(FInputKeyEventArgs::CreateSimulated(
       FKey(key),i==frame?IE_Pressed:IE_Released,i==frame?1.f:0.f));
 };
#if WITH_EDITOR
 const bool moon33=FParse::Param(FCommandLine::Get(),TEXT("XRMoonMenu33"));
 const bool court32=moon33||FParse::Param(FCommandLine::Get(),TEXT("XRCourtMenu32"));
 if(!court32)
#endif
    click(TEXT("LongqiNeo_Right_B_Click"),14);
#if WITH_EDITOR
 if(court32&&(i==180||i==217))Snap(i);
 if(court32||FParse::Param(FCommandLine::Get(),TEXT("XRSitesTest22"))){
    // Inject the mapped controller events instead of invoking Decide().
    // Toggle the comfort option, return to the atlas and take the last stop.
    if(i>=(court32?224:24)&&Held&&!Choices.IsEmpty()&&!LoadRequested){
       int wanted=Page==2?(LowMotion22?Row::Return:Row::CalmOff):
                  Page==1?Row::Coral:LowMotion22?Row::Atlas:Row::Options;
       if(HornInput26){
          if(Page==2)wanted=LowMotion22?Row::Return:Row::Flight27;
          if(Page==7)wanted=LowMotion22?Row::Return:Row::CalmOff;
          if(Page==1)wanted=FParse::Param(FCommandLine::Get(),TEXT("XREstuaryTest"))?Row::Estuary27:Row::Next27;
          if(Page==5)wanted=FParse::Param(FCommandLine::Get(),TEXT("XRForestTest"))?Row::Grove:Row::Coral;
          int wildlife=0;
          FParse::Value(FCommandLine::Get(),TEXT("SpaceAnimal="),wildlife);
          if(wildlife&&Page==5)wanted=Row::WildSites27;
          if(wildlife&&Page==10){
             const int route[]={Row::Stag27,Row::Whale27,Row::Pod27,Row::Turtle28,Row::Manta28,Row::Egret28};
             wanted=wildlife>=13&&wildlife<=18?route[wildlife-13]:-1;
          }
       }
       if(court32)wanted=Page==12?Row::MoonHome33:Page==1?(moon33?Row::Moon33:Row::Court32):Row::Atlas;
       int pick=Choices.Find(uint8(wanted));
       if(pick<0){UE_LOG(LogTemp,Error,TEXT("XR_CHECK_FAIL menu22 target=%d page=%d"),wanted,Page);AnyFailed=true;return;}
       const int phase=i%8;
       const bool advance=pick!=Cursor;
       if(!advance&&phase==6)Snap(i);
       if(!advance&&phase==0)pc->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(TEXT("LongqiNeo_Right_A_Click")),IE_Pressed,1.f));
       if(phase==2)pc->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(TEXT("LongqiNeo_Right_A_Click")),IE_Released,0.f));
       pc->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(TEXT("LongqiNeo_Left_Thumbstick_Y")),IE_Axis,(advance&&phase==0)?-.95f:0.f,1));
    }
    return;
 }
#endif
 // Smoke: resume, voyage, river, world. Then first mountain, lake, snow.
 const bool down=HornInput26?(i==23||i==48||i==55||i==62||i==68):(i==23||i==30||i==37||i==55||i==62);
 pc->InputKey(FInputKeyEventArgs::CreateSimulated(FKey(TEXT("LongqiNeo_Left_Thumbstick_Y")),IE_Axis,down?-.95f:0.f,1));
 click(TEXT("LongqiNeo_Right_A_Click"),45);
 click(TEXT("LongqiNeo_Right_A_Click"),71);
 if(i==41||i==(HornInput26?70:67))Snap(i);
 if(i==41&&(!Held||!Choices.IsValidIndex(Cursor)||Choices[Cursor]!=Row::Atlas))AnyFailed=true;
 if(i==(HornInput26?70:67)&&(!Held||!Choices.IsValidIndex(Cursor)||Choices[Cursor]!=Row::Ice))AnyFailed=true;
 if(i==69&&AnyFailed){
    UE_LOG(LogTemp,Error,TEXT("XR_MENU_TEST_FAILED page=%d cursor=%d held=%d"),Page,Cursor,Held);
    FPlatformMisc::RequestExit(false);
 }
}
void ALongqiXR::PauseAfterLoss(){
 HeadsetOff=true;
 SetHold(true);HasNeutral=false;TraceAt=0.;
}
void ALongqiXR::ReturnAfterLoss(){
 HeadsetOff=false;TraceAt=0.;
 if(Held)OpenCabin();
}
