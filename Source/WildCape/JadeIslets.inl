// Oriented rock spines used both for the distant mesh and flight queries.
// Shared with Tools/OceanArc15.py. Units are metres.
struct FVolcanicArc { double X,Y,A,B,H,Co,Si,Seed; };
inline constexpr FVolcanicArc Islets[]={
 {3380.,-1320.,894.,356.,235.,0.9034697754,-0.4286517993,1.16},
 {4130.,-1730.,502.,313.,158.,0.8173499969,-0.5761414605,1.53},
 {3420.,1680.,528.,263.,182.,0.8342638683,0.5513653943,3.64},
 {3940.,1840.,620.,320.,254.,0.9191023972,0.3940187604,4.33},
 {4900.,2050.,399.,242.,105.,0.9875439451,0.1573434347,2.01},
 {6020.,1135.,752.,441.,224.,0.8902056193,-0.4555589482,0.62},
 {7800.,-2850.,1943.,695.,572.,0.6524374682,-0.7578425629,3.51},
 {9260.,-4205.,1146.,778.,368.,0.6129559390,-0.7901170906,4.17},
 {9650.,4520.,1946.,927.,635.,0.8823328586,0.4706258882,2.75},
 {8270.,3410.,733.,482.,360.,0.7583618760,0.6518337710,1.1},
 {9840.,690.,611.,248.,182.,0.9479695613,0.3183609756,2.68},
 {11950.,-771.,845.,391.,232.,0.9820042351,0.1888588950,3.05},
 {14520.,-2010.,1673.,858.,530.,0.9887710779,-0.1494381325,0.87},
 {2420.,7100.,986.,1250.,529.,0.9130889403,-0.4077604531,2.07},
 {3530.,8430.,1348.,516.,247.,0.8092041810,0.5875275257,2.24},
 {4570.,-6415.,1115.,2284.,740.,0.6494008865,0.7604462431,0.91},
 {1720.,-9810.,1082.,1241.,392.,0.7465066504,0.6653779535,5.77},
};
inline double ReefZ(const FVolcanicArc& a,double x,double y) {
 const double dx=x-a.X,dy=y-a.Y;
 const double u=(a.Co*dx+a.Si*dy)/a.A,v=(a.Co*dy-a.Si*dx)/a.B,p=a.Seed;
 if(FMath::Abs(u)>1.36||FMath::Abs(v)>1.47)return -120.;
 const double c=v-.186*FMath::Sin(3.61*u+p)-.063*FMath::Sin(9.52*u-p);
 const double l=u+.073*FMath::Sin(3.5*v+1.8*p);
 const double r=FMath::Sqrt(l*l+c*c);
 const double g=.57+.33*FMath::Cos(5.32*u+p)+.24*FMath::Cos(8.9*u-2.*v+.3*p)+.093*FMath::Cos(17.*u-7.*v+2.*p);
 const double q=.65+.486*g+.197*FMath::Cos(7.*c+3.*u+p)+.048*FMath::Sin(21.*u+3.*v+2.*p);
 return a.H*((1.-r*.805)*q-.193-.252*FMath::Abs(c+.112*FMath::Sin(6.*u+1.77*p))+.034*FMath::Sin(v*22.-u*13.+p)-.04*FMath::Cos(32.*u+11.*v-p));
}
inline double IslandFloor(double x,double y,double bed){
 if(x<1590.&&FMath::Abs(y)<2890.)return bed;
 for(const auto& a:Islets){
    const double reach=(a.A+a.B)*1.49;
    if(FMath::Abs(x-a.X)>reach||FMath::Abs(y-a.Y)>reach)continue;
    const double u=FMath::Abs((x-a.X)*a.Co+(y-a.Y)*a.Si);
    const double v=FMath::Abs((y-a.Y)*a.Co-(x-a.X)*a.Si);
    if(u<=1.36*a.A&&v<=1.47*a.B)bed=FMath::Max(bed,ReefZ(a,x,y));
 }
 return bed;
}
