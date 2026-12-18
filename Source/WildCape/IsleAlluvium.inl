// Narrow riparian shelves. One 25 m block contains a 32x32 grid
// of faces with a shared final row and column. Heights are signed 1/16 m.
namespace Alluvium {
    constexpr int Width=33, Count=Width*Width;
    struct FReach{ TArray<int32> Tile; };
    inline FReach Sectors[64*48];
    inline TArray<uint8> Knots;
    inline bool Init(){
        for(auto& row:Sectors)row.Tile.Reset();
        Knots.Reset();
        const FString file=FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Ripples.bin");
        if(!FPaths::FileExists(file))return true;
        if(!FFileHelper::LoadFileToArray(Knots,*file)||Knots.Num()<8)return false;
        const auto* tag=reinterpret_cast<const int32*>(Knots.GetData());
        if(tag[0]!=0x4c4c4952||tag[1]<1||tag[1]>105000||Knots.Num()!=8+(4+Count*2)*tag[1])return false;
        int32 step=8,used=0;
        for(int i=0;i<tag[1];++i){
            auto* xy=reinterpret_cast<const int16*>(Knots.GetData()+step);
            const int x=xy[0]+1280,y=xy[1]+960;
            if(x<0||y<0||x>=2560||y>=1920)return false;
            auto& t=Sectors[x/40+y/40*64].Tile;
            if(t.IsEmpty()){t.SetNumZeroed(1600);++used;}
            auto& key=t[(x%40)+40*(y%40)];
            if(key)return false;
            key=step+4;
            step+=4+Count*2;
        }
        UE_LOG(LogTemp,Display,TEXT("ISLE_RIBS blocks=%d sectors=%d bytes=%d"),tag[1],used,Knots.Num());
        return true;
    }
    FORCEINLINE float Top(double x,double y,float bed){
        if(Knots.IsEmpty()||x< -32000.||x>=32000.||y< -24000.||y>=24000.)return bed;
        const double px=(x+32000.)*.04,py=(y+24000.)*.04;
        const int j=int(py),i=int(px);
        const auto& t=Sectors[i/40+64*(j/40)].Tile;
        if(t.IsEmpty())return bed;
        const int32 offset=t[(j%40)*40+i%40];
        if(!offset)return bed;
        const double u=(px-i)*32.,v=(py-j)*32.;
        const int a=int(u),b=int(v);
        const float fx=float(u-a),fy=float(v-b);
        const int16* q=reinterpret_cast<const int16*>(Knots.GetData()+offset)+a+b*Width;
        const float h=q[0]*(1.f-FMath::Max(fx,fy))+q[Width+1]*FMath::Min(fx,fy)+
            (fx>fy?q[1]*(fx-fy):q[Width]*(fy-fx));
        return FMath::Max(bed,h*.0625f);
    }
}
