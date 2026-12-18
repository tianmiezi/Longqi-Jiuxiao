#pragma once
#include "CoastalMesh.h"
#include "CapeField.h"
#include "FishSchool.h"

// A reef is anchored to one patch of bathymetry. Adjacent patches sample
// the same world-space sand profile, even when revisited from another side.
namespace Shoal {
inline constexpr int Width=48,Cells=9,Count=Cells*Cells;
inline int Mod(int n){return (n%Cells+Cells)%Cells;}
inline FIntPoint Cell(V at){return {FMath::FloorToInt32(at.X/Width),FMath::FloorToInt32(at.Y/Width)};}
inline int Slot(FIntPoint k){return Mod(k.X)+Mod(k.Y)*Cells;}
// Stream in world metres. A single cell can straddle a bank, a rapid
// and a still pool. Never use the viewer's tidal datum to transform it.
enum class WaterBody:uint8 { Ocean=1, Gravel, Lake, Fen, Firn, Calcite, Nursery, Kelp, Dip };
inline WaterBody BodyAt(double x,double y,double h){
 if(!Cape::LQ::Active())return WaterBody::Ocean;
 if(Cape::LQ::Rimstone::Has(x,y))return WaterBody::Calcite;
 const Cape::LQ::Upland::FLocal u(x,y);
 if(u.Q&&u.Q->Level&&u.Stage()>.03f){
    if(u.Stage()>1450.f&&y< -11600.)return WaterBody::Firn;
    return WaterBody::Gravel;
 }
 if(h>0.||Cape::LQ::Water(x,y)>.1f){
    if(x< -3950.&&y< -5230.)return WaterBody::Firn;
    if(y>7180.&&x< -6930.)return WaterBody::Dip;
    if(y>5780.&&x>6110.)return WaterBody::Fen;
    if((x> -2550.&&x<2530.&&y>= -1940.&&y<2350.)||(x<3350.&&y>7330.))return WaterBody::Lake;
    return WaterBody::Gravel;
 }
 if(y>7420.&&x>4800.&&x<21500.)return WaterBody::Nursery;
 if(y< -11400.||x< -18200.)return WaterBody::Kelp;
 return WaterBody::Ocean;
}
inline double Surface(V p){return Cape::LQ::Active()?Cape::LQ::Water(p.X,p.Y):0.;}
inline double Floor(double x,double y){
   // The sculpted glacial caps are complete meshes. Extruding their
   // navigation envelope into the bed would duplicate the visible cliff.
   const bool valley=Cape::LQ::Active()&&x< -3840.&&x> -7190.&&y< -5100.&&y> -9810.;
   double h=valley?Cape::LQ::BedWithCaps(x,y,false):Cape::Height(x,y);
   if(Cape::LQ::Active()){
      // In the ice gallery the navigation envelope includes the top of
      // the rolled bank. The submerged floor must meet its LOWER edge.
      // Lifting a sand tile to the upper envelope extrudes the entire
      // height of the ice shelf into a striped wall at the waterline.
      if(y<=-8040.&&y>=-12640.&&x>=-8530.&&x<=-7280.&&Cape::LQ::Icefield::Has(x,y)){
         h=FMath::Min(h,double(Cape::LQ::Firn(float(x),float(y),float(h))));
      }
      // Use the baked water graph without a second evaluation of the
      // ground normal. Edge texels without all four levels are dry.
      const double level=Cape::LQ::Water(x,y);
      const double cover=level-h;
      if(cover<.04)return h-1.24;
      const bool thermal=Cape::LQ::Rimstone::Has(x,y);
      const double depth=Cape::Ramp(thermal?.11f:.37f,thermal?1.45f:3.72f,cover);
      const double band=Cape::T(x+.24*y,y,9.2f);
      const double grit=Cape::T(x,y,1.59f);
      const double ripple=.042*FMath::Sin(.93*x+.69*y+3.48*band+.86*grit);
      double relief=.72+.44*band+.145*grit+ripple;
      if(level>.01){
         const auto basin=BodyAt(x,y,h);
         if(basin==WaterBody::Gravel){
            // Bank-attached gravel tongues alternate with scoured troughs.
            double turn=x<0?.978:.07,force=.36;
            Cape::LQ::Upland::Current(x,y,turn,force);
            const double lateral=FMath::Cos(turn)*y-FMath::Sin(turn)*x;
            const double bar=.33*Cape::T(float(lateral*.87+1.39*band),float(x*.362+y*.197),5.27f);
            relief=.42+.36*band+(.162+.137*force)*grit+bar+.174*FMath::Abs(grit);
         }else if(basin==WaterBody::Firn)relief=.48+.25*band+.15*grit;
         else if(basin==WaterBody::Fen||basin==WaterBody::Dip)
            relief=.36+.252*band+.106*Cape::T(x*.713+y*.493,y,4.37f)+.04*grit;
         else if(basin==WaterBody::Lake)
            relief=.342+.311*band+.063*grit+.58*ripple+.097*Cape::T(x,y,36.f);
      }
      return h+FMath::Lerp(thermal?-.11:-.62,(thermal?.18:1.)*relief,depth);
   }
   const double surf=Cape::Ramp(-4.f,-12.f,h);
   const double detail=.42*Cape::T(x,y,11.f)+.05*FMath::Sin(y*1.2+x*.77);
   return FMath::Min(-.42,h+surf*(.62+detail));
}
inline V Horizontal(double a){return V(FMath::Cos(a),FMath::Sin(a),0.);}
struct Garden {
 static constexpr int Density=2,Quads=Density*Width;
 static constexpr double Spacing=1./Density;
 Mesh reef,fish;
 TArray<FBox> ledges;
 TArray<FVector2D> band,depth;
 FRandomStream rng;
 V origin;
 int32 rays=0,schools=0,bodies=0,colonies=0;
 explicit Garden(FIntPoint k):rng(int32(38117u+uint32(k.X)*73856093u+uint32(k.Y)*19349663u)),origin(k.X*Width,k.Y*Width,0.){}
 double R(double low=0.,double high=1.){return rng.FRandRange(low,high);}
 bool Chance(double ratio){return rng.FRand()<ratio;}
 V Place(double x,double y){
    // A small anchor must meet the actual triangle even on a steep bank.
    double u=(x-origin.X)*Density,v=(y-origin.Y)*Density;
    int i=FMath::FloorToInt32(u),j=FMath::FloorToInt32(v);
    if(i<0||j<0||i>=Quads||j>=Quads||reef.P.Num()<(Quads+1)*(Quads+1))return {x,y,Floor(x,y)};
    u-=i;v-=j;
    const V* p=reef.P.GetData()+j*(Quads+1)+i;
    double z=p[0].Z*(1.-FMath::Max(u,v))+p[Quads+2].Z*FMath::Min(u,v)
             +(u>v?p[1].Z*(u-v):p[Quads+1].Z*(v-u));
    return {x,y,z*.01};
 }
 V Spot(){return Place(origin.X+R(0.,Width),origin.Y+R(0.,Width));}
 V PickColor(){
    static const V colors[]={{.95,.302,.091},{.93,.115,.137},{.79,.21,.435},{.46,.227,.764},
                              {.976,.569,.116},{.81,.344,.195},{.256,.524,.682},{.843,.515,.439}};
    return colors[rng.RandRange(0,int(UE_ARRAY_COUNT(colors))-1)]*R(.82,1.07);
 }
 void Sand(){
    // An identical four metre apron on each tile supplies the gradients
    // and the short horizon on both sides of a seam.
    constexpr int n=Quads,border=4*Density;
    float z[n+1+2*border][n+1+2*border];
    for(int j=-border;j<=n+border;j++)for(int i=-border;i<=n+border;i++)
       z[j+border][i+border]=float(Floor(origin.X+i*Spacing,origin.Y+j*Spacing));
    for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
       int x=i+border,y=j+border;
       V p(origin.X+i*Spacing,origin.Y+j*Spacing,z[y][x]);
       V normal=V(z[y][x-1]-z[y][x+1],z[y-1][x]-z[y+1][x],2.*Spacing).GetSafeNormal();
       // Integrate the local horizon in eight sectors, suppressing ambient
       // bounce only where a bank blocks part of the upper hemisphere.
       double open=1.;
       for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
          if(!dx&&!dy)continue;
          double slope=0.;
          for(int r=1;r<=border;r*=2)
             slope=FMath::Max(slope,(z[y+dy*r][x+dx*r]-p.Z)/(r*Spacing));
          if(dx&&dy)slope*=.707107;
          open-=.125*slope/FMath::Sqrt(1.+slope*slope);
       }
       double v=Cape::S(.56+1.18*Cape::T(p.X,p.Y,9.f)+.31*Cape::T(p.X,p.Y,2.f));
       V color=FMath::Lerp(V(.247,.347,.293),V(.824,.696,.463),v);
       double type=-1.;
       if(Cape::LQ::Active())Silts(p,color,type,v);
       int id=reef.Point(p,normal,color,type,open);
       // The lake's vertical break is spanned by the vault. Do not
       // recreate the removed face with the animated sand overlay.
       const bool bypass=Cape::LQ::Active()&&p.X>6442.&&p.X<6533.&&p.Y>1060.&&p.Y<1216.;
       if(i&&j&&!bypass)reef.Strip(id,n+1);
    }
 }
 // Stems share a central spine. Branches narrow and pale toward the growing tips.
 void Stem(V base,V end,double a,double b,V dark,V light,double kind=4.){
    const V axis=(end-base).GetSafeNormal(1.e-10,Up);
    const V x=((FMath::Abs(axis.Z)<.9?Up:V::RightVector)^axis).GetSafeNormal(),y=axis^x;
    for(int j=0;j<2;j++)for(int k=0;k<=5;k++){
       const double t=k*2.*PI/5.;
       V n=x*FMath::Cos(t)+y*FMath::Sin(t);
       V p=j?end+n*b:base+n*a;
       int id=reef.Point(p,j?(n+axis*.34).GetSafeNormal():n,j?light:dark,kind);
       if(j&&k)reef.Strip(id,6);
    }
    int tip=reef.Point(end+axis*(b*.83),axis,light,kind);
    for(int i=1;i<=5;i++)reef.I.Append({tip-i-1,tip,tip-i});
 }
 void Crown(V root,double size,V pigment,bool fan){
    V x=Horizontal(R(-.61,.61)+PI*.5),y=Up^x;
    V axis=(Up+x*R(-.33,.33)+y*R(-.21,.21)).GetSafeNormal();
    const V lip=FMath::Lerp(pigment,V(.993,.825,.598),.33);
    int branches=fan?9:7;
    V hub=root+axis*(size*.21);
    Stem(root-Up*.15,hub,size*.091,size*.073,pigment*.35,pigment*.73);
    for(int k=0;k<branches;k++){
       double u=k*2./(branches-1)-1.;
       V side=fan?x*u+y*R(-.14,.14):Horizontal(k*2.4)*R(.32,.83);
       V start=fan?hub:root+side*(size*.061)-Up*.081;
       V elbow=start+size*(side*.375+axis*R(.16,.33));
       V tip=elbow+size*(side*.32+axis*R(.21,.50));
       Stem(start,elbow,.057*size,.041*size,pigment*.61,pigment*.94);
       Stem(elbow,tip,.043*size,.023*size,pigment,lip);
       // Older antlers carry daughter shoots with much lighter axial corallites.
       const V budColor=FMath::Lerp(pigment,V(.99,.885,.631),.57);
       for(int b=0;b<(fan?4:3);b++){
          const double phi=2.4*(b+5*k)+size;
          V t=FMath::Lerp(start,elbow,.26+.171*b);
          V d=fan?x*FMath::Sin(phi)+y*.26:Horizontal(phi);
          V end=t+size*(axis*(.07+.043*FMath::Cos(phi))+d*.138+side*.056);
          Stem(t,end,.028*size,.017*size,pigment*.63,pigment);
          Stem(end,end+size*(axis*.095+d*.037),.018*size,.01*size,pigment,budColor);
       }
       for(int j=0;j<3;j++){
          V split=FMath::Lerp(elbow,tip,(j+.14)*.29);
          V bud=split+size*((fan?x:Horizontal(2.4*(j+k)))*((j&1?1.:-1.)*R(.08,.18))+axis*R(.133,.253));
          Stem(split,bud,.029*size,.017*size,pigment,lip);
          V growth=fan?x*(.067*FMath::Sin(k+j*2.4)):Horizontal(k+j*2.4)*.087;
          Stem(bud,bud+size*(axis*(.093+.021*FMath::Cos(2.7*k+j))+growth),.018*size,.009*size,lip,budColor);
          if(j!=2)Stem(FMath::Lerp(split,bud,.58),bud+size*(axis*.036-growth*.66),.015*size,.008*size,pigment,budColor);
       }
    }
 }
 void Plate(V p,double size,V pigment){
    // Fluted cup with a scalloped cream rim and a recessed underside.
    const V x=Horizontal(R(0.,6.28)),y=Up^x;
    const double seed=R(0.,6.28);
    const double ring[]={0.,.32,.65,.947,1.,.978,.69,0.};
    const double lift[]={-.126,-.069,.048,.184,.208,.159,-.043,-.222};
    const double light[]={.48,.82,.95,1.12,1.,.92,.53,.30};
    const int sides=size>.81?45:15;
    for(int j=0;j<8;j++)for(int k=0;k<=sides;k++){
       double a=k*2.*PI/sides,s=ring[j];
       const V dir=x*FMath::Cos(a)+y*(.83*FMath::Sin(a));
       const double rim=.116*FMath::Sin(4.*a+seed)+.071*FMath::Sin(7.*a+.51)+.055*FMath::Sin(9.*a+seed);
       const double z=lift[j]+s*(.097*FMath::Cos(a+seed)+.059*FMath::Sin(6.*a+seed))+s*s*(.026*FMath::Sin(14.*a+seed)+.018*FMath::Cos(18.*a));
       const V shade=j==4?FMath::Lerp(pigment,V(1.,.892,.68),.73):pigment*light[j];
       V n=((j<5?Up:-Up)+dir*(j<4?-.42:1.43)).GetSafeNormal();
       int id=reef.Point(p+(dir*(s*(1.+rim))+Up*z)*size,n,shade*(.94+.112*FMath::Sin(19.*a)),5.,s);
       if(j&&k)reef.Strip(id,sides+1);
    }
 }
 void Sponges(V root,double h){
    const V color=Chance(.6)?V(.916,.264,.045):V(.924,.588,.112);
    for(int k=0;k<8;k++){
       V out=Horizontal(k*2.4)*R(.09,.36);
       V base=root+h*(out-Up*.17);
       double tall=h*R(.51,1.17),w=tall*R(.136,.187);
       const V lean=Horizontal(2.8*k+root.Z);
       for(int j=0;j<9;j++)for(int i=0;i<=14;i++){
          const double z[]={0.,.33,.58,.82,.966,1.,.983,.86,.49};
          const double width[]={1.28,1.41,1.04,.99,1.14,.98,.766,.62,.0};
          const double tint[]={.26,.69,.82,.91,1.06,1.32,.63,.18,.016};
          const double a=i*PI/7.,t=z[j],u=k*4.71+root.Z;
          V n=Horizontal(a);
          double rim=.246*FMath::Sin(a+u)+.13*FMath::Cos(4.*a-u)+.08*FMath::Sin(6.*a);
          V p=base+tall*t*(Up+out*.85+lean*(.173*t-.061));
          p+=w*(n*(width[j]*(1.+.121*FMath::Sin(3.*a+u+t*3.)))+Up*(rim*t*t));
          V normal=(j>=6?-n:j==5?Up:n+Up*(.18*rim)).GetSafeNormal();
          int id=reef.Point(p,normal,color*tint[j]*(.86+.17*FMath::Sin(u)),6.,t);
          if(j&&i)reef.Strip(id,15);
       }
    }
 }
 void Grass(V root,double size,bool broad=false){
    if(root.Z> -2.5)return;
    V green=FMath::Lerp(V(.032,.314,.135),V(.371,.478,.043),R());
    int leaves=broad?7:9;
    for(int k=0;k<leaves;k++){
       double h=FMath::Min(-root.Z-1.3,size*R(.47,1.14));
       double a=R(0.,6.28),w=(broad?.143:.05)*R(.65,1.15),stretch=R(.14,.68);
       V x=Horizontal(a),y=Up^x;
       V start=root+x*R(.04,.54)-Up*.22;
       int parts=broad?10:5;
       for(int j=0;j<=parts;j++){
          double t=double(j)/parts,bend=1.24*FMath::Sin(t*4.+a)+t;
          V n=x*FMath::Cos(bend)+y*FMath::Sin(bend),across=Up^n;
          V centre=start+(x*stretch+V(.26,.1,0.))*(h*t*t)+Up*(t*h)+y*(t*.22*FMath::Sin(6.*t+a));
          const double radius=w*(.03+FMath::Sin(PI*FMath::Pow(t,.75)))*(1.+.13*FMath::Sin(23.*t));
          for(int e=-1;e<=1;e++){
             V c=green*((e?.93:1.19)*(.41+.91*t));
             int id=reef.Point(centre+across*(radius*e)+n*(e?0.:radius*.28),n,c,1,t*t*(broad?1.:.319));
             if(j&&e!=-1)reef.Strip(id,3);
          }
       }
    }
 }
 // Roots are sampled right on the ledge mesh so colonies span its folds.
 void Outgrowth(V p,V dir,double extent,int seed){
    FRandomStream detail(seed);
    const V tan=Up^dir;
    const V axis=(Up+.73*dir).GetSafeNormal();
    const V across=axis^tan;
    const V colors[]={V(.878,.171,.064),V(.99,.501,.056),V(.701,.261,.318),V(.24,.458,.108),V(.899,.465,.327)};
    V color=colors[detail.RandRange(0,4)];
    const double size=FMath::Clamp(extent*detail.FRandRange(.14f,.36f),.21,1.04);
    const bool stub=detail.FRand()>.57;
    V root=p-axis*(size*.13);
    for(int j=0;j<(stub?9:11);j++){
       V d=tan*FMath::Cos(2.4*j)+across*FMath::Sin(2.4*j);
       const double r=FMath::Sqrt(j/11.);
       double h=(1.13-.67*r)*detail.FRandRange(.55f,1.07f);
       V tip=root+size*(axis*h+d*r*.79);
       V shade=color*detail.FRandRange(.68f,1.13f);
       if(stub){
          double w=size*(.4-.14*r);
          reef.Ellipse(root+size*(axis*h*.25+d*r*.71),{w,w*.88,w*1.27},shade,7,7.,j);
       }else{
          V mid=FMath::Lerp(root,tip,.53)+size*.082*d;
          V light=FMath::Lerp(shade,V(1.,.777,.369),.39);
          Stem(root,mid,.099*size,.066*size,shade*.35,shade);
          Stem(mid,tip,.068*size,.035*size,shade,light);
          if(!(j%2))Stem(mid,tip+size*(tan*.15-axis*.09),.052*size,.029*size,shade,light);
       }
    }
 }
 // Rounded ledges split by erosion, overhanging at their widest point.
 // Ridge frequency and the upper edge are shared between adjacent rings.
 void Limestone(V root,V scale,V color,int n,double seed,double yaw){
    const V x=Horizontal(yaw),y=Up^x;
    constexpr double h[]={-.98,-.68,-.24,-.05,.167,.274,.41,.594,.731,.92,1.};
    constexpr double w[]={.09,.641,.886,.981,1.042,.973,.911,.948,.827,.528,0.};
    int sides=n*(scale.X>2.4?4:scale.X>1.8?3:2),first=reef.P.Num();
    for(int j=0;j<11;j++)for(int i=0;i<=sides;i++){
       double a=i*2.*PI/sides,c=FMath::Cos(a),s=FMath::Sin(a);
       double cut=.165*FMath::Sin(a*3.+seed)+.097*FMath::Sin(a*6.-seed)
                  +.065*FMath::Sin(a*11.+.57*seed+2.7*h[j]);
       double rim=w[j]*(1.+cut+.057*FMath::Cos(j*2.4+a*8.+seed));
       double step=.127*c+.073*FMath::Cos(a*4.-seed)+.042*FMath::Sin(a*7.+j*.48);
       double z=h[j]+w[j]*step;
       // Meandering strata have common cracks at every height. Round the
       // exposed ends instead of extending slab edges in a straight line.
       double chip=FMath::Pow(FMath::Max(0.,FMath::Sin(a*8.+seed+1.61*FMath::Sin(4.*a)+h[j])),5.);
       double lip=.032*FMath::Sin(a*16.+seed+h[j]*2.76)+.024*FMath::Sin(a*21.-seed+.95*j);
       rim+=w[j]*(lip-.109*chip);
       z+=w[j]*(.071*FMath::Sin(a*9.+seed*.23+1.66*h[j])+lip-.063*chip);
       V p=root+x*((rim*c+.163*h[j])*scale.X)+y*((rim*s+.085*h[j])*scale.Y)+Up*(z*scale.Z);
       V normal=(x*c+y*s+Up*(h[j]+(j==6?-.33:0.))).GetSafeNormal();
       V pigment=color*(.62+.32*z+.16*FMath::Sin(seed+a*5.)+.12*FMath::Cos(7.*a+j));
       pigment*=1.-.36*chip;
       if(j==6) pigment*=.61;
       if(j==7||j==4)pigment*=1.14;
       int id=reef.Point(p,normal,pigment,0.,seed);
       if(i&&j)reef.Strip(id,sides+1);
    }
    // Area-weighted normals preserve the eroded silhouette through the
    // UV seam and allow sunlight to roll smoothly over each shoulder.
    const int stride=sides+1;
    for(int j=1;j<10;j++)for(int i=0;i<=sides;i++){
       int id=first+j*stride+i;
       V along=reef.P[id+(i==sides?1-sides:1)]-reef.P[id+(i==0?sides-1:-1)];
       V rise=reef.P[id+stride]-reef.P[id-stride];
       V norm=(along^rise).GetSafeNormal(1.e-7,reef.N[id]);
       reef.N[id]=(norm+reef.N[id]*.14).GetSafeNormal();
       reef.Tan[id]=FProcMeshTangent(along.GetSafeNormal(),false);
    }
    if(scale.X>1.6&&root.Z>-54.){
       int hash=int(seed*311.+scale.X*113.);
       int count=n>10?10:n>7?3:1;
       for(int k=0;k<count;k++){
          int i=(hash+int(k*sides*.38197))%sides;
          int j=(k%3==0||k>=6)?9:k%3==1?7:4;
          int id=first+j*(sides+1)+i;
          V at=reef.P[id]*.01,dir=Horizontal(yaw+i*2.*PI/sides);
          Outgrowth(at,dir,scale.X,hash+k*337);
          if(scale.X>2.94&&j>6&&k%2==0){
             // Small skirts of staggered plates share the rock's lean.
             FRandomStream keep=rng;
             rng.Initialize(hash+k*591);
             V tint=FMath::Lerp(V(.97,.298,.089),V(.89,.618,.289),R());
             V tangent=Up^dir;
             int m=rng.RandRange(4,8);
             double size=FMath::Clamp(scale.X*.12,.39,.85);
             for(int u=0;u<m;u++){
                double skew=(u-m*.44)*.24;
                V q=at+size*(tangent*skew+dir*R(.03,.51)-Up*(.26*skew+R(.05,.26)));
                Plate(q,size*R(.26,.76),tint*R(.63,1.14));
             }
             rng=keep;
          }
       }
    }
    // Bake soft occlusion onto the local sand lattice once, not every frame.
    V local=(root-origin)*Density;
    double reach=(FMath::Max(scale.X,scale.Y)*.94+1.25)*Density;
    for(int j=FMath::Max(0,int(local.Y-reach));j<=FMath::Min(Quads,int(local.Y+reach));j++)
     for(int i=FMath::Max(0,int(local.X-reach));i<=FMath::Min(Quads,int(local.X+reach));i++){
       V p=reef.P[j*(Quads+1)+i]*.01-root;
       if(FMath::Abs(p.Z)>scale.Z+3.)continue;
       double u=p.Size2D()/(scale.X+.29);
       auto& shade=reef.Tint[j*(Quads+1)+i];
       double factor=.36+.64*Cape::Ramp(.61,1.52,u);
       shade.R=uint8(shade.R*factor);shade.G=uint8(shade.G*factor);shade.B=uint8(shade.B*factor);
     }
 }
 // Cold-water colonies. The feather grows out of sediment. Each leaf has
 // a raised keel, a scalloped outer edge and its own growth direction.
 void Pen(V foot,double h){
    V across=Horizontal(R(.38,2.6)),front=Up^across;
    V lean=Horizontal(R(-1.95,1.14))*R(.12,.62);
    double spread=R(.69,1.32);
    V pigment=FMath::Lerp(V(.987,.479,.14),V(.764,.142,.285),R());
    V ivory(.986,.736,.354);
    auto stem=[&](double u){return foot+h*(Up*u+lean*u*u+front*(.042*FMath::Sin(4.5*u)));};
    Stem(foot-Up*.29,stem(.42),h*.034,h*.026,pigment*.4,pigment);
    Stem(stem(.42),stem(.76),h*.027,h*.018,pigment,ivory);
    Stem(stem(.76),stem(1.),h*.023,h*.009,pigment,ivory);
    for(int i=0;i<26;i++){
       double u=.17+i*.029,t=(u-.135)/.82,dir=i%2?1.:-1.;
       double w=.161*spread*FMath::Pow(FMath::Sin(PI*t),.74)*R(.84,1.14);
       V p=stem(u);
       for(int j=0;j<=5;j++){
          double q=j*.2;
          V center=p+h*(across*(dir*w*q)+Up*(.051*q+.072*q*q)+front*(.042*q*q+.023*dir*q));
          for(int k=-1;k<=1;k++){
             V pos=center+h*(Up*(k*.039*(.56+.61*q))+front*(k?0.:.013));
             V color=FMath::Lerp(pigment,ivory,q*q*(k?.97:.6));
             int id=reef.Point(pos,front,color*(.53+.47*q),8.,u+q*.061);
             if(j&&k>-1)reef.Strip(id,3);
          }
       }
    }
    ++colonies;
 }
 // Tapered hollow glass sponges. The lip rolls over and returns down
 // inside the body so a view from overhead sees a dark central cavity.
 void Glass(V root,double h){
    ledges.Emplace(root-V(1.64*h,1.64*h,.3),root+V(1.64*h,1.64*h,1.24*h));
    const V pearl=FMath::Lerp(V(.886,.723,.525),V(.37,.81,.835),R());
    int n=rng.RandRange(3,7);
    for(int k=0;k<n;k++){
       V out=Horizontal(k*2.4+root.X);
       double size=h*(k?R(.38,.94):1.),angle=R(.13,.38);
       V foot=root+out*(k?R(.18,.48)*h:0.)-Up*.21;
       constexpr double radius[]={.047,.108,.121,.126,.159,.152,.131,.117,.068,0.};
       constexpr double level[]={-.21,.25,.56,.82,.941,.999,.982,.9,.6,.36};
       constexpr double value[]={.16,.47,.69,.81,.92,1.24,.95,.32,.11,.045};
       for(int j=0;j<10;j++)for(int i=0;i<=18;i++){
          double a=2.*PI*i/18.,t=level[j];
          V dir=Horizontal(a);
          double tilt=.084*FMath::Sin(a+1.6*k)+.018*FMath::Cos(6.*a);
          V p=foot+size*(Up*(t+tilt*t*t)+out*(angle*t*t)+dir*(radius[j]*(1.+.05*FMath::Sin(4.*a+3.*t))));
          V normal=(j==5?Up:j>5?-dir:dir-Up*.13);
          int id=reef.Point(p,normal,pearl*value[j],9.,t);
          if(i&&j)reef.Strip(id,19);
       }
    }
    ++colonies;
 }
 // Sparse colonies on the upstream faces of a cold bank. Grow the
 // branches from the actual cut surface and keep fan tips in the current.
 void Fan(V root,V out,double h,double seed){
    V side=(Up^out).GetSafeNormal(1.e-6,V::RightVector);
    V axis=(Up*.82+out*.67).GetSafeNormal();
    V amber=FMath::Lerp(V(.82,.196,.047),V(.977,.56,.216),.51+.41*FMath::Cos(seed));
    V tip(.81,.724,.467);
    V stem=root+axis*(h*.26);
    Stem(root-out*.092,stem,h*.061,h*.039,amber*.42,amber,10.);
    for(int b=0;b<9;b++){
       double u=.25*b-1.,a=b*2.4+seed;
       V along=(side*(u*.91)+axis*(1.-.39*u*u)+out*(.13*FMath::Sin(a))).GetSafeNormal();
       V elbow=stem+along*h*(.48+.08*FMath::Cos(a));
       V end=elbow+h*(along*.38+axis*(.18+.11*FMath::Sin(a)));
       Stem(stem,elbow,h*.031,h*.019,amber*.77,amber,10.);
       Stem(elbow,end,h*.021,h*.008,amber,tip,10.);
       for(int j=0;j<6;j++){
          double v=j/6.,k=(j&1?1.:-1.);
          V p=FMath::Lerp(stem,end,.29+.69*v);
          V fork=p+h*(along*(.12+.03*FMath::Cos(a+j))+side*(.125*k)+out*(.069*FMath::Sin(j+a)));
          Stem(p,fork,h*.015,h*.009,amber,tip*.81,10.);
          Stem(fork,fork+h*(axis*.079+side*(k*.043)),h*.009,h*.004,tip*.76,tip,10.);
       }
    }
    ++colonies;
 }
 // The mantle has a curved hinge, fine ribs and a scalloped edge.
 void Shell(V p,double r,double a){
    V x=Horizontal(a),y=Up^x;
    V color=FMath::Lerp(V(.59,.306,.136),V(.924,.818,.63),.5+.47*FMath::Sin(a*3.61));
    for(int j=0;j<=4;j++)for(int i=0;i<=16;i++){
       double t=j*.25,b=(i-8)*.154,c=FMath::Cos(b);
       double rib=i%2?.948:1.;
       V dir=x*c+y*FMath::Sin(b);
       V q=p+r*(dir*(t*rib)+Up*(.065+.31*FMath::Sin(PI*t*.87)*c*c+.26*t*(rib-.95)))-Up*.013;
       V normal=(Up+dir*(t-.45)*1.37+y*(.45*FMath::Sin(b))).GetSafeNormal();
       int id=reef.Point(q,normal,color*(i%2?.68:.98),5.,t);
       if(i&&j)reef.Strip(id,17);
    }
 }
 // Interlocking, tilted beds of different thickness. The upper and lower
 // lips share the same fractures so columns read as cut from one outcrop.
 void Scar(V root,V extent,V tint,double yaw,double seed){
    const V along=Horizontal(yaw),side=Up^along;
    constexpr int sides=28;
    const double levels[]={-1.06,-.73,-.46,-.34,-.31,-.08,.21,.29,.38,.69,.76,.87,.94,1.};
    const double rim[]={.28,.79,.91,1.,.79,.94,1.,.91,.97,.99,.94,.75,.51,0.};
    const int start=reef.P.Num();
    for(int j=0;j<14;j++)for(int i=0;i<=sides;i++){
       double a=2.*PI*i/sides;
       double ca=FMath::Cos(a),sa=FMath::Sin(a);
       double k=FMath::Pow(FMath::Pow(ca,4.)+FMath::Pow(sa,4.),-.25);
       double q=levels[j];
       double weather=.094*FMath::Sin(3.*a+seed)+.079*FMath::Sin(7.*a-seed*.4)+.041*FMath::Sin(11.*a+.26*seed+q);
       double crack=FMath::Pow(FMath::Max(.0,FMath::Cos(5.*a+1.72*FMath::Sin(2.*a+seed)+q*.36)),8.);
       double radial=k*rim[j]*(1.+weather-.207*crack+.023*FMath::Cos(seed+a*9.+j*3.1));
       double x=ca*radial+.086*q,y=sa*radial+.072*q;
       double z=q-.13*x+.078*y+rim[j]*(.047*FMath::Sin(4.*a+seed)+.037*FMath::Cos(8.*a+j*.67));
       V p=root+along*(extent.X*x)+side*(extent.Y*y)+Up*(extent.Z*z);
       double light=.93+.14*q-.37*crack;
       if(j==4||j==7)light*=.47;
       int id=reef.Point(p,(along*ca+side*sa+Up*q).GetSafeNormal(),tint*light,0.,seed);
       if(i&&j)reef.Strip(id,sides+1);
    }
    constexpr int stride=sides+1;
    for(int j=1;j<14;j++)for(int i=0;i<=sides;i++){
       int id=start+stride*j+i;
       V v=reef.P[id+(i==sides?1-sides:1)]-reef.P[id+(i? -1:sides-1)];
       V h=reef.P[id+stride*(j<13?1:0)]-reef.P[id-stride];
       reef.N[id]=j==13?Up:((v^h).GetSafeNormal(1.e-8,reef.N[id])+.16*reef.N[id]).GetSafeNormal();
       reef.Tan[id]=FProcMeshTangent(v.GetSafeNormal(1.e-7,along),false);
    }
    if(extent.X>2.3&&FMath::Cos(seed*6.86)>.06){
       int k=FMath::FloorToInt32(FMath::Abs(seed*17.3))%sides;
       int id=start+stride*10+k;
       V p=reef.P[id]*.01,out=Horizontal(yaw+2.*PI*k/sides);
       Fan(p,out,FMath::Min(extent.X*.34,1.48),seed);
    }
 }
 // Cross the channel with a cut-through bed, asymmetrically undercut
 // by the current. Fluting and chipped lips run across adjoining rings.
 void SeaBridge(){
    using Span=Cape::FSeaSpan;
    constexpr int steps=88,sides=48;
    int start=reef.P.Num();
    for(int j=0;j<=steps;j++){
       double u=2.*j/steps-1.;
       Span ring(u);
       for(int i=0;i<=sides;i++){
          double a=i*2.*PI/sides;
          double s=FMath::Sin(a),c=FMath::Cos(a);
          double b=FMath::Pow(FMath::Pow(s,4.)+FMath::Pow(c,4.),-.25);
          double y=Span::Y+u*Span::Half;
          double phase=4.7*a+7.1*u;
          double notch=FMath::Pow(.5+.5*FMath::Sin(19.*u+1.63*FMath::Sin(8.*u)+.55*c),8.);
          double ledge=.23*FMath::Sin(9.*a+.42*FMath::Sin(7.*u))+.12*FMath::Sin(phase);
          double width=ring.width-.61*notch+.22*FMath::Cos(42.*u+phase)+ledge;
          V p(ring.mid+c*b*width,y,ring.z+s*b*(ring.radius+ledge-.39*notch)+.21*FMath::Sin(23.*u+a*8.));
          double patina=Cape::T(p.X+p.Z,p.Y,3.3);
          V pigment=FMath::Lerp(V(.090,.106,.132),V(.269,.238,.194),Cape::S(.43+patina));
          pigment*=(.74+.24*s+.11*FMath::Cos(phase*2.))*(1.-.46*notch);
          int id=reef.Point(p,V(c,0,s),pigment,0.,3.72);
          if(i&&j)reef.Strip(id,sides+1);
       }
    }
    for(int j=1;j<steps;j++)for(int i=0;i<=sides;i++){
       int id=start+(sides+1)*j+i;
       V tangent=reef.P[id+(i==sides?1-sides:1)]-reef.P[id+(i==0?sides-1:-1)];
       V across=reef.P[id+sides+1]-reef.P[id-sides-1];
       reef.N[id]=(across^tangent).GetSafeNormal(1.e-7,reef.N[id]);
       reef.Tan[id]=FProcMeshTangent(tangent.GetSafeNormal(),false);
    }
    for(int sign:{-1,1})for(int j=0;j<5;j++){
       int k=44+sign*(21+3*j);
       int id=start+(sides+1)*k+24+(j&1?1:-1);
       Fan(reef.P[id]*.01,V(-1.,-.21*sign,0.),.82+.91*FMath::Sin(.67*j+1.1*sign)*FMath::Sin(.67*j+1.1*sign),k);
    }
    // Flank boulders meet the ends of the arch below the ambient floor.
    for(int sign:{-1,1}){
       Span bank(sign*.89);
       for(int k=0;k<3;k++){
          V base(bank.mid+(k-1)*4.1,Span::Y+sign*(19.1+k*1.5),-114.8+k*.89);
          double floor=Floor(base.X,base.Y);
          double h=FMath::Max(10.,base.Z-floor+1.3);
          Scar(base,{4.7,4.52,h},V(.15,.17,.198),-.26,2.42*k+sign);
          ledges.Emplace(base-V(6.6,6.6,h),base+V(6.6,6.6,h*1.24));
       }
    }
 }
 void ColdBank(V p,double w){
    V stone=FMath::Lerp(V(.092,.108,.151),V(.214,.181,.153),R());
    double yaw=-.41+R(-.48,.48)+Cape::T(p.X,p.Y,46.f);
    V f=Horizontal(yaw),side=Up^f;
    const int layers=rng.RandRange(3,6);
    for(int i=0;i<layers;i++){
       V base=p+f*(w*R(-.58,.58))+side*(w*R(-.54,.54));
       double size=w*R(.38,1.13),h=size*R(.39,1.07);
       // Keep the channel clear for a swimmer with the camera over the
       // right shoulder. Shift rock roots to the banks before sampling Z.
       const double a=base.X-44100.,sideDist=base.Y+17680.+.0875*a;
       if(FMath::Abs(a)<125.&&FMath::Abs(sideDist)<23.){
          const double flank=sideDist>0.?1.:-1.;
          const double lane=(flank>0.?9.7:5.1)+1.89*size;
          base.Y+=flank*FMath::Max(0.,lane-FMath::Abs(sideDist))*(1.-Cape::Ramp(68.,125.,FMath::Abs(a)));
       }
       base=Place(base.X,base.Y);
       double extent=R(.37,.72);
       V center=base-Up*(h*.14);
       const V clearance(1.87*size+.48,1.87*size+.48,h*1.26);
       ledges.Emplace(center-clearance,center+clearance);
       Scar(center,V(size,size*extent,h),stone*R(.76,1.21),yaw,R(0.,7.));
       if(i<2&&h>.8)Glass(center+Up*h*.88+f*(size*.14),R(.8,1.85));
    }
 }
 void Benthos(){
    // Patchy hard substrate on exposed banks. Sea pens anchor in the
    // hollows between fans of small talus fragments, away from the walls.
    for(int i=0;i<12;i++){
       V p=Spot();
       if(p.Z> -46.)continue;
       const double patch=Cape::T(p.X,p.Y,19.f);
       double angle=Cape::Face(p.X,p.Y,1.4f).Z;
       if(((i<5&&(angle<.89||patch>.09))||angle<.66)&&p.Z<-55.){
          ColdBank(p,R(2.,5.3));
       }else if(angle>.69){
          int count=rng.RandRange(3,8);
          double size=R(.31,1.24);
          for(int k=0;k<count;k++){
             V q=Place(p.X+R(-1.7,1.7),p.Y+R(-1.7,1.7));
             if(k==0&&patch>.07)Glass(q,size*.88);
             else Pen(q,size*R(.51,1.28));
          }
       }
       if(i<7){
          V dark(.111,.128,.169);
          for(int k=0;k<17;k++){
             V q=Place(p.X+R(-2.9,2.9),p.Y+R(-1.9,1.9));
             double a=R(.077,.51)*(k?1.:1.77);
             reef.Ellipse(q-Up*(.09*a),{a,a*R(.49,.79),a*R(.32,.65)},dark*R(.53,2.),k?8:13,0,k,R(-.73,.44));
          }
       }
    }
 }
 void Knoll(V floor,double radius,bool show=false){
    if(floor.Z>-5.||floor.Z<-55.)return;
    const bool deep=floor.Z<-31.;
    double h=FMath::Min(-floor.Z*.56,radius*R(.65,.94));
    radius=FMath::Min(radius,1.59*h);
    const V stone=FMath::Lerp(V(.117,.201,.149),V(.343,.274,.206),R());
    const V root=floor-Up*.26;
    if(floor.Z> -36.)ledges.Emplace(root-V(radius,radius,h),root+V(radius,radius,h+.86));
    Limestone(root,{radius*1.03,radius*.88,h},stone,13,R(0,6.),R(0,3.));
    V colony=PickColor();
    const int lobes=show?9:5;
    for(int k=0;k<lobes;k++){
       V dir=Horizontal(k*2.4+radius);
       double d=k?R(.61,1.05):.19;
       double a=radius*R(.24,.56),z=(k?h*R(.39,.74):h*.91)*(d>.84?.66:1.);
       V centre=root+dir*(d*radius)+Up*(z*.56);
       V block(a,a*R(.64,1.13),z*.68);
       Limestone(centre,block,stone*R(.59,1.4),9,R(0.,24.),R(0.,3.14));
       V crown=centre+Up*(block.Z*.89);
       double scale=FMath::Clamp(a*.76,.49,2.32);
       ++colonies;
       if(k==1||k==3||k==6||(!k&&Chance(.28))){
          for(int j=0;j<4;j++){
             V edge=centre+dir*(a*(.92-.22*j))+Up*block.Z*(.04+.31*j)+((Up^dir)*R(-.56,.56)*scale);
             Plate(edge,scale*(1.06-.134*j),colony*R(.8,1.04));
          }
       }else if(k==4||k==8)Sponges(crown,scale*R(.75,1.14));
       else Crown(crown,scale*R(1.,1.54),PickColor(),k==0||k==5);
       if(show&&k%2)Crown(crown+dir*scale*.18,scale*R(.48,1.04),PickColor(),false);
       V foot=root+dir*(radius*R(1.09,1.61));
       foot=Place(foot.X,foot.Y);
       Limestone(foot,{a*.57,a*.62,a*.42},stone*.82,6,k,k);
       if(!deep)Grass(foot,show?R(1.2,4.4):R(.55,2.7),show||Chance(.39));
    }
 }
 #include "Biotopes.inl"
 bool Lagoon()const{
    return Cape::LQ::Active()&&(origin.X>=15600.&&origin.X<22400.&&origin.Y>-1100.&&origin.Y<4900.);
 }
 double Lane(double x)const{
    return 1475.+2.4*FMath::Sin((x-16000.)*.047);
 }
 void Barrier(){
    // Two arcing reef walls break into outcrops. Keep clearance along
    // the channel and never extrude a head from the deep lake floor.
    const bool terrace=(origin.X>=15936.&&origin.X<16512.);
    const auto mid=origin+V(24.,24.,0.);
    const double separation=mid.Y-Lane(mid.X);
    if(terrace&&FMath::Abs(separation)<61.){
       for(int k=0;k<4;k++){
          double x=origin.X+6.+k*12.+R(-3.,3.);
          for(double sign:{1.,-1.}){
             double y=Lane(x)+sign*(14.+R(-2.,4.)+2.5*FMath::Cos(.076*x+sign));
             if(y<origin.Y||y>=origin.Y+Width)continue;
             V p=Place(x,y);
             if(p.Z>-14.||p.Z<-50.)continue;
             Knoll(p,R(5.8,9.1),true);
             for(int j=0;j<3;j++){
                V q=Place(x+R(-4.,4.),y+sign*R(-8.,-4.));
                Grass(q,R(1.4,4.9),j!=1);
                if(j==0)Fan(q,Horizontal(R(0.,6.28)),R(.8,1.76),j);
             }
          }
       }
    }
    double patch=Cape::T(mid.X,mid.Y,86.f);
    int count=patch<-.23?3:patch>.17?9:6;
    for(int i=0;i<count;i++){
       V p=Spot();
       if(p.Z> -5.||p.Z<-54.||(terrace&&FMath::Abs(p.Y-Lane(p.X))<20.))continue;
       double r=R(2.1,7.4);
       Knoll(p,r,r>5.6);
       if(Chance(.61))Fan(Place(p.X+r*.95,p.Y),Horizontal(R(0.,6.28)),R(.79,2.3),i);
    }
 }
 void Populate(){
    Sand();
    const auto centerBed=Place(origin.X+24.,origin.Y+24.);
    const auto zone=BodyAt(centerBed.X,centerBed.Y,centerBed.Z);
    if(zone!=WaterBody::Ocean){
       InlandEcology(zone);
       // Shelf nurseries still get coral outcrops, away from the eelgrass.
       if(zone==WaterBody::Kelp&&centerBed.Z> -58.)return;
       if(zone!=WaterBody::Nursery&&zone!=WaterBody::Kelp)return;
       if(zone==WaterBody::Nursery&&centerBed.Z> -37.&&Cape::T(centerBed.X,centerBed.Y,91.f)>.07)return;
    }
    // Open a continuous sand channel along the first dive, with much taller
    // outcrops on the banks. Their height varies with measured depth.
    bool garden=!Cape::LQ::Active()&&origin.X>=144.&&origin.X<432.&&origin.Y==0.;
    if(Lagoon())Barrier();
    else if(garden){
       for(int k=0;k<4;k++){
          double x=origin.X+((k&1)?33.:8.)+R(-3.,3.);
          double y=(k<2?8.3:37.5)+FMath::Sin(x*.068)*3.1+R(-2.,2.);
          Knoll(Place(x,y),R(6.9,9.85),true);
       }
       for(int k=0;k<8;k++){
          double x=origin.X+R(1.,47.),y=(k%2?13.:31.)+R(-2.,2.);
          Knoll(Place(x,y),R(1.43,3.25));
       }
    }else{
       V at=Spot();
       if(at.Z>-58.){
          int n=2+int(R(0,3.));
          for(int i=0;i<n;i++)Knoll(Spot(),R(2.,6.4));
       }
    }
    if(!garden)Benthos();
    if(Cell(origin)==Cell({Cape::FSeaSpan::X,Cape::FSeaSpan::Y,0.}))SeaBridge();
    // Sheltered benches on both sides of the eastern sill.
    if(Cell(origin)==Cell({44110.,-17684.,0.})){
       for(int k=0;k<6;k++){
          double x=R(44106.,44121.),y=R(-17689.,-17674.);
          if(FMath::Abs(y+17680.+.116*(x-44100.))<2.5)y+=k%2?3.1:-3.6;
          double scale=R(.81,1.61);
          for(int i=0;i<15;i++){
             V q=Place(x+R(-1.84,1.84),y+R(-1.12,1.12));
             if(i==0)Glass(q,scale*.79);
             else if(i<=4)Pen(q,scale*(i==1?1.:R(.27,.76)));
             else{
                double w=scale*R(.12,.57);
                reef.Ellipse(q,V(w,w*.72,w*.59),V(.19,.172,.159)*R(.66,1.12),8,0,i,R(0.,2.));
             }
          }
       }
    }
    if(Cell(origin)==Cell({44114.,-17691.,0.}))ColdBank(Place(44114.,-17691.),4.23);
    if(Cell(origin)==Cell({44124.,-17674.,0.}))ColdBank(Place(44124.,-17674.),5.24);
    if(Cell(origin)==Cell({44130.,-17690.,0.}))ColdBank(Place(44130.,-17690.),4.57);
    for(int i=0;i<(garden?44:21);i++){
       V p=Spot();
       if(p.Z> -2.8||p.Z<-34.)continue;
       double w=Cape::T(p.X,p.Y,13.);
       if((garden&&FMath::Abs(p.Y-22.)<6.3)||w<-.17)continue;
       bool broad=w>.34;
       const int count=broad?4:7;
       for(int j=0;j<count;j++){
          V q=Place(p.X+R(-2.,2.),p.Y+R(-2.,2.));
          if(q.Z> -36.)Grass(q,broad?R(2.,5.4):R(.68,1.87),broad);
       }
    }
    for(int i=0;i<55;i++){
       V p=Spot();
       if(p.Z>-2.)continue;
       double a=R(.08,.46);
       reef.Ellipse(p,{a,a*R(.53,.93),a*.46},V(.202,.272,.164)*R(.51,1.29),6,0,i,R(0.,6.));
    }
    for(int i=0;i<(garden?210:98);i++){
       V p=origin+V(R(0.,48.),R(0.,48.),R(-28.,-1.45));
       if(i%3==0&&!garden)p.Z=R(FMath::Min(-29.,Floor(p.X,p.Y)),-25.);
       double a=R(.009,.029);
       reef.Ellipse(p,{a,a,a},V(.63,.84,.78),4,3,R(0.,9.));
    }
    // Leave the main sand lane open. Washed-up fragments collect in
    // short drifts off its shoulders. Preserve all school random streams.
    if(garden||Place(origin.X+24.,origin.Y+24.).Z> -39.){
       auto keep=rng;
       rng.Initialize(keep.GetInitialSeed()^0x2eb430);
       for(int k=0;k<(garden?24:12);k++){
          V p=Spot();
          if(garden)p.Y=(k%2?17.4:27.9)+R(-2.75,2.75);
          for(int j=0;j<13;j++){
             V q=Place(p.X+R(-1.6,1.6),p.Y+R(-.71,.71));
             if(q.Z> -3.||q.Z< -37.)continue;
             double w=R(.041,.174);
             if(j%4==0)Shell(q,w*1.18,R(0.,6.28));
             else reef.Ellipse(q,{w,.69*w,.49*w},V(.46,.397,.319)*R(.49,1.26),7,0,j,R(0.,6.));
          }
       }
       rng=keep;
    }
    if(!garden){
       auto keep=rng;
       for(int i=0;i<141;i++){
          V p=Spot();
          if(p.Z>-57.)continue;
          p.Z+=R(1.,FMath::Min(51.,-p.Z-38.));
          double a=R(.009,.031);
          reef.Ellipse(p,{a,a,.76*a},V(.53,.752,.84)*R(.5,1.),4,3,R(0.,8.));
       }
       rng=keep;
    }
    if(garden){
       auto saved=rng;
       for(int i=0;i<16;i++){
          V p=Place(origin.X+R(.2,47.8),(i%2?16.:28.7)+R(-1.7,1.7));
          V pigment=FMath::Lerp(V(.25,.21,.18),V(.754,.623,.433),R());
          for(int j=0;j<18;j++){
             V a=Place(p.X+R(-1.33,1.33),p.Y+R(-.86,.86));
             double w=R(.043,.214)*(j?.88:2.6);
             reef.Ellipse(a,{w,.77*w,.58*w},pigment*R(.57,1.05),6,0,j,R(0.,6.28));
             if(j<4)Grass(a,R(.39,1.51),false);
          }
       }
       rng=saved;
    }
 }
 void Bind(int start,V p,double phase,double scale){
    for(int i=start;i<fish.P.Num();i++){
       const V v=fish.P[i]*.01-p;
       fish.UV[i]={v.X,v.Y};
       band.Emplace(phase,scale);
       depth.Emplace(p.Z,v.Z);
    }
 }
 // A gently arched disc, swept tips, pale underside and two cephalic fins.
 // Local positions are retained so the GPU flexes the fin from root to tip.
 // Painted scutes, a pale plastron and a separate leading edge on each paddle.
 void Turtle(V p,double size,double phase){
    const int first=fish.P.Num();
    auto place=[&](double x,double y,double z){return p+V(x,y,z)*size;};
    auto oval=[&](V c,V radius,V color,int n){
       fish.Ellipse(p+c*size,radius*size,color,n,2);
    };
    const V skin(.366,.425,.221),dark(.084,.112,.049),lip(.777,.713,.406);
    oval({-.083,0.,.021},{.646,.471,.192},dark,22);
    oval({-.084,0.,-.041},{.644,.484,.127},lip,24);
    oval({.527,0.,.009},{.269,.12,.102},skin,12);
    oval({.76,0.,.052},{.194,.143,.141},skin,14);
    oval({.803,0.,-.014},{.144,.123,.073},lip,12);
    for(int j=0;j<3;j++){
       int pieces=j==0?7:j==1?13:22;
       for(int k=0;k<pieces;k++){
          double mid=2.*PI*(k+.18*j)/pieces;
          double shade=.52+.29*FMath::Sin(k*1.735+3.26*j);
          V panel=FMath::Lerp(V(.182,.168,.057),V(.48,.342,.115),shade);
          for(int b=0;b<=5;b++)for(int a=0;a<=6;a++){
             double angle=mid+(a/6.-.5)*6.17/pieces;
             const double bands[]={.01,.411,.768,.99};
             double r=FMath::Lerp(bands[j],bands[j+1],b/5.);
             double height=.028+.193*FMath::Sqrt(1.-r*r)+.014*FMath::Sin(a*PI/6.)*FMath::Sin(b*PI/5.);
             V c=(a==0||b==5)?(j==2?lip*.81:dark):panel*(.94+.22*FMath::Cos(3.*b+angle));
             int id=fish.Point(place(-.086+.655*r*FMath::Cos(angle),.483*r*FMath::Sin(angle),height),Up,c);
             if(a&&b)fish.Strip(id,7);
          }
       }
    }
    for(double side:{-1.,1.}){
       oval({.811,.119*side,.089},{.055,.027,.052},lip,10);
       oval({.819,.139*side,.09},{.036,.018,.036},V(.009,.017,.012),10);
       oval({.834,.155*side,.106},{.009,.007,.009},V(.86,.964,.784),6);
       oval({.922,.051*side,.099},{.011,.012,.006},dark,6);
       for(int k=0;k<5;k++){
          double a=k*.66;
          oval({.74+.121*FMath::Cos(a),.096*side,.078+.078*FMath::Sin(a)},{.026,.012,.017},dark,6);
       }
       for(int fin=0;fin<2;fin++){
          for(int j=0;j<=14;j++){
             double t=j/14.,u=FMath::Sin(PI*FMath::Pow(t,.89));
             double width=(fin?.108:.154)*(.075+u);
             double x=fin?-.37-.41*t:.354-.57*t*t+.084*FMath::Sin(PI*t);
             double y=side*(fin?.199+.396*t:.236+.892*t);
             double z=fin?-.03-.052*t:-.053+.061*u-.056*t;
             for(int k=0;k<=10;k++){
                double a=k*PI*.2;
                V tint=k>=5?lip:((k+j)%3==1?skin*.37:skin);
                if(k==0||k==10)tint=lip*.63;
                int id=fish.Point(place(x+width*FMath::Cos(a),y,z+width*.25*FMath::Sin(a)),Up,tint);
                if(k&&j)fish.Strip(id,11);
             }
          }
       }
    }
    Bind(first,p,phase,-size);
 }
 void Ray(V p,double size,double phase){
    const int start=fish.P.Num();
    const V back(.029,.116,.182),belly(.672,.766,.71),ink(.014,.028,.048);
    auto shape=[&](double x,double y,double z){return p+V(x,y,z)*size;};
    for(int side:{-1,1}){
       for(int j=-20;j<=20;j++){
          const double v=j/20.,t=FMath::Abs(v);
          double front=.423-.15*t-.51*t*t;
          double aft=-.536+.281*t+.102*FMath::Sin(PI*t)-.016*t*t;
          for(int k=0;k<=14;k++){
             double u=k/14.,x=FMath::Lerp(aft,front,u);
             double z=.075*t*t+.017*FMath::Sin(PI*u)+side*(.021+.121*FMath::Exp(-t*t*19.))*FMath::Sin(PI*u)*(1.-t);
             V tint=side<0?belly*(.74+.24*u):back*(.52+.69*u);
             if(side>0&&((k==11&&t<.62&&t>.13)||(k==10&&t>.24&&t<.43)))tint=FMath::Lerp(back,belly,.39);
             if(k<2||t>.94)tint=side>0?back*.57:belly*.63;
             int id=fish.Point(shape(x,v,z),Up*side,tint);
             if(j>-20&&k)fish.Strip(id,15);
          }
       }
    }
    for(int s:{-1,1}){
       V eye=shape(.334,s*.184,.043);
       fish.Ellipse(eye,V(.059,.043,.045)*size,ink,8,2);
       fish.Ellipse(eye+V(.02,.032*s,.012)*size,V(.022,.016,.02)*size,V(.318,.585,.56),6,2);
       for(int j=0;j<=8;j++)for(int k=0;k<=6;k++){
          double t=j/8.,a=PI*k/4.+t*.89;
          double rad=.058*(1.-.46*t);
          V point=shape(.318+.239*t,s*(.14-.034*t+rad*FMath::Cos(a)),-.026+.048*t*t+rad*FMath::Sin(a));
          int id=fish.Point(point,Up,k>=3?belly:back);
          if(j&&k)fish.Strip(id,7);
       }
    }
    for(int j=0;j<=16;j++)for(int k=0;k<=5;k++){
       double t=j/16.,a=PI*2.*k/5.,r=.015*(1.-.93*t);
       int id=fish.Point(shape(-.44-.99*t,r*FMath::Cos(a),r*FMath::Sin(a)-t*.06),Up,back);
       if(j&&k)fish.Strip(id,6);
    }
    Bind(start,p,phase,-size);
    ++rays;
 }
 // Contracting bell with sixteen scallops. The four oral arms are wider
 // and curl independently from the longer threadlike marginal tentacles.
 void Medusa(V p,double size,double phase){
    if(p.Z<Floor(p.X,p.Y)+4.8*size+1.4)return;
    const int start=fish.P.Num();
    const V pearl=FMath::Lerp(V(.191,.654,.936),V(.604,.366,.864),R());
    constexpr int segments=48;
    for(int j=0;j<12;j++)for(int i=0;i<=segments;i++){
       double a=2.*PI*i/segments,b=1.74*FMath::Min(1.,j/9.);
       V dir=Horizontal(a);
       double r=FMath::Sin(b)*(j==10?.92:j==11?.0:1.);
       double crest=.5+.5*FMath::Cos(16.*a);
       double wave=FMath::Pow(r,6.)*(.126*crest+.037*FMath::Sin(5.*a+phase));
       V local=dir*r*(1.-.09*wave)+Up*(.81*FMath::Cos(b)+wave+(j==10?.062:j==11?.24:0.));
       V normal=j>=10?-Up:(dir*r+Up*FMath::Cos(b)).GetSafeNormal();
       V pigment=pearl*(j==9?1.24:j>9?.24:.52+.29*crest);
       int id=fish.Point(p+size*local,normal,pigment);
       if(i&&j)fish.Strip(id,segments+1);
    }
    for(int k=0;k<16;k++){
       bool thick=k%4==0;
       double a=k*PI/8.,length=thick?R(1.34,1.97):R(1.4,3.21);
       for(int j=0;j<=16;j++){
          double t=j/16.,angle=a+t*(thick?4.2:.68);
          V dir=Horizontal(angle),across=Up^dir;
          double reach=thick?.24+.082*FMath::Sin(11.*t+a):.883-.32*t;
          V q=dir*reach-Up*(t*length+.035)+across*(.075*FMath::Sin(10.*t+phase));
          double r=(thick?.096+.054*FMath::Cos(29.*t):.015)*(1.03-.87*t);
          for(int e=-1;e<=1;e++){
             V side=across*e+dir*(e?0.:.79);
             int id=fish.Point(p+(q+side*r)*size,dir,pearl*((thick?.8:.64)*(1.-t*.52)));
             if(j&&e!=-1)fish.Strip(id,3);
          }
       }
    }
    Bind(start,p,phase,-8.-size);
    ++bodies;
 }
 FFishPatch nursery;
 void School(V center,int kind,int count,double length,double yaw=100.){
    const int seed=int32(GetTypeHash(Cell(origin))^uint32(1872391+schools++*73856093));
    bodies+=nursery.Spawn(center,kind,count,length,seed,yaw);
 }
 void Swim(){
    nursery.Begin(Cell(origin),reef.P);
    const V bottom=Place(origin.X+24.,origin.Y+24.);
    auto zone=BodyAt(bottom.X,bottom.Y,bottom.Z);
    if(zone!=WaterBody::Ocean&&zone!=WaterBody::Kelp&&zone!=WaterBody::Nursery){
       Tributaries(zone);return;
    }
    bool bay=!Cape::LQ::Active()&&origin.X>=144.&&origin.X<432.&&origin.Y==0.;
    if(Lagoon()){
       V p=Spot();
       if(p.Z< -12.&&p.Z> -53.){
          double h=FMath::Max(-23.,p.Z+R(5.,9.));
          School({p.X,p.Y,h},rng.RandRange(0,5),rng.RandRange(17,38),R(.35,.62));
          if(Chance(.15))Ray({p.X,p.Y,h+4.},R(1.7,2.9),R(0.,6.28));
       }
    }
    if(bay){
       int n=FMath::RoundToInt(origin.X/Width);
       // Larger pairs feed near the wall. Silver fish use the open channel.
       School(origin+V(23.,29.,-9.),n%3,14,.54);
       School(origin+V(14.,15.,-12.),(n+2)%3,12,.46);
       School(origin+V(37.,11.,-7.4),5,31,.285);
       School(origin+V(37.,35.,-13.8),1,10,.49);
       if(n==5){
          School({258.,21.,-9.35},4,118,.47,1.28);
          School({248.,28.,-10.1},2,8,.59,-1.16);
          School({249.,17.,-10.6},0,9,.64,.85);
       }
       if(n==6)School({309.,19.,-7.9},3,156,.392,-1.15);
       if(n==5)Turtle({267.,24.,-9.4},1.24,.36);
       if(n==6)Turtle({311.,27.,-11.},.96,2.73);
       if(n==5||n==7){
          Ray(origin+V(17.,24.,-6.35),2.84,.13);
          Ray(origin+V(22.,29.,-5.1),1.93,.205);
       }
    }else{
       V p=Spot();
       if(p.Z<-8.)School({p.X,p.Y,R(FMath::Max(-17.,p.Z+4.),-4.6)},rng.RandRange(0,5),rng.RandRange(11,34),.455);
       if(p.Z<-49.){
          School(origin+V(R(9.,39.),R(7.,41.),R(-38.,-27.)),3,Chance(.19)?102:32,.476);
          if(p.Z<-73.&&Chance(.77))School(origin+V(R(9.,39.),R(7.,41.),R(-65.,-49.)),3,42,.398);
          if(p.Z<-77.){
             if(Chance(.75))School(p+Up*R(7.4,17.),6,rng.RandRange(14,37),R(.304,.524));
             for(int j=0;j<4;j++){
                V q=Spot();
                if(q.Z>-76.)continue;
                if(j==0&&q.Z<-119.)School({q.X,q.Y,R(q.Z+14.,-82.)},6,19,.42);
                if(j&&Chance(.39))continue;
                q.Z=R(q.Z+7.5,-56.);
                double size=R(.39,1.18);
                Medusa(q,size,R(0.,6.28));
                if(Chance(.36))Medusa(q+V(R(-3.,3.),R(-4.,4.),R(-2.,1.)),size*.61,R(0.,6.28));
             }
          }
          if(Chance(.53))Ray(origin+V(19.,24.,R(-39.,-28.)),R(2.13,3.48),R(0.,6.28));
       }else if(p.Z<-15.&&Chance(.44))Ray(origin+V(22.,24.,-6.8),R(2.,3.24),R(0.,6.28));
    }
    // Two offshore encounters at the open-water bookmarks.
    if(Cell(origin)==Cell({-20580.,-8147.,0.})){
       School({-20580.,-8150.,-34.1},3,258,.57,1.29);
       School({-20576.,-8136.,-32.4},4,66,.49,-1.92);
       Ray({-20577.,-8134.,-31.5},3.77,0.);
       Ray({-20572.,-8137.,-32.3},2.54,.19);
    }
    if(Cell(origin)==Cell({44124.,-17680.,0.})){
       School({44119.,-17683.,-115.6},6,89,.51,-1.16);
       School({44110.,-17682.,-119.4},6,29,.44,.69);
       Medusa({44112.5,-17679.8,-114.52},1.14,1.41);
       Medusa({44116.,-17677.2,-111.6},.63,3.32);
       Medusa({44124.,-17687.7,-115.6},.87,4.18);
    }
    check(band.Num()==fish.P.Num()&&depth.Num()==band.Num());
 }
};
}
