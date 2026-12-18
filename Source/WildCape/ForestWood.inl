// Root fans, aerial roots and trees stranded by the flood. All coordinates
// use the height field of the recut tile, including both ends of each log.
void RiparianWood(FPoolMesh& wood,FPoolMesh& talus){
 FRandomStream rng(91363);
 const FVector up=FVector::UpVector;
 auto stem=[&](auto pos,double thick,double tip,int slices,int sides,double seed){
    FVector side(0.,1.,0.);
    double distance=0.;
    const int first=wood.Vert.Num();
    for(int j=0;j<=slices;j++){
       double u=double(j)/slices;
       FVector centre=pos(u),dir=(pos(FMath::Min(u+.01,1.))-pos(FMath::Max(u-.01,0.))).GetSafeNormal();
       if(j==0)side=(dir^(FMath::Abs(dir.Z)>.91?FVector::ForwardVector:up)).GetSafeNormal();
       side=(side-dir*(side|dir)).GetSafeNormal();
       const FVector top=dir^side;
       if(j)distance+=(pos(u)-pos(u-1./slices)).Size();
       for(int i=0;i<=sides;i++){
          double a=2.*UE_DOUBLE_PI*i/sides;
          const double w=(1.+.111*FMath::Cos(4.*a+seed+1.8*u)+.073*FMath::Cos(7.*a+3.*u+seed))*FMath::Lerp(thick,tip,u);
          const FVector n=side*FMath::Cos(a)+top*FMath::Sin(a);
          FVector p=centre+n*w;
          if(j==slices&&tip>.35)p+=dir*tip*(.58*FMath::Sin(7.*a)+.26*FMath::Sin(3.*a));
          int k=wood.Add(p,n,FColor(78,0,0,255),a*thick*.61,distance);
          if(i&&j)wood.Quad(k-sides-2,k-sides-1,k-1,k);
       }
       if(j==slices){
          int last=wood.Vert.Num()-1;
          const int k=wood.Add(centre,dir*(j?1.:-1.),FColor(242,0,230,255),0.,distance);
          for(int b=last-sides;b<last;b++)wood.Faces.Append({k,b,b+1});
          const int k0=wood.Add(pos(0.),-dir,FColor(154,0,255,255),0.,0.);
          for(int b=first;b<first+sides;b++)wood.Faces.Append({k0,b+1,b});
       }
    }
 };
 auto arch=[&](FVector a,FVector b,double lift,double thick,double tip,int sides=8){
    auto line=[&](double t){return FMath::Lerp(a,b,t)+up*(4.*t*(1.-t)*lift);};
    stem(line,thick,tip,9,sides,a.X);
 };
 auto root=[&](double x,double y){return FVector(x,y,Height(x,y));};
 for(auto site:{root(7068.,1537.),root(7206.,1522.)}){
    for(int i=0;i<15;i++){
       double heading=i*137.51+10.*rng.FRand();
       const FVector dir=FRotator(0.,heading,0.).Vector();
       const double reach=rng.FRandRange(19.,47.);
       FVector q=site+dir*reach;
       q.Z=Height(q.X,q.Y)-.67;
       const double height=rng.FRandRange(9.,23.);
       auto plate=[&](double t){
          return FMath::Lerp(site,q,t)+up*(height*FMath::Square(1.-t)+.59*FMath::Sin(6.*t))
               +(dir^up)*(FMath::Sin(7.*t)*1.9*t);
       };
       stem(plate,rng.FRandRange(1.8,3.6),.38,19,13,i*4.);
       for(int k=0;k<3;k++){
          double s=.27+.16*k;
          FVector p=plate(s),b=p+dir*7.+(dir^up)*rng.FRandRange(-6.,6.);
          arch(p,root(b.X,b.Y)-up,1.33,1.13-.22*k,.18,9);
       }
    }
 }
 // Dead trees bridge the bank and carry epiphytes. A snapped trunk in
 // the foreground marks the small clearing below the old fig.
 struct FSnag {double x,y,x2,y2,r;};
 constexpr FSnag drift[]={{7228,1501,7281,1535,1.35},{7151,1551,7175,1521,2.17},
    {7004,1478,7046,1465,1.65},{7041,1433,7098,1447,1.29},{7104,1483,7164,1492,1.64},
    {7189,1450,7225,1433,.81},{6903,1319,6940,1265,1.27},{7319,1297,7317,1330,.97},
    {7123,1348,7164,1297,1.37},{7209,1170,7253,1258,1.59},{6192,1117,6224,1151,1.35}};
 for(const auto& log:drift){
    FVector from=root(log.x,log.y)+up*(log.r*.5),to=root(log.x2,log.y2);
    to.Z=FMath::Max(to.Z+.42*log.r,LQ::Water(to.X,to.Y)-.42);
    if(FMath::Abs(to.Z-from.Z)>.51*FVector::Dist2D(from,to)||Luoyu::Clear(from.X,from.Y,9.)||Luoyu::Clear(to.X,to.Y,6.))continue;
    FVector axis=(to-from).GetSafeNormal(),side=(up^axis).GetSafeNormal();
    auto bole=[&](double t){return FMath::Lerp(from,to,t)+up*(.74*FMath::Sin(3.6*t))+side*(.51*FMath::Sin(6.*t));};
    stem(bole,log.r,log.r*.64,20,18,from.X);
    for(int b=0;b<9;b++){
       double t=rng.FRandRange(.23,1.);
       FVector p=bole(t),v=side*(b%2?1.:-1.)+axis*.8+up*rng.FRandRange(-.12,1.4);
       arch(p,p+v*log.r*rng.FRandRange(1.3,4.),.24,log.r*.32,.085);
    }
    for(int b=0;b<38;b++){
       double t=rng.FRandRange(.04,.93);
       FVector p=bole(t)+up*(log.r*(.93-.34*t));
       for(int k=0;k<4;k++){
          const FVector ray=FRotator(0.,137.5*k+b,0).Vector();
          double l=rng.FRandRange(.18,.72);
          int a=wood.Add(p,up,FColor(82,255,0,255),0,0);
          for(int sign:{-1,1})wood.Add(p+(ray*.46+up*.59+(ray^up)*(.15*sign))*l,up,FColor(179,255,0,255),.5*sign,.4);
          wood.Add(p+(ray+up*.44)*l,up,FColor(229,255,0,255),1,1);
          wood.Quad(a,a+1,a+2,a+3);
       }
    }
 }
 // Descending limbs from the old fig form an irregular lattice of aerial roots.
 for(int i=0;i<6;i++){
    const auto a=root(7068.,1537.);
    const auto b=root(7011.+i*21.+rng.FRandRange(-7.,7.),1484.+rng.FRandRange(7.,37.));
    const double rise=rng.FRandRange(24.,39.);
    auto limb=[&](double t){return FMath::Lerp(a,b,t)+up*(rise*(1.-t*t)+4.*FMath::Sin(6.*t+i)*(1.-t)-1.6)+FVector(5.*FMath::Sin(8.*t+i)*t,0.,0.);};
    stem(limb,2.1,.67,24,13,i);
    for(int k=0;k<17;k++){
       const auto p=limb(rng.FRandRange(.21,.77));
       FVector q=p+FVector(rng.FRandRange(-1.,1.),rng.FRandRange(-1.,1.),-rng.FRandRange(6.,19.));
       q.Z=FMath::Max(q.Z,double(Height(q.X,q.Y))-.25);
       auto liana=[&](double t){return FMath::Lerp(p,q,t)+FVector(.17*FMath::Sin(6.*t),.22*FMath::Sin(8.*t),0.);};
       stem(liana,rng.FRandRange(.06,.24),.026,9,5,k);
    }
 }
 for(int i=0;i<72;i++){
    double x=rng.FRandRange(6825.,7300.),y=1454.+.085*(x-7000.)+rng.FRandRange(-64.,64.);
    for(int j=0;j<7;j++){
       FVector p=root(x+rng.FRandRange(-6.,6.),y+rng.FRandRange(-5.,5.));
       if(Luoyu::Clear(p.X,p.Y,7.)||LQ::Spill::Floodway(p.X,p.Y,2.))continue;
       double w=.17+FMath::Pow(rng.FRand(),3.f)*(j==0?4.6:1.28);
       if(FMath::Abs(p.Y-1454.-.085*(p.X-7000.))<8.)w*=.36;
       Tor(talus,p-up*w*.46,w*1.26,w*.87,w*1.21,.34+rng.FRand()*.54,i*17+j);
    }
 }
}
