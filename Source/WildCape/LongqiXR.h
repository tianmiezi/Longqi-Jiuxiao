#pragma once
#include "CoreMinimal.h"
#include "Cape.h"
#include "ReinInput.h"
#include "HornGrip26.h"
#include "LongqiXR.generated.h"

class UMotionControllerComponent;
class UInputAction;
class UEnhancedInputComponent;
class UInputMappingContext;
class UProceduralMeshComponent;
class UMaterialInterface;
struct FJadeScenery;
struct FVambrace26;

UCLASS()
class WILDCAPE_API ALongqiXRMode : public AGameModeBase {
 GENERATED_BODY()
public:
 ALongqiXRMode();
};

UCLASS()
class WILDCAPE_API ALongqiXR : public AExplorer {
 GENERATED_BODY()
public:
 ALongqiXR();
 void BeginPlay() override;
 void SetupPlayerInputComponent(UInputComponent* component) override;
 void Tick(float seconds) override;
 void EndPlay(const EEndPlayReason::Type reason) override;
private:
 bool HasRiderView()const override{return true;}
 void MountAfterFlight() override;
 UPROPERTY() TObjectPtr<USceneComponent> Seat;
 UPROPERTY() TObjectPtr<class UFlightMeshComponent> Crown;
 int32 CrownVerts=0,CrownFaces=0;
 TArray<int32> HiddenSkull22;
 bool RearView22=false;
 bool LoadCrown();
 UPROPERTY() TObjectPtr<USceneComponent> Origin;
 UPROPERTY() TObjectPtr<UMotionControllerComponent> LeftHand;
 UPROPERTY() TObjectPtr<UMotionControllerComponent> RightHand;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> LeftMarker;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> RightMarker;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> CalibrationBox;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Indicators;
 UPROPERTY() TObjectPtr<UEnhancedInputComponent> Pad;
 UPROPERTY() TObjectPtr<UInputMappingContext> RiderMap;
 UPROPERTY() TArray<TObjectPtr<UInputAction>> Inputs;
 UPROPERTY() TObjectPtr<UMaterialInterface> Ink;
 UPROPERTY() TObjectPtr<UMaterialInterface> CabinMat;
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> Panel;
 TArray<uint8> Choices;
 int32 Page=0,Cursor=0,SpawnPoint=0,DelaySize=0,LapNumber=0;
 double Pressure=0.,LastMemoryAt=0.,LastBudgetAt=0.;
 double InitialScale=100.,LastInfo=0.,NoFocusTime=0.,LastThrottleAt=0.;
 int32 ThrottleHz=0;
 double LostSince=0.;
 bool CompactPreset=false,Welcome=false,AwaitFirstPose=false,RequireHmd=false,AwaitRelease=false,SessionDetected=false;
 bool MenuReady=false,CanIsland=false,CanRiver=false,CanJourney=false,CanAtlas=false,CanSmoke=false;
 bool LowMotion22=false;
 bool Reduced=false,Leisure=false,LoopRoute=false,LoadRequested=false,MenuCheck=false,MenuTestStart=false;
 bool TourTest=false,AutoRepeat=false,Intro=true,HeadsetOff=false,RuntimeTest=false;
 FString TargetMap;
 int32 TargetStop=0;
 void HomePage();
 void SetupCabin();
 // One tracked, world-stable title at launch. Map travel must not replay it.
 UPROPERTY() TObjectPtr<UProceduralMeshComponent> VersePanel32;
 UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> VerseInk32;
 double VerseAt32=-1.,VerseLast32=0.;
 void SetupVerse32();
 bool TickVerse32(double dt);
 void DrawCabin();
 void OpenCabin();
 void DoCabinInput(APlayerController* pc);
 // Independent hand, controller and automatic profiles for Space.
 bool HornInput26=false,PairOwns26=false,GripDemo26=false;
 int32 LastCapture26=-1;
 double ControllerWindow26=.0,PausePalm26=.0,MissingPair26=.0;
 int32 InputMode27=0,GesturePace31=0;
 void SetGesturePace31(int32 value);
 bool PalmLatch27=false,MenuPinch27=false,MenuTap27=false;
 double PalmReset27=.0,PitchGuide27=.0,PitchRate27=.0;
 bool HandsOnly27()const{return HornInput26&&InputMode27==1;}
 bool PadsOnly27()const{return HornInput26&&InputMode27==2;}
 void FlightSource27(int32 value);
 void ProjectMenu27();
 void MenuMode27(int page);
 void ReturnPage27();
 bool PalmMenu27(double dt);
 void RestrictPads27();
 double NominalStep27=.013889,PanelWidth27=140.,PanelHeight27=96.,RowHeight27=13.,FirstChoice27=0.;
 double CursorHold27=.0;
 FVector2D CursorHit27=FVector2D::ZeroVector;
 bool CursorLive27=false;
#if WITH_EDITOR
 bool Probe27=false,RouteTest27=false;
 void Trial27(int index);
 void HandsTest27();
#endif
 Reins::FHand26 Tracked26[2];
 Reins::FClasp26 Clasp26;
 TSharedPtr<FVambrace26> Geometry26;
 UPROPERTY() TObjectPtr<class UFlightMeshComponent> Gloves26;
 UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Jade26;
 void InitGloves26();
 void DrawGloves26(double dt);
 void ForgetClasp26();
 void DriveGloves26(double dt,bool engaged);
#if PLATFORM_ANDROID && !UE_BUILD_SHIPPING
 // Only for the emulator's explicit playback test.
 bool CabinProof=false,VisitProof=false;
 double ProofLastAt=0.,ProofSeconds=0.,ProofPageAt=0.;
 int32 ProofStep=-1;
 void ReplayCabinHands();
#endif
 bool CheckClasp26();
#if WITH_EDITOR
 void SampleDemo26();
#endif
 Reins::FFilter Filter;
 Reins::FFrame Frame;
 Reins::FChoice Intent;
 bool Adapt=false,LockSkills=false,GazeReady=false,BladeKey=false;
 double GazeTime=0.,MenuTick=0.,GazeStart=0.;
 int32 GazeRow=-1;
 FVector FirstRay=FVector::ZeroVector;
 UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MenuInk;
 void SampleReins(double dt,bool headset);
 bool GazeSelect(bool press,bool dominant);
 void ClearLook();
 void CancelCasting();
 bool VerifyReins();
 void Decide(int option);
 void LoadRoute(const TCHAR* target,int stop=0);
 void BufferTest(bool reduce);
 void SetRec(bool enable);
 void PauseAfterLoss();
 void ReturnAfterLoss();
 void CheckMenu(int index);
 void SetTourSpeed();
 void ChangeRoute();
 TSharedPtr<FJadeScenery> Scenery;
 UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> SavedSurfaces;
 enum EAxis {YawAxis, ClimbAxis, Accelerate, Decelerate, GripLeft, GripRight, Align, Hold, Home, Switch, Strike, Guide, ActionCount};
 float Input(EAxis axis)const;
 bool Buttons[ActionCount]{};
 float Raw[ActionCount]{};
 bool Tap[ActionCount]{};
 double Steer=0.,Neutral=0.,Loss=0.,BuzzEnd=0.,PilotTime=0.,SegmentTime=0.,YawFilter=0.;
 bool HasNeutral=false,TwoHand=true,Tracking=false,Aligned=false,Held=false,Background=false,Guided=false;
 bool Full=false,Empty=false,Journey=false,Atlas=false,Checking=false,Under=false,LastStrike=false,Showing=false;
 bool DoMetrics=false,Record=false,Simulate=false,AnyFailed=false,WantCapture=false;
#if WITH_EDITOR
 TUniquePtr<FArchive> Film;
 FDelegateHandle FilmHandle;
 int32 FramesWritten=0,FilmWidth=0,FilmHeight=0;
#endif
 int32 CheckFrame=0,ShotCount=0,Seen=0,EndFrame=0,ResetCount=0,Moment=0;
 FVector CheckStart{0.,0.,0.},PauseLocation{0.,0.,0.};
 double CheckHeading=0.,StartTime=0.,TraceAt=0.,LastPose=0.,LastTwist=0.,LastLog=0.,SourceWidth=0.;
 FName Segment=TEXT("Starting"),TraceSegment=NAME_None;
 struct FInterval{FName At;float Dt;};
 TArray<FInterval> Intervals;
 void SaveTimings();
 void NoteTiming();
 void MakeStage();
 void MoveIndicators();
 void AlignEyes();
 void BeginRun();
 void BeginBackground();
 void ReturnForeground();
 void SetHold(bool hold);
 void Snap(int id);
 void Validate(double dt);
 void FlightCommand(Eastern::FControls& command,double dt);
 void Feedback(bool play);
 void StartPortable();
 bool FitPortableRig(bool light);
 void StepPortable(double dt);
 void GuidePortable(Eastern::FControls& c,double dt);
 void DrawPortable(double dt);
 void StopPortable();
};
