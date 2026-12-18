// Extend fractured stone onto the banks beside the cut. Both roots and
// surface geometry sample this small-scale relief in world metres.
double GorgeRelief(double x,double y,double bed){
 const double span=FMath::Abs(y-1176.);
 if(LQ::Spill::In(x,y)&&span>178.)return -24.;
 const double offset=x-6595.-.13*(span-124.);
 const double edge=Ramp(118.,153.,span)*Ramp(178.,161.,span)
    *Ramp(228.,82.,FMath::Abs(offset)+19.*T(y,x,40.));
 if(edge<=.001)return -24.;
 const double shear=y+9.*T(y,bed,41.)+.08*bed;
 const double fold=bed+shear*.23+12.*T(x,bed,59.);
 const double rib=FMath::Abs(T(shear,bed*.27,24.));
 const double vein=T(shear*.22,fold,13.);
 const double block=FMath::Clamp(vein*4.1,-1.,1.);
 const double face=T(shear+.19*bed,x*.6,62.);
 const double joint=T(y,bed*.52,10.);
 return -19.+edge*(38.+face*37.-rib*30.+block*6.+joint*8.+3.7*T(shear,bed,5.7));
}

void GorgeBanks(FPoolMesh& wall){
 constexpr int nx=178,ny=384;
 for(double side:{-1.,1.}){
    const int base=wall.Vert.Num();
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
       double span=114.+1.5*(side>0?j:ny-j);
       double x=6354.+(i*2.75)+.13*(span-124.);
       const double y=1176.+span*side;
       const double bed=Height(x,y);
       const double z=bed+GorgeRelief(x,y,bed);
       int k=wall.Add({x,y,z},FVector::UpVector,FColor::White,y*.1,z*.1);
       if(i&&j)wall.Quad(k-nx-2,k-nx-1,k-1,k);
    }
    for(int j=1;j<ny;j++)for(int i=1;i<nx;i++){
       int k=base+j*(nx+1)+i;
       const FVector a=wall.Vert[k+1]-wall.Vert[k-1],b=wall.Vert[k+nx+1]-wall.Vert[k-nx-1];
       wall.N[k]=(a^b).GetSafeNormal(1.e-8,FVector::UpVector);
       wall.Tan[k]=FProcMeshTangent(a.GetSafeNormal(),false);
    }
 }
}

// A rock with a plane of weakness, sloping facets and a recessed upper
// fracture. Rings use a shared joint pattern, not independent radial spikes.
void Tor(FPoolMesh& m,FVector p,double w,double d,double h,double angle,int seed){
 const int n=w>6.?14:8;
 const double ca=FMath::Cos(angle),sa=FMath::Sin(angle);
 const int base=m.Vert.Num();
 const double cliff=FMath::Sin(seed*2.4);
 const double us[]={-.17,.33,.72,.93,1.};
 for(int j=0;j<5;j++)for(int i=0;i<n;i++){
    double a=UE_DOUBLE_PI*2*i/n+.09*FMath::Sin(i*51.+seed);
    double x=FMath::Cos(a),y=FMath::Sin(a);
    const double inverse=1./FMath::Max(.01,FMath::Max(FMath::Abs(x),FMath::Abs(y)));
    x*=.19+.81*inverse;y*=.19+.81*inverse;
    const double r=1.+.16*FMath::Cos(seed+4.*a)+.09*FMath::Sin(i*31.+seed)+.04*FMath::Cos(seed*7.+j*4.+i);
    const double u=us[j],size=j==4?.12:j==3?.71:j==2?.92:j==0?1.21:1.;
    const double X=w*(x*size*r+.24*cliff*u),Y=d*(y*size*r-.13*u);
    const double z=h*(u+size*(.094*x*cliff+.066*y+.051*FMath::Cos(a*2.+seed)));
    const FVector v(X*ca-Y*sa,X*sa+Y*ca,z);
    const int k=m.Add(p+v,FVector::UpVector,FColor::White,w*a,h*u);
    if(j){
       int b=base+n*j+(i+1)%n;
       m.Quad(k-n,b-n,k,b);
    }
 }
 auto hub=m.Add(p+FVector(.24*w*cliff*ca+.13*d*sa,.24*w*cliff*sa-.13*d*ca,h),FVector::UpVector,FColor::White,0.,0.);
 for(int i=0;i<n;i++)m.Faces.Append({base+4*n+i,hub,base+4*n+(i+1)%n});
}

#include "Grotto.inl"
void Spillways(FPoolMesh& flow,FPoolMesh& drops,FPoolMesh& basin,FPoolMesh& wall,FPoolMesh& stream,const int (&seams)[2][13]){
 using namespace LQ::Reach;
 FRandomStream rng(319796);
 for(int part=0;part<=5;part++){
    const double lo=part?Sills[part-1].lip-3.:6100.;
    const double hi=part<5?Sills[part].lip:7000.;
    const int nx=FMath::CeilToInt((hi-lo)/2.7);
    for(int j=0;j<=120;j++)for(int i=0;i<=nx;i++){
       const double y=2.5*j-151.,u=FMath::Lerp(lo,hi,double(i)/nx),x=LipX(u,y);
       const double z=x<6134.||x>6966.?Surface(x,y+1176.):Stream(part,u,y),depth=z-Height(x,y+1176.);
       const double toe=part&&part!=2?Ramp(70,0,FMath::Abs(u-lo-Sills[part-1].run)):0.;
       int k=stream.Add({x,1176.+y,z+.16},FVector::UpVector,
          FColor(0,255*S(depth/42.),132*toe,255),x*.01,(y+1176.)*.01);
       if(i&&j){
          // Fan ten close river knots to each original atlas interval. The
          // boundary has exactly one position and one displacement sample.
          int a=k-nx-2,b=k-nx-1,c=k-1,d=k;
          if((part==0&&i==1)||(part==5&&i==nx)){
             const auto& bank=seams[part==5?1:0];
             const int s0=bank[(j+4)/10],s1=bank[(j+5)/10];
             if(s0>=0&&s1>=0){
                if(!part){a=s0;c=s1;}else{b=s0;d=s1;}
             }
          }
          if(a!=c)stream.Faces.Append({a,c,d});
          if(b!=d)stream.Faces.Append({a,d,b});
       }
    }
 }
 for(int id=0;id<5;id++){
    const auto& cliff=Sills[id];
    const bool main=id==1;
    const int rows=main?124:29,n=228,base=wall.Vert.Num();
    for(int j=0;j<=rows+12;j++)for(int i=0;i<=n;i++){
       const double f=FMath::Min(1.,double(j)/rows);
       const double shelf=FMath::Max(0.,(j-rows)/12.);
       double y=1.52*(i-n/2)+rng.FRandRange(-.23,.23);
       const double over=Ramp(-.5,5.3,Notch(id,y)+2.*T(y,id*31,5.));
       const double shoulder=Ramp(97,158,FMath::Abs(y));
       double z=FMath::Lerp(cliff.toe+PoolTilt(id+1,y)-24.,cliff.top+PoolTilt(id,y)-1.75+over*((main?16.:7.)+5.*T(y,673.,12.))+shoulder*11.,f);
       const double strata=z-.21*y+5.*T(y,z*.59,36.);
       const double g=T(y+z*.088,z*.41,29.),l=T(y*.28,strata,8.);
       const double fractured=FMath::Clamp(l*4.,-1.,1.);
       const double key=FMath::Abs(T(y-.11*z,z*.13,13.));
       const double rib=17.*g-14.*key+4.1*fractured+4.*T(y,z,5.);
       const double toe=1.-Ramp(0.,.29,f);
       const double cave=Ramp(.02,.28,f)*Ramp(.96,.69,f)*Ramp(136,86,FMath::Abs(y));
       double dx=(toe*9.+rib*(1.-.87*f*f))*(main?1.:.47)-cave*(main?18.:3.);
       dx+=over*FMath::Square(f)*(main?6.:2.)+shoulder*11.-2.;
       double x=LipX(cliff.lip,y)+dx-shelf*(main?48.:24.);
       z+=.68*fractured+.43*T(y,z,4.)-shelf*(18.+over*9.);
       const int k=wall.Add({x,y+1176.,z},FVector::ForwardVector,FColor::White,y*.1,z*.1);
       if(i&&j&&!(main&&y> -108.&&y<40.&&z>274.&&z<394.))wall.Quad(k-n-2,k-n-1,k-1,k);
    }
    for(int j=1;j<rows+12;j++)for(int i=1;i<n;i++){
       int k=base+j*(n+1)+i;
       FVector h=wall.Vert[k+1]-wall.Vert[k-1],up=wall.Vert[k+n+1]-wall.Vert[k-n-1];
       wall.N[k]=(h^up).GetSafeNormal(1.e-7,FVector::ForwardVector);
       wall.Tan[k]=FProcMeshTangent(h.GetSafeNormal(),false);
    }
 }
 GorgeBanks(wall);
 // The sculpted main cataract owns both shelves and the split below each one.
 for(int side:{-1,1})for(int k=0;k<65;k++){
    double x=rng.FRandRange(6210,6870),y=1176.+side*rng.FRandRange(122.,190.);
    double z=Height(x,y),b=GorgeRelief(x,y,z);
    double w=rng.FRandRange(5.,23.),h=w*rng.FRandRange(1.26,3.8);
    if(x>6760&&side==1&&y>1345)continue;
    Tor(wall,{x,y,z+FMath::Max(0.,b)-.67*h},w*1.32,w*.74,h,.3*side,rng.RandRange(0,599));
 }
 auto foam=[&](FVector p,double w,double run,bool impact){
    int nx=FMath::Max(10,FMath::RoundToInt(run*.61)),ny=FMath::Max(9,int(w*1.04));
    for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
       double u=i/double(nx),v=2.*j/ny-1.;
       double dx=run*(u-(impact?.24:.76)),dy=v*w;
       double x=p.X+dx,y=p.Y+dy;
       double edge=Ramp(0,.22,u)*Ramp(1.,.35,u)*Ramp(1.,.32,FMath::Abs(v));
       double z=p.Z+.46+.12*T(x,y,3.)-1.26*(1.-Ramp(0.,.24,edge));
       double level=Surface(x,y);
       if(FMath::Abs(level-p.Z)<4.)z+=level-p.Z;
       if(FMath::Abs(level-p.Z)>4.){edge=0.;z=p.Z-1.;}
       int k=basin.Add({x,y,z},FVector::UpVector,FColor(255*edge,impact?255:0,0,255),dx,dy);
       if(i&&j)basin.Quad(k-nx-2,k-nx-1,k-1,k);
    }
 };
 auto parcel=[&](FVector p,int kind,double speed){
    int key=FMath::Clamp(FMath::RoundToInt(speed)-8,0,15);
    FColor seed(rng.RandRange(0,255),key*16+rng.RandRange(0,15),kind,255);
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
       int k=drops.Add(p+FVector(0.,2*i-1.,2*j-1.),FVector::ForwardVector,seed,i,j);
       if(i&&j)drops.Quad(k-3,k-2,k-1,k);
    }
 };

 auto arm=[&](double lip,double centre,double r,double top,double bottom,double run,int section){
    const double fall=top-bottom,life=(FMath::Sqrt(1.+19.62*fall)-1.)/9.81;
    const double speed=run/(life*.927);
    const int slices=FMath::CeilToInt(life*16.),w=int(r*2.7)+9;
    const double knee=LipX(lip,centre)-lip;
    for(int j=-12;j<=slices+1;j++)for(int i=0;i<=w;i++){
       double q=2.*i/w-1.,t=j*life/slices;
       const double u=FMath::Max(0.,t),f=u/life;
       double y=centre+q*r;
       double dx=LipX(lip,y)-lip;
       const double heavy=1.-Ramp(.54,1.,FMath::Abs(q));
       const double adjust=PoolTilt(section,y)-PoolTilt(section,centre);
       double v=speed+.74*FMath::Sin(.071*(y+1176.))+.46*T(y,387.,7.);
       double rough=T(y+3.,u*13.,5.8);
       double x=lip+dx+u*v*(1.-.073*f);
       y+=u*(.89*FMath::Cos(.089*(y+1176.))+.96*f)+q*(1.+.12*r)*f;
       double z=top+adjust+.12-4.905*u*u-u+.28*T(y,129.,3.1);
       if(t<0.){
          x+=t*speed;
          z+=.21*t-.49*Ramp(-.3,-.72,t);
          y+=.13*q*r*t;
       }
       x+=f*(2.3*rough+2.8*T(y,u*23.,21.));
       z+=rough*(.18+1.74*f);
       FVector normal=FVector(u*9.81,1.5*rough,v).GetSafeNormal();

       int k=flow.Add({x,1176.+y,z},normal,FColor(255*heavy,217*(1.-heavy),int(255.*life/8.),255),y,t);
       if(i&&j>-12)flow.Quad(k-w-2,k-1,k-w-1,k);
    }
    const double start=lip+knee;
    const FVector toe(start+run,1176.+centre+life,bottom);
    const int pieces=int((fall>170?117.:fall>70.?81.:21.)*r);
    for(int n=0;n<pieces;n++){
       double y=centre+r*rng.FRandRange(-1.09,1.09);
       int code=FMath::RoundToInt(8.*life)+(n%3?64:0);
       parcel({lip+(LipX(lip,y)-lip)+rng.FRandRange(-1.,1.),1176.+y,top-.23},code,speed);
    }
    for(int n=0;n<int(r*(fall>75.?33.:section==4?26.:16.));n++){
       double dy=rng.FRandRange(-r,r),dx=rng.FRandRange(-6.,6.)+(LipX(lip,centre+dy)-lip-knee);
       parcel(toe+FVector(dx,dy,.62),n%(fall>68?15:section==4?19:41)?159:249,speed);
    }
    foam({start-9.,1176.+centre,top},r+5.,fall>75.?56.:31.,false);
    foam(toe,r+14.,section==4?106.:fall>170?54.:40.,true);
 };
 for(auto& a:Arms){
    if(a.tier==1)continue; // Main lip, rebound and receiving pool share the new paths.
    const auto& step=Sills[a.tier];
    arm(step.lip,a.y,a.r,step.top+PoolTilt(a.tier,a.y),step.toe+PoolTilt(a.tier+1,a.y),step.run*(a.tier<2?1.:.88+.19*FMath::Cos(.17*a.y)),a.tier);
 }
 // The headwater riffle and the old fluvial fan have different grain sizes.
 for(int k=0;k<700;k++){
    bool upper=k<112;
    double x=upper?rng.FRandRange(6108,6251):rng.FRandRange(6849,7320);
    const double centre=upper?1176.:1197.+.206*(x-6880.);
    double y=centre+(k%2?-1.:1.)*(upper?rng.FRandRange(25,84):rng.FRandRange(62,139));
    double water=LQ::Water(x,y),z=Height(x,y);
    if(water<=0.||z<water-22.||z>water+27.)continue;
    const double size=.38+FMath::Pow(rng.FRand(),3.f)*(upper?8.2:6.4);
    if(z<water-size*.92&&size<3.5)continue;
    double top=z<water?FMath::Min(water+size*.46,z+size*2.7):z+size*.54;
    Tor(wall,{x,y,z-.79*size},size*1.29,size*.78,top-z+.79*size,.13+T(x,y,51.)*.38,k);
    if(top>water&&z<water&&size>2.8)foam({x+size,y,water},size*1.31,size*3.9,true);
 }
}
