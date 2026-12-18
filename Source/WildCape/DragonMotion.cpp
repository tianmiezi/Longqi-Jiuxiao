#include "DragonMotion.h"
#include "CapeField.h"
#include "CloudDragon.h"

namespace Eastern {
namespace {
double S(double x){x=FMath::Clamp(x,0.,1.);return x*x*(3.-2.*x);}
double Pulse(double t,double a,double b,double c,double d){return S((t-a)/(b-a))*(1.-S((t-c)/(d-c)));}
double Damp(double a,double b,double rate,double dt){return b+(a-b)*FMath::Exp(-rate*dt);}
// Critically damped response retains velocity through a target change.
void Chase(double& x,double& v,double target,double rate,double dt){
 double a=x-target,b=v+rate*a,k=FMath::Exp(-rate*dt);
 x=target+(a+b*dt)*k;v=(v-rate*b*dt)*k;
}
FBodyCue Mix(const FBodyCue& a,const FBodyCue& b,double t){
 FBodyCue c;
 c.Look=FMath::Lerp(a.Look,b.Look,t);
 c.Chin=FMath::Lerp(a.Chin,b.Chin,t);
 c.Gather=FMath::Lerp(a.Gather,b.Gather,t);
 c.Reach=FMath::Lerp(a.Reach,b.Reach,t);
 c.Roll=FMath::Lerp(a.Roll,b.Roll,t);
 c.Load=FMath::Lerp(a.Load,b.Load,t);
 c.Lift=FMath::Lerp(a.Lift,b.Lift,t);
 c.Turn=FMath::Lerp(a.Turn,b.Turn,t);
 c.Twist=FMath::Lerp(a.Twist,b.Twist,t);
 c.Paddle=FMath::Lerp(a.Paddle,b.Paddle,t);
 c.Flare=FMath::Lerp(a.Flare,b.Flare,t);
 c.Breathe=FMath::Lerp(a.Breathe,b.Breathe,t);
 c.Lunge=FMath::Lerp(a.Lunge,b.Lunge,t);
 c.Paw=FMath::Lerp(a.Paw,b.Paw,t);
 c.Settle=FMath::Lerp(a.Settle,b.Settle,t);
 c.Charge=FMath::Lerp(a.Charge,b.Charge,t);
 c.Drive=FMath::Lerp(a.Drive,b.Drive,t);
 c.Snap=FMath::Lerp(a.Snap,b.Snap,t);
 return c;
}
}
void FPerformance::Record(double dt){
 Remainder+=dt;
 while(Remainder>=Interval){
   Remainder-=Interval;
   Cursor=(Cursor+1)%Count;
   Trail[Cursor]=Live;
 }
}
FBodyCue FPerformance::Read(double delay)const{
 if(delay<=Remainder)return Live;
 double q=FMath::Clamp((delay-Remainder)/Interval,0.,double(Count-2));
 int n=int(q),idx=(Cursor+Count-n)%Count;
 return Mix(Trail[idx],Trail[(idx+Count-1)%Count],q-n);
}
void FCloudDragon::Request(EGesture move,double side){
 using M=EGesture;
 if(move==M::None)return;
 auto& a=Act;
 if(a.Queued&&a.Queue[a.Queued-1].Kind==move)return;
 if(move==M::Return&&TurningBack)return;
 if(move==M::Return&&a.LookT<1.41&&FMath::Abs(side)<.5)side=a.LookSign;
 if(FMath::Abs(side)<.5)side=LastDir;
 if(a.Queued<3)a.Queue[a.Queued++]={move,side};
 else a.Queue[2]={move,side};
 Idle=0.;Frozen=false;
}
void FCloudDragon::CancelSequence(){
 Act.Queued=0;Act.FromWater=false;
 if(!Act.Pushed){Act.Pushed=true;Act.JumpT=20.;}
 Act.Gate=0.;
 Act.ReturnT=20.;
 TurningBack=false;
}
void FCloudDragon::Gestures(const FControls& c,double dt){
 using M=EGesture;
 auto& a=Act;
 a.LookT+=dt;a.CallT+=dt;a.JumpT+=dt;a.SpinT+=dt*a.SpinRate;a.ReturnT+=dt;a.LaunchT+=dt;
 if(a.SpinT>=1.20)a.SpinRate=1.;
 a.Gate=FMath::Max(0.,a.Gate-dt);
 if(c.Slow){
    if(a.Queued||!a.Pushed||TurningBack)CancelSequence();
    if(a.JumpT<1.83)a.JumpT=2.;
 }
 if(a.FromWater&&Head.Z-Cape::LQ::Datum(Head)>=3.2)a.FromWater=false;
 if(a.Queued>0&&a.Gate<=0.){
   FRequest r=a.Queue[0];
   // The next gesture may start on the recovery of its predecessor.
   // A second axial roll must wait for the base angle to finish.
   bool wait=(r.Kind==M::Roll&&(a.SpinT<1.21||(a.FromWater&&Head.Z-Cape::LQ::Datum(Head)<3.2)))||(r.Kind==M::Leap&&a.JumpT<1.73)
          ||(r.Kind==M::Call&&a.CallT<1.61)||(r.Kind==M::Look&&a.LookT<1.19);
   if(!wait){
     bool grounded=Mode==ETravel::Walk||Mode==ETravel::Approach||Haven==EHaven::Meadow;
     if(grounded&&(r.Kind==M::Roll||r.Kind==M::Return))r.Kind=M::Leap;
     else{
       --a.Queued;
       for(int i=0;i<a.Queued;i++)a.Queue[i]=a.Queue[i+1];
     }
     a.Started++;a.Last=r.Kind;Idle=0.;
     switch(r.Kind){
       case M::Look:
         a.LookSign=r.Side;a.LookT=0.;a.Gate=.46;break;
       case M::Leap:
         a.JumpT=0.;a.Pushed=false;a.FromWater=Mode==ETravel::Swim||Mode==ETravel::Dive;a.Gate=.72;break;
       case M::Roll:
         if(Mode==ETravel::Coil)Release();
         if(a.HasSpin)a.SpinBase+=a.SpinSide*360.*a.SpinTurns;
         a.HasSpin=true;a.SpinTurns=a.SpinRate=1.;
         a.SpinSide=r.Side;a.SpinT=0.;a.Gate=.91;break;
       case M::Call:
         a.CallT=0.;a.Gate=.97;break;
       case M::Return:
         a.ReturnT=0.;BendBack(r.Side);a.Gate=.61;break;
       default:break;
     }
   }
 }
 if(!a.Pushed&&a.JumpT>=.29){
    a.Pushed=true;
    if(Mode!=ETravel::Air)Travel(ETravel::Air);
    Desired=FMath::Max(Desired,32.);LookPitch=0.;Idle=0.;
 }
 double j=a.JumpT;
 double prep=Pulse(j,0,.19,.245,.47),push=Pulse(j,.235,.50,.77,1.18);
 double drive=-9.*prep+48.*push-23.*Pulse(j,.89,1.25,1.37,1.83);
 if(c.Slow||FMath::Abs(c.Pitch)>.1||MouseSteered)drive=0.;
 a.PitchDrive=Damp(a.PitchDrive,drive,16.,dt);
 a.Thrust=Damp(a.Thrust,c.Slow?0.:push,10.,dt);
}
void FCloudDragon::Express(const FControls& c,double dt){
 auto& a=Act;
 auto& v=a.Live;
 const double j=a.JumpT,h=a.CallT,r=a.SpinT;
 const bool folded=Mode==ETravel::Coil;
 const double look=Pulse(a.LookT,0.,.42,.69,1.32);
 const double turn=FMath::Clamp(TurnRate/99.,-1.,1.);
 const double torque=FMath::Clamp((TurnRate-a.LastTurn)/FMath::Max(dt*850.,.001),-1.,1.);
 a.LastTurn=TurnRate;
 double lunge=Pulse(j,.24,.55,.83,1.45);
 double recoil=Pulse(j,.9,1.23,1.32,1.82);
 double call=Pulse(h,.27,.65,.99,1.56);
 double intake=Pulse(h,0.,.19,.25,.48);
 // Let the neck draw back on the breath. A held note has a second
 // swell and a slower jaw release, independent of propulsion.
 const double throat=LongVoice?Pulse(VoiceTime,0.,.31,2.62,3.65)*(.83+.14*FMath::Sin(VoiceTime*4.05)):
                         Pulse(VoiceTime,0.,.16,.56,1.19)*.78;
 call=FMath::Max(call,throat);
 if(HoldingVoice)intake=FMath::Max(intake,Pulse(VoiceHeld,0.,.28,.51,.7));
 double dip=Pulse(j,.0,.19,.25,.46);
 double blink=Pulse(FMath::Fmod(Clock+1.21,4.87),.05,.12,.142,.234);
 double stretch=Pulse(a.LaunchT,.03,.25,.43,1.09);
 double eased=FMath::Max(0.,a.LastSurge-Surge);
 a.Coast=FMath::Min(1.,a.Coast*FMath::Exp(-dt*3.)+eased*1.85);
 a.LastSurge=Surge;
 if(!a.OnLand&&Mode==ETravel::Walk&&Clock>.10)a.GroundLoad=.81;
 a.OnLand=Mode==ETravel::Walk;
 a.GroundLoad=Damp(a.GroundLoad,0.,5.3,dt);
 double airBrake=c.Slow?1.:0.;
 a.Brake=Damp(a.Brake,airBrake,5.2,dt);
 double shore=Mode==ETravel::Approach?S(1.-(Head.Z-Ground(Head.X,Head.Y,false))/15.):0.;
 a.Shore=Damp(a.Shore,shore,7.4,dt);
 double drop=FMath::Clamp(VelocityZ/9.,-1.,1.);
 double climb=FMath::Clamp(Tilt/44.,-1.,1.);
 double drive=folded?0.:FMath::Lerp(climb,drop,Swim);
 double peek=Pulse(a.ReturnT,0.,.17,.26,.84)*LastDir;
 double wind=Pulse(r,.0,.113,.137,.29);
 double spin=Pulse(r,.12,.34,.93,1.26);
 // Long pauses with separate attention, shoulder, jaw and tail beats.
 const bool quiet=!Storm.Busy()&&(folded||Speed<.58)&&a.Gate<=0.&&h>1.64&&j>1.85&&r>1.3&&a.LookT>1.3;
 a.RestWeight=Damp(a.RestWeight,quiet?(folded?S((CoilTime-1.55)/.95):.64):0.,quiet?2.6:6.8,dt);
 a.RestTime+=dt*(quiet?1.:0.);
 const double beat=FMath::Fmod(a.RestTime,23.7);
 const double side=CoilSide*(FMath::Fmod(a.RestTime,47.4)<23.7?1.:-1.);
 double watch=a.RestWeight*Pulse(beat,2.4,3.65,4.4,5.7);
 double paw=a.RestWeight*Pulse(beat,5.65,6.86,7.45,8.82);
 double sniff=a.RestWeight*Pulse(beat,9.55,10.65,11.,12.92);
 double yawn=a.RestWeight*Pulse(beat,14.3,15.68,16.45,18.27);
 double settle=a.RestWeight*Pulse(beat,18.26,20.,20.8,23.56);
 double leanBack=side*(28.*watch-23.*paw-16.*sniff+10.*settle)+a.RestWeight*FMath::Sin(Clock*.79)*6.;
 v.Paw=Damp(v.Paw,side*paw,5.3,dt);
 v.Settle=Damp(v.Settle,settle,3.2,dt);
 // Look contains the request for the whole anterior curve. Only a small
 // fraction becomes an independent skull gesture in the Longqi rig.
 double lookAngle=a.LookSign*look*(TailInsert>0.?44.:63.)*(1.-.61*FMath::Abs(turn));
 // A tucked muzzle, closed eyes, a long inhale then a paw stretch on
 // the meadow. On a rock the head scans the water below and looks upwind.
 double cycle=FMath::Fmod(RestTime,21.8);
 double quietBody=(a.Gate<=0.&&h>1.7&&j>1.8&&r>1.42&&a.LookT>1.33)?1.:0.;
 double curled=Haven==EHaven::Meadow?quietBody:0.;
 double lookout=Haven==EHaven::Tor?quietBody:0.;
 double floatIdle=Swim*(1.-Motion)*quietBody;
 double breath=FMath::Sin(Clock*1.14);
 double nodOff=curled*Pulse(cycle,2.8,5.5,9.5,11.51);
 double rouse=curled*Pulse(cycle,11.31,12.61,13.33,15.8);
 double survey=lookout*Pulse(cycle,.65,2.69,5.34,8.98);
 double scent=lookout*Pulse(cycle,10.85,13.28,14.81,18.19);
 Doze=Damp(Doze,nodOff,3.21,dt);
 StretchRest=Damp(StretchRest,rouse,4.2,dt);
 leanBack+=CoilSide*(14.*Doze-17.*StretchRest+28.*survey-19.*scent);
 leanBack+=floatIdle*9.6*FMath::Sin(Clock*.69);
 double pivot=Gaze+lookAngle+peek*22.+5.*turn+4.*torque+leanBack;
 Chase(v.Look,a.VLook,FMath::Clamp(pivot,-73.,73.),21.,dt);
 v.Charge=Storm.Gather;
 // Release the braced shoulders after the roll while keeping the boost.
 v.Drive=Storm.Burst*(Storm.Wet?1.:1.-.54*S((Storm.Time-3.26)/.90));
 double nod=Nod+4.*a.Coast+4.*stretch-8.*a.GroundLoad+23.*call-12.*intake-11.*dip+11.*lunge-9.*recoil+9.*a.Brake+6.*look;
 nod+=-8.*v.Charge+3.*v.Drive;
 nod+=-12.*watch-17.*paw+16.*sniff+22.*yawn-9.*settle;
 nod+=2.*FMath::Sin(Clock*1.79)+4.*a.Shore-5.*Surge+4.*drive;
 nod+=-8.2*Doze+15.6*StretchRest-16.3*survey+10.*scent+floatIdle*(4.+breath*3.72);
 Chase(v.Chin,a.VChin,FMath::Clamp(nod,-27.,32.),18.,dt);
 Chase(v.Turn,a.VTurn,turn+.18*torque,15.,dt);
 Chase(v.Lift,a.VLift,drive,12.,dt);
 Chase(v.Load,a.VLoad,dip+.53*v.Charge+.63*intake+.64*a.Brake+.38*Curl+.42*wind,16.,dt);
 // Keep the rotation unwrapped until the last vertebra has completed it.
 // A long axial roll eases in once and out once. Keep its angular
 // velocity continuous at the seam between revolutions.
 const double u=FMath::Clamp((r-.126)/1.073,0.,1.);
 constexpr double ramp=.17;
 const double edge=FMath::Min(u,1.-u);
 const double arcFraction=(edge<ramp?edge*edge/(2.*ramp):edge-.5*ramp)/(1.-ramp);
 const double phase=a.SpinTurns>1.?(u<.5?arcFraction:1.-arcFraction):S(u);
 v.Roll=a.HasSpin?a.SpinBase+a.SpinSide*(360.*phase*a.SpinTurns-15.*wind):0.;
 v.Twist=spin*a.SpinSide;
 v.Breathe=(.11+.18*Bank+.26*(1.-Motion))*FMath::Sin(Clock*1.94);
 v.Breathe+=.147*breath*Doze+.32*StretchRest+.13*scent;
 v.Breathe+=.29*sniff+.54*yawn-.33*settle-.26*paw;
 v.Gather=Damp(v.Gather,S(.64*v.Charge+.55*v.Drive+.82*spin+.8*Surge+.75*dip+.27*Curl),13.,dt);
 v.Reach=Damp(v.Reach,.43*v.Drive+.91*lunge+.82*ExitBlend+.74*call+.38*look+.97*a.Shore+.43*a.Coast+.36*stretch+.3*yawn,9.,dt);
 v.Paddle=Damp(v.Paddle,Swim*(1.-.65*Sub)*(1.-Surge),9.,dt);
 v.Flare=Damp(v.Flare,.27*v.Charge+call+.4*yawn+.22*sniff,13.,dt);
 v.Lunge=Damp(v.Lunge,lunge-.68*recoil,11.,dt);
 double tail=FMath::Clamp((a.LastTurn*.0108),-1.,1.);
 v.Snap=Damp(v.Snap,tail+.48*torque+side*(.42*watch-.63*settle),6.,dt);
 a.Crouch=Damp(a.Crouch,dip+.36*a.Shore+a.GroundLoad,13.,dt);
 a.Blink=FMath::Max(blink,FMath::Max(Pulse(h,.16,.22,.24,.33),.59*Pulse(j,.17,.24,.25,.39)));
 double jaw=.037+.052*(1.+FMath::Sin(2.04*Clock))*.5+.75*call+.24*Pulse(h,.43,.54,.62,.81)+.15*lunge+.082*Surge;
 a.Blink=FMath::Max3(a.Blink,.83*yawn+.43*settle,.976*Doze);
 jaw=FMath::Lerp(jaw,.038,Doze)+.18*StretchRest;
 jaw+=.17*v.Charge+.25*v.Drive+.57*yawn+.17*sniff;
 Chase(a.Jaw,a.VJaw,jaw,23.,dt);
 // Inertial trail for the whiskers, measured in the moving skull frame.
 double headYaw=Yaw+v.Look,headPitch=Tilt+v.Chin;
 double dy=FMath::UnwindDegrees(headYaw-a.PrevYaw),dp=headPitch-a.PrevPitch;
 a.PrevYaw=headYaw;a.PrevPitch=headPitch;
 if(Clock>.06){
    a.Whisker=Damp(a.Whisker,FMath::Clamp(dy/(dt*130.),-1.,1.),6.,dt);
    a.Droop=Damp(a.Droop,FMath::Clamp(dp/(dt*115.),-1.,1.),5.6,dt);
 }
 if(TailInsert>0.){
    // Soft limits keep breathing and anticipation alive at full rudder.
    const double glance=v.Look*.43,chin=v.Chin*.68;
    a.PoseYaw=glance/FMath::Sqrt(1.+FMath::Square(glance/10.));
    a.PosePitch=chin/FMath::Sqrt(1.+FMath::Square(chin/11.));
 }else{a.PoseYaw=v.Look;a.PosePitch=v.Chin;}
 a.Record(dt);
}
}
