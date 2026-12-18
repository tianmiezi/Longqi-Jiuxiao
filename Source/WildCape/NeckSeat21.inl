// The simulated dragon may turn before the rider. No tracked pose is fed
// through these filters. They operate on the vehicle reference frame only.
void FCloudDragon::SeatMotion(double dt,bool quiet){
 auto& s=Ride;
 if(!s.Enabled)return;
 s.Quiet=quiet;
 const bool initialise=!s.Valid||dt<=0.;
 const double h=FMath::Clamp(dt,0.,.075);
 if(initialise){
    s.Valid=true;s.Following=false;s.Heading=s.FastYaw=s.TrailingYaw=Yaw;
    s.YawRate=s.Elevation=s.PitchVelocity=s.HeadRoll=s.FollowMix22=s.TourSeat=0.;
    s.FastPitch=s.TrailingPitch=0.;
 }
 const auto blend=[h](double value,double target,double response){
    return value+(target-value)*(1.-FMath::Exp(-h*response));
 };
 const auto headingBlend=[h](double value,double target,double response){
    return FMath::UnwindDegrees(value+FMath::UnwindDegrees(target-value)*(1.-FMath::Exp(-h*response)));
 };
 const auto sat=[](double v){return v/FMath::Sqrt(1.+v*v);};
 // Small corrections are absorbed by the neck. Turn follow builds
 // continuously, then stops without correcting every degree of heading.
 const double err=FMath::UnwindDegrees(Yaw-s.Heading);
 // Stay put through small turns. Once committed, settle closer to the
 // current travel direction, with hysteresis to prevent hunting.
 if(FMath::Abs(err)>(quiet?18.:13.))s.Following=true;
 if(FMath::Abs(err)<(quiet?6.:4.)&&FMath::Abs(s.YawRate)<3.)s.Following=false;
 s.FollowMix22=blend(s.FollowMix22,s.Following?1.:0.,s.Following?4.1:7.9);
 const double dead=FMath::Lerp(quiet?14.:8.5,quiet?4.1:2.2,s.FollowMix22);
 const double gap=FMath::Max(0.,FMath::Abs(err)-dead);
 const double x=FMath::Clamp(gap/(quiet?34.:29.),0.,1.);
 const double curve=x*x/(x*x+(1.-x)*(1.-x));
 const double amount=FMath::Abs(Tilt);
 // Use an almost linear middle for mid-gesture precision. Round both ends.
 const double u25=FMath::Clamp((amount-4.7)/42.3,.0,1.);
 const double ease25=u25<.132?u25*u25/.264:u25>.868?.868-FMath::Square(1.-u25)/.264:u25-.066;
 const double freePitch=FMath::Sign(Tilt)*(Tilt>=0.?45.:60.)*ease25/.868;
 // Only the optional scenic tour eases its saddle down on the way out.
 // Before this, a neutral headset spent 34 seconds above the horizon
 // looking at empty space. Use altitude, not the timeline or frame count:
 // a slower ascent, a pause or a late takeover must keep the same horizon.
 // Leave the tracked eye transform, body trajectory and quiet mode alone.
 double basePitch=freePitch;
 if(!Cape::MatchFlight104()){
    s.TourSeat=FMath::Clamp(s.TourSeat+(s.Guided22&&!quiet?h*.66:-h*.69),.0,1.);
    if(!quiet&&s.TourSeat>0.){
       const double height=Head.Z;
       const double valley=Ramp((height-1520.)/2360.);
       const double lip=Ramp((height-4260.)/6490.);
       const double limb=Ramp((height-10500.)/57400.);
       const double roof=FMath::Lerp(17.+11.*valley,2.,lip)-14.*limb;
       const double basin=Ramp((Sub-.32)/.64);
       const double tour=FMath::Clamp(FMath::Min(freePitch,roof)-9.2*basin,-60.,45.);
       basePitch=FMath::Lerp(freePitch,tour,Ramp(s.TourSeat));
    }
 }
#if WITH_EDITOR
 if(Cape::MatchFlight104()){
    // Retain the exact 1.0.4 position, heading and pitch for paired timings.
    const double target=FMath::Sign(err)*(quiet?41.:68.)*curve;
    const double acceleration=quiet?72.:137.;
    const double next=blend(s.YawRate,target,gap<=0.?13.:7.2);
    s.YawRate+=FMath::Clamp(next-s.YawRate,-acceleration*h,acceleration*h);
    if(FMath::Abs(s.YawRate)<.012&&gap<=0.)s.YawRate=0.;
    s.Heading=FMath::UnwindDegrees(s.Heading+s.YawRate*h);
    // No roll. A separate, limited pitch cue is available on the normal
    // setting. Leisure uses a level horizon, including on vertical climbs.
    const double guide=quiet?0.:FMath::Sign(Tilt)*(Tilt>=0.?22.:17.)*Ramp((amount-4.5)/60.);
    const double demand=FMath::Clamp((guide-s.Elevation)*3.03,-18.,18.);
    s.PitchVelocity=blend(s.PitchVelocity,demand,8.);
    s.Elevation=FMath::Clamp(s.Elevation+s.PitchVelocity*h,-17.,22.);
    const FVector forward=FRotator(0.,s.Heading,0.).Vector();
    s.Socket=forward*RiderEye().X;
    s.Eye=s.Socket+FVector::UpVector*RiderEye().Z;
 }else
#endif
 {
    const double target=FMath::Sign(err)*(quiet?39.:60.)*curve;
    const double acceleration=quiet?69.:114.;
    const double next=blend(s.YawRate,target,gap<=0.?13.:7.2);
    s.YawRate+=FMath::Clamp(next-s.YawRate,-acceleration*h,acceleration*h);
    if(FMath::Abs(s.YawRate)<.012&&gap<=0.)s.YawRate=0.;
    s.Heading=FMath::UnwindDegrees(s.Heading+s.YawRate*h);
    // Pivot the chain and saddle together. The seat follows the withers
    // a few tenths after the skull. Neither roll nor track pose is integrated.
    const double guide=quiet?0.:basePitch;
    const double gapPitch=guide-s.Elevation;
    const double settle25=FMath::Abs(gapPitch)<.39&&FMath::Abs(s.PitchVelocity)<1.22&&
        FMath::Abs(guide)>.01&&FMath::Abs(guide)<44.999;
    const double demand=settle25?0.:FMath::Clamp(gapPitch*5.02,-57.,52.);
    if(s.Stable27){
       // Integrate only the saddle. Retain the headset's full tracking pose.
       const int steps=FMath::Max(1,FMath::CeilToInt(h*120.));
       const double sub=h/steps;
       for(int k=0;k<steps;k++){
          const double gap27=guide-s.Elevation;
          const double accel=FMath::Clamp(66.*gap27-16.25*s.PitchVelocity,-155.,155.);
          s.PitchVelocity=FMath::Clamp(s.PitchVelocity+sub*accel,-43.,39.);
          const double value=s.Elevation+s.PitchVelocity*sub;
          s.Elevation=FMath::Clamp(value,-60.,45.);
          if(s.Elevation!=value)s.PitchVelocity=0.;
          if(FMath::Abs(gap27)<.083&&FMath::Abs(s.PitchVelocity)<.34){
             s.PitchVelocity=0.;
             if(quiet||FMath::Abs(guide)<.0001)s.Elevation=0.;
          }
       }
    }else{
       s.PitchVelocity=blend(s.PitchVelocity,demand,settle25?17.:10.1);
       const double stride=FMath::Clamp(s.PitchVelocity*h,FMath::Min(0.,gapPitch),FMath::Max(0.,gapPitch));
       s.Elevation=FMath::Clamp(s.Elevation+stride,-60.,45.);
       if(FMath::Abs(guide-s.Elevation)<.025){s.Elevation=guide;s.PitchVelocity=0.;}
    }
    const FQuat saddle=FRotator(s.Elevation,s.Heading,0.).Quaternion();
    s.Socket=saddle.GetAxisX()*RiderEye().X;
    s.Eye=s.Socket+saddle.GetAxisZ()*RiderEye().Z;
 }
 // Two cascaded angular responses propagate lead and counter-steer
 // back to the withers. Swimming has a longer lateral stroke.
 const double time=Clock;
 const double stroke=(1.25+2.40*Swim)*FMath::Sin(time*(1.86+.82*Swim));
 const double scan=stroke+FMath::Clamp(.52*Glance,-3.,3.);
 const double aim=Yaw+scan+FMath::Clamp(.19*TurnRate,-13.,13.);
 const double reach=quiet?34.*sat((Tilt+LeadPitch*.35)/37.):
    FMath::Clamp(basePitch+FMath::Clamp(.11*Tilt+.32*LeadPitch,-6.,6.),s.Elevation-15.,s.Elevation+13.);
 const double tilting=reach+1.38*FMath::Sin(1.73*time+.63)
                     +.66*FMath::Sin(2.77*time)-2.4*Swim;
 s.FastYaw=headingBlend(s.FastYaw,aim,11.);
 s.TrailingYaw=headingBlend(s.TrailingYaw,s.FastYaw,4.8);
 s.FastPitch=blend(s.FastPitch,tilting,8.6);
 s.TrailingPitch=blend(s.TrailingPitch,s.FastPitch,4.3);
 s.HeadRoll=blend(s.HeadRoll,FMath::Clamp(.25*Lean+.035*TurnRate,-12.,12.),5.6);
 const double front=43.*sat(FMath::UnwindDegrees(s.FastYaw-s.Heading)/43.);
 const double back=36.*sat(FMath::UnwindDegrees(s.TrailingYaw-s.Heading)/36.);
 constexpr int end=FNeckSeat::Link;
 const double step=BodyScale*.125;
 for(int j=end;j>=0;--j){
    const double u=1.-double(j)/end;
    const double w=Ramp(u);
    const double follow=Ramp((u-.13)/.84);
    const double bend=w*FMath::Lerp(back,front,follow);
    const double curvePitch=FMath::Lerp(s.TrailingPitch,s.FastPitch,follow);
    const double lift=FMath::Lerp(s.Elevation,quiet?curvePitch:FMath::Clamp(curvePitch,s.Elevation-17.,s.Elevation+14.),w)
        +FMath::Sin(UE_DOUBLE_PI*u)*.72;
    const FQuat frame=FRotator(lift,s.Heading+bend,w*s.HeadRoll).Quaternion();
    auto& p=s.Cover[j];
    p.F=frame.GetAxisX();p.U=frame.GetAxisZ();p.R=frame.GetAxisY();
    p.P=(j==end)?s.Socket:s.Cover[j+1].P+(.5*step)*(s.Cover[j+1].F+p.F);
    if(j==0){s.Nose=p.P;s.Skull=frame;}
 }
}
