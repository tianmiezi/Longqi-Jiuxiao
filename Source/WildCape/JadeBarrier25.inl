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
void Broad(FBrush& b,int& clusters,double left,double right){
 Knolls(left,right,288.,[&](V root,double w,double h,int seed,int side){
    FColony patch(b,seed);
    V stone=FMath::Lerp(V(.079,.141,.113),V(.225,.244,.237),patch.R());
    patch.Limestone(root,V(w*1.038,w*.88,h),stone,13,patch.R(0.,6.),patch.R(-.47,.44));
    // The cap and two eroded shelves survive even outside the near gardens.
    for(int k=0;k<3;k++){
       const V axis=Horizontal(-side*1.570796+1.17*(k-1));
       const V block=root+axis*(w*patch.R(.63,.88))+Up*(h*patch.R(.14,.31));
       const V half(w*patch.R(.34,.6),w*patch.R(.29,.46),h*patch.R(.34,.59));
       patch.Limestone(block,half,stone*patch.R(.67,1.28),8,patch.R(0.,7.),patch.R(.0,3.1));
       // A compact stock on each ledge. Heights are measured from the lip
       // of the same deformed mesh, never suspended over a sand patch.
       const V spot=block+Up*(half.Z*.89);
       patch.Antlers25(spot,patch.R(1.49,2.71),patch.PickColor(),patch.R(0.,6.),3);++clusters;
    }
 });
}
// Desktop-like branching forms near the rider. Never replace the rock when
// the high-detail colonies are streamed: all close roots follow that rock.
void Close(FPatch& out,double left,double right){
 FBrush& b=out.Batch;
 int elaborate=0;
 Knolls(left,right,96.,[&](V root,double w,double h,int seed,int side){
    FColony garden(b,seed^0x85a75);
    const V front=root+Up*(h*.925)+V(.093*w,.035*w,0.);
    const double a=garden.R(.0,6.28);
    const double scale=garden.R(2.41,3.91);
    if(elaborate<3&&b.P.Num()<9330){
       garden.Crown(front,scale,garden.PickColor(),garden.Chance(.25));++elaborate;
    }else garden.Antlers25(front,scale,garden.PickColor(),a,5);
    ++out.Fans;
    for(int j=0;j<5&&b.P.Num()<13500;j++){
       const V along=Horizontal(a+j*2.399963);
       const double u=garden.R(.39,.78);
       const V foot=root+along*(u*w)+Up*((.938-u*u*.456)*h);
       const double span=scale*garden.R(.38,.79);
       if(j==3&&garden.Chance(.41))garden.Sponges(foot,span*.98);
       else garden.Antlers25(foot,span,garden.PickColor(),a+j*1.799,4);
       ++out.Fans;
    }
    if(b.P.Num()>13400)return;
    V lower=root-V(0.,side*(w+garden.R(.7,1.96)),0.);
    lower.Z=Receiver(lower.X,lower.Y)-.45;
    V base(w*.324,w*.292,h*.424);
    garden.Limestone(lower,base,V(.17,.204,.14),10,seed%211,a);
    garden.Antlers25(lower+Up*(.87*base.Z),garden.R(1.2,2.25),garden.PickColor(),a,5);
    garden.Grass(lower+V(base.X*.748,0.,.49),garden.R(1.7,3.34),true);
    if(b.P.Num()<12500&&garden.Chance(.61)){
       const V detached=lower+V(1.81*base.X,.41*base.Y*side,.0);
       V shelf=detached;shelf.Z=Receiver(shelf.X,shelf.Y)-.32;
       garden.Limestone(shelf,base*.734,V(.137,.191,.187),8,seed%37,a+.4);
       if(garden.Chance(.638))garden.Sponges(shelf+Up*(.564*base.Z),scale*.52);
       else garden.Antlers25(shelf+Up*(.54*base.Z),scale*.68,garden.PickColor(),a,5);
       ++out.Fans;++out.Stones;
    }
    out.Fronds+=5;out.Stones++;out.Fans++;
 });
}
} // Barrier25
