// Meteoric rain basin. Sections follow ground contact until a convex
// break releases the stream into a ballistic arc, then wet the wall again.
// The short reach of the northern melt stream shares the cascade material.
namespace RainBasin {
struct FReach{FVector2D a,axis;double length,extent;};
inline TArray<FReach> Boundary;
inline bool Outflow(double x,double y){
 if(x< -12640.||x> -8090.||y<8260.||y>12420.)return false;
 for(const auto& q:Boundary){
    const auto delta=FVector2D(x,y)-q.a;
    if(FMath::Abs(delta.X*q.axis.Y-delta.Y*q.axis.X)>q.extent)continue;
    const double along=FVector2D::DotProduct(delta,q.axis);
    if(along> -103.&&along<q.length+23.)return true;
 }
 return false;
}
inline uint8 UnitByte(double x){return uint8(FMath::RoundToInt(FMath::Clamp(x,0.,1.)*255.));}
inline void Plume(FPoolMesh& mist,FRandomStream& dice,FVector p,double width,double height,double opacity){
   for(int n=0;n<2;n++){
      const double turn=dice.FRandRange(-1.35,1.35)+n*1.62;
      const FVector right(FMath::Sin(turn),FMath::Cos(turn),0.);
      const uint8 seed=UnitByte(dice.FRand());
      for(int j=0;j<2;++j)for(int i=0;i<2;++i){
         const int k=mist.Add(p+right*((2.*i-1.)*width)+FVector(0.,0.,(2.*j-1.)*height),
            FVector(right.Y,-right.X,0.),FColor(UnitByte(opacity),seed,0,255),i,j);
         if(i&&j)mist.Quad(k-3,k-2,k-1,k);
      }
   }
}
struct Section {
 FVector p;
 double belt,time,air,pressure,foam;
};
inline void Pour(FPoolMesh& river,FPoolMesh& lace,const TArray<Section>& positions,FVector across,double seed,int div,double laciness){
   const int rows=positions.Num();
   if(rows<2)return;
   const FVector transverse(across);
   for(int j=0;j<rows;j++){
      const auto& r=positions[j];
      const double delta=j/double(rows-1);
      const FVector down=(positions[FMath::Min(rows-1,j+1)].p-positions[FMath::Max(j-1,0)].p).GetSafeNormal(1.e-6,FVector(0.,0.,-1.));
      const FVector norm=(down^transverse).GetSafeNormal(1.e-6,FVector::UpVector);
      const double ends=Ramp(0.,.035,delta)*Ramp(1.,.91,delta);
      for(int i=0;i<=div;i++){
         const double q=2.*i/div-1.;
         const double grain=T(q*12.+seed*180.,r.time*13.,5.)*.54+T(seed*732.+q*37.,r.time*14.,8.)*.76;
         const double edge=(.03*grain+.074*FMath::Sin(seed*242.+q*2.54+r.time*.74));
         const double at=r.belt*q;
         const double swell=FMath::Min(1.64,r.belt*.127)*(.5+.57*r.pressure+grain);
         const FVector p=r.p+transverse*(at+r.belt*edge)+norm*swell;
         const double m=FMath::Clamp((.09+r.air*.34+r.foam*.49+r.pressure*.31),.0,1.);
         const auto col=FColor(UnitByte(FMath::Min(1.,r.belt/34.)),UnitByte(seed),UnitByte(m),UnitByte(ends));
         int k=river.Add(p,norm,col,q,r.time);
         if(i&&j)river.Quad(k-div-2,k-1,k-div-1,k);
      }
      if(laciness>.0)for(int i=0;i<=3;i++){
         const double q=2.*i/3.-1.;
         const double edge=(.132*T(seed*151.,r.time*3.9,4.2)+.061*FMath::Sin(r.time*2.9+seed*16.));
         const FVector p=r.p+transverse*r.belt*(q*(1.38+.18*r.air)+edge)+norm*(.74+.18*r.belt);
         const auto col=FColor(UnitByte(FMath::Min(1.,r.belt/34.)),UnitByte(seed+.197),UnitByte(.56*r.air+.61*r.foam+.19*r.pressure),UnitByte(ends*laciness));
         const int k=lace.Add(p,norm,col,q,r.time);
         if(i&&j)lace.Quad(k-5,k-1,k-4,k);
      }
   }
}
inline void Falls(FPoolMesh& river,FPoolMesh& lace,FPoolMesh& mist,FPoolMesh& drops){
 TArray<uint8> survey;
 if(!FFileHelper::LoadFileToArray(survey,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/RainSills.bin")))||
       (survey.Num()%(7*sizeof(float)))!=0)return;
 FRandomStream roll(512052);
 auto pick=[&](double a,double b){return double(roll.FRandRange(a,b));};
 const FVector up=FVector::UpVector;
 const int mouths=survey.Num()/(7*sizeof(float));
 int spills=0,impacts=0,freeFlow=0;
 Boundary.Reset();
 for(int i=0;i<mouths;++i){
    const float* src=reinterpret_cast<const float*>(survey.GetData())+7*i;
    const FVector lip(src[0],src[1],0.),toe(src[3],src[4],0.);
    const double width=src[6],pool=src[5];
    const FVector delta=toe-lip,along=delta.GetSafeNormal(),side=up^along;
    const double distance=delta.Size();
    Boundary.Add({FVector2D(lip),FVector2D(along),distance,1.44*width+31.});
    const int streams=width>33?14:width>18?9:6;
    for(int k=0;k<streams;k++){
       const double seed=pick(.0,.994);
       const double half=width*(k==0?pick(.51,1.03):pick(.044,.243));
       const double drift=k==0?0.:pick(-1.,1.)*(width+14.);
       const double strand=k==0?0.:pick(-1.,1.)*(width*.93+6.);
       const double upper=pick(-104.,-13.);
       const double range=distance-upper+pick(4.,45.);
       const int n=FMath::Clamp(int(range*.359),84,289);
       const double step=range/n;
       const double dx=pick(8.,17.);
       TArray<Section> nodes;
       nodes.Reserve(n+1);
       double oldz=0.,time=0.,speed=dx,vz=0.,toss=0.,prevFloor=0.;
       bool loose=false,sank=false;
       for(int j=0;j<=n;j++){
          const double t=j/double(n);
          const double alpha=Ramp(.19,.78,t);
          const double a=upper+step*j;
          double dc=strand*(1.-.58*alpha)+drift*alpha+(.133*half+1.36)*T(seed*1991.,a,45.)+FMath::Sin(.0181*a+1.7*i)*(3.21+.128*width)+FMath::Sin(4.61*t+1.01*i)*(.43*width);
          FVector p=lip+along*a+side*dc;
          const double floor=Height(p.X,p.Y);
          const double flanks=.32*half;
          const double bank1=Height(p.X-flanks*side.X,p.Y-flanks*side.Y);
          const double bank2=Height(p.X+flanks*side.X,p.Y+flanks*side.Y);
          const double contact=FMath::Max(.0,FMath::Max(bank1,bank2)-floor);
          const double bed=FMath::Max(pool-.59,floor+.31+FMath::Min(1.69,.19*contact));
          if(j==0){oldz=bed-2.43;prevFloor=bed;}
          const double dt=step/FMath::Max(6.4,speed);
          const double slope=(prevFloor-bed)/step;
          const double zFree=oldz+vz*dt-4.905*dt*dt;
          const double air=Ramp(1.8,19.,zFree-bed);
          toss*=FMath::Exp(-dt*1.19);
          const bool landed=loose&&zFree<=bed;
          if(landed)toss=FMath::Clamp(.38+.013*FMath::Abs(vz),.1,1.);
          p.Z=j?FMath::Max(zFree,bed):oldz;
          if(zFree>bed){
             vz-=9.81*dt;
             speed=FMath::Max(dx*.61,speed*FMath::Exp(-.045*dt));
             if(air>.29){loose=true;++freeFlow;}
          }else{
             vz=FMath::Clamp(-slope*speed,-54.,1.66);
             speed=FMath::Clamp(.606*speed+.394*(dx*.62+FMath::Max(.0,slope)*7.65),5.1,21.1);
             loose=false;
          }
          if(landed&&(k==0||half>3.4)){
             const double rad=pick(.81,1.74)*(10.+half*.86);
             Plume(mist,roll,p+up*(.39*rad),rad*1.48,rad*1.3,pick(.36,.924));++impacts;
          }
          if(j)time+=FMath::Min(.66,(p-nodes.Last().p).Size()/FMath::Clamp(FMath::Sqrt(speed*speed+vz*vz),6.,58.));
          const double branch=(.67+.23*FMath::Sin(seed*6.3+t*7.4)+.16*T(322.*seed,a,47.));
          const double shape=branch*(1.+.87*toss+.23*air+.38*t+.24*FMath::Sin(i+13.4*t));
          nodes.Add({p,FMath::Max(.33,half*shape),time,air,Ramp(.06,1.38,slope),toss});
          oldz=p.Z;prevFloor=bed;
          if(!sank&&p.Z<=pool+.2&&t>.23){
             if(k==0||k%3==0){
                Plume(mist,roll,p+up*(8.+.21*half),half*2.5+26.,19.+half*1.13,pick(.43,.946));
                Plume(mist,roll,p+up*(19.+.37*half),half*2.1+38.,32.+half*1.16,pick(.18,.57));
             }
             sank=true;
          }
          if(sank&&p.Z>pool+2.96)break;
       }
       for(int pass=0;pass<3;++pass){
          for(int j=1;j<nodes.Num()-1;j++){
             auto& row=nodes[j];
             row.belt=.6*row.belt+.2*(nodes[j+1].belt+nodes[j-1].belt);
             row.p=.5*row.p+.25*(nodes[j+1].p+nodes[j-1].p);
          }
       }
       // Dissolve spillways that run below a shelf instead of projecting
       // a thin triangular lip back out along an ascending side of rock.
       for(int j=1;j<nodes.Num();++j)nodes[j].p.Z=FMath::Min(nodes[j].p.Z,nodes[j-1].p.Z);
       Pour(river,lace,nodes,side,seed,k==0?12:5,k==0?.94:k<5?.76:.51);
       ++spills;
    }
    for(int puff=0;puff<11;puff++){
        const double s=pick(.16,1.);
        FVector p=lip+delta*s+side*pick(-26.,26.);
        p.Z=FMath::Max(pool+6.,double(Height(p.X,p.Y)))+pick(3.,64.);
        Plume(mist,roll,p,pick(27.,119.),pick(22.,104.),pick(.107,.44));
    }
 }
 // Seed a camera-local volume. The shader recycles the same drops in world
 // space with the wind. A spread-out rest pose provides accurate culling bounds.
 for(int n=0;n<4100;n++){
    const double rx=roll.FRand(),ry=roll.FRand(),rz=roll.FRand(),lane=roll.FRand();
    const FVector p=FVector(-10240.,10390.,1230.)+FVector((rx-.5)*4420.,(ry-.5)*3470.,(rz-.5)*1230.);
    const auto tag=FColor(UnitByte(rx),UnitByte(ry),UnitByte(rz),UnitByte(lane));
    for(int j=0;j<4;j++){
       int a=drops.Add(p+FVector((j&1)*.041,.0,(j>>1)*1.91),FVector(0.,-1.,0.),tag,double(j&1),double(j>>1));
       if(j==3)drops.Quad(a-3,a-2,a-1,a);
    }
 }
 UE_LOG(LogTemp,Display,TEXT("RAIN_VALLEY watersheds=%d ribbons=%d ballistic=%d contacts=%d"),mouths,spills,freeFlow,impacts);
}

inline void Rapid(FPoolMesh& river,FPoolMesh& lace,FPoolMesh& mist){
 using namespace LQ::SnowRuns;
 FRandomStream random(35476);
 auto choice=[&](double a,double b){return double(random.FRandRange(a,b));};
 int32 foamy=0,spray=0;
 for(int index=0;index+10<=Jets.Num();index+=10){
    const float* p=Jets.GetData()+index;
    const double pressure=FMath::Clamp(double(p[8])-.219,.0,1.);
    const double slope=p[3];
    const double width=choice(1.31,5.87)*(.791+.471*pressure);
    const FVector across=FVector(-1.,slope,0.).GetSafeNormal();
    const FVector centre(p[0],p[1],p[2]);
    const double extent=choice(6.4,18.3)*(.61+.553*pressure);
    const double seed=choice(.0,1.);
    const double tilt=choice(-.233,.237);
    const double airflow=choice(.124,.73);
    TArray<Section,TInlineAllocator<23>> curve;
    double coord=choice(.0,4.1);
    // Buried ends meet actual moving surface, even on a sharp bend.
    for(int j=0;j<=16;j++){
       const double frac=j*.0625;
       const double a=(frac-.38)*extent*1.57;
       const double y=centre.Y+a;
       const double x=centre.X+(slope+tilt)*a+.47*FMath::Sin(6.*frac+7.*seed);
       const double level=Stage(x,y);
       if(level<1000.)break;
       double base=Ramp(.0,.29,frac)*Ramp(1.,.431,frac);
       const double rise=base*(.412+pressure*.913+.347*T(x,y,4.))-(1.-base)*.92;
       const FVector pos(x,y,level+rise-.63);
       if(j)coord+=(pos-curve.Last().p).Size()/(7.41+pressure*10.7);
       curve.Add({pos,width*(.081+.964*base),coord,base*airflow,pressure,.781*pressure*base});
    }
    if(curve.Num()<14)continue;
    TArray<Section> section;section.Append(curve.GetData(),curve.Num());
    Pour(river,lace,section,across,seed,8,pressure*.93);++foamy;
    if(pressure>.61&&random.FRand()<.52){
        Plume(mist,random,centre+FVector(1.13,2.,1.6),choice(3.61,10.73),choice(2.31,6.1),choice(.253,.714));++spray;
    }
 }
 UE_LOG(LogTemp,Display,TEXT("RAIN_SOURCE rollers=%d spray=%d"),foamy,spray);
}
inline void Upper(FPoolMesh& m){
 using namespace LQ::SnowRuns;
 if(Lines.IsEmpty())return;
 const int32 begin=m.Vert.Num();
 for(int j=0;j<Ht;j++)for(int i=0;i<Wd;i++){
    const float* v=Lines.GetData()+(j*Wd+i)*Stride;
    const int32 k=m.Add(FVector(v[0],v[1],v[2]),FVector(v[3],v[4],v[5]),
       FColor(UnitByte(v[6]),UnitByte(v[7]),UnitByte(v[8]),UnitByte(v[9])),
       1.+v[10]*.01,v[11]*.01);
    if(j&&i)m.Quad(k-Wd-1,k-Wd,k-1,k);
 }
 UE_LOG(LogTemp,Display,TEXT("ISLE_CASCADE nodes=%d"),m.Vert.Num()-begin);
}
}
