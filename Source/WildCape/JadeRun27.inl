// River-margin assemblages share the opaque aquatic batch. No ticking
// actors, particle systems or per-animal material instances on the headset.
namespace River27 {
using P3=FVector;
using C=FLinearColor;
constexpr double Tau=UE_DOUBLE_PI*2.;
struct FReach {
 FPatch& Tile;
 FBrush& B;
 FRandomStream Stream;
 int Crabs=0,Meadows=0;
 explicit FReach(FPatch& p,int seed):Tile(p),B(p.Batch),Stream(seed){}
 double Rand(double lo=0.,double hi=1.){return lo+(hi-lo)*Stream.FRand();}
 // Carapaces and pebbles are closed at both poles. The slight pinching
 // at the rear and scalloped flanks are only used for the crab shell.
 void Dome(P3 p,P3 x,P3 y,P3 z,C base,C crest,int n=8,int layers=3,double shell=0.){
    const int anchor=V(B,p-z,base*.46f);
    for(int j=1;j<=layers;++j){
       const double ang=UE_DOUBLE_PI*(double(j)/(layers+1)-.5);
       const double h=FMath::Sin(ang),s=FMath::Cos(ang);
       for(int i=0;i<n;++i){
          const double a=Tau*i/n,co=FMath::Cos(a),si=FMath::Sin(a);
          const double flap=1.+shell*(.128*co+.075*FMath::Cos(a*6.));
          const P3 at=p+s*(x*co+y*(si*flap))+h*z;
          C coat=Blend(base,crest,.27+.71*h+.19*FMath::Sin(2.*a));
          const double shine=.76+.21*h+.13*FMath::Cos(a+.64);
          int k=V(B,at,coat*float(shine));
          const int t=i+1==n?k-n+1:k+1;
          if(j>1)B.Quad(k-n,t-n,t,k);else B.Tri(anchor,t,k);
       }
    }
    const int head=V(B,p+z,crest*1.08f);
    for(int i=0;i<n;++i)B.Tri(head,head-n+i,head-n+(i+1)%n);
 }
 void Crab(P3 p,double scale,double a){
    const int first=B.P.Num();
    const P3 x=Dir(a)*scale,y=(Z^x),up=Z*scale;
    const auto at=[&](double f,double s,double h){return p+x*f+y*s+up*h;};
    const C red=Blend(Paint(0xa13419),Paint(0xe86731),Rand());
    const C back=Blend(Paint(0x50231e),Paint(0x99452c),Rand());
    const C ivory=Paint(0xffcb8a),bronze=Blend(red,ivory,.22);
    const int animal=Stream.RandRange(5,115);
    // UV0 is constant on the body. Opposite legs follow alternating phases.
    auto tag=[&](int k,double phase){
       for(;k<B.UV.Num();++k)B.UV[k]={2.55+.002*animal,phase};
    };
    auto pin=[&](P3 b,P3 e,double w,double r,C col,int sides=4,double gait=0.){
       const int begin=B.P.Num();
       B.Frustum(b,e,w*scale,r*scale,col,sides);
       tag(begin,gait);
    };
    Dome(at(.0,.0,.325),.433*x,.56*y,.223*up,back,red,14,4,1.);
    Dome(at(.106,.0,.233),.391*x,.416*y,.128*up,Paint(0x784131),bronze,9);
    tag(first,0.);
    for(int s:{-1,1}){
       for(int i=0;i<4;++i){
          double f=.23-.166*i,t=.54-.371*i;
          auto hip=at(f,.29*s,.292),knee=at(.61*t,s*(.78+.034*i),.47-.028*i);
          auto ankle=at(t*.89,s*(.915+.083*FMath::Sin(double(i))),.166);
          auto toe=at(t*1.16,s*(1.112-.026*i),.0);
          toe.Z=Receiver(toe.X,toe.Y)-.018;
          const double gait=(i%2?1.:-1.)*s;
          pin(hip,knee,.078,.055,red,4,.0);
          pin(knee,ankle,.057,.038,bronze,4,gait*.47);
          pin(ankle,toe,.038,.008,ivory,3,gait);
       }
       int head=B.P.Num();
       P3 eye=at(.426,.196*s,.491);
       pin(at(.32,.179*s,.346),eye,.066,.041,bronze);
       Dome(eye,.061*x,.064*y,.069*up,Paint(0x120a11),Paint(0x282720),6,2);
       for(int k=0;k<3;++k){
          const double dy=.129+.038*k;
          Dome(at(-.13+.112*k,s*dy,.524),.032*x,.043*y,.015*up,back,bronze,4,2);
       }
       tag(head,0.);
       auto elbow=at(.464,.739*s,.296),wrist=at(.701,.666*s,.463);
       pin(at(.31,.3*s,.269),elbow,.104,.082,red,5);
       pin(elbow,wrist,.092,.12,red,5);
       int claw=B.P.Num();
       Dome(wrist,.181*x,.154*y,.146*up,red,bronze,8,3);
       tag(claw,0.);
       auto end=at(.993,.313*s,.487),tip=at(1.057,.493*s,.649);
       pin(wrist,at(.804,.474*s,.438),.106,.063,red,5);
       pin(at(.804,.474*s,.438),end,.065,.014,ivory,5);
       pin(wrist,at(.915,.651*s,.613),.083,.067,bronze,5,s*1.37);
       pin(at(.915,.651*s,.613),tip,.067,.015,ivory,5,s*1.37);
    }
    ++Crabs;
 }
 void Grass(P3 foot,double len,double rot,bool bronze){
    const auto axis=Dir(rot),side=Z^axis;
    const C base=Paint(0x16423b);
    const C fresh=bronze?Paint(0xd6a14c):Blend(Paint(0x58b687),Paint(0xbdd452),Rand());
    // Each blade is folded along a curved midrib. The current runs
    // downstream, even where the leaves themselves fan toward the bank.
    for(int i=0;i<9;++i){
       const double a=Rand(-1.,1.),tilt=Rand(.16,.45),k=Rand(.63,1.1),offset=Rand(0.,Tau);
       const double h=k*len,w=Rand(.023,.047)*len;
       const P3 root=foot+side*(a*.695)+axis*Rand(-.47,.47);
       for(int j=0;j<=7;++j){
          double t=j/7.,arc=t*t,turn=offset+t*2.64+.36*FMath::Sin(t*6.);
          P3 c=root+h*(Z*(t-.191*arc*t)+axis*(.15*t+tilt*arc)+side*(a*.352*t+.046*t*FMath::Sin(t*7.+offset)));
          P3 f=(side*FMath::Cos(turn)+axis*FMath::Sin(turn)+Z*(.136*t))*(w*(.018+.985*FMath::Sin(.42+2.719*t)));
          C leaf=Blend(base,fresh,t*.98)*float(.67+.28*k+.116*FMath::Cos(t*6.+offset));
          int v=V(B,c-f,leaf*.71f,1.93,t*4.6);
          V(B,c+(Z^f)*.31,leaf*1.16f,1.93,t*4.6);
          V(B,c+f,leaf*.86f,1.93,t*4.6);
          if(j){B.Quad(v-3,v-2,v+1,v);B.Quad(v-2,v-1,v+2,v+1);}
       }
       ++Tile.Fronds;
    }
    ++Meadows;
 }
 void Moss(P3 p,double size,double a){
    const P3 along=Dir(a)*size,across=(Z^along)*Rand(.54,.88);
    const double height=size*Rand(.36,.67);
    const C olive=Blend(Paint(0x437533),Paint(0x8eac47),Rand());
    const C grey=Blend(Paint(0x545341),Paint(0x736152),Rand());
    const int k=B.P.Num();
    // A broken line of growth over the sunlit crown, not a duplicate
    // shell floating above it. Keep a wet reddish band at the waterline.
    constexpr int sides=12;
    const double radial[5]={.81,1.,.924,.765,.408};
    const double level[5]={-.66,.06,.51,.74,.914};
    for(int j=0;j<5;++j)for(int i=0;i<sides;++i){
       double t=Tau*i/sides;
       const double ridge=.93+.12*FMath::Cos(a+t*3.)+Rand(-.054,.054);
       double h=level[j]+.093*FMath::Sin(t*2.+a)+Rand(-.047,.052);
       const P3 at=p+radial[j]*ridge*(along*FMath::Cos(t)+across*FMath::Sin(t))+Z*(h*height);
       const double moss=FMath::SmoothStep(.48,.76,h+.211*FMath::Sin(t*3.+a)+.147*FMath::Sin(t-a));
       const C tint=Blend(grey,olive,moss)*float(.53+.5*h+.24*FMath::Sin(t));
       int v=V(B,at,tint,.014+moss*.061);
       const int q=i==sides-1?v-sides+1:v+1;
       if(j)B.Quad(v-sides,q-sides,q,v);
    }
    int top=V(B,p+Z*height,olive*1.09f,.075);
    for(int i=0;i<sides;++i)B.Tri(top,k+sides*4+i,k+sides*4+(i+1)%sides);
    ++Tile.Stones;
    for(int n=0;n<4;++n){
       P3 b=p+Dir(Rand(.0,Tau))*size*Rand(.82,1.45);
       b.Z=Receiver(b.X,b.Y);
       double r=size*Rand(.124,.364);
       Dome(b,Dir(a+.4)*r,Dir(a+1.97)*(.69*r),Z*(.49*r),grey*.64f,Blend(grey,olive,Rand()),7,2);
       ++Tile.Stones;
    }
 }
 void Build(double left,double right){
    // Stratified shoals leave clear water for diving. Vary the density
    // with depth and slope, with no additional work over the open sea.
    auto inside=[&](double x,double y){return x>=left&&x<left+96.&&y>=right&&y<right+96.;};
    auto anchor=[&](double x,double y){return P3(x,y,Receiver(x,y));};
    for(auto pair:{FVector2D(3515.,966.),FVector2D(8857.,1896.),FVector2D(3029.,1103.)}){
       const double x=pair.X,y=pair.Y;
       if(inside(x,y)){
          Crab(anchor(x,y),1.076,2.74);
          Crab(anchor(x+3.2,y+.75),.73,3.94);
          Moss(anchor(x+1.6,y-3.6),2.92,1.25);
          Grass(anchor(x+2.6,y-4.9)-Z*.24,10.7,.121,false);
          Moss(anchor(x+7.8,y+3.),3.7,.12);
          Grass(anchor(x+8.2,y+4.2)-Z*.19,8.55,-.35,true);
       }
    }
    for(int j=0;j<5&&B.P.Num()<6040;++j)for(int i=0;i<5&&B.P.Num()<6040;++i){
       const double x=left+(i+Rand(.18,.82))*19.2,y=right+(j+Rand(.18,.82))*19.2;
       const auto& site=JadeField::Site(x,y);
       if(site.Pool<=.1||site.Pool>541.||site.Pool-site.Floor<3.8)continue;
       P3 p=anchor(x,y);
       const double water=site.Pool-p.Z;
       const double dx=Receiver(x+.96,y)-p.Z,dy=Receiver(x,y+.96)-p.Z;
       const double slope=FMath::Sqrt(dx*dx+dy*dy);
       if(water<4.2||water>65.||slope>.92)continue;
       const double a=.46*Wave(x,y)+Rand(-.34,.34);
       const double r=FMath::Min(water*.32,Rand(1.05,4.12));
       const bool bank=water<32.||slope>.23;
       if(bank||Rand()<.38){
          Moss(p-Z*.17,r,a);
          if(Meadows<7&&Rand()<(bank?.88:.48)){
             P3 clump=p+Dir(a+1.552)*(.927*r);
             clump.Z=Receiver(clump.X,clump.Y)-.22;
             Grass(clump,FMath::Min(Rand(6.45,13.9),(site.Pool-clump.Z)*.71),a,Rand()<.275);
          }
       }
       if(Crabs<4&&slope<.244&&Rand()<.529){
          P3 paw=p+Dir(a-1.8)*(r+.97);
          paw.Z=Receiver(paw.X,paw.Y);
          Crab(paw,Rand(.576,1.003),a+Rand(0.,Tau));
       }
    }
 }
};
}
