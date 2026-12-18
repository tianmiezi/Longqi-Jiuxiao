// A second biological scale is part of the 288 m surveyed page itself.
// The small reef neighbourhood can arrive or leave without emptying the sea.
namespace Shoals23 {
using namespace Garden;
void Bait(FBrush& b,FVector position,double size,double yaw,int seed,bool silver,bool deep){
 const FVector axis=Dir(yaw),lateral=Z^axis;
 auto place=[&](double x,double y,double z,FLinearColor c){
    const int index=V(b,position+size*(axis*x+lateral*y+Z*z),c,10.+yaw,seed*4.+.49-x);
    b.C[index].A=255;
    if(!b.SwimXY.Num())b.SwimXY.SetNumZeroed(index+1);
    b.SwimXY[index]=FVector2D(x*size*100.,y*size*100.);
    return index;
 };
 auto back=Paint(deep?0x254a5a:0x20475a),flank=Paint(silver?0x89b1b6:0x789f91);
 auto light=Paint(deep?0x70ded9:0xc2c797);
 const auto tip=Paint(silver?0xe9b73d:0x9d9d78);
 // The median fin and split caudal lobes remain separate from the body.
 int nose=place(.48,0.,.014,flank);
 for(int i=0;i<3;i++){
    const double x=i==0?.262:i==1?.032:-.338;
    const double r=i==0?.083:i==1?.094:.022;
    int base=place(x,0.,r*.99,back);
    place(x,.515*r,-.008,flank);
    place(x,.0,-r,light);
    place(x,-.515*r,-.008,flank);
    for(int j=0;j<4;j++){
       const int p=base+j,q=base+(j+1)%4;
       if(i)b.Quad(p-4,q-4,q,p);else b.Tri(nose,p,q);
    }
 }
 int a=place(-.52,0.,.129,tip);
 place(-.414,0.,0.,tip);place(-.52,0.,-.104,tip);
 b.Tri(nose+9,a,a+1);b.Tri(nose+11,a+1,a+2);b.Tri(nose+9,nose+11,a+1);
 int fin=place(-.031,0.,.146,back);b.Tri(fin,nose+5,nose+9);
}
void Range(FJadeChunk& tile,FIntPoint key){
 using namespace JadeField;
 auto& b=tile.Reef[0];b.Map=true;
 FRandomStream g(int32(uint32(key.X)*0x8ab12351u+uint32(key.Y)*0xfe3963cu+136054223u));
 const auto rand=[&](){return double(g.FRand());};
 const FVector o(key.X*288.,key.Y*288.,0.);
 // Coral heads live in colonies. Reeds and streamers prefer fresh water,
 // while higher-latitude shelves get sea pens and glass sponges.
 int oceanSites=0;
 Lagoon23::FColony shelf25(b,g.GetInitialSeed()^0xfe374d4);
 Pools21::Barrier25::Broad(b,tile.WideFans23,o.X,o.Y);
 for(int row25=0;row25<12;row25++)for(int i=0;i<12;i++){
    const double x=o.X+(i+rand())*24.,y=o.Y+(row25+rand())*24.;
    const auto sample=Site(x,y);
    const double wet=sample.Pool-sample.Floor;
    if(wet<3.7||wet>395.)continue;
    bool ocean=sample.Pool<.1;
    const bool ice=sample.Pool>2500.;
    if(ice&&rand()<.79)continue;
    const double field=.46+.48*Wave(x*.74,y*.41)+.29*Wave(y*2.12,-x*1.861);
    if(rand()>.27+1.18*field)continue;
    double edge=FMath::Max(FMath::Abs(Bed(x+2.,y)-sample.Floor),FMath::Abs(Bed(x,y+2.)-sample.Floor));
    if(edge>4.8)continue;
    const auto root=FVector(x,y,Pools21::Receiver(x,y)-.32);
    const double h=FMath::Min(.31*wet,1.62+(2.82+2.14*FMath::Max(0.,field))*rand()),a=rand()*6.28;
    auto dir=Dir(a);
    bool reef=ocean&&wet<84.;
    if(reef&&FMath::Abs(x-17985.)<278.&&FMath::Abs(y-FSites22::Passage25(x))<23.8)continue;
    if(reef&&rand()<.801){
       // Forked colonies and broken rock replace repeated pale plate fans.
       // Use adjacent hues per head and reserve open spaces for sand.
       const auto pigment=shelf25.PickColor();
       const double reach=h*(.56+.37*rand());
       const double radius=h*(.66+.41*rand());
       const auto stone=Blend(Paint(0x324b3f),Paint(0x8f8869),rand());
       const auto anchor=root+Z*(.82*reach);
       const int n=6;
       int first=-1;
       for(int u=0;u<3;u++)for(int j=0;j<n;j++){
          const double az=a+j*UE_DOUBLE_PI/3.;
          const auto face=Dir(az);
          const double pulse=.86+.231*rand()-.07*FMath::Sin(3.*az);
          const auto centre=root+Z*reach*((u==0?-.83:u==1?.39:.838)+.15*ArcRand(g));
          const double scale=radius*pulse*(u==0?.927:u==1?1.:.59);
          const double light=u==0?.281:.442+.327*u+.228*(face|SunVector());
          int p=V(b,centre+face*scale+dir*(.061*u*reach),stone*float(light),.031);
          if(!u&&!j)first=p;
          if(u){const int k=first+(j+1)%n+u*n;b.Quad(p-n,k-n,k,p);}
       }
       for(int j=1;j<n-1;j++)b.Tri(first+2*n,first+2*n+j,first+2*n+j+1);
       // A tapered cluster seen from above or below. Interlocking antlers
       // are retained at a distance, with the dense stock on the near mesh.
       const auto coral=FLinearColor(float(pigment.X),float(pigment.Y),float(pigment.Z),1.f);
       const auto tip=Blend(coral,Paint(0xfee6c7),.354);
       const double span=h*(.59+.3*rand());
       for(int j=0;j<5;j++){
          const auto ax=Dir(a+2.39996*j),side=Z^ax;
          const double q=span*(.76+.48*rand());
          const auto elbow=anchor+(Z*.43+ax*.312)*q;
          for(int k=0;k<2;k++){
             auto across=(k?side:ax)*(.081*q);
             auto t=elbow+(Z*(.357+.181*rand())+ax*.216+side*(k?.207:-.217))*q;
             int u=V(b,anchor-across,coral*.42f,.251);
             V(b,anchor+across,coral*.62f,.251);V(b,elbow+across*.706,coral,.251);
             V(b,elbow-across*.706,coral*.741f,.251);V(b,t,tip,.251);
             b.Quad(u,u+1,u+2,u+3);b.Tri(u+3,u+2,u+4);
          }
       }
       ++tile.WideFans23;
    }else if(wet>82.&&ocean){
       if(rand()<.25){
          auto tip=Paint(0x8bb1a2);
          for(int k=0;k<4;k++){
             const auto p=root+Dir(a+1.93*k)*h*.206;
             b.Frustum(p,p+(Z+Dir(a+k)*.215)*h*(.37+.44*rand()),.054*h,.163*h,tip,5);
          }
          tile.WideFans23++;
       }
    }else if(!ice&&wet<(ocean?127.:83.)){
       // Reeds thin in the darker parts of inland basins.
       for(int k=0;k<(ocean||wet<25.?9:5);k++){
          auto guide=Dir(a+k*2.4);
          const FVector across=Z^guide;
          const auto foot=root+guide*(.156*h*k)-Z*(.11*k);
          const auto middle=foot+(Z*.43+dir*.186)*h;
          const auto apex=middle+(Z*(.32+.51*rand())+guide*.38+dir*.154)*h;
          const auto shade=Blend(Paint(0x30633d),Paint(0x9cb258),rand());
          const FVector w=across*(.039*h+.029);
          int start=V(b,foot-w,shade*.42f,1.55);V(b,foot+w,shade*.537f,1.55);
          V(b,middle+w,shade,1.55,1.23);V(b,middle-w,shade*.914f,1.55,1.23);
          V(b,apex,shade*1.15f,1.55,3.9);b.Quad(start,start+1,start+2,start+3);b.Tri(start+2,start+3,start+4);
          tile.WidePlants23++;
       }
    }
    oceanSites+=ocean?1:0;
 }
 for(int i=0;i<(oceanSites>4?13:6);i++){
    const double x=o.X+16.+256.*rand(),y=o.Y+16.+256.*rand();
    const auto s=Site(x,y);
    const double room=s.Pool-s.Floor;
    if(room<9.64||s.Pool>2450.)continue;
    const double depth=FMath::Min(room*.66,i%4==3?47.+218.*rand():i%3==2?23.+43.*rand():5.+20.*rand());
    const FVector root(x,y,s.Pool-depth);
    const double heading=rand()*6.28;
    const auto axis=Dir(heading),side=Z^axis;
    const int members=12+int(17.*rand());
    const int seed=1+int(22.*rand());
    const bool silver=s.Pool<.1f;
    for(int k=0;k<members;k++){
       const double u=(double(k)/members-.5)*33.;
       const auto p=root+axis*(u+3.42*ArcRand(g))+side*(ArcRand(g)*4.9+2.7*FMath::Sin(.243*u))+Z*(2.2*ArcRand(g));
       bool room23=true;
       for(int j=0;j<4;j++){
          const auto q=p+Dir(.5*UE_DOUBLE_PI*j)*7.;
          const auto a=Site(q.X,q.Y);
          if(a.Floor>p.Z-2.8||a.Pool<p.Z+2.2){room23=false;break;}
       }
       if(!room23||Bed(p.X,p.Y)>p.Z-2.734)continue;
       Bait(b,p,(silver?1.51:1.087)*(.751+.619*rand()),heading+.15*ArcRand(g),seed,silver,depth>87.);
       tile.WideFish23++;
    }
 }
}
}
