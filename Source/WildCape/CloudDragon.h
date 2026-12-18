#pragma once
#include "CoreMinimal.h"
#include "DragonMotion.h"
#include "FlightMesh.h"
class UCameraComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UAudioComponent;
class APlayerController;

namespace Eastern {
// Eye corners and blink seam in skull-local metres. Both eyelid rims
// and the cornea converge on this same sloping line.
struct FDragonEye {
 static constexpr double Center=.866,Half=.309;
 static double Line(double q){return .389+.137*q+.012*q*q;}
};
struct FBind {
 FVector3f Local,Normal,Tangent;
 float Distance,Motion;
 uint8 Control;
 // 1-based centreline sample. Occupies existing padding in the bind record.
 uint16 Quill=0;
};
struct FSection {
 TArray<FBind> Bind;
 TArray<FVector> Position,Normal;
 TArray<FProcMeshTangent> Tangent;
 TArray<FColor> Color;
 TArray<FVector2D> UV;
 TArray<int32> Indices;
 int16 LowLink=592,HighLink=0;
 float Radial=0.f;
 bool Shown=true;
};
bool UseStereoRig(FSection& shell,FSection& mane);
struct FControls {
 double Steer=0,Pitch=0,Throttle=0;
 bool Boost=false,Slow=false,Skim=false,Grip27=false;
 double Weave27=0.;
 uint8 GripPace31=0;
 bool GripStart31=false;
};
struct FPose {
 FVector F,R,U,P;
};
enum class ETravel : uint8 {Air,Approach,Walk,Swim,Dive,Coil};
struct FTempest {
 bool Held=false,Grounded=false,Wet=false,Cancelled=false,FromRest=false;
 double Age=0.,Time=10.,Gather=0.,Charge=0.,Power=0.,Burst=0.,Pull=0.,Halo=0.;
 double Cruise=0.,FlightSpeed=0.,Sign=1.,Lift=0.,Peak=0.,Yaw0=0.;
 FVector Origin=FVector::ZeroVector,Launch=FVector::ZeroVector,Axis=FVector::ForwardVector;
 // Units are seconds and metres per second. The first part remains a
 // quick thrust. Charging the last second adds much more sustained flight.
 static constexpr double FullCharge=4.8;
 bool DoubleRoll() const{return Age+1.e-6>=FullCharge;}
 double Top()const{return 224.+552.*Power+(DoubleRoll()?104.:0.);}
 double Rise()const{return .27+.20*Power;}
 double SustainEnd()const{return .88+6.47*Power+(DoubleRoll()?2.65:0.);}
 double Recovery()const{return 1.44;}
 double End()const{return SustainEnd()+Recovery();}
 bool Driving()const{return !Held&&!Cancelled&&Time<End();}
 bool Tracking()const{return Held||(!Cancelled&&Time<.70);}
 bool Busy()const{return Held||Time<(Cancelled?1.55:FMath::Max(1.55,End()+.10));}
};
// A tap sweeps around the raised head. A held cast revolves about a fixed
// centre in its chosen plane. All positions are in world metres.
struct FArcCast {
 bool Flying=false,Fired=false,HitSea=false,Held=false;
 int Laps=0,ExtraLaps=0;
 double Elapsed=0.,Reach=625.,Snap=1.32,Finish=1.58,Alpha=0.,Sag=.3;
 bool Flat=false,Charged=false,Coasting=false;
 FVector Pivot{},Entry{},Run{},Stage{},Mast{},Initial{};
 double Time=20.,Age=20.,Remnant=20.,Side=0.,Attack=0.,Cruise=34.,Slope=0.,Lift=0.;
 static constexpr double Loose=2.93;
 double LastPitch=0.,Lead=0.,Range=0.,Bank=0.,Cam=0.,Path=0.;
 FVector Start{},Plane{},Forward{},Right{},Normal{},Launch{},Axis{},Span{},Tangent{};
 struct FArcPoint {FVector Tip;double At;};
 TArray<FArcPoint> Sweep;
 bool Active() const{return Flying||Age<9.7;}
};
// Orientation of the moving flight frame relative to the fixed planet.
// Height and the detailed articulated rig are solved in the local frame.
struct FOrbitPath {
 FQuat Basis=FQuat::Identity;
 FRotator SunBearing=FRotator::ZeroRotator,MoonBearing=FRotator::ZeroRotator;
 bool CanSeeMoon=false;
 // Metres relative to the geocentre. Basis only transports the local rig.
 FVector RadiusVector=FVector::ZeroVector;
 double Rate=0.,Arc=0.,FromHome=0.,GuideYaw=0.;
 double CameraPitch=0.,CameraYaw=0.;
 bool ObserverSet=false;
 FVector Drift=FVector::ZeroVector,Kepler=FVector::ZeroVector;
 double TimeScale=1.,CoastTime=0.,Insertion=0.;
 bool FreeOrbit=false,WasHigh=false;
 bool Returning=false,Captured=false,Remote=false;
 static constexpr double Flyover=12400.;
 int Site=-1; // -1 tracks the flight path; 0..7 outer islands, 8 home bay

};
struct FCloudDragon {
 FOrbitPath SpacePath;
 // Shared locomotion. The rider never writes an HMD pose into LookYaw or LookPitch.
 FControls Rider{};
 TFunction<void(FVector&,double)> CourtClear32;
 bool InHeadset=false,Portable=false,HidePortableSkin=false,RiderStrike=false,RiderVox=false,RiderSlash=false,VoxPressed=false,SlashPressed=false;
 double ComfortLimit=0.;

 double FreePitch=0.,FreeYaw=0.,SkyLook=0.;
 bool SkyLooking=false,SightDive=false,PanoramaIntro=false;
 FVector SightPoint=FVector::UpVector;
 void AcquireSight();
 void TravelOrbit(const FControls& c,double dt,const FVector& previous);
 static double AirSpeed(double height,double speed);
 double PitchRate=0.,LeadPitch=0.,ChainFlow=0.,GravityTurn=0.;
 void FlyPath(const FControls& c,double pitch,double limit,double dt);
 FArcCast Arc;
 UMaterialInstanceDynamic* Mist=nullptr;
 UMaterialInstanceDynamic* SurfaceFX=nullptr;
 UProceduralMeshComponent* Blade=nullptr;
 UAudioComponent* SlashAudio[3]{};
 UProceduralMeshComponent* Condensation=nullptr;
 // World-space droplets. Neither banking nor moving the local mesh moves an old sample.
 struct FStrand {FVector At,Along; double Born,Seed,Weight;};
 TArray<FStrand> Plume;
 static constexpr double CruiseLimit=102.,MaxRun=180.,PlumeLife=5.0;
 static constexpr double SurfaceCruise=120.,SurfaceRun=210.,DiveCruise=78.,DiveRun=145.;
 double ClearanceGain=0.; // filtered local terrain clearance, independent of throttle
 double Vapor=0.,LastDrop=0.,SlipTime=-1.,SlipPhase=0.,TrailView=0.;
 FVector SlipTip=FVector::ZeroVector;
 void ClearSlip();
 void DrawSlip(double dt);
 void RenderSlip();
 void InitBlade();
 void ResetBlade();
 void BeginSlice(double side,bool flat=false);
 void RejoinWhip();
 void FlySlice(double dt);
 void DrawSlice();
 void SliceCamera(FVector& anchor,FVector& aim,FVector& delta,double& fov) const;
 void PrepareWave();
 void CastTail();
 double StrikeWeight()const;
 void UpdateWake(bool clear=false);
 FTempest Storm;
 UProceduralMeshComponent* Arcs=nullptr;
 UPointLightComponent* Glints[3]{};
 UAudioComponent* ThunderSound[2]{};
 UAudioComponent* Voice[5]{};
 bool HoldingVoice=false,LongVoice=false;
 double VoiceTime=30.,VoiceHeld=0.,EchoTime=30.,EchoPower=0.;
 FVector EchoSource=FVector::ZeroVector;
 float AirGain=1.f;
 void UpdateAirGain();
 void InitVoice();
 void Silence();
 void Vocalize(APlayerController* pc,double dt);
 void QuietStorm();
 void InitStorm();
 void HideStorm();
 void DrawStorm();
 void ArmStorm();
 void FireStorm(bool abort);
 void StopStorm();
 void ChargeStorm(const FControls& c,double dt);
 void TrailStorm(double dt);
 FPerformance Act;
 void Request(EGesture move,double side);
 void CancelSequence();
 void Gestures(const FControls& c,double dt);
 void Express(const FControls& c,double dt);
 ETravel Mode=ETravel::Air;
 double Foot=0,Swim=0,Sub=0,Bank=0,Gait=0,TurnRate=0,ClimbOut=0;
 double CoilSide=1.,DiveDepth=10;
 // Fixed spatial sampling, independent of tick rate and speed.
 struct FSample{
    FVector P; double Roll=0; double Heading=0;
    FVector3f Rail=FVector3f::ZeroVector;
    float Thrust=0.f;
 };
 static constexpr int Links=592;
 static constexpr double Length=Links*.125,Extra=Length-56.,Hind=46.75;
 // Keep binocular scale and tracking in real metres. Resize the animal only.
 static constexpr double RiderSpan=38.,RiderTail=5.5;
 // Coordinates in metres, pivot on the neck. OpenXR owns the local eye pose.
 struct FNeckSeat {
    static constexpr int Link=46;
    bool Enabled=false,Valid=false,Quiet=false,Following=false,Guided22=false,Stable27=false;
    double FollowMix22=0.,AirScale22=1.,TourSeat=0.;
    double Heading=0.,Elevation=0.,YawRate=0.,PitchVelocity=0.;
    double FastYaw=0.,TrailingYaw=0.,FastPitch=0.,TrailingPitch=0.,HeadRoll=0.;
    FVector Socket=FVector::ZeroVector,Eye=FVector::ZeroVector,Nose=FVector::ZeroVector;
    FPose Cover[Link+1];
    FQuat Skull=FQuat::Identity;
 } Ride;
 void SeatMotion(double dt,bool quiet);
 FVector RiderEye()const{return Ride.Enabled?FVector(-ArcAt(FNeckSeat::Link*.125),0.,2.22):FVector(-1.16*BodyScale,0.,4.04*BodyScale+.185);}
 // Rig stations stay pinned at the paws (52 and 374), and the final
 // 8.5 bind metres keep the original fan. Only the caudal shaft grows.
 static constexpr double TailRoot=49.,TailFan=Length-8.5;
 double TailInsert=0.;
 double SkinSpan()const{return Length+TailInsert;}
 double BodyMetres()const{return SkinSpan()*BodyScale;}
 double SkinAt(double station)const{
    return station+TailInsert*FMath::Clamp((station-TailRoot)/(TailFan-TailRoot),0.,1.);
 }
 double RigAt(double skin)const{
    return skin-TailInsert*FMath::Clamp((skin-TailRoot)/(TailFan+TailInsert-TailRoot),0.,1.);
 }
 double ArcAt(double station)const{return SkinAt(station)*BodyScale;}
 double LinkStep(int k)const{return ArcAt(k*.125)-ArcAt((k-1)*.125);}
 static constexpr int Capacity=536;
 static constexpr double Step=.22;
 FSample Ribbon[Capacity]{};
 int Latest=0;
 FSample Follow(double metres)const;
 void Trace(const FVector& previous,double previousRoll);
 void Prime();
 void BendBack(double side);
 // Flight articulation is distinct from the pilot's yaw and thrust.
 struct FBodyFlow {
    double Curve=0.,Space=0.,Return=0.,ReturnSide=1.,Sweep=0.;
    double OpenLens=0.,SideLens=0.,WideLens=0.;
    double Rise=0.,Window=0.,MouseDip=0.,Lockout=0.;
    double Elapsed=0.,Distance=0.,Side=1.,Bearing=0.,Pitch=0.,EntrySpeed=0.;
    double Crossing=0.,Camera=0.,Exit=0.,Carry=0.;
    FVector Forward=FVector::ForwardVector,Right=FVector::RightVector;
    FVector3f Rail=FVector3f::ZeroVector;
    bool Over=false,ByMouse=false,LevelPass=false;
    double EyeLead=0.,EyeBank=0.,EyeWidth=0.;
 } Flow;
 void UpdateBend(const FControls& c,double dt,double phase);
 bool Crest(const FControls& c,double dt);
 void StopCrest();
 void FlightFraming(FVector& delta,FVector& aim,double& fov,const FRotator& track,double dt,bool snap);
 void Gather(double sign,bool automatic);
 void Release();
 void Fold(double dt);
 // Both roosts live within Coil so existing steering, actions and the
 // free camera can interrupt them through the same control path.
 enum class EHaven:uint8 { None,Meadow,Tor };
 EHaven Haven=EHaven::None;
 double Doze=0.,StretchRest=0.;
 double QuietTime=0.,Recline=0.,Wrap=0.,HomeCam=0.,PathTime=0.,HomeAngle=0.,RestTime=0.,HomeYaw=0.;
 FVector HavenCenter=FVector::ZeroVector;
 bool Roost(double side,bool automatic);
 void Attend(double dt);
 void LeaveRoost();
 void HavenCamera(FVector& origin,FVector& focus,FVector& offset,double& fov) const;
 void WaterRequest(bool deep);
 void Aim(double dx,double dy,double dt);
 void CrossSurface(int direction);
 int Glide=0;
 // Negative only while carrying an airborne plunge down through the surface.
 double EntryPitch=0.,EntrySpeed=0.,EntryPath=1.,EntryRun=0.;
 double DiveThreshold()const;
 bool ClearDescent(double pitch,double* depthGoal=nullptr)const;
 bool StartPlunge();
 double Carry=0.,Swipe=0.,SwipeAge=0.,Grace=0.,ViewEase=0.,ViewHeading=0.;
 FVector ViewStart{},ViewTarget{};
 bool PendingDive=false,PendingCoil=false;
 double VelocityZ=0,SteerGain=1,NextSide=1,Unfurl=0;
 double ShelfSide=0.;
 double Tuck=0,CoilTime=0,HoldYaw=0,HoldTilt=0,BaseRoll=0;
 FVector Rest=FVector::ZeroVector,Entry=FVector::ZeroVector;
 double StartYaw[Capacity]{},StartTilt[Capacity]{},StartRoll[Capacity]{};
 double NestYaw[Capacity]{},NestTilt[Capacity]{};
 float StartThrust[Capacity]{};
 static constexpr uint8 LongWhisker=250;
 bool PilotEyes=false,StartInEyes=false;
 FQuat RiderBasis()const;
 double EyeShoulder()const;
 double FlightLock=0.,SightSpeed=0.;
 // Independent, damped port/starboard feelers. Bend is in [0,1].
 struct FFeeler {double Bend=0.,Rate=0.,Trail=0.,Lift=0.;};
 FFeeler Feelers[2];
 void UpdateFeelers(double dt);
 double NoseLift() const;
 FQuat EyeFrame=FQuat::Identity;
 FVector EyeOffset=FVector::ZeroVector;
 double EyePan=0.,EyeLift=0.;
 // Player pitch intent survives the hydrodynamic pullout. Keep the
 // requested sight line separate from the wave-following trajectory.
 double WaterSight=0.,WaterLook=0.,PlanetFocus=0.,SolarFocus=0.;
 bool SurfaceSteered=false;
 void FrameHome(FVector& eye,FQuat& frame,double& fov) const;
 bool ResetCamera=true,OrbitCut=false;
 FQuat ViewFrame=FQuat::Identity;
 double ViewSpan=1.12;
 FVector Boom=FVector::ZeroVector;
 double LensYaw=0,LensPitch=0,LensRoll=0,LastFov=72;
 double StartSpeed=0;
 
 bool Automatic=false,TurningBack=false;
 double Idle=0,SavedSpeed=34,ExitBlend=0,ReturnYaw=0,ReturnTotal=0,ReturnSpeed=0;
 double Gaze=0,Nod=0,Clock=0,LastDir=1,Curl=0,CamBlend=0,Sway=0;
 double Motion=1,LookAhead=0,Glance=0;
 double Along=0,FlankYaw=0;
 bool MouseSteered=false;
 bool Steering=false,SeekingDepth=false,PitchKey=false;
 bool Surface()const{return Mode==ETravel::Swim||Mode==ETravel::Walk;}
 void Travel(ETravel To);
 void Bookmark(int PlaceID);
 void Integrate(const FControls& c,double dt);

 // A single animated frame for a whole cross-section of a tail shaft.
 // Centres in metres relative to the last vertebra, X points forward.
 struct FQuillSection {
    FVector Rest{},Target{},Center{};
    FQuat Frame=FQuat::Identity;
    double Flutter=0.;
    bool Root=false;
 };
 TArray<FQuillSection> Quills;
 void BendQuills(double firmness);

 // Two opposing vertices on the actual end of the tail quill.
 int TipRing=INDEX_NONE;
 FVector BrushTip()const{
    if(Portable||TipRing==INDEX_NONE){
       if(Joints.IsEmpty())return Head;
       return Head+Joints.Last().P-Joints.Last().F*(6.13*BodyScale);
    }
    return Head+(Scales.Position[TipRing]+Scales.Position[TipRing+7])*.005;
 }
 struct FFootfall {
    bool Set=false;
    FVector At=FVector::ZeroVector;
    FQuat Frame=FQuat::Identity;
    // The same final transforms are used for gait probes and close-up views.
    FVector Wrist{},Elbow{};
    double Curl=0.,Stroke=0.,Stride=0.,Rack=0.;
 };
 FFootfall Feet[4]{};
 FSection Scales,Silk;
 TArray<FSection> Train;
 int32 MobileFaces=0,MobileVerts=0,PoseFaces=0,PoseVerts=0,PoseRegions=0;
 TArray<FPose> Joints;
 TMap<FIntPoint,float> Grove;
 // The authored rig stays in bind metres. Ribbon points and Joints are in world metres.
 double BodyScale=1.;
 struct FBole {FVector3f Foot;float Height,Radius;};
 TMap<FIntPoint,TMultiMap<int,FBole>> Trunks;
 double ForestBlend=0.,TreeSlip=0.;
 bool StationShift=false;
 void ReadGaps(double dt);
 void GlidePastTrees(FVector previous);
 UFlightMeshComponent* Mesh=nullptr;
 UCameraComponent* Lens=nullptr;
 FVector Head{68,68,65};
 double Yaw=0,Tilt=0,Lean=0,Phase=0,Speed=30,Desired=30,Surge=0;
 double Orbit=0,Elevation=0,Zoom=1,MoonFocus=0.,MoonPan=0.;
 double Moved=0;
 double ObserverYaw=0,ViewYaw=0,ViewPitch=0,LookYaw=0,LookPitch=0;
 int View=0,PortraitReturn=0;
 bool Frozen=false, Survey=false,Film=false;
 int Shot=0,Frame=0;
 int Captures=0;
 void Plant(FVector Origin,float HeightMetres,float Width);
 float Ground(double X,double Y,bool Trees=true) const;
 static double SectionRadius(double metres);
 void Construct();
 void Init(UFlightMeshComponent* Component,UCameraComponent* Camera);
 void Place(const FVector& Point,double Direction,double Pitch=0);
 void Advance(const FControls& Controls,double Dt);
 void Pose(bool First=false);
 TArray<TArray<FBox>> SubseaBanks;
 double LensFloor(const FVector& p)const;
 void Camera(double Dt,bool Snap=false);
 void Cut(int Angle);
 void Inspect();
 void FilmPass();
 bool Tick(APlayerController* PC,double Dt);
};
}
