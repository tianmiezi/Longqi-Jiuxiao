// Each lens sees either the surface or its nearby refracted underside.
// Both are resident. No component or material is detached at the waterline.
void AExplorer::MirrorBasin(const FVector& eye,double reach){
 for(int i=0;i<BasinSurfaces.Num();++i){
    auto* part=BasinSurfaces[i].Get();
    const auto& bounds=part->Bounds;
    const FVector outside=((eye-bounds.Origin*.01).GetAbs()-bounds.BoxExtent*.01).ComponentMax(FVector::ZeroVector);
    const double dist=outside.SizeSquared();
    if(Submerged||dist>=reach*reach)SightMask.Add(part->GetPrimitiveSceneId());
    if(BasinWindows.IsValidIndex(i)&&(!Submerged||!FreshView||dist>=484.*484.))
       SightMask.Add(BasinWindows[i]->GetPrimitiveSceneId());
 }
}
// Sample the local slope and its direction in metres. Ignore a discontinuity
// between two terraces; their water planes do not constitute one tilted lake.
FLinearColor AExplorer::WaterAngles(const FVector& p,double z){
 using namespace Cape;
 if(!LQ::Active())return FLinearColor(z,0.f,0.f,0.f);
 if(!bHasWaterAngles||FMath::Abs(MirrorCentre.Z-z)>.095||FVector::DistSquared2D(p,MirrorCentre)>3.1){
    MirrorCentre={p.X,p.Y,z};
    bHasWaterAngles=true;
    const bool salt=z<.014;
    auto sample=[&](double dx,double dy){
       const double h=LQ::Datum(p.X+dx,p.Y+dy);
       return h>.02&&FMath::Abs(h-z)<6.3?h:z;
    };
    const double dx=salt?0.:(sample(4.,0.)-sample(-4.,0.))*.125;
    const double dy=salt?0.:(sample(0.,4.)-sample(0.,-4.))*.125;
    const int id=salt?0:int(Shoal::BodyAt(p.X,p.Y,z));
    LastWaterAngles=FLinearColor(z,dx,dy,id);
 }
 auto local=LastWaterAngles;local.R=z;
 return local;
}
// A small azimuthal horizon profile for the light refracted into Snell's
// window. Sample real banks, cirque walls and cliffs, without scene capture.
void AExplorer::MeasureSkyline(FVector eye,double mean){
 if(!FreshView||!Window)return;
 if((eye-BasinTrace).SizeSquared()<12.25)return;
 BasinTrace=eye;
 const bool sea=mean<.02;
 const bool perched=mean>2720.;
 const int count=24;
 float ramp[count];
 for(int i=0;i<count;i++){
    const double angle=i*UE_DOUBLE_PI/count;
    const double a=FMath::Cos(angle),b=FMath::Sin(angle);
    double high=-.02;
    for(double d:{8.,14.,20.,31.,46.,67.,97.,137.,202.,310.,492.,727.,1103.,1744.}){
       const double x=eye.X+d*a,y=eye.Y+d*b;
       const double bed=Cape::Height(x,y);
       const double canopy=!sea&&bed>=mean+.71&&bed<2680.&&!perched?7.72:0.;
       const double top=bed+canopy;
       double rise=(top-mean)/d;
       high=FMath::Max(high,rise);
    }
    ramp[i]=FMath::Clamp(float(high/FMath::Sqrt(1.+high*high)),-.02f,.987f);
 }
 for(int i=0;i<8;i++){
    static FName names[8];
    if(names[i].IsNone())names[i]=FName(*FString::Printf(TEXT("BankSky%d"),i));
    FLinearColor shade(ramp[i*3],ramp[i*3+1],ramp[i*3+2],1.f);
    FreshView->SetVectorParameterValue(names[i],shade);
    Window->SetVectorParameterValue(names[i],shade);
 }
}
