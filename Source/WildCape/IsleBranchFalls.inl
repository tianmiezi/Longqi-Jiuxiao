// Secondary springs of Luoyu. The stages are carved in CarveEast.py in
// the original chart. Bed and stage remain independent at an overfall.
namespace Luoyu {
using RainBasin::UnitByte;
void Channels(FPoolMesh& water){
 if(LQ::Spill::Wash.Num()!=LQ::Spill::Count)return;
 TArray<int32> ids;
 ids.Init(INDEX_NONE,LQ::Spill::Count);
 auto knot=[&](int i){
    if(ids[i]!=INDEX_NONE)return ids[i];
    const double x=6100.+1.25*(i%LQ::Spill::NX),y=175.+1.25*(i/LQ::Spill::NX);
    const double level=LQ::Spill::Wash[i]/32.;
    const double bed=LQ::Spill::Land[i]/32.;
    const double bearing=LQ::Spill::Direction[i]*(2.*UE_DOUBLE_PI/255.)-UE_DOUBLE_PI;
    const double pressure=LQ::Spill::Aeration[i]/255.;
    const double junction=Ramp(176.,157.,level)*Ramp(6750.,6810.,x);
    const auto slope=[&](int shift){
       auto probe=[&](int index){
          const int change=int(LQ::Spill::Wash[index])-int(LQ::Spill::Wash[i]);
          return FMath::Abs(change)<128?change*.03125:.0;
       };
       return .4*(probe(i+shift)-probe(i-shift));
    };
    const double sx=slope(1),sy=slope(LQ::Spill::NX);
    const FVector n=FVector(-sx,-sy,1.).GetSafeNormal();
    const double detail=.066+.071*pressure;
    // The lower pools tuck under the existing through channel by 0.19 m.
    const double h=level+.094-.123*junction+detail*T(x,y,5.51);
    const auto color=FColor(UnitByte(.5+.5*FMath::Cos(bearing)),UnitByte(.5+.5*FMath::Sin(bearing)),
        UnitByte(FMath::Max(pressure,Ramp(.05,.43,FMath::Sqrt(sx*sx+sy*sy)))),UnitByte(Ramp(.18,12.4,level-bed)));
    int k=water.Add({x,y,h},n,color,.01*x,.01*y);
    ids[i]=k;return k;
 };
 for(int j=1;j<LQ::Spill::NY-2;++j){
    for(int i=j*LQ::Spill::NX+1;i<(j+1)*LQ::Spill::NX-2;++i){
       if(!LQ::Spill::Wash[i]||!LQ::Spill::Wash[i+1]||!LQ::Spill::Wash[i+LQ::Spill::NX]||!LQ::Spill::Wash[i+LQ::Spill::NX+1])continue;
       const int a=i,b=i+1,c=i+LQ::Spill::NX,d=c+1;
       if(LQ::Spill::Wash[a]+39<LQ::Spill::Land[a]&&LQ::Spill::Wash[b]+39<LQ::Spill::Land[b]&&LQ::Spill::Wash[c]+39<LQ::Spill::Land[c]&&LQ::Spill::Wash[d]+39<LQ::Spill::Land[d])continue;
       if(FMath::Max(FMath::Max(LQ::Spill::Wash[a],LQ::Spill::Wash[b]),FMath::Max(LQ::Spill::Wash[c],LQ::Spill::Wash[d]))-
          FMath::Min(FMath::Min(LQ::Spill::Wash[a],LQ::Spill::Wash[b]),FMath::Min(LQ::Spill::Wash[c],LQ::Spill::Wash[d]))>149)continue;
       water.Quad(knot(a),knot(b),knot(c),knot(d));
    }
 }
 UE_LOG(LogTemp,Display,TEXT("LUOYU_CHANNEL verts=%d triangles=%d"),water.Vert.Num(),water.Faces.Num()/3);
}
struct FDrop {
 FVector cap,toe,down,out;
 double width,lake,throat;
 bool mouth;
 FVector Side()const{return FVector(-down.Y,down.X,0.);}
 FVector Foot()const{return FVector(-out.Y,out.X,0.);}
 double Height()const{return cap.Z-toe.Z;}
};
inline TArray<FDrop> Cuts;
inline bool Clear(double x,double y,double pad){
   if(x<6410.||x>7150.||y<476.||y>1910.)return false;
   const FVector2D p(x,y);
   for(const auto& cut:Cuts){
      const FVector2D shaft(cut.toe-cut.cap),offset=p-FVector2D(cut.cap);
      const double s=FMath::Clamp(FVector2D::DotProduct(offset,shaft)/shaft.SizeSquared(),-.19,1.21);
      const double r=FMath::Lerp(cut.width,cut.lake,s);
      if((offset-shaft*s).SizeSquared()<FMath::Square(r*1.27+pad))return true;
   }
   return false;
}
void Plunge(const FDrop& a,FRandomStream& rng,FPoolMesh& jet,FPoolMesh& foam,FPoolMesh& mist,FPoolMesh& pool,FPoolMesh& lace){
    auto random=[&](double b,double e){return double(rng.FRandRange(b,e));};
    const FVector down=a.down;
    const FVector left=a.Side();
    const FVector horizontal=FVector(a.toe.X-a.cap.X,a.toe.Y-a.cap.Y,0.);
    const double gravity=9.81;
    const double lead=FMath::Min(1.25,.103*FMath::Sqrt(gravity*a.Height()));
    const double flight=(FMath::Sqrt(lead*lead+2.*gravity*a.Height())-lead)/gravity;
    const double speed=horizontal.Size()/(.934*flight);
    const double seed=random(.0,.98);
    const double depth=FMath::Clamp(.093*a.width,.89,3.26);
    const int jets=a.width>19.?3:2;
    const double skew=T(a.cap.X,a.cap.Y,41.);
    const double offset=FMath::Clamp(.47+.36*skew,.04,.81);
    const double divide=FMath::Clamp(.357+.28*T(a.cap.X,a.cap.Y,61.),.223,.511);
    const double e[4]={-1.,-1.+2.*divide,jets==2?1.:.379+.243*offset,1.};
    // Asymmetric gaps at the lip separate the heavy streams from
    // intermittent peeled drop trains. Time in UV.y follows free fall.
    auto point=[&](double q,double t,double side,double extra){
       const double f=FMath::Max(0.,t/flight);
       const double birth=Ramp(-.084,.147,f);
       const double place=FMath::Clamp(t/flight,-.3,1.08);
       const double metres=a.width*q;
       const double swell=T(metres+seed*145.,t*7.,13.);
       const double rag=T(metres+531.*seed,t*21.,5.)+.41*T(metres,t*31.+81.*seed,3.);
       const double vein=T(seed*116.+metres,0.,7.);
       const double loft=Ramp(.0,.59,f)*Ramp(1.07,.881,f);
       const double h=depth*(.35+.63*speed/FMath::Sqrt(speed*speed+FMath::Square(lead+gravity*t))+.33*f)
           *(.91+.23*rag+.28*vein);
       const double step=FMath::Clamp(2.41*vein+1.28*rag,-2.7,3.04);
       const FVector emission=a.cap+left*metres+down*step;
       const FVector arrival=a.toe+a.Foot()*(q*a.lake*.591);
       FVector p=FMath::Lerp(emission,arrival,place*(1.-.066*f)/.934);
       p.Z=a.cap.Z-(lead+4.905*FMath::Max(.0,t))*FMath::Max(.0,t);
       if(t<.0)p.Z-=.5*Ramp(.0,-.42,t)+2.56*Ramp(-.29,-.61,t);
       const FVector faced=FVector(horizontal.X,horizontal.Y,0.).GetSafeNormal();
       const FVector n=(faced*(lead+gravity*FMath::Max(.0,t))+FVector::UpVector*speed).GetSafeNormal();
       const double fold=loft*(2.08*swell+1.19*rag+(4.17+5.6*offset)*vein);
       const double widening=loft*(.13+offset*.48)*(1.+.36*vein);
       p+=left*(metres*widening)+down*(loft*3.2*vein+1.61*loft*rag);
       p+=left*(fold+extra*.71*loft)+n*(fold*.731+h*side*birth+extra);
       p.Z+=(.33+.65*loft)*swell+.26*rag-.62*Ramp(-.03,-.7,t)+.16;
       return p;
    };
    const FVector across=(FVector::UpVector^horizontal).GetSafeNormal();
    const FVector along=horizontal.GetSafeNormal();
    for(int branch=0;branch<jets;++branch){
       const double margin=(.025+.043*offset);
       const double start=e[branch]+margin,end=e[branch+1]-margin*.801;
       const double strip=end-start;
       const bool light=branch>0&&branch==jets-1;
       const uint8 tag=UnitByte(random(.0,1.));
       const int cols=2*FMath::CeilToInt(5.+a.width*strip*.72);
       const int rows=FMath::CeilToInt(17.*flight);
       const int gap=FMath::Max(5,FMath::CeilToInt(.61*rows/flight));
       for(int skin=-1;skin<=1;++skin){
          auto& out=skin==0?lace:jet;
          const int vertical=skin==0?rows/2:rows;
          const int st=vertical+gap+3;
          for(int c=0;c<=cols;++c){
             const double s=double(c)/cols;
             const double q=FMath::Lerp(start,end,s);
             const double weight=FMath::Lerp(light?.49:.67,1.,Ramp(.96,.57,FMath::Abs(q)));
             const double torn=FMath::Pow(FMath::Abs(2.*s-1.),3.39);
             const double thickness=skin*weight*FMath::Pow(FMath::Max(0.,1.-FMath::Square(2.*s-1.)),.41);
             for(int r=-gap;r<=vertical+2;++r){
                const double phase=r/double(vertical),time=flight*phase;
                const FVector n=(along*(lead+gravity*FMath::Max(.0,time))+FVector::UpVector*speed+left*(q*2.6)).GetSafeNormal();
                const FVector p=point(q,time,thickness,.0);
                const FColor colour(UnitByte(weight),UnitByte(torn),tag,UnitByte(phase));
                int k=out.Add(p,skin<0?-n:n,colour,q*a.width,time);
                if(c&&r>-gap)out.Quad(k-st-1,k-1,k-st,k);
             }
          }
       }
    }
    // The narrow side water is drawn separately, so the transverse view
    // sees water with thickness and small detached curtains.
    const int strips=FMath::RoundToInt(1.5*a.width+7.);
    for(int i=0;i<strips;++i){
       const double start=random(-.039,.71),origin=random(-1.,1.);
       const double width=random(.021,.117),d=random(1.3,8.15);
       const double wind=random(-5.6,5.6);
       const double eoff=random(.7,5.14);
       const uint8 tint=rng.RandRange(0,255);
       const int n=FMath::CeilToInt(17.+6.*flight*(1.-start));
       for(int y=0;y<=n;++y)for(int x=0;x<=4;++x){
          const double u=y/double(n),v=.5*x-1.;
          const double f=FMath::Lerp(start,1.,u),q=origin+v*width*(.33+1.36*u);
          FVector p=point(q,f*flight,.74,d*u);
          p+=across*(u*(wind+1.36*FMath::Sin(seed*101.+i+u*9.1)));
          p.Z+=eoff*FMath::Sin(UE_DOUBLE_PI*u);
          uint8 cover=UnitByte((1.-v*v)*Ramp(.0,.118,u)*Ramp(1.,.87,u));
          const int k=foam.Add(p,along,FColor(cover,209,tint,UnitByte(f)),q*a.width,f*flight);
          if(y&&x)foam.Quad(k-6,k-5,k-1,k);
       }
    }
    for(int i=-2;i<=2;++i){
       const double size=FMath::Clamp((a.width+a.Height()*.071)*random(.67,1.44),9.,63.);
       FVector centre=a.toe+a.Foot()*i*a.width*.34+along*random(-.89,6.)+FVector::UpVector*random(2.,11.);
       RainBasin::Plume(mist,rng,centre,size,size*random(.37,.92),random(.39,.8));
    }
    if(a.Height()>73.)for(int i:{-1,1}){
       auto drift=a.cap+i*left*a.width+along*9.+FVector::UpVector*1.9;
       RainBasin::Plume(mist,rng,drift,a.width*.781+3.,random(6.7,13.4),random(.147,.49));
    }
    // Irregular entrainment area on the receiving pool.
    constexpr int nx=38,ny=36;
    for(int i=0;i<=ny;++i)for(int j=0;j<=nx;++j){
       const double x=2.*j/nx-1.,y=2.*i/ny-1.;
       const double l=FMath::Min(34.,1.46*a.lake);
       FVector p=a.toe+across*(y*a.lake*1.07)+along*(l*x+4.32);
       const double base=LQ::Water(p.X,p.Y);
       if(base>0.&&FMath::Abs(base-p.Z)<3.2)p.Z=base;
       p.Z+=.19+.133*T(p.X,p.Y,6.);
       const double radius=FMath::Sqrt(x*x+y*y);
       const double force=T(p.X,p.Y,4.146)+.48*T(p.X,p.Y,13.);
       const double pulse=Ramp(.943,.26,radius+.229*force);
       p.Z+=pulse*(.78+.73*force)+.46-.68*Ramp(.63,.92,radius);
       const int idx=pool.Add(p,FVector::UpVector,FColor(UnitByte(pulse),UnitByte(pulse*.84),213,UnitByte(Ramp(1.,.36,radius))),x*l,y*a.lake);
       if(i&&j)pool.Quad(idx-nx-2,idx-nx-1,idx-1,idx);
    }
}
inline void Load(FPoolMesh& jet,FPoolMesh& foam,FPoolMesh& mist,FPoolMesh& pool,FPoolMesh& glass){
   Cuts.Reset();
   TArray<uint8> src;
   if(!FFileHelper::LoadFileToArray(src,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/SpursFalls.bin")))||src.Num()<8){
      UE_LOG(LogTemp,Error,TEXT("LUOYU missing tributaries"));return;
   }
   const uint32* h=reinterpret_cast<const uint32*>(src.GetData());
   if(h[0]!=0x33425846||h[1]>64||src.Num()!=8+64*int(h[1])){
      UE_LOG(LogTemp,Error,TEXT("LUOYU invalid terrace records"));return;
   }
   const float* v=reinterpret_cast<const float*>(src.GetData()+8);
   FRandomStream rng(18861555);
   for(uint32 i=0;i<h[1];++i,v+=16){
      FDrop d{{v[0],v[1],v[2]},{v[3],v[4],v[5]},{v[6],v[7],0.},{v[8],v[9],0.},v[10],v[11],v[12],v[15]>.5};
      if(d.Height()<=2.||d.width<3.)continue;
      Plunge(d,rng,jet,foam,mist,pool,glass);
      Cuts.Add(d);
   }
   UE_LOG(LogTemp,Display,TEXT("LUOYU_SPURS chutes=%d"),Cuts.Num());
}
}
