#include "CloudDragon.h"
#include "FlightPaths.h"
#include "Engine/World.h"
#include "DragonClaw.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "Async/ParallelFor.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace Eastern {
namespace {
double E(double a,double b,double rate,double dt){return a+(b-a)*(1.-FMath::Exp(-rate*dt));}
double Fit(double a,double lo,double hi){return FMath::Clamp(a,lo,hi);}
double Ramp(double x){x=Fit(x,0.,1.);return x*x*(3.-2.*x);}
FIntPoint Grid(double x,double y){return {FMath::FloorToInt32(x/8.),FMath::FloorToInt32(y/8.)};}
}
#include "DragonFlow.inl"

void FCloudDragon::Plant(FVector p,float height,float width){
 // The old nine-point stencil leaves holes under 30-45 m crowns. Rasterise
 // a continuous tapered envelope for the large specimens only.
 if(width>9.f){
    FIntPoint home=Grid(p.X,p.Y);
    int reach=FMath::CeilToInt(width/8.f)+1;
    for(int i=-reach;i<=reach;i++)for(int j=-reach;j<=reach;j++){
        FIntPoint key=home+FIntPoint(i,j);
        double dx=key.X*8.+4.-p.X,dy=key.Y*8.+4.-p.Y;
        double d=FMath::Max(0.,FMath::Sqrt(dx*dx+dy*dy)-5.66);
        if(d>width)continue;
        float& top=Grove.FindOrAdd(key);
        top=FMath::Max(top,float(p.Z+height*(1.-.345*Ramp((d/width-.18)/.94))));
    }
    return;
 }
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
   auto& top=Grove.FindOrAdd(Grid(p.X+i*width*.92,p.Y+j*width*.92));
   top=FMath::Max(top,float(p.Z+height));
 }
}
float FCloudDragon::Ground(double x,double y,bool trees)const{
 if(Portable&&JadeField::Island()&&Cape::LQ::Grotto::Tunnel(FVector(x,y,Head.Z)))return float(Cape::LQ::Grotto::Platform(x,y));
 if(Portable)return FMath::Max(float(Cape::LQ::Datum(x,y)),Cape::Height(x,y));
 if(Cape::LQ::Active()&&Cape::LQ::Grotto::Tunnel(FVector(x,y,Head.Z)))return Cape::LQ::Grotto::Platform(x,y);
 float h=Cape::LQ::Active()?Cape::LQ::Ground(x,y):FMath::Max(0.f,Cape::Height(x,y));
 if(Cape::LQ::Active()){
    double low,roof;
    if(Cape::LQ::Hollows::Hit(x,y,low,roof)&&(Head.Z>(low+roof)*.5||low<h+8.))h=FMath::Max(h,float(roof));
 }
 // Flexible crowns do not become a floor. Boles deflect the leading link
 // horizontally, then the spine follows its actual track through the gap.
 if(trees)if(const float* g=Grove.Find(Grid(x,y)))h=FMath::Max(*g,h);
 return h;
}
// Look ahead once per rendered tick. Scan actual bole heights in a fan,
 // not the biome name, so the edge of a clearing cannot flip modes.
void FCloudDragon::ReadGaps(double dt){
 double weight=0.,pass=0.,nearest=1.e6;
 if(Cape::LQ::Active()&&!LongqiPaths::Baseline&&!Trunks.IsEmpty()&&Head.Z>2.&&Head.Z<2680.&&
    Mode==ETravel::Air&&!Glide&&!Storm.Busy()&&!Arc.Flying&&!TurningBack&&
    !Cape::LQ::Grotto::Level(Head)&&Head.Z>1.7+Cape::LQ::Datum(Head)){
    const double level=Head.Z-Ground(Head.X,Head.Y,false);
    if(level<92.){
       const FVector lead=FRotator(0.,Yaw,0.).Vector(),side(-lead.Y,lead.X,0.);
       const double horizon=Fit(11.+Speed*.7,20.,65.);
       const double tangent=FMath::Tan(FMath::DegreesToRadians(Fit(Tilt,-49.,49.)));
       const FVector middle=Head+lead*(horizon*.44);
       const int ax=FMath::FloorToInt32((middle.X-56.)/16.),ay=FMath::FloorToInt32((middle.Y-56.)/16.);
       for(int x=ax;x<=ax+7;++x)for(int y=ay;y<=ay+7;++y){
          const int px=FMath::FloorToInt32(x/40.),py=FMath::FloorToInt32(y/40.);
          const auto* patch=Trunks.Find(FIntPoint(px,py));
          if(!patch)continue;
          for(auto it=patch->CreateConstKeyIterator(x-px*40+40*(y-py*40));it;++it){
             const auto& tree=it.Value();
             const FVector d=FVector(tree.Foot)-Head;
             const double f=d|lead,l=d|side;
             if(f< -19.||f>horizon+16.||FMath::Abs(l)>43.)continue;
             const double z=tangent*f-d.Z;
             const double hit=Ramp((tree.Height+6.-z)/12.)*Ramp((z+7.)/11.);
             weight+=hit*Ramp((45.-FMath::Abs(l))/27.)*Ramp((f+19.)/19.)*Ramp((horizon+16.-f)/19.);
             // Slide gently past an imminent trunk before the overlap
             // solver has to make contact. Steering is never path-locked.
             const double leadTime=f/FMath::Max(7.,Speed);
             const double clear=tree.Radius+1.84;
             if(z< -.6||z>tree.Height*.67||leadTime<0.||leadTime>.64||FMath::Abs(l)>clear||f>=nearest)continue;
             nearest=f;
             pass=(l>0.?-1.:1.)*(clear-FMath::Abs(l))*Ramp((.64-leadTime)/.31)*Ramp(Speed/12.);
          }
       }
       const auto site=LongqiPaths::Sample(Head.X,Head.Y);
       const double corridor=site.Line>=2?Ramp((site.Width+28.-site.Distance)/39.)*
         Ramp((52.-level)/32.)*Ramp((31.+level)/28.)*Ramp((Head.Z-2.)/10.)*Ramp((2300.-Head.Z)/540.):0.;
       weight=FMath::Max(.76*corridor,Ramp((weight-.84)/5.6))*Ramp((81.-level)/32.);
    }
 }
 ForestBlend=E(ForestBlend,weight,weight>ForestBlend?4.3:1.85,dt);
 if(ForestBlend<.001)ForestBlend=0.;
 TreeSlip=E(TreeSlip,pass,pass==0.?9.:6.,dt);
}
void FCloudDragon::GlidePastTrees(FVector previous){
 const bool forestLake=Cape::LQ::Active()&&Head.Y>591.&&Head.Y<1935.&&FMath::Abs(Head.X)<1970.;
 if(Trunks.IsEmpty()||Head.Z>2820.||Head.Z<1.||(!forestLake&&Head.Z<Cape::LQ::Datum(Head)-1.))return;
 const FVector travel=Head-previous;
 const int steps=FMath::Clamp(FMath::CeilToInt(travel.Size()/1.6),1,24);
 for(int j=1;j<=steps;++j){
    FVector p=FMath::Lerp(previous,Head,double(j)/steps);
    const int ix=FMath::FloorToInt(p.X/640.),iy=FMath::FloorToInt(p.Y/640.);
    for(int a=ix-1;a<=ix+1;++a)for(int b=iy-1;b<=iy+1;++b){
       double x=p.X-640.*a,y=p.Y-640.*b;
       if(x< -15.||x>655.||y< -15.||y>655.)continue;
       const auto* patch=Trunks.Find(FIntPoint(a,b));if(!patch)continue;
       const int gx=FMath::FloorToInt(x/16.),gy=FMath::FloorToInt(y/16.);
       for(int m=FMath::Max(0,gx-1);m<=FMath::Min(39,gx+1);++m)
       for(int n=FMath::Max(0,gy-1);n<=FMath::Min(39,gy+1);++n)
       for(auto stem=patch->CreateConstKeyIterator(m+40*n);stem;++stem){
          const auto& wood=stem.Value();
          FVector away=p-FVector(wood.Foot);
          if(away.Z< -1.||away.Z>wood.Height*.68)continue;
          const double radius=wood.Radius*(1.-.65*away.Z/wood.Height)+1.02;
          const double gap=away.Size2D();
          if(gap>=radius)continue;
          FVector side=FRotator(0.,Yaw+90.,0.).Vector();
          if((away|side)<0.)side=-side;
          const FVector correction=side*FMath::Min(radius-gap+.09,1.5);
          Head+=correction;p+=correction;
       }
    }
 }
}
void FCloudDragon::Init(UFlightMeshComponent* component,UCameraComponent* camera){
 Mesh=component;Lens=camera;
 BodyScale=InHeadset?RiderSpan/Length:(Cape::LQ::Active()?56./Length:1.);
 TailInsert=InHeadset?RiderTail/BodyScale:(Cape::LQ::Active()?8./BodyScale:0.);
 StartInEyes=Cape::LQ::Active()&&FParse::Param(FCommandLine::Get(),TEXT("DragonEyes"));
 Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Mesh->SetCanEverAffectNavigation(false);
 Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_RiverSpirit.M_RiverSpirit")));
 Mesh->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_StreamSilk.M_StreamSilk")));
 Mesh->SetCastShadow(true);
 InitStorm();InitBlade();InitVoice();
 if(!InHeadset||FParse::Param(FCommandLine::Get(),TEXT("XRFullDragon"))||!UseStereoRig(Scales,Silk))Construct();
 Joints.SetNum(Links+1);
 Place({-315,12,134},13.5,2.2);
 Pose(true);
 Camera(0,true);
 UE_LOG(LogTemp,Display,TEXT("RIVER_SPIRIT v=%d silk=%d triangles=%d"),Scales.Bind.Num(),Silk.Bind.Num(),(Scales.Indices.Num()+Silk.Indices.Num())/3);
}
void FCloudDragon::Place(const FVector& point,double direction,double pitch){
 Silence();
 ClearSlip();
 ResetBlade();HideStorm();QuietStorm();Storm=FTempest{};
 Haven=EHaven::None;Doze=StretchRest=Recline=Wrap=HomeCam=RestTime=QuietTime=0.;
 PilotEyes=StartInEyes;EyePan=EyeLift=FlightLock=0.;
 SightSpeed=34.;
 for(auto& feeler:Feelers)feeler=FFeeler{};
 ForestBlend=TreeSlip=ClearanceGain=0.;
 Act=FPerformance{};
 Flow=FBodyFlow{};
 for(auto& foot:Feet)foot=FFootfall{};
 Carry=0.;EntryPitch=0.;Glide=0;Swipe=SwipeAge=Grace=ViewEase=0.;
 Head=point;
 PanoramaIntro=false;SkyLooking=false;SkyLook=0.;SightDive=false;
 SpacePath=FOrbitPath{};PitchRate=LeadPitch=ChainFlow=GravityTurn=0.;
 Mode=ETravel::Air;Foot=Swim=Sub=Bank=Gait=TurnRate=ClimbOut=0.;
 PitchKey=SeekingDepth=false;
 Head.Z=FMath::Max(Head.Z,Ground(Head.X,Head.Y)+5.5);
 Yaw=ViewYaw=direction;Tilt=ViewPitch=pitch;
 LookPitch=pitch;LookYaw=direction;
 WaterSight=pitch;WaterLook=PlanetFocus=SolarFocus=0.;SurfaceSteered=false;
 Lean=0;Moved=0;Phase=.68;Zoom=1.;Orbit=0;Elevation=0;
 Surge=0;Speed=Desired=34.;Frozen=false;
 Idle=ExitBlend=Gaze=Nod=Clock=Curl=CamBlend=Sway=LookAhead=Glance=Along=0.;
 Motion=LastDir=CoilSide=1.;FlankYaw=direction;
 VelocityZ=CoilTime=Tuck=Unfurl=0;ResetCamera=true;
 PendingDive=PendingCoil=false;
 TurningBack=Automatic=Steering=MouseSteered=false;
 SavedSpeed=34.;Prime();
}




void FCloudDragon::Prime(){
 Latest=0;Moved=0;
 const FVector dir=FRotator(Tilt,Yaw,0).Vector();
 for(int k=0;k<Capacity;k++)Ribbon[(Capacity-k)%Capacity]={Head-dir*(k*Step),Lean,Yaw,Flow.Rail,float(Surge)};
}
void FCloudDragon::Trace(const FVector& previous,double previousRoll){
 const FVector d=Head-previous;
 const double length=d.Size();
 if(length<1.e-7)return;
 if(length>=Step*Capacity){
    // At orbital speed even a single substep can span the entire line.
    // Reconstruct the travelled segment once, bounded by the ring size.
    Latest=0;Moved=0;
    for(int k=0;k<Capacity;++k){
       const double u=k*Step/length;
       Ribbon[(Capacity-k)%Capacity]={Head-d*u,FMath::Lerp(Lean,previousRoll,u),Yaw,Flow.Rail,float(Surge)};
    }
    Along+=length;
    return;
 }
 for(double u=Step-Moved;u<=length;u+=Step){
    Latest=(Latest+1)%Capacity;
    Ribbon[Latest]={previous+d*(u/length),FMath::Lerp(previousRoll,Lean,u/length),Yaw,Flow.Rail,float(Surge)};
 }
 Along+=length;
 Moved=FMath::Fmod(Moved+length,Step);
}
FCloudDragon::FSample FCloudDragon::Follow(double metres)const{
 if(metres<=0)return {Head,Lean,Yaw,Flow.Rail,float(Surge)};
 if(metres<Moved){
    const auto& last=Ribbon[Latest];double t=metres/Moved;
    return {FMath::Lerp(Head,last.P,t),FMath::Lerp(Lean,last.Roll,t),FMath::Lerp(Yaw,last.Heading,t),
            FMath::Lerp(Flow.Rail,last.Rail,float(t)),FMath::Lerp(float(Surge),last.Thrust,float(t))};
 }
 double u=Fit((metres-Moved)/Step,0.,Capacity-2.);
 int j=int(u),idx=(Latest+Capacity-j)%Capacity;
 const auto& a=Ribbon[idx];const auto& b=Ribbon[(idx+Capacity-1)%Capacity];
 return {FMath::Lerp(a.P,b.P,u-j),FMath::Lerp(a.Roll,b.Roll,u-j),FMath::Lerp(a.Heading,b.Heading,u-j),
         FMath::Lerp(a.Rail,b.Rail,float(u-j)),FMath::Lerp(a.Thrust,b.Thrust,float(u-j))};
}
void FCloudDragon::Gather(double sign,bool automatic){
 using M=ETravel;
 if(Mode!=M::Coil&&Roost(sign,automatic))return;
 if(Haven!=EHaven::None)LeaveRoost();
 if(Mode!=M::Air&&Mode!=M::Coil){
    Travel(M::Air);PendingCoil=true;NextSide=sign;return;
 }
 // Capture the tangent and curvature of every existing link. Neither
 // end of the body jumps, even when the pilot interrupts a partial fold.
 if(Mode!=M::Coil)SavedSpeed=Fit(Desired,25.,94.);
 Carry=0.;EntryPitch=0.;Glide=0;Swipe=SwipeAge=Grace=0.;
 Mode=M::Coil;CoilSide=sign;Automatic=automatic;
 LookPitch=0;LookYaw=HoldYaw=Yaw;HoldTilt=Tilt;
 TurningBack=Frozen=PitchKey=PendingDive=PendingCoil=false;
 Idle=ClimbOut=CoilTime=0;StartSpeed=Speed;Desired=0;
 Entry=Head;
 Rest=Entry+FRotator(0,Yaw,0).Vector()*FMath::Min(19.,Speed*.39);
 Rest.Z+=5.4*(1.-Bank);
 double ground=Ground(Rest.X,Rest.Y);
 for(int k=0;k<16;k++){
   auto p=Rest+FRotator(0,Yaw+22.5*k,0).Vector()*8.;
   ground=FMath::Max(ground,double(Ground(p.X,p.Y)));
 }
 Rest.Z=FMath::Max(Rest.Z,ground+20.);
 StartYaw[0]=Yaw;StartTilt[0]=Tilt;StartRoll[0]=BaseRoll=Lean;
 NestYaw[0]=Yaw;NestTilt[0]=8.4;
 for(int k=1;k<Capacity;k++){
    double s=(k-.5)*Step;
    auto link=Follow(s+.5*Step);
    auto dir=(Follow(s-.5*Step).P-link.P).Rotation();
    StartYaw[k]=StartYaw[k-1]+FMath::UnwindDegrees(dir.Yaw-StartYaw[k-1]);
    StartTilt[k]=dir.Pitch;StartRoll[k]=link.Roll;StartThrust[k]=link.Thrust;
    s*=56./BodyMetres();
    // Raised, S-shaped neck, a broad upper loop, a smaller lower one,
    // then the tuft fans away from the last coil. Angle is unwrapped.
    double a=(s-3.5)*11.48+1.45*FMath::Max(0.,s-36.)-6.5*FMath::Max(0.,s-48.);
    double bend=-24.*FMath::Sin(PI*Fit(s/7.1,0.,1.))+a*Ramp((s-2.6)/6.9)+6.*FMath::Sin((s-9.)*.196)*Ramp((s-5.)/4.);
    NestYaw[k]=Yaw-sign*bend;
    NestTilt[k]=5.+58.*FMath::Exp(-FMath::Square((s-5.9)/3.5))+9.*FMath::Cos(s*.22+.8)*Ramp((s-6.)/5.)
               +3.7*Ramp((s-8.)/4.)+4.8*Ramp((s-30.)/5.)-34.*Ramp((s-49.)/6.);
 }
}
void FCloudDragon::Fold(double dt){
 if(Haven!=EHaven::None){Attend(dt);return;}
 CoilTime+=dt;
 double age=CoilTime;
 double stop=Fit(age/.87,0.,1.);
 Head=FMath::Lerp(Entry,Rest,1.-FMath::Square(1.-stop));
 Head.Z=FMath::Lerp(Entry.Z,Rest.Z,Ramp(age/1.86));
 Speed=StartSpeed*FMath::Square(1.-stop);
 TurnRate=0;Yaw=HoldYaw;
 Tilt=FMath::Lerp(HoldTilt,8.4,Ramp(age/.93));
 Lean=BaseRoll*(1.-Ramp(age/.79));
 Bank=FMath::Lerp(Bank,1.,1.-FMath::Exp(-dt*2.82));
 CamBlend=FMath::Min(1.,CamBlend+dt/2.28);
 Motion=E(Motion,0.,4.3,dt);Swim=E(Swim,0.,4.4,dt);Foot=E(Foot,0.,4.4,dt);
 Sub=E(Sub,0.,4.,dt);Surge=E(Surge,0.,5.,dt);Curl=E(Curl,0.,5.,dt);
 constexpr double duration=3.78;
 ExitBlend=0.;Unfurl=0.;Tuck=Ramp(age/duration);
 Gaze=E(Gaze,8.*FMath::Sin(.93*Clock)+3.*FMath::Sin(1.86*Clock)+5.*CoilSide,3.7,dt);
 Nod=E(Nod,2.9*FMath::Cos(Clock*1.39)-5.,4.,dt);
 Phase+=.78*dt;
 Latest=0;Moved=0;Ribbon[0]={Head,Lean,Yaw,FVector3f::ZeroVector,float(Surge)};
 // Gather from the tail forward. Integrate local curvature instead of
 // interpolating positions through the centre of the coil.
 // Smooth each bend locally. A second ease on the moving front would
 // accelerate the fan twice halfway through the fold. Keep the boost
 // already in the aft links until their stroke has had time to settle.
 constexpr double feather=15.;
 const double line=BodyMetres()-(BodyMetres()+feather)*Fit(age/duration,0.,1.);
 const float decay=float(1.-Ramp(age/.87));
 double yaw=Yaw;
 FVector p=Head;
 for(int k=1;k<Capacity;k++){
   double s=(k-.5)*Step;
   double w=Ramp((s-line)/feather);
   yaw+=FMath::Lerp(StartYaw[k]-StartYaw[k-1],NestYaw[k]-NestYaw[k-1],w);
   double lift=FMath::Max(w,Ramp((age-.09-s*.013)/1.36));
   double pitch=FMath::Lerp(StartTilt[k],NestTilt[k],lift);
   p-=FRotator(pitch,yaw,0.).Vector()*Step;
   double roll=FMath::Lerp(StartRoll[k],CoilSide*6.2*FMath::Sin(s*.3)*Ramp(s/7.),lift);
   Ribbon[Capacity-k]={p,roll,yaw,FVector3f::ZeroVector,StartThrust[k]*decay};
 }
}
void FCloudDragon::Release(){
 if(Mode!=ETravel::Coil)return;
 if(Haven!=EHaven::None){LeaveRoost();return;}
 // The resting curve is already in the trajectory buffer. Flight adds
 // a new leading segment, drawing the neck and then the coils out of it.
 Act.LaunchT=0.;Mode=ETravel::Air;Desired=SavedSpeed;LookYaw=Yaw;LookPitch=0.;
 Idle=0;ExitBlend=1.;Automatic=false;Frozen=false;Unfurl=SkinSpan()+2.;
}
void FCloudDragon::BendBack(double side){
 if(Mode==ETravel::Coil)Release();
 if(Mode!=ETravel::Air&&Mode!=ETravel::Swim&&Mode!=ETravel::Dive)return;
 ReturnYaw=Yaw+side*180.;ReturnTotal=180.;LastDir=side;
 Flow.ReturnSide=side;Flow.Return=Flow.Sweep=0.;
 ReturnSpeed=FMath::Max(Desired,Mode==ETravel::Air?27.:7.);
 TurningBack=true;Idle=0;Frozen=false;LookPitch=0;LookYaw=Yaw;
}

void FCloudDragon::Travel(ETravel to){
 using M=ETravel;
 if(to!=M::Air&&to!=M::Coil&&(Storm.Held||Storm.Driving()))StopStorm();
 if(to==M::Coil){Gather(CoilSide,false);return;}
 if(Mode==M::Coil){Release();if(to==Mode)return;}
 bool wet=Mode==M::Swim||Mode==M::Dive;
 // Preserve the slow inspection range. Above it, transfer the throttle,
 // not the speed, so a dive sheds speed and a clean breach regains it.
 if(wet&&to!=Mode&&(to==M::Dive||to==M::Swim)&&Desired>20.)
    Desired=20.+(Desired-20.)*(to==M::Swim?(SurfaceCruise-20.)/(DiveCruise-20.):(DiveCruise-20.)/(SurfaceCruise-20.));
 if(wet&&to==M::Air&&!Act.FromWater){CrossSurface(1);return;}
 Carry=0.;EntryPitch=0.;Glide=0;Swipe=SwipeAge=Grace=0.;
 if(Mode==M::Air)VelocityZ=Speed*FMath::Sin(FMath::DegreesToRadians(Tilt));
 TurningBack=Automatic=PendingDive=PendingCoil=false;Idle=0;
 PitchRate=LeadPitch=ChainFlow=0.;
 // A water mode changes buoyancy and drag, never the heading the
 // player is still turning towards. Keep horizontal and vertical intent.
 const bool waterChange=wet||Mode==M::Approach||to==M::Approach||to==M::Dive||to==M::Swim;
 if(!waterChange){LookPitch=0.;LookYaw=Yaw;PitchKey=false;}
 Mode=to;Frozen=false;SeekingDepth=false;ClimbOut=0;SurfaceSteered=false;
 switch(to){
    case M::Air: Act.LaunchT=0.;Desired=FMath::Max(34.,Desired);ClimbOut=1.24;break;
    case M::Coil: break;
    case M::Approach: Desired=Fit(Desired,17.,29.);break;
    case M::Walk: Desired=3.65;break;
    case M::Swim: case M::Dive:
       Desired=wet?Desired:to==M::Dive?32.:46.;SeekingDepth=to==M::Dive;DiveDepth=11.;break;
 }
}
void FCloudDragon::WaterRequest(bool deep){
 using M=ETravel;
 if(Mode==M::Air||Mode==M::Approach||Mode==M::Coil){
    Travel(M::Approach);PendingDive=deep;
 }else if(Mode==M::Walk){
    PendingDive=deep;
 }else Travel(deep?M::Dive:M::Swim);
}
// Keep low speed approaches deliberate. At cruise the original 32 degree
// dive still works, while a fast pass can enter on a shallower line.
double FCloudDragon::DiveThreshold()const{
 return 32.+9.*(1.-Ramp((Speed-16.)/61.))-3.*Ramp((Speed-77.)/103.);
}
bool FCloudDragon::ClearDescent(double pitch,double* depthGoal)const{
 if(pitch> -5.)return false;
 const double datum=Cape::LQ::Datum(Head);
 const double theta=FMath::DegreesToRadians(-pitch);
 const double drop=FMath::Sin(theta);
 const double toWater=FMath::Max(0.,Head.Z-datum-.4)/FMath::Tan(theta);
 // A steeper or faster hit has more downward momentum. Reserve room for
 // the curved pullout, checking both sides of the head and the runout.
 double depth=Fit(6.6+.22*Speed*drop,8.,84.);
 const double run=FMath::Max(24.,(depth+.4)/(.60*FMath::Tan(theta))+12.);
 const int steps=FMath::CeilToInt((toWater+run)/4.);
 const FVector forward=FRotator(0.,Yaw,0.).Vector();
 const FVector across=FVector::UpVector^forward;
 for(int k=0;k<=steps;k++){
    const double along=(toWater+run)*k/steps;
    if(along>toWater+FMath::Max(24.,(depth+.4)/(.6*FMath::Tan(theta))+12.))break;
    const double clearance=FMath::Max(0.,Head.Z-datum-along*FMath::Tan(theta));
    for(int side:{0,1,-1}){
       const FVector p=Head+forward*along+across*(side*4.2);
       const double sheet=Cape::LQ::Datum(p);
       if(FMath::Abs(sheet-datum)>.35+.45*along+.40*FMath::Abs(side)*4.2)return false;
       const double water=sheet-Cape::Height(p.X,p.Y);
       if(water<(along>=toWater-6.?8.:5.)||Ground(p.X,p.Y)-sheet>FMath::Max(.07,clearance+datum-sheet-6.))return false;
       if(along>=toWater-6.)depth=FMath::Min(depth,water-3.35);
    }
 }
 if(depthGoal)*depthGoal=depth;
 return true;
}
bool FCloudDragon::StartPlunge(){
 double goal=0.;
 if(Speed<10.||Tilt> -DiveThreshold()+.05||!ClearDescent(Tilt,&goal))return false;
 CrossSurface(-1);
 EntryPitch=Tilt;
 EntrySpeed=Speed;
 DiveDepth=goal;
 // The sine of the pitch stays constant for 20% of the arc, then falls
 // to zero with a cubic ease. Its integral over the entire arc is 0.60.
 EntryPath=(goal+.4)/(.60*FMath::Sin(FMath::DegreesToRadians(-Tilt)));
 EntryRun=0.;
 return true;
}
// Change only the leading tangent. Trace() retains all previously travelled
// positions, so a reversal still has to travel through the entire body.
void FCloudDragon::CrossSurface(int direction){
 StopStorm();
 Carry=0.;EntryPitch=0.;Glide=direction;
 Swipe=SwipeAge=Idle=ClimbOut=0.;Grace=.32;
 PendingDive=PendingCoil=SeekingDepth=TurningBack=Automatic=Frozen=false;
 SurfaceSteered=false;DiveDepth=10.5;
 const double glideDemand=FMath::Max(Desired,FMath::Min(Speed,CruiseLimit));
 Desired=direction>0?15.:glideDemand>20.?Fit(glideDemand*.79,32.,DiveCruise):11.;
}
void FCloudDragon::Aim(double dx,double dy,double dt){
 using M=ETravel;
 SwipeAge+=dt;Grace=FMath::Max(0.,Grace-dt);
 if(SwipeAge>.40)Swipe=0.;
 if(FMath::Abs(dx)+FMath::Abs(dy)<(TurningBack?3.0:.4))return;
 MouseSteered=true;
 if(Mode==M::Coil)Release();
 TurningBack=false;
 LookYaw=Yaw+Fit(LookYaw+dx*.112*SteerGain-Yaw,-154.,154.);
 if(TailInsert>0.&&Flow.Window>0.&&dy<0.&&Mode==M::Air)
    Flow.MouseDip=FMath::Min(600.,Flow.MouseDip-dy*SteerGain);
 if(PitchKey||FMath::Abs(dy)<.1)return;
 const bool wet=Mode==M::Swim||Mode==M::Dive;
 // Always integrate pitch, including the swipe that crosses the
 // threshold and subsequent mouse corrections during a breach.
 if(Mode!=M::Walk){
    const double space=Ramp((Head.Z-14000.)/16500.);
    LookPitch=Fit(LookPitch+dy*(.081+.054*space)*SteerGain,-63.-27.*space,64.+26.*space);
    if(Glide)SurfaceSteered=true;
    SeekingDepth=false;
 }
 const bool down=dy<0.;
 const bool dive=down&&Glide>=0&&Head.Z-Cape::LQ::Datum(Head)<15.&&(Mode==M::Air||Mode==M::Approach||Mode==M::Swim||Glide>0)
                 &&Cape::Height(Head.X,Head.Y)-Cape::LQ::Datum(Head)<-4.8;
 const bool emerge=!down&&Glide<=0&&(wet||Glide<0);
 if(dive||emerge){
    if(Swipe*dy<=0.)Swipe=SwipeAge=0.;
    Swipe+=dy;
    if(FMath::Abs(Swipe)>=116.){
       CancelSequence();
       if(down&&Mode==M::Air&&!Glide&&StartPlunge())return;
       CrossSurface(down?-1:1);
       return;
    }
 }else if(Swipe*dy<0.)Swipe=SwipeAge=0.;
}
void FCloudDragon::Bookmark(int where){
 switch(where){
    case 1:Place({-111,-23,5},3);Travel(ETravel::Walk);Foot=1.;Head.Z=Cape::Height(Head.X,Head.Y)+3.59;Cut(2);break;
    case 2:Place({69,23,7},4);Travel(ETravel::Swim);Swim=1.;Head.Z=1.12;Cut(0);break;
    case 3:Place({243,21,6},1);Travel(ETravel::Dive);Swim=Sub=1.;Head.Z=-11.;Cut(0);break;
    case 4:Place({103,60,210},19);Gather(1.,false);Cut(0);break;
    case 5:{
       auto m=Cape::WorldBench(0);Place({m.X-9.,m.Y-6.,0.},8.);
       Travel(ETravel::Walk);Head.Z=Cape::Height(Head.X,Head.Y)+3.39;
       Desired=Speed=2.7;Foot=1.;Cut(0);break;
    }
    case 6:{
       auto p=Cape::Pillars[0];Place(p+FVector(-26.,-5.,0.),6.);
       Travel(ETravel::Walk);Head.Z=Cape::Height(Head.X,Head.Y)+3.4;
       Desired=Speed=2.65;Foot=1.;Cut(0);break;
    }
    case 7:Place({-6624.,-9252.,666.},147.,-8.);Cut(1);break;
    case 8:Place({-22522.,12422.,1910.},143.,-5.);Cut(1);break;
    case 9:Place({-3875.,1509.,347.},155.,-4.);Cut(0);break;
    case 14:case 15:case 16:case 17:{
       constexpr int targets[]={3,4,6,7};
       const auto q=Cape::WorldIsle(targets[where-14]);
       FVector target(q.X,q.Y,q.H*.47);
       FVector pos=target+FRotator(0.,q.Angle+90.,0).Vector()*(q.L*1.64)+FVector(0,0,242.);
       auto direction=(target-pos).Rotation();
       Place(pos,direction.Yaw,direction.Pitch);Cut(1);break;
    }
    case 18:case 19:{
       const bool bed=where==19;
       Place(bed?FVector(44100.,-17680.,7.):FVector(-20600.,-8150.,7.),bed?-5.:-4.);
       Travel(ETravel::Dive);Swim=Sub=1.;DiveDepth=bed?116.:35.;Head.Z=-DiveDepth;Cut(0);break;
    }
    case 11:Place({-670.,-1070.,12.},0.);Cut(0);break;
    case 12:Place({-640.,-1120.,Cape::CloudGate},0.);Cut(0);break;
    case 13:Place({-2630.,-1150.,Cape::CloudLookout},23.,-27.);Cut(1);break;
    case 10:Place({38820.,-6156.,1462.},9.,-5.);Cut(1);break;
 }
 Speed=Desired;Prime();
}
void FCloudDragon::Integrate(const FControls& c,double dt){
 const FVector start=Head;
 if(InHeadset&&!Glide&&Grace<=0.&&!Storm.Busy()&&!Arc.Flying){
    if(Mode==ETravel::Swim&&c.Pitch<-.53)WaterRequest(true);
    if((Mode==ETravel::Swim||Mode==ETravel::Dive)&&c.Pitch>.43&&Head.Z>Cape::LQ::Datum(Head)-3.7)Travel(ETravel::Air);
    if(Mode==ETravel::Walk&&c.Pitch>.33)Travel(ETravel::Air);
 }
 // Seed a new two-horn lock once before the physics substeps. Brief
 // tracking interruptions never set GripStart31. Keep existing momentum.
 if(Portable&&InHeadset&&c.Grip27&&c.GripStart31&&c.GripPace31>0&&
    !c.Slow&&c.Throttle>=-.045&&!Glide&&!Storm.Busy()&&!Arc.Flying&&
    (Mode==ETravel::Air||Mode==ETravel::Swim||Mode==ETravel::Dive)){
    const bool fast=c.GripPace31>=2;
    const double limit31=ComfortLimit>0.?ComfortLimit:CruiseLimit;
    const double start31=(fast?9.:4.5)*(Mode==ETravel::Dive?.52:1.);
    Speed=FMath::Max(Speed,FMath::Min(start31,limit31));
    Desired=FMath::Max(Desired,FMath::Min(fast?31.:17.,limit31));
 }
 ReadGaps(dt);
 // Keep integration and path samples stable during long frames and boosts.
 // Trace() fills the 22 cm samples inside each step. At dash speed
 // spend additional work on the forward slope tests instead of redoing
 // the whole flight simulation for each two samples.
 double hz=(Speed+6.)*2.54;
 hz=FMath::Clamp(hz,Storm.Driving()?152.:76.,316.);
 int n=FMath::Max(1,FMath::CeilToInt(dt*FMath::Max(76.,hz)));
 for(int i=0;i<n;i++){
    Advance(c,dt/n);
    UpdateFeelers(dt/n);
 }
 // Sample before orbital rebasing. This includes altitude thrust and water
 // drag, while head animation, zoom and the camera never enter the reading.
 if(dt>1.e-6)SightSpeed=E(SightSpeed,(Head-start).Size()/dt,14.,dt);
}

double FCloudDragon::NoseLift()const{
 // Long, compressed scale so low speeds are easy to read while orbital
 // velocities cannot raise the snout through the centre of the frame.
 return -.358+.470*FMath::Min(.846,SightSpeed/(SightSpeed+174.));
}

void FCloudDragon::UpdateFeelers(double dt){
 // A roll during a dash, a free look or a head gesture applies no yaw load.
 // Each lip carries a spring with a slower, trailing distal section.
 const bool steering=Mode!=ETravel::Coil&&!Arc.Flying&&!Storm.Held;
 for(int i=0;i<2;i++){
    auto& w=Feelers[i];
    const double yaw=steering?FMath::Max(0.,(i?1.:-1.)*TurnRate):0.;
    // Small yaw corrections should barely load the whiskers. Integrate
    // a critically damped spring exactly, even at a variable frame rate.
    const double load=Fit((yaw-5.)/74.,0.,1.);
    const double target=.94*(.21*load+.79*load*load);
    const double omega=target>w.Bend?11.8:16.4;
    const double damp=FMath::Exp(-omega*dt);
    const double error=w.Bend-target;
    const double slope=w.Rate+omega*error;
    w.Bend=Fit(target+(error+dt*slope)*damp,0.,1.);
    w.Rate=(w.Rate-omega*slope*dt)*damp;
    w.Trail=E(w.Trail,w.Bend,7.3,dt);
    w.Lift=w.Bend;
 }
}

// One airspeed in m/s for every direction. The softened height has zero
// slope at the island, then approaches distance above the reference sea.
// Control authority always vanishes at a stop, including at the ceiling.
double FCloudDragon::AirSpeed(double height,double speed){
 const double h=FMath::Max(0.,height-1450.);
 const double distance=h*(h/(h+6400.));
 const double drive=FMath::Min(1.23,2.*speed/(MaxRun+speed));
 return speed+drive*86000.*FMath::Loge(1.+distance/1300000.);
}
void FCloudDragon::Advance(const FControls& c,double dt){
 using M=ETravel;
 FVector previous=Head;
 const double previousRoll=Lean;
 Clock+=dt;
 if(Arc.Fired)Arc.Age+=dt;
 if(TailInsert>0.&&Crest(c,dt))return;
 if(Arc.Flying){FlySlice(dt);return;}
 if(Arc.Bank>0.)Arc.Bank=FMath::Max(0.,Arc.Bank-dt*2.45);
 if(Arc.Cam>0.)Arc.Cam=FMath::Max(0.,Arc.Cam-dt*1.28);
 if(Storm.Held){Gestures({},dt);ChargeStorm(c,dt);return;}
 TrailStorm(dt);
 Gestures(c,dt);
 bool pilot=(InHeadset&&Portable&&c.Grip27&&!c.Slow)||(InHeadset&&Speed>3.&&!c.Slow)||FMath::Abs(c.Steer)+FMath::Abs(c.Pitch)+FMath::Abs(c.Throttle)>.02||c.Boost||MouseSteered||(Mode==M::Air&&Head.Z>30000.&&!c.Slow)
      ||(Mode==M::Air&&!c.Slow&&FMath::Abs(LookPitch)>=34.&&Speed>5.);
 if(Mode==M::Coil&&pilot)Release();
 if(Haven==EHaven::None){
    HomeCam=FMath::Max(0.,HomeCam-dt*.66);
    Recline=FMath::Max(0.,Recline-dt*.89);
    Wrap=FMath::Max(0.,Wrap-dt*.49);
 }
 if(!pilot&&!Storm.Busy()&&!Glide&&!TurningBack&&Act.Gate<=0.&&(Mode==M::Walk||Mode==M::Air)){
    QuietTime+=dt;
    if(QuietTime>=(c.Slow?1.15:Mode==M::Walk?3.1:2.68)){
       if(!Roost(LastDir,true))QuietTime-=.47;
    }
 }else QuietTime=0.;
 if(TurningBack&&(c.Slow||FMath::Abs(c.Pitch)>.1||MouseSteered))TurningBack=false;
 if(PendingCoil&&Mode==M::Air&&Head.Z-Ground(Head.X,Head.Y)>18.&&ClimbOut<.65){
    if(!pilot)Gather(NextSide,false);
    PendingCoil=false;
 }
 if(!pilot&&!Storm.Busy()&&!TurningBack&&Act.Gate<=0.&&Mode==M::Air&&Head.Z-Ground(Head.X,Head.Y)>92.&&ClimbOut<=0.){
    Idle+=dt;
    if(Idle>(c.Slow?1.55:4.6))Gather(LastDir,true);
 }else Idle=0.;
 if(Mode==M::Coil){Fold(dt);Express(c,dt);return;}
 // Use the actual flight path, not a mouse delta or camera orbit. Catch
 // the dive before the forward ground scan begins to level out over water.
 double datum=Cape::LQ::Datum(Head);
 // A swimmer running out of the headrace pitches out over the brink.
 // Leave the trace intact so the tail is still moving through the rapids.
 if((Mode==M::Dive||Mode==M::Swim)&&Cape::LQ::Active()&&!Glide&&
    Cape::LQ::Reach::Inside(Head.X,Head.Y)&&FMath::Cos(FMath::DegreesToRadians(Yaw))>.36){
    using namespace Cape::LQ::Reach;
    const double x=Local(Head.X,Head.Y);
    const int k=Tier(x);
    if(k<5&&Sills[k].lip-x<FMath::Clamp(34.+Speed*1.46+FMath::Max(0.,datum-Head.Z),36.,79.)){
       CrossSurface(1);Desired=FMath::Max(Desired,18.);
    }
 }
 const double diveAngle=DiveThreshold();
 const bool downIntent=c.Pitch<-.61||(!PitchKey&&c.Pitch<=0.&&LookPitch<=-diveAngle+.05);
 if(Mode==M::Air&&!Glide&&!TurningBack&&ClimbOut<=0.&&downIntent&&Tilt<=-diveAngle+.05
    &&!c.Slow&&Speed>=10.&&Head.Z-datum<=6.2+.145*Speed*FMath::Sin(FMath::DegreesToRadians(-Tilt)))StartPlunge();
 const bool walk=Mode==M::Walk,swimming=Mode==M::Swim,diving=Mode==M::Dive;
 const bool landing=Mode==M::Approach,wet=diving||swimming;
 Foot=E(Foot,walk?1.:0.,4.5,dt);
 Swim=E(Swim,wet?1.:0.,4.2,dt);
 Sub=E(Sub,Ramp((1.+datum-Head.Z)/6.),4.25,dt);
 Bank=E(Bank,0.,2.85,dt);
 Tuck=E(Tuck,0.,2.46,dt);
 ExitBlend=E(ExitBlend,0.,2.8,dt);
 double phaseTurn=TurningBack?Fit(1.-FMath::Abs(ReturnYaw-Yaw)/ReturnTotal,0.,1.):0.;
 Curl=E(Curl,TurningBack?FMath::Sin(PI*phaseTurn):0.,6.7,dt);
 CamBlend=Fit(CamBlend-dt*.54,0.,1.);
 Motion=E(Motion,Ramp(Speed/(walk?3.:wet?6.:14.)),3.4,dt);
 ClimbOut=FMath::Max(0.,ClimbOut-dt);
 const double pump27=InHeadset&&Portable&&c.Grip27&&!c.Slow&&c.Throttle>=-.15?
    c.Weave27*(Ride.Quiet?.223:.427):0.;
 Surge=E(Surge,landing?0.:c.Boost?1.:pump27,5.6,dt);
 const double low=Mode==M::Air&&!Glide&&!TurningBack&&!Storm.Busy()?ForestBlend*(1.-Surge):0.;
 // Give taps of W more precision at treetop height. A sustained press
 // can still reach full cruise, with immediate braking and unrestricted boost.
 // The spine is still submerged on the way back up. Award the skim
 // bonus only as the head reaches its waterline, never on a mode toggle.
 const double skim=swimming?Ramp((Head.Z-datum+1.62)/2.37):0.;
 const double wetCruise=FMath::Lerp(DiveCruise,SurfaceCruise,skim);
 const double wetTop=FMath::Lerp(DiveRun,SurfaceRun,skim);
 const bool lunar33=Portable&&JadeField::Lunar();
 const bool sprint33=lunar33&&Mode==M::Air&&!Glide;
 const double cruise=wet?wetCruise:sprint33?235.:CruiseLimit;
 const double accel=walk?5.:sprint33?(c.Throttle>0.?93.:159.):wet?(c.Throttle>0.?42.+19.*skim:91.):52.-low*(c.Throttle>0.?27.:0.);
 Desired=Fit(Desired+c.Throttle*dt*accel,0.,walk?5.6:cruise);
 // Neutral hands recover from rest via the integrated airspeed setpoint.
 // A deliberate pull or the player's comfort limit always takes priority.
 const int gripPace=Portable&&InHeadset&&c.Grip27&&!c.Slow?FMath::Min(2,int(c.GripPace31)):0;
 if(Portable&&InHeadset&&c.Grip27&&!c.Slow&&!Glide&&!landing&&c.Throttle>=-.045){
    const double diveTarget=40.+gripPace*12.;
    const double surfaceTarget=56.+gripPace*13.;
    double pace=walk?4.5:wet?FMath::Lerp(diveTarget,surfaceTarget,skim):43.+gripPace*17.;
    if(ComfortLimit>0.)pace=FMath::Min(pace,ComfortLimit);
    if(Desired<pace){
       const double gain=(1.-Ramp((-.005-c.Throttle)/.04))*(walk?1.:.64+.23*gripPace);
       Desired=E(Desired,pace,gain,dt);
    }
 }
 // Work on thrust, preserving the throttle position on ascent. The top
 // layer is fast and the deep water asymptote retains steering authority.
 const double depth=FMath::Max(0.,datum-Head.Z);
 const double drag=.6*(1.-1./(1.+depth*(depth+36.)/(115.*115.)));
 // Throttle is retained through the waterline. Submerged drag is a
 // function of depth, so a resurfacing rider smoothly regains skim speed.
 const double waterPace22=Ride.Enabled?FMath::Lerp(.674-.184*Ramp(depth/155.),1.,skim):1.;
 const auto underLoad=[drag,waterPace22](double v){
    return waterPace22*v*(1.-drag*(.18+.82*Ramp(v/32.)));
 };
 double request=c.Slow?0.:Desired+Surge*(walk?2.7:wet?wetTop-cruise+(cruise-Desired)*(.16+.14*skim):MaxRun-CruiseLimit);
 if(sprint33&&!c.Slow)request=FMath::Lerp(Desired,680.,Surge);
 if(wet)request=underLoad(request);
 // Lean into open water, but give the player time to read the end of
 // a bend. Sample the current course only. Never steer on the player's behalf.
 if(wet&&!Glide&&request>36.&&Cape::LQ::Active()){
    const FVector course=FRotator(0.,Yaw,0.).Vector();
    const double horizon=FMath::Max(Speed,request)*.93;
    for(int stepIndex=1;stepIndex<=7;stepIndex++){
       const double distance=horizon*(double(stepIndex)/7.);
       const FVector p=Head+course*distance;
       const double bedAhead=Cape::LQ::LocalBed(p),level=Cape::LQ::Datum(p);
       if(bedAhead>level-3.85||FMath::Abs(level-datum)>12.+distance*.18){
          request=FMath::Min(request,24.+.79*distance);break;
       }
       if(diving&&bedAhead>Head.Z-5.2&&LookPitch<9.){
          request=FMath::Min(request,31.+distance*.96);break;
       }
    }
 }
 if(Mode==M::Air&&!Glide&&!lunar33){
    // The altitude law below the cloud deck uses the local bed or water.
    // Ignore individual crowns. An upwind sample starts braking before
    // reaching a ridge; never turn the local ground into a pitch command.
    double exposure=0.;
    if(Head.Z>115.&&Head.Z<36000.){
       const FVector guide=FRotator(0.,Yaw,0.).Vector();
       const double floor=Ground(Head.X,Head.Y,false);
       const FVector ahead=Head+guide*Fit(Speed*.85,74.,265.);
       const double upper=Ground(ahead.X,ahead.Y,false);
       const double clear=FMath::Max(0.,Head.Z-floor-.53*FMath::Max(0.,upper-floor)-115.);
       // Keep the near-ground slope, then let orbital thrust take over
       // progressively. The fadeout must not outrun the gain from AirSpeed.
       exposure=(clear*clear)/(clear*clear+890.*890.)*(1.-Ramp((Head.Z-10500.)/25500.));
    }
    ClearanceGain=E(ClearanceGain,exposure,exposure>ClearanceGain?1.68:2.9,dt);
    if(!c.Slow){
       request=FMath::Min(MaxRun,request+Act.Thrust*12.);
       // Keep gentle exploration and braking available at every height.
       request+=(154.+92.*ClearanceGain)*ClearanceGain*Ramp((request-32.)/(MaxRun-32.));
    }
 }else ClearanceGain=E(ClearanceGain,0.,3.5,dt);
 if(TurningBack)request=FMath::Lerp(ReturnSpeed,wet?10.8:24.,.73+.27*Curl);
 bool keyTurn=FMath::Abs(c.Steer)>.02;
 if(!c.Slow&&!TurningBack&&(keyTurn||FMath::Abs(LookYaw-Yaw)>2.))request=FMath::Max(request,walk?2.75:wet?6.:15.);
 // Tighten a deliberate, sustained turn by trading speed for radius.
 // Use the actual change of heading (including pitch). Do not reduce
 // speed on a steady climb or change the throttle setting or boosts.
 if(Mode==M::Air&&!Glide&&!c.Slow&&!c.Boost&&!Storm.Busy()&&!Arc.Flying&&
    ClimbOut<=0.&&!SpacePath.Remote&&!SpacePath.Returning&&Head.Z<7000.){
    const double yawRate=TurnRate*FMath::Cos(FMath::DegreesToRadians(Tilt));
    const double load=FMath::Sqrt(yawRate*yawRate+.24*PitchRate*PitchRate);
    const double tight=Ramp((load-47.)/24.)*(1.-Ramp((request-43.)/34.))
                       *(1.-Ramp((Head.Z-3800.)/3200.))*(1.-Surge);
    request=FMath::Lerp(request,FMath::Min(request,TurningBack?18.6:19.2),tight);
 }
 if(Storm.Driving()&&!c.Slow){
    const double top=Storm.Top();
    const double base=FMath::Lerp(Storm.FlightSpeed,request,Ramp((Storm.Time-.28)/.72));
    Speed=FMath::Lerp(base,FMath::Max(top,base),Storm.Burst);
 }else if(Glide){
    if(EntryPitch<0.){
       // A head in air is not yet displacing water. Drag acts only on
       // distance travelled below the surface, not on height above it.
       const double u=Fit(EntryRun/EntryPath,0.,1.);
       if(c.Slow){
          Speed=E(Speed,0.,7.9,dt);
          EntrySpeed=Speed;
          if(Head.Z<=datum+.4){Glide=0;EntryPitch=0.;SeekingDepth=false;Desired=0.;}
          else if(Speed<10.){Glide=0;EntryPitch=0.;}
       }else{
          const double settle=FMath::Min(EntrySpeed,underLoad(Fit(Desired,10.,DiveCruise)+Surge*(DiveRun-DiveCruise)));
          Speed=FMath::Lerp(settle,EntrySpeed,FMath::Pow(1.-u,1.82));
       }
    }else{
       request=c.Slow?0.:Glide<0?underLoad(FMath::Max(11.,FMath::Min(Desired,DiveCruise)+Surge*(DiveRun-DiveCruise))):FMath::Max(15.,FMath::Min(CruiseLimit,Speed*.89));
       if(Storm.Cancelled&&Storm.Time<2.4&&Speed>38.)Speed=E(Speed,request,8.,dt);
       else Speed+=Fit((request-Speed)*2.3,-FMath::Max(14.,Speed*1.25),7.8)*dt;
    }
 }else if(Carry>0.){
    // Ease cruise speed back in while the tail is still rising.
    Carry=FMath::Max(0.,Carry-dt);
    const double recovery=Ramp(1.-Carry/2.08);
    if(c.Slow||c.Boost||FMath::Abs(c.Throttle)>.1)Carry=0.;
    Speed=E(Speed,Carry>0.?FMath::Lerp(15.,request,recovery):request,4.1,dt);
 }else {
    if(Ride.Enabled&&!walk&&!Storm.Busy()&&Head.Z<5000.){
       if(wet){
          request=FMath::Min(request,FMath::Lerp(31.+5.5*gripPace+16.*Surge,96.+47.*Surge,skim));
       }else{
          const double agl=Head.Z-FMath::Max(datum,Ground(Head.X,Head.Y,false));
          const double openAir=Ramp((agl-4.)/151.);
          Ride.AirScale22=E(Ride.AirScale22,.754+.246*openAir,3.2,dt);
          request=FMath::Lerp(FMath::Min(request*Ride.AirScale22,48.+27.*Surge),request,openAir);
       }
    }
    if(InHeadset&&ComfortLimit>0.&&!Storm.Driving()&&Head.Z<5000.){
       const double cap=ComfortLimit*(1.+.68*Surge);
       // Retain low-altitude speed limits among trees and at the surface.
       // Release only the VR cap with clearance, never the flight model.
       const double gap=Head.Z-Ground(Head.X,Head.Y,false);
       const double open=Portable&&!wet&&!walk?FMath::Max(Ramp((gap-43.)/488.),Ramp((Head.Z-4000.)/985.)):0.;
       request=FMath::Lerp(FMath::Min(request,cap),request,open);
       Desired=FMath::Min(Desired,FMath::Lerp(ComfortLimit,sprint33?cruise:CruiseLimit,open));
    }
    Speed=E(Speed,request,c.Slow||walk?7.9:ExitBlend>.22?1.98:wet?3.4:c.Boost?2.52:3.12,dt);
 }
 if(Speed<.025&&request==0)Speed=0;
 // Use a speed-dependent curvature limit so the tail can clear the neck.
 double radius=walk?10.9:wet?10.35:12.65;
 double maxRate=FMath::Min(FMath::RadiansToDegrees(Speed/radius),walk?44.:wet?72.:Fit(85.-.183*Speed,53.,80.));
 if(keyTurn){LookYaw=Yaw;Steering=true;if(!TurningBack)LastDir=FMath::Sign(c.Steer);}
 else if(Steering){if(MouseSteered||TurningBack||FMath::Abs(TurnRate)<.35)Steering=false;else LookYaw=Yaw;}
 // A selected return is a banked turn of the animal, never a yaw
 // applied to the sky or the observer. Steering input has priority.
 const bool guiding=SpacePath.Returning&&c.Pitch<-.2&&!c.Slow&&!keyTurn&&!TurningBack&&!Storm.Busy();
 if(guiding)LookYaw=Yaw+FMath::UnwindDegrees(SpacePath.GuideYaw-Yaw);
 const double error=LookYaw-Yaw;
 const double brake=FMath::Sqrt(2.*265.*FMath::Abs(error));
 const double limitRate=keyTurn?maxRate:FMath::Min(maxRate,brake);
 double rate=Fit(error*(wet?5.65:6.7)+c.Steer*maxRate*(wet?.84:.91),-limitRate,limitRate);
 if(keyTurn&&!TurningBack)rate*=1.-.24*low;
 if(guiding)rate=Fit(rate,-38.,38.);
 else if(Mode==M::Air&&!Storm.Busy()){
    const double skyRate=FMath::Lerp(maxRate,35.,Ramp((Head.Z-14000.)/90000.));
    rate=Fit(rate,-skyRate,skyRate);
 }
 if(TurningBack){
    double angle=ReturnYaw-Yaw;
    const double peak=FMath::Min(FMath::RadiansToDegrees(Speed/(wet?11.:13.65)),wet?62.:72.);
    rate=FMath::Sign(angle)*FMath::Min(peak*(.22+.78*Ramp((Act.ReturnT-.07)/.43)),FMath::Abs(angle)*5.7);
    if(angle*LastDir<1.){
       TurningBack=false;Desired=ReturnSpeed;LookYaw=ReturnYaw;rate=0.;ExitBlend=.62;
    }
 }
 const double cx33=lunar33?JadeField::LunarX:2370.,cy33=lunar33?JadeField::LunarY:0.;
 const double radius33=lunar33?JadeField::LunarRadius:Cape::Limit;
 const double fromCenter=FVector2D(Head.X-cx33,Head.Y-cy33).Size();
 // Leave room for the boundary turn even when a full discharge approaches
 // it obliquely. Retain normal steering if flying back into the islands.
 bool earlyTurn=false;
 const double room33=lunar33?Fit(470.+2.38*Speed,700.,4620.):950.;
 if((lunar33||Head.Z<30000.)&&(Storm.Driving()||Speed>98.||c.Boost)&&!wet&&fromCenter>radius33-room33){
    const double outward=(FVector(Head.X-cx33,Head.Y-cy33,0.).GetSafeNormal()|FRotator(0.,Yaw,0.).Vector());
    const double braking=Ramp((fromCenter-radius33+room33)/(room33*.74))*Ramp((outward+.21)/.38);
    Speed=FMath::Lerp(Speed,FMath::Min(lunar33?247.:68.,Speed),braking);
    earlyTurn=fromCenter>radius33-(lunar33?FMath::Max(369.,1.19*Speed):274.)&&outward>0.;
 }
 if(Storm.Driving())Storm.Peak=FMath::Max(Speed,Storm.Peak);
 if(((lunar33||Head.Z<30000.)&&fromCenter>radius33)||earlyTurn){
    double center=FMath::RadiansToDegrees(FMath::Atan2(cy33-Head.Y,cx33-Head.X));
    double off=FMath::UnwindDegrees(center-Yaw);
    if(FMath::Abs(off)>55.)rate=FMath::Sign(off)*maxRate;
    // Keep the return course after the pulse dies away. Steering or
    // mouse movement can still take over without an instantaneous yaw.
    if(earlyTurn&&!keyTurn)LookYaw=Yaw+off;
 }
 // Do not let continuous stick input lap the yaw spring. Limit only
 // further travel into the bend. Reverse input and physical head movement
 // retain their full response even at the limit.
 if(Ride.Enabled&&Ride.Valid){
    const double gap=FMath::UnwindDegrees(Yaw-Ride.Heading);
    if(rate*gap>0.){
       const double a=Ramp((FMath::Abs(gap)-23.)/19.);
       const double bound=Ride.Quiet?32.:49.;
       rate=FMath::Lerp(rate,Fit(rate,-bound,bound),a);
    }
 }
 // The eyes and muzzle lead. Angular acceleration then bends the neck,
 // and the roll information travels down the same curve as the position.
 const double scan=4.6*(1.-Swim)*(1.-Foot)*(1.-.55*Surge)*FMath::Sin(Phase+.67)+FMath::Sin(Clock*.957)*1.72+FMath::Sin(Clock*1.94)*.72;
 const double anticipation=Fit(rate*.155+(rate-TurnRate)*.104,-17.8,17.8);
 LookAhead=E(LookAhead,anticipation,19.,dt);
 Glance=E(Glance,scan+(1.-Motion)*6.*FMath::Sin(Clock*1.41),3.2,dt);
 Gaze=E(Gaze,LookAhead+Glance,16.,dt);
 double response=TurningBack?13.:keyTurn?12.8:19.;
 double cap=TurningBack?247.:keyTurn?245.:302.;
 if(!TurningBack){
    cap*=1.-.22*low;
    response*=1.-.16*low;
 }
 TurnRate+=Fit((rate-TurnRate)*(1.-FMath::Exp(-response*dt)),-cap*dt,cap*dt);
 if(!keyTurn&&!TurningBack&&(LookYaw-Yaw)*TurnRate>0.&&FMath::Abs(TurnRate*dt)>=FMath::Abs(LookYaw-Yaw)){
    Yaw=LookYaw;TurnRate=0;
 }else Yaw+=TurnRate*dt;
 if(TurningBack||Steering||((lunar33||Head.Z<30000.)&&fromCenter>radius33))LookYaw=Yaw;
 if(FMath::Abs(TurnRate)>13.&&!TurningBack)LastDir=FMath::Sign(TurnRate);
 double bank=Fit(FMath::RadiansToDegrees(FMath::Atan2(Speed*FMath::DegreesToRadians(TurnRate),25.)), -48.,48.);
 Lean=E(Lean,bank*(walk?.063:wet?.29:.81)+Curl*LastDir*(wet?2.:5.),5.95,dt);
 if(TailInsert>0.)UpdateBend(c,dt,phaseTurn);
 const double y=FMath::DegreesToRadians(Yaw);
 FVector f(FMath::Cos(y),FMath::Sin(y),0),r(-f.Y,f.X,0);
 if(FMath::Abs(c.Pitch)>.02){
    LookPitch=(diving?48.:52.)*c.Pitch;PitchKey=true;SeekingDepth=false;
 }else if(PitchKey){LookPitch=0.;PitchKey=false;}
 double ds=Speed*dt;

 const double prior=Head.Z;
 if(Glide){
    const double bed=(Cape::LQ::Active()||JadeField::Island())?Cape::LQ::LocalBed(Head):double(Cape::Height(Head.X,Head.Y));
    double goal=Glide<0?FMath::Max(datum-DiveDepth,bed+3.12):datum+12.5;
    const double glidePitch=Fit(FMath::RadiansToDegrees(FMath::Atan2(goal-Head.Z,FMath::Max(6.,Speed*.54))),-37.,38.);
    const bool steering=SurfaceSteered||FMath::Abs(c.Pitch)>.02;
    if(EntryPitch<0.){
       const double drop=FMath::Sin(FMath::DegreesToRadians(-EntryPitch));
       const double submerged=Fit(ds-FMath::Max(0.,Head.Z-datum-.4)/drop,0.,ds);
       const double u=(EntryRun+.5*submerged)/EntryPath;
       const double slope=drop*(1.-Ramp((u-.20)/.80));
       // If the player steers off the surveyed line, blend towards the
       // shelf instead of driving into the seabed.
       const double gap=Head.Z-bed-1.85;
       const double safe=Ramp(gap/FMath::Max(1.45,.072*Speed));
       const double entry=-FMath::RadiansToDegrees(FMath::Asin(slope*safe));
       const double guided=FMath::Max(LookPitch,-63.*safe);
       Tilt=FMath::Lerp(entry,guided,steering?Ramp((u-.22)/.58):0.);
       EntryRun+=submerged;
    }else{
       const double along=Head.Z-datum;
       const double handoff=Glide>0?Ramp((along-.6)/7.4):Ramp((-along-1.2)/5.6);
       const double held=Glide>0?FMath::Max(9.,LookPitch):FMath::Min(-9.,LookPitch);
       const double drive=FMath::Lerp(glidePitch,held,steering?handoff:0.);
       Tilt+=Fit((drive-Tilt)*5.3,-81.,80.)*dt;
    }
    Head+=FRotator(Tilt,Yaw,0).Vector()*ds;
    if(Cape::LQ::Active()||JadeField::Island())Cape::LQ::Hollows::Sweep(previous,Head,1.84);
    datum=Cape::LQ::Datum(Head);
    const double bottom=Cape::Height(Head.X,Head.Y);
         Head.Z=FMath::Max(Head.Z,bottom+1.75);
     Head.Z=Cape::FSeaSpan::Clear(Head,bottom,1.84);
    VelocityZ=(Head.Z-prior)/dt;
    if(Glide<0){
       if(bottom-datum> -3.9&&Head.Z-datum>3.6)Travel(M::Approach);
       else if(bottom-datum> -3.9)Travel(bottom-datum> -1.9?M::Walk:M::Swim);
       else if(EntryPitch<0.){
          if(Head.Z<=datum+.4){
             if(Mode!=M::Dive){Mode=M::Dive;Desired=Fit(Desired,11.,DiveCruise);SeekingDepth=false;}
             if(EntryRun>=EntryPath||Head.Z<=bottom+2.15||
                (steering&&(EntryRun>=.61*EntryPath||Tilt>=0.))){
                Glide=0;EntryPitch=0.;Grace=.06;
                SeekingDepth=!steering;
             }
          }
       }else if(Head.Z-datum<=.55){
          Mode=M::Dive;Desired=Fit(Desired,11.,DiveCruise);SeekingDepth=!steering;
          if(Head.Z<goal+FMath::Min(3.9,(datum-goal)*.32)||(steering&&Head.Z<datum-2.2)){
             Glide=0;Grace=.16;
          }
       }
    }else{
       if(Head.Z-datum>=1.12)Mode=M::Air;
       if(Head.Z-datum>8.9||bottom-datum> -1.9){
          Glide=0;Mode=M::Air;Desired=FMath::Max(34.,Desired);Grace=.16;Carry=2.08;
          if(Head.Z-datum<5.)ClimbOut=.72;
       }
    }
 }else if(Mode==M::Air){
    // Terrain protection acts on pitch before we resolve the velocity.
    const bool seekingSea=downIntent&&ClimbOut<=0.&&!TurningBack&&Head.Z-datum<8.+Speed*.98;
    double limit=-70.;
    if(!lunar33)for(const FVector& spire:Cape::Pillars){
       FVector to=spire-Head;
       double lead=to|f;
       if(lead< -3.5||lead>FMath::Max(72.,Speed*1.61)||FMath::Abs(to|r)>8.)continue;
       limit=FMath::Max(limit,FMath::RadiansToDegrees(FMath::Atan2(to.Z+31.,FMath::Max(1.,lead-6.))));
    }
    const double run=.68+Speed*(lunar33?.082:.066);
    const double boostLook=Ramp((Speed-105.)/205.);
    const int steps=Head.Z>(lunar33?6330.:4200.)?0:13+FMath::RoundToInt((30.+23.*Ramp((Speed-350.)/330.))*boostLook);
    // Scan at roughly one canopy cell per sample and allow for the
    // time it takes for the neck to pitch up at several hundred m/s.
    for(int i=1;i<=steps;i++){
       double d=2.4+i*(13.*run/steps);
       FVector ahead=Head+f*d;
       double top=FMath::Max3(Ground(ahead.X,ahead.Y),Ground(ahead.X+4.*r.X,ahead.Y+4.*r.Y),Ground(ahead.X-4.*r.X,ahead.Y-4.*r.Y))+5.25;
       // A safe, open-water ray may pitch down to meet the entry angle.
       // Solid ground and the sea-level guard itself remain intact until the check above.
       if(seekingSea){
          const double sheet=Cape::LQ::Datum(ahead);
          if(top-sheet<=5.31&&FMath::Abs(sheet-datum)<.48*(ahead-Head).Size2D()+.5&&
             Cape::Height(ahead.X,ahead.Y)-sheet<-8.)continue;
       }
       if(lunar33)top+=boostLook*(3.7+FMath::Min(17.,Speed*.011))*Ramp(d/(.31*Speed+6.));
       const double lead33=lunar33?FMath::Min(d*.31,.153*Speed*boostLook):.109*Speed*boostLook;
       double need=FMath::RadiansToDegrees(FMath::Atan2(top-Head.Z,FMath::Max(2.,d-lead33)));
       if(ClimbOut>0&&Head.Z-datum<3.&&top-datum<6.)need=FMath::Min(need,42.);
       limit=FMath::Max(limit,need);
    }
    double flourish=TurningBack?11.*FMath::Sin(phaseTurn*PI*2.):0.;
    double pitch=Fit(FMath::Max(limit,LookPitch+34.*Ramp(ClimbOut)*(1.-Act.Thrust)+Act.PitchDrive+flourish+ExitBlend*9.),-65.,73.);
    const double altitude=Head.Z;
    const double upper=lunar33?Ramp((altitude-3600.)/3900.):Ramp((altitude-1200.)/6500.);
    // Keyboard climbs ease into a radial line. Mouse angles are continuous
    // through level flight, with no steep-pitch thrust switch.
    if(!Storm.Busy()&&!TurningBack){
       const double steep=Ramp((FMath::Abs(pitch)-20.)/(PitchKey?32.:44.));
       pitch=FMath::Lerp(pitch,FMath::Sign(pitch)*90.,steep*upper);
       if(!PitchKey)pitch=FMath::Lerp(pitch,LookPitch,Ramp((altitude-14000.)/16500.));
    }
    if(guiding){
       const double arc=SpacePath.FromHome*(Cape::WorldRadius+altitude);
       const double height=FMath::Max(0.,altitude-(SpacePath.Remote&&SightDive?FOrbitPath::Flyover:30000.));
       const double slope=FMath::RadiansToDegrees(FMath::Atan2(.56*height,arc));
       // Turn first on a long return. Then spend the same speed budget
       // on the horizontal and vertical components of the glide.
       pitch=-FMath::Lerp(slope,FMath::Min(7.,slope*.32),Ramp((FMath::Abs(error)-25.)/85.));
    }
    // W+E bends the climb towards the local horizon. E alone can
    // continue past the insertion height and reach the outer view.
    const double transfer=Ramp((altitude-56000.)/96000.)*(1.-Ramp((altitude-205000.)/120000.));
    const bool insert=!lunar33&&c.Pitch>.2&&c.Throttle>.2&&!c.Slow&&!Storm.Busy();
    GravityTurn=E(GravityTurn,insert?transfer:0.,1.45,dt);
    if(!guiding&&pitch>0.&&!Storm.Busy()&&PitchKey){
       const double peel=Ramp((altitude-40000.)/65000.)*(1.-Ramp((altitude-136000.)/114000.))*GravityTurn;
       pitch=FMath::Lerp(pitch-11.*peel,15.,GravityTurn);
    }
    // Keep the descending nose clear of the cloud tops over the remote
    // atlas. A held manual dive becomes a level pass under full control.
    if(pitch<0.&&SpacePath.Remote&&(SightDive||!SpacePath.Returning))
        pitch*=Ramp((altitude-FOrbitPath::Flyover-185.)/3500.);
    FlyPath(c,pitch,limit,dt);
    if(FMath::Abs(TreeSlip)>.01&&!Storm.Busy()&&!TurningBack&&Speed>4.)
       Head+=r*Fit(TreeSlip*3.9,-7.,7.)*dt;
    if((Cape::LQ::Active()||JadeField::Island())&&Cape::LQ::Grotto::Under(Head)){
       FVector enclosed=Cape::LQ::Grotto::Constrain(Head,3.3);
       // A high or low approach hits the lip. Stop at that face instead
       // of teleporting the rider into the opening.
       if(!Cape::LQ::Grotto::Under(previous)&&(Head-enclosed).Size()>4.){
          enclosed=previous;
       }
       if(enclosed.Z<Head.Z){Tilt=FMath::Min(0.,Tilt);PitchRate=FMath::Min(0.,PitchRate);}
       Head=enclosed;
    }
    if(Cape::LQ::Active()||(JadeField::Island()&&!Cape::LQ::Grotto::Tunnel(Head)))Cape::LQ::Hollows::Sweep(previous,Head,3.47);
    double bottom=Ground(Head.X,Head.Y)+4.85;
    if(ClimbOut>0&&Head.Z-datum<3.){
       ClimbOut=1.24;
       bottom=((Cape::LQ::Active()||JadeField::Island())?Cape::LQ::LocalBed(Head):double(Cape::Height(Head.X,Head.Y)))+1.85;
    }else if(ClimbOut>0)bottom=FMath::Lerp(bottom,FMath::Min(bottom,Cape::Height(Head.X,Head.Y)+2.6),Ramp(ClimbOut));
    Head.Z=FMath::Max(Head.Z,bottom);
    VelocityZ=(Head.Z-prior)/dt;
 }else{
    // Drive the same 3D body through approach, wave riding and immersion.
    // Retain the vertical velocity on a mode change, including a reversal.
    // Resolve the dive vector from the current depth-limited speed.
    // Pitch follows it visually and cannot add a second vertical speed.
    const double vertical=Fit(VelocityZ/FMath::Max(Speed,6.),-.86,.86);
    const double drift=diving?FMath::Sqrt(1.-vertical*vertical):swimming?FMath::Cos(FMath::DegreesToRadians(Tilt)):1.;
    Head+=f*(ds*drift);
    if(Cape::LQ::Active()||JadeField::Island())Cape::LQ::Hollows::Sweep(previous,Head,1.8);
    double bed=(Cape::LQ::Active()||JadeField::Island())?Cape::LQ::LocalBed(Head):double(Cape::Height(Head.X,Head.Y));
    datum=Cape::LQ::Datum(Head);
    // Advect depth along the stream's gradient. Look input changes the
    // dive angle relative to the water so neutral steering holds depth.
    double flowZ=0.;
    if(wet&&(Portable||Cape::LQ::Brook(Head.X,Head.Y))){
       const double a=Cape::LQ::Datum(Head-f*3.),b=Cape::LQ::Datum(Head+f*3.);
       if(FMath::Abs(a-b)<3.5&&FMath::Abs(b-datum)<1.9)flowZ=Speed*drift*((b-a)/6.);
    }
    double sea=(swimming||landing)&&datum==0.?Cape::OceanLift(Head.X,Head.Y,Mesh->GetWorld()->GetTimeSeconds(),-bed,Cape::LQ::Active()):0.;
    if(Portable&&(swimming||landing)&&datum==0.)sea=JadeField::Tide(Head.X,Head.Y,Mesh->GetWorld()->GetTimeSeconds());
    double beach=FMath::Max(datum+1.14+.77*sea,bed+3.39*BodyScale);
    double bob=.153*FMath::Sin(Phase*.82)+.125*FMath::Sin(Head.X*.13+Head.Y*.061-Phase*.7);
    double requestZ=0.,responseZ=5.6;
    if(landing){
       requestZ=Fit((beach-Head.Z)*1.67,-FMath::Max(16.,Speed*1.23),9.);
       if(PendingDive&&bed-datum< -5.8)requestZ=FMath::Min(requestZ,-7.4);
    }else if(diving){
       double want=FMath::Max(datum-DiveDepth,bed+3.12);
       const double peak=Fit(Speed*.725,5.,12.);
       requestZ=SeekingDepth?Fit((want-Head.Z)*1.78,-peak,peak):FMath::Sin(FMath::DegreesToRadians(LookPitch))*FMath::Max(Speed,6.);
       // Slow the approach to a boundary only when closing on it. Keep
       // the surface crossing gentle enough to hand the wave solver a
       // small upward velocity. Deliberate breaches use CrossSurface.
       const double floorGuard=FMath::Min(10.,(bed+2.68-Head.Z)*1.88);
       const double surfaceGuard=FMath::Max(3.,(datum-Head.Z)*1.88);
       requestZ=FMath::Max(floorGuard,FMath::Min(requestZ,surfaceGuard));
    }else if(swimming){
       requestZ=Fit((beach+bob-Head.Z)*3.83,-6.4,Fit(Speed*.71,5.,11.));
    }else{
       requestZ=Fit((beach+.057*FMath::Cos(Gait*2.)-Head.Z)*9.,-5.,6.);
       responseZ=14.;
    }
    VelocityZ=E(VelocityZ,requestZ+flowZ,responseZ,dt);
    Head.Z=FMath::Max(Head.Z+VelocityZ*dt,bed+1.75);
    if(diving){
       const double clear=Cape::FSeaSpan::Clear(Head,bed,1.84);
       if(!FMath::IsNearlyEqual(clear,Head.Z)){VelocityZ=0.;Head.Z=clear;}
    }
    if(Head.Z<=bed+1.751)VelocityZ=FMath::Max(VelocityZ,0.);
    double slope=FMath::RadiansToDegrees(FMath::Atan2(VelocityZ,FMath::Max(3.,Speed*drift)));
    Tilt=E(Tilt,Fit(slope,landing?-53.:-49.,49.),8.,dt);
    if(landing&&Head.Z<beach+(PendingDive?1.88:.62)){
       bool goDeep=PendingDive;
       Travel(bed-datum< -2.1?(goDeep&&bed-datum< -4.8?M::Dive:M::Swim):M::Walk);
       PendingDive=goDeep&&Mode!=M::Dive;
    }else if(diving&&bed-datum> -3.55)Travel(bed-datum> -1.9?M::Walk:M::Swim);
    else if(diving&&Head.Z-datum>-.24&&VelocityZ>0.)Travel(M::Swim);
    else if(swimming&&bed-datum> -1.77)Travel(M::Walk);
    else if(swimming&&PendingDive&&bed-datum< -4.8)Travel(M::Dive);
    else if(walk&&bed-datum< -2.65){
       bool deep=PendingDive;Travel(M::Swim);PendingDive=deep;
    }
 }
 // Physical columns are narrower than the canopy sampling grid.
 if(!lunar33)for(const FVector& spire:Cape::Pillars){
    if(Head.Z>spire.Z+28.||FMath::Abs(Head.X-spire.X)>10.)continue;
    FVector dr(Head.X-spire.X,Head.Y-spire.Y,0.);
    double reach=Head.Z-spire.Z<6.?7.1:4.22;
    if(dr.SizeSquared()<reach*reach){
       FVector n=dr.GetSafeNormal(1.e-9,-f);
       Head+=(reach-dr.Size())*n;
       if(walk&&(f|n)<-.25){
          LookYaw=Yaw+LastDir*74.;
          if(!pilot&&Speed>0.)QuietTime+=dt;
       }
    }
 }
 if(Cape::LQ::Active())Head.Z=Cape::LQ::StoneHeadroom(Head,Cape::Height(Head.X,Head.Y),3.5);
 Nod=E(Nod,Fit((LookPitch-Tilt)*.15,-7.,7.)+1.35*FMath::Sin(Clock*1.85)+4.2*ExitBlend+3.*Curl,7.,dt);
 Express(c,dt);
 if(!Trunks.IsEmpty()&&(Mode==M::Air||Mode==M::Walk||
      ((Mode==M::Swim||Mode==M::Dive)&&Head.Y>591.&&Head.Y<1935.&&FMath::Abs(Head.X)<1970.)))GlidePastTrees(previous);
 if(CourtClear32&&Head.Z< -28.)CourtClear32(Head,4.35);
 Trace(previous,previousRoll);
 Unfurl=FMath::Max(0.,Unfurl-(Head-previous).Size()/BodyScale);
 Gait=FMath::Fmod(Gait+ds*(2.*PI/3.28),2.*PI);
 Phase+=dt*(.29+.71*Motion)*(walk?.92+.25*Speed:wet?1.73+.124*FMath::Min(31.,Speed):1.32+2.55*Ramp(Speed/92.)+.93*FMath::Sqrt(FMath::Min(1.,Speed/39.))+1.32*Surge);
}

void FCloudDragon::BendQuills(double firmness){
 // Five tapered shafts leave the final vertebra. Translating all their
 // vertices sideways at fixed X shears the round profiles and stretches
 // the enamel. Bend each centreline, restoring each segment's rest
 // length, then carry every transverse ring on its own rotated frame.
 for(int i=0;i<Quills.Num();++i){
    auto& ring=Quills[i];
    ring.Target=ring.Center=ring.Rest;
    const double span=-ring.Rest.X;
    if(ring.Root||span<=0.)continue;
    const double gather=firmness*Ramp(span/1.88);
    const double flutter=ring.Flutter*Ramp(span/.97)*(1.-firmness)*(InHeadset&&Portable&&Ride.Stable27?.45:1.);
    const bool silk27=InHeadset&&Portable&&Ride.Stable27;
    const double wave=silk27?Phase*.851-span*.224:Phase*(3.11+Swim)-span*.89;
    const double weight=(silk27?.38:1.)*(1.-firmness)*span*span/(span+2.);
    const double f=Phase*(silk27?.886:1.96)-span*(silk27?.38:.96)-Links*.123+ring.Rest.Y*.44;
    ring.Target.Y*=1.-.72*gather;
    ring.Target.Z*=1.-.80*gather;
    ring.Target.Y+=weight*(.206*FMath::Sin(wave)-.126*Lean/55.)
        +flutter*(-.76*Lean/55.+1.07*Act.Whisker+.66*FMath::Sin(f)+.21*FMath::Cos(Phase+ring.Rest.Z));
    ring.Target.Z+=weight*(.21*FMath::Cos(wave*.83)+.064*Surge)
        +flutter*(.56*FMath::Cos(f*.82+ring.Rest.Z)+.26*Surge+.82*Act.Droop+.45*Act.Live.Flare);
    const auto& prev=Quills[i-1];
    const FVector step=ring.Target-prev.Target;
    const double len=(ring.Rest-prev.Rest).Size();
    // At full extension retain the precise release point for the tail strike.
    ring.Center=prev.Center+FMath::Lerp(step.GetSafeNormal()*len,step,firmness);
 }
 for(int i=0;i<Quills.Num();++i){
    auto& ring=Quills[i];
    const auto& a=Quills[ring.Root?i:i-1];
    const auto& b=Quills[i+1<Quills.Num()&&!Quills[i+1].Root?i+1:i];
    const FVector oldAxis=b.Rest-a.Rest,newAxis=b.Center-a.Center;
    ring.Frame=FQuat::FindBetweenNormals(oldAxis.GetSafeNormal(),newAxis.GetSafeNormal());
 }
}

#include "NeckSeat21.inl"
void FCloudDragon::Pose(bool first){
 const double waveTime=Mesh->GetWorld()->GetTimeSeconds();
 const double t=Phase;
 const bool riverWave27=Portable&&InHeadset&&Ride.Stable27;
 const double land=Foot;
 const double stand=Motion;
 constexpr int points=756,last=points-1,tailJoint=Links;
 FVector line[points],smooth[points];
 double arc[points]{},roll[points]{},pad[points]{};
 const FVector up=FVector::UpVector;
 // Nearly vertical travel makes the world-up cross product ambiguous.
 // Keep both the swimming wave and the spine in the yaw frame at the poles.
 const double spaceSwim=Ramp((Head.Z-14000.)/62000.)*(1.-Ramp(Arc.Bank));
 const double ascent=Mode==ETravel::Air&&!Arc.Flying?Ramp((Head.Z-120.)/340.):0.;
 auto acrossFlight=[&](const FVector& tangent,const FSample& station){
    if(station.Rail.SizeSquared()>.01f){
        const FVector rail(station.Rail);
        return (rail-tangent*(rail|tangent)).GetSafeNormal(1.e-8,FVector::RightVector);
    }
    FVector side=up^tangent;
    const double blend=Ramp((FMath::Abs(tangent.Z)-.69)/.21);
    if(blend>0.){
       // Use the lateral axis recorded when this link crossed the bend.
       const FVector saved=FRotator(0.,station.Heading,0.).RotateVector(FVector::RightVector);
       side=FMath::Lerp(side,saved-tangent*(saved|tangent),blend);
    }
    return side.GetSafeNormal(1.e-7,FVector::RightVector);
 };
 // Integrate the phase down the body. Changing the wavelength at the
 // head must never snap the far end into a different part of a stroke.
 double strokePhase=0.;
 // Local curvature controls counter-waves in a bend. The low tail
 // continues swimming until it leaves the sea, even on a steep launch.
 for(int i=0;i<points;i++){
    double s=i*.136;
    const auto cue=Act.Read(s/Length);
    const double m=s*BodyScale;
    const FSample path=Follow(m);
    FVector p=path.P;
    FVector pre=Follow(FMath::Max(0.,s-1.8)*BodyScale).P,post=Follow((s+1.8)*BodyScale).P;
    FVector axis=(pre-post).GetSafeNormal(1.e-8,FVector::ForwardVector);
    FVector side=acrossFlight(axis,path);
    FVector frontSample=Follow(FMath::Abs(s-3.65)*BodyScale).P;
    FVector rearSample=Follow((s+3.65)*BodyScale).P;
    if(s<3.65)frontSample=2.*Head-frontSample;
    const FVector curvature=frontSample-2.*p+rearSample;
    const double bend=Ramp(curvature.Size()/1.19)*Ramp(s/4.15);
    const double push=path.Thrust;
    if(i)strokePhase+=.136*(.163-.044*push);
    double neck=Ramp((s-.46)/6.1),tail=Ramp((s-SkinSpan()+17.+.55*TailInsert)/(16.+.55*TailInsert));
    double held=Mode==ETravel::Coil?Bank:
       FMath::Max(Bank,Unfurl>0.?Ramp((s+Unfurl-SkinSpan()-1.)/9.)*Ramp(Unfurl/6.):0.);
    const double sheet=Cape::LQ::Datum(p);
    double sea=0.;
    if(!sheet&&p.Z<7.&&land<.2)sea=Cape::OceanLift(p.X,p.Y,waveTime,-Cape::Height(p.X,p.Y),Cape::LQ::Active());
    double swim=Ramp((4.+sheet+sea-p.Z)/2.93)*(1.-land);
    double deep=Ramp((.22+sheet-p.Z)/4.);
    double air=Fit(1.-swim-land,0.,1.);
    const double flying=air*(1.-held)*(1.-spaceSwim)*(1.-Arc.Bank)*(1.-Flow.Crossing)
                       *(1.-cue.Charge)*(1.-cue.Drive);
    double strength=(1.-.94*Arc.Bank)*(1.-.86*cue.Charge-.65*cue.Drive)*(.49+.51*Motion)*(1.-(.77-.36*flying)*bend)*(1.-.91*held);
    double reach=neck*(1.-.41*push);
    // Carry a changing S through the shoulder and hip with a faster
    // counter-beat at the tip. The gaze leads the next shoulder stroke.
    const double beat=strokePhase-t+.29*FMath::Sin(.084*s-.63*t);
    const double flank=Ramp(s/22.);
    double sway=(2.36+flank*1.13+.46*FMath::Cos(.64*t))*FMath::Sin(beat)
       +.76*FMath::Sin(.091*s-.64*t+.81)+tail*1.43*FMath::Sin(.294*s-1.43*t);
    // A restrained cervical wave lets the muzzle lead a real bend. Keep
    // excursion at the hips and let the last links continue their stroke.
    const double gliding=Cape::LQ::Active()?air*(1.-held)*(1.-spaceSwim)*(1.-Arc.Bank)*(1.-.89*cue.Charge):0.;
    const double banked=Fit(FMath::Abs(cue.Turn)*1.32+.46*bend,0.,1.);
    const double serpentine=1.-Ramp((s-5.8)/21.);
    const double glideLine=Ramp((axis.Z+.64)/1.28)*2.-1.;
    const double leadOut=Ramp((s-1.25)/9.);
    sway*=1.-gliding*serpentine*(.48+.29*banked);
    double waterWave=(1.31+1.08*Ramp(s/31.))*FMath::Sin(.273*s-t);
    double step=land*.39*FMath::Sin(.319*s-t);
    double sideWave=reach*strength*(air*sway+swim*waterWave+step+.63*tail*FMath::Sin(.37*s-1.21*t));
    double rise=neck*strength*(1.-.38*push)*(air*(2.04*FMath::Sin(.135*s-.88*t+.94)+.76*FMath::Cos(.254*s-1.12*t))
                    +swim*(.12+.55*deep)*FMath::Cos(.263*s-t));
    double arch=(.74+.74*push)*air*Ramp(s/5.7)*(1.-Ramp((s-5.7)/11.))*(1.-held);
    double flex=s*FMath::Exp(-s*.34);
    const double look=Fit(cue.Look/66.,-1.,1.);
    const double flexion=FMath::Exp(-s*.205);
    double skull=1.-Ramp(s/7.3);
    double chest=FMath::Exp(-FMath::Square((s-6.)/4.));
    double mid=FMath::Exp(-FMath::Square((s-14.)/6.));
    double travel=FMath::Sin(.184*s-t*.76);
    // A short counterbend at the base of the neck supports the look.
    sideWave+=air*strength*((.79*skull+.95*chest)*FMath::Sin(.141*s-t-.61)+cue.Turn*(1.25*skull-1.23*chest+1.28*mid));
    rise+=air*strength*(.41*skull*FMath::Sin(.84*t+.27)+.53*chest*FMath::Cos(.97*t));
    sideWave+=look*(2.43*flexion-.54*flex-.64*chest);
    sideWave+=cue.Turn*(.79*skull-.47*chest+.75*mid)*(.55+.45*air);
    if(gliding>.001){
       const double quiet=gliding*(1.-.79*cue.Flare)*(1.-.62*cue.Lunge);
       const double pull=Ramp((Speed-23.)/72.);
       // A resting sweep, an extending climb and a tucked dive all travel
       // with the actual local tangent. Do not rotate the tail with the nose.
       sideWave*=1.-quiet*(.53*skull+.23*chest+.24*banked*serpentine);
       rise*=1.-quiet*(.6*serpentine+.23*pull);
       const double coil=FMath::Sin(.105*s-.77*t+.42);
       rise+=quiet*leadOut*strength*(.48*coil*(1.-.72*pull)
                -glideLine*(.38*chest-.64*mid)+.34*banked*mid);
       sideWave+=quiet*leadOut*strength*(.57*cue.Turn*mid+.44*tail*FMath::Sin(.27*s-1.16*t));
    }
    // The outside shoulder opens before the back turns over. The centre
    // of each section rides a small arc instead of spinning in place.
    double spiral=FMath::DegreesToRadians(cue.Roll);
    sideWave+=.94*air*FMath::Sin(spiral)*(.65+.35*neck);
    rise+=.77*air*(1.-FMath::Cos(spiral))*(.8+.2*neck);
    sideWave+=tail*cue.Snap*(1.98+.73*waterWave)+.7*neck*cue.Twist*travel;
    double stretch=cue.Reach*(.88*skull+.37*chest)-cue.Load*1.08*skull-1.69*look*look*skull;
    // The roll passes along the joints, around a small moving corkscrew.
    sideWave+=cue.Drive*.74*FMath::Sin(spiral)*neck;
    rise+=cue.Drive*.74*FMath::Cos(spiral)*neck*(1.-swim);
    p+=axis*BodyScale*(stretch+.77*cue.Drive*skull-.36*cue.Charge*skull);
    double floatWeight=1.-.52*land;
    rise+=floatWeight*(cue.Breathe*(skull+.59*chest)+cue.Flare*(1.56*skull+.66*chest)
        +cue.Lunge*(.48*skull+1.01*chest-.73*mid)+cue.Load*(-.78*skull+1.08*chest-.31*mid)
        +cue.Lift*(.43*skull-.63*chest+1.18*mid)+tail*(cue.Load*1.6-cue.Lunge*1.73));
    rise-=flex*FMath::Tan(FMath::DegreesToRadians(cue.Chin))*.65;
    rise+=.42*chest*FMath::Abs(look)+.31*skull*look*look;
    arch*=1.-gliding*(.33+.22*FMath::Max(-glideLine,0.));
    rise+=.075*FMath::Sin(1.73*t)*(1.-neck)-arch+held*(.205*FMath::Sin(Clock*1.53-.097*s)+tail*.55*FMath::Sin(.23*s-t));
    rise+=held*cue.Settle*(.87*tail-.34*chest);
    sideWave+=held*(.153*FMath::Sin(Clock*.93-.137*s)+tail*.56*FMath::Sin(t*.91-s*.244));
    // Over a horizon the player sees the entire spine. Keep a travelling
    // bend under acceleration, with a delayed heave of the hindquarters.
    if(spaceSwim>0.){
        const double wave=.119*s-.524*t+.31*FMath::Sin(s*.11-.34*t);
        const double sail=spaceSwim*strength*Ramp(s/14.)*(1.-.21*axis.Z*axis.Z);
        sideWave=FMath::Lerp(sideWave,(4.5+1.42*flank)*FMath::Sin(wave)+1.18*FMath::Sin(wave*.51),sail);
        rise+=sail*(2.63*FMath::Sin(wave-.86)+.81*FMath::Sin(1.74*wave+.31*t));
    }
    if(TailInsert>0.){
       // Make the entire shoulder a quiet bow. The large returning stroke
       // lives behind the foreclaws and has its own phase at the hips.
       const double shoulder=1.-Ramp((s-5.9)/11.4);
       const double longWave=Ramp((s-6.5)/18.)*(1.-.65*push);
       const double airFree=air*(1.-held)*(1.-Arc.Bank)*(1.-spaceSwim);
       const double free=airFree*(1.-cue.Charge)*(1.-.91*cue.Drive);
       const double bow=Ramp((s-3.8)/13.)*(1.-Ramp((s-17.)/18.));
       sideWave*=1.-.74*shoulder;
       rise*=1.-.55*shoulder;
       sideWave+=free*(longWave*strength*(1.48*FMath::Sin(beat-.39)
                     +tail*1.08*FMath::Sin(.214*s-t*1.19)) -look*bow*2.35);
       rise+=free*longWave*strength*.83*FMath::Cos(.143*s-.85*t+.52);
       sideWave*=1.-.95*Flow.Crossing;
       rise*=1.-.94*Flow.Crossing;
       p=FMath::Lerp(p,path.P,shoulder*(.57+.43*Flow.Crossing));
    }
    // React to the curve at this vertebra, not to this frame's input.
    // An earlier bend is still on the tail side of this station. As the
    // bend arrives the hips lag outside, then sweep back on the exit.
    const FVector dorsum=axis^side;
    const FVector normal=FMath::Lerp(up,dorsum,FMath::Max(ascent,air));
    const double supple=Ramp((m-5.1)/19.);
    const double lever=Ramp((m-19.)/40.);
    const double agility=flying*Motion*(1.-.72*push)*supple;
    if(agility>.001&&!riverWave27){
       const double delay=2.6+2.4*lever;
       const double past=m+delay;
       const double span=3.65*BodyScale;
       const FVector old=Follow(past-span).P-2.*Follow(past).P+Follow(past+span).P;
       const FVector sweep=(old-curvature).GetClampedToMaxSize(.86);
       const double recoil=agility*(.75+2.45*lever);
       sideWave+=recoil*(sweep|side);
       rise+=recoil*(sweep|dorsum)*.86;
       // Retain the stroke perpendicular to a tight arc. Limit only
       // the component that would fold the inside of the bend.
       sideWave*=1.-.28*agility*Ramp(FMath::Abs(curvature|side)/.82);
       rise*=1.-.28*agility*Ramp(FMath::Abs(curvature|dorsum)/.82);
    }
    // One continuous, caudally travelling bend. The phase is evaluated
    // at the actual station, including the extended vertebrae. Boost,
    // banking and immersion may change amplitude but never reset phase.
    // Keep the live neck, idle coil, ground contact and flight trace.
    const double lane27=riverWave27?Ramp((s-5.15)/10.5)*(1.-held)*(1.-land)*(1.-Arc.Bank):0.;
    const double pulse27=.118*s+.001*s*FMath::Min(s,13.)-.694*t;
    if(lane27>.001){
       const double trunk=Ramp((s-5.)/25.);
       const double envelope=trunk*(2.61+.65*Ramp((s-27.)/35.))*(1.-.268*tail);
       const double effort=(.47+.53*Motion)*(1.-.19*push)*(1.-.29*bend)*(1.-.94*Flow.Crossing);
       const double swaying=FMath::Sin(pulse27+.113*FMath::Sin(pulse27*.54));
       const double coil27=FMath::Cos(.792*pulse27-.396);
       const double sweep=effort*envelope*(1.+.134*swim+.148*spaceSwim);
       sideWave=FMath::Lerp(sideWave,sweep*swaying,lane27);
       rise=FMath::Lerp(rise,sweep*coil27*(.386-.252*swim+.088*spaceSwim),lane27);
    }
    const double motionGain=1.-(.58-.33*Flow.Space*Ramp((s-7.)/12.))*ChainFlow*Ramp(s/11.);
    p+=((pre+post)*.5-p)*(.355*Ramp(s/2.)) + (side*sideWave+normal*rise)*(BodyScale*motionGain);
    if(land>.001){
       double bed=(Cape::LQ::Active()||JadeField::Island())?Cape::LQ::LocalBed(p):double(Cape::Height(p.X,p.Y));
       double stance=bed+BodyScale*(2.81+.64*(1.-neck)+.062*FMath::Sin(Gait*2.-s*.7));
       p.Z=FMath::Lerp(p.Z,stance,land*Ramp((6.-Head.Z+bed)*.43)*(.99-.62*skull));
    }
    p.Z-=land*Act.Crouch*(.49+.12*skull);
    if(Recline>.0001){
       double neckHeight=2.19*FMath::Exp(-s*s*.042);
       double shoulders=.37*chest+.28*FMath::Exp(-FMath::Square((s-Hind)*.3));
       double nap=Act.Live.Settle;
       double high=1.13+.099*FMath::Sin(s*.61+Clock*.64)+neckHeight+shoulders;
       high+=skull*(cue.Breathe+.85*cue.Flare-.42*nap-.79*Doze+.62*StretchRest)+chest*.237*StretchRest;
       p.Z=FMath::Lerp(p.Z,Cape::Height(p.X,p.Y)+high*BodyScale,Recline);
    }
    if(Wrap>.001){
       FVector dr(p.X-HavenCenter.X,p.Y-HavenCenter.Y,0.);
       double clearance=3.63+1.61*Ramp((7.9+HavenCenter.Z-p.Z)/4.);
       if(dr.Size()<clearance&&p.Z<HavenCenter.Z+25.7)
          p+=dr.GetSafeNormal()*(clearance-dr.Size())*Wrap;
    }
    // A level vertebra can float. On a sloping path the wave must not
    // flatten several metres of the diving neck to the water plane.
    double water=swim*Ramp((path.P.Z-sheet-.56*sea+2.4)/3.25)*neck*(1.-Ramp((FMath::Abs(axis.Z)-.035)/.28));
    double lift=sheet+.18+.93*sea+.21*FMath::Sin(.36*s-t)+.14*FMath::Cos(.15*p.X+.044*p.Y-Clock*1.24);
    p.Z=FMath::Lerp(p.Z,lift,water);
    if(swim>.1&&Motion<.61){
       double bob=swim*Ramp((.61-Motion)/.61);
       p+=bob*(side*(neck*(.342+.34*tail)*FMath::Sin(Clock*1.37-s*.185))
          +up*(.186*skull*FMath::Sin(Clock*1.9)+.224*tail*FMath::Cos(Clock*1.44-s*.223)));
    }
    // Whip bending is applied after the spine is resampled.
    if(p.Z< -78.&&FMath::Abs(p.X-Cape::FSeaSpan::X)<14.&&FMath::Abs(p.Y-Cape::FSeaSpan::Y)<22.)
       p.Z=Cape::FSeaSpan::Clear(p,Cape::Height(p.X,p.Y),1.24);
    if((Cape::LQ::Active()||JadeField::Island())&&Cape::LQ::Grotto::Under(p))p=Cape::LQ::Grotto::Constrain(p,1.55);
    if(CourtClear32&&p.Z< -28.)CourtClear32(p,1.28+1.34*skull);
    line[i]=p;
    double bankWeight=.42+.58*Ramp(s/4.6)-.38*tail;
    roll[i]=cue.Roll+cue.Turn*(6.4*chest-4.7*mid)+look*skull*8.+path.Roll*bankWeight+strength*(neck*6.6*FMath::Sin(.231*s-t)+tail*8.*FMath::Sin(.43*s-t));
    if(lane27>.001)roll[i]=FMath::Lerp(roll[i],path.Roll*bankWeight+3.27*FMath::Sin(pulse27-.412),lane27);
    if(i%3==0||i==last){
       double bed=(Cape::LQ::Active()||JadeField::Island())?Cape::LQ::LocalBed(p):double(Cape::Height(p.X,p.Y));
       double canopy=Ramp((path.P.Z-sheet-4.)/7.)*(1.-land);
       const double floor=(Cape::LQ::Active()||JadeField::Island())&&Cape::LQ::Grotto::Tunnel(p)?bed:double(Ground(p.X,p.Y));
       double lowest=FMath::Lerp(bed+1.21*BodyScale,floor+3.28*BodyScale,canopy);
       pad[i]=FMath::Max(0.,lowest-p.Z);
    }
 }
 // Bound the slope of floor corrections. Keep the actual trajectory immutable.
 for(int i=last-1;i>=0;i--)pad[i]=FMath::Max(pad[i],pad[i+1]-.074);
 for(int i=1;i<=last;i++)pad[i]=FMath::Max(pad[i],pad[i-1]-.074);
 for(int i=0;i<=last;i++){
    line[i].Z+=(2.*pad[i]+pad[FMath::Min(last,i+5)]+pad[FMath::Max(0,i-5)])*.25;
 }
 // Filter the transition from a stored coil into a fast new path over
 // several metres. Resample afterwards so this never shortens the spine.
 for(int i=0;i<=last;i++){
    FVector sum=line[i]*5.;
    for(int k=1;k<=4;k++){
       int j=k*5;
       sum+=(line[FMath::Max(0,i-j)]+line[FMath::Min(last,i+j)])*(5.-k);
    }
    smooth[i]=FMath::Lerp(line[i],sum/25.,Ramp(i/21.));
    if(i)arc[i]=arc[i-1]+(smooth[i]-smooth[i-1]).Size();
 }
 int cursor=0;
 double twist[tailJoint+1];
 for(int i=0;i<=tailJoint;i++){
    double distance=ArcAt(i*.125);
    while(cursor<last-1&&arc[cursor+1]<distance)++cursor;
    double u=(distance-arc[cursor])/FMath::Max(.0001,arc[cursor+1]-arc[cursor]);
    Joints[i].P=FMath::Lerp(smooth[cursor],smooth[cursor+1],u)-Head;
    twist[i]=FMath::Lerp(roll[cursor],roll[cursor+1],u);
 }
 if(Arc.Flying)CastTail();
 const float firm=float(StrikeWeight());
 BendQuills(firm);
 FVector previousSide=FVector::RightVector;
 for(int i=0;i<=tailJoint;i++){
    FVector front=(Joints[FMath::Max(0,i-4)].P-Joints[FMath::Min(tailJoint,i+4)].P).GetSafeNormal(1.e-8,FVector::ForwardVector);
    const double cervical=Cape::LQ::Active()&&Mode==ETravel::Air&&!Arc.Flying?66.:54.;
    if(i<cervical){
       double alpha=1.-Ramp(i/cervical);
       const double bound=78.+10.*ChainFlow;
       FVector gaze=FRotator(Fit(Tilt+LeadPitch+Act.PosePitch,-bound,bound),Yaw+Act.PoseYaw,0).Vector();
       if(ChainFlow>.01&&Head.Z>540.){
           const FVector heading=(Head-Follow(2.8*BodyScale).P).GetSafeNormal(1.e-7,gaze);
           const double align=Ramp((Head.Z-540.)/2450.)*ChainFlow*(1.-Ramp(FMath::Abs(PitchRate)/35.));
           gaze=FMath::Lerp(gaze,heading,align*.74).GetSafeNormal(1.e-7,gaze);
       }
       if(Arc.Flying)gaze=FMath::Lerp(gaze,Arc.Tangent,Arc.Bank).GetSafeNormal(1.e-8,Arc.Tangent);
       if(TailInsert>0.){
          // Cap the *extra* angle relative to the local spine, not the
          // angle through the whole travelling curve on a steep ascent.
          constexpr double cap=.173648177667; // sin(10 degrees)
          const FVector normal=(gaze-front*(gaze|front)).GetClampedToMaxSize(cap);
          gaze=front*FMath::Sqrt(1.-normal.SizeSquared())+normal;
       }
       front=FMath::Lerp(front,gaze,alpha).GetSafeNormal(1.e-7,gaze);
    }
    FVector upright=acrossFlight(front,Follow(ArcAt(i*.125)));
    // Transport a lateral axis through both poles, avoiding the 180-degree
    // world-up flip that would turn the spine inside out at the summit.
    if(Arc.Bank>.001&&Arc.Charged){
       FVector across=Arc.Normal-front*(Arc.Normal|front);
       across=across.GetSafeNormal(1.e-7,upright);
       upright=FMath::Lerp(upright,across,Arc.Bank).GetSafeNormal(1.e-7,across);
    }
    // Across steep bends the horizon normal can change sign in one
    // sample. Carry the last frame on the new tangent before adding roll.
    if(i>0&&TailInsert>0.){
       const FVector basis=(previousSide-front*(previousSide|front)).GetSafeNormal(1.e-9,upright);
       if((basis|upright)<.9982){
          const double sign=FMath::Sign((basis^upright)|front);
          upright=FQuat(front,sign<0.?-.060:.060).RotateVector(basis);
       }
    }
    previousSide=upright;
    FVector side=FQuat(front,FMath::DegreesToRadians(-twist[i])).RotateVector(upright);
    auto& joint=Joints[i];joint.F=front;joint.R=side;joint.U=front^side;
 }

 // Mobile exports use the same 593 transported joints and an economical skin.
 if(Portable&&(HidePortableSkin||(Train.IsEmpty()&&Scales.Bind.IsEmpty())))return;
 // Four two-bone limbs with a movable wrist. Elbows and knees fold on
 // opposite sides, while the tips of the claws follow a separate grip.
 struct FFinger {
    FDragonDigit Rest;
    FQuat Proximal,Distal,Hook;
    void Bind(int i,double sign,bool fore,double curl,double fan,double claw){
       Rest=FDragonDigit::Bind(sign,fore,i);
       const double lead=i==4?1.11:i==0?.82:i==3?1.093:1.;
       const double spread=i==4?19.:(double(i)-1.43)*11.5;
       const auto swing=FQuat(FVector::UpVector,FMath::DegreesToRadians(sign*fan*spread));
       Proximal=swing*FQuat(Rest.HingeAxis,FMath::DegreesToRadians(17.*lead*curl));
       Distal=FQuat(Rest.HingeAxis,FMath::DegreesToRadians(35.*lead*curl));
       Hook=FQuat(Rest.HingeAxis,FMath::DegreesToRadians(12.*lead*curl+claw));
    }
    void Bend(FVector& p,FVector& n,FVector& t,bool nail)const{
       const double w=nail?1.:Ramp((((p-Rest.Hinge)|Rest.Along)+.094)/.188);
       if(nail){
          p=Rest.Socket+Hook.RotateVector(p-Rest.Socket);
          n=Hook.RotateVector(n);t=Hook.RotateVector(t);
       }
       p+=w*(Distal.RotateVector(p-Rest.Hinge)+Rest.Hinge-p);
       p=Rest.Root+Proximal.RotateVector(p-Rest.Root);
       n=Proximal.RotateVector(FMath::Lerp(n,Distal.RotateVector(n),w));
       t=Proximal.RotateVector(FMath::Lerp(t,Distal.RotateVector(t),w));
    }
 };
 struct FArm {
    FFinger Finger[FDragonDigit::Count];
    FVector Shoulder,Elbow,Wrist,Joint,End;
    FQuat Upper,Lower,Palm;
    double Grip=0.;
    // Weights are distances along the rest bones. A point on the outside
    // of the shoulder must not swing rigidly with the elbow; at the wrist
    // both the skin and the tendons reach the exact hand transform.
    FVector Deltoid,Bisector,RadiusAxis;
    void Skin(FVector& p,FVector& n,FVector& t)const{
       const double root=Ramp((((p-Shoulder)|Deltoid)+.061)/.842);
       const double hinge=Ramp((((p-Elbow)|Bisector)+.37)/.736);
       const double carpal=Ramp((((p-Wrist)|RadiusAxis)+.264)/.327);
       const FVector upper=Shoulder+Upper.RotateVector(p-Shoulder);
       const FVector lower=Joint+Lower.RotateVector(p-Elbow);
       const FVector hand=End+Palm.RotateVector(p-Wrist);
       p=FMath::Lerp(FMath::Lerp(FMath::Lerp(p,upper,root),lower,hinge),hand,carpal);
       auto rotate=[&](const FVector& v){
          const FVector base=FMath::Lerp(v,Upper.RotateVector(v),root);
          return FMath::Lerp(FMath::Lerp(base,Lower.RotateVector(v),hinge),Palm.RotateVector(v),carpal);
       };
       n=rotate(n);t=rotate(t);
    }
 } arms[4];
 for(int k=0;k<4;k++){
    auto& a=arms[k];
    bool fore=k<2;
    double sign=(k%2)?1.:-1.;
    int j=fore?52:int(8*Hind);
    const auto& joint=Joints[j];
    auto cue=Act.Read(fore?6.5/Length:Hind/Length);
    auto mirror=[&](double x,double y,double z){return FVector(x,sign*y,z);};
    a.Shoulder=mirror(0,.56,-.26);
    a.Elbow=mirror(fore?-.857:.83,1.404,-1.04);
    a.Wrist=mirror(fore?.037:-.49,1.683,-2.054);
    a.Deltoid=(a.Elbow-a.Shoulder).GetSafeNormal();
    a.RadiusAxis=(a.Wrist-a.Elbow).GetSafeNormal();
    a.Bisector=(a.Deltoid+a.RadiusAxis).GetSafeNormal();
    auto& contact=Feet[k];
    const FVector mount=Head+joint.P;
    const FQuat jointFrame=FRotationMatrix::MakeFromXZ(joint.F,joint.U).ToQuat();
    const double inward=Fit(cue.Turn*sign,-1.,1.);
    const double outside=FMath::Max(0.,-inward);
    const double show=fore?FMath::Max(0.,-sign*cue.Paw):0.;
    const double reach=cue.Reach*(fore?1.:-.64);
    const double localWater=Ramp((3.65+Cape::LQ::Datum(mount)-mount.Z)/2.9)*(1.-land);
    const double dry=1.-localWater-land;
    // Four contacts staggered around the stride. The final tenth
    // rolls off the toes, then the wrist lifts and leads the return.
    const double cycle=FMath::Fmod(Gait/(2.*PI)+(k%2?.50:0.)+(fore?0.:.39),1.);
    const double recovery=Fit((cycle-.61)/.39,0.,1.);
    const double swing=stand*(cycle<.61?(.305-cycle)*3.28:2.0008*(Ramp(recovery)-.5));
    const double upstep=stand*FMath::Square(FMath::Sin(PI*recovery));
    const double peel=stand*Ramp((cycle-.539)/.091)*(1.-Ramp(recovery/.51));
    const double plant=stand*Ramp((recovery-.45)/.28)*(1.-Ramp((recovery-.73)/.27));
    const bool bearing=cycle<.61||stand<.13;
    // A resting coil moves the hindquarters across the last footprint.
    // Ease the stance lock out before they cross it, not at full recline.
    const bool roost=Mode==ETravel::Coil&&Haven!=EHaven::None;
    const double release=roost?Ramp(CoilTime/.38):0.;
    const double hold=(1.-Ramp(recovery/.21))*land*(1.-release);
    FVector ground=mirror((fore?.118:-.29)+swing,1.518+.24*upstep-.12*inward,0.);
    FVector surface=mount+jointFrame.RotateVector(ground)*BodyScale;
    auto hAt=[land](FVector p){return land>.0001?double(Cape::Height(p.X,p.Y)):p.Z;};
    surface.Z=hAt(surface);
    if(land<.67||Recline>.04||Wrap>.04||recovery>.21||release>=1.)contact.Set=false;
    if(!roost&&land>.66&&bearing&&!contact.Set&&Recline<.04&&Wrap<.04){
       contact.Set=true;contact.At=surface;
       contact.Frame=FRotator(0.,joint.F.Rotation().Yaw+sign*(fore?9.:14.),0.).Quaternion();
    }
    if(contact.Set)surface=FMath::Lerp(surface,contact.At,hold);
    const FVector ex(.31,0,0),ey(0,.31,0);
    FVector normal(hAt(surface-ex)-hAt(surface+ex),hAt(surface-ey)-hAt(surface+ey),0.);
    normal=(normal.GetClampedToMaxSize(.52)+up*.62).GetSafeNormal();
    FVector walkF=joint.F.RotateAngleAxis(sign*(fore?9.:14.),up);
    if(contact.Set)walkF=FMath::Lerp(walkF,contact.Frame.GetForwardVector(),hold);
    FQuat groundFrame=FRotationMatrix::MakeFromXZ(walkF,normal).ToQuat();
    FVector step=surface+normal*BodyScale*(FDragonDigit::Sole+.006+.318*peel+.74*upstep+.13*plant);
    ground=jointFrame.UnrotateVector(step-mount)/BodyScale;
    // Power stroke: shoulder opens, elbow presses out, hand cups back.
    // Recovery: turn the palm edge-on and fold the fingers by the ribs.
    const double beat=t*1.34+(fore?0.:2.36)+(sign>0.?0.:PI);
    const double scull=FMath::Sin(beat),sweep=FMath::Cos(beat);
    const double power=Ramp(.5+.94*scull);
    const double deep=Ramp((.31-mount.Z)/4.);
    const double effort=(.34+.66*stand)*(1.-.79*Surge)*(1.-.26*deep);
    FVector paddle=mirror((fore?-.32:-.96)+effort*((fore?1.21:1.35)*sweep+.31*reach)-.53*Surge,
       1.34+effort*((fore?.86:.66)*scull+.23)+.34*outside,
       -.94+effort*(-.62*scull-.18*sweep)-.39*cue.Reach+.13*deep);
    // Forefeet ride the air and open on the outside of a turn. The
    // hind pair streams behind the hip and folds first at speed.
    double feather=FMath::Sin(.83*t+sign*.71+(fore?0.:2.32));
    double tuck=Fit(Arc.Bank*.92+.72*cue.Gather+.27*Curl+.44*FMath::Max(0.,inward)+
                    .62*Surge+.27*Ramp((Speed-29.)/55.)+.58*cue.Drive,0.,1.);
    FVector sail=mirror((fore?.36:-1.19)+.32*feather+1.2*reach-(fore?1.34:.81)*tuck-.43*inward-.28*cue.Load,
       1.55+.22*feather+.64*outside-.41*tuck+Tuck*(fore?.46:-.25)+.34*cue.Flare,
       (fore?-1.81:-1.38)+.24*feather+.68*tuck+.35*cue.Load+Tuck*(fore?.21:.43)-.24*cue.Reach-.18*outside);
    if(Cape::LQ::Active()&&dry>.01&&Mode==ETravel::Air){
       const double climb=Fit(joint.F.Z,-1.,1.);
       const double dive=Ramp((-climb-.02)/.64);
       const double deploy=Ramp((climb+.09)/.82)*(1.-tuck);
       const double slip=Ramp((Speed-18.)/59.);
       const double fold=Fit(.36+.32*slip+.38*dive+.22*FMath::Max(0.,inward)-.34*outside,0.,1.);
       const double freeArm=(1.-cue.Charge)*(1.-Arc.Bank)*(1.-show);
       // Forelegs reach into a climb, hind claws trail off the hips. In a
       // bank the inner wrist folds and the outer one opens into the turn.
       sail+=mirror((fore?-.72:-.47)*fold+(fore?.54:-.22)*deploy,
                    -.22*fold+.15*outside,
                    (fore?.63:.41)*fold+(fore?.15:-.14)*deploy)*freeArm;
       tuck=Fit(tuck+.26*fold*freeArm,0.,1.);
    }
    sail+=mirror(.73,-.27,.84)*show;
    FVector goal=ground*land+paddle*localWater+sail*dry;
    if(Recline>.001){
       double paw=fore?FMath::Max(0.,-sign*cue.Paw):0.;
       FVector folded=mirror(fore?.864+.28*paw+.56*StretchRest:-1.19,1.54+.088*sign*CoilSide,
                          fore?-.81+.46*paw:-.72);
       goal=FMath::Lerp(goal,folded,Recline);
    }
    if(Wrap>.001){
       bool inside=sign*CoilSide>0.;
       FVector grip=mirror(fore?.64:-.72,inside?1.43:1.18,inside?-.86:-.62);
       goal=FMath::Lerp(goal,grip,Wrap);
    }
    // Give a trailing paw enough room to pass the rib cage. The pad
    // follows the flank tangentially; a planted paw stays on its contact.
    const double radial=FMath::Sqrt(goal.Y*goal.Y+goal.Z*goal.Z);
    const double offset=(fore?1.636:1.484)+.358*localWater-radial;
    const double shift=.5*(offset+FMath::Sqrt(offset*offset+.0073))*(1.-land);
    goal+=FVector(0.,goal.Y,goal.Z).GetSafeNormal(1.e-9,mirror(0.,1.,0.))*shift;
    FVector h=goal-a.Shoulder,dir=h.GetSafeNormal();
    double upper=(a.Elbow-a.Shoulder).Size(),lower=(a.Wrist-a.Elbow).Size();
    double length=Fit(h.Size(),.55,upper+lower-.018);
    FVector pole=mirror(fore?-1.:1.,.48+.34*outside+.71*localWater*power,.06+.29*localWater);
    FVector hinge=(pole-dir*(dir|pole)).GetSafeNormal(1.e-8,FVector::UpVector);
    double span=(upper*upper+length*length-lower*lower)/(2.*length);
    a.End=a.Shoulder+dir*length;
    a.Joint=a.Shoulder+span*dir+FMath::Sqrt(FMath::Max(0.,upper*upper-span*span))*hinge;
    a.Upper=FQuat::FindBetweenNormals((a.Elbow-a.Shoulder).GetSafeNormal(),(a.Joint-a.Shoulder).GetSafeNormal());
    a.Lower=FQuat::FindBetweenNormals((a.Wrist-a.Elbow).GetSafeNormal(),(a.End-a.Joint).GetSafeNormal());
    const double hover=FMath::Sin(1.95*t+sign*.72+(fore?.86:1.89));
    const double skyCurl=Fit((fore?.34:.46)+.16*hover+.38*tuck+.21*cue.Load-.49*cue.Reach-.32*show-.12*outside,0.,.92);
    const double web=Fit(.68-.63*power+.16*deep+.15*Surge,0.,.91);
    const double home=FMath::Max(Recline,Wrap);
    const double toeCurl=Fit(.49*upstep+.13*peel-.17*plant,0.,.45);
    a.Grip=FMath::Lerp(skyCurl*dry+web*localWater+toeCurl*land,.53+.21*Wrap,home);
    const FQuat airPalm=FRotator((fore?-22.:-57.)-36.*tuck+14.*cue.Reach+19.*show+8.*feather,
                sign*(13.+24.*outside+15.*cue.Flare-10.*tuck),sign*(16.*inward-13.-22.*show)).Quaternion();
    const FQuat wetPalm=FRotator(-17.-51.*power-17.*deep+12.*sweep,
                sign*(11.+21.*power+8.*sweep),sign*(-56.*(1.-power)-11.*scull)).Quaternion();
    const FQuat footFrame=jointFrame.Inverse()*groundFrame*
                FRotator(-17.*peel-11.*upstep+31.*plant,0.,sign*11.*upstep).Quaternion();
    const FQuat folded=FRotator(-21.-21.*Wrap,sign*(22.+27.*Wrap),sign*(-19.+20.*Wrap)).Quaternion();
    const FQuat floatPalm=FQuat::Slerp(airPalm,wetPalm,localWater/FMath::Max(.0001,1.-land));
    a.Palm=FQuat::Slerp(FQuat::Slerp(floatPalm,footFrame,land),folded,home);
    const double spread=dry*(.08+.71*cue.Reach+.61*show+.25*outside)+
                        localWater*(-.08+.84*power)+land*(.37-.69*upstep);
    for(int i=0;i<FDragonDigit::Count;++i){
       double ripple=(.069*FMath::Sin(beat-.64*i)+.16*show*FMath::Cos(Clock*4.-i*.81));
       double close=Fit(a.Grip+(1.-land)*ripple+.083*upstep*FMath::Sin(i-.63),0.,1.);
       double lift=-(fore?42.6:39.5)*land*(1.-home)*(1.-.87*upstep)+localWater*(-13.*power);
       const double webbed=i==4?localWater:0.;
       close+=.49*webbed*(1.-close);
       a.Finger[i].Bind(i,sign,fore,close,spread-.88*close+1.171*webbed,lift);
       const double foldedThumb=i==4&&!fore?Bank*dry:0.;
       const double resting=i==4&&fore?Recline:0.;
       if(webbed>.0001||foldedThumb>.0001||resting>.0001){
          // Tuck the opposing digit under the palm during the pull.
          // Mirror the rotation axis, not the angle of the finger hinge.
          const FVector wetAxis=fore?FVector(27.*sign,-27.,14.*sign):FVector(0.,-22.,28.*sign);
          const FVector rotation=wetAxis*webbed+FVector(14.*sign,-25.,11.*sign)*foldedThumb
                                +FVector(15.*sign,-18.,2.*sign)*resting;
          a.Finger[i].Proximal=FQuat(rotation.GetSafeNormal(),FMath::DegreesToRadians(rotation.Size()))*a.Finger[i].Proximal;
       }
    }
    contact.Wrist=mount+jointFrame.RotateVector(a.End)*BodyScale;
    contact.Elbow=mount+jointFrame.RotateVector(a.Joint)*BodyScale;
    contact.Curl=a.Grip;contact.Stroke=power;contact.Stride=cycle;
    contact.Rack=(jointFrame*a.Palm).GetUpVector().Z;
 }
 const FQuat jawRot=FRotator(-FMath::Max(0.,Act.Jaw-.076)*31.,0.,0.).Quaternion();
 const FVector pivot(-.43,0.,-.59);
 // The eye camera and the visible muzzle share a travel frame. Apply
 // the limited neck reach to the drawn skin only. Keep the real joints
 // intact for locomotion, lightning, sound, wake and the exterior views.
 constexpr int neckReach=206;
 const int nearLinks=Ride.Enabled?neckReach:88;
 FPose firstLinks[neckReach+1];
 const bool aboard=InHeadset||(PilotEyes&&View==0);
 const double outsideEye=aboard&&!InHeadset?EyeShoulder():0.;
 const double fitting=aboard?(ResetCamera?
       ((Mode==ETravel::Air||Mode==ETravel::Dive||Mode==ETravel::Swim)?1.:0.):FlightLock):0.;
 if(InHeadset&&Ride.Enabled&&Ride.Valid){
    // The covered links end at the seat. Behind it blend into the travelled
    // spine, preserving the length and tangent at both ends of the blend.
    constexpr int end=FNeckSeat::Link;
    for(int j=0;j<=end;++j)firstLinks[j]=Ride.Cover[j];
    const FVector back=Ride.Cover[end].F;
    for(int j=end+1;j<=nearLinks;j++){
       const double u=double(j-end)/(nearLinks-end);
       const FVector extension=Ride.Socket-back*ArcAt((j-end)*.125);
       firstLinks[j].P=FMath::Lerp(extension,Joints[j].P,Ramp(u));
    }
    for(int j=end+1;j<nearLinks;++j){
       const double u=double(j-end)/(nearLinks-end);
       auto& p=firstLinks[j];
       p.F=(firstLinks[j-1].P-firstLinks[j+1].P).GetSafeNormal(1.e-9,Joints[j].F);
       const FVector hint=FMath::Lerp(Ride.Cover[end].U,Joints[j].U,Ramp(u));
       p.R=(hint^p.F).GetSafeNormal(1.e-9,Joints[j].R);
       p.U=(p.F^p.R).GetSafeNormal(1.e-9,Joints[j].U);
    }
    firstLinks[nearLinks]=Joints[nearLinks];
 }else if(InHeadset){
    // All head vertices share the tracking parent's yaw and fixed offset.
    // Ease the neck back onto the simulated path beyond the skull.
    const FQuat rail=FRotator(0.,Yaw,0.).Quaternion();
    for(int j=0;j<=nearLinks;++j){
       const auto& in=Joints[j];
       auto& localPose=firstLinks[j];
       const double w=Ramp((j-16.)/(nearLinks-16.));
       const FVector root=-rail.GetAxisX()*ArcAt(j*.125);
       localPose.P=FMath::Lerp(root,in.P,w);
       const FQuat bend=FRotationMatrix::MakeFromXZ(in.F,in.U).ToQuat();
       const FQuat frame=FQuat::Slerp(rail,bend,w).GetNormalized();
       localPose.F=frame.GetAxisX();
       localPose.R=frame.GetAxisY();
       localPose.U=frame.GetAxisZ();
    }
 }else if(aboard){
    const auto& root=Joints[0];
    const FQuat course=RiderBasis();
    const auto cap=[](double a){return a/FMath::Sqrt(1.+a*a);};
    const FVector local=course.UnrotateVector(root.P)/BodyScale;
    const FVector sight=course.UnrotateVector(root.F);
    // Preserve the lateral life of the nose, but reserve the vertical
    // range for speed. The seat and its horizon stay independent of both.
    const FVector change(.017*cap(local.X*1.8),.185*cap(2.7*local.Y),.009*cap(3.6*local.Z));
    const FVector socket=course.RotateVector(change)*BodyScale;
    const FRotator gesture(.24*cap(11.*sight.Z),3.32*cap(8.*sight.Y),1.6*cap(5.*course.UnrotateVector(root.R).Z));
    const FQuat skull=FRotationMatrix::MakeFromXZ(root.F,root.U).ToQuat();
    const FQuat drive=(course*gesture.Quaternion()*skull.Inverse()).GetNormalized();
    const FVector axis=FMath::Lerp(root.U,course.GetAxisZ(),fitting);
    const FVector rise=axis*(BodyScale*(NoseLift()-.083*(1.-fitting)));
    for(int j=0;j<=nearLinks;j++){
       const double falloff=1.-Ramp((j-4.)/(nearLinks-4.));
       const double w=fitting*falloff;
       const FQuat trim=FQuat::Slerp(FQuat::Identity,drive,w).GetNormalized();
       const FPose& in=Joints[j];
       auto& outPose=firstLinks[j];
       outPose.P=FMath::Lerp(root.P,socket,w)+trim.RotateVector(in.P-root.P)+rise*falloff;
       outPose.F=trim.RotateVector(in.F);
       outPose.R=trim.RotateVector(in.R);
       outPose.U=trim.RotateVector(in.U);
    }
    if(outsideEye>.00001){
       // Seated view only. At the top of a vertical loop an ordinary
       // half-turn slerp can cut a strip of hide across the near plane.
       // Keep the eye socket rigid. Carry the nearby curve out of frame
       // on the inside of the bank and meet the real spine tangentially.
       const FVector side=Arc.Normal.Z<-.62?-Arc.Normal:Arc.Normal;
       const FVector inset=side*(1.26*outsideEye);
       const FVector rootPos=firstLinks[0].P+inset;
       for(int j=0;j<nearLinks;++j){
          auto& pose=firstLinks[j];
          const double w=Ramp((j-10.)/(nearLinks-10.));
          const double bow=4.*w*(1.-w);
          const FVector projected=FMath::Lerp(rootPos-firstLinks[0].F*ArcAt(j*.125),Joints[j].P,w)
                                 -side*(3.5*bow);
          pose.P=FMath::Lerp(pose.P+inset*(1.-w),projected,outsideEye);
       }
       for(int j=10;j<nearLinks;++j){
          auto& pose=firstLinks[j];
          const FVector tangent=(firstLinks[j-1].P-firstLinks[j+1].P).GetSafeNormal(1.e-9,pose.F);
          const FQuat track=FQuat::FindBetweenNormals(pose.F,tangent);
          const double factor=outsideEye*Ramp((j-10.)/10.)*Ramp((nearLinks-j)/9.);
          const FQuat straighten=FQuat::Slerp(FQuat::Identity,track,factor);
          pose.F=straighten.RotateVector(pose.F);
          pose.R=straighten.RotateVector(pose.R);
          pose.U=straighten.RotateVector(pose.U);
       }
    }
 }
 Mesh->SetWorldLocation((Portable?Head-JadeField::DrawOrigin(Head):Head)*100.);
 const bool partitioned=Portable&&InHeadset&&!Train.IsEmpty();
 if(partitioned&&first&&Mesh->GetNumSections())Mesh->Publish(0,{});
 const int countParts=partitioned?Train.Num():2;
 const FVector eyeFromHead=Ride.Enabled&&Ride.Valid?Ride.Eye:FRotator(0.,Yaw,0.).RotateVector(RiderEye());
 const FVector looking=Lens?Lens->GetForwardVector():FVector::ForwardVector;
 PoseRegions=PoseFaces=PoseVerts=0;
 for(int section=0;section<countParts;++section){
   auto* g=partitioned?&Train[section]:(section==0?&Scales:&Silk);
   if(partitioned){
      // Conservative union of the seated stereo frusta. Sample the actual
      // curved spine so a tail crossing in front of the rider reappears.
      bool visible=first||g->LowLink<12||!Lens;
      const double rad=double(g->Radial)*BodyScale+(Ride.Enabled?.66:.27);
      for(int j=g->LowLink;j<=g->HighLink&&!visible;j+=4){
         const FVector p=(j<=nearLinks?firstLinks[j].P:Joints[j].P)-eyeFromHead;
         const double depth=p|looking;
         visible=depth+1.22*rad>.2588*p.Size();
      }
      if(first)g->Shown=true;
      if(visible!=g->Shown){Mesh->ShowBatch(section,visible);g->Shown=visible;}
      if(!visible)continue;
      PoseRegions++;PoseVerts+=g->Bind.Num();PoseFaces+=g->Indices.Num()/3;
   }
   const int blocks=(g->Bind.Num()+2047)/2048;
   FFlightPose pose;
   TArray<FBox> extents;
   if(!first){
      pose=Mesh->AcquirePose(section,g->Bind.Num());
      if(section==1&&!Portable)pose.MotionUV.SetNumUninitialized(g->Bind.Num());
      extents.SetNumUninitialized(blocks);
   }
   ParallelFor(blocks,[&](int block){
    FBox limits(ForceInit);
    int lastV=FMath::Min((block+1)*2048,g->Bind.Num());
    for(int i=block*2048;i<lastV;i++){
       const auto& b=g->Bind[i];
       int j=int(b.Distance);
       const FPose* links=aboard&&j<nearLinks?firstLinks:Joints.GetData();
       const auto &a=links[j],&q=links[j+1];
       double u=b.Distance-j;
       const FVector x=a.F+(q.F-a.F)*u,y=a.R+(q.R-a.R)*u,z=a.U+(q.U-a.U)*u;
       auto orient=[&](const FVector3f& v){return x*v.X+y*v.Y+z*v.Z;};
       FVector3f v=b.Local;
       FVector normal(b.Normal), tangent(b.Tangent);
       if(b.Control==LongWhisker){
          // Signed stabilizer action. Rotate around the attachment, not
          // the eye. A whole cross-section follows the same bend and keeps
          // its normals. The long aft curve trails the front of the spring.
          const int side=v.Y>0.f?1:0;
          const double sign=side?1.:-1.;
          const auto& feeler=Feelers[side];
          const double s=g->UV[i].Y;
          const double rootWeight=Ramp(s/.163);
          const double tailWeight=Ramp((s-.17)/.66);
          const double lift=InHeadset?(Ride.Enabled?.6*FMath::Lerp(feeler.Lift,feeler.Trail,tailWeight):0.):FMath::Lerp(feeler.Lift,feeler.Trail,tailWeight);
          const double trim=InHeadset?-.71+.41*lift:aboard?-.47+.79*lift*(1.34-.34*lift):-.108+.385*lift;
          const double sweep=InHeadset?.32-.11*lift:aboard?.132*(1.-lift):.068*(1.-lift);
          const FQuat pivotRoll(FVector::ForwardVector,sign*rootWeight*trim*(1.-.74*tailWeight));
          const FQuat pivotYaw(FVector::UpVector,sign*rootWeight*sweep*(1.-tailWeight));
          const FQuat bend=pivotYaw*pivotRoll;
          // Root of the vibrissa after RefineProfile, in skull metres.
          const FVector anchor(3.017421918,sign*0.349584961,-0.616142258);
          v=FVector3f(anchor+bend.RotateVector(FVector(v)-anchor));
          normal=bend.RotateVector(normal);
          tangent=bend.RotateVector(tangent);
       }else if(b.Control>=FDragonDigit::Carpal&&b.Control<FDragonDigit::Carpal+4){
          // The long spurs and streamers are seated in the radius.
          // Skin the root rather than accidentally weighting their tips
          // to the upper arm or the palm when the leg folds back.
          const auto& arm=arms[b.Control-FDragonDigit::Carpal];
          v=FVector3f(arm.Joint+arm.Lower.RotateVector(FVector(v)-arm.Elbow));
          normal=arm.Lower.RotateVector(normal);
          tangent=arm.Lower.RotateVector(tangent);
       }else if(b.Control>=FDragonDigit::First){
          int code=b.Control-FDragonDigit::First;
          const bool digit=b.Control<FDragonDigit::Palm;
          const auto& arm=arms[digit?code/FDragonDigit::Count:int(b.Control)-FDragonDigit::Palm];
          FVector offset=FVector(v)-arm.Wrist;
          if(digit)arm.Finger[code%FDragonDigit::Count].Bend(offset,normal,tangent,b.Motion<0.f);
          v=FVector3f(arm.End+arm.Palm.RotateVector(offset));
          normal=arm.Palm.RotateVector(normal);
          tangent=arm.Palm.RotateVector(tangent);
       }else if(b.Control==2||b.Control==3){
          auto& arm=arms[(b.Control==3?2:0)+(v.Y>0?1:0)];
          FVector limb(v);
          arm.Skin(limb,normal,tangent);
          v=FVector3f(limb);
       }else if(b.Control==4){
          // A short cheek web slides with the mandible, sealing the hinge
          // on a sustained roar. All teeth and beard roots remain rigid.
          const double weight=b.Motion<0.f?FMath::Clamp(-double(b.Motion)-1.,0.,1.):1.;
          v=FVector3f(FMath::Lerp(FVector(v),pivot+jawRot.RotateVector(FVector(v)-pivot),weight));
          normal=FMath::Lerp(normal,jawRot.RotateVector(normal),weight);
          tangent=FMath::Lerp(tangent,jawRot.RotateVector(tangent),weight);
       }else if(b.Control==5||b.Control==7){
          double eye=(FMath::Abs(double(v.Y))-FDragonEye::Center)/FDragonEye::Half;
          double crease=FDragonEye::Line(eye);
          // Negative motion marks the fraction of the lid that slides.
          // Its outer rim stays attached to the bone through the blink.
          double blink=Act.Blink*(b.Control==7?-b.Motion:1.);
          v.Z=float(crease+(v.Z-crease)*(1.-blink));
          if(b.Control==7)v.X+=float(.056*blink*FMath::Max(0.,1.-eye*eye));
       }else if(b.Control==6){
          double drag=Ramp((-v.X-.54)/1.39);
          v.Z+=float(drag*(.23*Act.Live.Flare-.32*Surge+.083*FMath::Sin(Clock*2.57+v.Y)));
          v.Y+=float(drag*.13*Act.Whisker);
       }
       // The hard shafts bend without shearing. Surrounding silk retains
       // its independent drift behind the last articulated vertebra.
       if(b.Quill){
          const auto& ring=Quills[b.Quill-1];
          const FVector offset=FVector(v)+FVector(SkinSpan()-SkinAt(b.Distance*.125),0.,0.)-ring.Rest;
          v=FVector3f(FVector(v)+(ring.Center-ring.Rest)+ring.Frame.RotateVector(offset)-offset);
          normal=ring.Frame.RotateVector(normal);
          tangent=ring.Frame.RotateVector(tangent);
       }else if(b.Distance>Links-1.f&&v.X<0.f){
          float span=-v.X;
          if(span>4.35f&&section==1)v.X+=firm*(span-4.35f)*.62f;
          v.Y*=1.f-.72f*firm;v.Z*=1.f-firm*.80f;
          // A phase multiplied by the live swim blend jumps many whole
          // turns late in a run. Tail silk follows the same clock as the spine.
          float phase=riverWave27?float(t*.851)-span*.224f:float(t*(2.58+Swim)+Phase*.53)-span*.89f;
          float weight=(riverWave27?.38f:1.f)*(1.f-firm)*span*span/(span+2.f);
          v.Y+=weight*(.206f*FMath::Sin(phase)-.126f*float(Lean/55.));
          v.Z+=weight*(.21f*FMath::Cos(phase*.83f)+.064f*float(Surge));
       }
       if(InHeadset&&j<16&&b.Control!=LongWhisker){
          v=b.Local;normal=FVector(b.Normal);tangent=FVector(b.Tangent);
       }
       if(b.Motion>.00001f&&b.Control!=LongWhisker&&(!InHeadset||j>=32)){
          const bool streamers=riverWave27&&b.Distance>Links-2.f;
          float f=streamers?float(t*.886+b.Local.X*.38-b.Distance*.123)+b.Local.Y*.44f:
              float(t*1.96+b.Local.X*.96-b.Distance*.123)+b.Local.Y*.44f;
          const float drag=b.Motion*(b.Distance>Links-1.f?1.f-firm:1.f)*(streamers?.42f:1.f);
          v.Y+=drag*(-.76f*float(Lean/55.)+float(1.07*Act.Whisker)+.66f*FMath::Sin(f)+.21f*FMath::Cos(float(t)+b.Local.Z));
          v.Z+=drag*(.56f*FMath::Cos(f*.82f+b.Local.Z)+.26f*Surge+float(.82*Act.Droop+.45*Act.Live.Flare));
       }
       // Part the crest around the rider. This is applied only to the
       // first few metres of rendered hair, not the anatomical joint path.
       if(InHeadset&&j<(Ride.Enabled?FNeckSeat::Link+18:62)&&v.Z>1.02f){
          const double anchor=v.X-b.Distance*.125;
          const double centre=1.-Ramp((FMath::Abs(v.Y)-.70)/.76);
          const double reach=Ramp((anchor+(Ride.Enabled?7.9:6.9))/2.4)*Ramp((1.36-anchor)/1.57);
          const double tuck=centre*reach;
          v.Z=float(1.02+(v.Z-1.02)*(1.-.895*tuck));
       }
       const FVector current=(a.P+(q.P-a.P)*u+orient(v)*BodyScale)*100.;
       // The primitive carries the translation. History needs only the
       // change within that frame, including bending of individual locks.
       if(!first&&section==1&&!Portable)pose.SetMotion(i,g->UV[i],g->Position[i]-current);
       g->Position[i]=current;
       const auto n=orient(FVector3f(normal)).GetSafeNormal();
       const auto rawT=orient(FVector3f(tangent));
       const auto tx=(rawT-n*(n|rawT)).GetSafeNormal(1.e-10,x);
       if(first){
          g->Normal[i]=n;
          g->Tangent[i]=FProcMeshTangent(tx,false);
       }else{
          pose.Set(i,g->Position[i],tx,n);
          limits+=g->Position[i];
       }
    }
    if(!first)extents[block]=limits;
   });
   if(first){
      if(Portable){
         // The mobile shaders sample UV0 only. Extra motion coordinates
         // would waste a third dynamic vertex upload for every mane vertex.
         Mesh->Publish(section,UFlightMeshComponent::Prepare(g->Position,g->Indices,g->Normal,g->UV,g->Color,g->Tangent));
      }else if(section==0){
         // Static rest coordinates in metres for pores, enamel and keratin.
         // Keep unit U separate from the material selector. Float precision
         // preserves even the millimetre-scale details on oblique apertures
         // and the final, very narrow rings of the claws. Uploaded only once.
         UFlightMeshComponent::UVList xy,zu;
         xy.Reserve(g->Bind.Num());zu.Reserve(g->Bind.Num());
         for(int k=0;k<g->Bind.Num();++k){
            const auto& b=g->Bind[k];
            const double station=b.Distance*.125;
            const double restX=b.Local.X+(b.Control<=1&&station>0.?
                (station>.5*Length?Length:0.)-station:0.);
            const double tag=g->UV[k].X;
            xy.Emplace(restX,b.Local.Y);
            zu.Emplace(b.Local.Z,tag-4.*FMath::FloorToDouble(tag*.25));
         }
         Mesh->Publish(section,UFlightMeshComponent::Prepare(g->Position,g->Indices,g->Normal,g->UV,g->Color,g->Tangent,&xy,&zu,true));
      }else{
         UFlightMeshComponent::UVList zero;
         zero.Init(FVector2D::ZeroVector,g->Bind.Num());
         Mesh->Publish(section,UFlightMeshComponent::Prepare(g->Position,g->Indices,g->Normal,g->UV,g->Color,g->Tangent,&zero,&zero));
      }
      g->Normal.Empty();g->Tangent.Empty();
   }else{
      for(const auto& box:extents)pose.Box+=box;
      Mesh->Deform(section,MoveTemp(pose));
   }
 }
}



void FCloudDragon::Cut(int angle){
 PilotEyes=StartInEyes&&angle==0;EyePan=EyeLift=0.;
 SkyLooking=false;SkyLook=SolarFocus=0.;
 ViewEase=0.;View=angle; FlankYaw=Yaw; ViewYaw=Yaw;ViewPitch=Tilt;Zoom=1.;Orbit=0;Elevation=0;ResetCamera=true;
}
// The large deep ledges are generated with the local reef. Their bounds
// travel with those same streamed tiles and never outlive a tile replacement.
double FCloudDragon::LensFloor(const FVector& p)const{
 if(Cape::LQ::Active()&&Cape::LQ::Grotto::Tunnel(p))return Cape::LQ::Grotto::Platform(p.X,p.Y);
 const double ground=Cape::Height(p.X,p.Y);
 if(Cape::LQ::Active()){
    double low,roof;
    if(Cape::LQ::Hollows::Hit(p.X,p.Y,low,roof)&&p.Z>(low+roof)*.5)return FMath::Max(ground,roof);
 }
 const double sheet=Cape::LQ::Datum(p);
 if(Cape::LQ::Active()?p.Z>sheet+.6:(p.Z>-38.||ground>-36.))return ground;
 double high=ground;
 for(const auto& tile:SubseaBanks)for(const FBox& box:tile){
    if(p.X<box.Min.X||p.X>box.Max.X||p.Y<box.Min.Y||p.Y>box.Max.Y||p.Z-sheet>box.Max.Z+4.5)continue;
    const auto r=box.GetExtent(),q=p-FVector(0.,0.,sheet)-box.GetCenter();
    const double s=FMath::Square(q.X/r.X)+FMath::Square(q.Y/r.Y);
    // An outer shoulder eases in the obstruction before the eye reaches it.
    if(s<1.)high=FMath::Max(high,FMath::Lerp(ground,sheet+box.Max.Z,Ramp((1.-s)/.64)));
 }
 return high;
}
// Hold I in space to look back without turning the animal or changing
// its orbital velocity. Frame the actual sphere at the viewport aspect.
void FCloudDragon::FrameHome(FVector& eye,FQuat& frame,double& fov)const{
 if(PlanetFocus<=.0001||View!=0||Head.Z<=100000.)return;
 const double w=Ramp(PlanetFocus);
 int32 width=0,height=0;
 if(auto* pc=Lens->GetWorld()->GetFirstPlayerController())pc->GetViewportSize(width,height);
 const double aspect=height>0&&!Lens->bConstrainAspectRatio?double(width)/height:double(Lens->AspectRatio);
 const double angular=FMath::Asin(Cape::WorldRadius/(Cape::WorldRadius+Head.Z));
 const double fit=2.*FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(angular)*FMath::Max(1.,aspect)/.826));
 // The orbital basis already transports local down to the planet centre.
 // Move off the spine so even a radial climb leaves the disc unobscured.
 const FVector across=FRotator(0.,ObserverYaw+90.,0.).Vector();
 eye=FMath::Lerp(eye,Head+across*12.8+FVector::UpVector*3.4,w);
 const FQuat down=FRotator(-89.98,ObserverYaw,0.).Quaternion();
 frame=FQuat::Slerp(frame,down,w).GetNormalized();
 fov=FMath::Lerp(fov,Fit(fit,12.,88.),w);
}

void FCloudDragon::Camera(double dt,bool snap){
 snap|=ResetCamera;ResetCamera=false;
 auto toward=[&](double a,double b,double speed){
    return snap?b:a+FMath::UnwindDegrees(b-a)*(1.-FMath::Exp(-speed*dt));
 };
 // Leave the shoulder camera alone. The other two views have room to see
 // the tip and its wake without a camera cut when the player releases boost.
 TrailView=E(TrailView,Mode==ETravel::Air&&!Glide?Ramp((Speed-(MaxRun-53.))/53.):0.,Speed>MaxRun-24.?3.35:1.40,dt);
 // Keep the long axis of a fast dive in view. The normal flat skim boom
 // returns smoothly as the head levels out underwater.
 const double plunging=Ramp((-Tilt-17.)/20.)*Ramp((Speed-11.)/47.);
 const double datum=Cape::LQ::Datum(Head);
 const double nearWater=Ramp((17.+datum-Head.Z)/12.);
 const double deep=Ramp((1.+datum-Head.Z)/6.);
 const double bend=Fit(TurnRate/67.,-1.,1.);
 ViewYaw=toward(ViewYaw,Yaw+3.5*bend,8.8);
 // Buoyancy drives the spine. Sight continues to track the last input,
 // including while the surface solver flattens the physical trajectory.
 const bool wetView=(Glide||Mode==ETravel::Swim||Mode==ETravel::Dive||Mode==ETravel::Approach)&&!Arc.Flying;
 WaterLook=snap?double(wetView):E(WaterLook,wetView?1.:0.,6.8,dt);
 WaterSight=snap?LookPitch:E(WaterSight,LookPitch,11.4,dt);
 const double pilotPitch=FMath::Lerp(Tilt,WaterSight,WaterLook);
 const double freePitch=E(ViewPitch,pilotPitch,4.85,dt);
 const double pitchStep=dt*FMath::Lerp(460.,58.,Ramp((Head.Z-550.)/1900.));
 ViewPitch=snap?pilotPitch:ViewPitch+Fit(freePitch-ViewPitch,-pitchStep,pitchStep);
 double tilt=ViewPitch*FMath::Lerp(View==0?.82:.25,View==0?.28:.08,nearWater*(1.-plunging));
 // At altitude, the shoulder follows the pilot. The side camera and
 // downward survey camera are separate, deliberate choices.
 const double leaving=Ramp((Head.Z-2150.)/5620.);
 const double outer=SpacePath.Remote?1.:Ramp((Head.Z-7200.)/10300.);
 const double overview=View==0?leaving:View<=2?(SpacePath.Remote?1.:Ramp((Head.Z-10400.)/22500.)):0.;
 const double lock=SpacePath.Remote?1.:Ramp((Head.Z-11000.)/11700.);
 const double dip=FMath::RadiansToDegrees(FMath::Acos(Cape::WorldRadius/(Cape::WorldRadius+FMath::Max(0.,Head.Z))));
 const double distant=Ramp((Head.Z-3000000.)/10300000.);
 auto& sky=SpacePath;
 const double bearingDelta=FMath::UnwindDegrees(ViewYaw-ObserverYaw);
 // Transport yaw even near vertical, where forward.XY has no bearing.
 if(Head.Z<2150.||snap)ObserverYaw=ViewYaw;
 else ObserverYaw+=Fit(bearingDelta*(1.-FMath::Exp(-6.5*dt)),-86.*dt,86.*dt);
 const double bearing=ObserverYaw;
 const double steep=Ramp((FMath::Abs(ViewPitch)-3.)/62.);
 const double shoulderDip=FMath::Min(dip+.85,15.)*(1.-steep);
 const double flying=Fit(ViewPitch*(.83-.035*steep)-shoulderDip-1.7,-73.,72.);
 const double launch=FMath::Lerp(-10.-dip,ViewPitch*.72-4.,.44);
 const double shoulder=FMath::Lerp(launch,flying,outer);
 const double sidePitch=FMath::Lerp(-dip-3.,-87.65,distant);
 const double orbitPitch=View==1?sidePitch:View==2?-86.-3.*distant:shoulder;
 double azimuth=bearing+overview*(View==1?56.:View==2?-12.:10.+3.5*bend);
 tilt=FMath::Lerp(tilt,orbitPitch,overview);
 FRotator track(tilt,azimuth,0.);
 double horizonRoll=0.;
 // Maintain a continuous view across RMB down/up, including when the
 // pilot holds E or X. A/D under free look turns the dragon separately.
 if(View==0&&MoonFocus>0.){
    track.Yaw+=MoonFocus*FMath::UnwindDegrees(ViewYaw+MoonPan-track.Yaw);
    track.Pitch=FMath::Lerp(track.Pitch,Fit(sky.MoonBearing.Pitch-4.,-88.,88.),MoonFocus);
 }
 if(lock>0.&&View<=2){
    const double ease=Ramp(SkyLook);
    track.Yaw+=ease*FMath::UnwindDegrees(FreeYaw-track.Yaw);
    track.Pitch=FMath::Lerp(track.Pitch,FreePitch,ease);
    if(!sky.ObserverSet||snap){
        sky.CameraPitch=track.Pitch;
        sky.CameraYaw=track.Yaw;
    }
    const double rate=SkyLooking?13.:ViewEase>0.?14.:8.;
    const double cap=(SkyLooking?174.:76.)*dt;
    double dy=FMath::UnwindDegrees(track.Yaw-sky.CameraYaw);
    sky.CameraYaw+=Fit(dy*(1.-FMath::Exp(-rate*dt)),-cap,cap);
    sky.CameraPitch+=Fit((track.Pitch-sky.CameraPitch)*(1.-FMath::Exp(-rate*dt)),-cap,cap);
    track.Pitch=FMath::Lerp(track.Pitch,sky.CameraPitch,lock);
    track.Yaw+=FMath::UnwindDegrees(sky.CameraYaw-track.Yaw)*lock;
 }
 sky.ObserverSet=lock>0.&&View<=2;
 auto F=track.Vector(),R=FRotationMatrix(track).GetUnitAxis(EAxis::Y);
 const FVector Z=FVector::UpVector;
 auto U=FRotationMatrix(track).GetUnitAxis(EAxis::Z);
 FVector anchor=Head, delta,aim;
 double fov=68.;
 switch(View){
    case 1:{
     anchor=Head+Joints[144].P*.72;
     // Raise the chase boom continuously above the clouds. Keep room
     // to look down into the channels without pitching the dragon directly at them.
     double overlook=Ramp((Head.Z-(Cape::CloudGate+1550.))/2550.)*Ramp((27.-ViewPitch)/37.);
     delta=-F*(75.-13.*overlook+38.*TrailView)+R*(15.2+15.*TrailView)+U*(16.-11.5*nearWater+33.*overlook+7.*TrailView);
     aim=anchor+F*3.6+Z*(3.8-3.2*nearWater);break;
    }
    case 2:{
     FVector chord=Joints[10].P-Joints[Links-96].P;
     double change=FMath::UnwindDegrees(chord.Rotation().Yaw-FlankYaw);
     if(Mode!=ETravel::Coil&&chord.Size2D()>24.)FlankYaw+=Fit(change*2.6,-41.,41.)*dt;
     auto ahead=FRotator(0.,FlankYaw,0).Vector();
     double high=FMath::Max(FMath::Max(Curl,Ramp((Length-2.-chord.Size2D()/BodyScale)/23.)*(1.-Swim)*(1.-Foot)),Fit(FMath::Abs(TurnRate)/132.,0.,1.)*(1.-Swim)*(1.-Foot));
     anchor+=Joints[Links/2-23].P*.44+(Joints[6].P+Joints[Links-25].P)*.28;
     anchor-=ahead*(33.*TrailView);
     delta=(Z^ahead)*(75.9+61.*TrailView)+ahead*(9.2-45.*TrailView)+Z*(4.15+high*29.+9.*TrailView);
     aim=anchor+ahead*.72;fov=64;break;
    }
    case 4:{
     const auto& skull=Joints[0];
     anchor=Head+skull.P+skull.F*.47+skull.U*.34;
     aim=anchor;
     delta=skull.F*19.4+skull.U*4.51;
     fov=41.;break;
    }
    case 3:
     anchor+=Z*.32;
     delta=F*7.87+R*9.33+Z*1.27;
     aim=anchor-F*.59+Z*.08;
     fov=54;break;
    default:
     delta=-F*(14.1+1.85*FMath::Abs(bend))+R*(7.12-1.04*bend)+U*(4.43-.9*nearWater);
     aim=Head+F*9.7+U*(1.96-1.44*nearWater)+R*(2.56*bend);
     fov=71.8+2.7*FMath::Abs(bend)+2.1*Surge+4.45*Ramp((Speed-146.)/193.);break;
 }
 if(BodyScale<1.){
    const double close=FMath::Lerp(View==0?.53:.78,0.,Ramp((Head.Z-2900.)/8700.));
    delta*=FMath::Lerp(1.,BodyScale,close);
    if(View!=2)aim=anchor+(aim-anchor)*FMath::Lerp(1.,BodyScale,close);
 }
 // Keep a consistent boom around the head. No independent above/below
 // clamp, forced pitch switch, or change of camera at the waterline.
 double level=nearWater*(1.-.94*plunging)*Ramp(1.-(FMath::Abs(Orbit)+FMath::Abs(Elevation))/53.);
 double lift=View==0?3.25-1.66*deep:View==3?1.62:4.12-2.52*deep;
 if(View==2){
    // Keep both ends of the spine in frame when one is still under water.
    const double middle=.5*(Joints[8].P.Z+Joints[Links-28].P.Z);
    lift+=.42*middle;
    anchor.Z=FMath::Lerp(anchor.Z,Head.Z+.55*middle,level);
 }else if(View!=0)anchor.Z=FMath::Lerp(anchor.Z,Head.Z,level);
 delta.Z=FMath::Lerp(delta.Z,lift,level);
 aim.Z=FMath::Lerp(aim.Z,Head.Z+(View==0?.88+tilt*.124:View==2?.5*(Joints[8].P.Z+Joints[Links-28].P.Z):.22),level);
 if(View==0&&ForestBlend>.001&&Mode==ETravel::Air&&!Glide&&!Storm.Busy()&&!Arc.Flying){
    const double wood=Ramp(ForestBlend/.93)*(1.-Ramp((FMath::Abs(Orbit)+FMath::Abs(Elevation))/55.))*(1.-plunging);
    // Re-centre without a cut, retaining enough height to see the turn
    // above the antlers. Use a point slightly down the animated cervical chain.
    const FVector neck=-F*(55.*.125*BodyScale);
    const FVector inTrees=-F*(14.85+.4*FMath::Abs(bend))+R*(4.48-.73*bend)+U*4.77;
    delta=FMath::Lerp(delta,inTrees,wood);
    aim=FMath::Lerp(aim,Head+F*4.6+U*.28+R*(1.46*bend)+neck*.15,wood);
    fov+=4.25*wood;
 }
 if(View==0&&Cape::LQ::Active()&&Swim>.001){
    // See the banks and the wake over the shoulder. Follow the same
    // continuous spring when the lens crosses the surface.
    const double river=Swim*level*(1.-deep)*Ramp((Head.X+4700.)/350.)*Ramp((16100.-Head.X)/360.)*
       FMath::Max(Ramp((Head.X-1440.)/480.),Ramp((-Head.Y-1240.)/310.));
    delta+=(-F*6.4+R*2.7+Z*2.83)*river;
    aim+=Z*1.54*river;
    fov+=2.1*river;
 }
 if(View==0&&(Storm.Pull>.0001||Storm.Burst>.0001)){
    const double pan=Storm.Pull,blast=Storm.Burst;
    const double stage=Storm.FromRest?.72:1.;
    // Move out on the existing shoulder and lead along the launch axis.
    // The player's horizon stays upright through the dragon's roll.
    delta=FMath::Lerp(delta,-F*(36.*stage)+R*(26.4*stage)+U*(9.1-5.1*nearWater),pan);
    aim=FMath::Lerp(aim,Head-F*11.3+U*(.67-4.15*double(Storm.FromRest)),pan);
    delta-=F*(4.95*blast);
    aim+=F*(4.6*blast);
    fov+=-4.6*pan+10.2*blast+3.1*Ramp((Speed-140.)/240.);
 }else if(View==2){
    // On an entry the middle of a long spine can still be 25m above
    // water. Move the boom along the body instead of watching the tail
    // from the air for the rest of the descent.
    const double follow=Ramp((datum-Head.Z-1.55)/6.18);
    const FVector side=FVector::UpVector^FRotator(0.,FlankYaw,0.).Vector();
    const FVector lead=Head+FVector(Joints[96].P.X,Joints[96].P.Y,0.);
    anchor=FMath::Lerp(anchor,lead,follow);
    delta=FMath::Lerp(delta,side*31.+Z*1.75,follow);
    aim=FMath::Lerp(aim,lead+Z*1.15,follow);
    double nearPose=Storm.Pull*(1.-.94*Storm.Burst);
    delta*=1.-.245*nearPose;
    fov+=4.*Storm.Burst-3.5*nearPose;
 }
 double blend=View==4?0.:Ramp(CamBlend);
 if(blend>0.){
    FVector centre=Head-FRotator(0.,Yaw,0).Vector()*1.4-Z*6.24;
    anchor=FMath::Lerp(anchor,centre,blend);
    aim=FMath::Lerp(aim,centre,blend);
    auto dir=delta.Rotation();
    dir.Yaw+=blend*FMath::UnwindDegrees(ViewYaw+CoilSide*(47.+6.8*FMath::Sin(.36*CoilTime))-dir.Yaw);
    dir.Pitch=FMath::Lerp(double(dir.Pitch),30.,blend);
    delta=dir.Vector()*FMath::Lerp(delta.Size(),34.7+1.45*FMath::Cos(.47*CoilTime),blend);
    fov=FMath::Lerp(fov,63.,blend);
 }
 HavenCamera(anchor,aim,delta,fov);
 if(Arc.Flying&&!Arc.Charged&&View==0){
    // Keep the selected shoulder and a stable horizon throughout the tap.
    const double clear=Ramp((Arc.Elapsed-.06)/.64)*(1.-Ramp((Arc.Elapsed-1.27)/.30));
    delta*=1.+.26*clear;
    fov+=5.*clear;
    aim-=Z*(clear*1.8);
 }
 if(overview>0.&&(!Cape::LQ::Active()||View!=0)){
    const double wide=SpacePath.Remote?1.:Ramp((Head.Z-5100.)/13200.);
    // Frame the plume as soon as the player can see the island chart.
    // Allow for perspective when the trailing half is closer than the head.
    const double margin=10.*(1.-Ramp((Head.Z-31500.)/48000.));
    const double shoulderView=View==0?lock*(1.-Ramp(SkyLook))*(1.-MoonFocus):0.;
    const double divergence=1.-Fit(F|FRotator(Tilt,Yaw,0.).Vector(),0.,1.);
    const double range=View==1?129.:View==2?116.:FMath::Lerp(42.+6.*Surge+25.*leaving,110.+3.*Surge+margin-12.*shoulderView*(1.-Ramp(divergence*4.)),wide)+10.*MoonFocus;
    const double side=View==1?.40:View==2?.23:.288+.042*FMath::Sin(.73*Clock);
    const double rise=View==1?.24:View==2?.21:.166+.019*FMath::Sin(.92*Clock);
    // Let the head lead the turn in frame instead of pinning the snout.
    const FVector travel=(Joints[0].P-Joints[132].P).GetSafeNormal(1.e-7,FRotator(Tilt,Yaw,0.).Vector());
    const double motion=lock*Ramp(Speed/80.)*(1.-MoonFocus);
    const FVector offset=R*(range*(FMath::Lerp(side,.10-.113*shoulderView,wide)-.082*motion*(travel|R)))
        +U*(range*(FMath::Lerp(rise,.011+(.037+.010*FMath::Sign(ViewPitch)*steep)*shoulderView,wide)-.033*motion*(travel|U)));
    const FVector middle=Joints[Links/2].P*.24+Joints[Links-8].P*.385;
    const FVector pivot=Head+FMath::Lerp(Joints[View==0?135:238].P*.68,middle,wide);
    anchor=FMath::Lerp(anchor,pivot,overview);
    delta=FMath::Lerp(delta,-F*range+offset,overview);
    aim=FMath::Lerp(aim,pivot+offset+F*3.8,overview);
    fov=FMath::Lerp(fov,View==1?79.-9.*distant:View==2?69.-3.*distant:76.-7.*MoonFocus+3.*distant,overview);
 }
 if(Arc.Cam>0.)SliceCamera(anchor,aim,delta,fov);
 // Keep the travel camera within the familiar over-shoulder reach even
 // when the forest opens out, the swimmer surfaces or the planet recedes.
 const bool rider=Cape::LQ::Active()&&View==0;
 const double skill=FMath::Max(Arc.Cam,Storm.Pull);
 if(rider)FlightFraming(delta,aim,fov,track,dt,snap);
 // Only the dedicated sun lens trades distance for focal length. Match
 // projected head size as the observer resolves the photosphere. The
 // normal chase and first-person lens keep their original travel limits.
 const double telescope=rider&&!PilotEyes?Ramp((SolarFocus-.24)/.76)*overview*(1.-Ramp(skill)):0.;
 const double maxReach=15.15+8.35*telescope+FMath::Max(64.*Ramp(Storm.Pull),122.*Arc.Cam)+5.15*Flow.OpenLens+6.5*Flow.WideLens
                         +15.*Flow.Camera+20.*blend+22.*HomeCam;
 if(rider&&overview>.0){
    // Solar tracking keeps the head a little below the photosphere.
    // Let the crest, horns and moving whiskers cross the light naturally.
    const double against=Ramp(SolarFocus);
    const FVector nearArm=FMath::Lerp(-F*13.17+R*4.21+U*3.28,-F*(14.25+8.19*telescope)+R*.85+U*2.24,against);
    const double photoFov=2.*FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(FMath::DegreesToRadians(28.75))/(1.+.575*telescope)));
    fov=FMath::Lerp(fov,photoFov,against);
    delta=FMath::Lerp(delta,nearArm,overview*(1.-Ramp(skill)));
    aim=FMath::Lerp(aim,Head+nearArm+F*24.,overview);
 }
 FRotator offset=delta.Rotation();
 offset.Yaw+=Orbit; offset.Pitch=Fit(offset.Pitch+Elevation,-81.-8.95*lock,81.+7.*overview+1.95*lock);
 FVector goal=anchor+offset.Vector()*(delta.Size()*Zoom);
 if(View==0)aim=FMath::Lerp(aim,anchor+Z*.36,Ramp((FMath::Abs(Orbit)+FMath::Abs(Elevation))*.02));
 if(ViewEase>0.){
    const FVector idealBeforeCut=goal-Head;
    if(ViewEase>=.999&&OrbitCut){
        const double degrees=FMath::RadiansToDegrees(ViewFrame.AngularDistance(track.Quaternion()));
        ViewSpan=Fit(degrees/29.,1.25,5.8);
    }
    ViewEase=FMath::Max(0.,ViewEase-dt/FMath::Lerp(1.12,ViewSpan,lock));
    const double t=Ramp(1.-ViewEase);
    const FRotator start=ViewStart.Rotation(),end=(goal-Head).Rotation();
    FRotator sweep=FMath::Lerp(start,end,t);
    const double carried=start.Yaw+FMath::UnwindDegrees(Yaw-ViewHeading);
    sweep.Yaw=carried+t*FMath::UnwindDegrees(end.Yaw-carried);
    goal=Head+sweep.Vector()*FMath::Lerp(ViewStart.Size(),(goal-Head).Size(),t);
    aim=FMath::Lerp(Head+ViewTarget.RotateAngleAxis(Yaw-ViewHeading,Z),aim,t);
    anchor=FMath::Lerp(Head,anchor,t);
    if(lock>0.&&View<=2&&OrbitCut){
       // Orbit the boom with the same shortest quaternion arc as the lens.
       const FQuat finish=track.Quaternion();
       const FQuat q=FQuat::Slerp(ViewFrame,finish,t).GetNormalized();
       const FVector src=ViewFrame.UnrotateVector(ViewStart);
       const FVector dst=finish.UnrotateVector(idealBeforeCut);
       goal=FMath::Lerp(goal,Head+q.RotateVector(FMath::Lerp(src,dst,t)),lock);
    }
 }
 if(rider)goal=Head+(goal-Head).GetClampedToMaxSize(maxReach);
 // Shorten along the ray gradually when a shore obstructs the camera.
 double shorten=1.;
 for(int i=3;i<=16;i++){
   double s=i/16.;
   auto p=FMath::Lerp(anchor,goal,s);
   double floor=LensFloor(p);
   if(nearWater<.05&&Foot<.03&&HomeCam<.2)floor=Ground(p.X,p.Y);
   double obstacle=Ramp((floor+1.15-p.Z)/1.74);
   if((Cape::LQ::Active()||JadeField::Island())&&Cape::LQ::Grotto::Under(p)){
      obstacle=FMath::Max(obstacle,Ramp((p-Cape::LQ::Grotto::Constrain(p,1.2)).Size()/1.8));
   }
   shorten=FMath::Min(shorten,FMath::Lerp(1.,FMath::Max(.29,s-.09),obstacle));
 }
 goal=FMath::Lerp(anchor,goal,shorten);
 const FVector ideal=goal-Head;
 if(snap)Boom=ideal;
 else{
    FVector change=(ideal-Boom)*(1.-FMath::Exp(-(Arc.Cam>0.?19.:View==0?11.4:9.3)*dt));
    // The sky and nadir booms are much longer than the coastal shoulder.
    // Follow their existing eased arc without cutting through the dragon.
    const double reach=FMath::Lerp(View==0?58.:78.,325.,overview);
    Boom+=change.GetClampedToMaxSize(dt*(Arc.Cam>0.?320.:reach));
 }
 FVector eye=Head+Boom;
 if(Mode==ETravel::Swim&&!Glide&&eye.Z-datum<6.&&Head.Z-datum> -2.){
    double wave=datum?0.:Cape::OceanLift(eye.X,eye.Y,Mesh->GetWorld()->GetTimeSeconds(),-Cape::Height(eye.X,eye.Y),Cape::LQ::Active());
    eye.Z=FMath::Max(eye.Z,Cape::LQ::Datum(eye)+1.56+wave*.89);
 }
 if(Cape::LQ::Active()&&Cape::LQ::Grotto::Under(eye))eye=Cape::LQ::Grotto::Constrain(eye,1.5);
 if(Cape::LQ::Active())Cape::LQ::Hollows::Sweep(Head,eye,1.43,true);
 const double floorZ=LensFloor(eye);
 eye.Z=FMath::Max(eye.Z,floorZ+1.15);
 eye.Z=Cape::FSeaSpan::Clear(eye,floorZ,.92);
 eye.Z=Cape::LQ::StoneHeadroom(eye,floorZ,1.45);
 FRotator look=(aim-eye).Rotation();
 if(rider&&WaterLook>.0001){
    const double orbitFree=1.-Ramp((FMath::Abs(Orbit)+FMath::Abs(Elevation))/14.);
    const double w=WaterLook*orbitFree*(1.-Ramp(skill*4.));
    const double heading=ViewYaw-FMath::RadiansToDegrees(FMath::Atan2(delta|R,FMath::Max(6.,9.7-(delta|F))));
    look.Yaw+=w*FMath::UnwindDegrees(heading-look.Yaw);
    look.Pitch=FMath::Lerp(look.Pitch,Fit(.89*WaterSight-6.,-65.,60.),w);
 }
 LensYaw=toward(LensYaw,look.Yaw,Arc.Cam>0.?27.:15.);
 LensPitch=toward(LensPitch,look.Pitch,Arc.Cam>0.?27.:12.2);
 LensRoll=toward(LensRoll,(1.-lock)*((View==0?bend*1.55:Lean*.015)+overview*(View==0?1.35:-1.))+horizonRoll,4.2);
 LastFov=snap?fov:E(LastFov,fov+Surge*(View==0?1.9:6.)*(1.-lock),4.6,dt);
 // Damp the boom translation, not an independently recomputed look-at.
 // Near the poles even a tiny lateral tracking lag creates a large Euler
 // yaw. Use the whole transported orientation, including its roll.
 const FQuat chase=FRotator(LensPitch,LensYaw,LensRoll).Quaternion();
 const double manual=Ramp((FMath::Abs(Orbit)+FMath::Abs(Elevation))/9.);
 const double steady=View==0?(SpacePath.Remote?1.:Ramp((Head.Z-6100.)/10800.))*(1.-manual)
    *(1.-Ramp(ViewEase*4.))*(1.-Ramp(Arc.Cam*5.)):0.;
 FQuat lensFrame=FQuat::Slerp(chase,track.Quaternion(),steady).GetNormalized();
 if(lock>0.&&View<=2&&OrbitCut&&ViewEase>0.){
    const FQuat cut=FQuat::Slerp(ViewFrame,track.Quaternion(),Ramp(1.-ViewEase));
    lensFrame=FQuat::Slerp(lensFrame,cut,lock*(1.-manual)).GetNormalized();
 }else if(lock>0.&&View>0&&View<=2&&ViewEase<=0.){
    lensFrame=FQuat::Slerp(lensFrame,track.Quaternion(),lock*(1.-manual)).GetNormalized();
 }
 // In automatic framing, keep the horn tips and the entire plume inside
 // the view cone. Use the actual chain after articulation and lens easing.
 // Explicit wheel zoom may still crop the tail for close-ups.
 if(lock>0.&&View<=2&&!rider&&Zoom>.99&&Arc.Cam<.01){
    const double horizontal=FMath::Tan(FMath::DegreesToRadians(.5*LastFov))*.83;
    const double vertical=horizontal/FMath::Max(1.,double(Lens->AspectRatio));
    FVector lensPos=lensFrame.UnrotateVector(eye-Head);
    double extra=0.;
    for(int j=0;j<=Links;j+=16){
        FVector q=lensFrame.UnrotateVector(Joints[j].P)-lensPos;
        const double pad=j<24||j>Links-60?3.35:1.6;
        extra=FMath::Max(extra,FMath::Max((FMath::Abs(q.Z)+pad)/vertical,(FMath::Abs(q.Y)+pad)/horizontal)-q.X);
    }
    eye-=lensFrame.GetAxisX()*(extra*lock);
 }
 // A single near clip-safe switch. Keep the normal shoulder live behind
 // this lens so backing out does not start a long chase through the animal.
 if(PilotEyes&&View==0){
    const auto& joint=Joints[0];
    const FVector face=Head+joint.P;
    // During free flight use the integrated travel frame. The muzzle
    // animates in front of this seat; cervical motion never steers the lens.
    const double freeLook=Ramp(SkyLook);
    const FQuat skull=FRotationMatrix::MakeFromXZ(joint.F,joint.U).ToQuat();
    const double spin=Act.HasSpin?Ramp(Act.SpinT/.119)*Ramp((1.34-Act.SpinT)/.135):0.;
    const bool cruising=Mode==ETravel::Air||Mode==ETravel::Dive||Mode==ETravel::Swim;
    const double ordinary=cruising?(1.-Ramp(Bank))*(1.-Ramp(Act.Live.Flare*1.32)):0.;
    FlightLock=snap?ordinary:E(FlightLock,ordinary,ordinary>FlightLock?5.7:11.2,dt);
    const double hold=FlightLock;
    const FQuat course=RiderBasis();
    const FQuat mount=FQuat::Slerp(skull,course,hold).GetNormalized();
    // Let the eyes anticipate the returning tail by a few degrees. No
    // displaced camera, automatic view switching, or forced target lock.
    const double freeEyes=1.-Ramp((FMath::Abs(EyePan)+FMath::Abs(EyeLift))/12.);
    const double passing=Flow.Over&&Flow.LevelPass?Ramp((Flow.Distance-17.)/14.)*
       (1.-Ramp((Flow.Distance-47.)/12.)):0.;
    const double glanceLead=passing*Flow.Side*4.7+Flow.Curve*6.6+
          Flow.Sweep*Flow.ReturnSide*(4.9-7.8*Ramp((Flow.Return-.53)/.4));
    const double tiltEyes=Flow.Over&&Flow.LevelPass?Flow.Side*7.2*
           FMath::Sin(UE_DOUBLE_PI*Fit((Flow.Distance-13.)/30.,0.,1.)):0.;
    Flow.EyeLead=E(Flow.EyeLead,glanceLead*freeEyes,6.9,dt);
    Flow.EyeBank=E(Flow.EyeBank,tiltEyes*freeEyes,7.7,dt);
    Flow.EyeWidth=E(Flow.EyeWidth,2.35*FMath::Max3(passing,FMath::Abs(Flow.Curve),Flow.Sweep),4.,dt);
    const FQuat eyeLook=FRotator(-6.2+3.02*hold+EyeLift+passing*1.35*freeEyes,
                                  EyePan+Flow.EyeLead,Flow.EyeBank).Quaternion();
    // A commanded dive can initially lead the real muzzle by 35 degrees.
    // Preserve the steering command but never aim through the muzzle.
    const FQuat sight=FRotator(FMath::Max(Tilt-1.25,pilotPitch),Yaw,bend*2.1).Quaternion();
    const FQuat viewMount=FQuat::Slerp(mount,sight,WaterLook*hold).GetNormalized();
    FQuat direction=(viewMount*eyeLook).GetNormalized();
    if(freeLook>0.)direction=FQuat::Slerp(direction,FRotator(FreePitch,FreeYaw,0.).Quaternion(),freeLook);
    if(snap)EyeFrame=direction;
    else EyeFrame=FQuat::Slerp(EyeFrame,direction,1.-(1.-spin)*(1.-.86*hold)*FMath::Exp(-dt*19.)).GetNormalized();
    const double diverge=Ramp((.90-(mount.GetAxisX()|EyeFrame.GetAxisX()))/.54);
    FVector seat=mount.RotateVector(FVector(1.115+.67*diverge,0.,1.30+.54*diverge))*BodyScale;
    FVector offsetEye=seat+(face-Head)*(1.-hold);
    const double shoulderEye=EyeShoulder();
    if(shoulderEye>0.){
       const FVector side=Arc.Normal.Z<-.62?-Arc.Normal:Arc.Normal;
       offsetEye+=side*(1.26*shoulderEye);
    }
    if(snap)EyeOffset=offsetEye;
    else EyeOffset=FMath::Lerp(EyeOffset,offsetEye,1.-(1.-spin)*(1.-hold)*FMath::Exp(-dt*19.));
    eye=Head+offsetEye+(EyeOffset-offsetEye).GetClampedToMaxSize(.13*BodyScale);
    if(Cape::LQ::Active()&&Cape::LQ::Grotto::Under(eye))eye=Cape::LQ::Grotto::Constrain(eye,1.2);
    if(Cape::LQ::Active())Cape::LQ::Hollows::Sweep(Head,eye,.85,true);
    const double floor=LensFloor(eye);
    eye.Z=Cape::LQ::StoneHeadroom(eye,floor,.86);
    eye.Z=FMath::Max(floor+.74,eye.Z);
    if(Mode==ETravel::Swim&&!Glide){
       // Swim is selected at the start of the ascent. Let the eyes travel
       // all the way up with the skull before adding a surface margin.
       const double sheet=Cape::LQ::Datum(eye);
       const double dry=Ramp((Head.Z-sheet+.18)/1.13);
       eye.Z+=dry*FMath::Max(0.,sheet+.83-eye.Z);
    }
    FQuat finalEye=EyeFrame;
    double eyeFov=101.5-3.*Sub*(1.-hold)+Flow.EyeWidth;
    FrameHome(eye,finalEye,eyeFov);
    Lens->SetWorldLocationAndRotation(eye*100.,finalEye);
    Lens->SetFieldOfView(float(eyeFov));
    return;
 }
 double outputFov=LastFov;
 FrameHome(eye,lensFrame,outputFov);
 Lens->SetWorldLocationAndRotation(eye*100.,lensFrame);
 Lens->SetFieldOfView(float(outputFov));
}

bool FCloudDragon::Tick(APlayerController* pc,double dt){
 dt=Fit(dt,.00001,.078);
 auto key=[pc](FKey k){return pc->IsInputKeyDown(k)?1.:0.;};
 auto tap=[pc](FKey k){return pc->WasInputKeyJustPressed(k);};
 const bool shift=key(EKeys::LeftShift)>0.;
 const bool island=Cape::LQ::Active();
 const bool chart=Head.Z>22500.||SpacePath.Remote;
 const bool closer=tap(EKeys::MouseScrollUp),back=tap(EKeys::MouseScrollDown);
 const bool cycle=tap(EKeys::C);
 const bool useEyeKey=island&&cycle&&!chart&&View!=4;
 if(island&&(closer||back||useEyeKey)){
    const bool next=closer||(!back&&useEyeKey&&!PilotEyes&&View==0);
    if(next!=PilotEyes||View!=0||PanoramaIntro){
       Cut(0);PilotEyes=next;PanoramaIntro=false;
       if(pc->PlayerCameraManager)pc->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
 }
 const bool portrait=tap(EKeys::N);
 // The optional globe launch opens with an establishing view. The first
 // flying command returns to the normal pilot camera without another key.
 const bool takeOff=PanoramaIntro&&(key(EKeys::I)||key(EKeys::U)||key(EKeys::M)||key(EKeys::E)||key(EKeys::W)||key(EKeys::S)||key(EKeys::A)||key(EKeys::D)||key(EKeys::X)||
    (pc->PlayerInput&&!key(EKeys::RightMouseButton)&&(FMath::Abs(pc->PlayerInput->GetRawKeyValue(EKeys::MouseX))+FMath::Abs(pc->PlayerInput->GetRawKeyValue(EKeys::MouseY))>1.)));
 if(portrait||(cycle&&!useEyeKey)||takeOff){
    PilotEyes=false;EyePan=EyeLift=0.;
    PanoramaIntro=false;
    OrbitCut=!portrait&&(View<=1||(View==2&&(Head.Z>22500.||SpacePath.Remote)));
    ViewFrame=Lens->GetComponentQuat();ViewSpan=1.12;
    ViewStart=Boom;ViewTarget=Boom+Lens->GetForwardVector()*FMath::Max(6.,Boom.Size());
    ViewHeading=Yaw;ViewEase=1.;Zoom=1.;Orbit=Elevation=0.;
    if(takeOff)View=0;
    else if(View==4)View=PortraitReturn;
    else if(portrait){PortraitReturn=View;View=4;}
    else View=(Head.Z>22500.||SpacePath.Remote)?(View+1)%3:(View+1)%4;
    if(View==2)FlankYaw=Yaw;
 }
 UpdateAirGain();
 Vocalize(pc,dt);
 if(tap(EKeys::LeftBracket))SteerGain=FMath::Max(.27,SteerGain/1.26);
 if(tap(EKeys::RightBracket))SteerGain=FMath::Min(3.21,SteerGain*1.26);
 if(SlashPressed)BeginSlice(Rider.Steer,Rider.Throttle<-.35);
 else if(tap(EKeys::Y))BeginSlice(key(EKeys::D)-key(EKeys::A),key(EKeys::S)>0.);
 // Buffer the plane while the dragon is still lifting its head.
 if(Arc.Flying&&Arc.Held&&!Arc.Charged){
    if(key(EKeys::S)){Arc.Flat=true;Arc.Side=0.;}
    else if(key(EKeys::D)!=key(EKeys::A)){Arc.Flat=false;Arc.Side=key(EKeys::D)-key(EKeys::A);}
 }
 if(Arc.Flying&&!RiderSlash&&(!key(EKeys::Y)||pc->WasInputKeyJustReleased(EKeys::Y)))Arc.Held=false;
 if(!Arc.Flying){
 if(tap(EKeys::T)||(InHeadset&&RiderStrike&&!Storm.Held&&!Storm.Driving()))ArmStorm();
 const bool stop=key(EKeys::LeftControl)>0.||(InHeadset&&Rider.Slow);
 if(Storm.Held&&(stop||(!RiderStrike&&(key(EKeys::T)==0.||pc->WasInputKeyJustReleased(EKeys::T)))))FireStorm(stop);
 if(stop)StopStorm();
 bool reset=tap(EKeys::SpaceBar)||tap(EKeys::G)||tap(EKeys::B)||tap(EKeys::Z)
    ||(!shift&&(tap(EKeys::F1)||tap(EKeys::F2)||tap(EKeys::F3)||tap(EKeys::F4)));
 if(reset){StopStorm();CancelSequence();if(Flow.Over)StopCrest();}
 if(tap(EKeys::SpaceBar)){
   SightDive=false;SpacePath.Returning=false;
   const bool waterExit=Mode==ETravel::Swim||Mode==ETravel::Dive||Glide!=0;
   if(Mode!=ETravel::Air)Travel(ETravel::Air);
   if(!waterExit){LookPitch=0.;LookYaw=Yaw;PitchKey=false;}
   Frozen=false;TurningBack=PendingCoil=false;Idle=0.;
 }
 if(tap(EKeys::G))Travel(Mode==ETravel::Air||(Mode==ETravel::Coil&&Haven!=EHaven::Meadow)?ETravel::Approach:ETravel::Air);
 if(!shift&&tap(EKeys::F1))Travel(ETravel::Approach);
 if(!shift&&tap(EKeys::F2))WaterRequest(false);
 if(!shift&&tap(EKeys::F3))WaterRequest(true);
 if(tap(EKeys::B))WaterRequest(Mode!=ETravel::Dive&&!PendingDive);
 if(tap(EKeys::Z)||(!shift&&tap(EKeys::F4))){
    double sign=tap(EKeys::Z)&&!shift?-1.:1.;
    if(Mode==ETravel::Coil&&(CoilSide==sign||tap(EKeys::F4)))Release();
    else Gather(sign,false);
 }
 const double side=key(EKeys::A)?-1.:key(EKeys::D)?1.:0.;
 if(!Storm.Busy()){
 if(tap(EKeys::J))Request(EGesture::Look,side);
 if(tap(EKeys::K))Request(EGesture::Leap,side);
 if(tap(EKeys::L))Request(EGesture::Roll,side);
 if(tap(EKeys::H))Request(EGesture::Call,side);
 if(tap(EKeys::V))Request(EGesture::Return,side);
 }
 }
 if(!island){
    if(closer)Zoom=FMath::Max(View==0?.67:.51,Zoom*.888);
    if(back)Zoom=FMath::Min(2.52,Zoom/.888);
 }
 double x=0.,y=0.;
 if(pc->PlayerInput){
    x=pc->PlayerInput->GetRawKeyValue(EKeys::MouseX);
    y=pc->PlayerInput->GetRawKeyValue(EKeys::MouseY);
 }
 MouseSteered=false;
 const bool sunView=!InHeadset&&Head.Z>30000.&&key(EKeys::U)&&!key(EKeys::I)&&!key(EKeys::RightMouseButton);
 const bool solarChase=sunView&&island&&View==0&&!PilotEyes;
 SolarFocus=E(SolarFocus,solarChase?1.:0.,solarChase?4.1:5.6,dt);
 const bool highLook=!InHeadset&&Head.Z>11100.&&View<=2&&(key(EKeys::RightMouseButton)||Frozen||sunView);
 if(highLook&&!SkyLooking){
    const FRotator current=Lens->GetComponentRotation();
    FreeYaw=current.Yaw;FreePitch=current.Pitch;
 }
 SkyLooking=highLook;
 SkyLook=highLook?1.:E(SkyLook,0.,4.45,dt);
 if(highLook){
    Orbit=Elevation=Swipe=SwipeAge=0.;
    FreeYaw+=x*.183*SteerGain;
    FreePitch=Fit(FreePitch+y*.16*SteerGain,-89.5,89.5);
    if(sunView){
       const double optical=1.+.575*Ramp((SolarFocus-.24)/.76);
       FreeYaw=SpacePath.SunBearing.Yaw+(solarChase?2.7/optical:-8.);
       FreePitch=Fit(SpacePath.SunBearing.Pitch-(solarChase?1.68/optical:5.),-89.8,89.8);
    }
    // A deliberate W press flies the viewed direction, without changing
    // heading when looking around during an existing cruise.
    if(tap(EKeys::W)&&!Frozen&&!key(EKeys::X)){
        LookYaw=Yaw+FMath::UnwindDegrees(FreeYaw-Yaw);
        LookPitch=FreePitch;
        PitchKey=false;
        TurningBack=false;
    }
 }else if(key(EKeys::RightMouseButton)||Frozen){
    Swipe=SwipeAge=0.;
    if(PilotEyes){
       EyePan=Fit(EyePan+x*.154,-99.,99.);EyeLift=Fit(EyeLift+y*.129,-64.,72.);
    }else{
       Orbit=FMath::UnwindDegrees(Orbit-x*.154);Elevation=Fit(Elevation-y*.129,-65.,71.);
    }
 }else{
    if(Storm.Held){
       LookYaw=Yaw+Fit(LookYaw+x*.112*SteerGain-Yaw,-122.,122.);
       LookPitch=Fit(LookPitch+y*.081*SteerGain,-49.,52.);
    }else if(!Storm.Tracking()&&!Arc.Flying)Aim(x,y,dt);
    EyePan=E(EyePan,0.,7.75,dt);EyeLift=E(EyeLift,0.,7.75,dt);
    Orbit=E(Orbit,0.,6.3,dt);Elevation=E(Elevation,0.,6.3,dt);
 }
 if(!Frozen){
    FControls c;
    c.Steer=key(EKeys::D)-key(EKeys::A);c.Pitch=key(EKeys::E)-key(EKeys::X);
    c.Throttle=key(EKeys::W)-key(EKeys::S);
    if(!shift)StationShift=false;
    if(Cape::LQ::Active()&&shift&&(key(EKeys::F1)||key(EKeys::F2)||key(EKeys::F3)||key(EKeys::F4)||
       key(EKeys::F5)||key(EKeys::F6)||key(EKeys::F7)||key(EKeys::F8)||key(EKeys::F9)||key(EKeys::F10)||
       key(EKeys::F11)||key(EKeys::F12)))StationShift=true;
    c.Boost=shift&&!StationShift&&Mode!=ETravel::Coil&&!key(EKeys::F1)&&!key(EKeys::F2)&&!key(EKeys::F3)&&!key(EKeys::F4)&&!key(EKeys::F5)&&!key(EKeys::F6)&&!key(EKeys::F7);c.Slow=key(EKeys::LeftControl)>0;
    if(InHeadset){
       c.Steer=Fit(c.Steer+Rider.Steer,-1.,1.);
       c.Pitch=Fit(c.Pitch+Rider.Pitch,-1.,1.);
       c.Throttle=Fit(c.Throttle+Rider.Throttle,-1.,1.);
       c.Slow|=Rider.Slow;c.Boost|=Rider.Boost;
    }
    if(Storm.Tracking()&&!Storm.Held)c={};
    if((Head.Z>31300.||SpacePath.Remote)&&highLook&&key(EKeys::X)&&(tap(EKeys::X)||FMath::Abs(x)+FMath::Abs(y)>1.))AcquireSight();
    if(!key(EKeys::X)||c.Slow)SightDive=false;
    if(SightDive&&FMath::Abs(c.Steer)>.01){SightDive=false;SpacePath.Returning=false;SpacePath.Captured=false;}
    const FVector previous=Head;
    Integrate(c,dt);
    TravelOrbit(c,dt,previous);
    Pose();
    if(Arc.Flying){PrepareWave();if(Arc.Coasting)RejoinWhip();}
 }
 // Keep the observer free to fly while tracking a visible moon.
 const bool homeView=View==0&&Head.Z>160000.&&key(EKeys::I)&&!key(EKeys::RightMouseButton);
 PlanetFocus=Fit(PlanetFocus+dt*(homeView?1.32:-1.62),0.,1.);
 const bool seekMoon=View==0&&key(EKeys::M)&&!homeView&&Head.Z>48000.&&SpacePath.CanSeeMoon&&!key(EKeys::RightMouseButton);
 if(seekMoon){
    const double pan=FMath::UnwindDegrees(SpacePath.MoonBearing.Yaw-12.-ViewYaw);
    MoonPan=MoonFocus<.01?pan:MoonPan+FMath::UnwindDegrees(pan-MoonPan);
 }
 MoonFocus=E(MoonFocus,seekMoon?1.:0.,2.8,dt);
 if(!InHeadset)Camera(dt);
 DrawStorm();
 // A surface vapour trail is local to the coastal flight frame.
 // It must not paint a false line through a transported orbital camera.
 if(SpacePath.Remote){if(SlipTime>=0.||!Plume.IsEmpty())ClearSlip();}
 else DrawSlip(dt);
 if(Arc.Active()||Arc.Fired)DrawSlice();
 return true;
}

void FCloudDragon::FilmPass(){
 // Warm the temporal effects after each cut, then record at 30 simulated frames/s.
 static constexpr int frames[]={114,84,123};
 if(Shot>=UE_ARRAY_COUNT(frames))return;
 if(!Frame){
   switch(Shot){
     case 0: Place({-143,-135,125},85,2.4);Cut(2);break;
     case 1: Place({-31,-13,68},115,1.5);Cut(3);break;
     default: Place({-308,-48,139},12.,2.1);Cut(0);break;
   }
 }
 double time=FMath::Max(0,Frame-26)/30.;
 FControls input;
 if(Shot==0){
    input.Steer=.041;
    Orbit=-6.-time*2.2;
 }else if(Shot==1){
    input.Steer=.067;
    Orbit=-time*4.6;
    Zoom=1.11-.034*time;
 }else{
    input.Steer=-.334*FMath::Sin(time*1.74);
    input.Boost=time>1.35;
 }
 for(int i=0;i<11;i++)Advance(input,1./330.);
 Pose();Camera(1./30.,Frame==0);
 if(Frame>=26){
    FString path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Reel")/FString::Printf(TEXT("Soar-%04d.png"),Captures++));
    FScreenshotRequest::RequestScreenshot(path,false,false);
 }
 if(++Frame>=26+frames[Shot]){
    UE_LOG(LogTemp,Display,TEXT("FILM_CUT %d n=%d"),Shot,Captures);
    Frame=0;
    if(++Shot>=UE_ARRAY_COUNT(frames))FPlatformMisc::RequestExit(false);
 }
}
void FCloudDragon::Inspect(){
 struct FPass {FVector P;double Heading,Climb;int Mode;};
 static const FPass passes[]={
   {{-315,12,134},13.5,2.2,0},{{-74,-43,124},86,2,2},
   {{-65,15,61},137,0,3},{{60,24,88},18,-6,1},
   {{-110,9,7.2},7,-3,0},{{970,-35,1021},122,5,2},
   {{-88,18,36},85,1,3},{{105,55,186},-31,0,0}
 };
 if(Shot>=UE_ARRAY_COUNT(passes))return;
 const auto& m=passes[Shot];
 if(Frame==0){Place(m.P,m.Heading,m.Climb);Cut(m.Mode);if(Shot==5)Phase+=1.57;if(Shot==6)Phase+=2.13;}
 FControls c;
 if(Shot==3)c.Steer=-.58;
 if(Shot==5)c.Steer=.17;
 if(Shot==7){c.Steer=.71;c.Boost=true;c.Pitch=.17;}
 for(int i=0;i<6;i++)Advance(c,1./360.);
 Pose();Camera(1./60.,Frame==0);
 if(++Frame==62){
    FString path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Flight")/FString::Printf(TEXT("Flight-%02d.png"),Shot+1));
    FScreenshotRequest::RequestScreenshot(path,false,false);
    Captures++;
    UE_LOG(LogTemp,Display,TEXT("SPIRIT_PASS %d mode=%d xyz=%s tilt=%.1f roll=%.1f speed=%.1f"),Shot+1,View,*Head.ToString(),Tilt,Lean,Speed);
 }
 if(Frame==68){
    Frame=0;
    if(++Shot>=UE_ARRAY_COUNT(passes)){
       UE_LOG(LogTemp,Display,TEXT("SPIRIT_COMPLETE shots=%d"),Captures);
       FPlatformMisc::RequestExit(false);
    }
 }
}
}
