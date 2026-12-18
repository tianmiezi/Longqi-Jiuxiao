#include "CloudDragon.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"

namespace Eastern {
namespace Crescent {
double S(double x){x=FMath::Clamp(x,0.,1.);return x*x*(3.-2.*x);}
constexpr double Hold=.32,LoopStart=.90,Period=1.88,Radius=32.8,Quill=6.78;
constexpr double TravelSpeed=210.,Distance=625.,Bow=.13; // Bow is shared with the water and cloud shaders.
double PhaseAt(double u){return 2.*PI*(u-.046*FMath::Sin(2.*PI*u));}
double SnapFraction(double spine,double plume){
 // The last feather is a straight tangent. Use metres in the same space
 // as the flown orbit including the longer caudal shaft.
 const double angle=.5*PI+spine/Radius+FMath::Atan2(plume,Radius);
 double lo=0,hi=1;
 for(int k=0;k<24;k++){const double m=.5*(lo+hi);if(PhaseAt(m)<angle)lo=m;else hi=m;}
 return .5*(lo+hi);
}
}
void FCloudDragon::BeginSlice(double side,bool flat){
 using namespace Crescent;
 if(Frozen||Glide||Storm.Busy()||Arc.Flying||Arc.Age<3.22||Act.SpinT<1.32||Act.JumpT<1.55)return;
 if(Mode!=ETravel::Air&&(Mode!=ETravel::Coil||Haven!=EHaven::None))return;
 const FVector f=FRotator(0.,Yaw,0.).Vector(),r=FVector::UpVector^f;
 const double lead=FMath::Clamp(8.+.13*Speed,9.,26.);
 double floor=Head.Z;
 // Reserve the annulus swept by the brush, not just the nose path.
 for(int i=-6;i<=9;i++)for(int j=-7;j<=7;j++){
    FVector p=Head+f*(lead+i*9.)+r*(j*9.);
    floor=FMath::Max(floor,double(Ground(p.X,p.Y))+6.);
    for(const auto& post:Cape::Pillars)if(FVector::DistSquared2D(post,p)<85.)floor=FMath::Max(floor,post.Z+31.);
 }
 if(floor-Head.Z>22.||Head.Z>Cape::FlightCeiling-91.)return;
 if(Mode==ETravel::Coil)Release();
 CancelSequence();
 const double fadeAge=Arc.Fired?Arc.Age:20.,fadeRange=Arc.Range,fadeSag=Arc.Sag;
 ResetBlade();
 auto& a=Arc;
 a.Remnant=fadeAge;a.Range=fadeRange;a.Sag=fadeSag;
 a.Flying=true;a.Held=true;a.Time=0.;a.Start=Head;a.Forward=f;a.Right=r;
 a.Initial=a.Tangent=FRotator(Tilt,Yaw,0.).Vector();a.Normal=r;a.Plane=FVector::UpVector;
 a.Slope=FMath::Clamp(Tilt,-39.,42.);a.LastPitch=Tilt;
 a.Side=flat?0.:side;a.Flat=flat;a.Cruise=FMath::Clamp(Desired,31.,138.);
 a.Attack=FMath::Clamp(Speed,2.,110.);a.Lead=lead;
 a.Lift=floor-Head.Z+19.;
 a.Mast=Head+f*lead+FVector::UpVector*a.Lift;
 a.Pivot=a.Mast;
 const double clearance=a.Mast.Z-Ground(a.Mast.X,a.Mast.Y);
 const double low=1.-S((clearance-31.)/53.);
 const double pitch=FMath::Max(-34.,a.Slope-(1.-S(FMath::Abs(a.Slope)/20.))*low*13.);
 a.Run=FRotator(FMath::Max(pitch,-FMath::Clamp((clearance-14.)*.92,8.,34.)),Yaw,0).Vector();
 // The uncharged sweep passes below the elevated chin, out to one side.
 const double cant=FMath::DegreesToRadians(16.+18.*(1.-low));
 a.Plane=r*((side<-.5?-1.:1.)*FMath::Cos(cant))+(a.Run^r)*FMath::Sin(cant);
 a.Normal=a.Plane^a.Run;
 TurnRate=Idle=QuietTime=ClimbOut=Swipe=SwipeAge=Grace=0.;
 PendingDive=PitchKey=PendingCoil=SeekingDepth=Automatic=Steering=false;
 LookYaw=Yaw;LookPitch=Tilt;
 if(SlashAudio[0]){SlashAudio[0]->SetPitchMultiplier(1.f);SlashAudio[0]->Play();}
 UE_LOG(LogTemp,Display,TEXT("CIRRUS_LIFT side=%.0f flat=%d pitch=%.2f z=%.2f"),a.Side,int(flat),a.Slope,Head.Z);
}
void FCloudDragon::FlySlice(double dt){
 using namespace Crescent;
 auto& a=Arc;
 if(a.Coasting||(!a.Fired&&a.Elapsed>=a.Snap))return;
 if(!a.Fired)dt=FMath::Min(dt,a.Snap-a.Elapsed);
 if(dt<1.e-7){a.Elapsed=a.Snap;a.Time=FArcCast::Loose;return;}
 a.Elapsed+=dt;
 if(!a.Fired&&a.Remnant<10.)a.Remnant+=dt;
 const double t=a.Elapsed;
 const FVector z=FVector::UpVector,prev=Head;
 const double oldRoll=Lean;
 const FVector valve=a.Start+a.Forward*(.67*a.Lead)+z*(.39*a.Lift);
 const FVector push=a.Forward*(.83*a.Lead)+z*(1.87*a.Lift);
 if(!a.Charged&&a.Held&&t>=Hold){
    a.Charged=true;a.ExtraLaps=1;
    double angle=FMath::DegreesToRadians(a.Flat?90.:a.Side*43.);
    const double pitch=FMath::Clamp(a.Slope,-24.,28.);
    a.Run=FRotator(pitch,Yaw,0.).Vector();
    a.Plane=(a.Run^a.Right)*FMath::Cos(angle)+a.Right*FMath::Sin(angle);
    a.Normal=(a.Plane^a.Run).GetSafeNormal();
    // For a pitched horizontal loop, reserve clearance for its low edge.
    const double bottom=Radius*(FMath::Sqrt(a.Run.Z*a.Run.Z+a.Plane.Z*a.Plane.Z)-a.Plane.Z);
    a.Entry=a.Mast+a.Forward*24.+z*FMath::Max(0.,bottom-7.);
    a.Pivot=a.Entry+a.Plane*Radius;
    a.Stage=a.Pivot;
    a.Finish=LoopStart+2.*Period;
    a.Snap=LoopStart+Period*(1.+SnapFraction(BodyMetres(),Quill*BodyScale));
    a.Reach=Distance+315.;
    UE_LOG(LogTemp,Display,TEXT("CIRRUS_ORBIT tilt=%.1f radius=%.1f"),FMath::RadiansToDegrees(angle),Radius);
 }
 if(a.Charged&&a.ExtraLaps==1&&a.Held&&t>=1.82){
    ++a.ExtraLaps;a.Snap+=Period;a.Finish+=Period;a.Reach+=315.;
 }
 // Effects have a local clock around release. Locomotion never rewinds.
 a.Time=FArcCast::Loose+t-a.Snap;
 if(t<Hold){
    Head=FMath::CubicInterp(a.Start,a.Initial*(a.Attack*Hold),valve,push*Hold,t/Hold);
 }else if(!a.Charged){
    const double stop=.78;
    Head=FMath::CubicInterp(valve,push*(stop-Hold),a.Mast,FVector::ZeroVector,
                            FMath::Clamp((t-Hold)/(stop-Hold),0.,1.));
 }else if(t<LoopStart){
    const double v=Radius*2.*PI/Period*(1.-.046*2.*PI);
    Head=FMath::CubicInterp(valve,push*(LoopStart-Hold),a.Entry,a.Run*(v*(LoopStart-Hold)),(t-Hold)/(LoopStart-Hold));
 }else{
    const double turns=FMath::Min((t-LoopStart)/Period,double(a.ExtraLaps+1));
    a.Alpha=PhaseAt(turns);
    Head=a.Pivot+Radius*(a.Run*FMath::Sin(a.Alpha)-a.Plane*FMath::Cos(a.Alpha));
    int lap=FMath::Min(a.ExtraLaps,FMath::FloorToInt(turns));
    if(lap>a.Laps){
       a.Laps=lap;
       if(SlashAudio[0]){SlashAudio[0]->SetPitchMultiplier(1.f+.13f*lap);SlashAudio[0]->Play();}
       UE_LOG(LogTemp,Display,TEXT("CIRRUS_TURN lap=%d time=%.3f"),lap+1,t);
    }
 }
 a.Path+=(Head-prev).Size();
 a.Bank=S(t/.46);
 a.Cam=a.Charged?S((t-Hold)/.92):0.;
 const FVector move=(Head-prev).GetSafeNormal(1.e-10,a.Tangent);
 a.Tangent=a.Charged?move:FMath::Lerp(move,a.Forward,S((t-.48)/.37)).GetSafeNormal(1.e-8,a.Forward);
 Speed=FVector::Distance(prev,Head)/dt;VelocityZ=(Head.Z-prev.Z)/dt;
 Lean=FMath::Lerp(Lean,0.,FMath::Min(1.,dt*11.));
 Tilt=FMath::Lerp(a.LastPitch,0.,S(t/.48));
 LookYaw=Yaw;LookPitch=Tilt;
 auto fade=[dt](double& value){value*=FMath::Exp(-dt*5.3);};
 fade(Foot);fade(Swim);fade(Sub);fade(Surge);fade(ExitBlend);fade(Bank);fade(CamBlend);fade(Curl);
 Motion=1.;Tuck=.82*a.Bank;Nod=Gaze=0.;
 Gestures({},dt);Express({},dt);
 Unfurl=FMath::Max(0.,Unfurl-Speed*dt);
 Phase+=2.64*dt;
 Trace(prev,oldRoll);
 if(a.Fired&&t>=a.Finish)a.Coasting=true;
}
double FCloudDragon::StrikeWeight()const{
 using namespace Crescent;
 return Arc.Flying?S((Arc.Time-2.38)/.28)*(1.-S((Arc.Time-2.99)/.24)):0.;
}
void FCloudDragon::CastTail(){
 using namespace Crescent;
 auto& a=Arc;
 const double t=a.Elapsed,rel=t-a.Snap;
 const FVector up=FVector::UpVector;
 if(a.Charged){
    if(rel<-.85)return;
    // Retard the loin, then send a tightening pulse towards the quill.
    // On contact the last arc is concentric with the flown circle.
    const double mix=S((rel+.85)/.38)*(1.-S((rel-.15)/.36));
    const double lash=(1.-S((rel+.29)/.17));
    FVector last=Joints[0].P;
    Joints[0].P*=1.-mix;
    for(int k=1;k<=Links;k++){
       const FVector natural=Joints[k].P-last;last=Joints[k].P;
       const double s=ArcAt((k-.5)*.125);
       double u=S((s-BodyMetres()*.36)/(BodyMetres()*.57));
       const double wave=FMath::Exp(-FMath::Square((rel+.54-.24*u)/.158));
       double h=a.Alpha-s/Radius-.97*wave*u*lash;
       FVector back=-a.Run*FMath::Cos(h)-a.Plane*FMath::Sin(h);
       FVector dir=FMath::Lerp(natural.GetSafeNormal(),back,mix).GetSafeNormal(1.e-9,back);
       Joints[k].P=Joints[k-1].P+dir*LinkStep(k);
    }
    return;
 }
 // The shoulder is the pivot. Wind the loin up first and pass the
 // reversal down the tail. The skull never rotates with the whip.
 const double amount=S((t-.15)/.48);
 FVector last=Joints[0].P;
 Joints[0].P*=1.-amount;
 for(int k=1;k<=Links;k++){
    const FVector natural=Joints[k].P-last;last=Joints[k].P;
    const double s=(k-.5)*.125,u=SkinAt(s)/SkinSpan();
    const double gather=S((t-.24-.41*u)/.49);
    const double lead=.27*(1.-S((u-.068)/.82));
    const double roll=2.05*(S((rel+.38+lead)/.67)-S((.38+lead)/.67));
    const double local=(TailInsert>0.?roll-.0041:roll+.104)*S((s-5.)/24.);
    const double bend=3.60*S((s-3.4)/37.)-.50*S((s-54.)/18.);
    const double counter=.52*FMath::Sin(PI*u)*FMath::Sin(PI*gather);
    double th=-PI+gather*(bend+local)-counter;
    FVector dir=a.Run*FMath::Cos(th)+a.Plane*FMath::Sin(th);
    // Keep a small separation between returning shoulder and haunch.
    const double follow=S((rel-.008)/.24);
    dir+=a.Normal*(.175*FMath::Sin(2.*PI*u)*gather
                   -.36*follow*FMath::Sin(PI*u)*S((s-5.)/12.));
    dir=FMath::Lerp(natural.GetSafeNormal(),dir,amount).GetSafeNormal(1.e-9,-a.Forward);
    Joints[k].P=Joints[k-1].P+dir*LinkStep(k);
 }
}
void FCloudDragon::RejoinWhip(){
 // Hand back the posed curve itself. Otherwise the first free-flight
 // frame would replace a folded whip with the old straight path.
 auto& a=Arc;
 Latest=0;Moved=0.;Ribbon[0]={Head,Lean};
 for(int i=1;i<Capacity;i++){
    double k=RigAt(i*Step/BodyScale)*8.;
    int j=FMath::Min(int(k),Links-1);
    FVector p=FMath::Lerp(Joints[j].P,Joints[j+1].P,k-j);
    Ribbon[Capacity-i]={Head+p,0.,Yaw};
 }
 a.Flying=false;a.Coasting=false;
 Tuck=0.;Desired=a.Cruise;LookYaw=Yaw;
 Tilt=LookPitch=a.Charged?FMath::Clamp(a.Slope,-24.,28.):0.;
 Idle=0.;Grace=.43;
}
void FCloudDragon::PrepareWave(){
 using namespace Crescent;
 auto& a=Arc;
 if(a.Fired||a.Elapsed<a.Snap-.52)return;
 const auto tip=BrushTip();
 a.Sweep.Add({tip,a.Time});
 if(a.Elapsed+1.e-6<a.Snap||a.Sweep.Num()<2)return;
 const FVector radial=tip-a.Pivot;
 const FVector motion=tip-a.Sweep[a.Sweep.Num()-2].Tip;
 if(radial.SizeSquared()<1.){a.Flying=false;a.Bank=0.;return;}
 // Translation is along the outward radius. The cutting edge lies on
 // its perpendicular, along the arc swept by the physical tail.
 a.Axis=radial.GetSafeNormal();
 a.Span=(a.Axis^a.Normal).GetSafeNormal(1.e-8,a.Plane);
 a.Sag=FMath::Clamp(9.5/radial.Size(),.16,.46);
 a.Fired=true;a.Age=0.;a.Remnant=20.;a.Launch=tip;a.Range=a.Reach;
 for(double s=1.;s<a.Reach;s+=1.75){
    FVector p=tip+a.Axis*s;
    float land=Cape::Height(p.X,p.Y);
    if((land>0.&&p.Z<land+1.45)||p.Z< -29.){a.Range=s;break;}
 }
 if(SlashAudio[1])SlashAudio[1]->Play();
 UE_LOG(LogTemp,Display,TEXT("CIRRUS_RELEASE seconds=%.3f path=%.2f tip=%s range=%.1f dir=%s speed=%.2f radius=%.2f along=%.4f"),a.Elapsed,a.Path,*tip.ToString(),a.Range,*a.Axis.ToString(),motion.Size()/FMath::Max(.0001,a.Time-a.Sweep[a.Sweep.Num()-2].At),radial.Size(),motion.GetSafeNormal()|a.Axis);
}
void FCloudDragon::SliceCamera(FVector& anchor,FVector& aim,FVector& delta,double& fov)const{
 using namespace Crescent;
 const auto& a=Arc;
 const double blend=S(a.Cam);
 const double track=a.Fired?S(a.Age/.76):0.;
 FVector up=FVector::UpVector;
 // Approach from the outside of the chosen orbit. S needs an elevated
 // broadside camera for the horizontal sweep to stay legible.
 const FVector side=a.Normal.Z<-.26?-a.Normal:a.Normal;
 FVector arm=side*109.-a.Run*(21.+track*38.)+up*(14.+4.*track);
 if(a.Flat)arm=up*104.+a.Right*34.-a.Forward*(53.+track*24.);
 // Start at the shoulder, then frame the full disc as the neck enters it.
 const double settle=S((a.Elapsed-.72)/.88);
 const FVector subject=Head+.22*Joints[Links/3].P;
 FVector centre=FMath::Lerp(subject,a.Pivot,settle);
 centre=FMath::Lerp(centre,Head+.37*Joints[Links/2].P,track*.61);
 FVector focus=centre+track*a.Axis*34.;
 anchor=FMath::Lerp(anchor,centre,blend);
 aim=FMath::Lerp(aim,focus,blend);
 delta=FMath::Lerp(delta,arm,blend)-a.Forward*(140.*blend*(1.-blend));
 fov=FMath::Lerp(fov,68.+6.*track,blend);
}
void FCloudDragon::InitBlade(){
 auto* owner=Mesh->GetOwner();
 Blade=NewObject<UProceduralMeshComponent>(owner,TEXT("CloudCrescent"));
 Blade->SetupAttachment(Mesh);
 Blade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Blade->SetCanEverAffectNavigation(false);
 Blade->SetCastShadow(false);
 Blade->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_MoonSilk.M_MoonSilk")));
 Blade->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_SaltCloud.M_SaltCloud")));
 Blade->SetMaterial(2,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_SilkWash.M_SilkWash")));
 Blade->SetVisibility(false);Blade->RegisterComponent();
 Condensation=NewObject<UProceduralMeshComponent>(owner,TEXT("TailCondensation"));
 Condensation->SetupAttachment(Mesh);
 Condensation->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Condensation->SetCanEverAffectNavigation(false);
 Condensation->SetCastShadow(false);
 Condensation->SetMaterial(0,Blade->GetMaterial(1));
 Condensation->SetVisibility(false);Condensation->RegisterComponent();
 if(!FParse::Param(FCommandLine::Get(),TEXT("nosound"))){
    const TCHAR* paths[]={TEXT("/Game/World/S_SkyWind.S_SkyWind"),TEXT("/Game/World/S_SkyRing.S_SkyRing"),TEXT("/Game/World/S_SkySurf.S_SkySurf")};
    for(int i=0;i<3;i++){
       auto* sound=NewObject<UAudioComponent>(owner);
       sound->SetupAttachment(Mesh);
       sound->SetAutoActivate(false);sound->bAllowSpatialization=false;
       auto* clip=LoadObject<USoundWave>(nullptr,paths[i]);
       if(!clip)continue;
       sound->SetSound(clip);sound->SetVolumeMultiplier(i==1?.72f:.56f);
       sound->RegisterComponent();SlashAudio[i]=sound;
    }
 }
 UE_LOG(LogTemp,Display,TEXT("CIRRUS_READY cloud=%d water=%d silk=%d mist=%d audio=%d"),
   int(Mist!=nullptr),int(SurfaceFX!=nullptr),int(Blade->GetMaterial(0)!=nullptr&&Blade->GetMaterial(2)!=nullptr),
   int(Blade->GetMaterial(1)!=nullptr),int(SlashAudio[0]&&SlashAudio[1]&&SlashAudio[2]));
}
void FCloudDragon::UpdateWake(bool clear){
 if(!clear&&!Arc.Fired){
    if(Arc.Remnant<10.)for(auto* mat:{SurfaceFX,Mist}){
       if(mat)mat->SetVectorParameterValue(TEXT("WavePhase"),FLinearColor(Arc.Remnant,Arc.Range,Arc.Sag,1.f));
    }
    return;
 }
 auto vector=[](FVector v){return FLinearColor(v.X,v.Y,v.Z,1.f);};
 for(auto* mat:{SurfaceFX,Mist}){
    if(!mat)continue;
    if(!clear){
       mat->SetVectorParameterValue(TEXT("WaveBase"),vector(Arc.Launch));
       mat->SetVectorParameterValue(TEXT("WaveRun"),vector(Arc.Axis));
       mat->SetVectorParameterValue(TEXT("WaveUp"),vector(Arc.Span));
    }
    mat->SetVectorParameterValue(TEXT("WavePhase"),clear?FLinearColor::Black:FLinearColor(Arc.Age,Arc.Range,Arc.Sag,1.));
 }
}
void FCloudDragon::ResetBlade(){
 if(Arc.Fired||Arc.Remnant<10.)UpdateWake(true);
 if(Blade&&Blade->IsVisible()){Blade->ClearAllMeshSections();Blade->SetVisibility(false);}
 for(auto* audio:SlashAudio)if(audio)audio->Stop();
 Arc=FArcCast{};
}
namespace Crescent {
struct FStrokes {
 TArray<FVector> P;
 TArray<FVector2D> UV;
 TArray<int32> Tri;
 TArray<FColor> Dye;
 FVector Eye,Center;
 void Stroke(FVector at,FVector tangent,double width,float light,FColor color,bool start){
    auto edge=((Eye-at)^tangent).GetSafeNormal(1.e-9,FVector::UpVector)*width;
    int i=P.Num();
    P.Add((at-Center-edge)*100.);P.Add((at-Center+edge)*100.);
    Dye.Add(color);Dye.Add(color);
    UV.Emplace(-1.,light);UV.Emplace(1.,light);
    if(!start&&i>=2)Tri.Append({i-2,i-1,i,i,i-1,i+1});
 }
 void Glint(FVector a,FVector b,double w,float intensity,FColor tint){
    auto t=b-a;
    Stroke(a,t,.09*w,0,tint,true);
    Stroke(FMath::Lerp(a,b,.78),t,w,intensity,tint,false);
    Stroke(b,t,.34*w,intensity*.45,tint,false);
 }
 void Puff(FVector at,FVector vec,double radius,double height,float strength,float seed,float warm,float threshold=.016f){
    if(strength<threshold)return;
    int i=P.Num();
    FColor hue(255*seed,255*FMath::Min(strength,1.f),255*warm,255);
    FVector view=(Eye-at).GetSafeNormal();
    FVector side=(view^vec).GetSafeNormal(1.e-8,FVector::RightVector);
    FVector up=side^view;
    for(int j=0;j<4;j++){
       double x=j%2,y=j/2;
       P.Add((at-Center+side*(radius*(2.*x-1.))+up*(height*(1.-2.*y)))*100.);
       UV.Emplace(x,y);Dye.Add(hue);
    }
    Tri.Append({i,i+1,i+2,i+2,i+1,i+3});
 }
 void Wash(FVector edge,FVector drift,FVector billow,double v,double gain,double age,bool start){
    constexpr int N=10;
    for(int j=0;j<=N;j++){
       double u=double(j)/N;
       int i=P.Add((edge+drift*u+billow*(4.*u*(1.-u))-Center)*100.);
       Dye.Emplace(uint8(255.*FMath::Min(1.,age/3.)),uint8(255.*FMath::Clamp(gain,0.,1.)),0,255);
       UV.Emplace(u,v);
       if(j&&!start)Tri.Append({i-N-2,i-N-1,i,i,i-1,i-N-2});
    }
 }
 void Push(UProceduralMeshComponent* mesh,int id){
    if(!Tri.IsEmpty())mesh->CreateMeshSection(id,P,Tri,{},UV,Dye,{},false);
    else if(mesh->GetNumSections()>id)mesh->ClearMeshSection(id);
 }
};
}
void FCloudDragon::ClearSlip(){
 Plume.Reset();
 SlipTime=-1.;SlipPhase=LastDrop=Vapor=TrailView=0.;
 if(Condensation)Condensation->SetVisibility(false);
}
void FCloudDragon::DrawSlip(double dt){
 using namespace Crescent;
 if(!Condensation)return;
 const auto tip=BrushTip();
 // Resample the last moving point on the tail, not the root or a slot on the spine.
 // A cold start, teleport or a camera change must not draw a bridge in world space.
 const FVector segment=tip-SlipTip;
 const double travel=segment.Size();
 const bool active=Mode==ETravel::Air&&!Arc.Flying&&!Storm.Held&&!Glide&&tip.Z>5.&&Head.Z>8.;
 // While the stored spiral unwinds, the brush can swing sideways faster than
 // the head advances. Let the electrical discharge lead until the tail clears it.
 const double released=Storm.Driving()?S((((tip-Storm.Launch)|Storm.Axis)-BodyMetres()*.75)/BodyMetres()):1.;
 const double strength=active?released*S((Speed-(MaxRun-18.))/13.)*(1.-S((Head.Z-8900.)/10400.)):0.;
 if(!Frozen){
    Vapor=strength;
    if(SlipTime>=0.&&Clock>SlipTime&&travel<Speed*(Clock-SlipTime)*1.9+13.&&travel>.001&&strength>.001){
       const FVector along=segment/travel;
       constexpr double pitch=2.1;
       for(double d=pitch-LastDrop;d<=travel;d+=pitch){
          SlipPhase+=pitch;
          Plume.Add({SlipTip+along*d,along,FMath::Lerp(SlipTime,Clock,d/travel),SlipPhase,strength});
       }
       LastDrop=FMath::Fmod(LastDrop+travel,pitch);
    }else LastDrop=0.;
    SlipTime=strength>.001?Clock:-1.;
    SlipTip=tip;
    int expired=0;
    while(expired<Plume.Num()&&Clock-Plume[expired].Born>=PlumeLife)++expired;
    if(expired)Plume.RemoveAt(0,expired,EAllowShrinking::No);
 }
 RenderSlip();
}
void FCloudDragon::RenderSlip(){
 using namespace Crescent;
 if(Plume.IsEmpty()){
    if(Condensation->IsVisible()){Condensation->ClearAllMeshSections();Condensation->SetVisibility(false);}
    return;
 }
 FStrokes fog;
 fog.Center=Head;fog.Eye=Lens->GetComponentLocation()*.01;
 // Two faint cores expand into broken filaments. Advect old points in the
 // prevailing wind and project less opacity when looking down their axis.
 for(const FStrand& q:Plume){
    const double age=Clock-q.Born,u=FMath::Clamp(age/PlumeLife,0.,1.);
    // Spread the core early. Let old vapour drift and dissipate along the
    // flight path instead of fading the whole trail when thrust stops.
    const double spread=.55*u+.45*FMath::Sqrt(u);
    const double fade=FMath::Pow(1.-u,.64)*(1.+.19*u);
    double w=q.Seed;
    const FVector r=(FVector::UpVector^q.Along).GetSafeNormal(1.e-7,FVector::RightVector);
    const FVector up=q.Along^r;
    const FVector at=q.At+FVector(3.4,1.28,.57)*age
       +r*(spread*(.46*FMath::Sin(.126*w)+.55*FMath::Cos(.051*w))+u*u*1.41*FMath::Sin(.018*w))
       +up*(spread*.62*FMath::Sin(.077*w)+u*u*.81*FMath::Cos(.025*w));
    const FVector look=fog.Eye-at;
    const double side=(look.GetSafeNormal()^q.Along).Size();
    const double alpha=q.Weight*S(age/.041)*fade*S((look.Size()-4.)/8.)
        *(.32+.68*side)*(.728+.203*FMath::Sin(w*.073)+.067*FMath::Cos(w*.169));
    if(alpha<.016)continue;
    for(int i:{-1,1}){
       const double b=i*.87+w*.051,seed=FMath::Frac(q.Seed*.10619+(i==1?.41:.02));
       const double width=.29+spread*2.16+(.046+.19*spread)*FMath::Sin(b*3.6);
       const FVector c=at+r*(i*(.29+.86*u)+(.073+.46*u)*FMath::Cos(b*2.1))
                         +up*((.078+.51*u)*FMath::Sin(b*1.6));
       fog.Puff(c,q.Along,width,1.4+side*(3.8+1.41*u),alpha*(.247-.066*u),seed,.7,1.f/255.f);
    }
 }
 fog.Push(Condensation,0);
 Condensation->SetVisibility(!fog.P.IsEmpty());
}
void FCloudDragon::DrawSlice(){
 using namespace Crescent;
 if(!Arc.Active()){ResetBlade();return;}
 if(!Blade)return;
 auto& a=Arc;
 UpdateWake();
 FStrokes light,mist,wash;
 wash.Center=Head;
 light.Center=mist.Center=Head;
 light.Eye=mist.Eye=Lens->GetComponentLocation()*.01;
 const FVector z=FVector::UpVector;
 const FColor jade(95,199,172),milk(201,239,235),gold(255,198,114);
 const double t=a.Time,age=a.Fired?a.Age:0.;
 // A glint travels from the root of the brush into the central quill.
 // No stationary ring is left hanging behind the loop.
 // During a held cast, fine, wind-drawn threads travel down the outside
 // of the actual turning spine. They converge into the brush on exit.
 const double charge=S((a.Elapsed-.36)/.9)*(a.ExtraLaps?1.:0.)*(1.-S((t-2.27)/.48));
 if(charge>.001)for(int k=0;k<=a.ExtraLaps;k++){
    for(int i=0;i<=96;i++){
       const double u=i/96.,phase=u*5.5-3.8*a.Elapsed+2.09*k;
       const auto& j=Joints[12+int(u*(Links-14))];
       const double width=FMath::Sin(PI*u);
       const FVector radial=j.R*FMath::Cos(phase)+j.U*FMath::Sin(phase);
       const FVector p=Head+j.P+radial*(1.22+.56*width+.24*k);
       light.Stroke(p,j.F,.039+.123*width,charge*width*(.39+.16*FMath::Sin(1.4*phase)),k==0?milk:jade,i==0);
    }
 }
 const double energy=(a.Laps<a.ExtraLaps?0.:S((t-1.69)/1.11))*(1.-S(age/.176))*(1.+.18*a.ExtraLaps);
 if(energy>.001){
    FVector tip=BrushTip();
    const auto& end=Joints.Last();
    for(int side:{-1,1})for(int k=0;k<=88;k++){
       const double u=k/88.;
       const auto& j=Joints[FMath::Min(Links,Links-112+k*2)];
       double h=S((u-.56)/.44);
       double q=.39+.55*FMath::Sin(PI*u);
       FVector p=k<56?Head+j.P:FMath::Lerp(Head+end.P,tip,(k-56)/32.);
       p+=(j.R*(q*side)+j.U*(.34+.63*FMath::Sin(7.*u-4.*t)))*(1.-h);
       light.Stroke(p,j.F,.11+.49*u,energy*u*(side==1?.84:.49),side==1?milk:gold,k==0);
    }
    double power=S((t-2.6)/.33)*energy;
    light.Glint(tip+end.F*(power*3.6),tip-end.F*.16,.89,power*2.3,milk);
 }
 if(a.Sweep.Num()>2&&age<.29){
    // A non-interpolating cubic spline rounds corners in the old wake.
    // Clamp its last control point to the actual quill. Do not smooth
    // the positions used to measure the launch velocity.
    const int last=a.Sweep.Num()-1;
    auto knot=[&](int i){return a.Sweep[FMath::Clamp(i,0,last)].Tip;};
    bool first=true;
    for(int i=0;i<=last;i++){
       const double elapsed=(a.Fired?FArcCast::Loose+age:t)-a.Sweep[i].At;
       if(elapsed>.365)continue;
       FVector p=knot(i-1),q=knot(i),r=knot(i+1),s=knot(i+2);
       const int steps=FMath::Clamp(FMath::CeilToInt((r-p).Size()),3,15);
       for(int j=0;j<steps;j++){
          double u=double(j)/steps,h=1.-u;
          double old=elapsed-u*(a.Sweep[FMath::Min(i+1,last)].At-a.Sweep[i].At);
          double w=(1.-S(old/.281))*S((a.Sweep[i].At-2.18)/.57)*(1.-S(age/.156));
          FVector at=(p*(h*h*h)+q*(4.-6.*u*u+3.*u*u*u)+r*(4.-6.*h*h+3.*h*h*h)+s*(u*u*u))/6.;
          FVector direction=(q-p)*(h*h)+(r-q)*(1.+2.*u*h)+(s-r)*(u*u);
          light.Stroke(at,direction,.057+.413*w,w*(.18+.65*S((t-2.63)/.30)),milk,first);
          first=false;
       }
    }
 }
 if(a.Fired){
    FVector normal=a.Span^a.Axis;
    double far=TravelSpeed*age;
    double live=(1.-S((far-a.Range+38.)/66.));
    // Circular-arc sag. Invert s+sag*h*h/(19+.116*s) so the froth
    // and the volumetric field crest at exactly the front of the blade.
    auto point=[&](double u){
       double s=(far-19.*a.Sag*u*u)/(1.+.116*a.Sag*u*u);
       return a.Launch+a.Axis*s+(a.Span+normal*(Bow*u))*(u*(19.+.116*s));
    };
    double radius=19.+.116*far;
    // The tip paints one edge. A translucent, asymmetrical slipstream
    // follows it. All surface interactions use the same leading curve.
    double opening=.035+.965*S(age/.217);
    if(live>.001){
       for(int k=0;k<=146;k++){
          double v=2.*k/146.-1.,u=v*opening;
          double weight=FMath::Max(0.,1.-v*v);
          double taper=FMath::Pow(weight,.63);
          FVector edge=point(u);
          FVector tangent=point(u+.004)-point(u-.004);
          double length=radius*opening*taper*(1.+.26*a.Laps);
          double gain=(1.+.16*a.Laps)*live*S(weight*3.6)*S((edge.Z+.21)/1.65);
          double flow=1.+.28*FMath::Sin(v*3.8-1.4+age*4.)+.21*v;
          FVector drift=(-a.Axis*(.48*flow)+normal*(.136+.145*v)-a.Span*.116)*length;
          FVector curl=normal*(length*(.036+.094*v+.048*FMath::Sin(6.*v-7.*age)));
          wash.Wash(edge,drift,curl,v,gain,age,k==0);
          light.Stroke(edge,tangent,(.33+length*.028)*taper,gain*(1.72+.64*flow),milk,k==0);
       }
       for(int j=0;j<4;j++){
          const double left[]={-.99,-.68,-.27,-.93},right[]={.69,.94,.99,.21};
          for(int i=0;i<=76;++i){
             double h=i/76.,v=FMath::Lerp(left[j],right[j],h);
             double w=FMath::Sin(PI*h);
             double u=v*opening;
             double lag=(.022+j*.059)*(.31+.95*w)+.034*w*FMath::Sin(v*5.+age*4.+2.*j);
             FVector p=point(u)+(-a.Axis*lag+normal*(.023+.048*j*w*FMath::Cos(v*4.+j+age*3.)))*(radius*opening);
             double gain=live*w*w*S((p.Z+.25)/1.5);
             light.Stroke(p,point(u+.004)-point(u-.004),(.12+radius*.009)*w,
                          gain*(j==0?.86:.53),j==1?gold:jade,i==0);
          }
       }
       // The first eddies burst out at the quill and stay there as
       // the cut outruns them. They come apart into two wisps of cloud.
       if(age<.56){
          FRandomStream vapor(912);
          for(int i=0;i<47;i++){
             double q=(vapor.FRand()-.5)*2.,u=vapor.FRand();
             double life=age-.047*u;
             if(life<0.)continue;
             FVector dir=a.Span*q+normal*((u-.5)*.35);
             FVector p=a.Launch+dir*(4.+life*32.)+a.Axis*(life*(24.+18.*u)-4.*q*q);
             double w=(1.-S(life/.5))*(1.-.68*q*q)*S(life/.052)*S(p.Z/1.6);
             mist.Puff(p,dir,.61+life*3.,1.37+life*5.,w*.26,u,.82);
          }
       }
    }
    // Emit from the actual line of intersection with sea level. Particle
    // motion is deterministic in world time, including at 20 or 90 fps.
    if(age<6.5&&a.Launch.Z<FMath::Max(0.,-a.Axis.Z)*a.Range+250.){
       FRandomStream spray(8972);
       const double slanted=Bow*normal.Z;
       for(int k=0;k*.805<a.Range;k++){
          double track=(k+spray.FRand())*.805;
          if(track>a.Range)break;
          double half=19.+track*.116;
          double startZ=a.Launch.Z+track*a.Axis.Z;
          double discriminant=a.Span.Z*a.Span.Z-4.*slanted*startZ/half;
          if(discriminant<=0.)continue;
          const double root=FMath::Sqrt(discriminant);
          const double stable=a.Span.Z+(a.Span.Z>=0.?root:-root);
          if(FMath::Abs(stable)<1.e-8)continue;
          const int cuts=FMath::Abs(slanted)>1.e-6?2:1;
          for(int j=0;j<cuts;j++){
          const double h=j==0?-2.*startZ/stable:-half*stable/(2.*slanted);
          double v=h/half;
          double impact=track+a.Sag*h*v;
          double since=age-impact/TravelSpeed;
          if(impact>a.Range||FMath::Abs(v)>1.05||since<0.||since>3.65)continue;
          FVector p=a.Launch+a.Axis*track+(a.Span+normal*(v*Bow))*h;
          FVector out=normal-a.Span*(2.*Bow*v)+a.Axis*(.116*Bow*v*v);
          out.Z=0.;
          double foreshorten=FMath::Max(.34,out.Size());
          FVector outward=out.GetSafeNormal();
          if(Cape::Height(p.X,p.Y)>-.23)continue;
          double power=(1.-S((FMath::Abs(v)-.79)/.26))*S(track/12.)*(1.-S((impact-a.Range+19.)/19.));
          if(power<.02)continue;
          if(!a.HitSea){
             a.HitSea=true;
             if(SlashAudio[2])SlashAudio[2]->Play();
             UE_LOG(LogTemp,Display,TEXT("CIRRUS_WATER at=%s age=%.3f"),*p.ToString(),age);
          }
          FRandomStream hit(k*133+611);
          for(int dir:{-1,1}){
             FVector side=outward*(dir/foreshorten);
             double u=hit.FRand(),w=hit.FRand();
             const double life=since-(.013+.22*w);
             if(life<=0.)continue;
             double jet=9.3+7.7*u+2.01*FMath::Sin(track*.724)+2.19*FMath::Sin(track*.231);
             double y=life*jet*power-4.905*life*life;
             double speed=(5.2+7.3*w)*(.84+.31*u);
             if(y>-.3){
                FVector delta=side*speed+z*(jet*power-9.81*life);
                FVector at=p+side*(3.32+life*speed)+z*(1.05+y);
                double intensity=S(life*6.)*(1.-S((life-1.1)/1.48))*power;
                light.Glint(at-delta*.061,at,.091+.092*w,intensity*.39,milk);
                if(k%2==0)mist.Puff(at,delta,.78+life*1.44,1.66+life*1.01,
                      intensity*(.12+.30*w),u,.42+w*.54);
             }
             if(k%3==0){
                FVector crest=p+side*(4.63+6.95*since)+z*((3.26+w*2.7)*FMath::Exp(-.56*since));
                mist.Puff(crest,z+side*.51,2.3+w*2.,2.11+2.*u,power*(1.-S(since/2.8))*(.27+.34*u),u,.74);
             }
          }
          }
       }
    }
 }
 light.Push(Blade,0);mist.Push(Blade,1);wash.Push(Blade,2);
 Blade->SetVisibility(!light.P.IsEmpty()||!mist.P.IsEmpty());
}
}
