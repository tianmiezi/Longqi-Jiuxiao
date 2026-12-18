#include "LongqiXR.h"
#include "Camera/CameraComponent.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"
#include "IXRTrackingSystem.h"
#include "MotionControllerComponent.h"
#include "Engine/Engine.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CloudDragon.h"
#include "CabinLabels.h"
#include "Features/IModularFeatures.h"
#include "IHandTracker.h"

void ALongqiXR::CancelCasting(){
 if(Spirit){
    if(Spirit->Storm.Held)Spirit->FireStorm(true);
    if(Spirit->Arc.Flying&&!Spirit->Arc.Fired){
       Spirit->Arc=Eastern::FArcCast{};
    }
    Spirit->SlashPressed=Spirit->VoxPressed=false;
    Spirit->RiderVox=Spirit->RiderStrike=Spirit->RiderSlash=false;
 }
 LockSkills=true;BladeKey=false;
}
void ALongqiXR::SampleReins(double dt,bool headset){
 Adapt=headset;
 Intent={};
 if(!Adapt)return;
 // Diagnostics only. LastCapture26 is -1 for the entire gaze-only flight.
 // Querying the provider on every frame in this mode also writes the log.
 if(HornInput26&&!GripDemo26&&(CheckFrame==2||(Record&&CheckFrame%540==27))){
    auto trackers=IModularFeatures::Get().GetModularFeatureImplementations<IHandTracker>(IHandTracker::GetModularFeatureName());
    bool usable=false;
    for(auto* t:trackers)if(t->GetHandTrackerDeviceTypeName()==FName(TEXT("OpenXRHandTracking")))usable=t->IsHandTrackingStateValid();
    UE_LOG(LogTemp,Display,TEXT("XR_SENSOR26 providers=%d openxr_available=%d"),trackers.Num(),usable);
 }
 Frame=Reins::FFrame{};
 FRotator pose;
 UHeadMountedDisplayFunctionLibrary::GetOrientationAndPosition(pose,Frame.Eye);
 Frame.Head=(Origin->GetRelativeRotation().Quaternion()*pose.Quaternion()).Rotator();
 Frame.Heading=Spirit?Spirit->Yaw:.0;
 Frame.Span=LastTwist;
 Frame.Crossbar=Tracking;
 bool engaged=FMath::Max(FMath::Abs(Raw[YawAxis]),FMath::Abs(Raw[ClimbAxis]))>.176f;
 for(auto& h:Tracked26)h.Tracked=false;
 for(int i=0;i<2;i++){
    auto* grip=i?RightHand.Get():LeftHand.Get();
    auto& pad=Frame.Pad[i];
    pad.Attitude=grip->GetRelativeRotation().Quaternion();
    pad.At=grip->GetRelativeLocation();
    const bool working=Raw[i?Accelerate:Decelerate]>.046f||Buttons[i?GripRight:GripLeft]||
       Buttons[i?Align:Home]||Buttons[i?Hold:Switch]||Buttons[i?Strike:Guide];
    engaged|=working;
    pad.Valid=(!HandsOnly27()||Held)&&grip->IsTracked()&&grip->CurrentTrackingStatus==ETrackingStatus::Tracked&&
       !pad.At.ContainsNaN()&&!pad.Attitude.ContainsNaN()&&pad.Attitude.IsNormalized()&&
       (working||Frame.Eye.Z-pad.At.Z<67.)&&FVector::Dist(Frame.Eye,pad.At)<146.;
 }
 const bool anyController=Frame.Pad[0].Valid||Frame.Pad[1].Valid;
 // Active controller presses have priority. Resting controllers can still
 // report a tracked pose when PICO starts supplying hand joints.
 if(HornInput26)ControllerWindow26=engaged&&anyController?.37:FMath::Max(.0,ControllerWindow26-dt);
 if((!anyController||HornInput26)&&GEngine&&GEngine->XRSystem.IsValid()){
    // UE 5.7 OpenXRHandTracking returns transformed world joints from
    // GetAllKeypointStates. Request world explicitly and undo that transform.
    const FTransform anchor=GEngine->XRSystem->GetTrackingToWorldTransform();
    for(int i=0;i<2;i++){
       FXRHandTrackingState hand;
       UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(this,EXRSpaceType::UnrealWorldSpace,
         i?EControllerHand::Right:EControllerHand::Left,hand);
       if(HornInput26&&CheckFrame%360==43)
          UE_LOG(LogTemp,Display,TEXT("XR_JOINTS26 side=%d valid=%d tracking=%d count=%d"),
             i,hand.bValid,hand.TrackingStatus==ETrackingStatus::Tracked,hand.HandKeyLocations.Num());
       if(!hand.bValid||hand.TrackingStatus!=ETrackingStatus::Tracked||hand.HandKeyLocations.Num()<26)continue;
       auto point=[&](EHandKeypoint which){return anchor.InverseTransformPosition(hand.HandKeyLocations[int(which)]);};
       if(HornInput26){
          for(int k=0;k<26;k++)Tracked26[i].J[k]=anchor.InverseTransformPosition(hand.HandKeyLocations[k]);
          if(!Tracked26[i].Read(Frame.Eye,i))continue;
       }
       using K=EHandKeypoint;
       Frame.Hand[i]=Reins::Articulate(Frame.Eye,point(K::Wrist),point(K::Palm),point(K::IndexProximal),
          point(K::LittleProximal),point(K::MiddleProximal),point(K::ThumbTip),point(K::IndexTip),
          point(K::MiddleTip),point(K::LittleTip),i==0,HornInput26&&Held?MenuPinch27:Filter.Pinch);
    }
 }
#if WITH_EDITOR
 if(GripDemo26)SampleDemo26();
 if(Probe27||RouteTest27)HandsTest27();
#elif PLATFORM_ANDROID && !UE_BUILD_SHIPPING
 if(CabinProof)ReplayCabinHands();
#endif
 if(HornInput26){
    const bool both=Tracked26[0].Tracked&&Tracked26[1].Tracked;
    const bool single=Tracked26[0].Tracked||Tracked26[1].Tracked;
    const bool pinch=(Frame.Hand[0].Valid&&Frame.Hand[0].Pinched)||(Frame.Hand[1].Valid&&Frame.Hand[1].Pinched);
    MenuTap27=Held&&pinch&&!MenuPinch27;MenuPinch27=pinch;
    // Only automatic input may fall back to gaze after sustained tracking loss.
    MissingPair26=!Held&&InputMode27==0&&PairOwns26&&!single?MissingPair26+FMath::Min(dt,.067):0.;
    if(MissingPair26>1.12){ForgetClasp26();Steer=0.;Filter.Center();}
    if(Held)PairOwns26=single;
    else if(PadsOnly27()||(ControllerWindow26>0.&&anyController)){
       if(PairOwns26||Clasp26.Mask()!=0)ForgetClasp26();
    }else if(HandsOnly27()||both||(single&&!anyController))PairOwns26=true;
    if(PairOwns26&&!Held){
       Frame.Pad[0].Valid=Frame.Pad[1].Valid=Frame.Crossbar=false;
    }
 }
 Intent=Filter.Sample(Frame,dt,Held,TwoHand||(Buttons[GripLeft]&&Buttons[GripRight]));
 if(Intent.Changed||Intent.Lost){
    if(!LockSkills)CancelCasting();
    if(Intent.Changed){
       if(!HornInput26||!Held)ClearLook();
       UE_LOG(LogTemp,Display,TEXT("XR_REINS mode=%s tilt=%d left=%d right=%d hands=%d/%d"),
          Reins::Name(Filter.Source),TwoHand,Frame.Pad[0].Valid,Frame.Pad[1].Valid,Frame.Hand[0].Valid,Frame.Hand[1].Valid);
    }
 }
 if(!Intent.Lost&&!Buttons[Guide]&&!Buttons[Strike]&&!Buttons[Home]&&!Buttons[Align]&&
    !Frame.Hand[0].Fist&&!Frame.Hand[1].Fist)LockSkills=false;
 if(HornInput26)DriveGloves26(dt,engaged);
}
// The panel stands 165 cm ahead. Cast a ray from the centre of the actual
// tracked eyes, in the panel's parent space. A row must be acquired anew
// after every page change; a resting glance cannot step across two pages.
void ALongqiXR::ClearLook(){
 GazeRow=-1;GazeTime=.0;MenuTick=StartTime;GazeStart=StartTime;FirstRay=FVector::ZeroVector;GazeReady=false;
 CursorLive27=false;CursorHold27=.0;
 if(MenuInk){
    MenuInk->SetVectorParameterValue(TEXT("Focus"),FLinearColor::Black);
    if(HornInput26)MenuInk->SetVectorParameterValue(TEXT("Pointer"),FLinearColor::Black);
 }
}
bool ALongqiXR::GazeSelect(bool press,bool dominant){
 if(!Adapt||!Panel||!MenuInk||!Held||!Choices.Num())return false;
 const double dt=FMath::Clamp(Simulate&&HornInput26?1./72.:StartTime-MenuTick,.0,.067);MenuTick=StartTime;
 if(HornInput26){
    if(dominant){ClearLook();return false;}
    CursorHold27+=dt;
    const auto tr=Panel->GetRelativeTransform();
    const auto pos=tr.InverseTransformPosition(Frame.Eye);
    const FVector ray=tr.InverseTransformVectorNoScale(Origin->GetRelativeRotation().Quaternion().UnrotateVector(Frame.Head.Vector()));
    const FVector hit=pos-ray*(pos.X/FMath::Max(.025,ray.X));
    const double u=.5+hit.Y/PanelWidth27,v=.5-hit.Z/PanelHeight27;
    const bool visible=ray.X>.24&&pos.X<-.5&&u>.02&&u<.98&&v>.02&&v<.98;
    if(FirstRay.IsNearlyZero())FirstRay=ray;
    // A stationary head may not activate a different row on the next page.
    // Pinching again deliberately still works on that same line of sight.
    if((FirstRay|ray)<.99958)GazeReady=true;
    int row=FMath::FloorToInt((FirstChoice27-hit.Z)/RowHeight27);
    if(Choices.IsValidIndex(GazeRow)&&FMath::Abs(FirstChoice27-hit.Z-(GazeRow+.5)*RowHeight27)<.545*RowHeight27)
       row=GazeRow;
    if(!visible||!Choices.IsValidIndex(row)||FMath::Abs(u-.5)>.307)row=-1;
    if(GazeRow!=row||!visible){
       GazeRow=row;GazeTime=0.;CursorLive27=false;
    }
    const bool pad=Frame.Pad[0].Valid||Frame.Pad[1].Valid;
    const bool canDwell=(!pad||HandsOnly27()||Tracked26[0].Tracked||Tracked26[1].Tracked);
    if(row>=0){
       const FVector2D xy(hit.Y,hit.Z);
       if(!CursorLive27||FVector2D::Distance(xy,CursorHit27)>7.5){
          CursorHit27=xy;CursorLive27=true;GazeTime=.0;
       }
       if(CursorHold27>.19&&(GazeReady||press)){
          if(Cursor!=row){Cursor=row;DrawCabin();}
          if(canDwell&&GazeReady)GazeTime+=dt;
          const double wait=Choices[row]==CabinLabel::QuitNow27?2.38:1.14;
          if(press||GazeTime>=wait){
             const int id=Choices[row];
             UE_LOG(LogTemp,Display,TEXT("XR_GAZE27 page=%d row=%d pinch=%d dwell=%.2f"),Page,row,press,GazeTime);
             ClearLook();Decide(id);return true;
          }
       }
    }
    const double wait=(row>=0&&Choices[row]==CabinLabel::QuitNow27)?2.38:1.14;
    MenuInk->SetVectorParameterValue(TEXT("Pointer"),FLinearColor(float(u),float(v),visible?1.f:0.f));
    MenuInk->SetVectorParameterValue(TEXT("Focus"),FLinearColor(float(GazeTime/wait),row>=0&&GazeReady?1.f:0.f,float(PanelHeight27/PanelWidth27)));
    return false;
 }
 const bool dwell=Filter.Touchless()&&!Intent.Lost;
 const bool wrist=Filter.Single()&&!Intent.Lost;
 if((!dwell&&!wrist)||dominant){ClearLook();return false;}
 const FTransform local=Panel->GetRelativeTransform();
 const FVector pos=local.InverseTransformPosition(Frame.Eye);
 const FVector ray=local.InverseTransformVectorNoScale(Origin->GetRelativeRotation().Quaternion().UnrotateVector(Frame.Head.Vector()));
 if(FirstRay.IsNearlyZero())FirstRay=ray;
 if((FirstRay|ray)<.99831)GazeReady=true;
 const FVector hit=pos+ray*(-pos.X/FMath::Max(.025,ray.X));
 const int n=Choices.Num()+2+(Page==3?7:0);
 const double spot=n*.5-hit.Z/10.25;
 const int row=FMath::FloorToInt(spot)-1-(Page==3?7:0);
 bool valid=Choices.IsValidIndex(row)&&FMath::Abs(hit.Y)<75.&&ray.X>.18&&GazeReady;
 if(valid&&Cursor!=row&&FMath::Abs(FMath::Frac(spot)-.5)>.433)valid=false;
 if(!valid||GazeRow!=row){
    GazeTime=.0;GazeRow=valid?row:-1;
    MenuInk->SetVectorParameterValue(TEXT("Focus"),FLinearColor::Black);
    if(!valid)return false;
    if(Cursor!=row){Cursor=row;DrawCabin();}
 }
 if(!dwell)return false;
 if(press&&Filter.Hands()&&StartTime-GazeStart>.381){
    if(Choices[Cursor]!=CabinLabel::Quit){ClearLook();Decide(Choices[Cursor]);return true;}
 }
 if(StartTime-GazeStart<.375)return false;
 const double wait=Choices[Cursor]==CabinLabel::Quit?2.36:1.14;
 GazeTime+=dt;
 MenuInk->SetVectorParameterValue(TEXT("Focus"),FLinearColor(float(GazeTime/wait),1.f,.0f,1.f));
 if(GazeTime>=wait){
    const int id=Choices[Cursor];ClearLook();Decide(id);return true;
 }
 return false;
}

// Deterministic actuator test; real input still runs through FlightCommand.
// Exercise the same filter at several frame rates (including dropped frames).
bool ALongqiXR::VerifyReins(){
 using namespace Reins;
 // Dwell, tremor, a one-frame spike, stick takeover and a three-axis release.
 for(int hz:{18,24,36,48,72,90,120}){
    FFilter stabiliser;Reins::FFrame pose;FChoice result;
    pose.Pad[1].Valid=true;
    const double dt=1./hz;
    double noise=0.,wander=0.,maxResponse=0.,released=0.;
    auto apply=[&](double pitch,double roll){
       pose.Pad[1].Attitude=FRotator(pitch,0.,roll).Quaternion();
       result=stabiliser.Sample(pose,dt,false,true);
    };
    for(int i=0;i<hz;++i)apply(0.,0.);
    for(int i=0;i<hz*2;++i){
       apply(i==hz?29.:6.5*FMath::Sin(1.22*i),i==hz?-31.:7.3*FMath::Sin(2.*i));
       noise=FMath::Max(noise,FMath::Abs(result.Climb)+FMath::Abs(result.Yaw));
       if(stabiliser.Takeover25(result.Yaw,result.Climb,dt))return false;
    }
    for(int angle:{12,18,23,26}){
       for(int i=0;i<hz*2;++i)apply(angle,0.);
       const double actual=result.Climb;
       if(FMath::Abs(actual-Wrist25(angle,7.5,29.))>.054)return false;
       double lo=1.,hi=-1.;
       for(int i=0;i<hz;++i){
          apply(angle+.77*FMath::Sin(i*1.81),.6*FMath::Sin(i*.912));
          lo=FMath::Min(lo,result.Climb);hi=FMath::Max(hi,result.Climb);
       }
       wander=FMath::Max(wander,hi-lo);
    }
    bool deliberate=false;
    for(int i=0;i<hz;++i){
       apply(32.,31.);maxResponse=FMath::Max(maxResponse,result.Climb);
       deliberate|=stabiliser.Takeover25(result.Yaw,result.Climb,dt);
       const FVector2D cmd=stabiliser.Arbitrate25(0.,.72,dt,result);
       if(FMath::Abs(cmd.X)>.001)return false;
    }
    for(int i=0;i<hz;++i){
       apply(.0,31.);
       const auto cmd=stabiliser.Arbitrate25(0.,0.,dt,result);
       if(FMath::Abs(cmd.X)>.001)return false;
       released=FMath::Abs(cmd.Y);
    }
    UE_LOG(LogTemp,Display,TEXT("XR_HOLD25 hz=%d neutral=%.5f span=%.5f peak=%.4f release=%.5f takeover=%d"),
       hz,noise,wander,maxResponse,released,deliberate);
    if(noise>.002||wander>.052||maxResponse<.97||released>.005||!deliberate)return false;
 }
 for(int hz:{36,72,90,120}){
    FFilter filter;
    Reins::FFrame f;
    FChoice out;
    auto sample=[&](double duration){
       for(int k=0;k<FMath::CeilToInt(hz*duration);k++)out=filter.Sample(f,1./hz,false,true);
    };
    sample(.33);
    f.Head.Yaw=41.;sample(.29);
    if(filter.Source!=ESource::Head||FMath::Abs(out.Yaw)>.002)return false;
    sample(.78);
    if(out.Yaw<.329)return false;
    f.Heading=41.;sample(.82);
    if(FMath::Abs(out.Yaw)>.045)return false;
    f.Head=FRotator::ZeroRotator;
    f.Pad[0].Valid=true;sample(.426);
    f.Pad[0].Attitude=FRotator(24.,0.,-29.).Quaternion();sample(.6);
    if(filter.Source!=ESource::Left||out.Yaw>-.583||out.Climb<.61)return false;
    f.Pad[0].Attitude=FQuat::Identity;f.Pad[1].Valid=true;f.Crossbar=true;sample(.53);
    f.Span=24.;f.Pad[0].Attitude=f.Pad[1].Attitude=FRotator(-26.,.0,.0).Quaternion();sample(.341);
    if(filter.Source!=ESource::Bar||out.Yaw<.82||out.Climb>-.68)return false;
    f.Pad[0].Valid=false;sample(.153);
    if(!out.Lost||out.Thunder||filter.Source!=ESource::Bar||FMath::Abs(out.Yaw)>.001)return false;
    f.Pad[1].Attitude=FQuat::Identity;sample(.418);
    f.Pad[1].Attitude=FRotator(.0,.0,30.).Quaternion();sample(.56);
    if(filter.Source!=ESource::Right||out.Yaw<.78)return false;
    f.Pad[1].Valid=false;
    auto& hand=f.Hand[1];
    hand=Articulate({},FVector(28.,16.,-21.),FVector(33.,16.,-21.),FVector(37.,12.,-21.),
       FVector(36.,20.,-21.),FVector(38.,16.,-21.),FVector(39.,9.,-21.),FVector(43.,12.,-21.),
       FVector(45.,16.,-21.),FVector(42.,20.,-21.),false,false);
    if(!hand.Valid||hand.Up||hand.Fist||hand.Pinched)return false;
    sample(.725);
    hand.Bank=-34.;hand.Tilt=27.;hand.At.X+=24.;sample(.644);
    if(filter.Source!=ESource::PalmR||out.Yaw>-.63||out.Climb<.487||out.Throttle<.84)return false;
    hand.Fist=true;sample(.462);
    if(!out.Thunder)return false;
    hand.Valid=false;hand.Fist=false;sample(.24);
    if(!out.Lost||out.Thunder)return false;
    sample(.71);
    if(filter.Source!=ESource::Head||out.Menu)return false;
    f.Head.Pitch=-68.;sample(1.18);if(out.Menu)return false;
    bool menu=false;
    for(int k=0;k<hz;++k){out=filter.Sample(f,1./hz,false,true);if(out.Menu)menu=true;}
    if(!menu)return false;
 }
 return true;
}
