#pragma once
#include "CoreMinimal.h"

// Everything in this filter is tracking-local, before applying the dragon's
// steering frame. It never changes the player's view, transform or tilt.
namespace Reins {
enum class ESource : uint8 {None,Head,PalmL,PalmR,Left,Right,Bar};
inline const TCHAR* Name(ESource x){
 switch(x){
 case ESource::Head:return TEXT("head");
 case ESource::PalmL:return TEXT("openXR-left");
 case ESource::PalmR:return TEXT("openXR-right");
 case ESource::Left:return TEXT("left");
 case ESource::Right:return TEXT("right");
 case ESource::Bar:return TEXT("horns");
 default:return TEXT("waiting");
 }
}
inline double Axis(double x,double dead,double full){
 const double u=FMath::Clamp((FMath::Abs(x)-dead)/(full-dead),0.,1.);
 return FMath::Sign(x)*u*(.59+.41*u);
}
inline double Blend(double x,double goal,double dt,double tau){
 return goal+(x-goal)*FMath::Exp(-dt/tau);
}
// Rate-independent Schmitt band around the last deliberate posture.
// A single bad pose cannot move the target. The HMD itself is never filtered.
struct FHold25 {
 double Anchor=0.,Output=0.,Probe=0.,Previous=0.;
 bool Valid=false;
 void Reset(){*this=FHold25{};}
 double Push(double raw,double dt,double width,double cruise,double slew){
    dt=FMath::Clamp(dt,.0001,.067);
    if(!FMath::IsFinite(raw))raw=0.;
    if(!Valid){Previous=Probe=0.;Valid=true;}
    const double bounded=FMath::Clamp(raw,-1.,1.);
    // Median of three samples removes single-frame spikes at 18 Hz as well as 90 Hz.
    const double aim=FMath::Clamp(bounded,FMath::Min(Probe,Previous),FMath::Max(Probe,Previous));
    Previous=Probe;Probe=bounded;
    const double delta=aim-Anchor,err=FMath::Abs(delta);
    if(FMath::Abs(aim)<.009)Anchor=0.;
    else if(err>width){
       // No snapping to a fixed list of pitch angles. Hysteresis shrinks during
       // a deliberate sweep, and a held full deflection still reaches the stops.
       const double h=width*.72*(1.-FMath::Clamp((err-width)/.183,0.,1.));
       Anchor=FMath::Abs(aim)>.975?aim:aim-FMath::Sign(delta)*h;
    }
    const double gap=Anchor-Output;
    const bool coast=Anchor==0.||Anchor*Output<0.;
    const double demand=FMath::Clamp((FMath::Abs(gap)-.049)/.41,0.,1.);
    const double tau=coast?.076:FMath::Lerp(cruise,.083,demand);
    const double change=gap*(1.-FMath::Exp(-dt/tau));
    Output+=FMath::Clamp(change,-slew*dt,slew*dt);
    if(FMath::Abs(Output-Anchor)<.0015)Output=Anchor;
    return Output;
 }
};
inline double Wrist25(double degrees,double dead,double full){
 const double x=FMath::Clamp((FMath::Abs(degrees)-dead)/(full-dead),0.,1.);
 return FMath::Sign(degrees)*x*(.43+.57*x);
}
struct FGrip {
 bool Valid=false;
 FQuat Attitude=FQuat::Identity;
 FVector At=FVector::ZeroVector;
};
struct FPalm {
 bool Valid=false,Pinched=false,Fist=false,Up=false;
 FVector At=FVector::ZeroVector;
 double Tilt=.0,Bank=.0;
};
struct FFrame {
 FGrip Pad[2];
 FPalm Hand[2];
 FRotator Head=FRotator::ZeroRotator;
 FVector Eye=FVector::ZeroVector;
 bool Crossbar=false;
 double Span=0.,Heading=0.;
};
struct FChoice {
 double Yaw=0.,Climb=0.,Throttle=0.;
 bool Lost=false,Changed=false,Menu=false,PinchTap=false,Thunder=false,Brake=false,Boost=false;
};
inline FPalm Articulate(const FVector& eye,const FVector& wrist,const FVector& palm,const FVector& index,
 const FVector& little,const FVector& middle,const FVector& thumbTip,const FVector& indexTip,const FVector& midTip,
 const FVector& littleTip,bool left,bool closed){
 FPalm hand;
 if(wrist.ContainsNaN()||palm.ContainsNaN()||middle.ContainsNaN()||index.ContainsNaN()||little.ContainsNaN()||
    thumbTip.ContainsNaN()||indexTip.ContainsNaN()||midTip.ContainsNaN()||littleTip.ContainsNaN())return hand;
 // Keypoints are centimetres after converting back from the UE tracking origin.
 FVector forward=middle-wrist;
 FVector right=left?index-little:little-index;
 const double width=right.Size();
 if(width<3.1||width>13.8||forward.Size()<3.8||forward.Size()>18.||FVector::Dist(eye,palm)>124.||eye.Z-palm.Z>58.)return hand;
 forward.Normalize();
 right-=forward*(forward|right);
 if(!right.Normalize())return hand;
 const FVector up=forward^right;
 hand.Valid=true;hand.At=palm;
 hand.Bank=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(-right.Z,-1.,1.)));
 hand.Tilt=FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(forward.Z,-1.,1.)));
 hand.Fist=FVector::Dist(midTip,palm)<.802*width&&FVector::Dist(littleTip,palm)<.924*width&&FVector::Dist(indexTip,palm)<1.097*width;
 hand.Pinched=!hand.Fist&&FVector::Dist(indexTip,thumbTip)<width*(closed?.49:.313);
 hand.Up=!hand.Fist&&up.Z<-.66;
 return hand;
}
struct FFilter {
 ESource Source=ESource::None,Pending=ESource::None;
 FQuat Zero[2]{FQuat::Identity,FQuat::Identity};
 FVector Rest=FVector::ZeroVector;
 double NeutralSpan=0.,Tilt=0.,Bank=0.;
 double Pitch=0.,Steer=0.,Power=0.,Waiting=0.,Stable=0.,Glance=0.,Consumed=0.,PrevHeading=0.,PeekDown=0.;
 double FistHeld=0.,PalmHeld=0.,GazeRef=0.;
 bool Pinch=false,Ready=true,NeedsNeutral=true,PendingLook=false,Charge=false,LowerLatch=false;
 FHold25 Bank25,Incline25,StickX25,StickY25;
 double StickRest25=0.,UserTime25=0.;
 bool StickOwns25=false;
 bool Single()const{return Source==ESource::Left||Source==ESource::Right;}
 bool Hands()const{return Source==ESource::PalmR||Source==ESource::PalmL;}
 bool Controller()const{return Source==ESource::Bar||Single();}
 bool Touchless()const{return Source==ESource::Head||Hands();}
 void Center(){
    Bank25.Reset();Incline25.Reset();StickX25.Reset();StickY25.Reset();
    StickOwns25=false;UserTime25=StickRest25=0.;
    NeedsNeutral=true;Pitch=Steer=Power=Glance=Consumed=FistHeld=PalmHeld=PeekDown=.0;
    Charge=PendingLook=false;Ready=false;
 }
 void Calibrate(const FFrame& m){
    for(int i=0;i<2;i++)Zero[i]=m.Pad[i].Attitude;
    const auto& hand=m.Hand[Source==ESource::PalmL?0:1];
    Rest=hand.At-m.Eye;Bank=hand.Bank;Tilt=hand.Tilt;NeutralSpan=m.Span;
    PrevHeading=m.Heading;NeedsNeutral=false;
 }
 ESource Detect(const FFrame& m)const{
    if(m.Pad[0].Valid&&m.Pad[1].Valid&&m.Crossbar)return ESource::Bar;
    if(m.Pad[0].Valid&&m.Pad[1].Valid)return Source==ESource::Left?ESource::Left:ESource::Right;
    if(m.Pad[1].Valid)return ESource::Right;
    if(m.Pad[0].Valid)return ESource::Left;
    if(m.Hand[0].Valid&&Source==ESource::PalmL)return ESource::PalmL;
    if(m.Hand[1].Valid)return ESource::PalmR;
    if(m.Hand[0].Valid)return ESource::PalmL;
    return ESource::Head;
 }
 // A stick takes both axes. Release passes through neutral; the resting
 // wrist cannot unexpectedly start a turn when a climb stick is released.
 FVector2D Arbitrate25(double x,double y,double dt,const FChoice& fromPose){
    if(!Controller())return {fromPose.Yaw,fromPose.Climb};
    if(FMath::Max(FMath::Abs(x),FMath::Abs(y))>.176){StickOwns25=true;StickRest25=0.;}
    if(!StickOwns25)return {fromPose.Yaw,fromPose.Climb};
    double sx=StickX25.Push(Wrist25(x,.151,1.),dt,.021,.114,6.1);
    double sy=StickY25.Push(Wrist25(y,.157,1.),dt,.024,.132,5.62);
    if(FMath::Abs(x)<.13&&FMath::Abs(y)<.13&&FMath::Abs(fromPose.Yaw)<.045&&FMath::Abs(fromPose.Climb)<.045)
       StickRest25+=dt;
    else StickRest25=0.;
    if(StickRest25>.138){StickOwns25=false;StickX25.Reset();StickY25.Reset();}
    return {sx,sy};
 }
 bool Takeover25(double x,double y,double dt){
    const double effort=FMath::Max(FMath::Abs(x),FMath::Abs(y));
    if(effort>.058)UserTime25+=FMath::Min(.066,dt);else UserTime25=0.;
    return UserTime25>=(effort>.24?.067:.119);
 }
 FChoice Sample(const FFrame& m,double dt,bool paused,bool allowTilt){
    FChoice out;
    const auto next=Detect(m);
    if(next!=Pending){Pending=next;Waiting=0.;}
    Waiting+=dt;
    if(Source!=next){
       // Drop live controls at once on tracking loss. Debounce transitions
       // so a one-frame occlusion never turns a bar into a loose wrist.
       const double settle=Source==ESource::None?.134:next==ESource::Head?.62:Source==ESource::Bar?.372:.213;
       if(Waiting<settle){
          Bank25.Reset();Incline25.Reset();StickX25.Reset();StickY25.Reset();UserTime25=StickRest25=0.;StickOwns25=false;
          out.Lost=true;Pitch=Steer=Power=0.;Glance=0.;FistHeld=PalmHeld=PeekDown=0.;Charge=false;
          Ready=false;Pinch=false;Stable=0.;
          return out;
       }
       Source=next;Center();Stable=0.;out.Changed=true;
    }
    Stable+=dt;
    if(NeedsNeutral)Calibrate(m);
    const bool pressed=m.Hand[0].Pinched||m.Hand[1].Pinched;
    out.PinchTap=pressed&&!Pinch&&Ready&&Hands();Pinch=pressed;
    if(!Pinch&&!m.Hand[0].Fist&&!m.Hand[1].Fist)Ready=true;
    double yaw=0.,pitch=0.,thrust=0.;
    const double dh=FMath::UnwindDegrees(m.Heading-PrevHeading);PrevHeading=m.Heading;
    if(paused){PeekDown=PalmHeld=0.;return out;}
    if(Touchless()){
       if(m.Head.Pitch> -41.)LowerLatch=false;
       const bool down=m.Head.Pitch< -61.&&FMath::Abs(m.Head.Roll)<32.;
       PeekDown=down&&!LowerLatch?PeekDown+dt:0.;
       if(PeekDown>1.31){LowerLatch=true;out.Menu=true;PeekDown=0.;return out;}
    }
    if(Source==ESource::Head){
       const double angle=m.Head.Yaw;
       // A steady look sets a heading. Consume degrees already flown so
       // an unchanged headset pose never causes an endless spin.
       const bool intentional=FMath::Abs(angle)>17.||(FMath::Abs(m.Head.Pitch)>15.&&m.Head.Pitch> -53.);
       if(!intentional||m.Head.Pitch< -55.){
          PendingLook=false;Consumed=Glance=0.;GazeRef=angle;
       }else{
          if(!PendingLook||FMath::Abs(FMath::UnwindDegrees(angle-GazeRef))>16.){
             Glance=0.;Consumed=0.;PendingLook=true;GazeRef=angle;
          }
          if(Glance>.464)Consumed=FMath::Clamp(Consumed+dh,-171.,171.);
          Glance+=dt;
          const double yield=FMath::Clamp((Glance-.464)/.37,0.,1.);
          if(FMath::Abs(angle)>17.)yaw=.79*Axis(FMath::Clamp(angle,-123.,123.)-Consumed,5.,56.)*yield;
          pitch=.818*Axis(m.Head.Pitch,14.,39.)*yield;
       }
    }else if(Hands()){
       const int i=Source==ESource::PalmL?0:1;
       const FPalm& a=m.Hand[i];
       PalmHeld=(m.Hand[0].Up||m.Hand[1].Up)?PalmHeld+dt:0.;
       if(PalmHeld>.78){out.Menu=true;PalmHeld=0.;return out;}
       if(!a.Up&&PalmHeld<.001&&Stable>.248){
          if(!a.Fist){
             yaw=Wrist25(a.Bank-Bank,9.,36.);
             pitch=Wrist25(a.Tilt-Tilt,8.,32.);
             double push=FRotator(0.,m.Head.Yaw,0.).Vector()|(a.At-m.Eye-Rest);
             thrust=Axis(push,5.9,24.);
          }
          if(Ready&&a.Fist)FistHeld+=dt;
          else FistHeld=0.;
          Charge=FistHeld>.318;
          out.Thunder=Charge;
          out.Brake=thrust<-.93;out.Boost=thrust>.927;
       }
    }else if(Controller()&&allowTilt){
       auto wrist=[&](int i){
          FQuat q=Zero[i].Inverse()*m.Pad[i].Attitude;
          auto right=q.GetRightVector();auto forward=q.GetForwardVector();
          return FVector2D(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(-right.Z,-1.,1.))),
             FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(forward.Z,-1.,1.))));
       };
       if(Single()){
          const auto a=wrist(Source==ESource::Left?0:1);
          // Roll measured against the local horizon stays independent of pitch.
          FQuat q=Zero[Source==ESource::Left?0:1].Inverse()*m.Pad[Source==ESource::Left?0:1].Attitude;
          const double roll=FMath::RadiansToDegrees(FMath::Atan2(-q.GetRightVector().Z,q.GetUpVector().Z));
          yaw=Wrist25(roll,8.6,32.);pitch=Wrist25(a.Y,7.5,29.);
       }else{
          auto avg=.5*(wrist(0)+wrist(1));
          const double b=Wrist25(m.Span-NeutralSpan,6.7,25.);
          const double twist=Wrist25(avg.X,9.1,32.);
          yaw=FMath::Clamp(b+.34*twist*(1.-FMath::Abs(b)),-1.,1.);
          pitch=Wrist25(avg.Y,7.1,27.);
       }
    }
    if(Controller()||Hands()){
       Steer=Bank25.Push(yaw,dt,Hands()?.059:.045,Hands()?.211:.172,4.32);
       Pitch=Incline25.Push(pitch,dt,Hands()?.068:.057,Hands()?.23:.184,4.18);
    }else{
       Steer=Blend(Steer,yaw,dt,.182);Pitch=Blend(Pitch,pitch,dt,.182);
    }
    Power=Blend(Power,thrust,dt,.198);
    out.Yaw=Steer;out.Climb=Pitch;out.Throttle=Power;
    return out;
 }
};
}
