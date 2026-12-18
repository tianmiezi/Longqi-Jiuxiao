#include "LongqiXR.h"
#include "FlightMesh.h"
#include "CloudDragon.h"
#include "HornAnchors26.h"
#include "JadeScenery.h"
#include "JadeField.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "XRBrush.h"

namespace VambraceArt26 {
using V=FVector;
using C=FLinearColor;
inline C Dye(uint32 code,double energy=1.){return Jade::Paint(code,energy);}
struct FBone {
 V O=V::ZeroVector,X=V::ForwardVector,Y=V::RightVector,Z=V::UpVector;
 V Vector(const V& p)const{return X*p.X+Y*p.Y+Z*p.Z;}
};
struct FBind {
 V P,N;
 int32 Bone;
};
struct FRing{double x,y,z,w,h;};
// One opaque depth-writing section for both hands. Poses are updated in a persistent vertex buffer.
// Auxiliary draw frames follow the sampled joints without altering the grip pose.
struct FLayer {
 TArray<FBind> Bind;
 TArray<int32> Indices;
 TArray<FVector2D> UV,SurfaceUV,Style;
 int Pattern=0;
 TArray<FColor> Paint;
 int Hand=0,Bone=0;
 int Point(V p,V n,C c,double u){
    UV.Emplace(FMath::Clamp(u,.015,.993),double(Hand));
    SurfaceUV.Emplace(p.X,p.Y);Style.Emplace(double(Pattern),.0);
    Paint.Add(c.ToFColor(false));
    return Bind.Add({p,n.GetSafeNormal(1.e-12,V::UpVector),Slot(Hand,Bone)});
 }
 void Join(int a,int b,int sides){
    for(int j=0;j<sides;j++){
       const int k=(j+1)%sides;
       Indices.Append({a+j,b+j,b+k,a+j,b+k,a+k});
    }
 }
 void Sleeve(std::initializer_list<FRing> rows,int sides,C dark,C glaze,double a,double b,int kind=0){
    Pattern=kind;
    int i=0;
    const double length=(rows.end()-1)->x-rows.begin()->x;
    const double repeats=Bone==0?16.:6.;
    for(auto row:rows){
       const int first=Bind.Num();
       // Split the last meridian so the scale engraving never smears.
       for(int j=0;j<=sides;j++){
          const double arg=2.*UE_DOUBLE_PI*j/sides;
          const double y=FMath::Cos(arg),z=FMath::Sin(arg);
          const V n=V(0.,y*row.h,z*row.w).GetSafeNormal();
          const double light=.56+.28*n.Z-.12*n.Y+.12*FMath::Pow(FMath::Max(0.,n.Z),9.);
          const double t=double(i)/(rows.size()-1.);
          const C dye=Jade::Blend(dark,glaze,light)*float(.83+.17*FMath::Sin(UE_DOUBLE_PI*t));
          Point(V(row.x,row.y+y*row.w,row.z+z*row.h),n,dye,a+(b-a)*t);
          SurfaceUV.Last()=FVector2D(kind==2?(row.x-rows.begin()->x)/length:row.x*(Bone?1.59:.99),
              j*repeats/sides);
       }
       if(i++>0)for(int j=0;j<sides;j++){
          const int r=first+j,l=r-sides-1;
          Indices.Append({l,r,r+1,l,r+1,l+1});
       }
    }
 }
 // Overlapping shield-shaped lamellae with a raised spine and bevel.
 void Leaf(V o,V along,V cross,V out,C edge,C face,double u){
    Pattern=3;
    constexpr int m=8;
    const double shape[][2]={{-.95,.0},{-.65,-.72},{-.16,-1.},{.39,-.81},{1.,.0},{.39,.81},{-.16,1.},{-.65,.72}};
    const int start=Bind.Num();
    for(int j=0;j<2;j++){
       for(auto& v:shape){
          const V n=(out+.33*v[0]*along.GetSafeNormal()+.43*v[1]*cross.GetSafeNormal()).GetSafeNormal();
          const double sweep=.174*FMath::Abs(v[1])+.088*v[0]*v[0];
          const V p=o+(v[0]*along+v[1]*cross)*(j?.85:1.)+out*(j?.082-.75*sweep:-sweep);
          const double lit=FMath::Clamp(.81-.26*v[1]+.11*v[0],.39,1.18);
          Point(p,n,(j?face:edge)*float(lit),u+.013*v[0]);
          SurfaceUV.Last()=FVector2D(v[0],v[1]);
       }
    }
    Join(start,start+m,m);
    const int mid=Point(o-.078*along+out*.154,out,face*1.32f,u);
    SurfaceUV.Last()=FVector2D::ZeroVector;
    for(int j=0;j<m;j++)Indices.Append({start+m+j,start+m+(j+1)%m,mid});
 }
 // In addition to the tracking poses each ray has a metacarpal and
 // three shared hinge rings. No separate finger tubes or gaps at flexion.
 static int Pad(int i){return 20+4*i;}
 static int Slot(int side,int id){return id<20?side*20+id:40+20*side+id-20;}
 static double Reach(int i){return i==0?2.24:i==4?2.54:3.18;}
 static double Radius(int i){constexpr double radii[]={1.09,.948,.988,.922,.79};return radii[i];}
 // Build the same palm-side fan for open and gripped poses. This only
 // derives drawing frames, leaving the actual sampled joints intact.
 static void BuildSkin(const FBone* pose,FBone* skin,int side){
    const double sign=side?1.:-1.;
    const int base=side*20;
    const auto& palm=pose[base];
    skin[base]=palm;
    for(int i=0;i<5;i++){
       const int first=base+1+3*i,root=Slot(side,Pad(i));
       const V bed=i?V(1.13,(i-2.5)*1.54,-.08):V(-3.57,-.98,-.44);
       const V start=palm.O+palm.Vector(bed);
       const double thick=.5*(palm.Y.Size()+palm.Z.Size());
       auto section=[&](V o,V axis,V guide,V fallback){
          const V x=axis.GetSafeNormal(1.e-9,V::ForwardVector);
          V y=(guide-x*(guide|x));
          if(y.SizeSquared()<1.e-5)y=(fallback^x)*sign;
          y=y.GetSafeNormal(1.e-9,V::RightVector);
          return FBone{o,x*thick,y*thick,(x^y)*(thick*sign)};
       };
       auto& stem=skin[root];
       const V delta=pose[first].O-start;
       stem=section(start,delta,i?palm.Y:pose[first].Y,palm.Z);
       stem.X=delta/Reach(i);
       for(int k=0;k<3;k++){
          auto& digit=skin[first+k];
          digit=pose[first+k];
          // During a snap, translation and rotation use different curves.
          // Place the end of every shaft at the next tracked knuckle.
          if(k<2){
             const V path=pose[first+k+1].O-digit.O;
             digit=section(digit.O,path,digit.Y,digit.Z);
             digit.X=path/Length(i,k);
          }
          const FBone& prev=k?skin[first+k-1]:stem;
          const V blend=prev.X.GetSafeNormal()+digit.X.GetSafeNormal();
          const V axis=blend.SizeSquared()>.08?blend:digit.X;
          skin[root+k+1]=section(digit.O,axis,prev.Y+digit.Y,digit.Z);
       }
    }
 }
 void Digit(int i){
    const int stem=Pad(i),first=1+3*i;
    const double r=Radius(i),reach=Reach(i);
    const C shadow=Dye(0x122e37),pine=Dye(0x245955),glaze=Dye(0x408878),lip=Dye(0x805936);
    const C silver=Dye(0x74af96),ivory=Dye(0xf4e3ba),honey=Dye(0xbb925d);
    constexpr int sides=9;
    int prev=-1;
    // The UV seam is duplicated, but each pair of adjacent loops shares
    // actual vertex indices at the knuckle. Only the end loops are capped.
    auto ring=[&](int slot,double x,double w,double h,double z,double u,double along,double light){
       Pattern=0;Bone=slot;
       const int start=Bind.Num();
       for(int j=0;j<=sides;j++){
          const double a=2.*UE_DOUBLE_PI*j/sides;
          const double y=FMath::Sin(a),n=FMath::Cos(a);
          const C dye=Jade::Blend(shadow,glaze,.59+.29*n-.11*y)*float(light);
          Point({x,r*w*y,r*(z+h*n)},{.08,y*h,n*w},dye,u);
          SurfaceUV.Last()={along,6.*j/sides};
       }
       if(prev>=0){
          for(int j=0;j<sides;j++){
             const int a=prev+j,b=start+j;
             Indices.Append({a,b,b+1,a,b+1,a+1});
          }
       }else for(int j=1;j<sides-1;j++)Indices.Append({start,start+j,start+j+1});
       prev=start;
    };
    // Thenar eminence and four raised palmar pads fan out from inside
    // the hand. The ulnar side recedes to follow the little finger.
    ring(stem,.0,1.02,1.12,-.08,.526,.0,.85);
    ring(stem,reach*.44,i?1.122:1.47,i?1.39:1.29,-.045,.465,1.3,.96);
    ring(stem,reach*.79,i?1.069:1.3,1.238,-.04,.421,2.51,1.03);
    double pitch=3.2;
    for(int k=0;k<3;k++){
       const int bone=first+k;
       const double len=Length(i,k),girth=1.-.116*k;
       const double u=.384-.104*k,step=len*1.23;
       ring(stem+k+1,.0,1.063*girth,1.057*girth,.0,u,pitch,.98);
       ring(bone,len*.212,.986*girth,.993*girth,-.03,u-.024,pitch+.212*step,1.05);
       ring(bone,len*.54,.916*girth,.924*girth,-.048,u-.051,pitch+.54*step,.94);
       ring(bone,len*.806,.893*girth,.864*girth,-.038,u-.084,pitch+.806*step,.88);
       if(k==2){
          ring(bone,len*.97,.565,.548,-.076,.085,pitch+step,.89);
          ring(bone,len+.237,.25,.31,-.067,.068,pitch+step+.42,.83);
          for(int j=1;j<sides-1;j++)Indices.Append({prev,prev+j+1,prev+j});
       }
       pitch+=step;
       // Low imbricated knuckle plates overlap the dorsal skin. The
       // outer edge of the joint stays rounded when the finger bends.
       Bone=stem+k+1;
       Leaf({.0,.0,r*girth*1.02},V(-.942*girth,0.,.015),V(0.,r*girth*.83,.0),
            V::UpVector,k?shadow:lip,k?glaze:Jade::Blend(glaze,silver,.23),u);
       Bone=bone;
       if(k!=2)Leaf({len*.40,0.,r*girth*.927},V(-len*.309,0.,.062),V(0.,r*girth*.75,.0),
            V::UpVector,shadow,k?pine:glaze,u-.047);
    }
    // The hooked nail follows a swept cross-section. Broader roots, a
    // pale dorsal keel and a warm, translucent-looking keratin tip keep
    // the silhouette of the dragon's opposing talon without extending
    // the real pinch position by more than a fingertip.
    const double len=Length(i,2),hook=i==0?1.05:i==4?.79:.95;
    const int start=Bind.Num();
    Pattern=4;Bone=first+2;
    for(int step=0;step<=6;step++){
       const double t=step/6.,q=1.-t;
       const double x=len*.34+(.66*len+hook)*(1.-q*q);
       const double z=r*(.45+1.28*t-2.13*t*t);
       const V line=V((.66*len+hook)*2.*q,0.,r*(1.28-4.26*t)).GetSafeNormal();
       const V ridge(-line.Z,0.,line.X);
       const double w=r*(.034+q*(.51+1.38*t)),h=r*(.021+.332*q+.236*t*q);
       const C c=Jade::Blend(honey,ivory,FMath::SmoothStep(.02,.83,t));
       for(int j=0;j<8;j++){
          const double a=2.*UE_DOUBLE_PI*j/8.;
          const double y=FMath::Sin(a),up=FMath::Cos(a);
          const V out=ridge*(w*up)+V::RightVector*(h*y)+line*(.17*t);
          const double spine=j==0?1.205:1.;
          Point(V(x,w*y,z)+ridge*(h*up*spine),out,c*float((.78+.17*up-.087*y)*spine),.123-.094*t);
       }
       if(step)Join(start+8*(step-1),start+8*step,8);
    }
    for(int k=1;k<=6;k++){
       Indices.Append({start,start+k+1,start+k,start+48,start+48+k,start+48+k+1});
    }
 }
 // A pliable web between the thumb and index. Its short, rounded
 // perimeter is stitched to the moving thumb root and first metacarpal.
 void Web(){
    const C dark=Dye(0x193b41),scute=Dye(0x2e6c64);
    Pattern=0;
    constexpr int rows=5;
    int last=-1;
    for(int j=0;j<rows;j++){
       const double t=double(j)/(rows-1.);
       const int begin=Bind.Num();
       const double arc=FMath::Sin(UE_DOUBLE_PI*t);
       for(int v=0;v<2;v++){
          const double sign=v?1.:-1.;
          Bone=1;
          Point({.25+t*1.44,.06,.44*sign},V(.0,.02,sign),scute,.47-t*.066);
          SurfaceUV.Last()={2.*t,.0};
          Bone=0;
          Point({-.82+2.51*t,-2.59-t*.82+.36*arc,-.41-.37*t+sign*(.66-.4*t)},
              V(.0,-.41,sign),v?scute:dark,.47-t*.066);
          SurfaceUV.Last()={2.*t,1.4};
          Bone=Pad(1);
          Point({.21+t*1.74,-.31,.48*sign-.28},V(.0,-.18,sign),scute,.45-t*.064);
          SurfaceUV.Last()={2.*t,2.3};
       }
       if(j){
          for(int p=0;p<2;p++){
             const int a=last+p,b=begin+p;
             Indices.Append({a,a+1,b,b,a+1,b+1,a+3,b+3,a+4,b+3,b+4,a+4});
          }
          Indices.Append({last,begin,last+3,last+3,begin,begin+3,
                          last+2,last+5,begin+2,begin+2,last+5,begin+5});
       }
       if(!j||j==rows-1)for(int p=0;p<2;p++){
          const int a=begin+p;
          Indices.Append({a,a+3,a+1,a+1,a+3,a+4});
       }
       last=begin;
    }
 }
 void Glove(int hand){
    Hand=hand;Bone=0;
    const C deep=Dye(0x112932),steel=Dye(0x244752),base=Dye(0x32736f),sea=Dye(0x438b7c);
    const C slate=Dye(0x173742),pine=Dye(0x3a6865),bronze=Dye(0x51341f),gold=Dye(0xc19d63),rim=Dye(0x926737);
    Sleeve({{-10.38,.0,-.24,2.61,2.10},{-9.98,.0,-.25,2.93,2.36},{-8.9,.0,-.25,2.96,2.41},
       {-5.6,.0,-.13,2.84,1.98},{-3.3,.0,-.12,3.1,1.85},{-1.1,-.17,-.22,3.67,1.81},
       {1.22,-.12,-.06,3.98,1.69},{3.29,-.2,-.09,3.91,1.47},{3.87,-.29,.0,3.54,1.06},{4.24,-.35,0.,2.79,.23}},16,deep,pine,.99,.356);
    // End the palm inside the finger pads with a closed distal face.
    const int distal=Bind.Num()-17;
    for(int i=1;i<15;i++)Indices.Append({distal,distal+i,distal+i+1});
    // A narrow chased collar sits under the scalloped edge of the cuff.
    Sleeve({{-6.85,0.,-.23,2.82,2.04},{-6.62,0.,-.23,3.12,2.29},
       {-6.44,0.,-.23,3.19,2.36},{-6.33,0.,-.23,3.10,2.28},
       {-6.12,0.,-.23,3.07,2.26},{-6.04,0.,-.23,3.15,2.32},
       {-5.89,0.,-.23,3.05,2.25},{-5.79,0.,-.23,2.71,1.94}},20,bronze,gold,.91,.79,2);
    Sleeve({{-9.65,.0,-.24,3.16,2.54},{-8.,.0,-.22,3.21,2.51},{-6.52,.0,-.21,3.03,2.14}},18,slate,base,.89,.76);
    // Stagger the trailing edge. A second row of articulated dark scales
    // overlaps the rear surface so the sleeve has no exposed tubular end.
    Sleeve({{-9.1,.0,-.23,2.96,2.41},{-10.49,.0,-.23,2.74,2.13},
       {-11.28,.0,-.20,2.19,1.71},{-12.31,.0,-.15,.02,.02}},20,deep,slate,.86,.97,4);
    for(int row=0;row<2;row++)for(int j=0;j<12;j++){
       const double t=(j-2.5+row*.5)*.5235987756;
       const V n(0.,FMath::Sin(t),FMath::Cos(t));
       const double length=row?1.92+.38*n.Z:1.84+.47*n.Z+.14*(j%2);
       const double r=row?3.21:2.64;
       const V anchor(row?-8.47:-10.76,r*n.Y,(r-.57)*n.Z-.22);
       const V fin=V(-length,0.,0.)-n*(row?.215:1.37);
       const C shine=Jade::Blend(slate,sea,.21+.36*row+.11*FMath::Sin(j*1.6));
       Leaf(anchor,fin,V(0.,n.Z,-n.Y)*.91,(n-V::ForwardVector*.44).GetSafeNormal(),
            row&&j%3==0?rim:deep,shine,row?.855:.966);
    }
    for(int row=0;row<5;row++)for(int k=-3;k<=3;k++){
       if(row==0&&FMath::Abs(k)==2)continue;
       const double x=-4.99+row*1.716+.23*FMath::Abs(k);
       const double t=(k+.29*(row&1))*.47;
       const V n(0.,FMath::Sin(t),FMath::Cos(t));
       const double rad=FMath::Clamp(3.83+x*.197,2.90,3.93);
       const double z=1.775-.10*FMath::Max(.0,x)-.032*FMath::Min(.0,x);
       const C dye=Jade::Blend(steel,sea,.57+.26*FMath::Cos(1.37*row+.81*k));
       const double fan=k*.064;
       const V along=V(-1.187-.12*(k==0),-fan,.01);
       const V cross=V(-fan,.94*n.Z,-.92*n.Y);
       Leaf({x,n.Y*rad-.105,z*n.Z-.076},along,cross,n,
            (k==0&&row<2)?rim:deep,dye,.74-row*.074);
    }
    // The jade clasp follows the axial keel. Two tapered bronze arms
    // run down the outside of the cuff, visible when holding the horn.
    for(double s:{-1.,1.}){
       const V n(.0,s*.564,.826);
       Leaf({-6.84,s*1.86,1.79},V(-1.76,s*.69,-.19),V(.31,s*.419,-.287),n,
            bronze,rim,.816);
       Leaf({-6.89,s*1.87,1.887},V(-1.44,s*.572,-.138),V(.14,s*.217,-.14),n,
            bronze,Dye(0x41776e),.818);
    }
    Leaf({-6.66,.0,2.217},V(-2.05,0.,.063),V(0.,1.125,0.),V::UpVector,gold,rim,.736);
    Leaf({-6.49,.0,2.343},V(-1.468,0.,.085),V(.0,.815,.0),V::UpVector,bronze,Dye(0x5bb299),.71);
    // Wrap small lamellae onto the thumb side, prominent in a riding grip.
    for(int row=0;row<4;row++)for(int k=0;k<2;k++){
       const double t=-1.76-.48*k+.134*(row&1);
       const V n(0.,FMath::Sin(t),FMath::Cos(t));
       const double x=-4.91+row*1.52;
       const double r=FMath::Clamp(3.95+.183*x,3.03,3.83);
       Leaf({x,r*n.Y,1.84*n.Z-.09},V(-1.03,.0,.0),V(.0,n.Z,-n.Y)*.67,n,
          row==0?rim:deep,Jade::Blend(steel,sea,.44+.19*FMath::Cos(double(k+row))),.72-row*.09);
    }
    Web();
    for(int i=0;i<5;i++)Digit(i);
 }
 static double Length(int finger,int joint){
    constexpr double L[][3]={{3.1,2.76,2.3},{3.74,2.25,1.98},{4.04,2.63,2.2},{3.88,2.45,2.05},{3.24,1.96,1.82}};
    return L[finger][joint];
 }
 FFlightSurface Surface(){
    TArray<V> p,n;
    TArray<FProcMeshTangent> tangents;
    for(auto& b:Bind){
       p.Add(b.P);n.Add(b.N);tangents.Emplace(V::ForwardVector,false);
    }
    return UFlightMeshComponent::Prepare(p,Indices,n,UV,Paint,tangents,&SurfaceUV,&Style);
 }
};
} // namespace VambraceArt26

struct FVambrace26 {
 using V=FVector;
 using FBone=VambraceArt26::FBone;
 using FLayer=VambraceArt26::FLayer;
 FBone Pose[40];
 FLayer Layer;
 bool Valid[2]{};
 double Z[2]{162.,162.};
 FBone Seated[40];
 FVambrace26(){for(int i=0;i<2;i++)Layer.Glove(i);}
 static Tines26::FSection Section(int side,double z){
    const double t=FMath::Clamp(z-151.,0.,22.);
    const int at=FMath::Min(21,int(t));
    const auto& a=Tines26::Profiles[side][at];const auto& b=Tines26::Profiles[side][at+1];
    return {FMath::Lerp(a.X,b.X,t-at),FMath::Lerp(a.Y,b.Y,t-at),
            FMath::Lerp(a.Rx,b.Rx,t-at),FMath::Lerp(a.Ry,b.Ry,t-at)};
 }
 // The shell draws only hands. Anchors come from exact section intersections
 // on the two existing inner branches of CrownDragon.skin (see Seats26.py).
 // The remote pose follows those branches; raw local hands drive the vehicle.
 void Fit(const Reins::FHand26& h,int side,double dt,const Reins::FClasp26& lock,const FQuat& aligned,const FTransform& tracked,const V& eye){
    if(!h.Tracked)return;
    const double sign=side?1.:-1.;
    const V palm=aligned.RotateVector(h.J[0]);
    const double dock=FMath::SmoothStep(.0,1.,lock.Dock[side]);
    // All free joints belong to the tracking origin after the seat has
    // moved for this frame. No component of the skull's bob is inherited.
    const V realPalm=(h.J[1]+h.J[12])*.5;
    const double width=FMath::Clamp(h.Width/5.92,.70,1.36);
    const double length=FMath::Clamp(FVector::Distance(h.J[12],h.J[1])/9.66,.70,1.38);
    const double thick=FMath::Sqrt(width*length);
    const V palmX=tracked.TransformVectorNoScale(h.Ahead);
    const V palmY=tracked.TransformVectorNoScale(h.Across)*sign;
    const V palmZ=tracked.TransformVectorNoScale(h.Dorsal);
    FBone freePose[16];
    freePose[0]={tracked.TransformPosition(realPalm),palmX*length,palmY*width,palmZ*thick};
    for(int i=0;i<5;i++){
       const int index=i?7+5*(i-1):2;
       for(int k=0;k<3;k++){
          const V a=tracked.TransformPosition(h.J[index+k]);
          const V delta=tracked.TransformVectorNoScale(h.J[index+k+1]-h.J[index+k]);
          const V axis=delta.GetSafeNormal(1.e-8,palmX);
          const V guide=i?palmY:(palmY*.69+palmZ*.72);
          const V tangent=(guide-(axis|guide)*axis).GetSafeNormal(1.e-8,palmY);
          const V normal=(axis^tangent).GetSafeNormal(1.e-8,palmZ)*sign;
          const double stretch=FMath::Clamp(delta.Size()/FLayer::Length(i,k),.43,1.68);
          freePose[1+i*3+k]={a,axis*stretch,tangent*thick,normal*thick};
       }
    }
    if(dock<=0.){
       for(int k=0;k<16;k++)Pose[20*side+k]=freePose[k];
       Valid[side]=true;
       return;
    }
    // Only a recognised grasp can reach this path. Deformation and driven
    // displacement take place in horn space, independently for each hand.
    const V displace=lock.Bound[side]?palm-lock.Home[side]:V::ZeroVector;
    const double lift=FMath::Clamp(displace.Z*.33,-2.75,2.75);
    double& z=Z[side];
    z=Reins::Blend(z,162.+lift,dt,.066);
    const auto ring=Section(side,z);
    const V center(ring.X,sign*ring.Y,z);
    auto at=[side,sign](double elevation){
       auto r=Section(side,elevation);
       return V(r.X,r.Y*sign,elevation);
    };
    const V vertical=(at(z+2.)-at(z-2.)).GetSafeNormal(1.e-8,V::UpVector);
    const V f=(V::ForwardVector-vertical*vertical.X).GetSafeNormal(1.e-8,V::ForwardVector);
    const V b=(vertical^f)*sign;
    const V y=-vertical;
    const double scale=1.92*FMath::Clamp(.91+.09*h.Width/5.92,.948,1.06);
    const double slip=FMath::Clamp(displace.X*.027,-.29,.29);
    const double yaw=-.39+.14*slip+.018*FMath::Clamp(displace.Z,-8.,8.);
    const V x=(f+b*yaw+vertical*(.21+slip*.67)).GetSafeNormal();
    const V u=(x^y).GetSafeNormal()*sign;
    const V down=(u^x).GetSafeNormal()*sign;
    const V root=center-f*9.45+b*(ring.Ry+4.23)-vertical*2.02;
    FBone target[16];
    target[0]={root,x*scale,down*scale,u*scale};
    const V basis=realPalm;
    // Read digit articulation in the palm's own frame. Scale normalisation
    // lets hands of different sizes meet the same section on the horn.
    auto joint=[&](int id){
       const V q=h.J[id]-basis;
       return root+(x*((q|h.Ahead)/length)+down*((q|h.Across)*sign/width)+u*((q|h.Dorsal)/width))*scale;
    };
    for(int i=0;i<5;i++){
       const int index=i?7+5*(i-1):2;
       V pos[4];
       const double slice=z+(2.5-i)*3.54;
       const auto contact=Section(side,slice);
       const V core=at(slice);
       const double rx=contact.Rx,ry=contact.Ry;
       if(i){
          const double pad=i==4?1.28:1.56;
          // A curved tangential wrap. The inner tips curl behind the far
          // surface, opposed by the thumb on the near surface.
          pos[0]=core-f*1.56+b*(ry+pad);
          pos[1]=core+f*(rx+pad-.30)+b*(ry+.68);
          pos[2]=core+f*(rx+pad-.24)-b*(ry+.63);
          pos[3]=core+f*1.47-b*(ry+pad-.25);
       }else{
          pos[0]=root+x*-.97+down*-3.08-u*1.25;
          pos[1]=center-f*(ring.Rx+3.1)+b*2.3+vertical*5.6;
          pos[2]=center-f*(ring.Rx+1.88)-b*2.7+vertical*4.8;
          pos[3]=center-f*(ring.Rx-.82)-b*(ring.Ry+1.95)+vertical*2.2;
       }
       for(int k=0;k<4;k++){
          const V measured=joint(index+k);
          // No snap from a nearby projected hand to a distant world point.
          // Only the final few centimetres use the opposed grip constraint.
          const double w=k?.958:.93;
          pos[k]=FMath::Lerp(measured,pos[k],w);
       }
       for(int k=0;k<3;k++){
          V delta=pos[k+1]-pos[k];
          V axis=delta.GetSafeNormal(1.e-8,x);
          V tangent=(down-(down|axis)*axis).GetSafeNormal(1.e-8,down);
          V normal=(axis^tangent)*sign;
          const double stretch=FMath::Clamp(delta.Size()/FLayer::Length(i,k),.54*scale,1.64*scale);
          target[1+i*3+k]={pos[k],axis*stretch,tangent*scale,normal*scale};
       }
    }
    const double w=Valid[side]&&dock>.12?1.-FMath::Exp(-dt/.027):1.;
    for(int k=0;k<16;k++){
       auto& bone=Seated[20*side+k];
       const auto& t=target[k];
       bone.O=FMath::Lerp(bone.O,t.O,w);bone.X=FMath::Lerp(bone.X,t.X,w);
       bone.Y=FMath::Lerp(bone.Y,t.Y,w);bone.Z=FMath::Lerp(bone.Z,t.Z,w);
    }
    // The free hand is about 35 cm from the eye and the antler about
    // two metres. Interpolate inverse distance so the change in angular
    // size is smooth, without popping, telescoping the fingers or forcing
    // the headset to move. Keep both poses exact at the two endpoints.
    const int base=20*side;
    if(dock>=1.){
       for(int k=0;k<16;k++)Pose[base+k]=Seated[base+k];
    }else{
       const V a=freePose[0].O,b0=Seated[base].O;
       const V observer=tracked.TransformPosition(eye);
       const double ra=FMath::Max(10.,V::Distance(a,observer));
       const double rb=FMath::Max(10.,V::Distance(b0,observer));
       const double t=ra*dock/FMath::Lerp(rb,ra,dock);
       auto frame=[](const FBone& bone){return FRotationMatrix::MakeFromXY(bone.X,bone.Y).ToQuat();};
       const auto rot0=frame(freePose[0]),rot1=frame(Seated[base]);
       const V origin=FMath::Lerp(a,b0,t);
       const FQuat palmRotation=FQuat::Slerp(rot0,rot1,dock);
       for(int k=0;k<16;k++){
          const auto& from=freePose[k];
          const auto& to=Seated[base+k];
          auto& result=Pose[base+k];
          const auto localA=rot0.UnrotateVector(from.O-a);
          const auto localB=rot1.UnrotateVector(to.O-b0);
          result.O=origin+palmRotation.RotateVector(FMath::Lerp(localA,localB,t));
          const FQuat rotation=palmRotation*FQuat::Slerp(rot0.Inverse()*frame(from),rot1.Inverse()*frame(to),dock);
          result.X=rotation.GetAxisX()*FMath::Lerp(from.X.Size(),to.X.Size(),t);
          result.Y=rotation.GetAxisY()*FMath::Lerp(from.Y.Size(),to.Y.Size(),t);
          result.Z=rotation.GetAxisZ()*FMath::Lerp(from.Z.Size(),to.Z.Size(),t)*sign;
       }
    }
    Valid[side]=true;
 }
 FBone Skin[80];
 void Send(UFlightMeshComponent* model){
    for(int side=0;side<2;++side)FLayer::BuildSkin(Pose,Skin,side);
    const auto& vertices=Layer.Bind;
    auto frame=model->AcquirePose(0,vertices.Num());
    for(int k=0;k<vertices.Num();k++){
       const auto& v=vertices[k];
       const auto& bone=Skin[v.Bone];
       const V p=bone.O+bone.Vector(v.P);
       const V n=bone.Vector(v.N).GetSafeNormal(1.e-8,V::UpVector);
       const V x=(FMath::Abs(n.X)>.85?V::RightVector:V::ForwardVector);
       frame.Box+=p;
       frame.Set(k,p,(x-n*(x|n)).GetSafeNormal(),n);
    }
    model->Deform(0,MoveTemp(frame));
 }
};
void ALongqiXR::InitGloves26(){
 if(!HornInput26||Gloves26||Empty)return;
 auto* body=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/XRKit/M_Vambrace26.M_Vambrace26"));
 if(!body){UE_LOG(LogTemp,Error,TEXT("XR_GRIP26 material missing"));AnyFailed=true;return;}
 Jade26=UMaterialInstanceDynamic::Create(body,this);
 Geometry26=MakeShared<FVambrace26>();
 Gloves26=NewObject<UFlightMeshComponent>(this,TEXT("JadeRiderHands"));
 Gloves26->SetupAttachment(RootComponent);Gloves26->SetCastShadow(false);
 Gloves26->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Gloves26->SetCanEverAffectNavigation(false);Gloves26->SetGenerateOverlapEvents(false);
 Gloves26->SetVisibility(false);
 Gloves26->SetMaterial(0,Jade26);
 Gloves26->Publish(0,Geometry26->Layer.Surface());
 Gloves26->RegisterComponent();
 UE_LOG(LogTemp,Display,TEXT("XR_GLOVE26 glove=%d original_tines=2 extra_horns=0 sections=%d"),
    Geometry26->Layer.Indices.Num()/3,Gloves26->GetNumSections());
}
void ALongqiXR::DrawGloves26(double dt){
 if(!Gloves26||!Geometry26||!Spirit)return;
 const bool show=PairOwns26&&!HeadsetOff&&!Background&&
     (Clasp26.Reveal[0]>.001||Clasp26.Reveal[1]>.001);
 if(!show){
    if(Gloves26->IsVisible())Gloves26->SetVisibility(false);
    Geometry26->Valid[0]=Geometry26->Valid[1]=false;
    return;
 }
 // Called after MountAfterFlight so the two components share an exact pose
 // on this frame, including during turns, submerged motion and origin shifts.
 if(Crown&&Crown->IsVisible())Gloves26->SetWorldTransform(Crown->GetComponentTransform());
 else if(Scenery){
    const auto& ride=Spirit->Ride;
    const auto centre=Spirit->Head-JadeField::DrawOrigin(Spirit->Head);
    Gloves26->SetWorldLocationAndRotation((centre+ride.Nose)*100.,ride.Skull);
 }
 const FQuat axis=Origin->GetRelativeRotation().Quaternion();
 const FTransform tracked=Origin->GetComponentTransform().GetRelativeTransform(Gloves26->GetComponentTransform());
 for(int s=0;s<2;s++){
    if(Clasp26.Reveal[s]<.001)Geometry26->Valid[s]=false;
    else if(Tracked26[s].Tracked&&Clasp26.Hidden[s]<=0.)
       Geometry26->Fit(Tracked26[s],s,dt,Clasp26,axis,tracked,Frame.Eye);
 }
 const auto& v=Geometry26->Valid;
 const FLinearColor fade(float(v[0]?Clasp26.Reveal[0]:0.),float(v[1]?Clasp26.Reveal[1]:0.),0.f,1.f);
 const FLinearColor glow(float(Clasp26.Glow[0]),float(Clasp26.Glow[1]),0.f,1.f);
 static const FName cover(TEXT("Coverage")),clasp(TEXT("Clasp"));
 Jade26->SetVectorParameterValue(cover,fade);Jade26->SetVectorParameterValue(clasp,glow);
#if WITH_EDITOR
 if(GripDemo26&&(CheckFrame==52||CheckFrame==84||CheckFrame==126||CheckFrame==188||
     CheckFrame==351||CheckFrame==419||CheckFrame==656||CheckFrame==677)){
    const auto& geo=*Geometry26;
    bool matched=Gloves26->GetNumSections()==1;
    double error=0.;
    for(int j=0;j<2;j++){
       const auto& hand=Tracked26[j];
       const auto& pose=geo.Pose[20*j];
       matched&=geo.Valid[j]&&hand.Tracked;
       if(Clasp26.Bound[j]){
          matched&=Clasp26.Dock[j]>.999&&Crown&&Crown->IsVisible()&&
             Gloves26->GetComponentTransform().Equals(Crown->GetComponentTransform(),.002);
          const auto section=FVambrace26::Section(j,geo.Z[j]);
          const FVector mid(section.X,section.Y*(j?1.:-1.),geo.Z[j]);
          matched&=FVector::Distance(mid,pose.O)<16.;
       }else{
          const auto p=tracked.InverseTransformPosition(pose.O);
          error=FMath::Max(error,FVector::Dist(p,(hand.J[1]+hand.J[12])*.5));
          matched&=(tracked.InverseTransformVectorNoScale(pose.X).GetSafeNormal()|hand.Ahead)>.999;
          for(int f=0;f<5;f++)for(int k=0;k<3;k++){
             const auto q=tracked.InverseTransformPosition(geo.Pose[20*j+1+3*f+k].O);
             error=FMath::Max(error,FVector::Distance(q,hand.J[(f?7+5*(f-1):2)+k]));
          }
       }
    }
    if(!matched||error>.015){UE_LOG(LogTemp,Error,TEXT("XR_CHECK_FAIL pose26 f=%d"),CheckFrame);AnyFailed=true;}
    UE_LOG(LogTemp,Display,TEXT("XR_POSE26 f=%d matched=%d bound=%d free_err_cm=%.5f"),CheckFrame,int(matched),Clasp26.Mask(),error);
 }
#endif
 if(!Gloves26->IsVisible())Gloves26->SetVisibility(true);
 Geometry26->Send(Gloves26);
}
