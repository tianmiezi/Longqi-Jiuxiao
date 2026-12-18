// Match the desktop reef's language: an open sinuous sand run, an
// undercut limestone shoulder, broken lobes and several sizes of colonies.
// One canonical seed per world-space knoll. Both drawing distances sample it.
namespace Barrier25 {
using V=FVector;
using namespace Lagoon23;
using JadeField::FSites22;
template<class T> void Knolls(double x0,double y0,double extent,T emit){
 if(x0>18232.||x0+extent<17736.||y0> -3403.||y0+extent< -3498.)return;
 for(int k=-18;k<=18;k++)for(int side:{-1,1}){
    const int seed=118723+(k+21)*93257+side*546813;
    FRandomStream rnd(seed);
    const double x=17985.+13.3*k+side*2.94+2.28*ArcRand(rnd);
    if(x<x0||x>=x0+extent)continue;
    const double y=FSites22::Passage25(x)+side*(15.2+2.6*FMath::Cos(.076*x+side)+2.21*ArcRand(rnd));
    if(y<y0||y>=y0+extent)continue;
    const double z=Receiver(x,y);
    if(z> -10.3||z< -48.)continue;
    const double w=4.77+3.38*rnd.FRand();
    const double height=FMath::Min(-z*.52,w*(.699+.252*rnd.FRand()));
    emit(V(x,y,z-.31),w,height,seed,side);
 }
}
// Both LODs construct exactly the same limestone. Extract the central
// receiver into a temporary local brush for grounding near corals on the
// rendered triangles. Explicit RNG order is shared by MSVC and Clang.
V Cap(FColony& patch,V root,double w,double h){
 const V stone=FMath::Lerp(V(.079,.141,.113),V(.225,.244,.237),patch.R());
 const double yaw=patch.R(-.47,.44);
 const double phase=patch.R(0.,6.);
 patch.Limestone(root,V(w*1.038,w*.88,h),stone,13,phase,yaw);
 return stone;
}
V Contact(const FBrush& cap,V centre,V offset){
 // When occluded by an outcrop, pull the root in until it has a receiver.
 for(double reach:{1.,.72,.42,.0}){
    const V q=(centre+offset*reach)*100.;
    double highest=-1.e12;
    for(int i=0;i<cap.I.Num();i+=3){
       const V& a=cap.P[cap.I[i]];
       const V ab=cap.P[cap.I[i+1]]-a,ac=cap.P[cap.I[i+2]]-a;
       const double area=ab.X*ac.Y-ab.Y*ac.X;
       if(FMath::Abs(area)<.0001)continue;
       const double s=((q.X-a.X)*ac.Y-(q.Y-a.Y)*ac.X)/area;
       const double t=(ab.X*(q.Y-a.Y)-ab.Y*(q.X-a.X))/area;
       if(s>=-.0001&&t>=-.0001&&s+t<=1.0001)
          highest=FMath::Max(highest,a.Z+s*ab.Z+t*ac.Z);
    }
    if(highest>-1.e11)return V(q.X,q.Y,highest-7.)*.01;
 }
 return centre;
}
// A branching sea fan. Flattened blades lie across the current, with fine
// veins splitting off the same stem. Two-sided reef pass, no alpha cards.
void Fan(FColony& garden,V base,double height,V colour,double spin){
 const V across=Horizontal(spin),face=Up^across;
 const V bend=Up+face*.124;
 const V pivot=base+bend*(.205*height);
 const V crown=FMath::Lerp(colour,V(1.,.837,.513),.54);
 auto twig=[&](V from,V to,double thick,double tip,V dark,V pale){
    const V axis=(to-from).GetSafeNormal();
    const V edge=(face^axis).GetSafeNormal();
    for(int j=0;j<2;++j)for(int i=-1;i<=1;++i){
       const V p=(j?to:from)+(edge*double(i)+face*(i==0?.42:.0))*height*(j?tip:thick);
       const V n=(Up*.63+edge*(double(i)*.64)+face).GetSafeNormal();
       const int k=garden.reef.Point(p,n,(j?pale:dark)*(i?.81:1.1),4.);
       if(j&&i!=-1)garden.reef.Strip(k,3);
    }
 };
 garden.Stem(base-Up*.19,pivot,height*.072,height*.052,colour*.314,colour*.769);
 for(int j=-3;j<=3;++j){
    const double u=j/3.,skew=.064*FMath::Sin(4.83*j+spin);
    const V lift=bend*(1.-.38*u*u)+face*skew;
    const V joint=pivot+height*(across*(.329*u)+lift*.314);
    const V top=joint+height*(across*(.294*u+skew)+lift*garden.R(.33,.53));
    twig(pivot,joint,.034,.020,colour*.66,colour);
    twig(joint,top,.021,.008,colour,crown);
    for(int k=0;k<4;++k){
       const double sign=k%2?-1.:1.;
       const V start=FMath::Lerp(joint,top,.07+.249*k);
       const V tip=start+height*(across*(.044*u+.078*sign)+lift*(.155-.013*k));
       twig(start,tip,.013,.004,colour,crown);
       if(k==0||k==2)twig((start+tip)*.5,tip+height*(lift*.067-across*(.026*sign)),.008,.002,colour,crown);
    }
 }
}
#include "SpaceLedge.inl"
void Broad(FBrush& b,int& clusters,double left,double right){
 Knolls(left,right,288.,[&](V root,double w,double h,int seed,int side){
    FColony patch(b,seed);
    const V stone=Cap(patch,root,w,h);
    // The cap and three eroded shelves survive even outside the near gardens.
    for(int k=0;k<3;k++){
       const V axis=Horizontal(-side*1.570796+1.17*(k-1));
       const double fraction=patch.R(.63,.88);
       const double ankle=patch.R(.14,.31);
       const V block=root+axis*(w*fraction)+Up*(h*ankle);
       const double width=w*patch.R(.34,.6);
       const double length=w*patch.R(.29,.46);
       const double rise=h*patch.R(.34,.59);
       const V half(width,length,rise);
       const double stain=patch.R(.67,1.28);
       const double phase=patch.R(0.,7.);
       const double tilt=patch.R(.0,3.1);
       patch.Limestone(block,half,stone*stain,8,phase,tilt);
       // Use the very last vertex of the tilted limestone roof as the
       // attachment. The displaced top can sit 60 cm away from the axis.
       const V spot=b.P.Last()*.01-Up*.101;
       const double angle=patch.R(0.,6.);
       const V tone=patch.PickColor();
       const double height=patch.R(1.53,2.77);
       if(k==1){
          Ledge::Vents(patch,spot,height,2,angle);
       }else{
          Ledge::Fingers(patch,spot,height*.891,tone,angle,8);
          Ledge::Fronds(patch,spot,height*.804,angle,4);
       }
       ++clusters;
    }
 });
}
// Divide the existing vertex allowance over all occupied knolls before
// generating a single one. No x-sorted exhaustion of the near-colony pool.
void Close(FPatch& out,double left,double right){
 struct FKnoll {V Root;double W,H;int Seed,Side;};
 TArray<FKnoll,TInlineAllocator<18>> banks;
 Knolls(left,right,96.,[&](V root,double w,double h,int seed,int side){
    banks.Add(FKnoll{root,w,h,seed,side});
 });
 if(!banks.Num())return;
 FBrush& b=out.Batch;
 FBrush cap;cap.Map=true;
 cap.P.Reserve(154);cap.C.Reserve(154);cap.UV.Reserve(154);cap.I.Reserve(780);
 int remaining=banks.Num();
 for(const auto& bank:banks){
    const V root=bank.Root;
    const double w=bank.W,h=bank.H;
    const int side=bank.Side,seed=bank.Seed;
    const int end=b.P.Num()+FMath::Clamp((13840-b.P.Num())/remaining,740,3030);
    --remaining;
    cap.P.Reset();cap.C.Reset();cap.UV.Reset();cap.I.Reset();
    FColony receiver(cap,seed);
    Cap(receiver,root,w,h);
    FColony garden(b,seed^0x85a75);
    const V inner(0.,-double(side),0.),along(1.,0.,0.);
    const double a=garden.R(-.49,.49);
    const V tangent=Horizontal(a);
    const V high=Contact(cap,root,tangent*(w*.087));
    const double scale=FMath::Min(-high.Z*.56,garden.R(2.6,4.05));
    const V pigment=garden.PickColor();
    // Reserve the foundation for every knoll before spending on fine polyps.
    if(end-b.P.Num()>2050&&garden.Chance(.51)){
       garden.Crown(high,scale,pigment,false);
    }else if(garden.Chance(.61)){
       Fan(garden,high,scale*1.101,pigment,a+side*.37);
    }else{
       garden.Antlers25(high,scale,pigment,a,5);
    }
    ++out.Fans;
    const double hand=garden.Chance(.5)?1.:-1.;
    const V lip=Contact(cap,root,inner*(w*.61)+along*(w*.307*hand));
    const double cup=FMath::Min(-lip.Z*.38,garden.R(1.58,2.49));
    const V rose=FMath::Lerp(V(.416,.087,.287),V(.558,.346,.842),garden.R());
    const V gold=FMath::Lerp(V(.847,.157,.043),V(.978,.58,.149),garden.R());
    const V petal=garden.Chance(.453)?rose:gold;
    Ledge::Shelf(garden,lip,cup,petal,a,14);
    Ledge::Shelf(garden,lip+inner*(cup*.213)+Up*(cup*.152),cup*.748,petal*1.149,a+.753,11);
    out.Fans+=2;
    // The top of the passage is clear. Small islands sit along the sand
    // margin in clusters, casting short shadows onto the shallows.
    const double dx=garden.R(-3.74,3.74);
    const double aim=root.X+dx;
    const double ypass=FSites22::Passage25(aim);
    const double edge=FMath::Max(4.2,FMath::Abs(root.Y-ypass)-w-garden.R(2.28,4.07));
    V toe(aim,ypass+side*edge,0.);
    toe.Z=Receiver(toe.X,toe.Y)-.187;
    const double radius=garden.R(.793,1.867);
    const V stone=FMath::Lerp(V(.068,.131,.104),V(.222,.239,.174),garden.R());
    const V basal=Ledge::Block(garden,toe,radius,radius*.638,a,stone);
    const V sprig=FMath::Lerp(V(.767,.217,.421),V(.419,.117,.684),garden.R());
    Ledge::Fingers(garden,basal,scale*.374,sprig,a,10);
    Ledge::Fronds(garden,toe+inner*(radius*.749),scale*.649,a+.78,5);
    ++out.Fans;out.Fronds+=5;++out.Stones;
    if(b.P.Num()+60<=end){
       Ledge::Shelf(garden,lip+inner*(cup*.337)+Up*(cup*.304),cup*.482,petal*1.218,a+1.31,9);
       ++out.Fans;
    }
    if(b.P.Num()+175<=end){
       const V p=Contact(cap,root,inner*(w*.493)-along*(w*.531*hand));
       Ledge::Vents(garden,p,scale*.678,4,a-side*.284);
       ++out.Fans;
    }
    if(b.P.Num()+169<=end){
       V offset=toe+along*(hand*radius*1.36)+inner*(radius*.274);
       offset.Z=Receiver(offset.X,offset.Y)-.089;
       const double reach=garden.R(.739,1.369);
       const V tip=Ledge::Block(garden,offset,reach,.804*reach,a+1.59,stone*1.181);
       if(garden.Chance(.39)){
          Ledge::Vents(garden,tip,scale*.453,3,a);
       }else{
          Ledge::Fingers(garden,tip,scale*.381,gold,a,13);
          Ledge::Fronds(garden,offset+along*.742,scale*.487,a,6);
          out.Fronds+=6;
       }
       ++out.Fans;++out.Stones;
    }
    if(b.P.Num()+176<=end){
       // Sediment-tolerant grasses colonise the lee of loose rubble.
       const double where=toe.X-hand*(radius+2.47);
       V beach(where,FSites22::Passage25(where)+side*garden.R(4.6,7.8),0.);
       beach.Z=Receiver(beach.X,beach.Y)-.074;
       Ledge::Fronds(garden,beach,scale*.683,a,9);
       for(int j=0;j<5;++j){
          V chip=beach+Horizontal(j*2.4+a)*garden.R(.58,2.57);
          chip.Z=Receiver(chip.X,chip.Y)-.061;
          const double r=garden.R(.269,.794);
          const double tall=r*garden.R(.48,.817);
          const double tone=garden.R(.771,1.11);
          Ledge::Block(garden,chip,r,tall,a+j*.631,stone*tone);
       }
       out.Fronds+=9;out.Stones+=5;
    }
    if(b.P.Num()+349<=end){
       const V q=Contact(cap,root,along*(w*.614*hand)-inner*(w*.189));
       const V blue=FMath::Lerp(V(.145,.524,.791),V(.764,.344,.734),garden.R());
       Fan(garden,q,scale*.756,blue,a+.917);
       ++out.Fans;
    }
    if(b.P.Num()+187<=end){
       const V q=Contact(cap,root,along*(-w*.738*hand)+inner*(w*.225));
       const V green=FMath::Lerp(V(.059,.684,.487),V(.558,.741,.128),garden.R());
       Ledge::Fingers(garden,q,scale*.517,green,a,14);
       Ledge::Fronds(garden,q,scale*.695,a+.98,8);
       ++out.Fans;out.Fronds+=8;
    }
 }
}
} // Barrier25
