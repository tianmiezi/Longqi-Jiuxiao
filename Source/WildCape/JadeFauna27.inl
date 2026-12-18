// Wildlife lives on the existing island. Build a small reusable set of
// closed meshes once, move only the inhabitants of the nearest habitat.
// Water animals have horizontal tail flukes and undulate vertically.
// The grazing rigs hinge at the shoulders, leaving all four hooves planted.
namespace Jade {
namespace Wild27 {
using Pt=FVector;
using Hue=FLinearColor;
const Pt Up(0.,0.,1.),Lateral(0.,1.,0.);
struct FRing {
 Pt P;
 double W,H;
};
struct FHide {
 FBrush Mesh;
 double Seed;
 int Joint=0;
 FRandomStream Rng;
 bool Simple=false;
 explicit FHide(int slot,bool distant=false):Seed(.112+(slot%12)*.071),Rng(8878+551*slot),Simple(distant){Mesh.Map=true;}
 int Mark(Pt p,Hue c){
    int k=Mesh.V(p,c);Mesh.UV[k]={p.X,p.Y};
    if(Mesh.SwimXY.IsEmpty())Mesh.SwimXY.Add(FVector2D::ZeroVector);
    Mesh.SwimXY[k]={p.Z,Joint+Seed};
    return k;
 }
 template<class F>
 void Loft(std::initializer_list<FRing> shape,int n,Pt axis,F paint,int divisions=1){
    if(Simple){n=FMath::Max(4,(n+1)/2);divisions=1;}
    const FRing* a=shape.begin();
    const int count=int(shape.size()),steps=(count-1)*divisions;
    int prev=-1;
    auto blend=[](const FRing& b,const FRing& c,double u){
       return FRing{FMath::Lerp(b.P,c.P,u),FMath::Lerp(b.W,c.W,u),FMath::Lerp(b.H,c.H,u)};
    };
    for(int j=0;j<=steps;++j){
       const int seg=FMath::Min(j/divisions,count-2);
       double u=double(j-seg*divisions)/divisions;
       const auto& q=a[seg];const auto& to=a[seg+1];
       const auto& before=a[FMath::Max(0,seg-1)];const auto& after=a[FMath::Min(count-1,seg+2)];
       auto line=blend(q,to,u);
       if(divisions>1){
          auto l=blend(before,q,u);auto r=blend(to,after,u);
          const double h=u*(1.-u)*.5;
          line.W=FMath::Max(.001,line.W+h*(2.*line.W-l.W-r.W));
          line.H=FMath::Max(.001,line.H+h*(2.*line.H-l.H-r.H));
          line.P+=(2.*line.P-l.P-r.P)*h;
       }
       const Pt f=SafeUnit(FMath::Lerp(to.P-before.P,after.P-q.P,u),Pt::ForwardVector);
       const Pt z=SafeUnit(f^axis,Up),y=SafeUnit(z^f,Lateral);
       int at=Mesh.P.Num();
       for(int i=0;i<n;++i){
          const double t=2.*UE_DOUBLE_PI*i/n,w=FMath::Cos(t),h=FMath::Sin(t);
          Pt p=line.P+(line.W*w)*y+(line.H*h)*z;
          Mark(p,paint(p,w,h));
          if(prev>=0){
             int nxt=(i+1)%n;
             Mesh.Quad(prev+i,prev+nxt,at+nxt,at+i);
          }
       }
       if(j==0||j==steps){
          for(int i=2;i<n;++i){
             if(!j)Mesh.Tri(at,at+i,at+i-1);else Mesh.Tri(at,at+i-1,at+i);
          }
       }
       prev=at;
    }
 }
 void Ball(Pt p,Pt s,Hue c,int n=8){
    if(Simple&&s.X<.104)return;
    const Pt x(s.X,0.,0.);
    Loft({{p-x,s.Y*.211,s.Z*.211},{p-x*.65,s.Y*.77,s.Z*.77},{p,s.Y,s.Z},
          {p+x*.66,s.Y*.76,s.Z*.76},{p+x,s.Y*.18,s.Z*.18}},n,Lateral,
       [c](Pt,double,double h){return c*float(.884+.119*h);});
 }
 void Spike(Pt a,Pt b,double w,double tip,Hue c,int n=5){
    if(Simple&&w<.017)return;
    Pt axis=FMath::Abs((a-b).GetSafeNormal().Y)>.82?Up:Lateral;
    Loft({{a,w,w},{b,tip,tip}},n,axis,[c](Pt,double u,double){return c*float(.867+.116*u);});
 }
#include "JadeWild28.inl"
 void Deer(bool buck){
    const Hue dark=Paint(0x47281e),clay=buck?Paint(0x9c5730):Paint(0xb96d35),cream=Paint(0xedce9d);
    const Hue eye=Paint(0x1a1010),white=Paint(0xf9e6c5),horn=Paint(0xb99569),hoof=Paint(0x342522);
    auto fur=[&](Pt p,double w,double h){
       double speck=Rng.FRandRange(-.064f,.061f);
       Hue c=Blend(clay,dark,.14+.58*FMath::Max(.0,h)+.12*FMath::Cos(p.X*4.)+speck);
       c=Blend(c,cream,FMath::SmoothStep(.41,.943,-h)*.87);
       c=Blend(c,white,FMath::SmoothStep(.739,.885,-p.X)*FMath::SmoothStep(.121,.67,FMath::Abs(w)));
       return c;
    };
    Joint=4;
    Loft({{{-.927,.0,1.16},.072,.1},{{-.805,.0,1.159},.23,.24},{{-.596,.0,1.134},.308,.322},
          {{-.29,.0,1.106},.262,.295},{{.08,.0,1.108},.292,.342},{{.389,.0,1.118},.298,.368},
          {{.579,.0,1.155},.237,.318},{{.723,.0,1.2},.114,.17}},20,Lateral,fur,3);
    // Broken white markings and the fine guard coat are baked in the
    // atlas, avoiding floating discs during breathing and neck motion.
    Joint=0;
    for(int sign:{-1,1})for(int rear=0;rear<2;++rear){
       double y=sign*(rear?.191:.173);
       double stride=sign*(rear?-.063:.067);
       double x=rear?-.587:.453;
       Pt knee(x+(rear?.157:-.056)+stride,y,.714);
       Pt ankle(x+(rear?-.16:-.028)+stride,y,.431);
       Pt toe(x+(rear?-.114:.016)+stride,y,.146);
       auto legs=[&](Pt p,double,double){return Blend(dark,clay,FMath::SmoothStep(.19,1.32,p.Z));};
       Loft({{{x,y,1.326},.085,.126},{{x,y,1.046},rear?.157:.131,rear?.201:.143},
             {knee,.089,rear?.116:.078},{ankle,.052,.069},{toe,.034,.047},
             {toe+Pt(.047,.0,-.063),.049,.046}},8,Lateral,legs,2);
       if(Simple)Ball(toe+Pt(.064,.0,-.096),{.11,.057,.068},hoof,6);
       else{
          for(int side:{-1,1})Ball(toe+Pt(.069,side*.028,-.097),{.11,.031,.062},hoof,7);
          Ball(toe+Pt(-.038,.0,.014),{.028,.032,.045},hoof,6);
          const Pt thigh(x,y,1.046);
          Loft({{{x,y,1.288},.102,.168},{thigh,rear?.169:.12,rear?.216:.157},
                {knee,.076,.09}},10,Lateral,legs,3);
       }
    }
    Joint=3;
    Loft({{{-.791,.0,1.303},.059,.057},{{-.923,.0,1.252},.09,.088},{{-1.006,.0,1.064},.024,.041}},7,Lateral,
       [&](Pt,double,double h){return Blend(white,dark,FMath::SmoothStep(-.02,.72,-h));});
    Joint=1;
    Loft({{{.362,.0,1.075},.21,.244},{{.511,.0,1.246},.254,.303},{{.611,.0,1.536},.191,.208},
          {{.779,.0,1.818},.144,.163},{{.857,.0,1.983},.108,.119}},12,Lateral,
       [&](Pt p,double,double h){return Blend(Blend(dark,clay,.593),cream,FMath::SmoothStep(.36,.91,-h)*.823+.08*p.Z);},2);
    Loft({{{.717,.0,1.907},.104,.131},{{.851,.0,1.941},.158,.183},{{.998,.0,1.914},.139,.162},
          {{1.142,.0,1.827},.107,.113},{{1.32,.0,1.742},.079,.072}},12,Lateral,
       [&](Pt p,double,double h){return Blend(Blend(clay,dark,.123+.42*h),white,.84*FMath::SmoothStep(.34,.932,-h)+.37*FMath::SmoothStep(1.108,1.32,p.X));},2);
    Ball({1.337,.0,1.753},{.067,.092,.054},hoof,12);
    if(!Simple)Loft({{{.924,.0,1.851},.099,.067},{{1.146,.0,1.779},.088,.077},
      {{1.297,.0,1.693},.058,.037}},9,Lateral,[&](Pt,double,double h){return Blend(cream,clay,.52+.389*h);},3);
    for(int sign:{-1,1}){
       double y=sign*.137;
       if(!Simple){
          Ball({1.384,.058*sign,1.767},{.021,.021,.014},eye,8);
          Spike({.96,.143*sign,1.984},{1.107,.123*sign,2.004},.023,.009,cream,6);
          Spike({1.066,.133*sign,1.927},{1.182,.111*sign,1.898},.023,.005,cream,7);
          Spike({.938,.154*sign,1.945},{1.108,.139*sign,1.934},.021,.011,eye,7);
       }
       Ball({1.031,y*.983,1.954},{.059,.024,.051},dark);
       Ball({1.035,y*1.054,1.953},{.042,.021,.034},eye);
       Ball({1.057,y*1.174,1.968},{.009,.005,.008},white,5);
       Spike({1.18,y*.71,1.74},{1.329,y*.59,1.697},.009,.005,dark);
       Joint=2;
       Loft({{{.821,.091*sign,2.018},.032,.036},{{.788,.208*sign,2.111},.087,.056},
             {{.731,.322*sign,2.189},.059,.039},{{.693,.399*sign,2.225},.002,.003}},11,Pt::ForwardVector,
            [&](Pt,double w,double){return Blend(clay,cream,FMath::SmoothStep(.28,.634,w));});
       Joint=1;
       if(buck){
          auto antler=[&](double x,double side,double z){return Pt(x,side*sign,z);};
          Pt q=antler(.855,.109,2.029),r=antler(.81,.155,2.246),s=antler(.662,.228,2.416);
          Pt k=antler(.486,.329,2.506),u=antler(.367,.398,2.693);
          if(!Simple){
             Ball(q,{.082,.069,.052},Blend(horn,dark,.342),9);
             Loft({{q,.054,.049},{r,.047,.044},{s,.038,.033},{k,.034,.028},{u,.018,.016},
                    {antler(.391,.423,2.845),.002,.002}},9,Lateral,[&](Pt point,double w,double){
                       return Blend(horn,cream,.14+.54*FMath::SmoothStep(2.24,2.85,point.Z)+.052*w);
                    },3);
          }else{
          Spike(q,r,.057,.043,horn,7);Spike(r,s,.046,.036,horn,6);
          Spike(s,k,.037,.028,horn);Spike(k,u,.031,.021,horn);
          Spike(u,antler(.391,.423,2.845),.022,.003,cream);
          }
          Spike(r,antler(.994,.184,2.441),.033,.006,horn);
          Spike(s,antler(.737,.263,2.64),.028,.004,cream);
          Spike(k,antler(.538,.373,2.771),.024,.004,cream);
       }
    }
 }
 void Ocean(bool whale){
    Joint=whale?10:20;
    const Hue dark=Paint(whale?0x243440:0x394a5b),blue=Paint(whale?0x435668:0x78959d);
    const Hue light=Paint(whale?0xbbc1ae:0xd5d7bf),white=Paint(0xdbe1d4),black=Paint(0x10131c);
    auto flanks=[&](Pt p,double w,double h){
       const double s=p.X/(whale?22.8:3.78);
       double streak=.106*FMath::Cos(11.*s)+.11*s;
       const double margin=whale?.456+streak:.218+streak;
       Hue v=Blend(blue,dark,FMath::SmoothStep(-.31,.86,h+streak));
       v=Blend(v,light,FMath::SmoothStep(margin,margin+.272,-h)*(.79+.21*s));
       if(!whale)v=Blend(v,dark,FMath::SmoothStep(.82,.986,FMath::Abs(w))*FMath::SmoothStep(.07,.285,s));
       return v*Rng.FRandRange(.926f,1.07f);
    };
    if(whale){
       // A long rostrum, paired throat pleats and very long pectoral fins.
       Loft({{{-11.5,.0,-.081},.28,.158},{{-10.4,.0,-.25},.396,.41},
            {{-8.99,.0,-.285},.519,.693},{{-7.015,.0,-.161},.87,1.01},
            {{-5.23,.0,-.016},1.22,1.337},{{-3.28,.0,.064},1.619,1.695},
            {{-.22,.0,.0},1.996,2.04},{{2.41,.0,-.094},2.16,2.157},
            {{4.55,.0,-.15},2.02,2.084},{{6.15,.0,-.113},1.932,1.786},
            {{7.33,.0,-.144},1.774,1.397},{{8.977,.0,-.204},1.485,1.081},
            {{10.44,.0,-.269},1.046,.742},{{11.18,.0,-.221},.554,.413},
            {{11.39,.0,-.231},.144,.12}},36,Lateral,flanks,3);
       Loft({{{-5.214,.0,1.148},.837,.169},{{-5.56,.0,1.79},.315,.096},
            {{-5.91,.0,2.171},.045,.017}},7,Pt::ForwardVector,
            [&](Pt,double,double){return dark;},2);
       for(int sign:{-1,1}){
          if(!Simple){
             // Rostral tubercles sit on the measured upper arc of the head.
             const double xh[]={6.15,7.33,8.977,10.44,11.18};
             const double wh[]={1.932,1.774,1.485,1.046,.554};
             const double hh[]={1.786,1.397,1.081,.742,.413};
             const double zh[]={-.113,-.144,-.204,-.269,-.221};
             for(int n=0;n<12;++n){
                int k=n/3;double t=(n%3+.42)/3.;
                double a=.87+.226*FMath::Sin(n*1.87+sign*.43);
                Pt p(FMath::Lerp(xh[k],xh[k+1],t),sign*FMath::Lerp(wh[k],wh[k+1],t)*FMath::Sin(a),
                   FMath::Lerp(zh[k],zh[k+1],t)+FMath::Lerp(hh[k],hh[k+1],t)*FMath::Cos(a));
                Ball(p,{.111,.098,.079},Blend(dark,blue,.712),7);
             }
             Ball({5.878,sign*2.034,.069},{.038,.024,.035},Blend(white,blue,.36),7);
          }
          Ball({5.77,sign*1.894,.036},{.246,.127,.19},dark);
          Ball({5.839,sign*1.993,.062},{.118,.061,.085},black);
          Ball({5.1,sign*.217,1.799},{.298,.142,.081},black);
          Pt before(5.881,1.96*sign,-.14);
          for(int i=0;i<11;++i){
             double u=(i+1)/11.;
             Pt next(5.881+5.417*u,sign*(1.996-.454*u-.986*FMath::Pow(u,4.)),.213*FMath::Sin(3.42*u)-.189);
             Spike(before,next,.049,.047,black,4);before=next;
          }
          // Ventral grooves follow the whole curved hide in Fauna27.
          Joint=11;
          Loft({{{3.3,1.65*sign,-.43},1.07,.391},{{2.65,2.47*sign,-.767},.914,.293},
              {{1.163,4.108*sign,-1.14},.981,.22},{{.04,5.272*sign,-1.21},.711,.142},
              {{-1.174,6.794*sign,-1.314},.482,.087},{{-2.281,7.549*sign,-1.68},.041,.038}},
              9,Pt::ForwardVector,[&](Pt p,double w,double h){
                 return Blend(Blend(blue,light,.27+.11*h),white,FMath::SmoothStep(2.64,6.44,FMath::Abs(p.Y))+.242*w);
              },2);
          Joint=10;
       }
    }else{
       Loft({{{-1.88,.0,-.066},.046,.034},{{-1.683,.0,-.067},.066,.068},
             {{-1.287,.0,-.051},.1,.148},{{-.82,.0,-.022},.177,.223},
             {{-.314,.0,.0},.244,.285},{{.172,.0,.01},.291,.329},
             {{.569,.0,.0},.323,.343},{{.96,.0,-.023},.302,.301},
             {{1.261,.0,-.011},.245,.222},{{1.421,.0,-.072},.162,.147},
             {{1.489,.0,-.136},.11,.065},{{1.794,.0,-.122},.078,.051},
             {{1.851,.0,-.108},.031,.018}},22,Lateral,flanks,3);
       Loft({{{-.037,.0,.243},.298,.077},{{-.116,.0,.431},.154,.047},
            {{-.195,.0,.616},.099,.032},{{-.387,.0,.736},.006,.004}},8,Pt::ForwardVector,
            [&](Pt,double,double){return dark;},2);
       Ball({.922,.0,.277},{.076,.046,.013},black);
       for(int sign:{-1,1}){
          if(!Simple){
             Spike({.627,sign*.257,-.135},{1.172,sign*.234,-.056},.022,.017,dark,7);
             Ball({1.211,sign*.286,-.051},{.008,.011,.007},white,6);
             Ball({1.566,sign*.039,-.129},{.092,.038,.024},blue,8);
          }
          Ball({1.179,sign*.258,-.065},{.061,.026,.035},dark);
          Ball({1.198,sign*.277,-.059},{.029,.017,.021},black);
          Spike({1.237,sign*.19,-.104},{1.517,sign*.118,-.152},.014,.012,black);
          Spike({1.517,sign*.118,-.152},{1.817,sign*.065,-.134},.011,.006,black);
          Joint=21;
          Loft({{{.666,.221*sign,-.138},.146,.069},{{.511,.396*sign,-.238},.127,.045},
              {{.257,.568*sign,-.334},.099,.027},{{.015,.648*sign,-.328},.003,.004}},
              7,Pt::ForwardVector,[&](Pt,double,double){return dark;},2);
          Joint=20;
       }
    }
    // Sweep the flukes horizontally and leave a notch at their centre.
    for(int sign:{-1,1}){
       const double scale=whale?1.:.143;
       const Pt base(whale?-10.72:-1.778,.0,whale?-.15:-.071);
       auto notch=[&](double a,double side,double h,double w,double z){
          return FRing{base+Pt(a,side*sign,h)*scale,w*scale,z*scale};
       };
       Loft({notch(.13,.0,.0,.716,.13),notch(-.168,.56,-.04,1.132,.22),
             notch(-.184,1.21,-.082,1.169,.163),notch(-.389,2.143,.105,.874,.127),
             notch(-.765,3.202,.268,.514,.074),notch(-1.32,3.981,.212,.027,.018)},12,Pt::ForwardVector,
            [&](Pt p,double w,double h){return Blend(blue,whale?white:light,.7*FMath::SmoothStep(.08,.47,-h*sign)+.163*FMath::Abs(w));},2);
    }
 }
 void Populate28(int slot){
    if(slot<4)Deer(slot==0||slot==3);
    else if(slot<10)Ocean(slot<6);
    else if(slot<12)Chelonia();
    else if(slot<14)Manta();
    else Egret();
 }
 UProceduralMeshComponent* Publish(FJadeScenery& scenery,FHide& far){
    auto* part=NewObject<UProceduralMeshComponent>(scenery.Owner.Get());
    part->SetupAttachment(scenery.Anchor);part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    part->SetGenerateOverlapEvents(false);part->SetCanEverAffectNavigation(false);
    part->SetCastShadow(false);part->bUseAsOccluder=false;part->SetBoundsScale(1.74f);
    Bind28(part,0);far.Bind28(part,1);
    part->SetMaterial(0,scenery.Wild27);part->SetMaterial(1,scenery.Wild27);
    part->SetMeshSectionVisible(1,false);part->SetVisibility(false);part->RegisterComponent();
    return part;
 }
 void Bind28(UProceduralMeshComponent* part,int lod){
    TArray<Pt> normals;normals.SetNumZeroed(Mesh.P.Num());
    for(int k=0;k<Mesh.I.Num();k+=3){
       int a=Mesh.I[k],b=Mesh.I[k+1],c=Mesh.I[k+2];
       Pt n=SafeUnit((Mesh.P[b]-Mesh.P[a])^(Mesh.P[c]-Mesh.P[a]));
       normals[a]+=n;normals[b]+=n;normals[c]+=n;
    }
    for(auto& n:normals)n=SafeUnit(n);
    part->CreateMeshSection(lod,Mesh.P,Mesh.I,normals,Mesh.UV,Mesh.SwimXY,{},{},Mesh.C,{},false);

 }
};
}
}
void FJadeScenery::StartWild27(){
 if(!Atlas||!Wild27||!Pod27.IsEmpty())return;
 int total=0,proxy=0;
 for(int i=0;i<19;++i){
    Jade::Wild27::FHide rig(i),far(i,true);
    rig.Populate28(i);far.Populate28(i);
    total+=rig.Mesh.I.Num()/3;proxy+=far.Mesh.I.Num()/3;
    Pod27.Add(rig.Publish(*this,far));
    if(i==0||i==4||i==6||i==10||i==12||i==14)
       UE_LOG(LogTemp,Display,TEXT("XR_SPECIES28 slot=%d near=%d far=%d"),i,rig.Mesh.I.Num()/3,far.Mesh.I.Num()/3);
 }
 UE_LOG(LogTemp,Display,TEXT("XR_WILD27 total_faces=%d proxy=%d deer=4 whales=2 dolphins=4 turtles=2 rays=2 egrets=5"),total,proxy);
}
void FJadeScenery::Wildlife27(const FVector& eye,double sec,const FLinearColor& fog){
 if(!Atlas||!Wild27)return;
 if(Pod27.IsEmpty())StartWild27();
 int seen=0;
 const double step28=FMath::Clamp(sec-LastLife28,0.,.083);
 LastLife28=sec;
 auto place=[&](int id,const FVector& where,FRotator heading,double size){
    auto* part=Pod27[id].Get();if(!part)return;
    seen|=1<<id;
    auto root=where;
    if(id>=6){
       // Route in / route out. School members respond independently. Leave
       // big whales on their path. The motion never reaches the rider camera.
       const bool bird=id>=14;
       const double span=bird?20.:(id<10?8.:id<12?7.8:12.);
       const double d=(where-eye).Size();
       double amount=JadeField::Ease(span,span*.24,d);
       if(!(Live27&(1<<id)))Yield28[id]=0.;
       const double prev=Yield28[id];
       double velocity=1.-FMath::Exp(-step28*((amount>prev)?1.77:.713));
       const double change=FMath::Clamp((amount-prev)*velocity,-step28*.68,step28*1.21);
       Yield28[id]=prev+change;
       const double cover=Yield28[id];
       const double side=(id&1)?1.:-1.;
       const double gain=bird?5.63:(id<10?-2.86:id<12?-1.57:-2.36);
       const double arc=cover*side*(bird?2.621:id<12?.812:1.91);
       root+=heading.RotateVector({.0,arc,.0});root.Z+=gain*cover;
       if(!bird&&cover>.001)root.Z=FMath::Max(root.Z,double(JadeField::Bed(root.X,root.Y))+1.485);
       if(step28>1.e-5)heading.Pitch+=FMath::Clamp(gain*(cover-prev)/step28*2.14,-11.,16.);
       heading.Roll+=side*cover*16.;
    }
    part->SetWorldTransform(FTransform(heading,(root-LocalOffset)*100.,FVector(size)));
    if(!part->IsVisible())part->SetVisibility(true);
 };
 const auto nearby=[&](FVector2D p,double r){return FMath::Square(eye.X-p.X)+FMath::Square(eye.Y-p.Y)<r*r;};
 double alert=0.;
 if(!Remote&&eye.Z<1570.&&!Submerged&&!SkipFoliage){
    static const FVector2D meadows[]={{-1874.,10256.},{10146.,10123.},{1650.,1050.},{-8825.,1250.},
       {8325.,3150.},{-4950.,9150.},{2175.,8525.}};
    for(auto p:meadows){
       if(!nearby(p,229.))continue;
       const double elevation=JadeField::Bed(p.X,p.Y);
       if(FMath::Abs(eye.Z-elevation)>159.)continue;
       const FVector2D offset[]={{.0,.0},{-2.04,3.21},{1.336,-4.19},{-5.27,-2.02}};
       const double yaw[]={58.,-34.,117.,-68.},size[]={1.31,1.073,.881,1.17};
       alert=JadeField::Ease(26.,9.,(eye-FVector(p.X,p.Y,elevation)).Size());
       // Refit four feet to the rendered terrain only on arrival or a change
       // in world origin. Grazing is on the GPU, independent of these roots.
       if((Live27&15)&&p==Herd27&&LocalOffset==HerdOrigin27){seen|=Live27&15;break;}
       Herd27=p;HerdOrigin27=LocalOffset;
       for(int j=0;j<4;++j){
          const auto q=p+offset[j];const double a=yaw[j]*UE_DOUBLE_PI/180.;
          const auto ahead=Jade::Garden::Dir(a),side=FVector::UpVector^ahead;
          auto bed=[&](FVector delta){return Jade::Pools21::Receiver(q.X+delta.X,q.Y+delta.Y);};
          const double z=bed(FVector::ZeroVector);
          const double dz=bed(ahead*.63)-bed(ahead*-.63),roll=bed(side*.44)-bed(side*-.44);
          if(z<JadeField::Water(q.X,q.Y)-.12||FMath::Abs(dz)>.42||FMath::Abs(roll)>.38)continue;
          place(j,{q.X,q.Y,z-.016},FRotator(FMath::RadiansToDegrees(FMath::Atan(dz/1.26)),yaw[j],
                 -FMath::RadiansToDegrees(FMath::Atan(roll/.88))),size[j]);
       }
       Terrain->SetVectorParameterValue(TEXT("Herd27"),FLinearColor(float(p.X-LocalOffset.X),float(p.Y-LocalOffset.Y),float(seen&15),0.f));
       break;
    }
 }
 if(!(seen&15)&&(Live27&15))Terrain->SetVectorParameterValue(TEXT("Herd27"),FLinearColor::Transparent);
 if(!Remote&&!SkipSurface&&eye.Z> -204.&&eye.Z<331.){
    // Closed loops are chosen on the same sounding chart as the underwater
    // terrain. Members follow one another instead of swimming in formation.
    static const FVector2D whaleRoute[]={{19238.,-3508.},{-850.,14825.},{-18075.,10925.},
       {5850.,-16825.},{14325.,12750.},{-20875.,975.}};
    for(auto p:whaleRoute){
       if(!nearby(p,597.))continue;
       for(int j=0;j<2;++j){
          double f=.063*sec-.548-.173*j,r=97.+6.66*j,s=67.+8.91*j;
          double climb=.206*sec-.32-.63*j;
          double x=p.X+r*FMath::Cos(f),y=p.Y+s*FMath::Sin(f);
          double z=-1.06-9.68*(1.-FMath::Cos(climb))-2.45*j;
          FVector velocity(-r*.063*FMath::Sin(f),s*.063*FMath::Cos(f),-1.98*FMath::Sin(climb));
          FRotator direction=velocity.Rotation();direction.Roll=4.2*FMath::Sin(f);
          place(4+j,{x,y,z},direction,j?.608:1.);
       }
       break;
    }
    static const FVector2D pods[]={{18012.,-3451.},{19278.,-3634.},{17400.,0.},
        {-14000.,-14225.},{13150.,-12850.},{-18580.,10867.},{-1221.,15150.}};
    for(auto p:pods){
       if(!nearby(p,245.)||eye.Z>117.||eye.Z< -101.)continue;
       for(int j=0;j<4;++j){
          const double f=sec*.204-.541-.162*j;
          double r=39.+j*1.826,s=28.+3.67*j;
          double x=p.X+r*FMath::Cos(f),y=p.Y+s*FMath::Sin(f);
          double h=sec*.636+.617*j+1.714;
          double jump=FMath::Max(.0,FMath::Cos(h));
          double z=-4.61+3.82*FMath::Cos(h)+2.019*jump*jump;
          if(z<JadeField::Bed(x,y)+2.8)continue;
          FVector velocity(-.204*r*FMath::Sin(f),.204*s*FMath::Cos(f),-.636*(3.82+4.038*jump)*FMath::Sin(h));
          FRotator direction=velocity.Rotation();direction.Roll=10.*FMath::Sin(h*.47+j*.658);
          place(6+j,{x,y,z},direction,1.064-.089*j);
       }
       break;
    }
 }
 #include "JadeFlocks28.inl"
 int farMask=0;
 for(int i=0;i<Pod27.Num();++i){
    if(!(seen&(1<<i)))continue;
    auto* component=Pod27[i].Get();if(!component)continue;
    const double near=i<4?58.:i<6?198.:i<10?65.:i<12?46.:i<14?82.:59.;
    const bool wasFar=!!(FarWild28&(1<<i));
    const double maxNear=near*(wasFar?.89:1.12);
    const auto localEye=(eye-LocalOffset)*100.;
    const bool isFar=(localEye-component->GetComponentLocation()).SizeSquared()>1.e4*maxNear*maxNear;
    if(isFar)farMask|=1<<i;
    if(wasFar!=isFar){
       component->SetMeshSectionVisible(0,!isFar);
       component->SetMeshSectionVisible(1,isFar);
    }
 }
 // Keep hidden components' previous section choice until they next appear.
 FarWild28=(FarWild28&~seen)|farMask;
 if(seen){
    Wild27->SetVectorParameterValue(TEXT("Atmosphere"),fog);
    Wild27->SetVectorParameterValue(TEXT("Proximity"),FLinearColor(float(alert),0.f,0.f,1.f));
 }
 if(seen==Live27)return;
 for(int i=0;i<Pod27.Num();++i)if(!(seen&(1<<i))&&Pod27[i].IsValid()&&Pod27[i]->IsVisible())
    Pod27[i]->SetVisibility(false);
 Live27=seen;
 if(SurveyMode)UE_LOG(LogTemp,Display,TEXT("XR_HABITAT27 visible=%d herd=%d whale=%d pod=%d turtle=%d ray=%d egret=%d far=%d"),seen,seen&15,(seen>>4)&3,(seen>>6)&15,(seen>>10)&3,(seen>>12)&3,seen>>14,farMask);
}
