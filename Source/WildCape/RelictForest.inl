// The upper storey lives independently of the nearby 640 m patches.
// Thin stands remain visible at altitude without holding the undergrowth.
{
 constexpr int east=CanopyCount+AlpineTrees;
 TArray<FTransform> upper[Groups];
 FRandomStream seed(720188);
 double low=999.,tall=0.;
 int landmarks=0;
 auto old=[&](int id,double x,double y,double height,double width,double yaw){
    auto* mesh=IslandTrees[id].Get();
    if(!mesh)return;
    if(!LongqiPaths::Baseline&&height<100.){
       const auto lane=LongqiPaths::Sample(x,y);
       if(lane.Line>=0&&lane.Margin()<3.+height*.13)return;
    }
    if(Luoyu::Clear(x,y,13.)||LQ::Spill::Floodway(x,y,12.))return;
    const double z=Height(x,y),scale=height/FMath::Max(1.,mesh->GetBoundingBox().Max.Z*.01);
    const double root=z-FMath::Clamp(height*.027,.5,5.6);
    upper[id].Emplace(FRotator(0.,yaw,0.),M(x,y,root),FVector(scale*width,scale*width,scale));
    tall=FMath::Max(tall,root+height-z);low=FMath::Min(low,root+height-z);
    if(height>100.){
       landmarks++;
       UE_LOG(LogTemp,Display,TEXT("RELICT id=%d x=%.2f y=%.2f base=%.2f crown=%.2f span=%.1f"),
              id,x,y,z,root+height-z,mesh->GetBoundingBox().GetSize().X*.01*width*scale);
    }
 };
 old(east,-2038,8500,112.,1.26,72.);
 old(east+3,2900,10670,96.,1.18,158.);
 old(east+1,-3490,11850,78.,1.22,245.);
 old(east+4,5060,7990,83.,1.08,61.);
 old(east+3,7068,1537,174.,.89,37.);
 old(east,7206,1522,197.,.83,-43.);
 old(east+6,6432,967,157.,1.12,127.);
 for(int side:{-1,1})for(int i=0;i<21;i++){
    const double x=6840.+i*21.6+seed.FRandRange(-7,7);
    const double y=1454.+.085*(x-7000.)+side*(seed.FRandRange(18.5,31.5)+(LongqiPaths::Baseline?0.:20.+6.*T(x,1454.,48.)));
    if(FMath::Abs(x-7068.)<26.&&side>0)continue;
    if((x>7004&&x<7080&&side<0)||(x>6880&&x<6931&&side<0))continue;
    int genus=i%9==6&&x<6935.?east+1+(side>0):east+6+seed.RandRange(0,2);
    old(genus,x,y,seed.FRandRange(51,88),genus<east+6?.76:1.27,seed.FRand()*360.);
 }
 // Regional ridgelines. Preserve gaps for talus, exposed headwalls, wind
 // and water instead of repeating an opaque rim at the streaming limit.
 for(int i=0;i<160;i++)for(int j=0;j<116;j++){
    const double x=2970.+(i+seed.FRand())*48., y=-1650.+(j+seed.FRand())*48.;
    const auto soil=LQ::Habitat(x,y);
    double z=Height(x,y);
    if(z<52||z>1560||z<LQ::Water(x,y)+8.||soil.Y<.11)continue;
    if(z>980.&&T(x,y,287.)<.32)continue;
    if(x>6070.&&x<7420.&&y>907.&&y<1590.)continue;
    const double vigor=T(x+271.,y,208.)+.41*T(x,y,62.);
    if(seed.FRand()>.44*soil.Y+.39*vigor||Face(x,y,14.).Z<.795)continue;
    int n=seed.RandRange(2,6);
    for(int m=0;m<n;m++){
       double X=x+seed.FRandRange(-36.,36.),Y=y+seed.FRandRange(-36.,36.);
       if(Height(X,Y)<LQ::Water(X,Y)+6.||Face(X,Y,6.).Z<.78)continue;
       int type=z>560.?seed.RandRange(0,2):seed.RandRange(4,6);
       old(type,X,Y,seed.FRandRange(27.,46.)+11.*vigor,seed.FRandRange(.74,1.11),seed.FRand()*360.);
    }
 }
 // Irregular groups on the outside of an opening signal which branch it
 // belongs to. Place them in the long-range stand so they read on approach.
 int wayTrees=0;
 if(!LongqiPaths::Baseline){
    FRandomStream edge(825164);
    for(const auto& s:LongqiPaths::Runs){
       const auto& knot=LongqiPaths::Points[s.End];
       const double length=s.D.Size();
       const bool shelf=knot.Along>150.&&knot.Along<230.;
       if(knot.Line==2||(!shelf&&edge.FRand()>length/(knot.Width>45.?930.:1960.)))continue;
       if(knot.Line==1&&knot.XY.X>6100.&&knot.XY.X<8400.)continue;
       const double hand=edge.FRand()>.5?1.:-1.;
       const FVector2D f=s.D/length,n(-f.Y*hand,f.X*hand);
       const int groveSize=edge.RandRange(4,10);
       const int genus=knot.Group==0||knot.Group==5?6:knot.Group==1?12:9;
       const double rise=edge.FRandRange(25.,39.);
       for(int i=0;i<groveSize;i++){
          auto at=knot.XY+n*(knot.Width+edge.FRandRange(9.,33.))+f*edge.FRandRange(-35.,44.);
          const auto gap=LongqiPaths::Sample(at.X,at.Y);
          if(gap.Margin()<8.||gap.Margin()>40.)continue;
          const double floor=Height(at.X,at.Y);
          if(floor<6.+LQ::Water(at.X,at.Y)||floor>1990.||Face(at.X,at.Y,7.).Z<.81)continue;
          const bool alpine=floor>1160.||knot.Group==3||knot.Group==4;
          const int id=alpine?CanopyCount+edge.RandRange(0,2):east+genus+edge.RandRange(0,2);
          const double ht=rise*(i?edge.FRandRange(.45,1.01):1.44)*(alpine?.89:1.);
          if(gap.Margin()<3.+ht*.13)continue;
          old(id,at.X,at.Y,ht,edge.FRandRange(.77,1.16),edge.FRandRange(0.,360.));
          ++wayTrees;
       }
    }
    UE_LOG(LogTemp,Display,TEXT("AIRWAYS stands=%d"),wayTrees);
 }
 int upperCount=0;
 for(int id=0;id<Groups;id++){
    if(upper[id].IsEmpty())continue;
    auto* group=NewObject<UInstancedStaticMeshComponent>(this);
    group->SetupAttachment(RootComponent);group->SetStaticMesh(IslandTrees[id].Get());
    if(FlightLeaves.Num()>=3)group->SetMaterial(0,FlightLeaves[id<CanopyCount?0:id<east?1:2]);
    group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    group->SetCanEverAffectNavigation(false);group->InstancingRandomSeed=204854+id;
    group->SetCullDistances(id>=east?632000:368000,id>=east?1100000:560000);
    group->SetWorldPositionOffsetDisableDistance(13900);
    group->RegisterComponent();group->AddInstances(upper[id],false,false,false);
    upperCount+=upper[id].Num();
 }
 UE_LOG(LogTemp,Display,TEXT("LONGQI_EMERGENT instances=%d landmarks=%d height=%.1f..%.1f"),upperCount,landmarks,low,tall);
}
