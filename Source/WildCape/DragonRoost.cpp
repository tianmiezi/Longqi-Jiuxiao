#include "CloudDragon.h"
#include "CapeField.h"

namespace Eastern {
namespace {
double EaseH(double u){return Cape::Ramp(0,1,u);}
FVector RayH(double theta){return FVector(FMath::Cos(theta),FMath::Sin(theta),0);}
double ApproachH(double x,double y,double dt,double rate=4.){return FMath::Lerp(x,y,1.-FMath::Exp(-rate*dt));}
}
bool FCloudDragon::Roost(double side,bool automatic){
 using M=ETravel;
 if(Storm.Busy()||Glide||TurningBack||Act.Gate>.01||Act.SpinT<1.39||Act.JumpT<1.68
    ||(Mode!=M::Walk&&Mode!=M::Air))return false;
 bool walk=Mode==M::Walk;
 double closest=walk?31.:48.;
 const FVector forward=FRotator(0,Yaw,0).Vector();
 const FVector right=FVector::UpVector^forward;
 FVector axis=FVector::ZeroVector;
 for(const FVector& p:Cape::Pillars){
    FVector v=Head-p;
    double distance=v.Size2D();
    if(distance<7.4||distance>closest||v.Z>38.||v.Z<.7)continue;
    if(!walk&&Speed>42.)continue;
    if(automatic&&!walk&&Speed>9.&&(v|forward)>distance*.34)continue;
    closest=distance;axis=p;
 }
 bool tor=!axis.IsZero();
 if(!tor){
    if(!walk)return false;
    // Settle on the side with the flatter bed and a free inside loop.
    double best=1.e6,base=Cape::Height(Head.X,Head.Y);
    if(base<1.05)return false;
    for(double turn:{side,-side}){
       FVector center=Head+forward*1.32+right*(7.77*turn);
       double cost=0;
       for(int j=0;j<32;j++){
          FVector test=center+RayH(j*2.39996)*(j<12?4.7:9.6);
          double z=Cape::Height(test.X,test.Y);
          cost=FMath::Max(cost,FMath::Abs(z-base));
          if(z<.34||Ground(test.X,test.Y)>z+4.9)cost+=9.;
       }
       if(cost<best){axis=center;axis.Z=base;best=cost;side=turn;}
    }
    if(best>4.75){
       // No safe coil on a steep scree slope or beneath the trees. Plant
       // the feet and go into standing idles until the pilot moves.
       if(automatic){Desired=0.;LookYaw=Yaw;}
       return false;
    }
 }
 if(tor){
    // Choose the nearer tangent so either side can be used on approach.
    double cross=((Head-axis)^forward).Z;
    if(FMath::Abs(cross)>.24*closest)side=FMath::Sign(cross);
    double a=FMath::Atan2(Head.Y-axis.Y,Head.X-axis.X);
    HomeAngle=a+side*FMath::Acos(4.13/closest);
    Rest=axis+RayH(HomeAngle)*4.13+FVector(0,0,7.09);
    PathTime=FMath::Clamp((Rest-Head).Size()/10.1+.46,1.18,5.7);
 }else{
    Rest=Head+forward*1.32;
    Rest.Z=Cape::Height(Rest.X,Rest.Y)+3.12;
    StartYaw[0]=Yaw;StartTilt[0]=Tilt;StartRoll[0]=Lean;
    for(int k=1;k<Capacity;k++){
       auto sample=Follow(k*Step);
       auto dir=(Follow((k-1)*Step).P-sample.P).Rotation();
       StartYaw[k]=StartYaw[k-1]+FMath::UnwindDegrees(dir.Yaw-StartYaw[k-1]);
       StartRoll[k]=sample.Roll;StartTilt[k]=dir.Pitch;
    }
 }
 Entry=Head;HoldYaw=Yaw;HoldTilt=Tilt;HomeYaw=Yaw;BaseRoll=Lean;
 StartSpeed=Speed;SavedSpeed=walk?3.65:FMath::Clamp(Desired,24.,55.);
 Haven=tor?EHaven::Tor:EHaven::Meadow;
 HavenCenter=axis;Automatic=automatic;Mode=M::Coil;CoilSide=side;
 Idle=QuietTime=CoilTime=RestTime=0.;
 Lean=BaseRoll;Desired=LookPitch=0;LookYaw=Yaw;
 TurningBack=Frozen=PendingCoil=PendingDive=PitchKey=Steering=false;
 Glide=0;Carry=ClimbOut=Unfurl=Swipe=ExitBlend=0.;
 return true;
}
void FCloudDragon::LeaveRoost(){
 if(Haven==EHaven::None)return;
 bool onFoot=Haven==EHaven::Meadow;
 Mode=onFoot?ETravel::Walk:ETravel::Air;
 Desired=onFoot?3.65:34.;
 if(!onFoot){ClimbOut=.86;Act.LaunchT=0.;}
 Idle=QuietTime=0.;Automatic=false;Frozen=false;
 Unfurl=SkinSpan()+2.;ExitBlend=onFoot?.27:1.;
 LookYaw=Yaw;LookPitch=0.;Haven=EHaven::None;
}
void FCloudDragon::Attend(double dt){
 using V=FVector;
 bool tor=Haven==EHaven::Tor;
 CoilTime+=dt;
 double t=CoilTime;
 V prev=Head;
 double roll0=Lean;
 HomeCam=FMath::Min(1.,HomeCam+dt/(tor?2.82:2.35));
 Foot=ApproachH(Foot,tor?0.:1.,dt);
 Swim=ApproachH(Swim,0,dt);Surge=ApproachH(Surge,0,dt);Sub=ApproachH(Sub,0,dt);
 Tuck=ApproachH(Tuck,tor?.76:.43,dt);
 TurnRate=0.;Curl=ApproachH(Curl,0,dt);CamBlend=ApproachH(CamBlend,0,dt);
 double complete=tor?PathTime+5.95:4.46;
 RestTime=FMath::Max(0.,t-complete);
 double drift=FMath::Sin(RestTime*.74);
 double relax=EaseH(RestTime/1.04);
 if(tor){
    V dir=RayH(HomeAngle+CoilSide*PI*.5);
    if(t<PathTime){
       double u=t/PathTime;
       double reach=FMath::Min((Entry-Rest).Size()*.74,PathTime*FMath::Max(StartSpeed,5.));
       V take=FRotator(HoldTilt,HoldYaw,0.).Vector()*reach;
       V arrive=(dir+V(0,0,.34))*FMath::Min(13.,PathTime*7.);
       Head=FMath::CubicInterp(Entry,take,Rest,arrive,u);
       Head.Z=FMath::Max(Head.Z,Cape::Height(Head.X,Head.Y)+3.31);
    }else{
       // Follow a real helix at almost constant linear speed. Ease the
       // last quarter turn and emerge above the broken capstone.
       double u=FMath::Min(1.,(t-PathTime)/5.95);
       double w=(u-.5*FMath::Square(FMath::Max(0.,u-.78))/.22)/.89;
       double a=HomeAngle+CoilSide*13.55*w;
       double r=4.13-.48*EaseH(w/.14)+.97*EaseH((w-.835)/.165);
       Head=HavenCenter+RayH(a)*r+V(0,0,7.09+19.68*w+.43*FMath::Sin(w*PI*4.));
    }
    FVector delta=Head-prev;
    Speed=delta.Size()/dt;
    if(Speed>.018){
       FRotator rot=delta.Rotation();
       Yaw+=FMath::UnwindDegrees(rot.Yaw-Yaw)*(1.-FMath::Exp(-dt*14.));
       Tilt=ApproachH(Tilt,rot.Pitch,dt,10.);
    }else Tilt=ApproachH(Tilt,4.2+drift*1.4,dt);
    Lean=ApproachH(Lean,CoilSide*(6.+7.*EaseH(Speed/8.)),dt);
    Trace(prev,roll0);
    Wrap=EaseH((t-PathTime*.52)/2.3);
    Bank=EaseH(t/1.84);
 }else{
    double u=EaseH(t/1.13);
    Head=FMath::Lerp(Entry,Rest,u);
    Speed=StartSpeed*(1.-u);
    Lean=BaseRoll*(1.-u);Tilt=HoldTilt*(1.-u);Yaw=HoldYaw;
    Bank=EaseH(t/2.58);
    Recline=EaseH((t-1.39)/3.18);
    Latest=0;Moved=0;Ribbon[0]={Head,Lean};
    double yaw=Yaw;
    V last=Head;
    // Integrate curvature rather than blending two positions through the
    // centre of the body. The outer shoulder stays open for the forepaws.
    for(int k=1;k<Capacity;k++){
       double s=(k-.5)*Step/BodyScale;
       double q=EaseH((t-.86*(1.-EaseH(s/(SkinSpan()-5.))))/3.62);
       double radius=10.21-5.65*EaseH(s/(SkinSpan()+2.));
       double arc=-CoilSide*FMath::RadiansToDegrees(Step/(radius*BodyScale))*(.48+.52*EaseH(s/4.));
       yaw+=FMath::Lerp(StartYaw[k]-StartYaw[k-1],arc,q);
       double angle=StartTilt[k]*(1.-q);
       last-=FRotator(angle,yaw,0.).Vector()*Step;
       Ribbon[Capacity-k]={last,StartRoll[k]*(1.-q)};
    }
 }
 VelocityZ=(Head.Z-prev.Z)/dt;
 Motion=ApproachH(Motion,Cape::S(Speed/12.),dt,3.9);
 Gaze=ApproachH(Gaze,CoilSide*(tor?-26.:11.)*Bank+drift*7.,dt);
 Nod=ApproachH(Nod,tor?-6.+3.*drift:-.7-2.7*relax+2.1*drift,dt);
 Phase+=dt*(.60+.044*Speed);
}
void FCloudDragon::HavenCamera(FVector& origin,FVector& focus,FVector& offset,double& fov)const{
 if(HomeCam<.0001||View==4)return;
 const bool tor=Wrap>.001||Haven==EHaven::Tor;
 const double a=EaseH(HomeCam);
 FVector axis=HavenCenter;
 double dist=tor?46.9:30.4;
 if(tor){
    // Remain on one side while the head winds around the axis.
    double q=EaseH((CoilTime-PathTime)/6.);
    axis.Z+=9.4+q*6.9;
    axis+=FVector(Head.X-axis.X,Head.Y-axis.Y,0.)*(.68-.58*EaseH(CoilTime/PathTime));
    dist-=(1.-q)*1.9;
 }else axis.Z+=1.96;
 // Share the arrival side until the face clears the stone. Pan
 // slowly with the climb, then hold a three-quarter view at the summit.
 double climb=EaseH((CoilTime-PathTime*.57)/5.93);
 const double yaw=tor?HomeAngle+CoilSide*FMath::Lerp(3.89,1.729,climb):
                      FMath::DegreesToRadians(HomeYaw)+CoilSide*.168;
 FVector eye=RayH(yaw+CoilSide*.18*FMath::Sin(.29*CoilTime))*dist;
 eye.Z=tor?13.6+3.1*FMath::Sin(.25*CoilTime):18.1+2.9*FMath::Cos(.36*CoilTime);
 FRotator start=offset.Rotation(),end=eye.Rotation();
 start.Yaw+=a*FMath::UnwindDegrees(end.Yaw-start.Yaw);
 start.Pitch=FMath::Lerp(start.Pitch,end.Pitch,a);
 offset=start.Vector()*FMath::Lerp(offset.Size(),eye.Size(),a);
 origin=FMath::Lerp(origin,axis,a);
 focus=FMath::Lerp(focus,axis,a);
 fov=FMath::Lerp(fov,tor?69.:61.,a);
}
}
