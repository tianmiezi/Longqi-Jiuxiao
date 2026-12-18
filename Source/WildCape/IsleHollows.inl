// Compiled from the same pre-Nanite triangles as the arch. A column can
// contain an overhang; surfaces below the ground stay physically anchored.
namespace Hollows {
enum class ESkin : uint8 {Rock,Ice,Bark};
struct FRange {
 ESkin Skin=ESkin::Rock;
 int32 x,y,w,h;
 double inv;
 TArray<int16> surface;
};
inline TArray<FRange> Shapes;
inline TArray<TArray<int32>> Index;
inline bool Init(){
 Index.Reset();Shapes.Reset();Index.SetNum(64*48);
 for(auto key:{TEXT("Shelves"),TEXT("Cleft"),TEXT("GlacierToe"),TEXT("Glaze"),TEXT("Seracs"),TEXT("Rain"),TEXT("Western"),TEXT("ApronRock"),TEXT("Backwall"),TEXT("Cliff"),TEXT("Batholith"),TEXT("Butte"),TEXT("Headland"),TEXT("Ravine"),TEXT("Buttress"),TEXT("Karst"),TEXT("Strand"),TEXT("Roost"),TEXT("Sanctum"),TEXT("Cascade"),TEXT("Banks"),TEXT("Tufa"),TEXT("Pearl"),TEXT("Flues"),TEXT("Grove")}){
    const FString file=FPaths::ProjectContentDir()/TEXT("Survey/Longqi")/(FString(TEXT("Caves_"))+key+TEXT(".bin"));
    TArray<uint8> table;
    if(!FPaths::FileExists(file))continue;
    if(!FFileHelper::LoadFileToArray(table,*file))return false;
    if(table.Num()<8)return false;
    auto read=[&](int32 byte){int32 value;FMemory::Memcpy(&value,table.GetData()+byte,4);return value;};
    const int32 n=read(4);
    if(read(0)!=0x324c5142||n<0||n>900)return false;
    int32 off=8;
    for(int i=0;i<n;++i){
       if(table.Num()-off<20)return false;
       const int32 j=Shapes.AddDefaulted();
       FRange& p=Shapes[j];
       // Keep the material of each authored solid, including the low ice
       // tongue and the enclosed rock walls above it.
       const FName family(key);
       if(family==TEXT("Grove"))p.Skin=ESkin::Bark;
       else if(family==TEXT("Shelves")||family==TEXT("Cleft")||family==TEXT("Glaze")||
               family==TEXT("GlacierToe")||family==TEXT("Seracs"))p.Skin=ESkin::Ice;
       p.x=read(off);p.y=read(off+4);p.w=read(off+8);p.h=read(off+12);
       const int32 step=read(off+16);
       off+=20;
       if(step<1||step>8||p.w<2||p.h<2||int64(p.w)*p.h>16000000)return false;
       const int bytes=p.w*p.h*4;
       if(bytes>table.Num()-off)return false;
       p.inv=1./step;
       p.surface.SetNumUninitialized(p.w*p.h*2);
       FMemory::Memcpy(p.surface.GetData(),table.GetData()+off,bytes);
       off+=bytes;
       const int minX=FMath::Clamp((p.x-2+32000)/1000,0,63),maxX=FMath::Clamp((p.x+p.w*step+2+32000)/1000,0,63);
       const int minY=FMath::Clamp((p.y-2+24000)/1000,0,47),maxY=FMath::Clamp((p.y+p.h*step+2+24000)/1000,0,47);
       for(int a=minX;a<=maxX;++a)for(int b=minY;b<=maxY;++b)Index[a+64*b].Add(j);
    }
    if(off!=table.Num())return false;
 }
 UE_LOG(LogTemp,Display,TEXT("ISLE_VOLUMES meshes=%d"),Shapes.Num());
 return true;
}
inline bool Hit(double x,double y,double& low,double& roof){
 if(JadeField::Island())return JadeField::Survey.Contact(x,y,low,roof);
 if(Index.IsEmpty()||x< -32000.||y< -24000.||x>=32000.||y>=24000.)return false;
 const auto& regions=Index[int((x+32000.)*.001)+64*int((y+24000.)*.001)];
 if(regions.IsEmpty())return false;
 double below=4096.,above=-4096.;
 for(int32 region:regions){
    const FRange& p=Shapes[region];
    const int a=FMath::FloorToInt((x-p.x)*p.inv+.5),b=FMath::FloorToInt((y-p.y)*p.inv+.5);
    if(a<0||b<0||a>=p.w||b>=p.h)continue;
    const int16* s=p.surface.GetData()+2*(a+b*p.w);
    if(s[1]<s[0])continue;
    below=FMath::Min(below,s[0]*.125);above=FMath::Max(above,s[1]*.125);
 }
 if(below>above)return false;
 low=below;roof=above;
 return true;
}
// Sweep horizontally through non-heightfield rocks and slide along the
// first solid face. A vertical cliff must never teleport the entire dragon
// to its summit, even in a boosted step spanning several grid intervals.
inline bool Sweep(const FVector& previous,FVector& next,double pad,bool lens=false){
 if((!JadeField::Island()&&Index.IsEmpty())||FMath::Min(previous.Z,next.Z)>4250.)return false;
 const auto nearby=[](FVector p){
    if(JadeField::Island())return JadeField::Survey.Nearby(p.X,p.Y);
    return p.X>=-32000.&&p.X<32000.&&p.Y>=-24000.&&p.Y<24000.&&
       !Index[int((p.X+32000.)*.001)+64*int((p.Y+24000.)*.001)].IsEmpty();
 };
 if(!nearby(previous)&&!nearby(next))return false;
 const FVector delta=next-previous;
 const double length=delta.Size();
 if(length<.004||length>1110.)return false;
 const auto blocked=[&](FVector p){
    double low,roof;
    return Hit(p.X,p.Y,low,roof)&&p.Z<roof+pad*.8&&p.Z>low-pad;
 };
 if(blocked(previous))return false;
 // Every collider is sampled on a metre lattice or an integer multiple
 // thereof. All nearest-cell boundaries therefore lie on the half-metre
 // lattice. Traverse it exactly: a diagonal can clip a cell for <1 mm and
 // a lens pulled back by one metre must not land on that missed corner.
 const auto trace=[&](FVector origin,FVector dest,FVector& clear){
    const FVector ray=dest-origin;
    const double run=ray.Size();
    clear=dest;
    if(run<.00001)return false;
    auto boundary=[](double pos,double step,double& stride){
       if(FMath::Abs(step)<1.e-10){stride=2.;return 2.;}
       stride=.5/FMath::Abs(step);
       const double u=pos*2.;
       return (step>0.?FMath::FloorToDouble(u)+1.-u:u-FMath::CeilToDouble(u)+1.)*stride;
    };
    double dx,dy;
    double tx=boundary(origin.X,ray.X,dx),ty=boundary(origin.Y,ray.Y,dy);
    double enter=0.;
    for(;;){
       const double leave=FMath::Min(1.,FMath::Min(tx,ty));
       const auto probe=origin+ray*((enter+leave)*.5);
       double low,high;
       if(Hit(probe.X,probe.Y,low,high)){
          const double z0=origin.Z+ray.Z*enter,z1=origin.Z+ray.Z*leave;
          low-=pad; high+=pad*.8;
          if(FMath::Min(z0,z1)<high&&FMath::Max(z0,z1)>low){
             double first=enter;
             if(z0>=high&&ray.Z<0.)first=(high-origin.Z)/ray.Z;
             if(z0<=low&&ray.Z>0.)first=(low-origin.Z)/ray.Z;
             clear=origin+ray*FMath::Max(0.,first-.009/run);
             return true;
          }
       }
       if(leave>=1.)break;
       enter=leave;
       if(tx<=leave)tx+=dx;
       if(ty<=leave)ty+=dy;
    }
    if(blocked(dest)){
       clear=dest-ray.GetClampedToMaxSize(.009);
       return true;
    }
    return false;
 };
 FVector safe;
 if(trace(previous,next,safe)){
    if(lens){
       next=safe-(safe-previous).GetClampedToMaxSize(.71*pad);
       return true;
    }
    // Estimate a stable horizontal gradient, including corners and
    // undercuts. Slide only the unused travel; preserve vertical intent.
    FVector normal=FVector::ZeroVector;
    for(int i=0;i<14;i++){
       double a=i*(2.*UE_DOUBLE_PI/14.);
       FVector radial(FMath::Cos(a),FMath::Sin(a),0.);
       if(blocked(safe+radial*FMath::Max(3.12,pad*1.81)))normal-=radial;
    }
    normal=normal.GetSafeNormal(1.e-6,-delta.GetSafeNormal2D());
    const FVector remaining=next-safe;
    FVector glide=remaining-normal*FMath::Min(0.,remaining|normal);
    if(FMath::Abs(delta.Z)>length*.71&&glide.Size2D()<.08)glide.Z=0.;
    FVector goal=safe+glide*.91+normal*FMath::Min(pad*.7,length*.71);
    if(blocked(goal)){
       goal=safe+normal*FMath::Min(pad*.281,length*.483);
       if(blocked(goal))goal=safe;
    }
    // Slide vectors can strike a second face. Resolve that part too.
    trace(safe,goal,next);return true;
 }
 return false;
}
}
inline bool Ceiling(double x,double y,double& bottom,double& top){
 return Gate(x,y,bottom,top)||Hollows::Hit(x,y,bottom,top);
}
