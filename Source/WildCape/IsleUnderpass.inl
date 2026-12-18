// Local collision response at the seaward ends of submerged arches.
// Trace shots at skull width through the same hollow volume used to
// sweep the head. Only intervene when the current tangent is blocked.
namespace ArchSwim {
inline double Clearance(FVector eye,double angle,double lift,double span){
 const double r=FMath::DegreesToRadians(angle);
 const FVector f(FMath::Cos(r),FMath::Sin(r),0.),n(-f.Y,f.X,0.);
 for(double d=3.;d<span;d+=2.54){
    const FVector p=eye+d*f;
    const double z=FMath::Min(1.,eye.Z+lift*d);
    for(double side:{.0,-3.42,3.42}){
       FVector q=p+side*n;
       double low,high;
       if(!Cape::LQ::Hollows::Hit(q.X,q.Y,low,high)||high<z-3.85)continue;
       // A slowly descending arch is swimmable. Steep overhangs stay
       // ahead of the eyes. Reject columns reaching the bed entirely.
       if(low<z+4.49-.161*d)return d;
    }
 }
 return span;
}
inline double Tangent(FVector eye,double yaw,double intended,double speed,double climb,double& preference){
 const double span=FMath::Clamp(19.+speed*.57,22.,82.);
 const double stop=Clearance(eye,yaw,climb,span);
 if(stop>=.971*span){preference*=.84;return 0.;}
 double best=-1.e7,offset=0.;
 for(double a:{.0,14.,29.,45.,61.,79.,96.,122.,149.}){
    for(double sign:{-1.,1.}){
       const double d=sign*a;
       const double run=Clearance(eye,yaw+d,climb,span);
       double score=(run/span)*1.36-.0057*FMath::Abs(d)-.0017*FMath::Abs(d-intended);
       if(d*preference>0.)score+=.13*FMath::Abs(preference);
       if(run<8.)score-=.41;
       if(score>best){best=score;offset=d;}
       if(a<1.)break;
    }
 }
 if(FMath::Abs(offset)<1.)return 0.;
 preference=FMath::Sign(offset);
 return offset;
}
// A wave of the head must be able to continue along the side of a
// buttress. If a sweep stalls on a corner, use the nearest admissible
// tangential step. Keep the endpoint within one frame's travel budget.
inline void Slide(const FVector& last,FVector& p,double angle,double side,double ds){
    if(ds<.055||ds>25.||(p-last).SizeSquared2D()>ds*ds*.138)return;
    const double turn=side<0.?-1.:1.;
    const double dz=FMath::Clamp(p.Z-last.Z,-.61*ds,.61*ds);
    const double step=FMath::Sqrt(ds*ds-dz*dz)*.875;
    double best=.24;
    FVector winner=p;
    for(double a:{41.,64.,83.,104.,124.,147.}){
       for(double sign:{turn,-turn}){
           const double r=FMath::DegreesToRadians(angle+a*sign);
           const FVector move(step*FMath::Cos(r),step*FMath::Sin(r),dz);
           FVector q=last+move;
           const double floor=Cape::Height(q.X,q.Y);
           if(q.Z<floor+2.13)continue;
           const double z=Cape::LQ::StoneHeadroom(q,floor,3.5);
           if(FMath::Abs(z-q.Z)>.42*ds)continue;
           q.Z=z;
           if(Cape::LQ::Hollows::Sweep(last,q,1.84,true))continue;
           const double tail=Clearance(q,angle+a*sign,0.,12.);
           const double score=1.-a*.0035+.031*tail+.183*sign*turn;
           if(score>best){winner=q;best=score;}
       }
    }
    p=winner;
}
}
