#pragma once
#include "ReinInput.h"

// All distances below are tracking-space centimetres. The eye, wrists and
// palm frame never include the vehicle transform, camera pitch or skull sway.
namespace Reins {
struct FHand26 {
 FVector J[26]{};
 FVector Ahead=FVector::ForwardVector,Across=FVector::RightVector,Dorsal=FVector::UpVector;
 double Width=6.2,Curl=0.;
 bool Tracked=false,Wrap=false;
 static double Unit(double u){return FMath::Clamp(u,0.,1.);}
 bool Read(const FVector& eye,int side){
    Tracked=false;
    for(auto& p:J)if(p.ContainsNaN()||FVector::DistSquared(p,eye)>100.*100.)return false;
    Width=FVector::Distance(J[7],J[22]);
    const double reach=FVector::Distance(J[12],J[1]);
    Ahead=J[12]-J[1];
    if(Width<3.1||Width>12.8||reach<4.2||reach>16.8||!Ahead.Normalize())return false;
    Across=(J[22]-J[7])*(side?1.:-1.);
    Across-=Ahead*(Ahead|Across);
    if(!Across.Normalize())return false;
    Dorsal=Ahead^Across;
    // Bend of the finger chain is invariant under wrist rotation and hand
    // size. The thumb is intentionally excluded: a pinch is a menu action.
    double curl[4]{};
    int valid=0,bentDigits=0;
    bool index=false,middle=false;
    for(int k=0;k<4;k++){
       const int a=7+k*5;
       const double l0=FVector::Dist(J[a+1],J[a]),l1=FVector::Dist(J[a+2],J[a+1]),l2=FVector::Dist(J[a+3],J[a+2]);
       if(l0<.72||l1<.39||l2<.32||l0>7.3||l1>5.7||l2>5.3||l0+l1+l2>15.6)continue;
       const FVector d=(J[a+3]-J[a+1])/(l1+l2);
       const double straight=.25*((J[a+1]-J[a])|Ahead)/l0+.75*(d|Ahead);
       const double bent=Unit((.91-straight)/.87);
       const double projected=((J[a+3]-J[a])|Ahead)/(l0+l1+l2);
       curl[valid++]=.65*bent+.35*Unit((.947-projected)/.70);
       if(curl[valid-1]>.308){
          ++bentDigits;
          if(k==0)index=true;
          if(k==1)middle=true;
       }
    }
    if(valid<3)return false;
    Wrap=bentDigits>=3&&index&&middle;
    for(int i=1;i<valid;++i)for(int k=i;k>0&&curl[k]<curl[k-1];--k)Swap(curl[k-1],curl[k]);
    Curl=valid==4?.5*(curl[1]+curl[2]):curl[1];
    // Bound missing fingertip/knuckle reconstructions before skinning.
    for(auto& p:J)if(FVector::DistSquared(p,J[0])>23.*23.)return false;
    if(FVector::DistSquared(J[0],J[1])>12.*12.)return false;
    Tracked=true;
    return true;
 }
};
enum class EClasp26:uint8 {Free,Ready,Closing,Held,Occluded,Release};
inline const TCHAR* State26(EClasp26 stage){
 switch(stage){
 case EClasp26::Ready:return TEXT("ready");
 case EClasp26::Closing:return TEXT("closing");
 case EClasp26::Held:return TEXT("gripped");
 case EClasp26::Occluded:return TEXT("interrupted");
 case EClasp26::Release:return TEXT("release");
 default:return TEXT("free");
 }
}
// Alternating bank beats. Physical excursion and dwell are checked before
// steering damping; a long bank cannot repeatedly score and jitter is ignored.
struct FWeave27 {
 int Last=0,Candidate=0,Strokes=0,Events=0;
 double Age=0.,Dwell=0.,Energy=0.,Cool=0.;
 void Cancel(){
    Last=Candidate=Strokes=0;Age=Dwell=Energy=Cool=0.;
 }
 void Step(double diff,double dt,bool brake){
    if(brake){Cancel();return;}
    Age+=dt;Cool=FMath::Max(0.,Cool-dt);
    Energy=FMath::Max(.0,Energy-dt*.414);
    if(Age>1.42){Strokes=0;Age=0.;if(FMath::Abs(diff)<3.9)Last=0;}
    const int toward=diff>=6.6?1:diff<=-6.6?-1:0;
    if(!Strokes&&FMath::Abs(diff)<3.9)Last=0;
    if(!toward||toward==Last){Candidate=0;Dwell=0.;return;}
    if(Candidate!=toward){Dwell=0.;Candidate=toward;}
    Dwell+=dt;
    if(Dwell<.085)return;
    if(Last!=0&&Age<.207)return;
    Last=toward;Age=Dwell=0.;Candidate=0;
    if(++Strokes>=3){
       if(Cool<=0.){
          Energy=FMath::Min(1.,Energy+.68);
          ++Events;Cool=.42;
       }
       Strokes=0; // One boost per complete triplet. Never double count the middle turn.
    }
 }
};
struct FClasp26 {
 FWeave27 Weave;
 EClasp26 Stage=EClasp26::Free;
 FVector Home[2]{},Last[2]{},Neutral[2]{};
 FHold25 Turn,Lift,Travel;
 // Bound is independent for each hand. Dock drives the mesh only. Home
 // and the vehicle always use the physical palm in tracking space.
 bool Bound[2]{},Blocked[2]{},Grabbed=false,Released=false;
 double Arm[2]{},ArmedFor[2]{},Closing[2]{},Open[2]{},Hidden[2]{},Dock[2]{};
 double TimeTogether=0.,Miss=0.,Loose=0.;
 double Reveal[2]{},Glow[2]{},ForwardTime=0.,PullTime=0.;
 int Mask()const{return int(Bound[0])+2*int(Bound[1]);}
 static double Axis26(double v,double dead,double limit){
    double u=FMath::Clamp((FMath::Abs(v)-dead)/(limit-dead),0.,1.);
    return FMath::Sign(v)*u*(.52+.48*u);
 }
 static double Slide(double old,double goal,double rate,double dt){
    return old+FMath::Clamp(goal-old,-rate*dt,rate*dt);
 }
 void ClearDrive(){
    Turn.Reset();Lift.Reset();Travel.Reset();ForwardTime=PullTime=0.;Weave.Cancel();
 }
 void Reset(){
    *this=FClasp26{};
 }
 bool Firm()const{return Stage==EClasp26::Held||Stage==EClasp26::Occluded;}
 void Detach(int s,bool lost){
    Bound[s]=false;Blocked[s]=lost;
    Closing[s]=Arm[s]=ArmedFor[s]=Open[s]=Hidden[s]=0.;
 }
 // Hands move anywhere tracked. Only starting a grab is restricted to
 // the comfortable region in front of the rider, one hand on either side.
 FChoice Step(const FHand26* hands,const FVector& eye,const FQuat& aligned,double seconds){
    const double dt=FMath::Clamp(seconds,.0001,.067);
    Grabbed=Released=false;
    FChoice cmd;
    FVector here[2]{};
    bool credible=true,visible=false;
    const bool wasFirm=Firm();
    Loose=0.;
    for(int s=0;s<2;s++){
       const auto& h=hands[s];
       const double side=s?1.:-1.;
       here[s]=h.Tracked?aligned.RotateVector(h.J[0]):Last[s];
       const FVector p=here[s]-aligned.RotateVector(eye);
       const double radial=p.Size();
       const bool seen=h.Tracked&&radial>11.&&radial<=100.;
       visible|=seen;
       const bool within=seen&&p.X>14.&&p.X<50.&&p.Z<7.&&p.Z> -39.&&radial<56.&&p.Y*side>4.&&p.Y*side<34.;
       const bool canSee=seen&&p.X>3.&&p.Y*side> -4.&&radial<72.;
       bool reliable=canSee;
       if(Bound[s]){
          const double gate=FMath::Min(20.,4.5+dt*205.+Hidden[s]*46.);
          reliable&=FVector::DistSquared(here[s],Last[s])<gate*gate;
          if(wasFirm)reliable&=FVector::DistSquared(here[s],Home[s])<25.*25.;
          if(!reliable){
             Hidden[s]+=dt;
             if(Hidden[s]>.152)Detach(s,true);
          }else{
             Hidden[s]=0.;Last[s]=here[s];
             Open[s]=h.Curl<.204?Open[s]+dt:0.;
             if(Open[s]>=.069)Detach(s,false);
          }
       }else{
          // A natural half-grip can also arrive already shaped. A fist
          // entering the field of view, an index point or a menu pinch
          // on its own cannot capture a horn. Reopen after a loss.
          Arm[s]=seen&&h.Curl<.26?Arm[s]+dt:0.;
          if(Arm[s]>=.052){ArmedFor[s]=2.;Blocked[s]=false;}
          else ArmedFor[s]=seen?FMath::Max(0.,ArmedFor[s]-dt):0.;
          const bool primed=ArmedFor[s]>0.;
          const bool ready=within&&!Blocked[s]&&h.Wrap&&h.Curl>.395&&(primed||h.Curl<.92);
          if(ready){
             if(Closing[s]<=0.||FVector::DistSquared(here[s],Neutral[s])>4.9*4.9){
                Neutral[s]=here[s];Closing[s]=0.;
             }
             Neutral[s]=FMath::Lerp(Neutral[s],here[s],1.-FMath::Exp(-dt/.055));
             Closing[s]+=dt;
             if(Closing[s]>=(primed?.077:.232)){
                Bound[s]=true;
                Home[s]=Neutral[s];Last[s]=here[s];
                Open[s]=Hidden[s]=Closing[s]=Arm[s]=ArmedFor[s]=0.;
             }
          }else Closing[s]=0.;
       }
       credible&=reliable;
       Loose=FMath::Max(Loose,Open[s]);
       // Visibility has no grab test. Opening a hand brings the glove
       // home. It fades only when tracking is lost or the hand is put down.
       const bool show=seen||(Bound[s]&&Hidden[s]<=.152);
       Reveal[s]=Slide(Reveal[s],show?1.:0.,show?9.1:8.2,dt);
       Dock[s]=Slide(Dock[s],Bound[s]?1.:0.,Bound[s]?5.8:6.6,dt);
       Glow[s]=Slide(Glow[s],Bound[s]?1.:0.,8.,dt);
    }
    const FVector span=here[1]-here[0];
    const bool separate=span.Y>12.&&span.Y<61.&&FMath::Abs(span.X)<18.&&FMath::Abs(span.Z)<18.;
    credible&=span.Y>10.&&span.Y<70.&&FMath::Abs(span.X)<29.&&FMath::Abs(span.Z)<33.;
    if(wasFirm&&Mask()==3){
       if(!credible){
          Stage=EClasp26::Occluded;Miss+=dt;ClearDrive();
          if(Miss>.152){
             Detach(0,true);Detach(1,true);
          }
       }else if(Loose>0.){
          ClearDrive();Miss=0.;
       }else{
          Stage=EClasp26::Held;Miss=Loose=0.;
          const FVector l=here[0]-Home[0],r=here[1]-Home[1];
          const double diff=l.Z-r.Z;
          const double mean=.5*(l.Z+r.Z);
          // Lowering just one hand banks with very little unintended dive.
          // Smooth common-mode lift. The difference of the wrists is allowed
          // to steer without feeding a step change into pitch at each crossover.
          const double isolated=FMath::Abs(mean)-.27*FMath::Max(.0,FMath::Abs(diff)-1.2);
          const double pitch=FMath::Sign(mean)*FMath::Max(.0,isolated);
          const double thrust=(l.X+r.X)*.5;
          cmd.Yaw=Turn.Push(Axis26(diff,2.05,14.6),dt,.046,.156,4.16);
          cmd.Climb=Lift.Push(Axis26(pitch,1.93,8.96),dt,.069,.181,3.24);
          cmd.Throttle=Travel.Push(Axis26(thrust,2.2,9.4),dt,.048,.155,4.25);
          // The filtered throttle may approach a stop from either side.
          // Require sustained physical travel; clear boost/brake on release
          // immediately, even when the throttle smoother still has momentum.
          ForwardTime=thrust>(ForwardTime>.12?7.6:8.8)&&cmd.Throttle>.64?ForwardTime+dt:0.;
          PullTime=thrust<(PullTime>.12?-7.6:-8.8)&&cmd.Throttle<-.64?PullTime+dt:0.;
          cmd.Boost=ForwardTime>.12;cmd.Brake=PullTime>.12;
          Weave.Step(diff,dt,thrust< -3.1||cmd.Throttle<-.176||cmd.Brake);
          Last[0]=here[0];Last[1]=here[1];
       }
    }else if(!wasFirm&&Mask()==3&&separate&&credible&&Loose<=0.){
       Stage=EClasp26::Closing;
       // Reset both neutral points together. The first hand can wait on
       // its branch while the other is still reaching or gesturing.
       for(int s=0;s<2;s++){
          if(TimeTogether<=0.)Neutral[s]=here[s];
          Neutral[s]=FMath::Lerp(Neutral[s],here[s],1.-FMath::Exp(-dt/.046));
       }
       TimeTogether+=dt;
       if(TimeTogether>=.093&&FMath::Min(Dock[0],Dock[1])>=.77){
          for(int s=0;s<2;s++){Home[s]=Neutral[s];Last[s]=here[s];}
          ClearDrive();Miss=Loose=0.;Grabbed=true;Stage=EClasp26::Held;
       }
    }else if(!wasFirm){
       TimeTogether=0.;
       Stage=Mask()||Closing[0]>0.||Closing[1]>0.?EClasp26::Closing:
         (Dock[0]>0.||Dock[1]>0.?EClasp26::Release:visible?EClasp26::Ready:EClasp26::Free);
    }
    if(wasFirm&&Mask()!=3){
       Released=true;Stage=EClasp26::Release;
       TimeTogether=Miss=Loose=0.;ClearDrive();
    }
    return cmd;
 }
};
}
