#pragma once
#include "CoreMinimal.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "JadeField.h"
#if WITH_EDITOR
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif

// Coordinates are metres, with the mouth of the sound at the origin.
namespace Cape {
constexpr int Tile=800;
// World metres. The cloud material, flight bookmarks and test cameras
// share the height of the bank used for the tail-strike passage.
inline constexpr float CloudBase=2920.f,CloudGate=3630.f,CloudTop=7160.f;
// The standalone build uses a thicker middle deck and anvil layer.
inline constexpr float RideCloudBase=3540.f,RideCloudTop=10500.f;
// A lab-only clock. The device always uses the current rider dynamics.
inline bool MatchFlight104(){
#if WITH_EDITOR
 static const bool match=FParse::Param(FCommandLine::Get(),TEXT("XRMatch104")) &&
                         FParse::Param(FCommandLine::Get(),TEXT("XRCheck")) &&
                         FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
 return match;
#else
 return false;
#endif
}
// The original cloud-top bookmark stays above the bank. The vertical
// travel envelope now includes a full view of the planet from orbit.
inline constexpr double CloudLookout=7338.,WorldRadius=6380000.,FlightCeiling=56000000.,SurveyCeiling=FlightCeiling;
inline float S(float a){return FMath::Clamp(a,0.f,1.f);}
inline float Ramp(float a,float b,float x){float t=S((x-a)/(b-a));return t*t*(3.f-2.f*t);}
// Long-period component of M_Breakwater in world metres. Small whitecaps
// pass over the scales without shaking the flight controls or camera.
inline double OceanLift(double x,double y,double t,double depth,bool isle=false){
 if(isle){
    const auto peak=[](double a){double s=FMath::Sin(a);return s+.273*s*s-.1365;};
    double group=.79+.25*FMath::Sin(.0062*x+.0042*y-.084*t+.71);
    const double surf=Ramp(1,16,depth)*(2.12*peak(.034*x+.015*y-.604*t+.2)
         +1.41*peak(.056*x-.018*y-.760*t+1.93)+.86*peak(.039*x+.074*y-.906*t-1.46));
    const double shelter=1.-.966*Ramp(15040.,15350.,x)*Ramp(16050.,15490.,x)*Ramp(175.,492.,y)*Ramp(1360.,997.,y);
    return shelter*(surf+Ramp(4,31,depth)*group*(1.31*FMath::Sin(.0211*x+.0092*y-.475*t+.42)
         +.73*FMath::Sin(-.0103*x+.0368*y-.613*t+2.3)));
 }
 const auto crest=[](double a){double s=FMath::Sin(a);return s+.22*s*s-.11;};
 return Ramp(1,13,depth)*(1.32*crest(.034*x+.015*y-.604*t+.2)
          +.90*crest(.056*x-.018*y-.760*t+1.93)+.57*crest(.039*x+.074*y-.906*t-1.46));
}
inline float N(float x,float y){return FMath::PerlinNoise2D(FVector2D(x+58.34f,y-33.71f));}
inline float T(float x,float y,float size){return N(x/size,y/size);}
inline float Join(float a,float b,float f){float q=FMath::Max(0.f,1.f-FMath::Abs(a-b)/f);return FMath::Max(a,b)+q*q*f*.25f;}
inline float Shape(float x,float y,float cx,float cy,float rx,float ry,float h,float skew=0){
 float u=(x-cx+(y-cy)*skew)/rx,v=(y-cy)/ry;
 return h*(1.f-FMath::Sqrt(u*u+v*v));
}
inline float Mass(float x,float y){
 const float l=T(x,y,482),m=T(y+871,x,194),k=T(x,y,62);
 float a=x+128*l+52*m+13*k,b=y+104*T(y,x,315)+34*T(x,-y,114)+14*T(x+90,y,41);
 float base=Shape(a,b,3350,0,2130,3090,863,.11f);
 base=Join(base,Shape(a,b,1790,-1490,1770,926,492,.42f),132);
 base=Join(base,Shape(a,b,1760,1410,1420,850,705,-.5f),163);
 base=Join(base,Shape(a,b,540,-710,841,491,153,-.21f),72);
 base=Join(base,Shape(a,b,802,825,515,345,143,.41f),85);
 base=Join(base,Shape(a,b,3760,2225,1570,1230,725,-.42f),125);
 base=Join(base,Shape(a,b,4210,-2070,1340,1240,632,.28f),108);
 // Adjacent ridgelines share a watershed. The spine has broad saddles and
 // unequal flanks. Horizontal incision tracks the fall line, not the contour.
 const float u=x+64*l+19*m+3.1f*k;
 const float v=y+57*T(y,x,534)+13*T(-x,y,163)+2.1f*T(y,x,51);
 auto ridge=[](float cross,float run,float span,float top,float lift,float nearSlope,float backSlope){
    const float r=FMath::Abs(run)/span;
    const float drop=FMath::Sqrt(cross*cross+3600.f)-60.f;
    return top-lift*r*(.74f+.26f*r)-drop*(cross<0?nearSlope:backSlope);
 };
 float spineX=3260-.29f*v+143*T(v,156,941);
 float h=ridge(u-spineX,v+364,1160,1498,704,1.24f,.93f);
 h=Join(h,ridge(u-3590-.36f*(v-1070),v-1070,1420,1262,835,1.08f,.89f),227);
 h=Join(h,ridge(u-2790+.28f*(v-112),v-112,784,1130,591,1.14f,.91f),149);
 h=Join(h,ridge(.74f*(u-2140)-.67f*(v+1370),.67f*(u-2140)+.74f*(v+1370),918,962,631,1.04f,1.23f),161);
 h=Join(h,ridge(u-1910-.48f*(v-1250),v-1250,787,811,607,.81f,1.03f),138);
 h=Join(h,ridge(u-1390+.68f*(v+1310),v+1310,712,571,440,.77f,1.08f),136);
 base=Join(base,h,203);
 const float broad=Ramp(21,450,base);
 float along=u*.62f+v*.71f;
 float drift=v*.7f-u*.56f;
 const float cuts=.42f-FMath::Abs(T(along*.49f,drift,239));
 float folds=(.22f-FMath::Abs(T(along*.42f,drift,115)))*.47f+cuts*.62f-.104f;
 folds+=.15f*T(u,v,76)+.055f*T(u,v,32)+.021f*T(u,v,17);
 float rim=Shape(x,y,-43,-143,182,148,21,.17f)+3.8f*T(x,y,51)+2.4f*T(x,y,22);
 rim=Join(rim,Shape(x,y,135,226,210,137,38,-.29f)+5*T(y,x,25),14);
 rim=Join(rim,Shape(x,y,361,-122,123,73,31,-.22f)+4*T(y,x,29),18);
 rim=Join(rim,Shape(x,y,547,168,95,58,13,.28f)+2*T(x,y,31),6);
 rim=Join(rim,Shape(x,y,-112,416,208,111,33,.43f),15);
 base=Join(base,rim,11);
 float rock=base+folds*(2.35f+Ramp(12,140,base)*15+broad*80)+(.35f+3*broad)*k;
 float strata=FMath::Sin((x*.34f-y*.23f+rock)*.53f+1.9f*T(x,y,31));
 float detail=.86f*T(x,y,7)+.29f*T(y,x,2.8f)+.088f*T(x,y,1.18f);
 return FMath::Max(-124.f,rock+(.12f+broad*.38f)*strata+detail*(1+.48f*broad));
}
// Signed offsets in 1/16 metres. Kept alongside the baked meshes so the
// canopy, water, and camera use the same eroded surface as the renderer.
inline constexpr int BedW=1793,BedH=2305;
inline TArray<int16> Basin;
inline FString BasinFile(){return FPaths::ProjectContentDir()/TEXT("Survey/Basin.bin");}
// Eiger NW wall. Source: swissALTI3D, Federal Office of Topography swisstopo.
// Game X south, Y west; LV95 E=2643251-Y N=1162081-X. No scaling.
struct FAlpinePoint {int16 Dm;uint8 Shelter,Snow;};
static_assert(sizeof(FAlpinePoint)==4);
inline constexpr int AlpWidth=2401;
inline TArray<FAlpinePoint> Alps;
inline void ReadAlps(){
 TArray<uint8> bytes;
 if(!FFileHelper::LoadFileToArray(bytes,*(FPaths::ProjectContentDir()/TEXT("Survey/Eiger.bin")))||
    bytes.Num()!=AlpWidth*AlpWidth*sizeof(FAlpinePoint)){
    UE_LOG(LogTemp,Error,TEXT("Missing Eiger terrain grid"));return;
 }
 Alps.SetNumUninitialized(AlpWidth*AlpWidth);
 FMemory::Memcpy(Alps.GetData(),bytes.GetData(),bytes.Num());
}
inline bool AlpineTile(int i,int j){return i>=1&&i<=6&&j>=-3&&j<=2;}
inline float FieldWeight(float x,float y,float z){
 if(Alps.IsEmpty()||x<=800||x>=5600||y<=-2400||y>=2400||z<=14)return 0.f;
 float edge=Ramp(800,2000,x)*Ramp(5600,3920,x)*Ramp(-2400,-1460,y)*Ramp(2400,1020,y);
 // Preserve existing shore, bay and water depths. Keep the core at unit weight.
 return edge*Ramp(14,128,z);
}
inline float Massif(float x,float y,float z){
 float w=FieldWeight(x,y,z);if(w<=0)return z;
 float u=(x-800)*.5f,v=(y+2400)*.5f;
 int a=FMath::Min(2399,int(u)),b=FMath::Min(2399,int(v));u-=a;v-=b;
 const FAlpinePoint* p=Alps.GetData()+a+b*AlpWidth;
 const float h=((1-u)*p[0].Dm+u*p[1].Dm)*(1-v)+((1-u)*p[AlpWidth].Dm+u*p[AlpWidth+1].Dm)*v;
 // The low saddle and the southern continuation meet old ridges gradually.
 return FMath::Lerp(z,FMath::Max(18.f,h*.1f),w);
}
inline void ReadBasin(){
 ReadAlps();
 TArray<uint8> bytes;
 if(FFileHelper::LoadFileToArray(bytes,*BasinFile())&&bytes.Num()==BedW*BedH*2){
  Basin.SetNumUninitialized(BedW*BedH);
  FMemory::Memcpy(Basin.GetData(),bytes.GetData(),bytes.Num());
 }else UE_LOG(LogTemp,Error,TEXT("Cannot read terrain drainage field"));
}
template<class ArrayType>
inline float Interpolate(const ArrayType& arr,int stride,float u,float v){
 int i=int(u),j=int(v);u-=i;v-=j;
 const auto* s=arr.GetData()+j*stride+i;
 return (s[0]*(1-u)+s[1]*u)*(1-v)+(s[stride]*(1-u)+s[stride+1]*u)*v;
}
}
#include "OuterIsles.h"
namespace Cape {
// Relief is continuous across the edges of the cooked island tiles. The
// eroded coast hands off to folded banks and sediment-filled channels. Use
// the same field for the swimming body, camera clearance and rendered bed.
inline float Sounding(float x,float y,float coast){
 if(coast>=-32.f)return coast;
 float u=.843f*x+.538f*y,v=.843f*y-.538f*x;
 float warp=21.f*T(x,y,76.f)+3.7f*T(y,x,19.f);
 float fold=T(u*.48f,v+warp,46.f)+.24f*T(v,u*.64f,16.f);
 float shelf=Ramp(-.085f,.24f,fold);
 float cleft=Ramp(.19f,.012f,FMath::Abs(fold+.24f));
 float ribs=T(u*.57f,v+warp*.34f,11.f);
 float chip=T(x,y,4.9f);
 float ledge=Ramp(-.15f,.19f,ribs);
 float stria=FMath::Sin(.23f*v+.078f*u+3.f*ribs+chip);
 float ridges=7.8f*fold+18.f*shelf-12.f*cleft+4.3f*ledge+2.1f*chip+1.26f*stria;
 float depth=-148.f+54.f*T(x,y,356.f)+26.f*T(y,x,109.f)+ridges;
 // Submarine scarps break along two joint systems. Keep sediment in the
 // lows, cut shelves into exposed faces, and let tributaries intersect the
 // principal channel instead of adding the same detail to every slope.
 const float strike=u*.62f+v*.79f;
 const float joint=T(strike*.48f,v-.24f*u+warp*.39f,16.f);
 const float incision=Ramp(.237f,.018f,FMath::Abs(joint+.044f*chip));
 const float platform=Ramp(-.12f,.19f,fold+ribs*.18f);
 const float fault=Ramp(-.205f,.19f,joint+.064f*chip);
 const float ledgeNoise=.66f*chip+.87f*ribs+1.3f*T(x+14.f,y,27.f);
 const float level=(depth+.061f*u+.124f*v+ledgeNoise)/7.6f;
 const float cut=level-FMath::FloorToFloat(level);
 const float bench=7.6f*(Ramp(.23f,.77f,cut)-cut);
 depth+=(bench*.46f+4.3f*(fault-.5f)-1.38f*incision)*(.29f+.71f*platform)
        -incision*Ramp(-.26f,.08f,fold)*1.46f;
 // The eastern escarpment opens into a winding channel, with asymmetric
 // walls and a sill at its mouth. Keep the axial current clear for a dive.
 float a=x-44100.f,b=y+17680.f;
 if(FMath::Abs(a)<235.f&&FMath::Abs(b)<148.f){
    float across=b+.116f*a+3.6f*FMath::Sin(a*.087f)+2.5f*T(x,y,20.f);
    float edge=FMath::Abs(across)+2.1f*chip+3.4f*ribs;
    float bank=Ramp(5.f,17.f,edge)+.58f*Ramp(16.f,34.f,edge);
    float channel=-125.f-11.f*Ramp(32.f,93.f,a)+1.41f*ribs+1.25f*chip+.57f*stria;
    channel+=bank*(12.6f+5.1f*fold+2.f*ledge+2.f*stria);
    // A lower terrace and an intermittent second tier flank the sill.
    const float wall=Ramp(10.f,16.5f,edge);
    const float spur=Ramp(-.22f,.19f,ribs+.24f*chip+fold*.46f);
    float step=Ramp(12.f,14.4f,edge+chip+1.3f*fold);
    float upper=Ramp(18.f,22.f,edge+2.8f*ribs);
    channel+=wall*((step-.36f)*3.9f+upper*(3.3f+6.4f*spur)+1.8f*chip-4.6f*incision);
    channel-=Ramp(17.f,50.f,a)*Ramp(13.f,4.f,edge)*(4.1f+3.1f*spur);
    float w=(1.f-Ramp(70.f,235.f,FMath::Abs(a)))*(1.f-Ramp(44.f,148.f,FMath::Abs(b)));
    depth=FMath::Lerp(depth,channel,w);
 }
 float blend=Ramp(-32.f,-124.f,coast);
 return FMath::Lerp(coast+Ramp(-32.f,-62.f,coast)*(.28f*ridges-2.f),depth,blend);
}
#include "LongqiField.inl"
inline float Height(float x,float y){
 if(JadeField::Active())return JadeField::Bed(x,y);
 if(LQ::Active())return LQ::Bed(x,y);
 if(Outside(x,y)>0)return Sounding(x,y,Offshore(x,y));
 const float z=Mass(x,y);
 if(z<-32.f)return Sounding(x,y,z);
 if(Basin.IsEmpty()||x<=400||x>=6000||y<=-3600||y>=3600||z<14)return z;
 return Massif(x,y,z+Interpolate(Basin,BedW,FMath::Min(1791.999f,(x-400)*.32f),FMath::Min(2303.999f,(y+3600)*.32f))*.0625f*Ramp(14,60,z));
}
// A surviving cap of rock spans the eastern channel. Both the generated
// mesh and clearance queries sample this cross section in world metres.
struct FSeaSpan {
 static constexpr double X=44132.,Y=-17682.8,Z=-102.1,Half=22.;
 double mid,width,z,radius;
 explicit FSeaSpan(double u){
    const double flank=FMath::Square(u);
    const double foot=flank*flank;
    mid=X+2.45*u+1.23*FMath::Sin(4.7*u)+.38*FMath::Cos(11.*u);
    width=4.25+1.87*flank+.73*FMath::Cos(7.43*u)+.42*FMath::Sin(16.31*u);
    z=Z-1.36*u-2.21*flank-11.*foot+.85*FMath::Sin(7.2*u)+.29*FMath::Cos(18.*u);
    radius=3.66+1.7*flank+5.41*foot+.46*FMath::Sin(11.41*u)+.22*FMath::Sin(21.*u);
 }
 // A soft shoulder outside each lip prevents a step when entering from
 // the side. Retain either the upper or lower passage at the centre.
 static double Clear(FVector p,double floor,double pad){
    if(p.Z> -78.||FMath::Abs(p.X-X)>14.||FMath::Abs(p.Y-Y)>Half)return p.Z;
    const FSeaSpan ring((p.Y-Y)/Half);
    double dx=FMath::Abs(p.X-ring.mid);
    if(dx>ring.width+pad+1.8)return p.Z;
    double taper=Ramp(ring.width+pad+1.8,ring.width+.6*pad,dx);
    double q=FMath::Max(0.,dx-pad)/(ring.width+.63);
    double h=ring.radius*FMath::Sqrt(FMath::Max(0.,1.-q*q*q*q))+.72+pad;
    double alt=p.Z<ring.z&&floor+pad<ring.z-h?FMath::Min(p.Z,ring.z-h):FMath::Max(p.Z,ring.z+h);
    return FMath::Lerp(p.Z,alt,taper);
 }
};
// The visual pillar, flight avoidance and resting paths share the same axis.
inline TArray<FVector> Pillars;
inline bool Clearing(float x,float y){
 if(FMath::Square(x-WorldBench(0).X)+FMath::Square(y-WorldBench(0).Y)<46.f*46.f)return true;
 for(auto& p:Pillars)if(FMath::Abs(x-p.X)<33.&&FMath::Abs(y-p.Y)<33.&&FMath::Square(x-p.X)+FMath::Square(y-p.Y)<1024.)return true;
 return false;
}
inline FVector Face(float x,float y,float d){
 return FVector(Height(x-d,y)-Height(x+d,y),Height(x,y-d)-Height(x,y+d),2*d).GetSafeNormal();
}
inline FString Sector(int i,int j){return FString::Printf(TEXT("Basin_%02d_%02d"),i+2,j+5);}
inline FVector M(float x,float y,float z){return FVector(x*100.,y*100.,z*100.);}
}
