#pragma once
// Nested in Cape. One immutable source for the offline cook and for the dragon.
namespace LQ {
inline constexpr int W=2561,H=1921,Block=4000,Cols=16,Rows=12;
inline TArray<uint16> Rock,Pools;
inline TArray<uint8> Green;
inline bool Active(){return !JadeField::Active()&&Rock.Num()==W*H;}
inline FString TileName(int x,int y){return FString::Printf(TEXT("Longqi_%02d_%02d"),x,y);}
struct FKnollSample{int x,y,n,first;};
inline TArray<FKnollSample> Bluffs;
inline TArray<uint16> Rim;
inline TArray<int16> Vault;
// 2 m samples of the actual enclosed volume. A solid pier has its lower
// end embedded in the earth, an overhead span allows swimming beneath.
inline bool Gate(double x,double y,double& low,double& roof){
 if(Vault.IsEmpty()||FMath::Abs(x-8270.)>152.||FMath::Abs(y-1858.)>314.)return false;
 const int i=FMath::RoundToInt((x-8118.)*.5),j=FMath::RoundToInt((y-1544.)*.5);
 const int k=2*(i+153*j);
 low=135.+Vault[k];roof=135.+Vault[k+1];return roof>=low;
}
#include "IsleHollows.inl"
#include "IsleForeland.inl"
#include "IsleCaps.inl"
#include "IsleSnowRuns.inl"
// The survey grid gives a solid floor. An overhead ice arch has two
// independent surfaces. Use the same loft for rendering and flight queries.
namespace Icefield {
inline constexpr int NX=1921,NY=2481;
inline TArray<uint16> Shelf;
inline TArray<uint8> Frozen;
inline constexpr int MeltStart=-112, MeltCount=4621;
inline TArray<float> MeltProfile;
// A second floor for the fine bank cuts. It must stay below the hanging
// ice bridges. Merging it with the roof volume would close both passages.
inline TArray<int16> Scallops;
inline constexpr int GX=-8550,GY=-12400,Cols=2691,Rows=8821;
inline bool LoadShallows(){
    Scallops.Reset();
    const auto file=FPaths::ProjectContentDir()/TEXT("Survey/Longqi/FloeSteps.bin");
    if(!FPaths::FileExists(file))return true;
    TArray<uint8> src;
    if(!FFileHelper::LoadFileToArray(src,*file)||src.Num()!=16+2*Cols*Rows)return false;
    const auto* words=reinterpret_cast<const int32*>(src.GetData());
    if(words[0]!=GX||words[1]!=GY||words[2]!=Cols||words[3]!=Rows)return false;
    Scallops.SetNumUninitialized(Cols*Rows);
    FMemory::Memcpy(Scallops.GetData(),src.GetData()+16,2*Cols*Rows);
    UE_LOG(LogTemp,Display,TEXT("ISLE_CUTBANKS points=%d"),Scallops.Num());
    return true;
}
inline float Sidewall(float x,float y,float h){
    const float u=(x-GX)*2.f,v=(y-GY)*2.f;
    if(u<.0f||v<.0f||u>=Cols-1||v>=Rows-1||Scallops.IsEmpty())return h;
    const int i=int(u),j=int(v);
    const int16* p=Scallops.GetData()+i+j*Cols;
    const float z0=FMath::Lerp(float(p[0]),float(p[1]),u-i);
    const float z1=FMath::Lerp(float(p[Cols]),float(p[Cols+1]),u-i);
    return FMath::Max(h,.125f*FMath::Lerp(z0,z1,v-j));
}
inline bool Init(){
 TArray<uint8> src;
 if(!FFileHelper::LoadFileToArray(src,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/IceAtlas.bin")))||
    src.Num()!=24+3*NX*NY)return false;
 const int32* header=reinterpret_cast<const int32*>(src.GetData());
 if(header[0]!=-10500||header[1]!=-13750||header[2]!=-4500||header[3]!=-6000||header[4]!=NX||header[5]!=NY)return false;
 Shelf.SetNumUninitialized(NX*NY);Frozen.SetNumUninitialized(NX*NY);
 FMemory::Memcpy(Shelf.GetData(),src.GetData()+24,2*NX*NY);
 FMemory::Memcpy(Frozen.GetData(),src.GetData()+24+2*NX*NY,NX*NY);
 if(!FFileHelper::LoadFileToArray(src,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/FirnRun.bin")))||src.Num()!=12*MeltCount)return false;
 MeltProfile.SetNumUninitialized(MeltCount*3);
 FMemory::Memcpy(MeltProfile.GetData(),src.GetData(),src.Num());
 return LoadShallows();
}
inline bool Has(float x,float y){
 return x>-10500.f&&x< -4500.f&&y> -13750.f&&y< -6000.f&&!Shelf.IsEmpty();
}
inline double Axis(double s){
 return -7540.-.148*s+(53.*FMath::Sin(.00379*s)+21.*FMath::Sin(.00574*s)-14.*FMath::Sin(.0096*s))*Ramp(-120,555,s);
}
inline double Thalweg(double s){return 3140.-.178*s-60.*FMath::Tanh((s-2260.)/410.);}
inline bool Span(double x,double y,double& low,double& roof){
    if(y> -9370.||y< -11380.||x< -8370.||x> -7280.)return false;
    return Hollows::Hit(x,y,low,roof);
}
}
inline double StoneHeadroom(FVector p,double ground,double radius){
 double low=0,roof=0;
 if(!Ceiling(p.X,p.Y,low,roof))return p.Z;
 if(low<ground+radius*2.||p.Z>(low+roof)*.5)return FMath::Max(roof+radius,p.Z);
 return FMath::Min(low-radius,p.Z);
}
// Metre coordinates, positive Y south. The lens, ecology, dragon and
// Nanite commandlet share the same 1.25 m survey at the thermal springs.
namespace Rimstone {
inline constexpr int Wd=1601,Count=Wd*Wd,West=-7100,East=-5100,North=4500,South=6500;
inline TArray<uint16> Base,Level;
inline TArray<uint8> Deposits,WaterType;
inline bool Has(double x,double y){return x>=West&&x<=East&&y>=North&&y<=South;}
inline bool Init(){
 TArray<uint8> data;
 if(!FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Rimstone.bin")))||data.Num()!=8*Count+20)return false;
 const int32* a=reinterpret_cast<const int32*>(data.GetData());
 if(a[0]!=West||a[1]!=North||a[2]!=East||a[3]!=South||a[4]!=Wd)return false;
 int off=20;
 auto copy=[&](auto& arr,int n){
    arr.SetNumUninitialized(n);
    int size=sizeof(arr[0])*n;
    FMemory::Memcpy(arr.GetData(),data.GetData()+off,size);
    off+=size;
 };
 copy(Base,Count);copy(Level,Count);copy(Deposits,3*Count);copy(WaterType,Count);
 return true;
}
inline int Nearest(double x,double y){
 return FMath::Clamp(FMath::RoundToInt32((x-West)*.8),0,Wd-1)+Wd*FMath::Clamp(FMath::RoundToInt32((y-North)*.8),0,Wd-1);
}
inline float Floor(float x,float y){
 return Interpolate(Base,Wd,FMath::Clamp((x-West)*.8f,0.f,1599.9998f),FMath::Clamp((y-North)*.8f,0.f,1599.9998f))*(1.f/32.f);
}
inline float Pool(double x,double y){
 const double k=Level[Nearest(x,y)]/32.;
 return k>0&&Floor(x,y)<k+.31?k:0.;
}
inline FString Key(int x,int y){return FString::Printf(TEXT("Longqi_Sinter_%d_%d"),x,y);}
}
#include "IsleSpurs.inl"
#include "IsleAlluvium.inl"
#include "IsleUpland.inl"
inline bool Load(){
 if(Active())return true;
 auto read=[](auto& a,const TCHAR* key,int count){
    TArray<uint8> b;
    if(!FFileHelper::LoadFileToArray(b,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi")/key))||
        b.Num()!=int(sizeof(a[0]))*count)return false;
    a.SetNumUninitialized(count);FMemory::Memcpy(a.GetData(),b.GetData(),b.Num());return true;
 };
 if(!Upland::Init()||!Rimstone::Init()||!Icefield::Init()||!Spill::Init()||!read(Pools,TEXT("Springs.r16"),W*H)||!read(Green,TEXT("Habitat.rgb"),3*W*H)||!read(Rock,TEXT("Relief.r16"),W*H)){
    Rock.Reset();UE_LOG(LogTemp,Error,TEXT("LONGQI missing island data"));return false;
 }
 if(!FParse::Param(FCommandLine::Get(),TEXT("LongqiLand"))){
    if(!Alluvium::Init()||!Hollows::Init()||!Pediment::Init()||!Snowline::Init()||!SnowRuns::Init())return false;
    TArray<uint8> data;
    if(!read(Vault,TEXT("StoneGate.bin"),153*315*2)||
       !FFileHelper::LoadFileToArray(data,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Karst.r16"))))return false;
    int cursor=0;
    auto get=[&](){
       int32 result=0;
       if(cursor+4<=data.Num()){FMemory::Memcpy(&result,data.GetData()+cursor,4);cursor+=4;}
       return result;
    };
    int count=get();if(count!=26)return false;
    for(int i=0;i<count;++i){
       int x=get(),y=get(),n=get();
       if(n<2||n>420||cursor+2*n*n>data.Num())return false;
       const int k=Rim.AddUninitialized(n*n);
       FMemory::Memcpy(Rim.GetData()+k,data.GetData()+cursor,2*n*n);cursor+=2*n*n;
       Bluffs.Add(FKnollSample{x,y,n,k});
    }
    UE_LOG(LogTemp,Display,TEXT("RIVER_ROCK heightfields=%d vault=%d"),Bluffs.Num(),Vault.Num());
 }
 return true;
}
inline float Skin(float x,float y){
 if(x< -3500||x>14900||y< -5150||y>3200)return 0.f;
 float top=0;
 for(const auto& q:Bluffs){
    const float a=(x-q.x)/3.f,b=(y-q.y)/3.f;
    if(a<0||b<0||a>=q.n-1||b>=q.n-1)continue;
    const int i=int(a),j=int(b);const float u=a-i,v=b-j;
    const uint16* s=Rim.GetData()+q.first+i+j*q.n;
    const float dz=(s[0]*(1.f-u)+s[1]*u)*(1.f-v)+(s[q.n]*(1.f-u)+s[q.n+1]*u)*v;
    top=FMath::Max(top,dz*(1.f/64.f));
 }
 return top;
}
inline float Z(const TArray<uint16>& data,float x,float y){
 const float u=FMath::Clamp(1280.f+.04f*x,0.f,2559.9998f),v=FMath::Clamp(960.f+.04f*y,0.f,1919.9999f);
 return Interpolate(data,W,u,v)*.125f-4096.f;
}
#include "CascadeField.inl"
#include "GrottoField.inl"
// Monotone glacier interpolation keeps the cirque rounded while preserving
// a narrow slot in steep ice. Bake and flight share the same fine structure.
inline float Firn(float x,float y,float h){
 if(Icefield::Has(x,y)){
    const float dx=FMath::Clamp((x+10500.f)*.32f,.0f,1919.9998f);
    const float dy=FMath::Clamp((y+13750.f)*.32f,.0f,2479.9996f);
    const float full=Interpolate(Icefield::Shelf,Icefield::NX,dx,dy)*.125f-4096.f;
    const float blend=Ramp(0.f,22.f,FMath::Min(FMath::Min(x+10500.f,-4500.f-x),FMath::Min(y+13750.f,-6000.f-y)));
    if(blend>=.9999f)return full;
    h=FMath::Lerp(h,full,blend);
 }
 if(x<=-11950.f||x>=-4050.f||y<=-15950.f||y>=-5200.f||h<1880.f)return h;
 const float weight=Ramp(1880,2620,h)*Ramp(-11950,-11100,x)*Ramp(-4050,-4550,x)*Ramp(-15950,-15000,y)*Ramp(-5200,-5920,y);
 const float u=1280.f+x*.04f,v=960.f+y*.04f;
 const int i=int(u),j=int(v);
 if(Pools[i+j*W]!=0)return h;
 auto curve=[](float a,float b,float c,float d,float t){
    const float p= b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a)));
    return FMath::Clamp(p,FMath::Min(b,c),FMath::Max(b,c));
 };
 float rows[4];
 for(int k=0;k<4;k++){
    const auto* r=Rock.GetData()+i+(j+k-1)*W;
    rows[k]=curve(r[-1],r[0],r[1],r[2],u-i);
 }
 const float smooth=.125f*curve(rows[0],rows[1],rows[2],rows[3],v-j)-4096.f;
 const float s=-8200.f-y;
 const float across=FMath::Abs(x-float(Icefield::Axis(s)));
 const float flank=Ramp(84,162,across)*(1.f-Ramp(900,1450,across))*Ramp(-1040,0,s)*Ramp(5260,3360,s);
 // Shearing along the margins and pressure fractures across the icefall.
 const float acrossFlow=x-float(Icefield::Axis(s));
 const float lateral=acrossFlow+.24f*s+13.f*T(x,y,61.f);
 const float swirl=.92f*T(x,y,139.f)+.51f*T(y,x,50.f);
 const float tooth=T(lateral,.37f*y,11.8f);
 const float gradient=Ramp(3750,3380,h);
 const float segment=Ramp(310,922,s)*Ramp(4660,3620,s);
 const float ice=Ramp(1800,1170,across)*segment;
 const float line=s+.24f*across+.000165f*across*across+29.f*swirl;
 const float transverse=.71f*T(.45f*lateral,line,31.f)+.294f*T(.37f*x,s,9.8f);
 const float shear=T(lateral,.26f*y,48.f)+.21f*tooth;
 const float open=Ramp(.33f,-.09f,T(x+139.f,y,214.f));
 const float crack=Ramp(.126f,.016f,FMath::Abs(transverse+.049f));
 const float lee=Ramp(.11f,.019f,FMath::Abs(shear-.061f));
 const float bruise=Ramp(.31f,.11f,FMath::Abs(transverse+.051f));
 const float ridges=3.6f*T(lateral,.48f*y,29.f)+1.8f*tooth+.73f*T(x,y,8.4f);
 const float cleft=flank*(2.5f*bruise-(12.f+17.f*open)*crack-(5.f+12.f*ice)*lee);
 const float fold=weight*(smooth-h+(ridges*(.49f+flank)+cleft)*gradient*Ramp(42,135,across));
 return h+fold;
}
inline float Mountain(float x,float y,float h){
 // Survey knots remain exact. A monotone, slope-limited reconstruction
 // prevents low-angle grazing bands on broad slopes. Keep grading on the
 // river banks, the waterfall cut and the hard shelf registered as before.
 if(h<22.f||x<=-31950.f||x>=31950.f||y<=-23950.f||y>=23950.f||
    (x> -11950.f&&x< -4050.f&&y> -15950.f&&y< -5200.f&&h>=1880.f))return h;
 if(x>5980&&x<8600&&y>535&&y<2360)return h;
 const float u=1280.f+x*.04f,v=960.f+y*.04f;
 const int i=int(u),j=int(v);
 const int first=i+j*W;
 if(Pools[first]||Pools[first+1]||Pools[first+W]||Pools[first+W+1])return h;
 const float du=u-i,dv=v-j;
 if(du<.0001f&&dv<.0001f)return h;
 auto cubic=[](float a,float b,float c,float d,float t){
    return FMath::Clamp(b+.5f*t*(c-a+t*(2*a-5*b+4*c-d+t*(3*(b-c)+d-a))),FMath::Min(b,c),FMath::Max(b,c));
 };
 float r[4];
 for(int n=0;n<4;n++){
    const auto* source=Rock.GetData()+first+(n-1)*W;
    r[n]=cubic(source[-1],source[0],source[1],source[2],du);
 }
 const float z=.125f*cubic(r[0],r[1],r[2],r[3],dv)-4096.f;
 return FMath::Lerp(h,z,.90f*Ramp(24,96,h));
}
inline float BedWithCaps(float x,float y,bool cover){
 if(Rimstone::Has(x,y)&&!Rimstone::Base.IsEmpty())return Rimstone::Floor(x,y);
 if(Spill::In(x,y))return Spill::Floor(x,y)+Skin(x,y);
 const Upland::FLocal fine(x,y);
 const float mix=fine.Q&&fine.Q->Height?fine.Bilinear(fine.Q->Blend)*(1.f/255.f):0.f;
 if(mix>=.99999f){
    const float rock=Icefield::Sidewall(x,y,Pediment::Top(x,y,fine.SurveyHeight()));
    return Alluvium::Top(x,y,cover?Snowline::Top(x,y,rock):rock);
 }
 const float base=Z(Rock,x,y);
 float z=Reach::Cut(x,y,Firn(x,y,Mountain(x,y,base)))+Skin(x,y);
 if(mix>0.f)z=Pediment::Top(x,y,FMath::Lerp(z,fine.SurveyHeight(),mix));
 if(y< -7900.f&&y>=-12400.f&&x> -8550.f&&x< -7200.f)z=Icefield::Sidewall(x,y,z);
 z=Alluvium::Top(x,y,cover?Snowline::Top(x,y,z):z);
 double low=0.,roof=0.;
 if(Gate(x,y,low,roof)&&low<z+8.)z=FMath::Max(z,float(roof));
 const float m=FMath::Max(FMath::Abs(x)-32000.f,FMath::Abs(y)-24000.f);
 if(m>0)return FMath::Lerp(z,-1850.f,Ramp(0,3600,m));
 return z;
}
inline float Bed(float x,float y){return BedWithCaps(x,y,true);}
// The narrow, steep ice run spans fewer cells than the 25 m island water
// chart. Use the metre profile from the same source as its rendered mesh.
inline double IceWater(double x,double y){
 if(x< -8570.||x> -7080.||y< -12708.||y> -8088.||Icefield::MeltProfile.IsEmpty())return 0.;
 const double a=-8200.-y-Icefield::MeltStart;
 const int i=FMath::Clamp(int(a),0,Icefield::MeltCount-2);
 const auto* f=Icefield::MeltProfile.GetData()+3*i;
 const double u=a-i;
 const double centre=FMath::Lerp(double(f[0]),double(f[3]),u);
 const double width=FMath::Lerp(double(f[2]),double(f[5]),u);
 if(FMath::Abs(x-centre)>=width)return 0.;
 const double level=FMath::Lerp(double(f[1]),double(f[4]),u);
 return Bed(x,y)<level+.23?level:0.;
}
inline float Water(float x,float y){
 if(!Active())return 0.f;
 if(Rimstone::Has(x,y))return Rimstone::Pool(x,y);
 if(SnowRuns::Region(x,y)){
    const double level=SnowRuns::Stage(x,y);
    if(level>.01)return float(level);
 }
 if(y< -8088.&&y> -12708.&&x< -7080.&&x> -8570.)return IceWater(x,y);
 if(Spill::Fits(x,y)){
    const float v=Spill::Stage(x,y);
    if(v>0.f)return v;
 }
 if(Reach::Inside(x,y))return Reach::Surface(x,y);
 const float tributary=Upland::Stage(x,y);
 if(tributary>0.f)return tributary;
 const float z=FMath::Max(0.f,Z(Pools,x,y));
 return z>0.f&&Alluvium::Top(x,y,-4096.f)>z+.34f?0.f:z;
}
// The water graph is graded along the actual river. Evaluate the same
// diagonal as FPoolMesh::Quad, including the two ramps into the lake.
// Do not interpret the steep, dry face behind the waterfall as a pool.
inline bool Lip(double x,double y){if(!Reach::Inside(x,y))return false;
 const double u=Reach::Local(x,y);
 for(auto& s:Reach::Sills)if(u>=s.lip&&u<s.lip+6.)return true;
 return false;}
inline double Datum(double x,double y){
 if(JadeField::Active())return JadeField::Water(x,y);
 if(!Active()||x< -32000.||x>=32000.||y< -24000.||y>=24000.||Lip(x,y))return 0.;
 if(Rimstone::Has(x,y))return Rimstone::Pool(x,y);
 if(SnowRuns::Region(x,y)){
    const double level=SnowRuns::Stage(x,y);
    if(level>.01)return Bed(x,y)>level+1.4?0.:level;
 }
 if(y< -8088.&&y> -12708.&&x< -7080.&&x> -8570.)return IceWater(x,y);
 if(Spill::Fits(x,y)){
    const float v=Spill::Stage(x,y);
    if(v>0.f)return v;
 }
 if(Reach::Inside(x,y)){
    const double z=Reach::Surface(x,y);
    return Bed(x,y)>z+3.5?0.:z;
 }
 const float river=Upland::Stage(x,y,1.24f);
 if(river>0.f)return river;
 const double u=1280.+x*.04,v=960.+y*.04;
 const int i=int(u),j=int(v);
 const auto* s=Pools.GetData()+i+j*W;
 if(!s[0]||!s[1]||!s[W]||!s[W+1])return 0.;
 const double a=u-i,b=v-j;
 const double h=s[0]*(1.-FMath::Max(a,b))+s[W+1]*FMath::Min(a,b)+(a>b?s[1]*(a-b):s[W]*(b-a));
 const double z=h*.125-4096.;
 if(z<=0.||Bed(x,y)>z+3.5)return 0.;
 return z;
}
inline bool Brook(double x,double y){
 return Active()&&(Upland::Bank(x,y,23.f)||(x< -3950.&&x> -6860.&&y< -5300.&&y> -9340.)||
    Rimstone::Has(x,y)||(x> -8570.&&x< -7080.&&y< -8088.&&y> -12708.)||(x>9430.&&x<16140.&&y> -4650.&&y<1250.)||(x> -13100.&&x< -6980.&&y>7710.&&y<14430.)||(x>6690.&&x<14900.&&y>5820.&&y<14630.)||
    (x< -740.&&x> -4780.&&y< -1310.&&y> -5640.)||
    (x>2200.&&x<15690.&&y>290.&&y<2750.));
}
inline double Datum(const FVector& p){
 if((Active()||JadeField::Island())&&Grotto::Tunnel(p)&&p.X<Grotto::Rim(p.Y))return 309.6;
 return Datum(p.X,p.Y);
}
inline double LocalBed(const FVector& p){
 if(JadeField::Island()&&Grotto::Tunnel(p))return Grotto::Platform(p.X,p.Y);
 if(JadeField::Active())return JadeField::Bed(p.X,p.Y);
 return Active()&&Grotto::Tunnel(p)?Grotto::Platform(p.X,p.Y):double(Bed(p.X,p.Y));
}
inline float Ground(float x,float y){
 const float h=Bed(x,y);
 return h<3680.f?FMath::Max(h,Water(x,y)):h;
}
inline FVector Habitat(float x,float y){
 int i=FMath::Clamp(FMath::RoundToInt(1280.f+.04f*x),0,W-1), j=FMath::Clamp(FMath::RoundToInt(960.f+.04f*y),0,H-1);
 const uint8* q=&Green[3*(i+W*j)];
 float ice=q[2];
 if(Icefield::Has(x,y)){
    const int a=FMath::Clamp(FMath::RoundToInt32((x+10500.f)*.32f),0,Icefield::NX-1);
    const int b=FMath::Clamp(FMath::RoundToInt32((y+13750.f)*.32f),0,Icefield::NY-1);
    ice=Icefield::Frozen[a+b*Icefield::NX];
 }
 FVector env=FVector(q[0],q[1],ice)/255.;
 Upland::HabitatBlend(env,x,y);
 return env;
}
inline int Factor(int a,int b){
 if((a==5||a==6)&&(b==2||b==3))return 8;
 if((a==5||a==6)&&b==4)return 6;
 if((a==5&&b==8)||(a==10&&b==8))return 5;
 if(Upland::Occupied[a+b*Cols])return 4;
 if(a>=4&&a<=6&&b>=8&&b<=9)return 3;
 if(a==6&&b==7)return 4;
 if((a==6&&b==5)||(a==9&&b==6)||(a==7&&b==6))return 4;
 if((a==3||a==4)&&(b==4||b==7))return 4;
 if(a>=6&&a<=12&&b>=4&&b<=9)return 3;
 if(a>=1&&a<=14&&b>=2&&b<=9)return 2;
 if((a==14||a==15)&&b>=3&&b<=5)return 3;
 return 1;
}
}
