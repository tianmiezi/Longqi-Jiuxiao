// Longqi. Metres, X downstream. Each discharge owns a reach of the lip, a
// receiving surface and the strip of white water it feeds. The two benches
// use the very same edge function for the basalt, the wash and the spill.
void MountainTorrent(AExplorer* owner,FPoolMesh& water,FPoolMesh& froth,FPoolMesh& mist,FPoolMesh& stone,
                     FPoolMesh& glass,FPoolMesh& surge,FPoolMesh& drops){
 using namespace LQ::Reach;
 FRandomStream rng(574703);
 auto rnd=[&](double a,double b){return double(rng.FRandRange(float(a),float(b)));};
 auto byte=[](double a){return uint8(FMath::Clamp(a*255.+.5,0.,255.));};
 struct Bench {double y,w,x,z,tilt;};
 constexpr Bench banks[]={{-114.,26.,6550.,402.,-.124},{79.,38.,6569.,354.,.176}};
 auto edge=[](const Bench& b,double y){
    const double s=(y-b.y)/b.w;
    return b.x-12.*s*s+3.8*FMath::Sin(.23*y)+3.1*T(y,b.z,7.);
 };
 auto benchZ=[](const Bench& b,double y){
    return b.z+b.tilt*(y-b.y)+1.41*T(y,84.,8.)+.53*T(y,357.,3.);
 };
 for(const auto& b:banks){
    constexpr int nx=112,ny=104;
    // A continuous eroded cap folds down into a broken escarpment. The
    // small projecting teeth at its sides are set back from the outlet.
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
       const double s=j*2./ny-1.,y=b.y+s*b.w*1.13;
       const double a=FMath::Min(1.,i/33.),f=FMath::Max(0.,(i-33.)/(nx-33.));
       double z=benchZ(b,y)-.57+(1.-a)*1.4-f*(b.z-235.);
       const double joint=y+.145*z+2.5*T(y,z,35.);
       const double fracture=FMath::Clamp(4.9*T(joint,z*.36,9.),-1.,1.);
       const double ledge=Ramp(0.,.12,f);
       const double x=edge(b,y)-78.*(1.-a)+ledge*(4.*fracture+9.*T(y,z,23.)-7.)+
             3.2*f*FMath::Sin(.112*z+y*.073)-f*(19.+10.*s*s);
       z+=.58*T(y,x,4.)+ledge*(1.7*T(y,z,6.)+.68*T(y,z,2.1));
       const int k=stone.Add({x,1176.+y,z},FVector::UpVector,FColor::White,y*.1,z*.1);
       if(i&&j)stone.Quad(k-nx-2,k-nx-1,k-1,k);
    }
    for(int n=0;n<31;n++){
       const double s=(n%2?1.:-1.)*rnd(.71,1.16);
       const double y=b.y+s*b.w,r=rnd(2.,9.);
       const double z=benchZ(b,y)+rnd(-14.,10.);
       Tor(stone,{edge(b,y)-rnd(8.,35.),y+1176.,z-53.},1.85*r,r*.87,53.,b.tilt,n+316);
    }
 }
 // Isolated stone fins above the two shelves and at the deep channel.
 // Keep all of the throat between the arch and the water free for flight.
 for(FVector p:{FVector(-139,5,7),FVector(-96,6,5),FVector(-83,3,1.7),
                 FVector(-25,3,1.3),FVector(16,5,4),FVector(46,6,9),
                 FVector(70,4,2),FVector(111,5,7),FVector(143,6,11)}){
    const double lip=LipX(6500.,p.X);
    for(int i=0;i<7;i++){
       const double offset=rnd(-1.,1.),scale=1.-.62*FMath::Abs(offset);
       const double z=477.+scale*p.Z+rnd(-2.,1.);
       Tor(stone,{lip+rnd(-16.,3.),1176.+p.X+p.Y*offset,z-32.},
          p.Y*rnd(.75,1.18),p.Y*.54,32.,.23,rng.RandRange(15,997));
    }
 }
 // Eroded ribs extend down to the foot instead of leaving flat bottoms
 // visible from the air. A weathered top has a small soil pocket. Instance
 // local cliff pines and meshed fern fans in those pockets, never in midair.
 TArray<FTransform> growth[4];
 auto spur=[&](double x,double y,double z,double width,double reach,double foot){
    constexpr int n=32,m=29;
    const double dip=rnd(-.17,.18),pitch=rnd(-.24,.09),salt=rnd(-233.,344.);
    auto height=[&](double u,double v){
       return z+dip*v*width+pitch*u*reach+1.82*T(v*width+salt,u*reach,6.)+
              .53*T(v*width,u*reach+salt,2.3)-3.4*Ramp(.5,1.,FMath::Sqrt(u*u+v*v));
    };
    const int root=stone.Vert.Num();
    for(int j=0;j<=m;j++)for(int i=0;i<n;i++){
       const double theta=2.*UE_DOUBLE_PI*i/n;
       const double c=FMath::Cos(theta),s=FMath::Sin(theta);
       const double a=FMath::Max(0.,1.-j/23.);
       const double cut=T(c*9.+salt,s*10.+salt,4.5);
       const double step=FMath::Clamp(T(c*8.+salt,s*11.+a*24.,5.)*4.,-1.,1.);
       const double size=(1.+.32*cut+.13*T(salt+6.*s,9.*c,2.7)+.093*step)*
                     (1.+.31*a+.19*FMath::Sin(4.*a+salt)*Ramp(0.,.22,a))*(j<=23?1.:(m-j)/6.);
       const double u=c*size,v=s*size;
       const double land=height(u,v);
       const double h=FMath::Lerp(land,foot,a)+Ramp(.0,.22,a)*(3.1*step+1.2*cut);
       const double sx=x+reach*(u+.27*a+dip*FMath::Sin(a*5.));
       const double sy=y+width*(v+.18*a*FMath::Sin(salt));
       int k=stone.Add({sx,sy+1176.,h},FVector::UpVector,FColor::White,sy*.1,h*.1);
       if(j){const int right=root+j*n+(i+1)%n;stone.Quad(k-n,right-n,k,right);}
    }
    const int kind=rng.RandRange(0,1);
    if(width>7.)for(int i=0;i<(width>17.?4:2);i++){
       const double u=rnd(-.42,.25),v=rnd(-.43,.43),scale=rnd(.49,.96);
       growth[kind].Emplace(FRotator(rnd(-9.,8.),rnd(-180.,180.),rnd(-11.,10.)),
           M(x+u*reach,y+1176.+width*v,height(u,v)-1.1),FVector(scale,scale,scale));
    }
    for(int i=0;i<24;i++){
       const double u=rnd(-.19,.74),v=rnd(-.63,.63);
       if(u*u+v*v>.51)continue;
       const double scale=rnd(1.4,3.9);
       growth[2+i%2].Emplace(FRotator(rnd(-24.,9.),rnd(-180.,180.),rnd(-19.,22.)),
           M(x+u*reach,y+1176.+width*v,height(u,v)-.44),FVector(scale,scale,scale));
    }
 };
 for(double flank:{-1.,1.}){
    spur(6504.,flank*153.,flank>0?485.:468.,23.,31.,239.);
    spur(6529.,flank*145.,flank>0?435.:398.,17.,24.,224.);
    spur(6567.,flank*149.,flank>0?366.:317.,22.,32.,211.);
    spur(6589.,flank*134.,flank>0?309.:287.,13.,21.,214.);
    for(int i=0;i<8;i++){
       const double x=rnd(6528.,6606.);
       spur(x,flank*rnd(135.,169.),rnd(336.,415.)-.86*(x-6528.),rnd(5.,13.),rnd(7.,22.),238.);
    }
 }
 // Deeply keyed wedges split the headwater into uneven tongues.
 spur(6492.,-67.,481.3,5.6,9.,404.);
 spur(6501.,-61.6,478.4,2.9,5.,411.);
 spur(6498.,-8.,479.6,3.2,6.,421.);
 spur(6494.,-6.,478.5,2.9,5.,422.);
 spur(6513.,14.,483.2,4.9,7.,390.);
 spur(6505.,45.,483.,8.,15.,374.);
 spur(6509.,43.,469.,8.,13.,319.);
 spur(6541.,38.,383.,8.,19.,227.);
 spur(6512.,108.,455.,10.,19.,254.);
 spur(6536.,108.,364.,8.,14.,232.);
 spur(6507.,-94.,421.,7.,13.,235.);
 spur(6537.,-125.,398.,6.,11.,226.);
 for(int k=0;k<4;k++){
    auto* mesh=IslandShape(k<2?FloraName(k?2:4):FString::Printf(TEXT("Thicket_%02d"),k-2));
    if(!mesh)continue;
    auto* group=NewObject<UInstancedStaticMeshComponent>(owner);
    group->SetupAttachment(owner->GetRootComponent());group->SetStaticMesh(mesh);
    group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    group->SetCanEverAffectNavigation(false);group->InstancingRandomSeed=241+k;
    group->SetCullDistances(k<2?162000:62100,k<2?190000:80000);group->RegisterComponent();
    group->AddInstances(growth[k],false,false,false);
 }
 // from/to: -1 means upper lake / lower pool. Positive flow does not
 // start in mid-air. A branch leaving a bench overlaps its standing wash.
 struct Run{int from,to;double c,r,v,h,spread,drift,weight;};
 constexpr Run runs[]={
    {-1, 0,-115.,18., 8.5,3.5, 3.,  .5,.63},
    {-1,-1, -85., 6.,16.5,2.2, 5.,-5.2,.42},
    {-1,-1, -40.,45.,19.4,6.5, 6.,-1.8,.96},
    {-1,-1,   9., 9.,14.4,3.5, 4., 3.4,.57},
    {-1,-1,  30.,14.,20.4,5.8, 7., 2.6,.86},
    {-1, 1,  76.,23.,10.5,4.4, 6., -4.2,.68},
    {-1,-1, 122.,7.,12.6,1.9, 5., 3.6,.48},
    { 0,-1,-127., 8., 7.5,2.1, 6.,-5.4,.48},
    { 0,-1,-109., 9.,12.1,3.3, 6., 6.1,.66},
    { 0,-1, -97., 3., 6.2,1.2, 2., 1.2,.31},
    { 1,-1,  57.,10.,12.2,3.4, 7.,-9.7,.63},
    { 1,-1,  79., 6., 6.1,1.8, 5., 1.7,.39},
    { 1,-1,  94.,14.,10.9,2.9,11., 7.8,.64},
    { 1,-1,  43., 2., 5.7,1.1, 3.,-1.8,.23}
 };
 auto puff=[&](FVector p,double width,double height,double turn,double opacity,double key){
    FVector right(FMath::Sin(turn),FMath::Cos(turn),0.);
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
       int k=mist.Add(p+right*((2.*i-1.)*width)+FVector(0.,0.,(2.*j-1.)*height),
          FVector(right.Y,-right.X,0.),FColor(byte(opacity),byte(key),0,255),i,j);
       if(i&&j)mist.Quad(k-3,k-2,k-1,k);
    }
 };
 int contacts=0,invalid=0;
 for(int id=0;id<UE_ARRAY_COUNT(runs);++id){
    const auto& jet=runs[id];
    const double seed=27.+id*53.;
    struct Lane{double q,y,x,z,run,throwY,life,weight;};
    auto lane=[&](double q){
       const double y=jet.c+q*jet.r;
       const double x=jet.from<0?LipX(6500.,y)+1.65*T(y,88.,13.):edge(banks[jet.from],y);
       const double z=jet.from<0?477.:benchZ(banks[jet.from],y);
       const double dy=q*jet.spread+jet.drift;
       const double destY=y+dy;
       const double level=jet.to<0?257.:benchZ(banks[jet.to],destY);
       const double t=(FMath::Sqrt(1.96+19.62*(z-level))-1.4)/9.81;
       const double vigour=T(y,seed,17.)+.37*T(y,seed+46.,6.2);
       const double crest=id==2?2.53*FMath::Cos(.117*y+.54)+.73*FMath::Sin(.36*y):0.;
       const double reach=(jet.v+crest+1.9*vigour)*t*.933;
       // Capture the short branch before the end of its receiving shelf;
       // the big jets must also finish before the next, oblique spillway.
       const double far=jet.to<0?LipX(6662.,destY)-12.:edge(banks[jet.to],destY)-5.6;
       const double nearX=jet.to<0?x+10.:x+4.;
       double run=FMath::Clamp(x+reach,nearX,far)-x;
       const double base=jet.to<0?Surface(x+run,destY+1176.):level;
       const double life=(FMath::Sqrt(1.96+19.62*(z-base))-1.4)/9.81;
       const double weight=FMath::Clamp(jet.weight+.24*vigour+.11*FMath::Cos(.336*y+seed),.10,1.);
       return Lane{q,y,x,z,run,dy,life,weight};
    };
    auto path=[&](const Lane& l,double u,double depth){
       const double f=FMath::Max(0.,u),t=u*l.life;
       const double v=l.run/(l.life*.933),g=1.4+FMath::Max(0.,t)*9.81;
       const double mag=FMath::Sqrt(v*v+g*g);
       const double phase=t+.043*FMath::Sin(.381*l.y+seed);
       const double wav=T(l.y,seed+12.7*phase,10.)+.24*T(l.y,seed+19.3*phase,4.);
       const double r=Ramp(-.02,.71,f)*(1.-Ramp(.83,1.,f));
       const double offset=(jet.from<0?5.1:2.79)*wav*r;
       double x=l.x+l.run*u*(1.-.067*f)/.933+offset;
       if(id==2){
          // The overhanging vault is further downstream than the lip.
          // Preserve a walkable pocket behind even the slowest strands.
          const double minX=LQ::Grotto::Rim(l.y+1176.)+13.;
          x+=FMath::Max(0.,minX-x)*Ramp(.45,.71,f)*(1.-Ramp(.87,1.,f));
       }
       const double y=l.y+l.throwY*f*f+1176.+r*(2.12*wav+1.43*T(l.y,t*9.,9.)+2.63*FMath::Sin(.075*l.y+seed+f*3.4));
       const double z=l.z-f*l.life*(1.4+4.905*f*l.life)+(.16+.15*wav)*(1.-Ramp(.87,1.,f))+wav*1.23*r-
                         .61*Ramp(-.03,-.14,u);
       // Start flat, curl over the lip, then aerate without a rigid pipe rim.
       const double taper=FMath::Pow(FMath::Max(0.,1.-l.q*l.q),.38);
       const double h=jet.h*(.22+.68*v/mag+.23*f)*(.93+.27*wav)*taper;
       const double surgeHeight=1.76*T(l.y,seed+2.,13.)+.73*T(l.y,seed,4.4);
       const double d=h*(depth-(1.-Ramp(-.09,.16,u)))+surgeHeight*Ramp(-.11,.05,u)*(1.-Ramp(.16,.46,u));
       return FVector(x+d*g/mag,y,z+d*v/mag);
    };
    const int nx=2*FMath::CeilToInt(4.+jet.r*1.26);
    const int ny=FMath::CeilToInt(lane(0.).life*19.);
    const int brim=FMath::CeilToInt(.83*ny/lane(0.).life);
    // Feed the crest with converging, intermittent foam lines. The
    // headrace is level with the river and fades upstream without a seam.
    if(jet.from<0){
       for(int a=0;a<1+int(.32*jet.r);++a){
          const double q0=rnd(-.95,.95),w=rnd(.42,2.74)/jet.r;
          const double span=rnd(17.,46.),swing=rnd(-.12,.12);
          const int hue=rng.RandRange(0,255);
          for(int j=0;j<=29;j++)for(int k=0;k<=4;k++){
             double f=1.-j/29.,s=k*.5-1.;
             double q=FMath::Clamp(q0+f*swing+(.61+.64*f)*w*s,-1.,1.);
             const auto l=lane(q);
             const double t=-f*span/jet.v;
             const double x=l.x-span*f,y=1176.+l.y+1.91*f*T(l.y,f*30.,11.);
             const double h=Stream(1,Local(x,y),y-1176.)+.49+.15*T(x,y,3.2);
             int m=froth.Add({x,y,h},FVector::UpVector,FColor(byte((1.-s*s)*Ramp(1.,.32,f)),153,hue,0),l.y,t);
             if(k&&j)froth.Quad(m-6,m-5,m-1,m);
          }
       }
    }
    // A lit folded skin and a single transmissive film inside it. UV.y
    // is time in seconds, alpha is normalised age along this discharge.
    for(int side=-1;side<=1;side++){
       FPoolMesh& skin=side?water:glass;
       const int rows=side?ny:ny/2;
       const int head=side?brim:0;
       for(int i=0;i<=nx;i++){
          const double q=2.*i/nx-1.;
          const Lane l=lane(q);
          for(int j=-head;j<=rows+2;j++){
             const double u=double(j)/rows;
             const double v=l.run/(.933*l.life);
             const FVector n=FVector(1.4+9.81*FMath::Max(0.,u*l.life),q*8.,v).GetSafeNormal();
             const FColor ink(byte(l.weight),byte(FMath::Pow(FMath::Abs(q),3.8)),(29+id*73)%255,byte(u));
             const int k=skin.Add(path(l,u,side),side<0?-n:n,ink,l.y,l.life*u);
             const int stride=rows+head+3;
             if(i&&j>-head)skin.Quad(k-stride-1,k-1,k-stride,k);
          }
       }
    }
    // Runnels peel off the two faces with drag. Each has a different
    // birth point, flight duration and a swirled, feathered side edge.
    const int count=FMath::CeilToInt(jet.r*1.39+3.);
    for(int n=0;n<count;n++){
       const double side=n%4==0?-1.:1.,birth=rnd(.018,.68),origin=rnd(-.99,.99);
       const double pitch=rnd(1.85,5.8),width=rnd(.31,2.43)/jet.r;
       const double shear=rnd(-3.,3.);
       const uint8 tint=rng.RandRange(0,255);
       for(int j=0;j<=51;j++)for(int s=0;s<=4;s++){
          const double k=j/51.,f=birth+k*(1.-birth),a=s*.5-1.;
          const auto l=lane(FMath::Clamp(origin+a*width*(.38+k*1.79),-.999,.999));
          FVector p=path(l,f,side);
          p.X+=side*k*(pitch*2.5+T(l.y,seed+k*9.,5.3)*2.);
          p.Y+=k*(shear+1.63*a+1.42*FMath::Cos(seed+k*8.));
          p.Z+=FMath::Sin(UE_DOUBLE_PI*k)*pitch*1.86;
          const int m=froth.Add(p,FVector::ForwardVector,FColor(byte((1.-a*a)*Ramp(0.,.14,k)*(1.-Ramp(.9,1.,k))),side<0?118:232,tint,byte(f)),l.y+a*1.7,f*l.life);
          if(j&&s)froth.Quad(m-6,m-5,m-1,m);
       }
    }
    // Integrate a receiving strip ALONG the curved pressure line. The
    // centre row (dx=0) belongs to every path sample, even at the tips.
    const bool pool=jet.to<0;
    const double strength=FMath::Clamp(jet.h*.088+lane(0.).life*.068,.23,1.);
    const double back=pool?6.+9.*strength:6.;
    const int cols=nx+12,rows=pool?66:36;
    double worst=0.;
    for(int i=0;i<=cols;i++){
       const double q=FMath::Clamp(2.*(i-6)/nx-1.,-1.,1.);
       const auto l=lane(q);
       const double wing=(i<6?i-6:i>cols-6?i-cols+6:0)*1.18;
       const FVector contact=path(l,1.,0.);
       const double y=contact.Y+wing;
       const double limit=pool?LipX(6662.,y-1176.)-.24:edge(banks[jet.to],y-1176.)+.24;
       const double tail=FMath::Max(1.,FMath::Min(limit-contact.X,pool?27.+43.*strength:55.));
       const double across=1.-Ramp(.04,6.94,FMath::Abs(wing));
       const double wave=strength*(.67+.33*l.weight);
       for(int j=0;j<=rows;j++){
          const double a=j<14?(j-14.)/14.:(j-14.)/(rows-14.);
          const double dx=a*(a<0.?back:tail),x=contact.X+dx;
          const double apron=across*Ramp(-1.,-.25,a)*(pool?1.-Ramp(.39,1.,a):1.);
          const double h=pool?Surface(x,y):benchZ(banks[jet.to],y-1176.);
          const double z=h+.38+.38*apron+apron*(.42*T(x,y,5.)+.18*T(x,y,1.7));
          const double thrust=wave*FMath::Exp(-FMath::Abs(dx)*.086);
          const int k=surge.Add({x,y,z},FVector::UpVector,
              FColor(byte(apron),byte(thrust),pool?255:0,byte(wave)),dx,y-1176.);
          if(i&&j)surge.Quad(k-rows-2,k-1,k-rows-1,k);
          if(j==14&&wing==0.){
             const double dz=FMath::Abs(contact.Z-h);
             worst=FMath::Max(worst,dz);
             if(dz>.025||x>=limit||!FMath::IsFinite(z))invalid++;
             contacts++;
          }
       }
    }
    const FVector toe=path(lane(0.),1.,0.);
    UE_LOG(LogTemp,Display,TEXT("VEIL_CONTACT branch=%d shelf=%d x=%.2f y=%.2f z=%.2f maxDatumError=%.3f"),id,jet.to,toe.X,toe.Y,toe.Z,worst);
    // Independent trajectories for water thrown back by the impact.
    // Reuse the live ballistic particle shader, with no old emission band.
    const int pieces=FMath::CeilToInt(jet.r*(pool?18.:16.));
    for(int n=0;n<pieces;n++){
       const auto l=lane(rnd(-1.,1.));
       const FVector p=path(l,1.,0.)+FVector(rnd(-1.9,3.4),rnd(-1.6,1.6),.35);
       const FColor tag(rng.RandRange(0,255),rng.RandRange(0,255),159,255);
       for(int j=0;j<2;j++)for(int i=0;i<2;i++){
          const int k=drops.Add(p+FVector(0.,2.*i-1.,2.*j-1.),FVector::ForwardVector,tag,i,j);
          if(i&&j)drops.Quad(k-3,k-2,k-1,k);
       }
    }
    for(int n=0;n<FMath::CeilToInt(jet.r*.59+4.);n++){
       const auto l=lane(rnd(-1.,1.));
       const double h=(pool?rnd(15.,39.):rnd(12.,24.))*strength;
       FVector p=path(l,1.,0.)+FVector(rnd(-3.,27.)*strength,rnd(-5.,5.),h*.47);
       puff(p,h*rnd(.68,1.34),h,rnd(-1.16,1.16),rnd(.36,.79),rng.FRand());
    }
    for(int n=0;n<FMath::CeilToInt(jet.r*.24);n++){
       const auto l=lane(rnd(-1.,1.));
       const double f=rnd(.36,.91);
       const FVector p=path(l,f,1.)+FVector(rnd(3.,9.),rnd(-9.,11.),0.);
       puff(p,rnd(6.,16.),rnd(12.,24.),rnd(-1.15,1.15),rnd(.13,.39),rng.FRand());
    }
 }
 UE_LOG(LogTemp,Display,TEXT("VEIL_READY runs=%d samples=%d invalid=%d faces=%d surge=%d"),UE_ARRAY_COUNT(runs),contacts,invalid,water.Faces.Num()/3,surge.Faces.Num()/3);
}
