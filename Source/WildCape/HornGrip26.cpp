#include "HornGrip26.h"
#include "LongqiXR.h"
#include "CloudDragon.h"
#include "FlightMesh.h"
#include "MotionControllerComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void ALongqiXR::ForgetClasp26(){
 Clasp26.Reset();PairOwns26=false;PausePalm26=MissingPair26=0.;
 if(Gloves26)Gloves26->SetVisibility(false);
}

// Release both grips, then show an open palm facing up. This is available
// even when controllers are chosen for movement. Reacquire after lowering.
bool ALongqiXR::PalmMenu27(double dt){
 bool visible=false;
 for(const auto& h:Tracked26){
    if(!h.Tracked||h.Curl>.205||h.Dorsal.Z>-.733)continue;
    const FVector p=Origin->GetRelativeRotation().Quaternion().RotateVector(h.J[0]-Frame.Eye);
    visible|=p.X>9.&&p.SizeSquared()<59.*59.&&p.Z> -42.&&p.Z<12.;
 }
 if(!visible)PalmReset27+=dt;else PalmReset27=0.;
 if(PalmReset27>.18)PalmLatch27=false;
 if(Held||PalmLatch27||Clasp26.Mask()!=0||Clasp26.Stage==Reins::EClasp26::Closing){PausePalm26=0.;return false;}
 PausePalm26=visible?PausePalm26+dt:FMath::Max(0.,PausePalm26-3.*dt);
 if(PausePalm26<.78)return false;
 PausePalm26=0.;PalmLatch27=true;
 UE_LOG(LogTemp,Display,TEXT("XR_PALM27 single open palm"));
 return true;
}
void ALongqiXR::DriveGloves26(double dt,bool engaged){
 using namespace Reins;
 // Any controller motion profile can still drive. The gaze/menu recogniser
 // is kept, but losing either hand never turns a glance into a flight input.
 // With no hands at all, leave the original gaze and controller profiles intact.
 if(!PairOwns26){
    // A released, face-up palm still opens the menu in controller mode.
    if(!Background&&!HeadsetOff&&PalmMenu27(dt))Intent.Menu=true;
    if(PadsOnly27()&&!Held&&!Frame.Pad[0].Valid&&!Frame.Pad[1].Valid){
       const bool open=Intent.Menu;
       Intent={};Intent.Menu=open;
    }
    return;
 }
 Intent.Thunder=false;
 const bool pad=Frame.Pad[0].Valid||Frame.Pad[1].Valid;
 const int mask=(Tracked26[0].Tracked?1:0)+(Tracked26[1].Tracked?2:0);
 if(LastCapture26!=mask||(Record&&CheckFrame%180==29)){
    UE_LOG(LogTemp,Display,TEXT("XR_HANDS26 tracked=%d owner=%d pads=%d action=%d paused=%d state=%s"),
       mask,PairOwns26,pad,engaged,Held,State26(Clasp26.Stage));
    LastCapture26=mask;
 }
 if(Background||HeadsetOff)return;
 const bool menu=PalmMenu27(dt);
 if(!Held&&(pad||PadsOnly27())){
    if(!pad)Intent={};
    Intent.Menu=menu;
    return;
 }
 if(Held){
    Intent.Menu=false;
    // Leave the pause panel in charge of pinch/dwell, but do not take the
    // player's hands away in the welcome scene or calibration menu.
    for(int side=0;side<2;++side)
       Clasp26.Reveal[side]=Tracked26[side].Tracked?1.:0.;
    return;
 }
 const auto before=Clasp26.Stage;
 const int pumps27=Clasp26.Weave.Events;
 const int oldMask=Clasp26.Mask();
 // Recalibration is explicit. No camera transforms are used between grips.
 auto flight=Clasp26.Step(Tracked26,Frame.Eye,Origin->GetRelativeRotation().Quaternion(),dt);
 if(Clasp26.Weave.Events!=pumps27&&Record)
    UE_LOG(LogTemp,Display,TEXT("XR_WEAVE27 f=%d n=%d thrust=%.3f"),CheckFrame,Clasp26.Weave.Events,Clasp26.Weave.Energy);
 if(Clasp26.Grabbed){
    if(Guided)UE_LOG(LogTemp,Display,TEXT("XR_TAKEOVER26 paired"));
    Guided=false;Steer=0.;Filter.UserTime25=0.;
 }
 if(!Clasp26.Firm()||Clasp26.Stage==EClasp26::Occluded||Clasp26.Loose>0.)Steer=0.;
 if(before!=Clasp26.Stage||oldMask!=Clasp26.Mask()||((Record||GripDemo26)&&CheckFrame%90==53&&mask)){
    UE_LOG(LogTemp,Display,TEXT("XR_GRIP26 f=%d state=%s hands=%d curl=%.2f,%.2f turn=%.3f pitch=%.3f thrust=%.3f guide=%d bound=%d"),
      CheckFrame,State26(Clasp26.Stage),mask,Tracked26[0].Curl,Tracked26[1].Curl,
      flight.Yaw,flight.Climb,flight.Throttle,Guided,Clasp26.Mask());
 }
 flight.Menu=menu;
 // Pinching remains exclusive to the pause panel. No charging, hand swapping
 // or controller wrist fallback in the intermediate recognition states.
 Intent=flight;
}

#if WITH_EDITOR || (PLATFORM_ANDROID && !UE_BUILD_SHIPPING)
// Tracking-frame fixtures in centimetres. They use the same 26-joint key
// ordering and the same validation, shape and driving code as runtime data.
namespace {
void ModelPalm26(Reins::FHand26& hand,int side,const FVector& palm,double bend,double size=1.,double bank=0.){
 const double s=side?1.:-1.;
 const FQuat yaw=FRotator(0.,-s*9.,s*(54.+bank)).Quaternion();
 const FVector x=yaw.GetAxisX(),y=yaw.GetAxisY()*s,z=yaw.GetAxisZ();
 auto at=[&](double a,double b,double c){return palm+size*(x*a+y*b+z*c);};
 hand.J[0]=palm;hand.J[1]=at(-4.95,.0,-.33);
 const double folded=FMath::Clamp(bend/70.,.0,1.);
 hand.J[2]=at(-2.72,-2.12,-.63);
 hand.J[3]=at(-.65,-4.38+.23*folded,-1.18-1.24*folded);
 hand.J[4]=at(1.36,-5.74+1.74*folded,-1.54-2.54*folded);
 hand.J[5]=at(3.39,-6.19+3.*folded,-1.9-3.08*folded);
 const double reach[]={4.25,4.7,4.28,3.42};
 const double lengths[][3]={{3.74,2.25,1.98},{4.04,2.63,2.2},{3.88,2.45,2.05},{3.24,1.96,1.82}};
 for(int i=0;i<4;i++){
    const double b=(i-1.5)*1.94,h=.37-.25*FMath::Square(i-1.4);
    const int a=7+5*i;
    hand.J[a-1]=at(-2.84,b*.72,-.13);
    hand.J[a]=at(reach[i],b,h);
    for(int k=0;k<3;k++){
       const double angle=FMath::DegreesToRadians(4.+i*2.+bend*(k==0?.61:k==1?1.50:1.95));
       const double fan=(i-1.45)*.091*(1.-.9*folded);
       const auto dir=(x*FMath::Cos(angle)+y*fan-z*FMath::Sin(angle)).GetSafeNormal();
       hand.J[a+k+1]=hand.J[a+k]+dir*(size*lengths[i][k]);
    }
 }
 hand.Read(FVector::ZeroVector,side);
}
}
#endif
#if PLATFORM_ANDROID && !UE_BUILD_SHIPPING
#include "SpaceCabinProof.inl"
#endif
#if WITH_EDITOR
void ALongqiXR::SampleDemo26(){
 Frame.Eye=FVector::ZeroVector;
 const double i=CheckFrame;
 auto ramp=[i](double a,double b){return FMath::SmoothStep(a,b,i);};
 auto pulse=[&](double a,double b,double c,double end){return ramp(a,b)-ramp(c,end);};
 const double present=pulse(22,65,751,793);
 const double roll=pulse(129,168,190,218)-pulse(218,254,269,298);
 const double rise=pulse(298,336,354,379)-pulse(386,415,434,460);
 const double push=pulse(468,492,512,541)-pulse(550,575,600,622);
 const double late=pulse(716,731,745,766);
 const double reach=pulse(31,52,65,90)+pulse(656,677,691,714);
 Frame.Head=FRotator(0.,25.*pulse(109,121,128,157),0.);
 for(int j=0;j<2;j++){
    const double side=j?1.:-1.;
    auto& h=Tracked26[j];
    // Left captures first, right remains live. The right releases first.
    const double hold=(j?pulse(84,106,625,642):pulse(53,69,650,667))+late;
    const double wave=(j?1.:.56)*reach;
    ModelPalm26(h,j,FVector(32.+8.3*push+4.*wave,side*(15.6+2.2*(1.-present)+5.4*wave),
        -35.+22.2*present+6.86*rise-side*6.*roll+wave*8.6),
        4.+42.*hold,1.,roll*side*8.-38.*wave);
    if(i<=21||i>793||(j==1&&((i>=307&&i<=310)||(i>=696&&i<=706))))h.Tracked=false;
    Frame.Hand[j].Valid=h.Tracked;
    Frame.Hand[j].At=h.J[0];
 }
}
void ALongqiXR::HandsTest27(){
 const int n=CheckFrame;
 Frame.Eye=FVector::ZeroVector;
 if(RouteTest27){
    if(n>=12&&n<282){
       auto& h=Tracked26[0];
       ModelPalm26(h,0,FVector(30.,-15.,-18.),3.,1.,n<84?124.:0.);
       auto& j=h.J;
       if((n>=206&&n<210)||(n>=246&&n<250))j[5]=j[10]+FVector(0.,.4,0.);
       Frame.Hand[0]=Reins::Articulate(Frame.Eye,j[1],j[0],j[7],j[22],j[12],j[5],j[10],j[15],j[25],true,MenuPinch27);
    }
    if(Held&&Panel){
       const int target=n<85?-1:n<184?2:n<223?0:n<270?1:-1;
       FVector aim=Panel->GetRelativeTransform().TransformPosition({0.,7.,FirstChoice27-(target+.5)*RowHeight27});
       Frame.Head=(Origin->GetRelativeRotation().Quaternion()*aim.Rotation().Quaternion()).Rotator();
    }
    return;
 }
 const auto rise=[n](int a,int b){return FMath::SmoothStep(double(a),double(b),double(n));};
 double wave=rise(281,295)-2.*rise(307,325)+2.*rise(337,355)-rise(373,389);
 wave-=rise(438,454)-2.*rise(471,488)+2.*rise(501,520)-rise(537,555);
 const double z=7.1*(rise(570,609)-2.*rise(618,663)+rise(671,715));
 for(int j=0;j<2;++j){
    auto& h=Tracked26[j];const double side=j?1.:-1.;
    ModelPalm26(h,j,FVector(32.,side*15.5,-15.+z+5.6*side*wave+.28*FMath::Sin(n*.67)),4.+42.*rise(30,54));
    if(j==0&&n>=602&&n<610)h.Tracked=false;
    Frame.Hand[j].Valid=h.Tracked;Frame.Hand[j].At=h.J[0];
 }
}
void ALongqiXR::Trial27(int n){
 if(!Spirit)return;
 auto assertTrial27=[&](bool ok,const TCHAR* which){
    if(!ok){AnyFailed=true;UE_LOG(LogTemp,Error,TEXT("XR_CHECK_FAIL %s f=%d page=%d cursor=%d held=%d"),which,n,Page,Cursor,Held);}
    else UE_LOG(LogTemp,Display,TEXT("XR_CHECK_OK %s f=%d"),which,n);
 };
 if(Probe27){
    if(FParse::Param(FCommandLine::Get(),TEXT("XRSpine27"))){
       const auto& v=Spirit->Joints;
       const auto point=[&](int k){return v[k].P;};
       const FVector a=point(96),b=point(306),c=point(470),e=point(592);
       const FVector front=point(557)-e;
       const auto dir=FRotator(0.,Spirit->Yaw,0.).RotateVector(FVector::RightVector);
       UE_LOG(LogTemp,Display,TEXT("XR_SPINE27 f=%d xyz=%.5f %.5f %.5f %.5f %.5f %.5f lat=%.4f %.4f %.4f %.4f"),
         n,e.X,e.Y,e.Z,front.X,front.Y,front.Z,a|dir,b|dir,c|dir,e|dir);
       if(WantCapture&&n%67==32)Snap(n);
    }
    if(n==25)assertTrial27(Spirit->Speed<.5,TEXT("rest"));
    if(n==242)assertTrial27(Spirit->Speed>10.&&Spirit->Rider.Grip27,TEXT("rise_from_rest"));
    if(n==383)assertTrial27(Clasp26.Weave.Events==1&&Spirit->Surge>.04,TEXT("weave_lrl"));
    if(n==544)assertTrial27(Clasp26.Weave.Events==2&&Spirit->Surge>.04,TEXT("weave_rlr"));
    if(n%18==0||n>=566){
       UE_LOG(LogTemp,Display,TEXT("XR_MOTION27 f=%d grip=%d pulses=%d speed=%.3f impulse=%.4f pitch=%.4f seat=%.4f"),
          n,Spirit->Rider.Grip27,Clasp26.Weave.Events,Spirit->Speed,Spirit->Surge,PitchGuide27,Seat->GetRelativeRotation().Pitch);
    }
    return;
 }
 auto* pc=Cast<APlayerController>(GetController());if(!pc)return;
 auto click=[&](const TCHAR* key,int at){
    if(n==at||n==at+2)pc->InputKey(FInputKeyEventArgs::CreateSimulated(
       FKey(key),n==at?IE_Pressed:IE_Released,n==at?1.f:0.f));
 };
 if(n==78)assertTrial27(Held&&Page==0&&Choices.Num()==3,TEXT("upturned_hand_menu"));
 if(n==181)assertTrial27(Held&&Page==2,TEXT("head_dwell"));
 if(n==219)assertTrial27(Page==6,TEXT("pinch_steering_page"));
 if(n==259)assertTrial27(Page==2&&HandsOnly27(),TEXT("pinch_hands_only"));
 click(TEXT("LongqiNeo_Right_B_Click"),284);
 if(n==293)assertTrial27(Held&&Page==0,TEXT("pad_return_in_hands_only"));
 if(n==300||n==303||n==350||n==363)pc->InputKey(FInputKeyEventArgs::CreateSimulated(
    FKey(TEXT("LongqiNeo_Left_Thumbstick_Y")),IE_Axis,n==300||n==350?-.95f:0.f,1));
 click(TEXT("LongqiNeo_Right_A_Click"),312);
 if(n==321)assertTrial27(Held&&Page==1,TEXT("pad_menu_in_hands_only"));
 click(TEXT("LongqiNeo_Right_B_Click"),328);
 click(TEXT("LongqiNeo_Right_B_Click"),338);
 if(n==359)assertTrial27(!Held&&HandsOnly27()&&Raw[ClimbAxis]==0.&&Spirit->Rider.Pitch==0.,TEXT("pad_flight_blocked"));
 click(TEXT("LongqiNeo_Left_Y_Click"),375);
 if(n==386)assertTrial27(Held&&Page==0,TEXT("left_pad_menu"));
 for(int k:{79,135,196,235,263,307,323,391})if(n==k)Snap(n);
}
#endif
bool ALongqiXR::CheckClasp26(){
#if WITH_EDITOR
 using namespace Reins;
 for(int hz:{18,24,36,48,72,90,120}){
    const double dt=1./hz;
    FClasp26 pair;
    FHand26 hh[2];
    FChoice c;
    double rest=0.,roll=0.,pitch=0.,throttle=0.,wrong=0.;
    bool ok=true;
    auto fault=[&](int line){
       UE_LOG(LogTemp,Warning,TEXT("XR_TRACE26 line=%d hz=%d state=%s cmd=%.3f,%.3f,%.3f brake=%d boost=%d curl=%.2f"),
        line,hz,State26(pair.Stage),c.Yaw,c.Climb,c.Throttle,c.Brake,c.Boost,hh[0].Curl);
       ok=false;
    };
    const FQuat rot=FRotator(0.,39.,0.).Quaternion();
    FVector from(0.);
    auto run=[&](double t,double curl,double diff=.0,double up=.0,double front=.0,int seen=3,bool shake=false){
       for(int k=0;k<FMath::CeilToInt(t*hz);k++){
          const double jiggle=shake?.62*FMath::Sin(1.77*k):0.;
          const FVector goal(diff,up,front);
          // Use a hand trajectory, including the reversal from full push to
          // full pull. A 20 cm instantaneous jump is tested separately below.
          if(t<=dt)from=goal;
          else from+=(goal-from).GetClampedToMaxSize(103.*dt);
          for(int j=0;j<2;j++){
             const double side=j?1.:-1.;
             auto& h=hh[j];
             const FVector p(32.+from.Z+jiggle,side*15.4,-14.+from.Y+.5*from.X*(-side)+side*jiggle);
             ModelPalm26(h,j,p,curl,j?.86:1.13);
             for(auto& joint:h.J)joint=rot.RotateVector(joint);
             if(!h.Read(FVector::ZeroVector,j))fault(__LINE__);
             if((seen&(1<<j))==0)h.Tracked=false;
          }
          c=pair.Step(hh,shake?FVector(2.*jiggle,.33*jiggle,jiggle):FVector::ZeroVector,rot.Inverse(),dt);
          if(shake)rest=FMath::Max(rest,FMath::Abs(c.Yaw)+FMath::Abs(c.Climb)+FMath::Abs(c.Throttle));
          if(c.Thunder||c.Menu)fault(__LINE__);
       }
    };
    run(.55,75.);if(pair.Firm())fault(__LINE__); // initially closed is never enough
    run(.34,0.);run(.48,53.,0.,0.,0.,1);if(pair.Firm()||pair.Mask()!=1||pair.Dock[0]<.999||c.Yaw!=0.||c.Climb!=0.)fault(__LINE__);
    run(.41,3.);run(.31,49.);if(!pair.Firm())fault(__LINE__);
    run(.74,52.,0.,0.,0.,3,true);
    run(dt,52.,12.,1.,1.);if(FMath::Abs(c.Yaw)>.001)fault(__LINE__);
    from=FVector::ZeroVector;
    run(.32,54.);run(.64,55.,13.);roll=c.Yaw;wrong+=FMath::Abs(c.Climb);
    run(.71,51.,-13.);if(c.Yaw>-.68)fault(__LINE__);
    run(.68,53.,0.,8.);pitch=c.Climb;wrong+=FMath::Abs(c.Throttle);
    run(.66,52.,0.,-8.);if(c.Climb>-.69)fault(__LINE__);
    run(.65,54.,0.,0.,10.);throttle=c.Throttle;if(!c.Boost)fault(__LINE__);
    run(.64,55.,0.,0.,-9.9);if(!c.Brake)fault(__LINE__);
    run(.49,52.);run(.051,55.,0.,0.,0.,1);
    if(!pair.Firm()||c.Yaw!=0.||c.Climb!=0.||c.Throttle!=0.)fault(__LINE__);
    run(.21,53.);if(!pair.Firm())fault(__LINE__);
    run(.25,53.,0.,0.,0.,1);run(.58,50.);if(pair.Firm()||pair.Mask()!=1||pair.Dock[1]>.001||c.Throttle!=.0)fault(__LINE__);
    run(.46,0.);run(.37,55.);if(!pair.Firm())fault(__LINE__);
    run(dt,53.,0.,0.,20.);
    if(pair.Stage!=EClasp26::Occluded||c.Throttle!=0.)fault(__LINE__);
    from=FVector::ZeroVector;
    run(.22,54.);if(!pair.Firm())fault(__LINE__);
    run(.62,0.);if(pair.Firm()||pair.Mask()!=0||pair.Reveal[1]<.999||pair.Dock[1]>.001||c.Yaw!=.0||c.Climb!=.0)fault(__LINE__);
    run(.34,3.,.0,.0,.0,0);
    if(pair.Reveal[0]>.001||pair.Reveal[1]>.001)fault(__LINE__);
    pair.Reset();
    run(.57,35.);
    if(!pair.Firm())fault(__LINE__);
    UE_LOG(LogTemp,Display,TEXT("XR_BASIC26 hz=%d ok=%d drift=%.5f right=%.3f rise=%.3f push=%.3f cross=%.3f"),hz,ok,rest,roll,pitch,throttle,wrong);
    if(!ok||rest>.001||roll<.68||pitch<.63||throttle<.9||wrong>.083)return false;
    for(int direction:{-1,1}){
       FWeave27 weave;
       auto bank=[&](double delta,double span,bool brake=false){
          for(int i=0;i<FMath::CeilToInt(span*hz);++i)weave.Step(delta,dt,brake);
       };
       for(int n=0;n<9;n++)bank((n%2?1.:-1.)*2.48,.13);
       bank(8.*direction,2.6);
       if(weave.Events!=0)return false;
       weave.Cancel();bank(9.*direction,.35);bank(-9.*direction,.35);bank(9.*direction,.35);
       if(weave.Events!=1||weave.Energy<.42)return false;
       bank(0.,.12,true);
       if(weave.Energy>0.)return false;
    }
 }
#endif
 return true;
}
