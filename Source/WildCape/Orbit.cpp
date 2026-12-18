#include "Cape.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/SkyLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// The centre and the lighting directions are fixed in UE world space.
// FlightFrame transports the already animated local rig, camera and effects.
namespace {
const FVector Core(2370.,0.,-Cape::WorldRadius);
FQuat HomeBasis(const FVector& p){
    return FQuat::FindBetweenNormals(FVector::UpVector,FVector(p.X-Core.X,p.Y,Cape::WorldRadius).GetSafeNormal());
}
double ArcTo(FVector a,FVector b){return FMath::Atan2((a^b).Size(),FMath::Clamp(a|b,-1.,1.));}
double Smooth(double x){x=FMath::Clamp(x,0.,1.);return x*x*(3.-2.*x);}
}

// The player selects a surface direction on the visible hemisphere. The
// local camera is authored before the render frame is projected this tick.
void Eastern::FCloudDragon::AcquireSight(){
    const auto& path=SpacePath;
    if(path.RadiusVector.IsNearlyZero())return;
    const FVector origin=path.RadiusVector+path.Basis.RotateVector(Lens->GetComponentLocation()*.01-Head);
    const FVector ray=path.Basis.RotateVector(Lens->GetForwardVector());
    const double b=origin|ray;
    const double c=origin.SizeSquared()-FMath::Square(Cape::WorldRadius);
    if(b>=0.||b*b<=c)return;
    const double t=c/(FMath::Sqrt(b*b-c)-b);
    SightPoint=(origin+ray*t).GetSafeNormal();
    SightDive=true;
    SpacePath.Captured=false;
    SpacePath.Site=-1;
    UE_LOG(LogTemp,Display,TEXT("ORBIT_SIGHT point=%s range=%.1f"),*SightPoint.ToString(),t);
}

void Eastern::FCloudDragon::TravelOrbit(const FControls& c,double dt,const FVector& previous){
    auto& path=SpacePath;
    const double radius=Cape::WorldRadius+Head.Z;
    constexpr double edge=30000.;
    if(!path.Remote&&previous.Z<edge&&Head.Z<edge){
        path=FOrbitPath{};
        path.Basis=HomeBasis(Head);
        return;
    }
    if(path.RadiusVector.IsNearlyZero()){
        path.Basis=HomeBasis(previous);
        path.RadiusVector=path.Basis.GetAxisZ()*(Cape::WorldRadius+previous.Z);
    }
    // Keep the long translation in double-precision world coordinates.
    // Both horizontal components come directly from the integrated stride.
    // Parallel transport has no rotation around the local vertical.
    const FVector step(Head.X-previous.X,Head.Y-previous.Y,0.);
    const FVector oldUp=path.RadiusVector.GetSafeNormal();
    const double mid=Cape::WorldRadius+.5*(previous.Z+Head.Z);
    const FVector travel=path.Basis.RotateVector(step);
    double arc=travel.Size()/mid;
    // A shallow, settled, powered approach hands off to a circular
    // two-body coast. Compress orbital time by distance, never the planet.
    const bool ballistic=Head.Z>=87000.&&Head.Z<Cape::FlightCeiling-5.&&Mode==ETravel::Air&&Speed>2.&&
        !Storm.Busy()&&!Arc.Active()&&!TurningBack&&!c.Slow&&FMath::Abs(c.Pitch)<.01&&
        FMath::Abs(LookPitch)<.01&&FMath::Abs(Tilt)<.025&&FMath::Abs(path.Drift.Z)<.08&&arc>1.e-12;
    const double level=1.-Smooth(FMath::Abs(path.Drift.Z)/FMath::Max(1.,path.Drift.Size()*.40));
    path.Insertion=FMath::Lerp(path.Insertion,level*Smooth((Head.Z-55000.)/57000.),1.-FMath::Exp(-1.6*dt));
    if(ballistic){
        constexpr double mu=9.81*Cape::WorldRadius*Cape::WorldRadius;
        const double circular=FMath::Sqrt(mu/path.RadiusVector.Size());
        const FVector course=travel.GetSafeNormal();
        if(!path.FreeOrbit){
            path.Kepler=course*circular;
            path.CoastTime=0.;
        }else{
            // Steering changes the orbital plane, retaining the radial
            // component and the speed from the preceding integration.
            const double normalSpeed=path.Kepler|oldUp;
            const FVector tangent=path.Kepler-oldUp*normalSpeed;
            if((tangent.GetSafeNormal()|course)<1.-1.e-14)
                path.Kepler=oldUp*normalSpeed+course*tangent.Size();
        }
        path.TimeScale=travel.Size()/(circular*dt);
        const double elapsed=dt*path.TimeScale;
        const int slices=FMath::Max(1,FMath::CeilToInt(arc/.00016));
        const double tick=elapsed/slices;
        auto gravity=[](const FVector& p){
            return -p*(mu/(p.SizeSquared()*p.Size()));
        };
        // Kick-drift-kick. Radius is an output during coast.
        for(int i=0;i<slices;++i){
            path.Kepler+=gravity(path.RadiusVector)*(.5*tick);
            path.RadiusVector+=path.Kepler*tick;
            path.Kepler+=gravity(path.RadiusVector)*(.5*tick);
        }
        arc=ArcTo(oldUp,path.RadiusVector.GetSafeNormal());
        const double z=path.RadiusVector.Size()-Cape::WorldRadius;
        for(auto& knot:Ribbon)knot.P.Z+=z-Head.Z;
        Head.Z=z;
        VelocityZ=(Head.Z-previous.Z)/dt;
        path.CoastTime+=dt;
    }else{
        const FVector next=oldUp*FMath::Cos(arc)+travel.GetSafeNormal()*FMath::Sin(arc);
        path.RadiusVector=next.GetSafeNormal()*radius;
        path.TimeScale=1.;
    }
    path.FreeOrbit=ballistic;
    const FVector up=path.RadiusVector.GetSafeNormal();
    path.Basis=(FQuat::FindBetweenNormals(oldUp,up)*path.Basis).GetNormalized();
    path.Rate=arc/dt;
    path.Arc+=arc;
    auto rebase=[&](const FVector& local){
        const FVector delta=local-Head;
        Head+=delta;
        for(auto& knot:Ribbon)knot.P+=delta;
    };
    rebase(FVector(previous.X,previous.Y,Head.Z));
    // Mouse-directed dives stay manual. X requests guided descent.
    const bool down=c.Pitch<-.2&&!c.Slow&&Mode==ETravel::Air;
    if(!down)path.Captured=false;
    if(down&&!path.Captured&&!Arc.Active()&&!Storm.Busy()){
        FVector target(2370.,0.,Head.Z);
        if(SightDive){
            if(SightPoint.Z>0.){
                const FVector ground=FVector(SightPoint.X,SightPoint.Y,0.)*(Cape::WorldRadius/SightPoint.Z);
                if(ground.Size()<Cape::Limit-1800.)target+=ground;
            }
        }else if(path.Site<0){
            if(up.Z>.99996){
                const FVector nadir=FVector(up.X,up.Y,0.)*(Cape::WorldRadius/up.Z);
                // Account for angular braking and inertial carry during the dive.
                const double leadTime=.72+.395*Smooth((Head.Z-30000.)/50000.);
                const FVector lead=FVector(travel.X,travel.Y,0.)*(leadTime*Cape::WorldRadius/(mid*dt));
                target+=(nadir+lead).GetClampedToMaxSize(Cape::Limit-4400.);
            }else{
                double best=-1.e30;
                for(int i=2;i<UE_ARRAY_COUNT(Cape::Isles);++i){
                    const auto a=Cape::WorldIsle(i);
                    const double score=(a.X-2370.)*up.X+a.Y*up.Y;
                    if(score>best){best=score;target.X=a.X;target.Y=a.Y;}
                }
            }
        }else if(path.Site<UE_ARRAY_COUNT(Cape::Isles)){
            const auto a=Cape::WorldIsle(path.Site);
            target.X=a.X;target.Y=a.Y;
        }else{target.X=-315.;target.Y=12.;}
        rebase(target);
        path.Captured=true;
        UE_LOG(LogTemp,Display,TEXT("ORBIT_APPROACH site=%d landing=%.1f,%.1f h=%.1f"),path.Site,Head.X,Head.Y,Head.Z);
    }
    const FVector destination=SightDive?SightPoint:HomeBasis(Head).GetAxisZ();
    path.FromHome=ArcTo(up,destination);
    const FVector tangent=path.Basis.UnrotateVector(destination);
    path.GuideYaw=FMath::RadiansToDegrees(FMath::Atan2(tangent.Y,tangent.X));
    // Directly below the dragon, steering belongs to the pilot. A chosen
    // landing or a dive beyond the detailed chart requests a glide home.
    const bool remote=up.Z<=0.||FVector(up.X,up.Y,0.).Size()*Cape::WorldRadius>up.Z*(Cape::Limit-3500.);
    path.Returning=down&&path.Captured&&(SightDive||path.Site>=0||remote||path.Returning)&&path.FromHome*Cape::WorldRadius>60.;
    path.Remote=remote;
    if(Head.Z<edge&&!remote){
        // Use the *actual* subpoint at the handoff. Preserve transported
        // heading (including holonomy) without snapping to a waypoint.
        rebase(FVector(Core.X+up.X*Cape::WorldRadius/up.Z,up.Y*Cape::WorldRadius/up.Z,Head.Z));
        const FQuat home=HomeBasis(Head);
        const double yaw=(home.Inverse()*path.Basis).Rotator().Yaw;
        Yaw+=yaw;ViewYaw+=yaw;ObserverYaw+=yaw;LookYaw+=yaw;LensYaw+=yaw;FlankYaw+=yaw;FreeYaw+=yaw;SightDive=false;
        Boom=Boom.RotateAngleAxis(yaw,FVector::UpVector);
        for(auto& knot:Ribbon){knot.P=Head+(knot.P-Head).RotateAngleAxis(yaw,FVector::UpVector);knot.Heading+=yaw;}
        path=FOrbitPath{};
        path.Basis=home;
    }
}

// Elliptical orbit in a fixed inclined plane. The mean anomaly advances
// with game time, even on the ground or while the dragon is hovering.
// Solve Kepler's equation so passage through periapsis is a little faster.
void AExplorer::UpdateMoon(const FVector& up,const FVector& eye,const FQuat& basis){
    const double mean=FMath::Fmod((SkySeconds-64.)*(2.*UE_DOUBLE_PI/720.),2.*UE_DOUBLE_PI);
    constexpr double e=.064, radius=Cape::WorldRadius*.001;
    double anomaly=mean;
    for(int i=0;i<4;++i)anomaly-=(anomaly-e*FMath::Sin(anomaly)-mean)/(1.-e*FMath::Cos(anomaly));
    const FVector major=FRotator(0.,9.,0.).Vector();
    const FVector minor=FRotator(-59.,-81.,0.).Vector();
    MoonKm=(major*(FMath::Cos(anomaly)-e)+minor*(FMath::Sqrt(1.-e*e)*FMath::Sin(anomaly)))*(radius*12.45);
    const FVector at=(eye-Core)*.001;
    const FVector toMoon=(MoonKm-at).GetSafeNormal();
    const double height=FMath::Max(radius,at.Size());
    const double dip=-FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(radius/height)));
    const double elevation=up|toMoon;
    MoonPhase=.5-.5*(SpaceSun|toMoon);
    const double night=1.-Smooth(((up|SpaceSun)+.23)/.34);
    const double visibility=Smooth((elevation-dip+.032)/.064);
    MoonPower=visibility*night*FMath::Pow(FMath::Max(0.,MoonPhase),1.65)*FMath::Square(12.45*radius/(MoonKm-at).Size());
    if(Spirit){
        Spirit->SpacePath.MoonBearing=basis.UnrotateVector(toMoon).Rotation();
        Spirit->SpacePath.CanSeeMoon=elevation>dip+.019;
    }
    if(!Exosphere)return;
    MoonLight->SetWorldRotation((-toMoon).Rotation());
    MoonLight->SetIntensity(float(20500.*MoonPower));
}

void AExplorer::ProjectFlight(){
    if(!Lens||!HighSky)return;
    const double height=Lens->GetComponentLocation().Z*.01;
    const bool global=Riding&&Spirit&&Spirit->SpacePath.Remote;
    const bool outside=height>25600.||global;
    const FVector solar=-Sun->GetForwardVector();
    SpaceSun=solar;
    if(outside!=Exosphere){
        Exosphere=outside;
        if(Air)Air->SetVisibility(!outside);
        if(LowClouds)LowClouds->SetVisibility(!outside);
        if(Fog)Fog->SetVisibility(!outside);
        if(Sky)Sky->SetVisibility(!outside);
        Sun->SetCastShadows(!outside);
        Sun->SetAtmosphereSunLight(!outside);
        RimLight->SetVisibility(outside);
        MoonLight->SetVisibility(outside);
        if(!outside)Sun->SetIntensity(57000.f);
    }
    if(!outside){
        UpdateMoon(FVector::UpVector,Lens->GetComponentLocation()*.01,FQuat::Identity);
        return;
    }
    const FVector pivot=Riding&&Spirit?Spirit->Head:Lens->GetComponentLocation()*.01;
    const double phase=global?1.:Smooth((height-25700.)/3890.);
    FQuat orientation=Riding&&Spirit&&(global||Spirit->Head.Z>=30000.)?Spirit->SpacePath.Basis:HomeBasis(pivot);
    orientation=FQuat::Slerp(FQuat::Identity,orientation,phase).GetNormalized();
    if(Spirit)Spirit->SpacePath.SunBearing=orientation.UnrotateVector(solar).Rotation();
    const FVector normal=orientation.GetAxisZ();
    const FVector radius=Riding&&Spirit&&(global||pivot.Z>=30000.)&&!Spirit->SpacePath.RadiusVector.IsNearlyZero()
        ?Spirit->SpacePath.RadiusVector:HomeBasis(pivot).GetAxisZ()*(Cape::WorldRadius+pivot.Z);
    const FVector position=FMath::Lerp(pivot,Core+radius,phase);
    FlightFrame->SetRelativeTransform(FTransform(orientation,(position-orientation.RotateVector(pivot))*100.));
    UpdateMoon(normal,Lens->GetComponentLocation()*.01,orientation);
    // A dragon above the terminator remains sunlit until the actual
    // sphere eclipses the sun. Reflected light follows the planet.
    const double horizon=-FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(Cape::WorldRadius/radius.Size())));
    // Use the same apparent solar radius as the projected photosphere.
    // The satellite and the planetary shadow both modulate the key light.
    const FVector lunarDelta=MoonKm-(Lens->GetComponentLocation()*.01-Core)*.001;
    const double lunarRadius=FMath::Asin(FMath::Min(.999,(Cape::WorldRadius*.00039)/FMath::Max(1.,lunarDelta.Size())));
    const double occult=Smooth((ArcTo(lunarDelta.GetSafeNormal(),solar)-lunarRadius+.009775)/.01955);
    const double gap=FMath::Asin(FMath::Clamp(normal|solar,-1.,1.))-FMath::Asin(horizon);
    const double light=Smooth((gap+.009775)/.01955)*occult;
    const double blue=Smooth(((normal|solar)+.29)/.84);
    const double angular=FMath::Square(Cape::WorldRadius/radius.Size());
    Sun->SetIntensity(float(110.+light*52400.));
    const double backlit=Smooth(((solar|Lens->GetForwardVector())-.68)/.30)*light;
    const FVector bounce=(normal*(angular+.17)+solar*(.25+.19*backlit)+Lens->GetForwardVector()*.12).GetSafeNormal();
    RimLight->SetWorldRotation(bounce.Rotation());
    RimLight->SetIntensity(float((3430.+angular*(1410.+blue*7850.)+820.*(1.-light))*(1.-.49*backlit)));
}

// Use the player's keys from the original start. Measure the component's
// actual world pose after projection, independently of the angular odometer.
void AExplorer::OrbitInputs(APlayerController* pc){
    auto key=[pc](FKey k,bool down){pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,down?IE_Pressed:IE_Released,down?1.f:0.f));};
    auto& d=*Spirit;
    if(Frame==50){key(EKeys::E,true);LapStep=1;}
    if(LapStep==1&&d.Head.Z>=216000.){key(EKeys::E,false);LapStep=2;LapTime=Frame;}
    if(LapStep==2&&Frame>LapTime+38){
        key(EKeys::W,true);key(EKeys::LeftShift,true);
        StartArc=d.SpacePath.Arc;FirstNormal=d.SpacePath.Basis.GetAxisZ();LapStep=3;
    }
    if(LapStep==3&&!FarReturn){
        const double lap=(d.SpacePath.Arc-StartArc)/(2.*UE_DOUBLE_PI);
        const bool look=lap>.411&&lap<.459;
        if(look!=LunarTracking){key(EKeys::M,look);LunarTracking=look;}
    }
    if(FarReturn&&LapStep==3&&d.SpacePath.Arc-StartArc>UE_DOUBLE_PI-.028){
        key(EKeys::W,false);key(EKeys::LeftShift,false);
        key(EKeys::X,true);LapStep=7;LapTime=Frame;
    }
    if(LapStep==3&&d.SpacePath.Arc-StartArc>UE_DOUBLE_PI*2.+.60){
        key(EKeys::W,false);key(EKeys::LeftShift,false);
        key(EKeys::E,true);LapStep=4;
    }
    if(LapStep==4&&d.Head.Z>6400000.){key(EKeys::E,false);key(EKeys::C,true);LapStep=5;LapTime=Frame;}
    if(LapStep==5&&Frame==LapTime+3)key(EKeys::C,false);
    if(LapStep==5&&Frame==LapTime+63){key(EKeys::C,true);key(EKeys::U,true);}
    if(LapStep==5&&Frame==LapTime+66)key(EKeys::C,false);
    if(LapStep==5&&Frame==LapTime+147){key(EKeys::U,false);key(EKeys::C,true);LapStep=6;LapTime=Frame;}
    if(LapStep==6&&Frame==LapTime+3)key(EKeys::C,false);
    if(LapStep==6&&Frame==LapTime+8)key(EKeys::C,true);
    if(LapStep==6&&Frame==LapTime+11)key(EKeys::C,false);
    if(LapStep==6&&Frame==LapTime+51){key(EKeys::X,true);LapStep=7;LapTime=Frame;}
    if(LapStep==7&&d.Head.Z<1100.){key(EKeys::X,false);LapStep=8;LapTime=Frame;}
}
void AExplorer::MeasureOrbit(){
    auto& d=*Spirit;
    const FVector at=Loong->GetComponentLocation()*.01;
    const FVector eye=Lens->GetComponentLocation()*.01;
    const FVector normal=(at-Core).GetSafeNormal();
    const double h=d.Head.Z;
    double step=(at-LastWorld).Size();
    double error=FMath::Abs((at-Core).Size()-Cape::WorldRadius-h);
    if((Frame>2&&step>31000.)||at.ContainsNaN()||eye.ContainsNaN()||(eye-at).Size()>255.||(h>33000.&&error>.02))++BadKeys;
    if(Frame>2)LapRadius=FMath::Max(LapRadius,step);
    LastWorld=at;
    const int time=Frame-LapTime;
    const double fraction=FMath::Max(0.,d.SpacePath.Arc-StartArc)/(2.*UE_DOUBLE_PI);
    if(LapStep==5&&time==139){
        const double alignment=Lens->GetForwardVector()|SpaceSun;
        UE_LOG(LogTemp,Display,TEXT("ORBIT_SOLAR alignment=%.4f"),alignment);
        if(alignment<.86)++BadKeys;
    }
    if(LapStep==3){
        if((normal|SpaceSun)<-.27){LowestMoon=FMath::Min(LowestMoon,MoonPower);HighestMoon=FMath::Max(HighestMoon,MoonPower);}
        if((normal|FirstNormal)<-.99)++InShadow;
        if(fraction>.999&&fraction<1.0015 && (normal|FirstNormal)>.9998)AscentStage=1;
    }

    bool capture=(Frame==43)||(LapStep==1&&(Frame==525||Frame==905||Frame==1380))||
        (LapStep==2&&time==30)||(LapStep==4&&h>1600000.&&AscentPrev<=1600000.)||
        (LapStep==5&&(time==56||time==139))||(LapStep==6&&time==43)||
        (LapStep==7&&(time==45||time==131||time==241||(h<9500.&&AscentPrev>=9500.)))||
        (LapStep==8&&time==35);
    if(LapStep==3&&fraction>=LapSlice){capture=true;LapSlice+=1./16.;}
    AscentPrev=h;
    if(capture){
        FString path=FPaths::ProjectSavedDir()/TEXT("Circumnavigation")/FString::Printf(TEXT("Limb-%02d.png"),++LapShots);
        if(!OrbitReel)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(path),false,false);
        UE_LOG(LogTemp,Display,TEXT("ORBIT_SHOT %d stage=%d f=%d h=%.1f lap=%.4f xyz_km=%s rad_error=%.4f sun=%.2f lunar=%.3f phase=%.3f moon_km=%s"),LapShots,LapStep,Frame,h,fraction,*(at*.001).ToString(),error,normal|SpaceSun,MoonPower,MoonPhase,*MoonKm.ToString());
    }
    if(OrbitReel&&LapStep==3&&fraction>.363&&FilmFrame<1050){
        FString reel=FPaths::ProjectSavedDir()/TEXT("SpaceReel")/FString::Printf(TEXT("Pass-%04d.png"),FilmFrame++);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(reel),false,false);
    }
    if(Frame%300==0)UE_LOG(LogTemp,Display,TEXT("ORBIT_POSITION f=%d stage=%d h=%.2f gap=%.4f bad=%d"),Frame,LapStep,h,d.SpacePath.FromHome,BadKeys);
    if(Frame>350000||(LapStep==8&&time>39)){
        if(LapStep!=8||InShadow<1||(!FarReturn&&AscentStage!=1)||HighActive||h>1300.)++BadKeys;
        UE_LOG(LogTemp,Display,TEXT("ORBIT_MOON night_low=%.4f night_high=%.4f"),LowestMoon,HighestMoon);
        UE_LOG(LogTemp,Display,TEXT("ORBIT_DONE shots=%d far_frames=%d closed=%d max_step_m=%.2f end=%.1f stage=%d failed=%d"),LapShots,InShadow,AscentStage,LapRadius,h,LapStep,BadKeys);
        FPlatformMisc::RequestExit(false);
    }
}
