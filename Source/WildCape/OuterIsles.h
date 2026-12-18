#pragma once
// Six drainage basins in rotated local grids. The two sheltered islands
// and the terrain of the mainland keep their original coordinates.
namespace Cape {
inline constexpr double Limit=56000.;
inline constexpr int TileLo=-18,TileHi=18,TileShift=3;
enum EIsland { Sound, Basalt, Lagoon, Highland, Birch };
struct FIsle {float X,Y,L,W,H,Angle; EIsland Kind;};
inline constexpr FIsle Isles[]={
 {-2480,897,417,194,151,-18,Sound},
 {-2480,-2300,1134,816,160,-32,Lagoon},
 {-6600,3580,3040,1470,1380,-61,Highland},
 { 1070,9450,2520,1310,710,22,Birch},
 {11040,7370,2870,1240,1060,-38,Highland},
 {12920,-1460,2270,1310,662,56,Basalt},
 { 5890,-9970,3190,1680,1480,14,Highland},
 {-4900,-7840,2270,1020,724,51,Birch}
};
struct FBench {float X,Y,Size;};
inline constexpr FBench Benches[]={
 {-2480,891,63},{-2306,850,49},{-6600,3580,31},{1070,9450,34},
 {11040,7370,32},{12920,-1460,38},{5890,-9970,33},{-4900,-7840,38}
};
// Each local relief stays in the high-resolution source atlas. Only
// world placement changes. The inverse is shared by flight and tides.
struct FReach {
 float U,V;int West,South,East,North;float X,Y,Scale,Vertical;
 bool Contains(float x,float y)const{return x>=West*Tile&&x<East*Tile&&y>=South*Tile&&y<North*Tile;}
 float Easting(float u)const{return X+(u-U)*Scale;}
 float Northing(float v)const{return Y+(v-V)*Scale;}
};
inline constexpr FReach Reaches[]={
#include "SeaRoutes.inl"
};
static_assert(UE_ARRAY_COUNT(Reaches)==UE_ARRAY_COUNT(Isles));
inline const FReach* ChartAt(float x,float y){
 for(const auto& a:Reaches)if(a.Contains(x,y))return &a;
 return nullptr;
}
inline FIsle WorldIsle(int i){
 const auto& r=Reaches[i];auto a=Isles[i];
 a.X=r.X;a.Y=r.Y;a.L*=r.Scale;a.W*=r.Scale;a.H*=r.Vertical;
 return a;
}
inline FBench WorldBench(int i){
 auto a=Benches[i];const auto& r=Reaches[i?i-1:0];
 return {r.Easting(a.X),r.Northing(a.Y),a.Size*r.Scale};
}
inline constexpr int NX=1537,NY=897,RangeCount=UE_ARRAY_COUNT(Isles)-2;
inline constexpr float Cell=5.f;
inline FString RangeFile(){return FPaths::ProjectContentDir()/TEXT("Survey/Watersheds.bin");}
inline TArray<int16> Watersheds;
inline void ReadRanges(){
 TArray<uint8> bytes;
 if(!FFileHelper::LoadFileToArray(bytes,*RangeFile())||bytes.Num()!=RangeCount*NX*NY*2){
    UE_LOG(LogTemp,Error,TEXT("Missing outer watershed field"));return;
 }
 Watersheds.SetNumUninitialized(bytes.Num()/2);
 FMemory::Memcpy(Watersheds.GetData(),bytes.GetData(),bytes.Num());
}
inline float Outside(float x,float y){return FMath::Max3(-800.f-x,x-6400.f,FMath::Abs(y)-4000.f);}
inline float OuterBase(float x,float y,FVector* pigment=nullptr){
 float height=-124.f;
 if(Outside(x,y)<=0)return height;
 for(int n=0;n<int(UE_ARRAY_COUNT(Isles));++n){
    const auto& a=Isles[n];
    if(n>=2){
       if(Watersheds.IsEmpty())continue;
       float dx=x-a.X,dy=y-a.Y,cs,sn;
       if(FMath::Max(FMath::Abs(dx),FMath::Abs(dy))>4490.f)continue;
       FMath::SinCos(&sn,&cs,a.Angle*(PI/180.f));
       float u=(dx*cs+dy*sn)/Cell+NX/2,v=(dy*cs-dx*sn)/Cell+NY/2;
       if(u<0||v<0||u>=NX-1||v>=NY-1)continue;
       auto grid=TArrayView<const int16>(Watersheds.GetData()+(n-2)*NX*NY,NX*NY);
       float z=Interpolate(grid,NX,u,v)*.125f;
       if(pigment&&z>height)*pigment=FVector(1,a.Kind==Birch?.95:a.Kind==Basalt?.04:.26,a.Kind==Highland?.42:.15);
       height=FMath::Max(height,z);continue;
    }
    float dx=x-a.X,dy=y-a.Y;
    float bound=1.34f*a.L+102.f;
    if(FMath::Abs(dx)>bound||FMath::Abs(dy)>bound)continue;
    float sn,cs;FMath::SinCos(&sn,&cs,a.Angle*(PI/180.f));
    float u=(dx*cs+dy*sn)/a.L,v=(dy*cs-dx*sn)/a.W;
    if(FMath::Abs(u)>1.32f||FMath::Abs(v)>1.42f)continue;
    float width=FMath::Max(36.f,.49f*a.W);
    float A=T(x,y,width),B=T(y+242,x,width*.45f),C=T(x-70,y,width*.167f);
    float erosion=1.f;
    u+=(.119f*A+.055f*B+.018f*C)*erosion;
    v+=(.22f*T(y,x,width)+.081f*T(x,y+12,width*.4f)+.035f*C)*erosion;
    float r=FMath::Sqrt(u*u+v*v);
    float shore=1.f-r+(.09f*A+.039f*B+.021f*C)*erosion;
    if(shore<-.23f)continue;
    float detail=.73f*T(x,y,31)+.272f*T(y+141,x,11)+.103f*T(x,y,4);
    float z;
    if(a.Kind==Lagoon){
       // A drowned caldera. A single breached lip admits the open sea.
       float inner=r-.576f+.108f*B-.087f*A;
       // Deeply breached eastern bay, low northern crescent and western atoll.
       float breach=.185f;
       float split=FMath::Abs(v+.087f+.12f*A)-breach;
       float sand=FMath::Min(shore,inner);
       sand=FMath::Min(sand,FMath::Max(-u,split));
       float wall=Ramp(-.032f,.245f,sand);
       z=FMath::Max(-11.f+3.f*B,76.f*sand)+wall*(a.H*(.15f+.76f*Ramp(.32f,-.89f,u))*(.74f+.67f*A+.33f*B)+detail*3.);
       if(shore<0.f)z=FMath::Min(z,shore*198.f);
    }else{
       float valley=.355f-FMath::Abs(T(x*.41f+y*.82f,y*.33f-x*.66f,width*.67f));
       float rim=.24f-FMath::Abs(B);
       float ridge=1.f-.99f*FMath::Abs(v+.19f*A)-.74f*u*u+.195f*valley+.14f*rim+.068f*C;
       float s=Ramp(0.f,.64f,shore);
       float steep=FMath::Max(0.f,shore*.86f+s*(.34f*(ridge-shore)+.129f*A+.083f*B));
       float shoreSlope=FMath::Clamp(a.W*.47f,58.f,243.f);
       z=shore<0.f?shore*shoreSlope:FMath::Lerp(shore*shoreSlope,steep*a.H,Ramp(.002f,.222f,shore));
       z+=detail*(.86f+Ramp(6,249,z)*(a.Kind==Highland?2.1f:3.f));
    }
    z=FMath::Lerp(-124.f,z,Ramp(-.215f,-.043f,shore));
    if(pigment&&z>height)*pigment=FVector(1,a.Kind==Birch?.95:a.Kind==Lagoon?.54:a.Kind==Basalt?.04:.26,a.Kind==Lagoon?.96:a.Kind==Highland?.42:.15);
    height=Join(height,z,10.f);
 }
 return FMath::Lerp(-124.f,height,Ramp(0.f,114.f,Outside(x,y)));
}
inline float OuterHeight(float x,float y,FVector* pigment=nullptr){
 float base=OuterBase(x,y,pigment);
 for(auto& b:Benches){
    float d=FMath::Square(x-b.X)+FMath::Square(y-b.Y);
    if(d>FMath::Square(b.Size*2.8f))continue;
    float surface=OuterBase(b.X,b.Y)+.46f*T(x,y,19)+.197f*T(x,y,7);
    base=FMath::Lerp(surface,base,Ramp(b.Size*.74f,b.Size*2.8f,FMath::Sqrt(d)));
 }
 return base;
}
inline float Offshore(float x,float y){
 for(const auto& r:Reaches){
    float a=r.U+(x-r.X)/r.Scale,b=r.V+(y-r.Y)/r.Scale;
    if(r.Contains(a,b))return FMath::Max(-124.f,OuterHeight(a,b)*r.Vertical);
 }
 return -124.f;
}
inline FString ReefKey(int i,int j){return FString::Printf(TEXT("Arch_%02d_%02d"),i+24,j+24);}
}
