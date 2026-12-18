// A self-contained cache per terrain cell. Never map the whole archipelago.
// Generated on the workstation by -XRBakeCells. Android uses the same UFS
// reader as the island survey. Missing or damaged cells fall back to MakeCell.
namespace Passage {
constexpr uint32 Schema=0x1513ACEDu;
struct FPoint {
 float X,Y,Z;
 FColor Dye;
 float U,V;
};
static_assert(sizeof(FPoint)==24);
struct FPrefix {uint32 Cookie,CRC;int32 X,Y,Forest,Island;};
struct FCounts {int32 V,I,UV;};
inline FString Page(FIntPoint key){
 const int mode=key.X>50000?2:key.X< -50000?1:0;
 const int x=key.X+(mode==1?100000:mode==2?-100000:0);
 return FString::Printf(TEXT("%sXRFar/%s/%d/%d_%d.lqc"),*FPaths::ProjectContentDir(),JadeField::Island()?TEXT("Atlas"):TEXT("Pass"),mode,x,key.Y);
}
inline TSharedPtr<FJadeChunk> ReadCell(FIntPoint key,bool skip,bool dry,bool compact,bool staticWood=false){
 if(compact||skip||dry)return MakeCell(key,skip,dry,compact);
 // The published pages predate the sinter, cave and dive reef. Only
 // those cells are rebuilt, on the same worker that would decode the page.
 if(JadeField::Island()){
    const bool wide=key.X>50000;
    const FIntPoint k(key.X+(wide?-100000:key.X< -50000?100000:0),key.Y);
    if(JadeField::FSites22::Touches(k,wide?864:288))return MakeCell(key,false,false,false);
 }
 auto unpack=[&]()->TSharedPtr<FJadeChunk>{
    const FString path=Page(key);
    TUniquePtr<FArchive> file(IFileManager::Get().CreateFileReader(*path,FILEREAD_Silent));
    if(!file)return {};
    const int64 size=file->TotalSize();
    if(size<int64(sizeof(FPrefix)+6*sizeof(FCounts))||size>32*1024*1024)return {};
    TArray<uint8> buffer;buffer.SetNumUninitialized(int32(size));file->Serialize(buffer.GetData(),size);
    if(file->IsError())return {};
    FPrefix info;FMemory::Memcpy(&info,buffer.GetData(),sizeof(info));
    const uint8* at=buffer.GetData()+sizeof(info);
    const uint8* end=buffer.GetData()+buffer.Num();
    if(info.Cookie!=Schema||info.X!=key.X||info.Y!=key.Y||info.Island!=int(JadeField::Island())||
       info.CRC!=FCrc::MemCrc32(at,int32(end-at)))return {};
    auto tile=MakeShared<FJadeChunk>();tile->Crowns=info.Forest;
    for(auto* b:{&tile->Soil,&tile->Sea,&tile->Flora,&tile->Reef[0],&tile->Reef[1],&tile->Reef[2]}){
       if(end-at<int64(sizeof(FCounts)))return {};
       FCounts c;FMemory::Memcpy(&c,at,sizeof(c));at+=sizeof(c);
       if(c.V<0||c.V>430000||c.I<0||c.I>2100000||c.I%3||
          end-at<int64(c.V)*24+int64(c.I)*4)return {};
       // The static forest has already been loaded into a GPU mesh. Do not
       // expand its CPU fallback onto the game or worker thread.
       if((staticWood||(info.Island&&key.X<=50000&&info.Forest>0))&&b==&tile->Flora){
          at+=int64(c.V)*sizeof(FPoint)+int64(c.I)*sizeof(int32);
          continue;
       }
       const auto* source=reinterpret_cast<const FPoint*>(at);
       b->P.SetNumUninitialized(c.V);b->C.SetNumUninitialized(c.V);b->Map=c.UV!=0;
       if(b->Map)b->UV.SetNumUninitialized(c.V);
       for(int i=0;i<c.V;i++){
          const auto& p=source[i];
          b->P[i]={p.X,p.Y,p.Z};b->C[i]=p.Dye;
          if(b->Map)b->UV[i]={p.U,p.V};
       }
       at+=c.V*sizeof(FPoint);
       b->I.SetNumUninitialized(c.I);
       if(c.I)FMemory::Memcpy(b->I.GetData(),at,c.I*4);
       for(int i:b->I)if(i<0||i>=c.V)return {};
       at+=c.I*4;
    }
    if(at!=end)return {};
    // Refit the old survey pages (including skirts) to the two new
    // submerged ledges. Other regions remain bit-identical to the survey.
    if(info.Island){
       const bool coarse=key.X>50000;
       const int mx=key.X+(coarse?-100000:key.X< -50000?100000:0);
       const int span=coarse?864:288;
       if(mx*span<=668&&(mx+1)*span>=-299&&key.Y*span<=344&&(key.Y+1)*span>=-444){
          auto& b=tile->Soil;
          const int w=coarse?27:key.X< -50000?22:79;
          if(b.P.Num()>=w*w&&b.UV.Num()==b.P.Num())for(int i=0;i<b.P.Num();++i){
             auto& p=b.P[i];
             if(b.UV[i].X>=-.188)continue;
             const double z=JadeField::Bed(p.X*.01,p.Y*.01);
             if(z<=p.Z*.01+.19||z>=527.)continue;
             const double skirt=i>=w*w?(coarse?56.:18.):0.;
             p.Z=FMath::Max(p.Z,100.*(z-skirt-(coarse?12.:0.)));
             b.UV[i].X=-FMath::Min(2.9,(540.-z)*.056+.19);
             if(z>468.)b.C[i]=Blend(Paint(0x41625c),Paint(0xbba47d),JadeField::Ease(470.,521.,z)).ToFColor(false);
          }
       }
    }
    if(info.Island&&tile->Crowns>0){
       if(FMath::Abs(key.X)<50000){
          // The old prebuilt stand has different thinning. Rebuild proxies
          // and their shadows from exactly one placement stream.
          const int reserve=tile->Crowns;
          tile->Crowns=0;
          TArray<FVector4f> roots;roots.Reserve(reserve);
          PlantCell(*tile,key,false,false,&roots);
          CastForest23(*tile,key,78,roots);
       }
       else if(key.X< -50000){
          tile->Crowns=0;PlantCell(*tile,key+FIntPoint(100000,0),false,false,nullptr,0,true);
       }
    }
    tile->CachedBytes=int32(size);
    return tile;
 };
 if(auto result=unpack())return result;
 return MakeCell(key,skip,dry,compact);
}
#if WITH_EDITOR
inline int64 WriteCell(FIntPoint key){
 auto tile=MakeCell(key,false,false,false);
 TArray<uint8> bytes;bytes.AddZeroed(sizeof(FPrefix));
 for(auto* b:{&tile->Soil,&tile->Sea,&tile->Flora,&tile->Reef[0],&tile->Reef[1],&tile->Reef[2]}){
    const int count=b->I.IsEmpty()?0:b->P.Num();
    const FCounts c{count,b->I.Num(),b->Map?1:0};
    check(count<=b->C.Num()&&(!b->Map||count<=b->UV.Num()));
    bytes.Append(reinterpret_cast<const uint8*>(&c),sizeof(c));
    const int32 offset=bytes.AddUninitialized(count*sizeof(FPoint));
    auto* out=reinterpret_cast<FPoint*>(bytes.GetData()+offset);
    for(int i=0;i<count;i++){
       const auto& p=b->P[i];const auto uv=b->Map?b->UV[i]:FVector2D::ZeroVector;
       out[i]={float(p.X),float(p.Y),float(p.Z),b->C[i],float(uv.X),float(uv.Y)};
    }
    if(c.I)bytes.Append(reinterpret_cast<const uint8*>(b->I.GetData()),c.I*4);
 }
 const uint32 hash=FCrc::MemCrc32(bytes.GetData()+sizeof(FPrefix),int32(bytes.Num()-sizeof(FPrefix)));
 const FPrefix info{Schema,hash,key.X,key.Y,tile->Crowns,int(JadeField::Island())};
 FMemory::Memcpy(bytes.GetData(),&info,sizeof(info));
 const auto path=Page(key);
 if(!FFileHelper::SaveArrayToFile(bytes,*path))return -1;
 return bytes.Num();
}
inline void BakeCells(){
 const bool large=JadeField::Island();
 TSet<FIntPoint> all;
 for(int mode=0;mode<3;mode++){
    const int offset=mode==1?-100000:mode==2?100000:0;
    const int w=mode==2?864:288;
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Page({offset,0})),true);
    auto stamp=[&](double x,double y,int r){
       int cx=FMath::FloorToInt(x/w),cy=FMath::FloorToInt(y/w);
       for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)
          if(i*i+j*j<=(r+1)*(r+1))all.Add({cx+offset+i,cy+j});
    };
    if(!large){
       int rx=mode==0?12:mode==1?16:15;
       int ry=mode==0?9:mode==1?13:11;
       for(int j=-ry;j<ry;j++)for(int i=-rx;i<=rx;i++)all.Add({offset+i,j});
       // Include the islands and sea passages that are visible past the
       // mouth. They can be visited under manual control after the guide.
       for(const auto& arc:JadeField::Islets){
          int cover=FMath::CeilToInt(FMath::Max(arc.A,arc.B)/w);
          stamp(arc.X,arc.Y,cover+(mode==0?3:10));
       }
    }else{
       // Cover each departure and the main summit -> lake -> south corridor.
       const int r=mode==0?9:mode==1?12:12;
       for(auto pos:{FVector2D(-6775,-7200),FVector2D(-5866,-8375),
           FVector2D(1060,420),FVector2D(-1840,10250),FVector2D(19400,-3525)})
           stamp(pos.X,pos.Y,r);
       for(int i=1;i<=7;i++){
          const double t=i*.125;
          stamp(-6775.+7835.*t,-7200.+7620.*t,mode==0?6:r-2);
          stamp(1060.-2900.*t,420.+9830.*t,mode==0?6:r-2);
          stamp(1060.+18340.*t,420.-3945.*t,mode==0?6:r-1);
       }
    }
 }
 TArray<FIntPoint> queue=all.Array();
 TArray<int64> sizes;sizes.SetNumZeroed(queue.Num());
 // Keep workers bounded even on a many-core machine.
 ParallelFor(5,[&](int k){
    for(int i=k;i<queue.Num();i+=5)sizes[i]=WriteCell(queue[i]);
 });
 int64 sum=0,peak=0;int broken=0;
 for(int i=0;i<sizes.Num();i++){
    sum+=sizes[i];peak=FMath::Max(peak,sizes[i]);
    if(sizes[i]<=0||sizes[i]>(32<<20))++broken;
 }
 UE_LOG(LogTemp,Display,TEXT("XR_BAKED_CELLS map=%d files=%d bytes=%lld largest=%lld invalid=%d"),int(large),queue.Num(),sum,peak,broken);
 if(broken)UE_LOG(LogTemp,Error,TEXT("XR_BAKE_FAIL bad cell output"));
}
#endif
}
