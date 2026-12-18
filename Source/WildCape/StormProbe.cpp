#include "Cape.h"
#include "CapeField.h"

// Fast non-rendered checks alongside the six controller-driven StormCheck
// scenarios. Use the same land, canopy, path sampling and substeps as play.
void AExplorer::ProbeStorm(){
 using namespace Eastern;
 auto& d=*Spirit;
 TGuardValue<UAudioComponent*> hold(d.ThunderSound[0],nullptr);
 TGuardValue<UAudioComponent*> pass(d.ThunderSound[1],nullptr);
 struct FProbe {const TCHAR* Label; int Hz;double Charge;};
 const FProbe tests[]={
    {TEXT("tap"),30,.24},{TEXT("middle"),30,1.34},{TEXT("full20"),20,2.40},
    {TEXT("full60"),60,2.40},{TEXT("full120"),120,2.40},{TEXT("wet"),30,2.40},
    {TEXT("ridge"),30,2.40},{TEXT("edge"),30,2.40},{TEXT("turn"),30,2.40},
    {TEXT("brake"),30,2.40},{TEXT("dive"),30,2.40},{TEXT("quick_recast"),60,.05}
 };
 double shorter=0.,reference=0.;
 for(int k=0;k<UE_ARRAY_COUNT(tests);++k){
    auto& sample=tests[k];
    double dt=1./sample.Hz;
    d.Place({-549.,-790.,780.},0.,0.);
    if(k==5){d.Place({-663.,-1070.,12.},0.);d.Travel(ETravel::Swim);d.Head.Z=1.12;d.Desired=d.Speed=11.;d.Prime();}
    if(k==6)d.Place({1940.,-350.,455.},0.,-17.);
    if(k==7)d.Place({2370.-Cape::Limit+408.,0.,470.},180.,0.);
    // With the extended dash the old test crossed the coast before
    // the swipe. Reserve enough open sea for the first second and braking.
    if(k==10)d.Place({-1710.,-1070.,12.},0.);
    d.ArmStorm();
    double charge=sample.Charge;
    while(charge>1.e-8){d.Integrate({},FMath::Min(charge,dt));charge-=dt;}
    d.FireStorm(false);
    const auto& s=d.Storm;
    double duration=s.End(),time=0.,clearance=1.e5,overrun=0.,length=0.,maxStep=0.;
    double first=.0;
    while(time<duration-1.e-8){
       FControls controls;
       auto prev=d.Head;
       if(k==8&&time>3.50&&time<5.32)controls.Steer=1.;
       if(k==9&&time>.9){d.StopStorm();controls.Slow=true;}
       if(k==10&&time>.87&&time<.90)d.Aim(0.,-165.,dt);
       double tick=FMath::Min(dt,duration-time);
       d.Integrate(controls,tick);
       time+=tick;
       double step=(d.Head-prev).Size();
       maxStep=FMath::Max(maxStep,step/tick);
       length+=step;
       if(time<=1.001)first=length;
       // A swimming head can drop below still water in a trough. Measure
       // its clearance from the seabed, and air clearance from the canopy.
       const double bottom=k==5?Cape::Height(d.Head.X,d.Head.Y):d.Ground(d.Head.X,d.Head.Y);
       clearance=FMath::Min(clearance,d.Head.Z-bottom);
       overrun=FMath::Max(overrun,FVector2D(d.Head.X-2370.,d.Head.Y).Size()-Cape::Limit);
    }
    bool ok=!d.Head.ContainsNaN()&&maxStep<712.;
    if(k<=4){
       if(k<=2)ok&=length>shorter+15.;
       if(k==2)reference=length;
       if(k>=2)ok&=FMath::Abs(reference-length)<2.&&length>4800.&&FMath::Abs(d.Speed-34.)<.1;
       shorter=length;
    }
    if(k==5)ok&=length>175.&&d.Mode==ETravel::Swim&&clearance>1.70;
    if(k==6)ok&=clearance>=4.8&&d.Head.Z>s.Launch.Z+120.;
    if(k==7)ok&=overrun<1.&&d.Speed<42.&&FMath::Abs(FMath::UnwindDegrees(d.Yaw-180.))>48.;
    if(k==8)ok&=d.Yaw>60.&&d.Yaw<115.&&length>4800.;
    if(k==9)ok&=s.Cancelled&&d.Speed<.1&&length<620.;
    if(k==10)ok&=s.Cancelled&&d.Mode==ETravel::Dive&&d.Speed<18.;
    double peak=s.Peak;
    if(k==11){
       for(int i=0;i<30;i++)d.Integrate({},dt);
       d.ArmStorm();
       ok&=d.Storm.Held;
       d.FireStorm(true);
    }
    if(!ok)++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("STORM_AUX %s ok=%d length=%.2f first=%.2f peak=%.2f actual=%.2f speed=%.1f gap=%.1f above=%.1f over=%.1f yaw=%.1f"),
      sample.Label,int(ok),length,first,peak,maxStep,d.Speed,clearance,d.Head.Z-s.Launch.Z,overrun,d.Yaw);
 }
 // Same clear sea and pitch at walking cruise, flight cruise and maximum
 // boost. Check progress at the surface, not just the final mode.
 for(const int hz:{20,60,120}){
    double lastDepth=0.;
    for(const double start:{34.,69.,FCloudDragon::CruiseLimit,FCloudDragon::MaxRun}){
       d.Place({-12900.,3200.,78.},114.,-46.);
       d.Speed=start;d.Desired=FMath::Min(FCloudDragon::CruiseLimit,start);
       FControls c;
       if(start>FCloudDragon::CruiseLimit){d.Surge=1.;c.Boost=true;}
       double entry=0.,low=0.,minDown=1.e5,carry=0.;
       int hits=0;
       bool okay=true;
       for(int i=0;i<hz*7;i++){
          const double z=d.Head.Z;
          const auto was=d.Mode;
          if(z<0.)c.Boost=false;
          d.Integrate(c,1./hz);
          if(was==ETravel::Air&&d.Mode==ETravel::Dive){
             ++hits;entry=d.Speed;carry=d.EntrySpeed;
          }
          if(z> -3.&&d.Head.Z<5.)minDown=FMath::Min(minDown,(z-d.Head.Z)*hz);
          if(d.Mode==ETravel::Swim||d.Mode==ETravel::Approach||d.Head.Z<Cape::Height(d.Head.X,d.Head.Y)+1.68)okay=false;
          low=FMath::Min(low,d.Head.Z);
       }
       okay&=hits==1&&d.Mode==ETravel::Dive&&!d.Glide&&-low>lastDepth+3.&&entry>start*.78&&minDown>start*.35;
       lastDepth=-low;
       if(!okay)++BadKeys;
       UE_LOG(LogTemp,Display,TEXT("PLUNGE_HZ hz=%d start=%.1f carry=%.1f crossing=%.1f minDown=%.1f depth=%.2f hits=%d ok=%d"),
          hz,start,carry,entry,minDown,-low,hits,int(okay));
    }
 }
 // The same 32 degree approach at low speed should skim, at speed it should dive.
 for(double start:{34.,FCloudDragon::CruiseLimit}){
    d.Place({-12900.,3200.,44.},114.,-32.);
    d.Desired=d.Speed=start;
    for(int frame=0;frame<180;frame++)d.Integrate({},1./60.);
    const bool ok=start<50.?d.Mode==ETravel::Air&&d.Head.Z>=4.8:d.Mode==ETravel::Dive&&d.Head.Z< -10.;
    if(!ok)++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("PLUNGE_ANGLE start=%.1f pitch=32 z=%.2f ok=%d"),start,d.Head.Z,int(ok));
 }
}
