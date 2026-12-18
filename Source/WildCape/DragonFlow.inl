// Included by DragonFlight.cpp, in namespace Eastern. Keep input, the
// head's world path, travelling body motion and framing separate.
double FCloudDragon::EyeShoulder()const{
 if(!Arc.Flying||!Arc.Charged)return 0.;
 // Make room on the outside of the bank just before broadside.
 return Ramp((.97-(Arc.Tangent|Arc.Run))/.80)*Ramp((Arc.Elapsed-.36)/.42)
       *(1.-Ramp((Arc.Elapsed-Arc.Finish+.30)/.30));
}

FQuat FCloudDragon::RiderBasis()const{
 const double bank=Fit(TurnRate/67.,-1.,1.)*2.1;
 const double roll=Act.HasSpin?5.3*FMath::Sin(FMath::DegreesToRadians(Act.Live.Roll)):0.;
 const FQuat course=FRotator(Tilt,Yaw,bank+roll).Quaternion();
 if(!Arc.Flying||!Arc.Charged)return course;
 // The trajectory can describe three whole circles. Keep the gaze on
 // the release bearing, carrying a small part of the lateral and vertical
 // movement into the sight line. Never roll the horizon with the orbit.
 const FRotator aim=Arc.Run.Rotation();
 const double wing=Arc.Tangent|Arc.Right;
 const FVector lane=Arc.Normal.Z<-.62?-Arc.Normal:Arc.Normal;
 const FQuat attack=FRotator(aim.Pitch+12.*Arc.Tangent.Z+lane.Z*10.*EyeShoulder(),
                              aim.Yaw+13.*wing+15.*EyeShoulder()*(lane|Arc.Right),
                              -4.7*FMath::Sin(Arc.Alpha)).Quaternion();
 const double blend=Ramp((Arc.Elapsed-.32)/.56)*(1.-Ramp((Arc.Elapsed-Arc.Finish+.45)/.45));
 return FQuat::Slerp(course,attack,blend).GetNormalized();
}

void FCloudDragon::StopCrest(){
 auto& b=Flow;
 b.Over=false;b.Exit=0.;b.Lockout=1.6;b.Rise=b.Window=b.MouseDip=0.;
 b.Rail=FVector3f::ZeroVector;b.Carry=b.Camera;
 PitchRate=LeadPitch=TurnRate=0.;
 LookYaw=Yaw;LookPitch=Fit(Tilt,-60.,58.);PitchKey=!b.ByMouse;
 Steering=false;
}

bool FCloudDragon::Crest(const FControls& c,double dt){
 auto& b=Flow;
 constexpr double lead=19.,r=6.8,feather=3.2,beta=218.*UE_DOUBLE_PI/180.;
 constexpr double arc=r*beta+feather;
 const bool clean=Mode==ETravel::Air&&!Glide&&!Storm.Busy()&&!Arc.Flying
    &&!TurningBack&&!c.Slow&&!SpacePath.Remote&&!SpacePath.Returning
    &&ClimbOut<=0.&&Act.SpinT>1.45&&Act.JumpT>1.72&&Head.Z<4400.;
 if(b.Over&&(!clean||c.Boost||Act.Queued>0)){
    StopCrest();
    if(Arc.Flying||Storm.Busy())b.Camera=b.Carry=0.;
 }
 if(!b.Over){
    b.Lockout=FMath::Max(0.,b.Lockout-dt);
    b.Exit+=dt;
    b.Camera=b.Carry*(1.-Ramp((b.Exit-.32)/1.27));
    b.Crossing=E(b.Crossing,0.,b.Exit<.62?1.35:3.7,dt);
    b.Window=FMath::Max(0.,b.Window-dt);
    if(Mode==ETravel::Coil||Arc.Flying||Storm.Held){
       b.Curve=E(b.Curve,0.,9.,dt);
       b.Sweep=E(b.Sweep,0.,10.,dt);
       b.Space=E(b.Space,0.,6.,dt);
    }
    if(!clean||b.Lockout>0.||c.Boost||Speed<15.||Speed>108.||ForestBlend>.24){
       b.Rise=b.Window=b.MouseDip=0.;
       return false;
    }
    // Require a real climb followed by an abrupt down command. A small
    // course correction, a level dive or a passing ridge never arms it.
    if(Tilt>38.&&VelocityZ>9.&&FMath::Abs(TurnRate)<43.){
       b.Rise=FMath::Min(32.,b.Rise+VelocityZ*dt);
       if(b.Rise>=16.)b.Window=.34;
    }else b.Rise=FMath::Max(0.,b.Rise-62.*dt);
    if(b.Window<=0.){b.MouseDip=0.;return false;}
    b.MouseDip*=FMath::Exp(-dt*3.);
    if((c.Pitch>-.7&&b.MouseDip<178.)||Tilt<25.)return false;
    b.Rise=b.Window=b.MouseDip=0.;
    const double ground=Ground(Head.X,Head.Y);
    if(Head.Z-ground<78.||Head.Z-Cape::LQ::Datum(Head)<80.)return false;
    const FVector f=FRotator(0.,Yaw,0.).Vector(),right=FVector::UpVector^f;
    // Clear both lanes, plus the recovery and the lateral camera boom.
    // Stay outside of overhangs and roost columns.
    for(int x=-7;x<=5;++x)for(int y=-3;y<=3;++y){
       const FVector p=Head+f*(7.*x)+right*(y*7.);
       if(Head.Z-Ground(p.X,p.Y)<44.||Cape::LQ::Grotto::Under(p))return false;
    }
    for(const FVector& spire:Cape::Pillars)
        if(FVector::DistSquared2D(Head,spire)<68.*68.&&Head.Z<spire.Z+65.)return false;
    b.Side=FMath::Abs(c.Steer)>.5?FMath::Sign(c.Steer):LastDir;
    b.ByMouse=c.Pitch>-.7;
    b.Bearing=Yaw;b.Pitch=Tilt;b.EntrySpeed=FMath::Min(86.,Speed);
    b.Forward=f;b.Right=right;b.Distance=b.Elapsed=b.Exit=b.Return=b.Sweep=b.Carry=0.;
    b.Over=true;b.LevelPass=PilotEyes||InHeadset;b.Curve=0.;b.Space=1.;
    QuietTime=Idle=ExitBlend=PitchRate=TurnRate=LeadPitch=0.;
    PendingCoil=false;PendingDive=false;Swipe=0.;LastDir=b.Side;
    UE_LOG(LogTemp,Display,TEXT("CREST_ENTER side=%.0f mouse=%d altitude=%.2f speed=%.2f"),b.Side,int(b.ByMouse),Head.Z,Speed);
 }
 // Integrate a fixed arc by distance. Continuous curvature at both ends
 // bends the trajectory a little past vertical, through a separate lane.
 b.Elapsed+=dt;
 // Choose the lane once on entry. Switching cameras half way through a
 // turn must never re-route the head or reset the articulated history.
 const double approach=b.LevelPass?13.:lead;
 const double turnSpan=b.LevelPass?30.:arc;
 const double finish=approach+turnSpan,runout=b.LevelPass?16.:13.;
 Speed=FMath::Lerp(b.EntrySpeed,b.LevelPass?15.:24.,Ramp(b.Distance/approach));
 const double ds=Speed*dt,m=b.Distance+.5*ds;
 const double u=Fit(m-lead,0.,arc);
 const double a=u<feather?.5*u*u/feather:
                u>arc-feather?arc-feather-.5*FMath::Square(arc-u)/feather:u-.5*feather;
 const double angle=FMath::DegreesToRadians(90.-FMath::Lerp(b.Pitch,78.,Ramp(m/lead)))+a/r;
 const double lateral=b.Side*6.45*6.*u*(arc-u)/(arc*arc*arc);
 FVector dir=(b.Forward*FMath::Sin(angle)+FVector::UpVector*FMath::Cos(angle)
                  +b.Right*lateral).GetSafeNormal();
 if(b.LevelPass){
    // A broad oblique overbank in the rider's view. Match the rising
    // line, turn slightly past reciprocal and unwind on the descent.
    // No pitch pole or forced inverted camera. Keep the ascending tail
    // diagonally in front of the eyes until the head has cleared it.
    auto ease=[](double v,double edge){
       const double x=Fit(v,0.,1.),k=FMath::Min(x,1.-x);
       const double part=(k<edge?k*k/(2.*edge):k-.5*edge)/(1.-edge);
       return x<.5?part:1.-part;
    };
    const double q=(m-approach)/turnSpan;
    const double hand=b.Side*(217.*ease(q,.18)-37.*Ramp((m-finish-.5)/(runout-.5)));
    const double enter=FMath::Lerp(b.Pitch,52.,Ramp(m/approach));
    const double slope=FMath::Lerp(enter,-48.,ease(q,.20));
    dir=FRotator(slope,b.Bearing+hand,0.).Vector();
 }
 const FVector before=Head;
 const double roll=Lean;
 FVector next=Head+dir*ds;
 if(Ground(next.X,next.Y)+16.>next.Z||Cape::LQ::Hollows::Sweep(Head,next,3.8)){
    StopCrest();return false;
 }
 Head=next;
 b.Distance+=ds;
 b.Camera=Ramp(b.Distance/36.);
 b.Crossing=Ramp(b.Distance/14.);
 const double halfRoll=-b.Side*UE_DOUBLE_PI*Ramp((a/r-1.47)/2.28);
 const FVector axis=(b.Right-dir*(b.Right|dir)).GetSafeNormal();
 b.Rail=FVector3f(b.LevelPass?(FVector::UpVector^dir).GetSafeNormal():
              FQuat(dir,halfRoll).RotateVector(axis));
 const FRotator attitude=dir.Rotation();
 Yaw+=FMath::UnwindDegrees(attitude.Yaw-Yaw);Tilt=attitude.Pitch;
 LookYaw=Yaw;LookPitch=Tilt;VelocityZ=dir.Z*Speed;
 const double plane=b.LevelPass?Fit((m-approach)/turnSpan,0.,1.):u/arc;
 Lean=E(Lean,b.Side*(b.LevelPass?18.:12.)*FMath::Sin(UE_DOUBLE_PI*plane),8.,dt);
 Gaze=E(Gaze,0.,10.,dt);Nod=E(Nod,0.,9.,dt);
 Motion=1.;Tuck=E(Tuck,.79,5.,dt);Surge=E(Surge,0.,6.,dt);Phase+=dt*2.04;
 Bank=E(Bank,0.,4.,dt);ChainFlow=E(ChainFlow,1.,8.,dt);
 Gestures({},dt);Express({},dt);
 Trace(before,roll);
 if(b.Distance>=finish+runout){
    StopCrest();
    UE_LOG(LogTemp,Display,TEXT("CREST_EXIT yaw=%.2f pitch=%.2f arc=%.2f duration=%.2f"),Yaw,Tilt,b.Distance,b.Elapsed);
 }
 return true;
}

void FCloudDragon::UpdateBend(const FControls& c,double dt,double phase){
 auto& b=Flow;
 const bool travelling=Mode==ETravel::Air&&!Glide&&!Storm.Busy()&&!Arc.Flying
    &&!SpacePath.Remote&&!SpacePath.Returning&&!c.Slow&&ClimbOut<=0.;
 const double clear=travelling?Ramp((Head.Z-Ground(Head.X,Head.Y)-15.)/39.):0.;
 const double sky=clear*(1.-Ramp((Head.Z-3200.)/3400.))*(1.-Bank)*(1.-ForestBlend);
 b.Space=E(b.Space,sky,6.,dt);
 const double free=sky*(1.-Ramp((FMath::Abs(Tilt)-25.)/35.))*(1.-.87*Surge)
                   *(1.-Ramp((Speed-65.)/80.))*(1.-b.Crossing);
 const double sustained=Ramp((FMath::Abs(TurnRate)-26.)/40.);
 const double signedCurve=FMath::Sign(TurnRate)*sustained*free;
 b.Curve=E(b.Curve,signedCurve,FMath::Abs(signedCurve)>FMath::Abs(b.Curve)?4.8:7.8,dt);
 if(TurningBack)b.Return=FMath::Max(b.Return,phase);
 else if(b.Sweep>.0001)b.Return=FMath::Min(1.,b.Return+dt*.30);
 // Framing only. The return itself is recorded by Trace like every turn.
 const double wind=TurningBack?Ramp((phase-.035)/.36)*free:0.;
 b.Sweep=E(b.Sweep,wind,wind>b.Sweep?8.6:(TurningBack||c.Slow||!travelling?6.2:3.45),dt);
}

void FCloudDragon::FlightFraming(FVector& delta,FVector& aim,double& fov,const FRotator& track,double dt,bool snap){
 auto& b=Flow;
 const double live=Ramp(1.-(FMath::Abs(Orbit)+FMath::Abs(Elevation))/42.);
 const double air=Mode==ETravel::Air&&!Glide&&!SpacePath.Remote?
     Ramp((Head.Z-Cape::LQ::Datum(Head)-4.)/9.)*(1.-Ramp((Head.Z-2100.)/3000.)):0.;
 const double weight=air*live*(1.-Ramp(CamBlend))*(1.-HomeCam)
       *(1.-Ramp(Arc.Cam*2.))*(1.-Ramp(Storm.Pull*3.))*(1.-.74*Storm.Burst);
 b.OpenLens=snap?weight:E(b.OpenLens,weight,6.8,dt);
 const double cast=Arc.Flying&&!Arc.Charged?Ramp((Arc.Elapsed-.01)/.52)*(1.-Ramp((Arc.Elapsed-1.30)/.28)):0.;
 const double cruise=b.OpenLens*(1.-Ramp(Storm.Pull*5.))*(1.-Ramp(Arc.Cam*4.))*(1.-Ramp(CamBlend*2.));
 const double target=FMath::Max(FMath::Abs(b.Curve),b.Sweep)*cruise*(1.-b.Camera)*(1.-cast);
 b.WideLens=E(b.WideLens,target,target>b.WideLens?4.4:3.1,dt);
 const double side=b.Sweep>.1?b.ReturnSide:FMath::Sign(b.Curve);
 b.SideLens=E(b.SideLens,target>.07?-side:0.,4.8,dt);
 const double wing=b.WideLens*live;
 FRotator chase=track;
 chase.Yaw+=.135*TurnRate*wing;
 const FVector f=chase.Vector(),right=FRotationMatrix(chase).GetUnitAxis(EAxis::Y);
 const FVector up=FRotationMatrix(chase).GetUnitAxis(EAxis::Z);
 const double offset=FMath::Lerp(6.5-1.35*ForestBlend,13.25*b.SideLens,wing);
 const double rise=5.+1.9*wing+3.7*Ramp((5.1-FMath::Abs(offset))/5.1);
 FVector arm=-f*(17.65-.75*wing)+right*offset+up*rise;
 FVector focus=Head+FMath::Lerp(f*2.15+up*1.45,Joints[264].P*.26+up*1.26,wing);
 arm+=(-f*1.9+right*3.3+up*1.45)*cast;
 focus+=(-up*3.64+f*2.1)*cast;
 delta=FMath::Lerp(delta,arm,cruise);
 aim=FMath::Lerp(aim,focus,cruise);
 fov=FMath::Lerp(fov,74.+2.8*wing+4.1*cast+2.45*Surge+4.*Ramp((Speed-146.)/193.),cruise);
 if(b.Camera>.0001){
    // Rail stays in the launch frame while the spine passes the pole.
    // The lens follows the head and the real rear section, never its roll.
    const double w=b.Camera*live;
    const int rear=FMath::Clamp(FMath::RoundToInt(RigAt(45./BodyScale)*8.),0,Links);
    const FVector mark=Joints[rear].P;
    const FVector outside=b.Forward*12.+b.Right*(16.*b.Side)+FVector::UpVector*7.+mark*.12;
    const FVector start=delta.GetSafeNormal();
    const FQuat pan=FQuat::FindBetweenNormals(start,outside.GetSafeNormal());
    delta=FQuat::Slerp(FQuat::Identity,pan,w).RotateVector(start)*FMath::Lerp(delta.Size(),outside.Size(),w);
    aim=FMath::Lerp(aim,Head+mark*.21,w);
    fov=FMath::Lerp(fov,76.,w);
 }
}
