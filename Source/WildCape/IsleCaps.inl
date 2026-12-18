// Bedrock caps have no free underside. Keep them in the ground query,
// rather than linking unrelated rock roofs across an open glacial valley.
namespace Snowline {
 struct FTile {
     int32 x=0,y=0,n=0,m=0,s=1;
     TArray<int16> surface;
 };
 inline TArray<FTile> All;
 inline bool Init(){
    All.Reset();
    int64 count=0;
    for(const TCHAR* key:{TEXT("Tailrace"),TEXT("Arista"),TEXT("Chimney")}){
       const FString file=FPaths::ProjectContentDir()/TEXT("Survey/Longqi")/(FString(TEXT("Raised_"))+key+TEXT(".bin"));
       if(!FPaths::FileExists(file))continue;
       TArray<uint8> bytes;
       if(!FFileHelper::LoadFileToArray(bytes,*file)||bytes.Num()<24)return false;
       const auto* header=reinterpret_cast<const int32*>(bytes.GetData());
       if(header[0]!=0x5249514c)return false;
       auto& tile=All.AddDefaulted_GetRef();
       tile.x=header[1];tile.y=header[2];tile.n=header[3];tile.m=header[4];tile.s=header[5];
       if(tile.s<1||tile.s>4||tile.n<2||tile.m<2||tile.n>7601||tile.m>7601||bytes.Num()!=24+tile.n*tile.m*2)return false;
       tile.surface.SetNumUninitialized(tile.n*tile.m);count+=tile.surface.Num();
       FMemory::Memcpy(tile.surface.GetData(),bytes.GetData()+24,bytes.Num()-24);
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_HORNS regions=%d ground=%lld"),All.Num(),count);
    return true;
 }
 inline float Top(const float x,const float y,float bed){
    if(x> -3200.f||x< -10850.f||y> -5000.f||y< -13950.f)return bed;
    for(const auto& tile:All){
       const float a=(x-tile.x)/tile.s,b=(y-tile.y)/tile.s;
       if(a<0.f||b<0.f||a>=tile.n-1||b>=tile.m-1)continue;
       const int i=int(a),j=int(b);
       const int16* row=tile.surface.GetData()+i+j*tile.n;
       const auto value=[&](int k){return row[k]==MIN_int16?bed:row[k]*.125f;};
       const float l=FMath::Lerp(value(0),value(1),a-i);
       const float r=FMath::Lerp(value(tile.n),value(tile.n+1),a-i);
       bed=FMath::Max(bed,FMath::Lerp(l,r,b-j));
    }
    return bed;
 }
}
