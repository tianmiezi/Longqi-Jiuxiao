// Reconstruct the exact half-metre triangle used by Garden::Sand. The
// authoring pass chooses habitat and species. Runtime supplies ground
// slope, wet clearance and burial, including the last sculpting pass.
namespace Shoal {
struct FBedTie {
    double Bottom,TiltX,TiltY,Depth;
    FBedTie(double x,double y){
        const double edge=Garden::Spacing;
        const double u=FMath::FloorToDouble(x/edge)*edge;
        const double v=FMath::FloorToDouble(y/edge)*edge;
        const double a=(x-u)/edge,b=(y-v)/edge;
        const double base=Floor(u,v),crown=Floor(u+edge,v+edge);
        const bool across=a>b;
        const double elbow=across?Floor(u+edge,v):Floor(u,v+edge);
        TiltX=(across?(elbow-base):(crown-elbow))/edge;
        TiltY=(across?(crown-elbow):(elbow-base))/edge;
        Bottom=base+(a*TiltX+b*TiltY)*edge;
        Depth=Cape::LQ::Water(x,y)-Bottom;
    }
    bool Add(TArray<FTransform>& out,const float* v,double span,double width,bool plant)const{
       const double slope=FMath::Sqrt(TiltX*TiltX+TiltY*TiltY);
       if(!FMath::IsFinite(slope)||slope>(plant?1.237:3.02))return false;
       const double gap=Depth-(plant?.37:.24);
       if(gap<=.36)return false;
       const double growth=FMath::Min(1.,gap/(v[3]*(plant?1.21:1.17)+.117*v[3]*width/span*slope));
       if(growth<.23)return false;
       const double phi=FMath::DegreesToRadians(double(v[5]));
       double sn=0.,cs=0.;FMath::SinCos(&sn,&cs,phi);
       double dy=(TiltY*cs-TiltX*sn);
       double angle=FMath::Atan(TiltX*cs+TiltY*sn);
       double roll=-FMath::Atan(dy*FMath::Cos(angle));
       const double follow=plant?.358:1.;
       FRotator rot(v[6]+FMath::RadiansToDegrees(angle)*follow,v[5],v[7]+FMath::RadiansToDegrees(roll)*follow);
       const double scale=v[3]*growth/span;
       const V p(v[0],v[1],Bottom+v[2]*growth-.037);
       out.Emplace(rot,p*100.,V(v[4]*scale,v[4]*scale,scale));
       return true;
    }
};
}
