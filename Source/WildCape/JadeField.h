#pragma once
#include "CoreMinimal.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"

// Tiny game-only query surface. No reference to a desktop landscape asset,
// a rendering thread or an Android file that has not been staged as UFS.
namespace JadeField {
enum class EMap : uint8 {None, River, Voyage, Island, Luna33};
inline EMap Current=EMap::None;
inline bool Active(){return Current!=EMap::None;}
inline bool Island(){return Current==EMap::Island;}
inline bool Lunar(){return Current==EMap::Luna33;}
inline float (*MoonBed33)(double,double)=nullptr;
static constexpr double LunarX=17200.,LunarY=14200.,LunarRadius=60000.;
static constexpr double AirlessFloor=-40000.;
inline double Ease(double a,double b,double x){
 const double u=FMath::Clamp((x-a)/(b-a),0.,1.);return u*u*(3.-2.*u);
}
// Only the explicit far approach starts facing the disc. The same
// local-to-rider basis is used by motion and scenery. Tracked eyes and
// controllers remain in their original space, including comfort mode.
inline bool LunarApproach33=false;
inline FQuat ApproachFrame33(double h){
 if(!LunarApproach33||h<=120000.)return FQuat::Identity;
 const double w=Ease(0.,1.,FMath::Loge(h/120000.)/4.106767);
 const FVector side=FRotator(0.,19.5,0.).Quaternion().GetAxisY();
 return FQuat(side,FMath::DegreesToRadians(-97.5*w));
}
// Physical metres are shared by flight, audio, cloud density and orbit.
inline double SoundAltitude(double z){return Lunar()?105000.:z;}
inline double Bell(double x){return FMath::Exp(-x*x);}
inline double Centre(double x){
 return 32.*FMath::Sin(.00718*x+.23)+19.*FMath::Sin(.01346*x-.47)+10.*FMath::Sin(.00349*x+.82);
}
inline double Width(double x){
 return 39.+6.*FMath::Sin(.014*x+.32)+8.*FMath::Cos(.00546*x)
        +186.*Bell((x+365.)/217.)+93.*Bell((x-877.)/173.)+890.*Ease(920.,1310.,x);
}
inline double Stream(double x){return 32.*(1.-Ease(-490.,1020.,x));}
inline double Rapids(double x,double y){
 const double bank=FMath::Abs(y-Centre(x))-Width(x);
 return bank<2.?Stream(x):0.;
}
#include "JadeIslets.inl"
inline double Landform(double x,double y){
 // A gentle upper spillway, still pools and a graded channel all meet the sea at zero.
 const double side=y-Centre(x),d=FMath::Abs(side),w=Width(x);
 const double bank=d-w,edge=Ease(1120.,1540.,x);
 const double ripple=FMath::Sin(.124*x+.166*y)*.85+.53*FMath::Cos(y*.089-x*.082);
 const double contour=FMath::Sin(.016*y-.009*x)+.65*FMath::Sin(x*.0293+.0139*y+.87*FMath::Cos(y*.005));
 const double valley=FMath::Max(bank,0.);
 const double near=Ease(0.,53.,valley)*(8.9+contour*2.8)+Ease(3.,8.,valley)*(.8+.53*ripple);
 const double rock=Ease(7.,285.,valley)*(69.+29.*contour+8.*FMath::Cos(.061*x-.033*y));
 const double spur=Ease(55.,610.,valley)*(256.+72.*FMath::Sin(x*.013+y*.0042)+48.*FMath::Cos(y*.013-x*.0092)+128.*Bell((x+100.)/370.));
 const double ridge=Ease(310.,1400.,valley)*(320.+141.*FMath::Cos(y*.0069+x*.0041)+62.*contour);
 const double bankline=valley*.317*(1.-Ease(10.,127.,valley));
 const double run=Ease(-540.,-1120.,x)*(202.+21.*contour);
 const double retreat=Ease(990.,1350.,x);
 const double inland=Stream(x)+run+bankline+near+(rock+spur+ridge)*(1.-retreat)
         -Ease(0.,FMath::Min(27.,w*.88),-bank)*(17.2+contour*1.47+ripple*.23);
 // A tilted, eroded run of limestone divides the river into dark
 // headlands. The centre of the swimming passage stays clear.
 const double shoulder=Ease(14.,184.,valley)*(1.-retreat);
 const double scar=x+23.*FMath::Cos(.034*y+.006*x)+.18*y;
 const double knuckle=FMath::Abs(FMath::Sin(.0147*scar+.26*contour));
 const double fin=1.-Ease(.13,.95,knuckle);
 const double relief=shoulder*(fin*(45.+14.*contour)+4.*ripple
            +7.*FMath::Sin(.074*scar+.056*y+.7*contour)+3.*FMath::Sin(.19*x-.053*y));
 const double margin=Ease(2.,21.,-bank)*Ease(580.,715.,x)*(1.-Ease(1230.,1405.,x));
 const double sweep=.46*FMath::Sin(.071*x+.093*y+.95*contour)
        +.33*FMath::Sin(.17*y-.034*x+.87*ripple)+.21*FMath::Cos(.201*x-.074*y);
 const double shelf=Ease(.04,.76,sweep)*Ease(6.,19.,d)*(7.+3.6*FMath::Cos(.082*x-.039*y))+
        1.14*sweep+.29*ripple;
 const double sea=-26.-.096*FMath::Max(0.,x-1280.)+contour*3.71+ripple*.47;
 return IslandFloor(x,y,FMath::Max(-1100.,FMath::Lerp(inland+relief,sea,edge)+shelf*margin));
}
// Two submerged, eroded quartzite shelves along the inner lake. The open
// thalweg follows the tour line. The surface, chart bounds and coast stay put.
// Used by collision, sound, the camera and the cached draw mesh together.
inline double LakeShelf21(double x,double y,double z){
 if(x< -299.||x>668.||y< -444.||y>344.||z>=527.)return z;
 const double a=-(x-1380.)*.8660254037844386-(y-620.)*.5;
 const double r=(x-1380.)*.5-(y-620.)*.8660254037844386;
 if(a<910.||a>1770.||FMath::Abs(r)>216.)return z;
 const double w=FMath::Sin(a*.042+r*.027)*3.4+FMath::Sin(r*.079-a*.019)*1.68;
 double cap=z;
 const double foundation=Ease(280.,116.,FMath::Abs(a-1358.))*Ease(132.,69.,FMath::Abs(r));
 cap=FMath::Max(cap,FMath::Lerp(z,490.+w*1.13+3.65*FMath::Cos(.048*a+.024*r),foundation));
 for(int k:{-1,1}){
    const double side=k*r;
    const double th=(k>0?1255.:1458.);
    const double u=a-th;
    const double center=40.+8.*FMath::Sin(.022*a+k)+w+5.*FMath::Cos(.039*a);
    const double d=(side-center)/(side<center?28.:57.);
    const double t=u/(k>0?190.:169.);
    const double q=t*t+d*d;
    if(q>=3.15||side<5.)continue;
    const double fiss=FMath::Abs(FMath::Sin(.060*a+.087*r+.53*FMath::Cos(r*.18)));
    const double fracture=4.1*Ease(.61,.015,fiss);
    const double height=520.+w*1.14-6.*q-12.*Ease(.41,.87,q)-fracture
                      -6.*Ease(.42,.01,d+1.)+2.24*FMath::Sin(a*.132+r*.067);
    const double weight=Ease(3.15,.82,q)*Ease(5.,25.,side);
    cap=FMath::Max(cap,FMath::Lerp(cap,FMath::Min(526.6,height),weight));
 }
 return cap;
}
// Habitat.rgb stores cover, canopy density and a regional third channel.
struct FSite { float Floor,Pool; uint8 Tree,Shade,Snow,Brook;uint8 Blossom=0; };
#include "JadeSitesField22.inl"
struct FChart {
 FSites22 Sites22;
 // Immutable survey shared by gameplay and terrain workers until End() has joined them.
 TArray<uint8> Bytes,Ice,Blossoms,Solids;
 TArray<TArray<int32>> Regions;
 static constexpr int W=2561,H=1921,IceW=1921,IceH=2481;
 bool Load(){
    auto read=[&](TArray<uint8>& d,const TCHAR* p,int n=0){
       return FFileHelper::LoadFileToArray(d,*(FPaths::ProjectContentDir()/TEXT("XRAtlas")/p))&&(!n||n==d.Num());
    };
    if(!Sites22.Load()||!read(Bytes,TEXT("Island.bin"),W*H*8)||!read(Ice,TEXT("IceField.lqh"),IceW*IceH*4)
       ||!read(Blossoms,TEXT("Flowers.lqh"),2049*2049)||!read(Solids,TEXT("Solids.lqh"))||Solids.Num()<8)return false;
    Regions.Reset();Regions.SetNum(64*48);
    const int32* head=reinterpret_cast<const int32*>(Solids.GetData());
    if(head[0]!=0x324c5142||head[1]<1||head[1]>4000)return false;
    int off=8;
    for(int i=0;i<head[1];i++){
       if(Solids.Num()-off<20)return false;
       const auto* v=reinterpret_cast<const int32*>(Solids.GetData()+off);
       int w=v[2],h=v[3],s=v[4];
       if(w<2||h<2||w>12000||h>12000||s<=0||s>16||int64(w)*h*4>Solids.Num()-off-20)return false;
       for(int y=FMath::Max(0,(v[1]+23984)/1000);y<=FMath::Min(47,(v[1]+24016+h*s)/1000);y++)
        for(int x=FMath::Max(0,(v[0]+31984)/1000);x<=FMath::Min(63,(v[0]+32016+w*s)/1000);x++)Regions[x+64*y].Add(off);
       off+=20+4*w*h;
    }
    UE_LOG(LogTemp,Display,TEXT("XR_CHART glacier=%d petals=%d obstacles=%d"),Ice.Num(),Blossoms.Num(),head[1]);
    return off==Solids.Num();
 }
 int Region(double x,double y)const{
    return !Regions.IsEmpty()&&x>=-32000.&&x<32000.&&y>=-24000.&&y<24000.?
       int((x+32000.)*.001)+64*int((y+24000.)*.001):-1;
 }
 bool Nearby(double x,double y)const{
    const int i=Region(x,y);
    return i>=0&&Regions.IsValidIndex(i)&&!Regions[i].IsEmpty();
 }
 bool Contact(double x,double y,double& bottom,double& top)const{
    const int i=Region(x,y);
    if(!Regions.IsValidIndex(i))return false;
    int low=32767,high=-32768;
    for(int offset:Regions[i]){
       const auto* v=reinterpret_cast<const int32*>(Solids.GetData()+offset);
       const int u=FMath::FloorToInt((x-v[0])/v[4]+.5),j=FMath::FloorToInt((y-v[1])/v[4]+.5);
       if(u<0||j<0||u>=v[2]||j>=v[3])continue;
       const auto* column=reinterpret_cast<const int16*>(v+5)+2*(u+j*v[2]);
       if(column[0]<=column[1]){low=FMath::Min(low,int(column[0]));high=FMath::Max(high,int(column[1]));}
    }
    if(low>high)return false;
    bottom=.125*low;top=.125*high;return true;
 }
 uint8 Flower(double x,double y)const{
    const double u=(x+7000.)*.16,v=(y-1300.)*.16;
    if(u<0.||v<0.||u>=2048.||v>=2048.||Blossoms.IsEmpty())return 0;
    const auto* p=Blossoms.GetData()+int(u)+int(v)*2049;
    const double a=u-int(u),b=v-int(v);
    return uint8(FMath::Lerp(p[0]*(1.-a)+p[1]*a,p[2049]*(1.-a)+p[2050]*a,b)+.5);
 }
 FSite Sample(double x,double y)const{
    const double u=1280.+.04*x,v=960.+.04*y;
    if(u<.0||v<.0||u>=W-1||v>=H-1||Bytes.Num()!=W*H*8)return {-406.f,0.f,0,0,0,0};
    const int i=int(u),j=int(v);
    const uint8* q=&Bytes[(i+j*W)*8];
    const double a=u-i,b=v-j;
    auto read=[](const uint8* p){return double(p[0]+256*p[1]);};
    auto sample=[&](int offset){
       const uint8* p=q+offset;
       const double lo=FMath::Lerp(read(p),read(p+8),a);
       const double hi=FMath::Lerp(read(p+W*8),read(p+W*8+8),a);
       return float(FMath::Lerp(lo,hi,b)*.125);
    };
    float bed=sample(0)-4096.f;
    float water=sample(2);
    const uint8* g=q+((b>.5?W:0)+(a>.5?1:0))*8;
    if(water>0.&&water<bed-1.2f)water=0.f;
    const bool ice=x>-10500.&&x< -4500.&&y> -13750.&&y< -6000.;
    const bool southern=x> -6790.&&x<5040.&&y>1680.&&y<13400.;
    if(ice&&!Ice.IsEmpty()){
       const double f=(x+10500.)*.32,h=(y+13750.)*.32;
       const auto* p=reinterpret_cast<const uint16*>(Ice.GetData())+2*(int(f)+IceW*int(h));
       const double dx=f-int(f),dy=h-int(h);
       auto field=[&](int k){
          const auto* s=p+k;
          const double a0=s[0]*(1.-dx)+s[2]*dx,b0=s[2*IceW]*(1.-dx)+s[2*IceW+2]*dx;
          return .125*FMath::Lerp(a0,b0,dy);
       };
       const double edge=FMath::Min(FMath::Min(x+10500.,-4500.-x),FMath::Min(y+13750.,-6000.-y));
       bed=float(FMath::Lerp(double(bed),field(0)-4096.,Ease(.0,26.,edge)));
       const double h2=field(1);
       if(h2>bed-1.2&&h2>0.)water=float(h2);
       else if(water>0.&&bed>water+1.2f)water=0.f;
    }
    if(water>539.9f&&water<540.1f)bed=float(LakeShelf21(x,y,bed));
    Sites22.Relief(x,y,bed,water);
    if(water<.01f)bed=float(FSites22::ReefHeight(x,y,bed));
    return {bed,water,g[5],g[4],uint8(ice?g[6]:0),g[7],uint8(southern?Flower(x,y):0)};
 }
};
inline FChart Survey;
inline FSite Site(double x,double y){
 if(Lunar())return {MoonBed33?MoonBed33(x,y):.0f,float(AirlessFloor),0,0,0,0};
 if(Island())return Survey.Sample(x,y);
 const double h=Landform(x,y);
 return {float(h),float(Rapids(x,y)),uint8(146.+69.*FMath::Sin(.014*x-.013*y)),123,0,uint8(x<1035.?255:0)};
}
inline float Bed(double x,double y){return Lunar()?(MoonBed33?MoonBed33(x,y):.0f):Island()?Survey.Sample(x,y).Floor:float(Landform(x,y));}
inline double Water(double x,double y){return Lunar()?AirlessFloor:Island()?Survey.Sample(x,y).Pool:Rapids(x,y);}
inline double Tide(double x,double y,double t){
 const double factor=Island()?1.:Ease(925.,1420.,x);
 const double g=FMath::Sin(.018*x+.027*y-.203*t),l=FMath::Sin(-.041*x+.019*y-.294*t+.61);
 const double u=x+4.19*g+2.87*l,v=y-2.78*g+3.76*l;
 const double crossWave=FMath::Sin(.028*u+.014*v-.124*t);
 const double a=.231*u+.094*v-.98*t+factor*1.62*crossWave;
 const double b=-.069*u+.378*v-1.48*t+1.98-factor*1.23*crossWave;
 return (.041+.474*factor)*(FMath::Sin(a)+.476*FMath::Sin(b)+.192*FMath::Sin(2.*a+.23))+
         factor*(.82*FMath::Sin(.061*u+.044*v-.596*t+.716*crossWave)+.59*FMath::Sin(.029*u-.021*v-.435*t+.91)
              +.37*FMath::Sin(-.127*u+.075*v-.73*t+1.841)+.29*FMath::Sin(.044*u-.117*v-.639*t-1.63));
}
// Keep the headset and effects in a small local frame above the last
// terrain LOD. Physical positions remain double precision in FOrbitPath.
inline FVector DrawOrigin(const FVector& p){
 return p.Z>98000.?FVector(p.X,p.Y,p.Z-98000.):FVector::ZeroVector;
}
inline void Discard(){MoonBed33=nullptr;Current=EMap::None;Survey=FChart();}
}
