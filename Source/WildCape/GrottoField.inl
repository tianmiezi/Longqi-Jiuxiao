// A second navigable level under the lip of the hanging lake. Coordinates
// are metres, with X downstream. The lake bed above remains authoritative
// for the surface swimmer. All queries below refer to the same cross sections.
namespace Grotto {
inline double Centre(double x){return 1141.+4.4*FMath::Sin((x-6488.)*.038);}
inline double Width(double x){
 return (41.+5.*FMath::Cos(.064*x)+9.*Ramp(6502,6558,x))*Ramp(6382,6420,x);
}
inline double Rim(double y){
 return 6556.+5.2*FMath::Cos(.14*(y-1140.))+3.*FMath::Sin(.43*y)+3.7*FMath::Sin(.18*y);
}
inline bool Domain(double x,double y){
 return x>=6380.&&x<6590.&&y>1069.&&y<1210.;
}
inline bool Level(const FVector& p){
 return Domain(p.X,p.Y)&&p.Z<394.&&p.Z>283.;
}
inline double Bottom(double x,double y){
 const double c=FMath::Abs(y-Centre(x));
 const double bank=Ramp(7.,33.,c+4.*FMath::Sin(.079*x)+4.*T(x,y,14.));
 const double lake=Ramp(6433.,6511.,x);
 return 308.5-3.4*lake+bank*(6.9+3.7*T(x,y,17.))+1.4*T(x,y,9.)+.36*T(y,x,2.6);
}
inline double Crown(double x,double y){
 double q=(y-Centre(x))/FMath::Max(12.,Width(x));
 const double arch=FMath::Sqrt(FMath::Max(0.,1.-q*q));
 return 321.+(32.+5.6*FMath::Cos(x*.097)+3.5*T(x,y,18.))*arch
      -3.4*FMath::Abs(T(x,y,8.))+1.8*T(x,y,3.7);
}
inline double Platform(double x,double y){
 double a=Ramp(Rim(y),Rim(y)+14.,x);
 // Reserve the talus envelope at the edges, including the upper facets
 // of overhanging wet stones. The centreline remains over the clear pool.
 const double q=FMath::Abs(y-Centre(x))/FMath::Max(14.,Width(x));
 const double shelf=2.6*Ramp(.32,.59,q)+4.1*Ramp(.55,.82,q);
 return FMath::Lerp(FMath::Max(309.6,Bottom(x,y)+shelf),257.,a);
}
inline bool Tunnel(const FVector& p){
 return Level(p)&&p.X>=6393.&&p.X<=Rim(p.Y)+14.&&FMath::Abs(p.Y-Centre(p.X))<Width(p.X)+6.;
}
inline bool Under(const FVector& p){
 return Tunnel(p)&&p.X<=Rim(p.Y)+5.;
}
inline FVector Constrain(FVector p,double pad){
 if(!Under(p))return p;
 p.X=FMath::Max(6400.+pad,p.X);
 double span=FMath::Max(4.,Width(p.X)-pad-2.);
 const double centre=Centre(p.X);
 p.Y=FMath::Clamp(p.Y,centre-span,centre+span);
 const double lo=Platform(p.X,p.Y)+pad;
 p.Z=FMath::Clamp(p.Z,lo,FMath::Max(lo+1.,Crown(p.X,p.Y)-pad-2.));
 return p;
}
}
