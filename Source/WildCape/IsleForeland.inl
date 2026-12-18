// Satellite buttresses: the same 3.125 m knots underlie the visible toes
// and the player's ground. Stream beds and source terrain are left intact.
namespace Pediment {
 struct FFlank {
    int32 x=0,y=0,nx=0,ny=0;
    TArray<int16> datum;
 };
 inline TArray<FFlank> Grounds;
 inline TArray<TArray<int16>> Near;
 inline bool Init(){
    Near.Reset();Grounds.Reset();
    Near.SetNum(64*48);
    int64 samples=0;
    for(const TCHAR* group:{TEXT("ApronWest"),TEXT("ApronEast")}){
       const auto file=FPaths::ProjectContentDir()/TEXT("Survey/Longqi")/(FString(TEXT("Shoes_"))+group+TEXT(".bin"));
       if(!FPaths::FileExists(file))continue;
       TArray<uint8> bytes;
       if(!FFileHelper::LoadFileToArray(bytes,*file)||bytes.Num()<8)return false;
       int32 off=0;
       auto number=[&](){int32 word;FMemory::Memcpy(&word,bytes.GetData()+off,4);off+=4;return word;};
       if(number()!=0x5345514c)return false;
       const int32 count=number();
       if(count<1||count>128)return false;
       for(int32 fragment=0;fragment<count;++fragment){
          if(bytes.Num()-off<16)return false;
          const int32 index=Grounds.AddDefaulted();
          auto& f=Grounds[index];
          f.x=number();f.y=number();f.nx=number();f.ny=number();
          if(f.x< -10400||f.y< -7900||f.x>10400||f.y>7900||f.nx<2||f.ny<2||f.nx>4096||f.ny>4096)return false;
          const int32 extent=f.nx*f.ny;
          if(bytes.Num()-off<2*extent)return false;
          f.datum.SetNumUninitialized(extent);
          FMemory::Memcpy(f.datum.GetData(),bytes.GetData()+off,2*extent);
          off+=2*extent;
          samples+=extent;
          const int32 left=FMath::Max(0,(f.x+10238)/320);
          const int32 right=FMath::Min(63,(f.x+f.nx+10242)/320);
          const int32 lower=FMath::Max(0,(f.y+7678)/320);
          const int32 upper=FMath::Min(47,(f.y+f.ny+7682)/320);
          for(int32 iy=lower;iy<=upper;++iy)for(int32 ix=left;ix<=right;++ix)Near[ix+64*iy].Add(int16(index));
       }
       if(off!=bytes.Num())return false;
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_PEDIMENT flanks=%d nodes=%lld"),Grounds.Num(),samples);
    return true;
 }
 inline float Top(float x,float y,float base){
    if(Near.IsEmpty()||x< -32000.f||x>=32000.f||y< -24000.f||y>=24000.f||base<1.4f)return base;
    const int ix=FMath::Min(63,int((32000.f+x)*.001f));
    const int iy=FMath::Min(47,int((24000.f+y)*.001f));
    const auto& shapes=Near[ix+64*iy];
    if(shapes.IsEmpty())return base;
    const float xu=x*.32f, yv=y*.32f;
    float finalZ=base;
    for(const int16 index:shapes){
       const auto& f=Grounds[index];
       const float u=xu-f.x,v=yv-f.y;
       if(u<0.f||v<0.f||u>=f.nx-1||v>=f.ny-1)continue;
       const int i=int(u),j=int(v);
       const auto* g=f.datum.GetData()+j*f.nx+i;
       const float lower=FMath::Lerp(float(g[0]),float(g[1]),u-i);
       const float upper=FMath::Lerp(float(g[f.nx]),float(g[f.nx+1]),u-i);
       finalZ=FMath::Max(finalZ,FMath::Lerp(lower,upper,v-j)*.125f);
    }
    return finalZ;
 }
}
