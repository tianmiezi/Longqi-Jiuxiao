// Reach coordinates in metres. All sills, pools, the cooked tile and flight
// queries share this section. Only tile (9,6) intersects the incision.
namespace Reach {
struct FStep { double lip,top,toe,run; };
constexpr FStep Sills[]={{6270,517.875,477.875,34},{6500,477,257,124},
                         {6662,256.7,216.7,38},{6734,216.4,181.4,34},{6804,181,155,30}};
struct FArm { int tier; double y,r; };
// Centre and half-width from the thalweg. The right-hand fan strikes a bench.
constexpr FArm Arms[]={{0,-42,14},{0,-4,16},{0,31,10},
 {1,-72,51},{1,1,29},{1,73,54},
 {2,-106,5},{2,-62,32},{2,-14,6},{2,9,10},{2,64,27},
 {3,-87,10},{3,-48,19},{3,-14,6},{3,42,27},{3,104,4},
 {4,-71,28},{4,-26,9},{4,29,20},{4,66,7}};
inline double Offset(double y){
 return 9.*FMath::Sin(.049*y+.3)+5.4*FMath::Cos(.088*y)+.033*y;
}
inline double Shift(double x,double y){
 const double delta=Offset(y)*Ramp(6100,6230,x)*Ramp(7000,6875,x);
 if(x<6500.||x>7000.)return delta;
 // Oblique joint planes produce a staggered toe. The main lip stays fixed.
 const double kick=12.*FMath::Sin(.038*y-1.)+.254*y+7.*FMath::Sin(.102*y+1.3);
 return delta+FMath::Clamp(kick,-33.,32.)*Ramp(6500,6700,x)*Ramp(7000,6830,x);
}
inline double Local(double x,double y){
 return x-Shift(x,y-1176.);
}
inline double LipX(double u,double y){
 double x=u;
 for(int i=0;i<6;i++)x=u+Shift(x,y);
 return x;
}
inline double PoolTilt(int i,double y){
 if(i==3)return 6.8-16.5*Ramp(-39,32,y);
 if(i==4)return 13.1*Ramp(-41,41,y)-6.8;
 return 0.;
}
inline bool Inside(double x,double y){
 return x>=6100.&&x<=7000.&&FMath::Abs(y-1176.)<201.;
}
inline double Stream(int i,double u,double y){
 if(i==0)return 518.75-(u-6100.)*.875/170.;
 const auto& a=Sills[i-1];
 if(i==5)return 155.-(1.125/196.)*(u-6804.);
 const auto& b=Sills[i];
 return FMath::Lerp(a.toe,b.top,(u-a.lip)/(b.lip-a.lip))+PoolTilt(i,y);
}
inline int Tier(double u){
 for(int i=0;i<5;i++)if(u<Sills[i].lip)return i;
 return 5;
}
inline double Surface(double x,double y){
 const double u=Local(x,y);
 const double h=Stream(Tier(u),u,y-1176.);
 if(x<6134.||x>6966.){
    const double seam=x<6134.?6100.:7000.;
    const double bank=Z(Pools,seam,y);
    if(FMath::Abs(bank-h)<2.)return FMath::Lerp(bank,h,double(Ramp(0,34,FMath::Abs(x-seam))));
 }
 return h;
}
inline double Notch(int i,double y){
 double gap=160.;
 for(auto& a:Arms)if(a.tier==i)gap=FMath::Min(gap,FMath::Abs(y-a.y)-a.r);
 return gap;
}
// Fern terrace above the floodplain. The corridor is part of the terrain,
// not an invisible rail. There is no correction to the player's heading.
inline double Terrace(double x){return 1454.+.085*(x-7000.)+9.*FMath::Sin((x-6760.)*.012);}
inline float Cut(float x,float y,float native){
 if(x<6080||x>7450||y<820||y>1820)return native;
 float bed=native;
 const double d=y-1176.,u=Local(x,y);
 const double blend=Ramp(6100,6200,x)*Ramp(7000,6880,x)*Ramp(304,149,FMath::Abs(d));
 if(blend>0.){
    const int id=Tier(u);
    const double tip=id>0?u-Sills[id-1].lip:200.;
    const double left=id<5?Sills[id].lip-u:300.;
    const double mid=(id==5?29.*Ramp(6830,6980,u):0.)+6.*FMath::Sin(.037*u);
    const double cross=FMath::Abs(d-mid+7.*T(x,y,44.));
    const double width=id==0?77.-18.*Ramp(6150,6260,u):id==1?93.+26.*FMath::Sin(.014*tip):id==5?116.:128.;
    const double wall=Ramp(.67*width,1.44*width,cross);
    double depth=id==0?23.:id==1?32.:id==5?50.:id==2?29.:16.;
    depth*=.97+.21*T(x,y,37.)-.34*Ramp(52,13,left);
    double z=Stream(id,u,d)-depth+(depth+31.)*wall;
    z+=wall*(9.*T(y,x,13.)+12.*T(x,y,49.)+8.*T(x,y,24.));
    if(id<5){
       const auto& sill=Sills[id];
       const double shelf=Ramp(38,10,left);
       const double dry=Ramp(-.7,6.,Notch(id,d)+2.5*T(x,y,7.));
       z=FMath::Lerp(z,FMath::Max(z,sill.top+PoolTilt(id,d)-7.+dry*(12.+4.*T(x,y,13.))),shelf);
       // Recede before the actual lip, leaving space for the overhang mesh.
       const double drop=id==1?32.:14.;
       z=FMath::Lerp(z,sill.toe+PoolTilt(id+1,d)-10.,Ramp(drop,1.,left)*Ramp(182,130,cross));
    }
    // A continuous rib along both banks carries the drop into the old hillside.
    const double rim=Ramp(110.,179.,cross+8.*T(x,y,33.));
    double ledge=Stream(id,u,d)+27.;
    if(id>0)ledge+=(Sills[id-1].top-Sills[id-1].toe)*Ramp(128,-50,tip);
    if(id<5)ledge-=(Sills[id].top-Sills[id].toe)*Ramp(75,-110,left);
    z=FMath::Lerp(z,ledge+21.*T(x,y,64.)+13.*T(x,y,22.),rim);
    bed=FMath::Lerp(double(native),z,blend);
 }
 if(x>6720.&&y>1290.){
    const double t=y-Terrace(x);
    const double k=Ramp(6720,6860,x)*Ramp(7450,7290,x)*Ramp(153.,53.,FMath::Abs(t+9.*T(x,y,44.)));
    double z=190.-.015*(x-6950.)+.119*t+1.5*T(x,y,52.)+.64*T(x,y,13.);
    // Downstream the channel bends towards the forest.
    z-=28.*Ramp(7270,7440,x)*Ramp(8,-80,t);
    bed=FMath::Lerp(double(bed),z,k);
 }
 return bed;
}
}
