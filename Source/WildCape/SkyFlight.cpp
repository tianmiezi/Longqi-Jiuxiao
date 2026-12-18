#include "CloudDragon.h"
#include "CapeField.h"

namespace Eastern {
namespace {
double Ease01(double x){
    x=FMath::Clamp(x,0.,1.);
    return x*x*(3.-2.*x);
}
double Relax(double gain,double dt){return 1.-FMath::Exp(-gain*dt);}
}

void FCloudDragon::FlyPath(const FControls& c,double pitch,double limit,double dt){
    const double h=Head.Z;
    const double space=Ease01((h-29500.)/50000.);
    const double clear=Ease01((h-Ground(Head.X,Head.Y)-14.)/62.);
    const bool evade=limit>Tilt&&limit>=pitch-.1&&limit>-65.;
    const bool action=Storm.Busy()||TurningBack||ClimbOut>0.;
    const double chain=action?0.:clear;
    ChainFlow=FMath::Lerp(ChainFlow,chain,Relax(5.4,dt));

    // Nose, neck and flight path have independent response times. Brake
    // angular motion before reaching the desired pitch, including reversals.
    const double delta=pitch-Tilt;
    // Spend the same curvature budget on a banked climb as on a level
    // bend. Preserve ground avoidance, orbit and explicit manoeuvres.
    const double omega=TurnRate*FMath::Cos(FMath::DegreesToRadians(Tilt));
    const double rate=FMath::RadiansToDegrees(Speed/12.9);
    const double roomForPitch=FMath::Sqrt(FMath::Max(0.,rate*rate-omega*omega));
    const double cap=FMath::Lerp(142.,97.,space);
    const double bound=FMath::Lerp(cap,FMath::Clamp(roomForPitch,28.,cap),chain*(1.-space));
    const double target=FMath::Clamp(delta*5.05,-bound,bound);
    PitchRate=FMath::Lerp(PitchRate,target,Relax(18.,dt));
    const double turn=FMath::Clamp(PitchRate*dt,-FMath::Abs(delta),FMath::Abs(delta));
    const double normal=delta*Relax(ClimbOut>0.?5.3:evade?10.5:8.65,dt);
    Tilt+=FMath::Lerp(normal,turn,evade?0.:chain);
    if(FMath::Abs(pitch-Tilt)<.0002){Tilt=pitch;PitchRate=0.;}
    const double lead=FMath::Clamp(delta*.49+PitchRate*.05,-16.,16.);
    LeadPitch=FMath::Lerp(LeadPitch,chain*lead,Relax(16.,dt));

    // Keep the travelled arc in world space. Side strokes belong to the
    // local spine frame, never to the rider or the previous path samples.
    const FVector nose=FRotator(Tilt,Yaw,0.).Vector();
    // A high summit can still be a low pass. Suppress the separate
    // orbital acceleration near rock and restore it over the cloud layer.
    const double upperLift=FMath::Max(Ease01((h-4050.)/6250.),FMath::Min(1.,ClearanceGain/.90));
    // Scale airborne acceleration only. A charged strike keeps its full
    // commanded speed. Ease back into cruise above the observation band.
    const double through23=Ease01((h-3070.)/3480.);
    const double free23=Ease01((h-10200.)/7950.);
    const double reach23=1.-Ease01((h-110000.)/42000.);
    double climbScale=Ride.Enabled&&!Storm.Busy()?
        1.+through23*reach23*FMath::Lerp(Ride.Guided22?-.33:-.20,Ride.Guided22?.043:.025,free23):1.;
#if WITH_EDITOR
    if(Cape::MatchFlight104()){
       const double layer22=Ease01((h-3460.)/4450.)*(1.-Ease01((h-102000.)/49000.));
       const double pacing22=Ride.Enabled&&!Storm.Busy()?(Ride.Guided22?.577:.339):0.;
       climbScale=1.-layer22*pacing22;
    }
#endif
    const double airspeed=FMath::Lerp(Speed,AirSpeed(h,Speed),upperLift)*climbScale;
    FVector wish=nose*airspeed;
    if(JadeField::Lunar()){
        // Keep the local east/west circuit at race speed. Accelerate
        // radial travel continuously as the lunar disc recedes. Integrate
        // in log height for matching ascent and return at any frame rate.
        constexpr double upper=8800000., onset=5600., scale=2720.;
        FVector v=JadeField::ApproachFrame33(h).UnrotateVector(nose)*Speed;
        const double drive=FMath::Clamp(v.Z,-780.,780.);
        const double dist=FMath::Max(0.,h-onset);
        const double gain=FMath::Min(1.+dist/scale,617.);
        const double up=drive>0.?Ease01((upper-h)/590000.):1.;
        const double climb=drive*up*dt;
        double dz=climb*gain;
        if(dist>0.&&gain<616.)dz=(dist+scale)*(FMath::Exp(climb/scale)-1.);
        Head.X+=v.X*dt;Head.Y+=v.Y*dt;
        Head.Z=FMath::Min(upper,h+dz);
        return;
    }
    const double room=FMath::Max(0.,Cape::FlightCeiling-h);
    if(wish.Z>0.)wish.Z*=FMath::Sqrt(Ease01(room/600000.));
    auto& path=SpacePath;
    // Outside the 120 km local mesh the global height pass remains in
    // charge. Mouse flight is never auto-yawed towards the home island.
    const bool offMap=path.Remote;
    const double minHeight=FOrbitPath::Flyover;
    if(offMap&&wish.Z<0.)wish.Z*=Ease01((h-minHeight)/2300.);
    if(wish.Z<0.&&path.Returning&&!SightDive){
        const double off=Ease01((path.FromHome*Cape::WorldRadius-970.)/4200.);
        wish.Z*=FMath::Lerp(1.,Ease01((h-30100.)/7800.),off);
    }
    // Resolve velocity independently from look. At altitude the flight
    // carries on across the pilot's turn or pitch release. Tangential and
    // radial components share a single thrust budget.
    FVector velocity=wish;
    if(h>=30000.||offMap){
        if(!path.WasHigh){path.Drift=wish;path.WasHigh=true;}
        const double gain=c.Slow?5.7:action?6.5:path.Returning?2.7:pitch<-8.?2.56:1.8;
        const double response=Relax(gain/FMath::Max(.0001,space),dt);
        path.Drift=FMath::Lerp(path.Drift,wish,response);
        if(FMath::Abs(wish.Z)<.01&&FMath::Abs(path.Drift.Z)<.08)path.Drift.Z=0.;
        if(path.Drift.Z>0.)path.Drift.Z=FMath::Min(path.Drift.Z,room*1.45);
        if(offMap&&path.Drift.Z<0.)path.Drift.Z=FMath::Max(path.Drift.Z,-FMath::Max(0.,h-minHeight)*1.65);
        velocity=path.Drift;
    }
    if(h<30000.||action||c.Slow||FMath::Abs(pitch)>.25||Speed<3.)path.FreeOrbit=false;
    Head+=velocity*dt;
    Head.Z=FMath::Min(Head.Z,Cape::FlightCeiling);
}
}
