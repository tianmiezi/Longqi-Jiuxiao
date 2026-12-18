// Real baked height fields, roofs and approach vectors. Available only in
// island survey mode. Never spawn an obstacle or alter the pilot in game.
{
 using namespace Cape::LQ;
 TArray<uint8> riverChecks;
 if(!Upland::Survey.IsEmpty()&&FFileHelper::LoadFileToArray(riverChecks,*(dir/TEXT("Waterproof.bin")))){
    int32 tested=0,shallow=0,miss=0,surfaceError=0;
    double depthMin=10000.,levelError=0.,bedError=0.;
    for(int64 index=0;index+32<=riverChecks.Num();index+=32){
       const float* c=reinterpret_cast<const float*>(riverChecks.GetData()+index);
       const double x=c[0],y=c[1],chartW=c[3];
       const double seaLevel=Datum(x,y);
       const double terrain=Bed(x,y);
       const double depthNow=seaLevel-terrain;
       ++tested;
       if(depthNow<11.9)++shallow;
       if(chartW>.21&&seaLevel<.01)++miss;
       const double gapWater=FMath::Abs(chartW-seaLevel);
       const double gapBed=FMath::Abs(double(c[2])-terrain);
       if((gapWater>1.23||gapBed>.17)&&surfaceError++<6)
          UE_LOG(LogTemp,Display,TEXT("ISLE_GRADE x=%.3f y=%.3f expected=%.2f,%.2f got=%.2f,%.2f"),x,y,c[2],chartW,terrain,seaLevel);
       depthMin=FMath::Min(depthMin,depthNow);
       levelError=FMath::Max(levelError,gapWater);
       bedError=FMath::Max(bedError,gapBed);
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_RIVER_TEST probes=%d depthMin=%.3f wetMiss=%d shallow=%d bedDelta=%.3f levelDelta=%.3f discrepancies=%d"),
        tested,depthMin,miss,shallow,bedError,levelError,surfaceError);
    if(miss||shallow||surfaceError||tested<120000)++BadKeys;
 }
 // The glacial river and receiving basin use a separate metre chart.
 // Traverse both heights in flight, then cross the shallow entrance under
 // the projecting lip. These are real collision samples, not editor markers.
 if(!Icefield::MeltProfile.IsEmpty()){
    int32 airSamples=0,iceClips=0,gaps=0;
    double clearance=9999.,shallowest=9999.;
    auto walkIce=[&](double x,double y,double z){
       ++airSamples;
       const double floorClear=z-Bed(x,y);
       clearance=FMath::Min(clearance,floorClear);
       double lowIce,highIce;
       const bool inWall=Hollows::Hit(x,y,lowIce,highIce)&&z>=lowIce-3.&&z<=highIce+2.4;
       if((inWall||floorClear<=3.)&&iceClips++<4)
          UE_LOG(LogTemp,Display,TEXT("ISLE_SNAG p=%.2f,%.2f,%.2f d=%.2f"),x,y,z,floorClear);
    };
    for(int station=23;station<=4206;++station){
       const auto* here=Icefield::MeltProfile.GetData()+3*(station-Icefield::MeltStart);
       const double x=here[0],y=-8200.-station,sea=here[1];
       const double streamDepth=IceWater(x,y)-Bed(x,y);
       if(streamDepth<.71)++gaps;
       shallowest=FMath::Min(shallowest,streamDepth);
       for(int lateral=-10;lateral<=10;lateral++)walkIce(x+lateral,y,sea+19.);
       const int width=station>=3870?31:16;
       for(int lateral=-width;lateral<=width;lateral++)walkIce(x+lateral,y,sea+35.);
    }
    for(int j=-16;j<=-3;++j){
       const double yaw=j*UE_DOUBLE_PI/180.;
       for(double d=0.;d<=112.;d+=.5){
          const double x=-8209.+d*FMath::Sin(yaw),y=-12406.-d*FMath::Cos(yaw);
          walkIce(x,y,2075.75);
          walkIce(x,y,2086.75);
       }
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_ICE_ROUTE tested=%d floor=%.3f minMelt=%.3f dry=%d clipped=%d"),airSamples,clearance,shallowest,gaps,iceClips);
    if(gaps||iceClips)++BadKeys;
 }
 if(!SnowRuns::Lines.IsEmpty()){
    int32 checked=0,fail=0,spills=0,samples=0;
    double largest=0.,shallow=1.e5,openWidth=1.e5,lastX=0.,lateral=0.;
    for(int j=0;j<SnowRuns::Ht;++j){
       const float* row=SnowRuns::Lines.GetData()+SnowRuns::Stride*j*SnowRuns::Wd;
       double low=0.,high=0.,prev=0.;
       const int mid=SnowRuns::Wd/2;
       const double x=row[SnowRuns::Stride*mid],y=row[1];
       if(j)lateral=FMath::Max(lateral,FMath::Abs(x-lastX));
       lastX=x;
       for(int i=0;i<SnowRuns::Wd;i++){
          const float* v=row+i*SnowRuns::Stride;
          const double target=v[2],actual=SnowRuns::Stage(v[0],v[1]);
          const double d=FMath::Abs(target-actual);
          if(d>.02&&fail++<3)
             UE_LOG(LogTemp,Display,TEXT("ISLE_JUMP row=%d column=%d z=%.4f != %.4f"),j,i,target,actual);
          largest=FMath::Max(largest,d);
          const double grounded=Bed(v[0],v[1]);
          if((i==0||i==SnowRuns::Wd-1)&&grounded<target+.24)++spills;
          if(i==mid)shallow=FMath::Min(shallow,actual-grounded);
          const double deep=actual-grounded;
          if(i<=mid&&deep>8.&&prev<=8.)low=v[0];
          if(i>=mid&&deep<=8.&&prev>8.&&high==0.)high=v[-SnowRuns::Stride];
          ++checked;
          prev=deep;
          // Barycentric samples on each side of the real triangulation.
          if(j+1<SnowRuns::Ht&&i+1<SnowRuns::Wd&&i%3==j%3){
             const auto* end=v+(SnowRuns::Wd+1)*SnowRuns::Stride;
             for(auto side:{1,SnowRuns::Wd}){
                const auto* wing=v+side*SnowRuns::Stride;
                auto sample=[&](int k){return v[k]*.32+wing[k]*.483+end[k]*.197;};
                const double e=FMath::Abs(SnowRuns::Stage(sample(0),sample(1))-sample(2));
                largest=FMath::Max(largest,e);if(e>.02)++fail;++samples;
             }
          }
       }
       if(!low||!high||high-low<23.)++fail;
       openWidth=FMath::Min(openWidth,high-low);
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_RUN_TEST vertices=%d triangles=%d errors=%d leaks=%d delta=%.5f minDepth=%.3f minWidth=%.3f jump=%.3f"),
        checked,samples,fail,spills,largest,shallow,openWidth,lateral);
    if(fail||spills||shallow<13.||checked!=SnowRuns::Ht*SnowRuns::Wd)++BadKeys;
 }
 if(!Pediment::Grounds.IsEmpty()){
    int32 examined=0,voids=0,wetShoulders=0;
    float largestBelow=0.f;
    for(const auto& f:Pediment::Grounds){
       for(int j=1;j<f.ny-1;j+=3)for(int i=1;i<f.nx-1;i+=3){
          const float recorded=f.datum[i+f.nx*j]*.125f;
          if(recorded<=.5f)continue;
          const float x=(f.x+i)*3.125f,y=(f.y+j)*3.125f;
          const float current=Bed(x,y);
          if(current+.213f<recorded)++voids;
          largestBelow=FMath::Max(largestBelow,recorded-current);
          if(Datum(x,y)>current+.1)++wetShoulders;
          ++examined;
       }
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_TOE_TEST n=%d gaps=%d wet=%d maxDelta=%.3f"),examined,voids,wetShoulders,largestBelow);
    if(examined<100000||voids||wetShoulders)++BadKeys;
 }
 int crossings=0,passages=0,blocked=0,invalid=0,lensTests=0;
 double largestRise=0.,minHeight=1.e6;
 auto probeWall=[&](FVector p,FVector q,double margin){
   double a,b;
   if(Hollows::Hit(p.X,p.Y,a,b)&&p.Z<b&&p.Z>a)return;
   const auto goal=q;
   if(!Hollows::Sweep(p,q,margin))return;
   ++crossings;
   if(Hollows::Hit(q.X,q.Y,a,b)&&q.Z<b&&q.Z>a){
      ++invalid;UE_LOG(LogTemp,Display,TEXT("ISLE_HIT inside from=%s to=%s result=%s lo=%.3f roof=%.3f"),*p.ToString(),*goal.ToString(),*q.ToString(),a,b);
   }
   if(FMath::Abs(goal.Z-p.Z)<.1)largestRise=FMath::Max(largestRise,FMath::Abs(q.Z-p.Z));
   auto eye=goal;
   const double lensClearance=margin*.43;
   Hollows::Sweep(p,eye,lensClearance,true);
   if((eye-p).Size()>(goal-p).Size()+.01)++invalid;
   // A camera can clear a ledge below the dragon's wider collision envelope.
   // Test the actual swept segment at <=25 cm intervals, including both ends.
   const int intervals=FMath::Max(1,FMath::CeilToInt((eye-p).Size()*4.));
   for(int substep=0;substep<=intervals;++substep){
      const auto probe=FMath::Lerp(p,eye,substep/double(intervals));
      ++lensTests;
      if(Hollows::Hit(probe.X,probe.Y,a,b)&&probe.Z>a-lensClearance&&probe.Z<b+lensClearance*.8){
          ++invalid;
          UE_LOG(LogTemp,Display,TEXT("ISLE_HIT lens from=%s to=%s eye=%s obstructed=%s lo=%.3f roof=%.3f"),*p.ToString(),*goal.ToString(),*eye.ToString(),*probe.ToString(),a,b);
          break;
      }
   }
 };
 for(const auto& post:{FVector(-16340,5202,1137),FVector(-15598,4743,1104),FVector(-15392,4518,1333),FVector(-20297,-4475,1376)}){
    for(int j=0;j<37;++j){
       FVector radialRay=FRotator(0,j*360./37.,0.).Vector();
       for(int i=0;i<27;i++){
          FVector p=post+radialRay*(318.-10.*i);
          probeWall(p,p-radialRay*23.7,3.47);
       }
    }
 }
 TArray<uint8> routes;
 if(FFileHelper::LoadFileToArray(routes,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/RainVault.bin")))){
    for(int tableOffset=0;tableOffset+32<=routes.Num();tableOffset+=32){
       const float* c=reinterpret_cast<const float*>(routes.GetData()+tableOffset);
       for(double d=0.;d<c[4];d+=2.5){
          const double shift=-11.*FMath::Sin(d*.006);
          const double x=c[0]+c[2]*d-c[3]*shift,y=c[1]+c[3]*d+c[2]*shift;
          const double sea=Datum(x,y),bottom=Bed(x,y);
          double a,b;
          const bool covered=Hollows::Hit(x,y,a,b);
          if(sea-bottom<17.||sea<933.||(covered&&a<sea+51.))++blocked;
          if(covered)minHeight=FMath::Min(minHeight,a-sea);
          ++passages;
       }
    }
 }
 const auto caveBase=FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Caves_Sanctum.bin");
 if(FPaths::FileExists(caveBase)){
    int32 sites=0,inside=0;
    double gap=4096.;
    auto seePort=[&](double x,double y){
       double a,b;
       const double water=Datum(x,y);
       const double floorZ=Bed(x,y);
       const bool sheltered=Hollows::Hit(x,y,a,b);
       const double open=FMath::Min(sheltered?a:water,water)-floorZ;
       gap=FMath::Min(gap,open);
       if(open<39.||FMath::Abs(water-540.)>2.)++blocked;
       if(sheltered)++inside;
       ++sites;
    };
    for(double y=-455.;y<295.;y+=.5){
       const double x=-846.+.148*y+19.*FMath::Sin(.021*y-2.07)+14.*FMath::Sin(.011*y+.47);
       for(double i=-19.;i<=19.;i+=1.)seePort(x+i,y);
    }
    for(double x=-826.;x< -381.;x+=.5){
       const double y=-93.+.081*(x+777.)+13.*FMath::Sin(x*.029);
       for(double i=-12.;i<=12.;i+=1.)seePort(x,y+i);
    }
    for(double y=-275.;y<115.;y+=3.72){
       const double x=-846.+.148*y+19.*FMath::Sin(.021*y-2.07)+14.*FMath::Sin(.011*y+.47);
       const double depth=Bed(x,y)+15.;
       for(double sideSign:{-1.,1.})probeWall(FVector(x,y,depth),FVector(x+138.*sideSign,y,depth),2.76);
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_UNDERHILL tested=%d covered=%d gap=%.2f blocked=%d"),sites,inside,gap,blocked);
    if(inside<1000)++BadKeys;
 }
 UE_LOG(LogTemp,Display,TEXT("ISLE_PATHS wall=%d lens=%d overhead=%.2f corridor=%d blocked=%d jump=%.2f invalid=%d"),crossings,lensTests,minHeight,passages,blocked,largestRise,invalid);
 if(crossings<41||largestRise>.01||invalid||blocked||passages<900)++BadKeys;
}
