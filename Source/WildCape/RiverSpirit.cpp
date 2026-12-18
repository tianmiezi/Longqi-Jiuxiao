#include "CloudDragon.h"
#include "DragonClaw.h"
#include "Math/UnrealMathUtility.h"

namespace Eastern {
namespace {
using V=FVector;
const V X=V::ForwardVector,Y=V::RightVector,Z=V::UpVector;
const V Deep(.009,.046,.057),Jade(.021,.181,.162),Azure(.024,.099,.139),Sea(.106,.306,.279);
const V Cream(.694,.594,.383),Shell(.864,.792,.59),Horn(.263,.128,.052),Tip(.758,.594,.331);
const V Pearl(.875,.887,.777),Mist(.293,.476,.479),Mink(.035,.104,.124);
const V Gold(.72,.387,.094),Dark(.006,.008,.009),Lip(.095,.027,.021);
double Sat(double t){return FMath::Clamp(t,0.,1.);}
double Smooth(double a,double b,double x){double q=Sat((x-a)/(b-a));return q*q*(3-2*q);}
V Mix(V a,V b,double t){return a+(b-a)*Sat(t);}
double G(double x,double w){return FMath::Exp(-x*x/(w*w));}
double Radius(double s){
 // A broad cervical base and brisket, a shallow waist, then a long taper.
 // The tail stays fleshy until its last fan opens, even in side view.
 double r=.803+.226*G(s-6.32,3.62)+.186*G(s-.92,2.47);
 r+=.087*G(s-12.4,6.71)-.064*G(s-31.,8.2)+.139*G(s-FCloudDragon::Hind+.55,5.26);
 return r*(1.-.087*Smooth(11.,48.,s)-.207*Smooth(48.,62.,s)-.58*Smooth(54.,75.8,s));
}
// A long bony ridge rises into each limb from inside the rib cage.
// Every hide sample, including the abdominal plates, uses this envelope.
double Girdle(double s,double z){
 const double front=s-6.43-.703*(-z-.254);
 const double hip=s-FCloudDragon::Hind+.51*(-z-.272);
 return G(z+.344,.439)*(.163*G(front,1.176)+.215*G(hip,1.483));
}
V Rad(double a){return Y*FMath::Sin(a)+Z*FMath::Cos(a);}
struct FArtist {
 FCloudDragon& D;
 FRandomStream rng{80772};
 double Bone=0; // -1 follows spine by position, >= 0 rigid bone coordinates
 int Joint=0;
 double Rand(double l,double h){return rng.FRandRange(l,h);}
 int P(V p,V n,V t,V c,double u,double v,int type=2,double amplitude=0,bool fur=false){
    FSection& sec=fur?D.Silk:D.Scales;
    double s=Bone<0?FMath::Clamp(-p.X,0.,D.SkinSpan()-.0001):Bone;
    // The area of two small surface differentials is in square metres.
    // GetSafeNormal tests its square. A coarser threshold silently flips
    // valid normals to +Z on the last rings of the nose and the palate.
    n=n.GetSafeNormal(1e-24,Z);
    t=(t-(t|n)*n).GetSafeNormal(1e-18,X);
    sec.Color.Add(FLinearColor(c.X,c.Y,c.Z,1.f).ToFColor(false));
    sec.UV.Emplace(u+type*4.,v);
    return sec.Bind.Add(FBind{FVector3f(p+X*s),FVector3f(n),FVector3f(t),float(D.RigAt(s)*8.),float(amplitude),uint8(Joint)});
 }
 void Tri(int i,int j,int k,bool hair=false){
    auto& sec=hair?D.Silk:D.Scales;
    const FBind &a=sec.Bind[i],&b=sec.Bind[j],&c=sec.Bind[k];
    auto B=b.Local-a.Local,C=c.Local-a.Local;
    const double ax=D.SkinAt(a.Distance*.125);
    B.X-=float(D.SkinAt(b.Distance*.125)-ax);C.X-=float(D.SkinAt(c.Distance*.125)-ax);
    if((((C^B)|(a.Normal+b.Normal+c.Normal)))<0.)Swap(j,k);
    sec.Indices.Add(i);sec.Indices.Add(j);sec.Indices.Add(k);
 }
 void Cell(int k,int w,bool hair=false){
    Tri(k-w-1,k-1,k,hair);Tri(k-w-1,k,k-w,hair);
 }
 // Swept cross sections along smooth, tapered splines. Parallel transport
 // keeps each cross-section from suddenly rotating at a vertical tangent.
 struct Knot {V Point;double Width;};
 void Tube(std::initializer_list<Knot> knots,V base,V end,int type=1,int sides=9,int sub=3,double flat=1.,double soft=0){
    auto l=knots.begin();const int count=int(knots.size());
    const int steps=(count-1)*sub;
    auto sample=[&](double t){
       t=Sat(t)*(count-1);
       int i=FMath::Min(int(t),count-2);
       double f=t-i;
       V s=l[i].Point,e=l[i+1].Point;
       auto a=(e-l[FMath::Max(0,i-1)].Point)*.5,b=(l[FMath::Min(i+2,count-1)].Point-s)*.5;
       // Monotone cubic interpolation avoids bulges or kinks at a tooth,
       // talon or finger joint, even where the taper changes direction.
       const double e0=l[i].Width,e1=l[i+1].Width;
       auto derivative=[](double x,double y){return x*y>0.?2.*x*y/(x+y):0.;};
       const double left=i==0?e1-e0:derivative(e0-l[i-1].Width,e1-e0);
       const double right=i==count-2?e1-e0:derivative(e1-e0,l[i+2].Width-e1);
       double v=FMath::CubicInterp(e0,left,e1,right,f);
       return Knot{FMath::CubicInterp(s,a,e,b,f),FMath::Max(.001,v)};
    };
    V side=Y;
    for(int j=0;j<=steps;j++){
       double t=double(j)/steps;
       Knot p=sample(t),a=sample(t-.003),b=sample(t+.003);
       V f=(b.Point-a.Point).GetSafeNormal(1.e-10,X);
       if(FMath::Abs(f|side)>.97)side=FMath::Abs(f.Z)<.85?Z:X;
       side=(side-f*(side|f)).GetSafeNormal();
       V up=f^side;
       double slope=(b.Width-a.Width)/FMath::Max(.0001,(b.Point-a.Point).Length());
       uint16 ring=0;
       if(type==16&&Joint==1){
          auto& guide=D.Quills.AddDefaulted_GetRef();
          guide.Rest=p.Point+X*D.SkinSpan();
          guide.Root=j==0;
          guide.Flutter=soft*t*t;
          check(D.Quills.Num()<=MAX_uint16);
          ring=uint16(D.Quills.Num());
       }
       for(int i=0;i<=sides;i++){
          double u=double(i)/sides,angle=u*2*PI;
          double c=FMath::Cos(angle),s=FMath::Sin(angle);
          double flute=(type==11?1.+.073*FMath::Cos(6.*angle+t*6.)+.031*FMath::Sin(3.*angle-17.*t)
                         +.017*FMath::Sin(73.*t+2.3*c)*(1.-Smooth(.36,.89,t)):
                         type==1?1.+.028*FMath::Cos(5.*angle+t*3.4):1.);
          auto pos=p.Point+(side*c+up*(s*flat))*(p.Width*flute);
          V n=side*c+up*(s/flat)-f*(slope*flute);
          V color=Mix(base,end,FMath::Pow(t,.76))*(.9+.1*flute);
          if(type==11){
             n+=(up*c-side*s)*(.243*FMath::Sin(6.*angle+t*6.)-.067*FMath::Cos(3.*angle-17.*t));
             color*=.661+.298*Smooth(.25,.84,t)+.09*FMath::Cos(6.*angle+t*6.);
          }
          int k=P(pos,n,up*(c*flat)-side*s,color,u,t,type,ring?0.:soft*t*t);
          if(ring)D.Scales.Bind[k].Quill=ring;
          if(i&&j)Cell(k,sides+1);
       }
    }
 }
 void Oval(V center,V rad,V color,int type=2,int detail=18,FRotator rot=FRotator::ZeroRotator){
    const FQuat q=rot.Quaternion();
    for(int j=0;j<=detail/2;j++){
       const double v=double(j)/(detail/2),b=(v-.5)*PI;
       for(int i=0;i<=detail;i++){
           const double u=double(i)/detail,a=u*2*PI;
           V n(FMath::Cos(a)*FMath::Cos(b),FMath::Sin(a)*FMath::Cos(b),FMath::Sin(b));
           int k=P(center+q.RotateVector(rad*n),q.RotateVector(n/rad),q.RotateVector(V(-n.Y,n.X,0)),color*(.83+.17*n.Z),u,v,type);
           if(i&&j)Cell(k,detail+1);
       }
    }
 }
 // Each lock has a sheltered core, a few individually shaped tufts,
 // and sparse fine guard hairs. Width goes to a point in geometry. The
 // material never has to cut many subpixel alpha slots out of a card.
 void Hair(V a,V b,V c,V d,double breadth,V shade,V tint,double drag,V out,int segments=9){
    const double wave=Rand(-1.,1.),curl=Rand(-1.,1.);
    const V guide=(d-a).GetSafeNormal(1.e-8,-X);
    const V lateral=(guide^out).GetSafeNormal(1.e-8,Y);
    const double flow=FMath::Min(.089,(d-a).Size()*.02);
    auto at=[&](double t){
       double q=1.-t;
       return a*(q*q*q)+b*(3.*q*q*t)+c*(3.*q*t*t)+d*(t*t*t)
         +(out*(.36*wave)+lateral*(.59*curl))*(flow*FMath::Sin(7.4*t+a.Z*.91)*FMath::Sin(PI*t))
         +(out*(.52*curl)+lateral*(.414*wave))*(flow*FMath::Sin(12.*t+a.Y)*Smooth(.39,.91,t));
    };
    const int steps=breadth>.062?4:2;
    V edge=lateral;
    for(int j=0;j<=segments;j++){
       const double t=double(j)/segments;
       const V centre=at(t);
       const V ax=(at(t+.003)-at(t-.003)).GetSafeNormal(1.e-10,guide);
       V now=(ax^out).GetSafeNormal(1.e-8,edge);
       if((now|edge)<0.)now=-now;
       edge=(edge-ax*(ax|edge)+now*.76).GetSafeNormal(1.e-9,now);
       V n=(edge^ax).GetSafeNormal(1.e-9,out);
       const double twist=.277*FMath::Sin(5.1*t+.87*a.Y)*wave+.228*t*curl;
       const V side=edge*FMath::Cos(twist)+n*FMath::Sin(twist);
       n=(side^ax).GetSafeNormal(1.e-8,n);
       const double width=breadth*(.45+.61*Smooth(0.,.32,t))*
           (1.-.986*FMath::Pow(t,1.54))*(1.-.79*Smooth(.80,1.,t));
       V col=Mix(shade,tint,Smooth(.061,.803,t));
       col=Mix(col,Mix(tint,Pearl,.482),.261*Smooth(.65,.92,t));
       for(int i=0;i<=steps;i++){
          double s=2.*i/steps-1.;
          const V p=centre+side*(width*s)+n*(width*(1.-s*s)*.312);
          int k=P(p,n+side*(s*.578),side,col*(1.-.174*s*s),.5+.5*s,t,0,drag*t*t,true);
          if(j&&i)Cell(k,steps+1,true);
       }
    }
 }
 void Lock(V a,V b,V c,V d,V out,double radius,V shade,V tint,double drag,int count){
    V central=(d-a).GetSafeNormal(1.e-9,-X);
    V cross=(central^out).GetSafeNormal(1.e-9,Y);
    V normal=(cross^central).GetSafeNormal(1.e-9,out);
    const bool quill=Bone<0.&&a.X< -64.;
    const bool head=Bone==0.;
    const double len=(d-a).Size();
    const double wave=FMath::Sin(a.X*1.61+a.Z*2.+FMath::Abs(a.Y));
    const double amount=quill?.35:head?.136:.102;
    V shape=normal*(amount*wave)+cross*(.44*amount);
    const int steps=quill?22:head?19:12;
    const V root=Mix(shade,tint,.084);
    // Broad underlocks run behind the silver surface. They turn around
    // the flow direction so a side-on view never reduces a lock to a line.
    for(double s:{-1.,1.}){
       const V e=cross*(s*radius*.34)-normal*(radius*.21);
       const V tip=d+e*.27+shape*(.32*s);
       Hair(a+e*.33,b+e,c+e+shape,tip,radius*(head?.734:.826),
            root*.84,Mix(shade,tint,.61),drag*.78,
            (normal+cross*s*.83).GetSafeNormal(),steps);
    }
    const int locks=FMath::Max(6,FMath::RoundToInt(count*.367));
    for(int i=0;i<locks;i++){
       const double along=(i+.5)/locks;
       const double lane=2.*along-1.;
       const bool fine=i%4==2;
       double lift=FMath::Sqrt(FMath::Max(.0,1.-lane*lane))*Rand(.35,.92);
       const V slide=(cross*lane+normal*lift)*radius;
       const double amp=Rand(.768,1.084)-.10*lane*lane;
       V bend=shape+cross*(lane*(radius*.72+len*.012));
       V tip=d+central*((amp-1.)*len)+slide*Rand(.39,1.26)+bend*1.04;
       V n=(normal+cross*(lane*.67+Rand(-.23,.23))).GetSafeNormal();
       double breadth=radius*(fine?Rand(.065,.118):Rand(.141,.307));
       V col=Mix(shade,tint,Rand(.706,1.))*(fine?1.063:1.);
       Hair(a+slide*.41,b+slide*1.24,c+slide+bend,tip,breadth,root,col,drag*(.73+.126*amp),n,steps);
    }
 }
 void Crown();
 void Face();
 void RefineProfile(FSection& group, int32 begin);
 void Shield(V mid,V along,V normal,double len,double wide,double height,V color,int surface=9);
 void Body();
 void Leg(double side,bool fore);
};


void FArtist::Body(){
 Bone=-1;Joint=0;
 // Step in sculpted metres, not station indices. Add whole rows of
 // scutes, belly plates and dorsal vanes instead of stretching their UVs.
 const double L=D.SkinSpan();
 auto profile=[&](double s){return Radius(D.RigAt(s));};
 // Beneath the overlapping shields is a continuous, tapered hide.
 for(int j=0;j<=FMath::CeilToInt(L*8.);j++){
    double s=FMath::Min(L,j*.125);
    double r=profile(s);
    for(int i=0;i<=36;i++){
       double a=i*PI/18.;
       auto n=Rad(a);
       auto col=Mix(Deep*.67,Cream*.43,Smooth(.35,.64,-n.Z));
       int k=P(-X*s+n*((r+Girdle(s,n.Z))*.979),n,Y*FMath::Cos(a)-Z*FMath::Sin(a),col,i/36.,s*.33,2);
       if(i&&j)Cell(k,37);
    }
 }
 // Overlapping shields follow the radius right down to the tapered caudal fin.
 const double gap=PI/11.5;
 for(double s=.44; s<L-.47;){
    const double advance=.104+.205*profile(s);
    for(int j=-8;j<=8;j++){
       double a0=j*gap,offset=s+advance*((j&1)?.5:0.);
       double side=FMath::Abs(j/8.);
       const double light=.5+.5*FMath::Sin(s*.736+1.96*side+.38*FMath::Sin(1.53*s));
       const double pearl=G(side-.746-.045*FMath::Sin(.614*s+side),.174);
       // One mineral pigment from the neck to the tail, softly paler at
       // the flank. The warm belly meets it through a single green margin.
       V tone=Mix(V(.013,.089,.092),V(.025,.176,.157),Smooth(.0,.821,side));
       tone=Mix(tone,V(.048,.188,.168),.317*pearl);
       tone=Mix(tone,V(.096,.229,.197),.462*Smooth(.785,1.,side));
       tone=Mix(tone,V(.021,.134,.124),2.15*Girdle(s,FMath::Cos(a0)));
       const double luster=Rand(-1.,1.);
       const double malachite=.5+.5*FMath::Cos(s*2.341+3.25*side);
       tone*=(1.+.071*luster)*(.927+.071*light+.055*malachite);
       offset+=advance*(.046*FMath::Sin(3.11*s-.756*side)+.029*luster);
       for(int r=0;r<=4;r++){
         double u=r*.25;
         for(int c=0;c<=4;c++){
            const double v=c*.5-1.;
            double d=offset+advance*((1.485+.034*luster)*u-(.424+.031*malachite)*v*v*(.186+.814*u));
            double a=a0+gap*v*(.594+.11*FMath::Sin(PI*u)-.162*u);
            V n=Rad(a),t=Rad(a+PI*.5);
            double w=profile(d)+Girdle(d,n.Z);
            double h=.004+(.034+.0031*luster)*FMath::Sin(2.59*u)+.018*u-.043*v*v-.016*Smooth(.82,1.,u);
            h+=.015*G(v,.343)*FMath::Sin(PI*u);
            V p=-X*d+n*w*(1.+h);
            double roll=.204-.343*u-.199*Smooth(.74,1.,u);
            V nc=n+t*(v*(.413+.296*G(v,.586))+.034*luster)+X*(roll+.026*luster);
            V pigment=tone*(.648+.37*Smooth(.017,.562,u)-.176*v*v);
            pigment=Mix(pigment,V(.082,.241,.214),.145*Smooth(.716,1.,u));
            int k=P(p,nc,t,pigment,.5+.5*v,u,0);
            if(c&&r)Cell(k,5);
         }
       }
    }
    for(int l=0;l<=4;l++)for(int j=0;j<=11;j++){
        double t=l/4.,v=(j-5.5)/5.5;
        double a=PI+v*.975,d=s+advance*(1.12*t+.578*(1.-v*v));
        V n=Rad(a);
        double h=1.006+.046*FMath::Sin(PI*t)-.024*FMath::Abs(v);
        V c=Mix(Cream*.48,Shell*.807,Smooth(0.,.67,t))*(1.-.317*v*v);
        c=Mix(c,V(.064,.177,.151),.64*Smooth(.337,.994,FMath::Abs(v)));
        int k=P(-X*d+n*((profile(d)+Girdle(d,n.Z))*h),n+X*(.34-.64*t),Rad(a+PI*.5),c,v*.5+.5,t,5);
        if(l&&j)Cell(k,12);
    }
    s+=advance;
 }
 // The small water vanes decrease towards the waist. Two higher waves
 // echo the broader shoulder girdles; gold is confined to the worn edges.
 for(double s=1.53;s<L-4.4;s+=.475+.061*G(s-30.,22.)){
   const double w=profile(s);
   const double plume=.617+.225*FMath::Sin(3.15*s+.677*FMath::Sin(2.1*s))+.149*FMath::Cos(1.59*s);
   const double h=w*(.226+.251*plume+.109*FMath::Sin(.518*s)+.429*G(s-4.6,3.84)+.225*G(s-46.,5.1))+.061;
   const double sweep=.79+.163*FMath::Cos(s*.371)+.213*plume;
   V a(-s,0,w*.912);
   Tube({{a,.144*w},{a+V(-.18*sweep,0,h*.59),.126*w},{a+V(-.51*sweep,0,h*.94),.065*w},
        {a+V(-.91*sweep,0,h*1.046),.0016}},Deep,Mix(Tip,Sea,.282),1,9,3,1.347);
   for(double sign:{-1.,1.}){
      V b(-s,sign*.085*w,w*.896);
      V c=b+V(-.49,sign*.15,h*.82);
      V e=b+V(-1.09,sign*Rand(.082,.23),h*Rand(.697,1.09));
      Hair(b,c,e,e+V(-.604,-sign*.126,-.128),.131*w+.021,Deep,Mix(Sea,Mist,.54),.055,V(.08,sign,.56),8);
   }
 }
 // Grow the caudal plumes within the hide. The coverts form a graded
 // fork, so the soft tail does not appear to be glued onto the last link.
 Bone=-1; Joint=0;
 for(int i=0;i<9;++i){
    const double u=i/8.,s=L-7.78+u*5.84;
    const double w=profile(s);
    for(double sign:{-1.,1.}){
       const V n(0,sign*.862,.507);
       const V a=V(-s,0,0)+n*(w*.878);
       const double l=.52+u*.89;
       Tube({{a,w*.296},{a+V(-.29*l,.117*sign,.18*l),w*.251},
             {a+V(-.861*l,.22*sign,.234*l),w*.153},{a+V(-1.33*l,.423*sign,.481*l),.002}},
             Deep,Mix(Sea,Tip,.65),16,10,4,1.26,.037);
       if(!(i%2))Lock(a,a+V(-.704,sign*.188,.48),a+V(-1.32,sign*.349,.44),
          a+V(-2.19-u,sign*.452,.73+u*.248),n,.169,Deep,Mix(Mist,Pearl,.274),.143,14);
    }
 }
 Joint=1;
 for(double sign:{-1.,1.}){
    auto v=[&](double x,double y,double z){return V(-L+x,sign*y,z);};
    V side(.08,sign*.959,.26);
    Lock(v(4.54,.139,.093),v(3.765,.381,1.61),v(1.21,.48,1.27),
       v(-.24,.34,2.52),side,.281,Deep,Mix(Sea,Pearl,.572),.137,26);
    Lock(v(3.637,.111,.056),v(2.126,.63,2.24),v(-1.38,.81,.49),
       v(-3.137,.403,3.187),side,.369,Deep,Mix(Pearl,Mist,.251),.293,39);
    Lock(v(2.161,.091,.023),v(.834,.58,1.562),v(-2.04,.69,.154),
       v(-4.649,.28,1.85),side,.356,Mink,Mix(Sea,Pearl,.782),.301,39);
    Lock(v(3.097,.117,-.062),v(1.272,.61,-.936),v(-1.87,.952,1.713),
       v(-5.811,.338,.721),side,.311,Jade*.52,Mix(Sea,Pearl,.19),.304,34);
    Lock(v(3.593,.166,.031),v(1.707,.297,-1.62),v(-.331,.728,-.62),
       v(-2.918,.521,-2.339),side,.311,Deep,Mix(Mist,Pearl,.533),.282,33);
    Lock(v(2.16,.148,.075),v(.28,.311,-.32),v(-1.383,.846,-1.801),
       v(-4.58,.578,-1.51),side,.279,Mink,Mix(Pearl,Cream,.31),.283,35);
    Lock(v(1.769,.042,.002),v(-.778,.129,.39),v(-3.719,.36,-1.42),
       v(-6.62,.218,.45),side,.346,Azure,Mix(Pearl,Cream,.168),.264,40);
    Lock(v(2.55,.121,.113),v(1.138,1.056,1.863),v(-1.72,1.645,.47),
       v(-3.472,1.181,2.228),side,.149,Mink,Mix(Tip,Pearl,.335),.218,17);
    Lock(v(2.926,.174,-.044),v(.987,.793,-.75),v(-1.007,1.682,-1.824),
       v(-3.233,1.399,-.733),side,.143,Deep,Mix(Mist,Tip,.461),.256,18);
    Tube({{v(4.73,.152,.126),.083},{v(3.29,.283,.709),.072},{v(1.303,.467,1.069),.061},
        {v(-.212,.574,.882),.052},{v(-2.23,.502,1.31),.029},{v(-3.104,.412,2.634),.002}},
        Mink,Mix(Tip,Pearl,.27),16,11,6,1.34,.193);
    Tube({{v(3.51,.171,-.038),.073},{v(1.41,.36,-.72),.062},{v(-.852,.471,-.966),.048},
       {v(-2.372,.599,-1.308),.03},{v(-4.432,.513,-1.164),.002}},Deep,Cream,16,11,6,1.13,.234);
 }
 // Keep the last 15 vertices and the tip precisely on the strike spine.
 Tube({{V(-L+2.61,0,0),.169},{V(-L+.276,0,0),.213},{V(-L-1.85,0,-.365),.228},
       {V(-L-3.68,0,-.387),.165},{V(-L-5.15,0,.07),.085},{V(-L-6.78,0,.28),.002}},
       Deep,Mix(Pearl,Tip,.36),16,14,8,1.394,.26);
 D.TipRing=D.Scales.Bind.Num()-15;
 Joint=0;
}

// Overlapping, slightly keeled scutes. Each sits on its own tangent plane
// and turns down at the pointed end instead of leaving a floating edge.
void FArtist::Shield(V mid,V along,V normal,double len,double wide,double height,V color,int surface){
 V n=normal.GetSafeNormal(),right=(n^along).GetSafeNormal();
 V f=right^n;
 constexpr int rows=8,cols=8;
 for(int r=0;r<=rows;r++)for(int i=0;i<=cols;i++){
    double u=r/double(rows),q=2.*i/cols-1.,v=FMath::Abs(q);
    double profile=.066+.943*FMath::Pow(FMath::Max(0.,FMath::Sin(PI*(.94*u+.006))),.70);
    double arch=FMath::Sin(PI*(u*.83+.037));
    double relief=arch*(.87+.27*G(v,.205))-.39*v*v-.28*Smooth(.83,1.,u)-.22;
    double tip=(u-.5)-.24*v*v*profile;
    V p=mid+f*(len*tip)+right*(wide*q*profile)+n*(relief*height);
    V nw=n+right*(q*.47+.16*FMath::Sign(q)*G(v-.18,.19))+f*((u-.49)*.83+.19*Smooth(.7,1.,u));
    V tone=Mix(color*.60,color*1.15,Smooth(.12,.72,u))*(1.-.25*v*v);
    tone=Mix(tone,Sea,.043*Smooth(.75,1.,u));
    int id=P(p,nw,right,tone,i/double(cols),u,surface);
    if(i&&r)Cell(id,cols+1);
 }
}
// The underjaw and both dental arches, all nasal plates, follicles and
// beard roots use one continuous rest-space deformation. This runs only at
// construction, before the jaw hinge is animated and UVs are published.
void FArtist::RefineProfile(FSection& group,int32 begin){
 auto slope=[](double l,double h,double x){
    double t=Sat((x-l)/(h-l));
    return 6.*t*(1.-t)/(h-l);
 };
 for(int32 i=begin;i<group.Bind.Num();i++){
    auto& b=group.Bind[i];
    const double x=b.Local.X;
    if(x<=1.275)continue;
    const double rise=Smooth(1.275,3.025,x),bridge=Smooth(1.275,2.277,x);
    const double wing=Smooth(2.39,3.372,x),tip=Smooth(3.038,3.462,x);
    const double dr=slope(1.275,3.025,x),db=slope(1.275,2.277,x);
    const double dw=slope(2.39,3.372,x),dt=slope(3.038,3.462,x);
    const double extend=.326;
    const double sy=1.-.151*bridge-.041*wing-.117*tip;
    const double sz=1.-.086*rise+.029*tip;
    // Use the bite level as the pivot of the shallower roof. Give the
    // leading planes a slight downsweep and round the end over the lips.
    const double dz=b.Local.Z+.829;
    const double widthPrime=(-.151*db-.041*dw-.117*dt)*b.Local.Y;
    const double heightPrime=(-.086*dr+.029*dt)*dz-.041*dr-.036*dt;
    const double sx=1.+extend*dr;
    const double lip=Smooth(2.81,3.403,x);
    const double dl=slope(2.81,3.403,x);
    const double ly=b.Local.Y;
    const double bow=.326*ly*ly-.105;
    const double slopeY=.652*lip*ly;
    const double slopeX=heightPrime+dl*bow;
    b.Local=FVector3f(x+extend*rise,b.Local.Y*sy,sz*dz-.829-.041*rise-.036*tip+lip*bow);
    // Analytic inverse transpose of the profile for normals. The tangent
    // uses the forward Jacobian. No texture is projected from the camera.
    const V n(b.Normal),t(b.Tangent);
    const double nz=n.Z/sz,ny=(n.Y-nz*slopeY)/sy;
    const V plane=V((n.X-ny*widthPrime-nz*slopeX)/sx,ny,nz).GetSafeNormal();
    const V tan(t.X*sx,t.Y*sy+t.X*widthPrime,t.Z*sz+t.X*slopeX+t.Y*slopeY);
    b.Normal=FVector3f(plane);
    b.Tangent=FVector3f((tan-plane*(plane|tan)).GetSafeNormal());
 }
}
void FArtist::Face(){
 Bone=0;Joint=0;
 const V pine(.014,.078,.083),onyx(.009,.029,.033),iron(.039,.117,.125);
 // Long descending frontonasal plane. Each transverse section specifies
 // the roof, the widest part of the face and the bite in the same frame.
 // The lip, sockets, nares and shields follow these sections, so no two
 // half-muzzles meet in a seam at the front.
 struct Ring {double x,width,roof,center,bite;};
 const Ring skull[]={
   {-1.52,.65,.71,0,-.66},{-1.10,.93,1.03,.05,-.84},{-.72,1.139,1.28,.081,-.94},
   {-.16,1.20,1.409,.14,-.864},{.24,1.159,1.31,.113,-.654},{.59,1.092,1.14,.071,-.531},
   {.83,.976,.958,.017,-.501},{1.04,.824,.782,-.062,-.526},{1.27,.69,.627,-.147,-.577},
   {1.55,.581,.447,-.187,-.626},{1.91,.523,.253,-.251,-.688},{2.31,.508,.121,-.336,-.748},
   {2.62,.551,.049,-.412,-.764},{2.85,.607,.091,-.463,-.781},{3.036,.593,.118,-.473,-.791},
   {3.193,.525,.014,-.507,-.808},{3.316,.392,-.162,-.562,-.806},{3.392,.196,-.314,-.592,-.786},
   {3.423,0,-.603,-.603,-.603}
 };
 constexpr int last=UE_ARRAY_COUNT(skull)-1;
 auto band=[&](double t,auto key){
    t=FMath::Clamp(t,0.,double(last));
    int i=FMath::Min(int(t),last-1);
    double a=skull[i].*key,b=skull[i+1].*key;
    return FMath::CubicInterp(a,.5*(b-skull[FMath::Max(i-1,0)].*key),b,.5*(skull[FMath::Min(i+2,last)].*key-a),t-i);
 };
 auto valve=[](double x,double angle){
    double dx=x-3.139,dz=(.794-FMath::Abs(angle))*.526;
    // Taper the rear corner of the nostril; both wings are carved into
    // the surface, and retain a continuous edge right across the septum.
    double w=.081+.042*Smooth(-.139,.133,dx);
    return FMath::Sqrt(FMath::Square((dx-.408*dz)/.227)+FMath::Square((dz+.642*dx+.019*G(dx,.12))/w));
 };
 auto landmark=[&](double v,double a){
    const double z=FMath::Cos(a),u=FMath::Sin(a);
    double x=band(v,&Ring::x),h=band(v,&Ring::center);
    double wide=1.+.142*G(x-.48,.48)*G(z+.30,.35)-.237*G(x-.923,.335)*G(z-.56,.31);
    wide+=.132*G(x-.63,.55)*G(z-.76,.18);
    wide+=.025*G(x-2.958,.345)*G(z-.59,.338);
    // A crisp maxillary edge over the teeth, then curl back under to
    // form the palate. Leave a small upsweep ahead of the long canine.
    double y=u*band(v,&Ring::width)*wide;
    double radial=FMath::Sign(z)*FMath::Pow(FMath::Abs(z),z<0?.79:.918);
    double top=band(v,&Ring::roof),bite=band(v,&Ring::bite);
    double height=h+radial*(z>0?top-h:h-bite);
    if(z<0.){
       double k=FMath::Abs(z);
       // A single folded rim on the skin, including the return under the
       // nose. Barely flare the lip at each canine, then tuck it inward.
       const double arch=Smooth(.38,1.09,x)*(1.-Smooth(3.355,3.423,x));
       const double canine=G(x-2.663,.129);
       const double width=band(v,&Ring::width);
       const double jowl=1.+.052*G(k-.446,.263)+.051*canine*G(k-.52,.213);
       const double tucked=1.-Smooth(.505,.968,k);
       const double palate=FMath::Lerp(1.-Smooth(.804,1.,k),.35*FMath::Abs(u),Smooth(.943,.986,k));
       const double turn=Smooth(2.738,3.364,x);
       const double flank=(.943+.078*tucked-.013*k*k*turn)*jowl*palate;
       y=FMath::Lerp(y,FMath::Sign(u)*width*flank,arch*Smooth(0.,.58,k));
       const double curl=Smooth(.721,.958,k)*(1.-Smooth(3.197,3.321,x));
       const double edge=bite-.094+.073*canine-.042*G(x-1.373,.47)-.027*G(x-3.16,.134);
       double gum=FMath::Lerp(h,edge,Smooth(.012,.727,k));
       gum=FMath::Lerp(gum,bite+.142+.014*canine,curl);
       height=FMath::Lerp(height,gum,arch);
    }
    double keel=(.056*G(u,.19)+.014*G(FMath::Abs(u)-.57,.17))*FMath::Max(0.,z);
    height+=keel*Smooth(-.1,.88,x)*(1.-Smooth(3.17,3.38,x));
    // Recess a slanted nasal slit directly into each wing of the nose.
    double r=valve(x,a);
    const double rim=(.039*G(r-1.088,.264)-.152*(1.-Smooth(.26,1.,r)))*(1.-Smooth(3.273,3.398,x));
    const double nasal=1.-Smooth(3.28,3.423,x);
    const double bridge=G(u,.28)*Smooth(2.67,3.26,x)*nasal;
    y+=rim*u;
    height+=rim*z+.092*G(x-3.062,.252)*G(FMath::Abs(u)-.652,.293)*FMath::Max(0.,z)*nasal;
    height-=bridge*.022*FMath::Max(0.,z);
    x-=.011*G(x-3.314,.084)*Smooth(.63,.956,-z)*nasal;
    x+=.34*rim*Smooth(3.,3.3,x);
    // Give the last rings a common tangent plane before folding the
    // philtrum. A pointed pole creates a small, bright pinprick at glancing
    // angles even when the geometric gap is a fraction of a millimetre.
    if(v>=last){y=0.;height=skull[last].center;}
    const double dz=height-skull[last].center;
    const double rounded=skull[last].x-.976*y*y-(dz>0.?.693:1.278)*dz*dz;
    x=FMath::Lerp(x,rounded,Smooth(last-1.38,last-.376,v));
    // The two lobes meet along a shallow median furrow. Rounded wings
    // turn up at the canine beds without lifting the gum or root sockets.
    x-=.009*G(y,.059+.036*G(height+.34,.114))*G(height+.49,.243)*Smooth(3.268,3.407,x);
    x+=.006*(G(y-.159,.088)+G(y+.159,.088))*G(height+.39,.181)*Smooth(3.26,3.394,x);
    height+=.023*G(y,.136)*G(height+.824,.116)*Smooth(3.266,3.39,x);
    const double cheek=Smooth(.262,.528,FMath::Abs(y))*G(x-3.038,.312);
    height+=.033*cheek*G(height+.817,.121);
    y*=1.-.045*cheek*G(height+.807,.181);
    // Tuck the corner under the nasal wing before the tip turns in.
    const double corner=Smooth(3.092,3.364,x)*Smooth(.13,.46,FMath::Abs(y));
    y*=1.-.069*corner*Smooth(.482,.851,-height);
    height+=.035*corner*Smooth(.405,.793,-height);
    return V(x,y,height);
 };
 constexpr int arc=144,rows=last*9;
 const V poleNormal=(Y^(landmark(last-.02,0.)-landmark(last-.02,PI))).GetSafeNormal();
 for(int j=0;j<=rows;j++)for(int i=0;i<=arc;i++){
    double v=j/9.,a=(i*2./arc-1.)*PI;
    V p=landmark(v,a),side=landmark(v,a+.006)-landmark(v,a-.006);
    V n=j==rows?poleNormal:(landmark(v+.012,a)-landmark(v-.012,a))^side;
    if(v>last-1.02)side=Y;
    double z=FMath::Cos(a),r=valve(p.X,a);
    auto c=Mix(pine,Deep*.91,Smooth(.32,.96,z));
    c=Mix(c,iron,.42*Smooth(1.49,2.74,p.X));
    c=Mix(c,onyx,.722*Smooth(2.801,3.38,p.X));
    c=Mix(c,iron,.254*G(r-1.148,.196));
    c=Mix(Dark*.16,c,Smooth(.62,.978,r));
    c=Mix(c,Deep*.39,Smooth(.41,.767,-z)*(1.-Smooth(2.84,3.225,p.X)));
    c=Mix(c,Lip*.294,Smooth(.792,.906,-z)*(1.-Smooth(3.208,3.311,p.X)));
    c=Mix(c,onyx*1.397,FMath::Max(Smooth(3.302,3.412,p.X),Smooth(last-1.318,last-.245,v)));
    c*=1.-.206*G(p.Y,.064)*G(p.Z+.501,.229)*Smooth(3.272,3.368,p.X);
    c*=1.-.61*G(-z-.721,.091)*Smooth(.33,.92,p.X)*(1.-Smooth(3.283,3.403,p.X));
    // The upper muzzle carries the distance mask of the opening in
    // its own UV channel. Filter the fine relief right at the wet rim.
    const double poreMask=Smooth(1.173,1.586,r)*(1.-Smooth(.748,.958,-z));
    int k=P(p,n,side,c,i/double(arc),poreMask,7);
    if(i&&j==rows)Tri(k-arc-2,k,k-arc-1);
    else if(i&&j)Cell(k,arc+1);
 }
 // Three chevrons of successively smaller scales carry the crown into
 // one low central keel. Additional facets run down the sides of the snout.
 for(int row=0;row<11;++row)for(int q=-2;q<=2;++q){
    const int col=FMath::Abs(q);
    if(row>9&&col)continue;
    const double v=2.14+row*.99+.44*(col&1)+.066*FMath::Sin(2.017*row+col);
    const double a=q*(.312+.09*Smooth(5.,10.,row));
    const double k=Smooth(3,11,row);
    const double w=(1.-.171*k)*(col==0?.342:.276);
    const double span=(1.724-.133*k)*(col==0?1.06:.963);
    const double H=(col==0?.088:.066)*(1.-.626*k);
    V c=Mix(V(.012,.064,.071),V(.034,.143,.144),.386+.11*G(row-2.,2.6)+.061*FMath::Sin(1.39*row+col*4.)-.121*k);
    for(int r=0;r<=8;r++)for(int i=0;i<=8;i++){
       const double u=r*.125,l=i*.25-1.,ll=l*l;
       const double stationV=v-span*(u-.53-.297*ll*u);
       const double width=w*(.754+.274*FMath::Sin(PI*u)-.138*u);
       const double angle=a-width*l;
       const V edge=(landmark(stationV,angle+.016)-landmark(stationV,angle-.016)).GetSafeNormal();
       const V tangent=(landmark(stationV+.026,angle)-landmark(stationV-.026,angle)).GetSafeNormal();
       const V n=(tangent^edge).GetSafeNormal();
       const double keel=G(l,.253);
       const double rise=(.794+.279*keel)*FMath::Sin(2.43*u)-.325*ll-.23*Smooth(.79,1.,u)-.113;
       const V pos=landmark(stationV,angle)+n*(rise*H);
       const V normal=n-edge*l*(.413+.37*keel)+tangent*(.29-.579*u-.16*Smooth(.82,1.,u));
       const V colour=c*(.646+.43*Smooth(.094,.69,u)-.173*ll);
       int id=P(pos,normal,-edge,colour,i*.125,u,10);
       if(i&&r)Cell(id,9);
    }
 }
 // Keeled glabellar shield. Narrow bronze edges continue into the brow.
 for(int j=0;j<=24;j++){
    double t=j/24.,v=8.76-4.058*t;
    const double w=.008+.219*FMath::Pow(FMath::Max(0.,FMath::Sin(PI*t)),.921)*(.77+.29*t);
    for(int k=0;k<=16;k++){
       double s=k/8.-1.,l=FMath::Abs(s);
       const double stationV=v+.29*l*l*FMath::Sin(PI*t);
       const double a=s*w/FMath::Max(.5,band(stationV,&Ring::width));
       const V edge=landmark(stationV,a+.011)-landmark(stationV,a-.011);
       const V n=((landmark(stationV+.04,a)-landmark(stationV-.04,a))^edge).GetSafeNormal();
       double peak=FMath::Sin(PI*t);
       V loc=landmark(stationV,a)+n*(.009+.132*peak*(1.-.74*l*l)+.016*peak*G(l,.14));
       V normal=n+edge.GetSafeNormal()*(s*.86)+X*((.5-t)*.68);
       double gild=G(l-.768,.088)*(.74+.15*FMath::Sin(t*31.))+.151*G(l,.085)+.314*Smooth(.88,.98,t);
       V pigment=Mix(V(.013,.079,.089),V(.334,.202,.083),gild*.911)*(.841+.136*peak);
       int z=P(loc,normal,edge,pigment,k/16.,t,10);
       if(j&&k)Cell(z,17);
    }
 }
 // Narrow maxillary rows conform to the surface below the orbital rim.
 for(double sign:{-1.,1.})for(int row=0;row<3;row++)for(int i=0;i<7;i++){
    const double t=i/6.,v=8.58+.714*i+.283*(row&1);
    const double angle=sign*(1.046+.305*row+.076*t);
    const V p=landmark(v,angle);
    const V along=landmark(v+.08,angle)-landmark(v-.08,angle);
    const V cross=landmark(v,angle+.013)-landmark(v,angle-.013);
    const V n=(along^cross).GetSafeNormal();
    Shield(p-n*.014,-along.GetSafeNormal()+Z*.127,n,.389-.144*t,.137-.038*t,.063-.023*t,
           Mix(pine,Jade,.29+.267*(1.-t)+.082*G(row-1.,.945)),9);
 }
 // Nasal plates get smaller as they wrap the alae. Evaluate the surface
 // at every sample so that the curved margins roll into the hide instead
 // of sticking off at the tip or bridging a recessed nostril.
 for(int row=0;row<6;++row)for(int col=-7;col<=7;col++){
    const double lateral=FMath::Abs(col);
    const double center=11.978+.613*row+.326*(int(lateral)&1)+.076*FMath::Sin(lateral*2.59+1.142*row);
    const double angle=col*.242;
    if((row<=2&&lateral>3.)||(row==0&&lateral>0.))continue;
    if(valve(band(center,&Ring::x),angle)<1.81)continue;
    const double fade=Smooth(0.,5.,row);
    const double length=1.067-.229*fade;
    const double width=.163-.021*fade;
    const V hue=Mix(pine,V(.019,.073,.072),.212+.54*fade)*(.84+.042*FMath::Sin(1.491*row+2.113*lateral));
    for(int j=0;j<=5;++j)for(int i=0;i<=6;++i){
       double u=j/5.,q=i/3.-1.;
       double v=center-length*(u-.5-.252*q*q*u);
       double a=angle+q*width*(.812+.266*FMath::Sin(PI*u)-.169*u);
       const V p=landmark(v,a);
       const V edge=(landmark(v,a+.012)-landmark(v,a-.012)).GetSafeNormal();
       const V along=(landmark(v+.018,a)-landmark(v-.018,a)).GetSafeNormal();
       const V normal=(along^edge).GetSafeNormal();
       const double depth=.0127-.0087*fade;
       const double curve=1.03*FMath::Sin(2.736*u)-.577*q*q-.51*Smooth(.781,1.,u)-.249;
       const double edgeMask=Smooth(1.307,1.794,valve(p.X,a));
       const V loc=p+normal*(depth*(curve*edgeMask-.577*(1.-edgeMask)));
       const V n=normal+(edge*(.219*q)+along*(.213-.432*u))*(1.-.61*fade);
       int k=P(loc,n,edge,hue*(.781+.218*Smooth(.09,.523,u)-.082*q*q),i/6.,u,9);
       if(i&&j)Cell(k,7);
    }
 }
 // Tapered lateral scales pick up the silver at the inner brow.
 for(double s:{-1.,1.})for(int j=0;j<4;++j){
    double f=j/3.;
    V p(1.382-.965*f,s*(.319+.73*f),.494+.536*f);
    V n(.62,s*.62,.91);
    Shield(p,V(-.924,s*.89,.665),n,.65,.118+.026*f,.123,Mix(iron,Mist,.065+.091*f),10);
 }
 // The mandible shares the upper dental arch. Its entire underside,
 // teeth, tongue and beard rotate around the existing joint behind the eye.
 Joint=4;
 constexpr int jawSteps=98,jawArc=56;
 auto jawPoint=[&](double v,double a){
    v=FMath::Clamp(v,2.,16.36);
    double x=band(v,&Ring::x),b=band(v,&Ring::bite);
    // The mandibular outer wall retreats just inside the upper sockets.
    // Its forward end turns under the incisors in an elliptical arch.
    const double t=Smooth(13.96,16.36,v);
    const double reach=Smooth(.375,.971,x);
    const double q=FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(Sat((x-2.917)/.408))));
    const double narrow=.711-.102*G(x-1.12,.382)-.035*G(x-2.592,.259);
    double w=FMath::Lerp(band(v,&Ring::width)*FMath::Lerp(.917,narrow,reach),
                         .405*q,Smooth(2.8,3.014,x));
    double z=FMath::Cos(a),y=FMath::Sin(a)*w;
    double h=(.229+.082*G(x-.74,.491)+.043*G(x-2.91,.227))*(1.-t);
    const double upper=.151*Smooth(.0,.541,z)+.149*Smooth(.501,.999,z);
    const double recess=.031*G(x-1.576,.222)+.021*G(x-3.247,.116)+.017*G(x-2.322,.536);
    // Only the very last ring closes to a point. End on a shallow dome
    // instead of flattening an entire loop down to a single line.
    const double tip=16.36-v;
    const V dome(3.208-.069*tip*tip,.269*tip*FMath::Sin(a),
                 -.9392-.044*tip*tip+.044*tip*z);
    return Mix(V(x-.129*t,y,b-.113-recess+h*(z>0?upper:.921*z)),dome,Smooth(15.58,15.957,v));
 };
 for(int j=0;j<=jawSteps;j++)for(int i=0;i<=jawArc;i++){
    double v=2.+14.36*j/jawSteps,a=(i*2./jawArc-1.)*PI;
    V p=jawPoint(v,a),edge=jawPoint(v,a+.012)-jawPoint(v,a-.012);
    V n=j==jawSteps?X:(jawPoint(v+.02,a)-jawPoint(v-.02,a))^edge;
    if(j==jawSteps)edge=Y;
    double z=FMath::Cos(a);
    V c=Mix(Deep*.69,Mix(pine,Mist,.18),Smooth(.14,.81,-z));
    c=Mix(c,Lip*.26,Smooth(.21,.49,z)*(1.-Smooth(2.87,3.12,p.X)));
    c=Mix(c,Deep*.79,Smooth(15.824,16.342,v));
    int k=P(p,n,edge,c,i/double(jawArc),v*.167,7);
    if(i&&j==jawSteps)Tri(k-jawArc-2,k,k-jawArc-1);
    else if(i&&j)Cell(k,jawArc+1);
 }
 // The tongue is bedded below the upper vault. Its median furrow and the
 // parallel palatine folds are visible all the way back on a full call.
 for(int j=0;j<=50;j++){
    const double t=j/50.;
    const double v=4.8+9.59*t, x=band(v,&Ring::x);
    const double b=band(v,&Ring::bite);
    const double w=band(v,&Ring::width)*(.392-.059*t)*
       FMath::Sqrt(FMath::Max(.001,1.-FMath::Square(Smooth(.771,1.,t))));
    for(int i=0;i<=24;i++){
       const double q=i/12.-1.;
       const double relief=.035*G(FMath::Abs(q)-.362,.38)+.024*G(q,.69);
       const double z=b-.079+relief-.064*q*q-.047*Smooth(.89,1.,t)-.013*G(q,.106);
       const V pigment=Mix(V(.087,.009,.013),V(.166,.036,.035),Smooth(.0,.72,t))*(.71+relief*3.1-.28*q*q);
       int id=P(V(x,w*q,z),Z+Y*(q*.71-.133*FMath::Sin(2.*PI*q)),Y,pigment,i/24.,t,6);
       if(i&&j)Cell(id,25);
    }
 }
 Joint=0;
 for(int row=0;row<10;row++){
    double v=7.3+.69*row;
    double x=band(v,&Ring::x), z=band(v,&Ring::bite)+.082;
    double r=band(v,&Ring::width)*.462;
    Tube({{{x,-r,z-.05},.016},{{x-.046,-r*.52,z},.031},{{x-.083,0.,z+.012},.039},
          {{x-.046,r*.52,z},.031},{{x,r,z-.05},.016}},Lip*.632,Lip*.72,6,8,3,.762);
 }
 // Obtain one bite curve in metres, independent of the spacing of skull rings.
 auto atX=[&](double x){
    double l=0.,h=double(last);
    for(int n=0;n<18;n++){
       const double mid=.5*(l+h);
       if(band(mid,&Ring::x)<x)l=mid;else h=mid;
    }
    return (l+h)*.5;
 };
 // Successive tooth sockets along one side, including the curved return
 // across the incisors. Lower teeth sit in the gaps on a second inner row.
 constexpr double station[]={1.008,1.209,1.404,1.591,1.769,1.945,2.112,
          2.286,2.455,2.664,2.882,3.034,3.15,3.223,3.242};
 constexpr double widths[]={.84,.887,.905,.915,.91,.915,.907,.911,.908,
          .934,.889,.849,.736,.477,.162};
 constexpr int teeth=UE_ARRAY_COUNT(station);
 auto mouth=[&](double x,double y,bool lower){
    const double v=atX(x), w=band(v,&Ring::width);
    const double px=x-(lower?.145*Smooth(2.378,3.243,x):0.);
    return V(px,w*y*(lower?.587-.022*G(x-1.14,.237):1.),
             band(lower?atX(px):v,&Ring::bite)+(lower?-.132:.044));
 };
 for(double side:{1.,-1.}){
   auto pt=[&](double x,double y,double z){return V(x,y*side,z);};
   Joint=0;
   // A hooked cheek with a hollow beneath it. Long facets taper into
   // the side of the muzzle instead of a rounded pad under the eye.
   Tube({{pt(-.86,.83,-.214),.33},{pt(-.16,1.012,-.101),.332},{pt(.425,1.061,-.039),.257},
       {pt(.82,.955,-.076),.181},{pt(1.275,.66,-.207),.104},{pt(1.82,.462,-.386),.027},
       {pt(2.275,.43,-.521),.002}},Deep,pine,7,16,5,.963);
   for(int row=0;row<3;++row)for(int j=0;j<6;j++){
      double t=j/5.,x=1.115-1.625*t-.086*(row&1);
      double y=.824+.487*FMath::Sin(PI*t*.813)-.065*row+.052*t;
      V mid=pt(x,y,-.025-.157*row+.359*t);
      Shield(mid,pt(-1.,.785-.98*t,.34+.05*row),pt(.67-.775*t,1.,.19-.24*row),
             .76,.135,.102,Mix(pine,Jade,.432+.135*t-.063*row),10);
   }
   // Tapered cheek membrane. The corner stays attached at both extremes.
   Joint=4;
   for(int j=0;j<=12;j++)for(int i=0;i<=18;i++){
      const double v=j/12.,u=i/18.;
      const double x=-.48+u*1.251-.171*FMath::Sin(PI*v)*u*u;
      const double plane=atX(x),w=band(plane,&Ring::width);
      const double z=band(plane,&Ring::bite);
      const double sag=FMath::Sin(PI*v);
      const V p=pt(x,w*(.718-.141*v-.092*sag+.058*u),z+.177-.356*v);
      const V color=Mix(Lip*.214,Lip*.644,G(v-.526,.393))*(1.-.307*G(u-.56,.079));
      int id=P(p,pt(.21,1.,.031),X,color,u,v,6,-1.-v);
      if(i&&j)Cell(id,19);
   }
   // Continue the staggered bite round the end of the snout, with
   // a smaller inner mandibular arcade and a long outer pair of fangs.
   for(bool lower:{false,true}){
      Joint=lower?4:0;
      auto socket=[&](int j){
         const auto center=mouth(station[j],widths[j],lower);
         return pt(center.X,center.Y,center.Z);
      };
      // Continuous soft gingiva from the cheek round to the midline.
      for(int j=0;j<teeth;j++){
         const V p=socket(j),next=j==teeth-1?V(p.X,0,p.Z):socket(j+1);
         const V prev=j?socket(j-1):p+(p-next);
         const V lastP=j>=teeth-2?V(next.X,0,next.Z):socket(j+2);
         const int n=12;
         for(int k=0;k<=4;k++){
            const double t=k/4.;
            const V s=FMath::CubicInterp(p,(next-prev)*.5,next,(lastP-p)*.5,t);
            const V f=(next-p).GetSafeNormal();
            const V e=(Z^f).GetSafeNormal();
            const V h=f^e;
            const double r=(lower?.047:.053)*(1.+.29*G(j+t-9.,.79))*(1.-.29*Smooth(11,15,j+t));
            for(int i=0;i<=n;i++){
               const double phi=2*PI*i/n;
               const V nrm=e*FMath::Cos(phi)+h*FMath::Sin(phi);
               const V v=s+nrm*r;
               const V colour=Mix(Lip*.189,Lip*.673,.51+(lower?.46:-.46)*nrm.Z);
               int id=P(v,nrm,f,colour,i/double(n),j+t,6);
               if(i&&k)Cell(id,n+1);
            }
         }
      }
      for(int j=0;j<(lower?teeth-1:teeth);++j){
         const bool fang=!lower&&j==9;
         const bool front=j>10;
         V root=lower?(socket(j)+socket(j+1))*.5:socket(j);
         if(lower&&j==teeth-2)root.Y=side*.057;
         const double size=1.-.058*FMath::Sin(1.319*j+.3);
         const double len=fang?.614:(front?(lower?.192:.181):
             lower?.181+.021*G(j-5.,1.31):.236+.044*G(j-3.,1.25))*size;
         const double r=fang?.087:(front?(lower?.033:.041):lower?.041:.048)*(.926+.074*size);
         const double sign=lower?1.:-1.;
         root.Z-=sign*.026;
         if(fang)root.Y+=side*.033;
         const V facing=pt(Smooth(11.,14.,j),1.-Smooth(11.4,14.71,j),0.).GetSafeNormal();
         const V dir=(Z*sign+facing*(fang?.198:lower?-.132:.096)).GetSafeNormal();
         const V rake=V(-1.,0.,0.)*(front?.14:fang?.318:lower?.206:.257);
         // Wide opaque neck -> subtle enamel waist -> recurved fine tip.
         Tube({{root-dir*.042,r*.89},{root,r},{root+dir*(len*.29)-rake*(len*.163),r*.959},
               {root+dir*(len*.576)+rake*(len*.018),r*.736},
               {root+dir*(len*.854)+rake*(len*.496),r*.383},
               {root+dir*len+rake*len,.0013}},V(.112,.068,.045),V(.728,.616,.422),12,fang?20:12,fang?6:3,1.079);
      }
   }
   Joint=0;
   // Inset eyes under a continuous sweeping supraorbital brow. Small
   // tapered openings put the gaze in shadow without hiding the iris.
   auto lid=[&](double q,double t){
      double opening=FMath::Pow(FMath::Max(0.,1.-q*q),.82);
      return pt(1.127-.236*q-.139*q*q+.069*(1.-t*t)*opening,FDragonEye::Center+FDragonEye::Half*q,
            FDragonEye::Line(q)+t*(t>0?.071:.118)*opening);
   };
   Joint=5;
   for(int j=0;j<=18;++j)for(int k=0;k<=42;++k){
      double q=k/21.-1.,t=j/9.-1.;
      V p=lid(q,t);
      V normal=pt(.89,.51+.41*q,.19+.51*t).GetSafeNormal();
      int id=P(p,normal,pt(-.49,.79,.21),Tip,k/42.,j/18.,3);
      if(j&&k)Cell(id,43);
   }
   Joint=7;
   for(double t:{-1.,1.})for(int j=0;j<=8;++j)for(int k=0;k<=42;++k){
      double q=k/21.-1.,u=j/8.;
      V p=lid(q,t)+pt(.015+.031*FMath::Sin(PI*u)-u*u*.083,.052*q*u,t*u*(.151-.042*q*q));
      V normal=pt(.97,.61+.41*q,t*(.19+u*.42));
      V c=Mix(Dark*.18,t>0?Deep:pine,Smooth(.19,.781,u));
      if(t<0.)c=Mix(c,Mix(Horn,Gold,.37),.64*G(u-.281,.092)*Smooth(-1.,.12,q));
      int id=P(p,normal,pt(-.49,.79,.21),c,k/42.,u*.29,8,-FMath::Square(1.-u));
      if(j&&k)Cell(id,43);
   }
   Joint=0;
   // Dark lacrimal socket and a tapering, swept rear canthus.
   Tube({{pt(1.279,.427,.276),.012},{pt(1.231,.566,.264),.026},{pt(1.181,.656,.243),.009}},Deep*.76,Dark,15,11,5);
   Tube({{pt(.927,1.069,.464),.034},{pt(.761,1.196,.541),.032},
         {pt(.517,1.342,.726),.022},{pt(.193,1.568,.952),.002}},Dark,Deep,15,10,5);
   // High cheekbone and recessed lower canthus. The ochre line is
   // intermittent so the lower edge does not read as a second eyebrow.
   Tube({{pt(1.213,.484,.234),.031},{pt(1.137,.664,.165),.066},{pt(1.011,.934,.186),.132},
        {pt(.788,1.181,.326),.143},{pt(.369,1.361,.538),.096},{pt(-.143,1.643,.881),.002}},
        pine*.62,Mix(iron,Sea,.087),7,14,5,.768);
   Tube({{pt(1.171,.609,.196),.003},{pt(1.124,.745,.186),.012},{pt(1.039,.919,.213),.016},
        {pt(.807,1.228,.38),.021},{pt(.287,1.48,.765),.002}},Horn*.55,Tip*.67,1,9,5);
   Tube({{pt(1.411,.348,.376),.052},{pt(1.291,.508,.396),.112},{pt(1.091,.786,.585),.169},
        {pt(.767,1.074,.776),.206},{pt(.198,1.339,1.103),.182},{pt(-.328,1.582,1.46),.099},
        {pt(-.963,1.869,1.695),.006}},Deep*.79,iron,8,18,5,.893);
   Tube({{pt(1.286,.497,.347),.009},{pt(1.164,.715,.411),.024},
         {pt(1.079,.916,.519),.021},{pt(.863,1.111,.651),.019},
         {pt(.349,1.393,.988),.017},{pt(.044,1.522,1.214),.002}},Horn*.53,Tip*.81,1,10,5);
   for(int k=0;k<5;k++){
       double u=k/4.;
       V p=pt(1.32-1.14*u,.451+.99*u,.411+.628*u+.26*u*u);
       Shield(p,pt(-.81,.977-.58*u,.74+.32*u),pt(.83-.35*u,.619,.36),
          .59+.157*u,.115+.058*u,.115,Mix(pine,iron,u*.57),10);
   }
   // An uninterrupted ridge from the inner corner to the nasal wing.
   Tube({{pt(1.073,.537,.318),.059},{pt(1.421,.462,.185),.088},{pt(1.747,.404,.054),.079},
       {pt(2.222,.374,-.111),.064},{pt(2.666,.378,-.199),.049},{pt(2.907,.393,-.232),.006}},pine,iron*.82,7,13,4,.73);
   Joint=6;
   Tube({{pt(-.387,.885,.264),.242},{pt(-.86,1.376,.446),.269},{pt(-1.4,1.803,.781),.186},
      {pt(-1.893,2.153,1.344),.006}},pine,Deep,2,15,4,.44);
   Tube({{pt(-.531,1.161,-.186),.161},{pt(-.858,1.462,-.103),.155},
      {pt(-1.354,1.789,.098),.079},{pt(-1.876,1.982,.539),.002}},Horn*.42,Tip,1,12,5);
   Joint=0;
   Tube({{pt(-.214,1.032,-.542),.143},{pt(-.729,1.345,-.68),.117},
      {pt(-1.416,1.693,-.49),.004}},Horn*.58,Cream,1,12,4);
 }
}

void FArtist::Crown(){
 Bone=0;Joint=0;
 const V slate(.049,.088,.115),smoke(.19,.282,.313);
 // One continuous sculpture per side. The sampled carving survives in silhouette,
 // shadow and reflection; the two channels only control the sheen of the keratin.
 #include "DragonAntler.inl"
 for(int s:{-1,1}){
    auto v=[&](double x,double y,double z){return V(x,s*y,z);};
    Joint=0;
    auto addCrown=[&](const auto& points,const auto& faces){
       const int32 first=D.Scales.Bind.Num();
       for(const FAntlerSample& m:points){
          const V p=V(m.Xp,m.Yp,m.Zp)/8000.;
          const V n=V(m.Nx,m.Ny,m.Nz)/32000.;
          const V tangent=FMath::Abs(n.X)<.91?X:Z;
          P(p,n,tangent,V(m.Cr,m.Cg,m.Cb)/255.,m.Relief/255.,m.Age/255.,11);
       }
       // Preserve winding even on the steep return beneath a brow tine.
       for(int32 i=0;i<int32(sizeof(faces)/sizeof(faces[0]));i+=3){
          D.Scales.Indices.Add(first+faces[i]);
          D.Scales.Indices.Add(first+faces[i+2]);
          D.Scales.Indices.Add(first+faces[i+1]);
       }
    };
    if(s>0)addCrown(CarvingR,FacetsR);else addCrown(CarvingL,FacetsL);
    // Swept pinna behind the temple. The rolled upper helix catches
    // the sun while a deep hollow and a smaller fold face forward.
    for(int j=0;j<=26;j++)for(int i=0;i<=18;i++){
       auto auricle=[&](double t,double phi){
          const double q=FMath::Cos(phi),b=FMath::Sin(phi);
          const double taper=FMath::Pow(FMath::Max(.0001,FMath::Sin(PI*(.118+.882*Sat(t)))),.799);
          const double w=taper*(.312-.11*t)+.001;
          const V path=v(-.431-2.049*t, .921+2.162*t-.35*FMath::Sin(PI*t),.563+1.761*t+.096*FMath::Sin(5.81*t));
          const V vertical=v(.324,-.425,.831);
          const V face=v(.677,.733,.071);
          const double raise=.146*b-.073*G(q,.52)*Smooth(-.08,.76,b)+.057*G(q-.751,.23)*Smooth(-.15,.36,b);
          return path+vertical*(q*w)+face*(taper*raise);
       };
       const double t=j/26.,phi=2.*PI*i/18.;
       const V edge=auricle(t,phi+.01)-auricle(t,phi-.01);
       const V axis=auricle(t+.01,phi)-auricle(t-.01,phi);
       const V n=(edge^axis)*s;
       const double l=FMath::Cos(phi);
       const double rim=Smooth(.57,.996,l);
       V col=Mix(Deep*.47,Mix(Deep,Gold,.363),rim);
       col=Mix(col,Sea,.519*Smooth(.721,.974,t));
       int id=P(auricle(t,phi),n,edge,col,i/18.,t,7);
       if(i&&j)Cell(id,19);
    }
    // The vibrissa grows through a short fleshy sheath.
    Oval(v(2.759,.508,-.521),V(.136,.091,.092),Deep*.868,7,20,FRotator(18.,s*17.,0.));
    Tube({{v(2.424,.469,-.534),.034},{v(2.637,.517,-.499),.064},
        {v(2.742,.53,-.496),.074},{v(2.797,.591,-.485),.047}},
        Deep,Mix(Sea,Tip,.33),7,12,5);
    // Sweeping gold-tipped white whiskers grow down from the lip and
    // curl once in the air. UV.y is the bend coordinate along both sides.
    Joint=FCloudDragon::LongWhisker;
    Tube({{v(2.718,.417,-.557),.061},{v(2.923,.713,-.442),.037},{v(2.92,1.173,-.194),.032},
        {v(2.636,1.911,.232),.027},{v(2.241,2.59,.498+s*.082),.024},{v(1.527,3.219,.472+s*.13),.021},
        {v(.41,3.819,-.14),.019},{v(-.907,3.973,-1.101),.017},{v(-2.81,3.517,-1.765),.014},
        {v(-4.672,3.036,-1.301),.011},{v(-6.718,3.421,-.69),.008},{v(-8.713,3.687,-1.109),.001}},
        Cream*.57,Pearl,1,12,7);
    Joint=1;
    Tube({{v(2.484,.373,-.464),.028},{v(2.045,.752,-.416),.018},{v(1.345,1.206,-.355),.013},
        {v(.511,1.579,-.584),.011},{v(-.627,1.915,-.926),.007},{v(-2.914,2.514,-.562),.001}},Cream*.47,Tip,1,8,6,1.,.234);
    V front=v(.84,.55,.12);
    Joint=0;
    // The pale eyebrows start together on the bridge, break high at
    // the temple, then turn back around the antlers in separate locks.
    Lock(v(1.397,.362,.496),v(1.313,.841,.45),v(.337,1.355,1.074),
         v(-1.191,2.697,1.741),front,.114,slate,Mix(Pearl,Mist,.16),.094,41);
    Lock(v(1.181,.394,.547),v(1.279,.886,.857),v(.489,.897,1.477),
         v(-.821,1.546,2.047),front,.158,smoke*.44,Mist,.061,38);
    Lock(v(1.055,.697,.594),v(1.149,1.331,.821),v(-.545,1.731,1.186),
         v(-1.844,2.838,1.624),front,.165,smoke*.74,Mix(Pearl,Shell,.31)*.9,.169,39);
    Lock(v(.613,1.137,.786),v(-.117,1.742,1.355),v(-1.026,1.739,1.574),
         v(-2.756,2.812,2.143),front,.187,slate,Pearl*.82,.174,43);
    Lock(v(.341,1.169,.368),v(.148,1.831,.612),v(-1.622,1.908,1.682),
         v(-3.533,3.229,1.307),front,.289,slate,Mix(smoke,Mist,.58),.222,47);
    // Lift the sweeps off the cheek, exposing the angle of the jaw.
    for(int i=0;i<5;i++){
       double q=i/4.;
       V shade=i%2?Mink:slate;
       V tilt=v(.76,.54,.26-.47*q);
       double wav=.31*FMath::Sin(14.*q+.51*s);
       Lock(v(.458-.75*q,1.19,.235-.795*q),v(.08-.75*q,1.887-.27*q,.251-.838*q+wav),
            v(-1.81,2.128-.25*q,1.479-2.74*q-wav),v(-3.61-1.92*q,3.16-1.39*q+wav,1.341-2.95*q+wav),
            tilt,.218+.083*q,shade,Mix(Pearl,Mist,.54+.4*q)*.89,.286,37);
    }
    Lock(v(.953,.898,-.31),v(.762,1.391,-.394),v(-.887,1.737,-.985),
         v(-3.829,2.788,-.113),front,.176,smoke*.48,Mix(Mist,Pearl,.64),.196,44);
    Lock(v(.131,.147,1.177),v(-.361,.155,1.693),v(-1.913,.249,2.124),
         v(-3.148,.772,1.791),front,.18,slate,smoke*1.097,.153,28);
    // A swept outward tuft at the corner of the mouth marks the muscle
    // under the long whisker without covering the cheekbone or the eye.
    Lock(v(1.943,.473,-.513),v(1.449,.886,-.576),v(.119,1.667,-.821),
         v(-1.672,2.379,-.636),v(.513,.797,-.126),.076,Deep,Mix(Mist,Shell,.681),.147,20);
    // Thin guard hairs draw a broken silver line around the orbit.
    for(int k=0;k<15;k++){
       double f=(k+Rand(.1,.9))/15.,h=Rand(.106,.43);
       V a=v(1.335-.589*f,.378+.567*f,.49+.229*f+h*.17);
       Hair(a,a+v(.133,.615,.176+h),v(.287,1.276+h,.83+h*1.67),
          v(-Rand(.881,1.717),2.16+.594*f,1.56+h*1.42),
          Rand(.013,.025),k%5?Mist:Tip,k%3?Pearl*.936:Shell*.81,.098,front,22);
    }
    // Break the chin tuft into a hooked central pair, shorter outer
    // flames and two fine splinters. Keep the jaw silhouette legible.
    Joint=4;
    Lock(v(2.751,.087,-.993),v(3.073,.095,-1.639),
         v(2.417,.433,-2.734),v(.764,.182,-3.036+.107*s),
         v(.909,.365,-.127),.214,slate,Mix(Mist,Pearl,.703),.242,38);
    Lock(v(2.622,.142,-.956),v(2.864,.233,-1.692),
         v(1.817,.387,-2.257),v(-.423,.552,-2.393+.132*s),
         v(.872,.454,-.074),.147,Mink,Mix(Mist,Pearl,.577),.252,31);
    Lock(v(2.564,.197,-.971),v(2.571,.391,-1.611),
         v(1.529,.714,-2.367),v(-.375,.889,-1.776),
         v(.769,.55,-.112),.121,Mink,Mix(Mist,Shell,.489),.267,27);
    Lock(v(2.739,.143,-1.041),v(3.211,.172,-1.964),
         v(2.192,.571,-2.988),v(.369,.319,-3.321+.192*s),
         v(.744,.637,-.118),.072,slate,Pearl*.74,.327,16);
    Lock(v(1.051,.448,-.806),v(.844,.763,-1.319),v(-1.152,1.218,-1.798),
         v(-2.836,1.437,-1.388),front,.156,slate,Mix(Mist,Shell,.47),.302,22);
 }
 // A low, parted, receding crest, with every strand rooted below the
 // occipital scales. Blue underlocks sit against the bright flanks.
 Bone=-1;Joint=1;
 for(int i=0;i<18;i++){
    double u=i/17.,s=.227+u*4.48;
    double a=(i%2?-1.:1.)*(.373+.264*FMath::Sin(2.363*i)+Rand(-.071,.117)),h=1.-.661*u;
    V n=Rad(a),root=-X*s+n*Radius(s)*.878;
    V wind=Y*((i%2?-.39:.39)*h);
    const double high=1.16+.37*FMath::Cos(i*2.135);
    Lock(root,root-X*(.713*h)+n*(high*.471*h),
         root-X*(2.34*h)+n*(high*1.24*h)+wind*1.69,
         root-X*(4.83*h+.879)+n*(.849*h)+wind*1.64+Y*Rand(-.22,.22),
         (n+X*.62).GetSafeNormal(),.296*h+.062,slate,Mix(Mist,Pearl,Rand(.08,.66))*.876,.253,21);
 }
 Bone=0;
 for(double side:{-1.,1.}){
    // Brush the dorsal whorl back between the branches of the crown.
    auto crest=[&](double x,double y,double z){return V(x,side*y,z);};
    const V f=crest(.72,.019,.67);
    Lock(crest(.394,.128,1.096),crest(-.03,.408,1.62),
         crest(-1.013,.419,2.167),crest(-3.526,1.117,1.84),f,.195,slate,Mix(Mink,Mist,.743),.144,29);
    Lock(crest(.129,.02,1.267),crest(-.53,.07,1.681),
         crest(-1.471,.06,2.619),crest(-3.886,.549,2.548),f,.168,Mink,Mix(Mist,Pearl,.316),.174,24);
 }
 Joint=0;
}
void FArtist::Leg(double s,bool fore){
 Bone=fore?6.50:FCloudDragon::Hind;Joint=fore?2:3;
 auto v=[&](double x,double y,double z){return V(-Bone+x,s*y,z);};
 auto m=[&](double x,double y,double z){return V(x,s*y,z);};
 const int hand=(fore?0:2)+(s>0.?1:0);
 const V shoulder=v(0,.56,-.26),elbow=v(fore?-.857:.83,1.404,-1.04);
 const V wrist=v(fore?.037:-.49,1.683,-2.054),outer=Y*s;
 const V bicep=Mix(shoulder,elbow,.493)+m(fore?.043:-.043,.075,.039);
 const V forearm=Mix(elbow,wrist,.37)+m(.012,.056,-.01);
 const V carpus=Mix(elbow,wrist,.82);
 const V slate=Mix(Deep,Azure,.61),green=Mix(Mink,Sea,.24);
 // Deltoid, triceps, olecranon, forearm and carpus form one swept skin.
 // Evaluate the same curved envelope for its mantle of overlapping scutes.
 const Knot bones[]={
   {shoulder-Z*.013,fore?.412:.434},
   {Mix(shoulder,bicep,.537)+outer*.022,fore?.511:.521},
   {bicep,fore?.472:.483},
   {Mix(bicep,elbow,.639)+outer*.047,fore?.381:.389},
   {elbow,.346},{forearm,.322},{carpus,.222},{wrist,.196},
   {wrist+m(.052,.016,-.169),.188}};
 constexpr int lastBone=UE_ARRAY_COUNT(bones)-1;
 auto sample=[&](double f){
    f=FMath::Clamp(f,0.,double(lastBone));
    const int i=FMath::Min(int(f),lastBone-1),l=FMath::Max(0,i-1),h=FMath::Min(i+2,lastBone);
    const Knot& a=bones[i];const Knot& b=bones[i+1];
    const V p=FMath::CubicInterp(a.Point,(b.Point-bones[l].Point)*.5,
                               b.Point,(bones[h].Point-a.Point)*.5,f-i);
    const double r=FMath::CubicInterp(a.Width,(b.Width-bones[l].Width)*.5,
                               b.Width,(bones[h].Width-a.Width)*.5,f-i);
    return Knot{p,r};
 };
 auto limb=[&](double t,double a,V& n,V& tan){
    Knot b=sample(t),b1=sample(t+.013),b0=sample(t-.013);
    V axis=(b1.Point-b0.Point).GetSafeNormal(1.e-9,-Z);
    V f=(outer-axis*(axis|outer)).GetSafeNormal(1.e-9,outer);
    V edge=(axis^f).GetSafeNormal();
    double l=FMath::Sin(a),g=FMath::Cos(a);
    V outward=f*g+edge*l;
    double radius=b.Width*(1.+.037*G(t-2.12,1.11)*FMath::Cos(a*3.)
                +.039*G(t-5.34,.87)*FMath::Cos(4.*a+.53*t));
    double slope=(b1.Width-b0.Width)/FMath::Max(.001,(b1.Point-b0.Point).Size());
    n=(outward-axis*slope).GetSafeNormal();
    tan=edge*g-f*l;
    return b.Point+outward*radius;
 };
 constexpr int rings=48,sides=28;
 for(int j=0;j<=rings;j++)for(int k=0;k<=sides;k++){
    const double t=lastBone*(double(j)/rings),theta=2.*PI*k/sides;
    V n,tan;
    V p=limb(t,theta,n,tan);
    const double bright=.471+.46*FMath::Cos(theta);
    V col=Mix(Deep,Mix(Jade,Sea,.151),.192+.627*bright)*(.774+.195*G(t-4.,1.842));
    int id=P(p,n,tan,col,k/double(sides),t*.273,8);
    if(j&&k)Cell(id,sides+1);
 }
 // Shorter plates at the flexure. The soft inside of the elbow is bare.
 // Each scale wraps the limb in its own cross-section, including the rim.
 for(int row=0;row<15;row++)for(int col=-3;col<=3;col++){
    const double t0=.662+.452*row+.202*(col&1);
    const double a0=col*.514+.039*FMath::Sin(row*.64);
    const double shrink=1.-.331*G(t0-3.92,.65);
    const double span=(row==14?.551:.65)*shrink;
    const V hue=Mix(V(.014,.091,.091),V(.023,.158,.141),.476+.256*Smooth(.7,2.42,t0)+.095*FMath::Sin(row*1.39+col));
    V tint=Mix(hue,Sea,.034*G(col,1.133)+.019*G(t0-2.03,1.461));
    for(int j=0;j<=5;j++)for(int k=0;k<=6;k++){
       double u=j/5.,acrossScale=k/3.-1.;
       double t=t0+span*(u-.164*acrossScale*acrossScale);
       double ang=a0+.331*acrossScale*(.794+.34*FMath::Sin(3.43*u)-.141*u);
       V n,tan;
       V p=limb(t,ang,n,tan);
       const double crown=FMath::Sin(2.41*u)*.063+.019*u+.012-.059*acrossScale*acrossScale-.049*Smooth(.84,1.,u);
       p+=n*(crown*sample(t).Width*1.61);
       V normal=n+tan*(acrossScale*.316)+(n^tan)*(.22-.44*u);
       const V pigment=tint*(.691+.317*Smooth(.0,.61,u)-.113*acrossScale*acrossScale);
       int id=P(p,normal,tan,pigment,.5+acrossScale*.5,u,0);
       if(j&&k)Cell(id,7);
    }
 }
 // The leading fold sits under the outer row of the breast scales.
 for(double side:{-1.,1.}){
   const double turn=fore?1.:-1.;
   Tube({{shoulder+m(turn*.29,.094,.32),.121},
         {bicep+m(turn*side*.156,.266,.134),.124},
         {elbow+m(turn*side*.121,.158,.054),.073},
         {forearm+m(turn*side*.117,.116,.004),.009}},Deep,Jade*.73,8,10,5,.701);
 }
 // Fan the large lateral scales from the shoulder into the flank.
 // The root is carried by the body while the tips ride the deltoid.
 for(int j=0;j<3;j++)for(int k=0;k<4;k++){
    const double lane=(k-1.5)/1.5;
    const double t=.37+j*.529+.22*(k&1);
    const double angle=lane*.92+(fore?-.11:.11);
    V n,tan,surface=limb(t,angle,n,tan);
    V axis=sample(t+.125).Point-sample(t-.125).Point;
    V flow=axis.GetSafeNormal()+m(-.317,.023,.191)+tan*lane*.217;
    Shield(surface+n*.033,flow,n,.548-.065*j,.179-.011*j,.064,
        Mix(Deep,Jade,.648-.091*lane*lane),10);
 }
 // Two bone spurs frame the outer carpal ridge. Shorter streamers
 // leave the fine tendons and the silhouettes of the hooks visible.
 Joint=FDragonDigit::Carpal+hand;
 for(int i=0;i<2;i++){
    V base=Mix(elbow,wrist,.318+i*.316)+outer*(.213-.011*i);
    double size=(fore?1.:.817)*(1.-.27*i);
    Tube({{base,.117*size},{base+m(-.151,.163,.008)*size,.11*size},
          {base+m(-.474,.367,.044)*size,.059*size},{base+m(-.72,.519,.214)*size,.004}},
          Deep,Tip*.83,1,13,4,1.08);
    Lock(base,base+m(-.517,.287,.287)*size,base+m(-1.096,.42,-.206)*size,
         base+m(-1.858,.639,.652-.732*i)*size,m(.21,.97,.26),.125,slate,Mix(Mist,Pearl,.542),.159,24);
 }
 Joint=FDragonDigit::Palm+hand;
 const V palm=wrist+m(.036,.012,-.173);
 const V hide=Mix(Deep,Horn,.24),pad=Mix(Deep,Horn,.365);
 // Fleshy palm with a high carpal ridge. A distinct heel and five
 // digital cushions form a single bearing plane on flat ground.
 Oval(palm,V(.379,.392,.201),slate*.71,8,24,FRotator(3.,s*6.,0.));
 // Bury the ridge's first ring in the wrist. The final short row of
 // carpal scutes overlaps its transition into the spreading palm.
 Tube({{wrist+Z*.068,.093},{wrist,.192},{palm+m(.073,.012,.052),.275},
       {palm+m(.212,.02,.018),.191}},slate,green*.78,8,16,3,.76);
 Oval(wrist+m(-.016,0,-.334),V(.30,.316,.132),hide,2,22);
 for(int j=-1;j<=1;j++)
    Oval(wrist+m(.035+.028*(j==0),.151*j,-.381),V(.238,.119,.085),pad,2,12,FRotator(0.,j*s*17.,0.));
 for(int row=0;row<4;row++)for(int col=-2;col<=2;col++){
    double x=-.178+.122*row+.044*(col&1),y=.129*col;
    double z=.201*FMath::Sqrt(FMath::Max(.016,1.-FMath::Square(x/.39)-FMath::Square(y/.406)));
    V n=m(x*1.52,y*2.23,1.).GetSafeNormal();
    Shield(palm+m(x,y,z),m(1.,y*.82,-x*.65),n,.249,.096,.052,
           Mix(Azure,Jade,.272+.159*row-.02*col)*.79);
 }
 for(int i=0;i<FDragonDigit::Count;i++){
    const auto digit=FDragonDigit::Bind(s,fore,i);
    const V a=wrist+digit.Root,b=wrist+digit.Hinge,c=wrist+digit.Socket,f=digit.Along;
    const V across=Z^f;
    const double r=digit.Width;
    Joint=FDragonDigit::Palm+hand;
    Tube({{wrist+Z*.184,.045},{Mix(wrist,a,.45)+Z*.154,.049},{a+Z*(r*.81),.056},
       {a+f*.073+Z*(r*.601),.039}},slate*.43,Mix(Sea,Tip,.12),8,9,3,.81);
    Joint=FDragonDigit::First+hand*FDragonDigit::Count+i;
    const V p1=Mix(a,b,.48)+Z*.013,p2=Mix(b,c,.53)+Z*.012;
    Tube({{a-f*.154,r*.74},{a,r*1.096},{p1,r*.903},{b,r*1.096},
          {p2,r*.748},{c,r*.954},{c+f*.075,r*.57}},slate*.57,green*.55,8,16,4,.954);
    Oval(c-Z*(r*.729)-f*(r*.17),V(1.26*r,r*.949,r*.731),pad*.81,2,16,f.Rotation());
    Oval(b-Z*(r*.686),V(1.19*r,r*.91,r*.529),hide,2,14,f.Rotation());
    // A tendon runs through two pinched waists between larger knots.
    // Transverse overlapping shields on top, small granular flanks.
    for(int side:{-1,1}){
       V edge=side*across*r;
       Tube({{a+edge*.827,.037},{p1+edge*.738,.022},{b+edge*1.034,.032},
            {p2+edge*.652,.019},{c+edge*.896,.034}},Deep*.5,Mix(Sea,Horn,.27),8,7,3,.79);
    }
    for(int j=0;j<7;j++){
       double u=(j+.15)/7.;
       V p=u<.5?Mix(a,b,u*2.):Mix(b,c,u*2.-1.);
       const V dir=(u<.5?b-a:c-b).GetSafeNormal();
       const double bump=G(u-.50,.113)+.75*G(u,.103)+.78*G(u-1.,.123);
       const double depth=r*(.822+.189*bump);
       const double pitch=(c-a).Size()*.207;
       V n=(dir^across).GetSafeNormal();
       for(int side:{-1,1}){
          V e=.46*n+across*(side*.888);
          Shield(p+e*depth*.928+dir*.02,dir,e,pitch,r*.537,.025,Mix(Mink,Jade,.46)*.65);
       }
       V shade=Mix(Mix(Azure,Jade,.53),Mix(Sea,Tip,.19),.31*bump+.12*u);
       Shield(p+n*depth*.898,dir,n,pitch+.038,r*(.811+.137*bump),.036+.012*bump,shade*.84);
    }
    // The extensor plate runs over the crown, not into the nail.
    Shield(b+Z*(r*1.019),f,Z,.239,r*.814,.042,Mix(Jade,Sea,.46));
    const V ridge=c+Z*.015;
    const int firstHorn=D.Scales.Bind.Num();
    Tube({{c-f*.098,.862*r},{ridge,1.002*r},{ridge+f*.059,.983*r},
          {ridge+f*.098-Z*.002,.811*r}},Mix(Deep,Sea,.301),Mix(Deep,Horn,.22)*.46,8,20,4,.973);
    // A high, laterally compressed dorsal keel, concave cutting edge
    // and returning needle point. The inside talons are the deepest.
    auto hook=[&](double u){return wrist+digit.Nail(u);};
    for(int row=0;row<=29;row++){
       double u=row/29.;
       V along=(hook(u+.001)-hook(u-.001)).GetSafeNormal();
       V top=along^across;
       double radius=r*(.905-.697*u-.205*u*u);
       for(int k=0;k<=20;k++){
          double angle=k*PI/10.,x=FMath::Sin(angle),y=FMath::Cos(angle);
          double keel=G(x,.198)*Smooth(.35,.93,y);
          double fluting=1.+.026*FMath::Cos(angle*6.+u*3.56)+.019*G(u-.149,.053);
          V p=hook(u)+(across*(x*(.739+.091*y))+top*(y*1.024+.127*keel))*(fluting*radius);
          V n=across*(x*(1.33+.083*keel))+top*(y-.081)+along*(.099+.12*u+.043*G(u-.18,.04));
          V color=Mix(V(.026,.033,.036),V(.283,.176,.102),Smooth(.071,.655,u));
          color=Mix(color,Mix(Shell,Pearl,.386),.192*keel+.86*Smooth(.319,.951,u)+.146*Smooth(.54,.99,-y));
          color*=.977+.023*FMath::Sin(angle*6.+u*12.);
          int id=P(p,n,across*y-top*x,color,k/20.,u,13);
          if(k&&row)Cell(id,21);
       }
    }
    // Do not infer this weight from X. The end of a curved nail comes
    // back toward the knuckle and must rotate rigidly with its bed.
    for(int j=firstHorn;j<D.Scales.Bind.Num();j++)D.Scales.Bind[j].Motion=-1.f;
 }
 Joint=0;
}
}
double FCloudDragon::SectionRadius(double metres){return Radius(metres);}
void FCloudDragon::Construct(){
 FArtist artist{*this};
 artist.Body();
 const int32 faceBegin=Scales.Bind.Num(),beardBegin=Silk.Bind.Num();
 artist.Face();artist.Crown();
 artist.RefineProfile(Scales,faceBegin);artist.RefineProfile(Silk,beardBegin);
 for(double sign:{-1.,1.}){artist.Leg(sign,true);artist.Leg(sign,false);}
 for(auto* group:{&Scales,&Silk}){
   int count=group->Bind.Num();
   group->Position.SetNumUninitialized(count);group->Normal.SetNumUninitialized(count);group->Tangent.SetNum(count);
 }
}
}
