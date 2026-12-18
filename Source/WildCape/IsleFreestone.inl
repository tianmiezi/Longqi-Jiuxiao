// Split the flowing water by terrain sector. Each panel follows the same
// diagonal as the world height query, with controls for standing waves,
// back eddies and the open tongue of clear water in the middle.
namespace Freestone {
struct FKnot{
    int16 X,Y;float Stage;int16 Dx,Dy;uint16 Station;int16 Lateral;
    uint8 Fx,Fy,Work,Depth;
};
static_assert(sizeof(FKnot)==20);
struct FPanel{
    int32 Sector,Count,Triangles;
    const FKnot* Water;
    const int32* Indices;
};
struct FReach {
    TArray<uint8> Data;
    TArray<FPanel> Tiles;
    bool Read(){
        const auto path=FPaths::ProjectContentDir()/TEXT("Survey/Longqi/LocalStage.bin");
        if(!FPaths::FileExists(path)||FParse::Param(FCommandLine::Get(),TEXT("CompareRun")))return false;
        if(!FFileHelper::LoadFileToArray(Data,*path)||Data.Num()<8)return false;
        auto* bytes=Data.GetData();
        const auto* head=reinterpret_cast<const int32*>(bytes);
        if(head[0]!=0x52414E4B||head[1]>640||head[1]<1)return false;
        int offset=8,nodes=0,faces=0;
        for(int i=0;i<head[1];++i){
            if(Data.Num()-offset<12)return false;
            auto* r=reinterpret_cast<const int32*>(bytes+offset);
            const int k=r[0],n=r[1],f=r[2];
            offset+=12;
            if(n<1||n>246000||f<1||f>470000||k<0||k>=3072||Data.Num()-offset<20*n+12*f)return false;
            auto* pts=reinterpret_cast<const FKnot*>(bytes+offset);
            auto* idx=reinterpret_cast<const int32*>(bytes+offset+20*n);
            for(int t=0;t<3*f;++t)if(uint32(idx[t])>=uint32(n))return false;
            Tiles.Add({k,n,f,pts,idx});offset+=20*n+12*f;
            nodes+=n;faces+=f;
        }
        if(offset!=Data.Num())return false;
        UE_LOG(LogTemp,Display,TEXT("ISLE_RAPIDS reaches=%d knots=%d faces=%d"),Tiles.Num(),nodes,faces);
        return true;
    }
    template<typename Create>
    void Place(Create& add,TObjectPtr<UMaterialInstanceDynamic>& current){
        for(const FPanel& panel:Tiles){
            FPoolMesh mesh;
            mesh.Vert.Reserve(panel.Count);mesh.N.Reserve(panel.Count);
            mesh.Tan.Reserve(panel.Count);mesh.Ink.Reserve(panel.Count);mesh.UV.Reserve(panel.Count);
            for(int i=0;i<panel.Count;++i){
                const auto& p=panel.Water[i];
                FVector n=FVector(-.0001*p.Dx,-.0001*p.Dy,1.).GetSafeNormal();
                mesh.Add(FVector(p.X*3.125,p.Y*3.125,p.Stage),n,
                         FColor(p.Fx,p.Fy,p.Work,p.Depth),p.Station*.25-730.,p.Lateral*(1./32.));
            }
            mesh.Faces.Append(panel.Indices,panel.Triangles*3);
            auto* q=add(mesh,TEXT("/Game/World/M_Swiftwater.M_Swiftwater"),false);
            if(!current)current=q->CreateDynamicMaterialInstance(0);
            else q->SetMaterial(0,current.Get());
            q->SetBoundsScale(1.16f);q->SetCullDistance(1730000.f);
        }
        Tiles.Reset();Data.Reset();
    }
};
}
