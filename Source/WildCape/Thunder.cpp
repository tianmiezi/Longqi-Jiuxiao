#include "CloudDragon.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Materials/MaterialInterface.h"

namespace Eastern {
namespace Tempest {
double Ease(double x){x=FMath::Clamp(x,0.,1.);return x*x*(3.-2.*x);}
double Damp(double a,double b,double rate,double dt){return b+(a-b)*FMath::Exp(-rate*dt);}
}
void FCloudDragon::ArmStorm(){
 using M=ETravel;
 // A coil suspended in mid-air is a valid launch. Never release a
 // perch, break the surface or start charge audio for an invalid T.
 if((Mode!=M::Air&&Mode!=M::Coil)||Haven!=EHaven::None||Head.Z<Cape::LQ::Datum(Head)+1.12)return;
 if(Storm.Busy()||Glide||Frozen||Act.SpinT<1.22||Act.JumpT<1.46)return;

 CancelSequence();
 Storm=FTempest{};
 auto& s=Storm;
 s.Wet=Mode==M::Swim||Mode==M::Dive;
 if(ThunderSound[0])ThunderSound[0]->FadeIn(.42f,s.Wet?.49f:.74f);
 s.Held=true;s.Grounded=Mode==M::Walk||Mode==M::Approach;s.FromRest=Mode==M::Coil;
 s.Sign=s.FromRest?CoilSide:LastDir;
 s.Cruise=s.FromRest?SavedSpeed:s.Grounded?34.:Desired;
 s.FlightSpeed=Speed;s.Origin=Head;s.Yaw0=Yaw;
 s.Axis=FRotator(Tilt,Yaw,0.).Vector();
 // Capture the existing shape link by link. No teleport to a canned pose.
 for(int i=1;i<Capacity;i++){
    const double u=Step*i;
    auto here=Follow(u);
    auto direction=(Follow(u-Step).P-here.P).Rotation();
    StartYaw[i]=(i>1?StartYaw[i-1]:Yaw);
    StartYaw[i]+=FMath::UnwindDegrees(direction.Yaw-StartYaw[i]);
    StartTilt[i]=direction.Pitch;StartRoll[i]=here.Roll;
 }
 if(s.FromRest||s.Grounded)Mode=M::Air;
 LookYaw=Yaw;LookPitch=Tilt;
 MouseSteered=SeekingDepth=Steering=Automatic=PendingCoil=PendingDive=PitchKey=false;
 Idle=Unfurl=ClimbOut=Carry=Swipe=SwipeAge=0.;
}
void FCloudDragon::ChargeStorm(const FControls& c,double dt){
 using namespace Tempest;
 auto& s=Storm;
 s.Age+=dt;
 s.Charge=Ease(s.Age/FTempest::FullCharge);
 s.Gather=Ease(s.Age/1.31);
 s.Pull=Ease(s.Age/1.18);
 // The full-charge flash is a single pulse. Retain a strong corona while held.
 const double ready=Ease((s.Age-FTempest::FullCharge+.09)/.09)*(1.-Ease((s.Age-FTempest::FullCharge)/.31));
 s.Halo=Ease((s.Age-.017)/.43)*(.39+.61*s.Charge)+.48*ready;
 // Settle forward, then hold an aimable head. Integrating the original
 // speed curve once bounds the distance even when charging from a sprint.
 const double stop=FMath::Clamp(.60-s.FlightSpeed*.0018,.32,.60);
 const double age=FMath::Min(1.,s.Age/stop);
 Speed=s.FlightSpeed*FMath::Square(1.-age);
 const FVector prev=Head;
 Head=s.Origin+s.Axis*(s.FlightSpeed*stop*(1.-FMath::Pow(1.-age,3.))/3.);
 if(!s.Wet){
    if(s.Grounded){
       double lift=Ease(s.Age/1.15);
       Foot=Damp(Foot,0.,4.,dt);
       double top=Ground(Head.X,Head.Y)+7.;
       Head.Z=FMath::Lerp(Head.Z,FMath::Max(Head.Z+1.,top),lift);
    }else{
       Head.Z+=s.Gather*(s.FromRest?.45:1.13);
       Head.Z=FMath::Max(Head.Z,Ground(Head.X,Head.Y)+4.85);
    }
 }else Head.Z=FMath::Max(Head.Z,Cape::Height(Head.X,Head.Y)+1.75);
 VelocityZ=(Head.Z-prev.Z)/dt;
 LookYaw+=c.Steer*dt*56.;
 LookPitch=FMath::Clamp(LookPitch+c.Pitch*dt*38.,s.Wet?-25.:-49.,s.Wet?25.:52.);
 if(Mode==ETravel::Swim)LookPitch=0.;
 const double rate=FMath::Clamp((LookYaw-Yaw)*6.,-63.,63.);
 TurnRate=Damp(TurnRate,rate,13.,dt);
 Yaw+=TurnRate*dt;
 Tilt=Damp(Tilt,LookPitch,7.8,dt);
 Lean=Damp(Lean,-s.Sign*12.*s.Gather,6.,dt);
 Phase+=dt*1.25;Idle=0.;
 Surge=Damp(Surge,0.,8.,dt);Curl=Damp(Curl,0.,7.,dt);ExitBlend=Damp(ExitBlend,0.,7.,dt);
 Tuck=Damp(Tuck,s.Gather*.51,6.,dt);Bank=Damp(Bank,s.FromRest?1.:0.,5.,dt);
 Motion=Damp(Motion,.18,5.,dt);CamBlend=FMath::Max(0.,CamBlend-dt*.85);
 Gaze=Damp(Gaze,.085*TurnRate,9.,dt);Nod=Damp(Nod,-6.*s.Gather,9.,dt);
 // Two asymmetric bends gather behind the lifted neck. Integrate unit
 // tangents to conserve the articulated spine and keep it usable by Trace().
 Latest=0;Moved=0.;Ribbon[0]={Head,Lean};
 FVector p=Head;
 for(int i=1;i<Capacity;i++){
    const double d=(i-.5)*Step*56./SkinSpan();
    double w=Ease((s.Age-.0041*d)/1.04);
    double relax=Ease(d/7.);
    double a=(d-2.1)*.261;
    double side=-s.Sign*relax*(s.Wet?73.:99.)*FMath::Sin(a+.076*FMath::Sin(Clock*2.2))*(1.-.19*Ease((d-30.)/19.));
    double down=relax*(14.*FMath::Cos(a*.55)+18.*FMath::Sin(a+.63)+7.*FMath::Sin(a*1.33));
    double yaw=Yaw+side;
    double pitch=Tilt*(1.-Ease(d/13.))+(s.Wet?.07:1.)*down;
    if(s.FromRest){
       yaw=StartYaw[i]+(Yaw-s.Yaw0)+s.Sign*17.*FMath::Sin(d*.25)*relax;
       pitch=FMath::Lerp(Tilt,StartTilt[i]+6.5*FMath::Sin(d*.27),relax);
    }
    p-=FRotator(FMath::Lerp(StartTilt[i],pitch,w),FMath::Lerp(StartYaw[i],yaw,w),0.).Vector()*Step;
    if(s.Wet)p.Z=FMath::Clamp(p.Z,double(Cape::Height(p.X,p.Y))+1.5,Mode==ETravel::Swim?1.25:1.0);
    Ribbon[Capacity-i]={p,FMath::Lerp(StartRoll[i],Lean+12.*s.Sign*FMath::Sin(a),w)};
 }
 Express(c,dt);
}
void FCloudDragon::FireStorm(bool abort){
 auto& s=Storm;
 if(!s.Held)return;
 if(ThunderSound[0])ThunderSound[0]->FadeOut(.18f,0.f);
 s.Held=false;s.Cancelled=abort;s.Time=0.;s.Power=s.Charge;
 s.FlightSpeed=Speed;LookYaw=Yaw;LookPitch=Tilt;
 s.Launch=Head;s.Axis=FRotator(Tilt,Yaw,0).Vector();
 s.Lift=s.Halo;s.Peak=0.;
 Desired=s.Cruise;
 if(Mode==ETravel::Dive)SeekingDepth=false;
 Idle=TurnRate=VelocityZ=0.;Steering=false;
 if(s.FromRest)Unfurl=SkinSpan()+2.;
 if(s.Grounded&&Head.Z<Ground(Head.X,Head.Y)+4.85)ClimbOut=1.1;
 if(abort){s.Time=.96;return;}
 if(ThunderSound[1]){
    auto* pass=ThunderSound[1];
    pass->SetVolumeMultiplier(AirGain*float((s.Wet?.53:.83)*(.56+.44*s.Power)));
    pass->SetPitchMultiplier(s.Wet?.79f:1.f);
    pass->Play();
 }
 // The turn propagates via the existing time-delayed muscle cues. Keep
 // the accumulator unwrapped through subsequent rolls and gestures.
 if(Act.HasSpin)Act.SpinBase+=360.*Act.SpinSide*Act.SpinTurns;
 Act.HasSpin=true;Act.SpinSide=s.Sign;Act.SpinT=0.;
 Act.SpinTurns=s.DoubleRoll()?2.:1.;
 const double seconds=s.DoubleRoll()?4.22:1.73+.81*s.Power;
 Act.SpinRate=1.20/seconds;
 Act.Gate=seconds;
}
void FCloudDragon::StopStorm(){
 if(Storm.Held)FireStorm(true);
 if(!Storm.Busy()||Storm.Cancelled)return;
 Storm.Cancelled=true;Storm.Time=.96;Storm.Burst=0.;
 if(ThunderSound[1])ThunderSound[1]->FadeOut(.19f,0.f);
}
void FCloudDragon::TrailStorm(double dt){
 using namespace Tempest;
 auto& s=Storm;
 // A tap can finish its visible decay before the minimum recast time.
 // Keep its clock advancing past the lockout even in that case.
 const double finish=s.Cancelled?2.4:FMath::Max(1.75,s.End()+.18);
 if(s.Time>=finish)return;
 s.Time+=dt;
 double t=s.Time;
 s.Pull=Damp(s.Pull,0.,s.Cancelled?5.:t<.245?.55:3.6,dt);
 s.Gather=Damp(s.Gather,0.,s.Cancelled?6.:14.,dt);
 if(s.Cancelled){
    s.Burst=0.;s.Halo=Damp(s.Halo,0.,9.,dt);
 }else{
    if(t>=s.SustainEnd()&&t-dt<s.SustainEnd()&&ThunderSound[1])
       ThunderSound[1]->FadeOut(float(s.Recovery()+.28),0.f);
    s.Burst=Ease(t/s.Rise())*(1.-Ease((t-s.SustainEnd())/s.Recovery()));
    const double rush=FMath::Lerp(s.Lift,.73+.43*s.Power,Ease(t/.104));
    const double release=s.Wet?1.:1.-.69*Ease((t-3.28)/1.12);
    s.Halo=release*rush*(1.-.47*Ease((t-.29)/.62))*(1.-Ease((t-s.SustainEnd()+.18)/(s.Recovery()+.18)));
 }
 if(t>=finish)s.Halo=s.Pull=s.Gather=s.Burst=0.;
}
void FCloudDragon::InitStorm(){
 auto* owner=Mesh->GetOwner();
 if(!FParse::Param(FCommandLine::Get(),TEXT("nosound"))){
    const TCHAR* names[]={TEXT("/Game/World/S_StormHold.S_StormHold"),TEXT("/Game/World/S_StormPass.S_StormPass")};
    for(int i=0;i<2;i++){
       auto* sample=LoadObject<USoundWave>(nullptr,names[i]);
       if(!sample)continue;
       auto* sound=NewObject<UAudioComponent>(owner);
       sound->SetupAttachment(Mesh);
       sound->SetAutoActivate(false);
       sound->bAllowSpatialization=false;
       sound->SetSound(sample);sound->RegisterComponent();
       ThunderSound[i]=sound;
       UE_LOG(LogTemp,Display,TEXT("STORM_SOUND %d clip=%s looping=%d"),i,*sample->GetName(),int(sample->bLooping));
    }
 }
 Arcs=NewObject<UProceduralMeshComponent>(owner,TEXT("StormFilaments"));
 Arcs->SetupAttachment(Mesh);
 Arcs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Arcs->SetCanEverAffectNavigation(false);
 Arcs->SetCastShadow(false);
 Arcs->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_ThunderVein.M_ThunderVein")));
 Arcs->SetVisibility(false);
 Arcs->RegisterComponent();
 for(auto& point:Glints){
    point=NewObject<UPointLightComponent>(owner);
    point->SetupAttachment(Mesh);
    point->SetMobility(EComponentMobility::Movable);
    point->SetCastShadows(false);
    point->SetIntensityUnits(ELightUnits::Candelas);
    point->SetAttenuationRadius(630.f);
    point->SetLightColor(FLinearColor(.13,.53,1.));
    point->SetVolumetricScatteringIntensity(.085f);
    point->SetIntensity(0.f);
    point->SetVisibility(false);
    point->RegisterComponent();
 }
}
void FCloudDragon::QuietStorm(){
 for(auto* sound:ThunderSound)if(sound)sound->Stop();
}
void FCloudDragon::HideStorm(){
 if(!Arcs||!Arcs->IsVisible())return;
 Arcs->SetVisibility(false);
 Arcs->ClearAllMeshSections();
 for(auto* point:Glints)point->SetVisibility(false);
}
namespace Tempest {
struct FRays{
 TArray<FVector> Pos;
 TArray<FVector2D> UV;
 TArray<FColor> Dye;
 TArray<int32> Idx;
 FVector Eye;
 void Stroke(const FVector* p,int count,double radius,double intensity,FColor hue,double taper=0.){
    if(intensity<.003||count<2)return;
    FVector normal=FVector::UpVector;
    for(int i=0;i<count;i++){
       const double t=double(i)/(count-1);
       auto d=(p[FMath::Min(count-1,i+1)]-p[FMath::Max(0,i-1)]).GetSafeNormal();
       auto edge=(d^(Eye-p[i])).GetSafeNormal(1.e-9,normal);
       if(i&&(normal|edge)<0.)edge=-edge;
       normal=edge;
       const double fade=(1.-taper*t)*(.21+.79*Ease(t*6.2)*Ease((1.-t)*5.7));
       const double dist=FVector::Dist(Eye,p[i]);
       const double width=radius*(.54+.46*fade)*(.46+.39*Ease((dist-7.)/38.));
       const int k=Pos.Num();
       for(int flip:{-1,1}){
          Pos.Add((p[i]+edge*(flip*width))*100.);
          UV.Emplace(flip,intensity*fade*Ease((dist-1.55)/6.)*(.51+.47*Ease(dist/31.)));
          Dye.Add(hue);
       }
       if(i){
          Idx.Add(k-2);Idx.Add(k-1);Idx.Add(k);
          Idx.Add(k);Idx.Add(k-1);Idx.Add(k+1);
       }
    }
 }
};
}
void FCloudDragon::DrawStorm(){
 using namespace Tempest;
 using V=FVector;
 auto& s=Storm;
 if(!Arcs||s.Halo<.002){HideStorm();return;}
 FRays mesh;mesh.Eye=Lens->GetComponentLocation()*.01-Head;
 mesh.Pos.Reserve(4500);mesh.Idx.Reserve(13500);
 const auto& skull=Joints[0];
 auto at=[&](double d)->const FPose&{return Joints[FMath::Clamp(FMath::RoundToInt(RigAt(d*SkinSpan()/56.)*8.),0,Links)];};
 auto around=[&](double d,double a,double r){
    const auto& b=at(d);
    return b.P+(b.U*FMath::Cos(a)+b.R*FMath::Sin(a))*r;
 };
 const double wall=Clock;
 const FColor ice(7,99,255),aqua(18,201,243),iris(52,37,241),amber(255,162,43);
 const double level=s.Halo*(s.Wet?.77:1.);
 const double run=s.Burst;
 const double pulse=1.+.083*FMath::Sin(18.*wall)+.058*FMath::Cos(30.7*wall);
 const double energy=level*pulse;
 const double flare=s.Held||s.Cancelled?0.:Ease(s.Time/.08)*(1.-Ease((s.Time-.097)/.26));
 // Antler corona and a few local flashes on the scales. No global exposure change.
 for(int i=0;i<3;i++){
    auto* light=Glints[i];
    V p=i==0?skull.P+skull.U*2.7-skull.F:around(i==1?11.:32.,i*2.4-wall*2.7,2.3);
    light->SetRelativeLocation(p*100.);
    light->SetIntensity(float(energy*(i?166000.:115000.)*(.84+.16*FMath::Sin(i*2.7+wall*11.)+.88*flare)));
    light->SetVisibility(true);
 }
 // Midpoint displacement on a moving spline. Each branch has a coherent
 // lifetime, so it travels with the scales instead of boiling every frame.
 auto bolt=[&](auto path,int seed,double width,double brightness,double jitter,FColor color,int forks){
    if(brightness<.015)return;
    constexpr int n=32;
    FRandomStream rand(seed);
    auto unit=[&](){return V(rand.FRandRange(-1.f,1.f),rand.FRandRange(-1.f,1.f),rand.FRandRange(-1.f,1.f));};
    V offset[n+1];offset[0]=offset[n]=V::ZeroVector;
    double rough=jitter;
    for(int w=n;w>=2;w>>=1){
       for(int i=w/2;i<n;i+=w)offset[i]=.5*(offset[i-w/2]+offset[i+w/2])+unit()*rough;
       rough*=.61;
    }
    V p[n+1];
    for(int i=0;i<=n;++i)p[i]=path(i/double(n))+offset[i];
    mesh.Stroke(p,n+1,width,brightness,color);
    for(int k=0;k<forks;++k){
       int start=rand.RandRange(5,23);
       V from=p[start],way=(p[start+2]-p[start]).GetSafeNormal();
       V branch=(way*.73+unit()).GetSafeNormal()*rand.FRandRange(.74f,2.41f)*FMath::Min(1.,.34+jitter);
       V tips[10];tips[0]=from;
       for(int j=1;j<10;j++){
          const double v=j/9.;
          tips[j]=from+branch*v+unit()*(jitter*.26)+way*(.29*FMath::Sin(PI*v));
       }
       mesh.Stroke(tips,10,width*.52,brightness*.63,color,.94);
    }
 };
 // Separate strokes between horn tips, whiskers and the shoulder ridge.
 for(int i=0;i<5;++i){
    double dir=(i%2)?-1.:1.;
    double flick=wall*(3.27+.3*i)+.24*i;
    int tick=FMath::FloorToInt(flick);
    double u=flick-tick;
    double alpha=energy*Ease(u*6.)*Ease((1.-u)*3.7);
    V root=skull.P-skull.F*(i<2?2.27:3.43)+skull.U*(i<2?3.63:3.69)+skull.R*(dir*(i<2?1.31:2.));
    V end=i==4?skull.P-skull.F*2.27+skull.U*3.63-skull.R*1.31:
       around(4.6+1.36*i+.6*u,dir*(.61+.23*i),1.12);
    bolt([&](double t){return FMath::Lerp(root,end,t)+(skull.U*(i==4?.54:1.18)+skull.R*(dir*.89))*FMath::Sin(PI*t);},
       193*tick+i*73,.152,alpha*1.27,.51,ice,3);
 }
 // Staggered arcs spiral from the tail towards the horns while held.
 // On release the same field reverses and strips off towards the wake.
 const double spill=s.Held||s.Cancelled?0.:Ease(s.Time/.24);
 const double travel=wall-(s.Held||s.Cancelled?0.:s.Time*2.6);
 for(int i=0;i<19;i++){
    double tick=wall*(1.87+.154*(i%6))+i*.367;
    int generation=FMath::FloorToInt(tick);
    double u=tick-generation;
    const double lead=i*2.74;
    const double d=FMath::Clamp(lead+(-2.1+6.8*spill)*(u-.5),.6,50.);
    double span=FMath::Min(55.75-d,6.7+1.13*(i%5)+4.8*run);
    double theta=1.955*i+.72*generation-1.78*travel;
    const double strength=Ease(u*6.8)*Ease((1.-u)*3.5);
    double enabled=s.Held?Ease((s.Age-.036-.009*d)/.37):1.;
    double power=energy*(1.-.52*run)*strength*enabled*(i%3==0?1.32:.69);
    auto path=[&](double t){
       double r=1.08+(.81+.32*(i%4)+.41*flare)*FMath::Sin(PI*t);
       double m=d+span*t;
       return around(m,theta+t*(3.16+1.43*(i%2)-1.67*run),r*(1.-.43*Ease((m-37.)/19.)));
    };
    bolt(path,79*i+151*generation,.19+.054*(i%3)+.013*flare,power,.99+.31*(i%3),i%4==0?iris:i%3?ice:aqua,3);
 }
 // Ion sparks stream from the body. Blue loose strands catch a few
 // warm pinpoints which echo the gold tips of the horns and claws.
 for(int i=0;i<106;++i){
    double z=wall*(.81+.021*(i%31))+.62178*i;
    double u=z-FMath::FloorToDouble(z);
    double d=1.2+FMath::Fmod(i*41.61,49.);
    double theta=i*2.39-1.67*wall+u*1.5;
    double r=(1.12+3.8*u)*(1.-.33*Ease((d-42.)/13.));
    V p=around(d,theta,r)-at(d).F*(u*run*6.);
    V drift=(p-at(d).P)*.04-at(d).F*(.095+run*1.19);
    V sparks[]={p,p+drift,p+drift*1.7};
    mesh.Stroke(sparks,3,i%4?.081:.119,level*FMath::Sin(PI*u)*.93,i%5?ice:amber,.24);
 }
 if(run>.028){
    for(int i=0;i<4;i++){
       double phase=2.4*i-16.*s.Time*s.Sign;
       double len=9.+run*(9.+2.7*i);
       double start=FMath::Fmod(6.2*i+14.*s.Time,36.);
       auto path=[&](double t){
          double d=start+t*len;
          return around(d,phase+.216*d*s.Sign,1.02+(1.56+i*.26)*FMath::Sin(PI*t)+.72*flare);
       };
       bolt(path,i*657+17,.23+.035*flare,run*energy*(.64+.36*flare),.68,ice,2);
    }
 }
 // The long discharge remains on the path, separate from the short
 // streamers bound to the dragon. Let the front outrun it on recovery.
 if(s.Driving()){
    const double flown=FMath::Max(0.,(Head-s.Launch)|s.Axis);
    const double trail=Ease((flown-9.)/33.)*(1.-Ease((s.Time-s.SustainEnd())/s.Recovery()));
    const V side=(V::UpVector^s.Axis).GetSafeNormal(),up=s.Axis^side;
    for(int k=0;k<5&&trail>.001;k++){
       const double lead=FMath::Min(45.,flown*.59)+2.4*k;
       double span=FMath::Min3(flown*.69,28.+3.7*k+11.*s.Power,(Capacity-2)*Step-lead);
       if(span<1.)continue;
       double offset=2.37*k;
       auto wake=[&](double t){
          double back=span*t+lead;
          double a=offset+(flown-back)*.153*s.Sign;
          double r=(1.25+2.68*FMath::Sin(PI*t))*(.66+.11*k);
          return Follow(back).P-Head+(side*FMath::Cos(a)+up*FMath::Sin(a))*r;
       };
       bolt(wake,1027+k*89,.182,trail*.69*FMath::Min(1.,1.85*level),1.41,k%2?ice:iris,3);
    }
    for(int j:{-1,1}){
       V start=skull.P-skull.F*3.43+skull.U*3.69+skull.R*(j*2.);
       V points[16];
       for(int i=0;i<16;++i){
          double v=i/15.;
          points[i]=FMath::Lerp(start,around(9.7,2.3*j,1.43),v)+up*(.57*FMath::Sin(v*PI));
       }
       mesh.Stroke(points,16,.128,run*energy*.69,aqua,.91);
    }
 }
 if(!mesh.Pos.IsEmpty()){
    Arcs->SetVisibility(true);
    Arcs->CreateMeshSection(0,mesh.Pos,mesh.Idx,{},mesh.UV,mesh.Dye,{},false);
 }else HideStorm();
}
}
