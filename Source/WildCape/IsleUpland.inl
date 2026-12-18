// Immutable, kilometre-aligned fine surveys for the hinterland.
// Terrain, inland water, flora and the dragon use the same knots. The
// cooked asset loader and the Nanite build commandlet share this code.
namespace Upland {
inline constexpr int CELLS=160,NX=161,Count=NX*NX,Across=64,Down=48;
struct FSection{
    const uint16* Height=nullptr;
    const uint8* Blend=nullptr;
    const uint16* Level=nullptr;
    const uint8* Bearing=nullptr;
    const uint8* Power=nullptr;
};
inline TArray<uint8> Survey;
inline FSection Sections[Across*Down];
inline bool Occupied[16*12]={};
inline bool Flowing[16*12]={};
inline bool Init(){
    const FString file=FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Upland.bin");
    if(!FPaths::FileExists(file))return true; // previous island, separate dragon demo
    if(!FFileHelper::LoadFileToArray(Survey,*file)||Survey.Num()<32)return false;
    const auto* head=reinterpret_cast<const int32*>(Survey.GetData());
    const int blocks=head[5],streams=head[6];
    if(head[0]!=0x4c414e44||head[1]!=1||head[2]!=Across||head[3]!=Down||head[4]!=CELLS||
       blocks<=0||blocks>Across*Down||streams<0||streams>blocks||
       Survey.Num()!=32+blocks*(9+3*Count)+streams*4*Count)return false;
    int offset=32,wetCount=0;
    for(int i=0;i<blocks;i++){
        if(offset+9+3*Count>Survey.Num())return false;
        auto* data=Survey.GetData()+offset;
        auto* label=reinterpret_cast<const uint16*>(data);
        const int a=label[0],b=label[1];
        const bool wet=label[2]!=0;
        if(a>=Across||b>=Down)return false;
        const int tile=(a/4)+(b/4)*16;
        auto& q=Sections[a+b*Across];
        Occupied[tile]=true;
        q.Height=reinterpret_cast<const uint16*>(data+8);
        q.Blend=data+8+Count*2;
        offset+=9+3*Count;
        if(wet){
            if(offset+4*Count>Survey.Num())return false;
            q.Level=reinterpret_cast<const uint16*>(Survey.GetData()+offset);
            q.Bearing=Survey.GetData()+offset+2*Count;
            q.Power=q.Bearing+Count;
            offset+=4*Count;
            Flowing[tile]=true;
            wetCount++;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("LAND_CHART patches=%d wet=%d bytes=%d"),blocks,wetCount,Survey.Num());
    return offset==Survey.Num()&&streams==wetCount;
}
struct FLocal {
    const FSection* Q;
    int I;
    float A,B;
    FORCEINLINE FLocal(double x,double y):Q(nullptr),I(0),A(0),B(0){
        if(x< -32000.||x>=32000.||y< -24000.||y>=24000.)return;
        const double u=x+32000.,v=y+24000.;
        int a=int(u*.001),b=int(v*.001);
        if(a>=Across||b>=Down)return;
        Q=Sections+a+b*Across;
        if(!Q->Height)return;
        const double dx=(u-1000.*a)*.16,dy=(v-1000.*b)*.16;
        const int i=FMath::Min(int(dx),CELLS-1),j=FMath::Min(int(dy),CELLS-1);
        A=float(dx-i);B=float(dy-j);I=i+j*NX;
    }
    template<typename Value>
    FORCEINLINE float Bilinear(const Value* field)const{
        const auto* p=field+I;
        return (p[0]+A*(p[1]-p[0]))*(1.f-B)+(p[NX]+A*(p[NX+1]-p[NX]))*B;
    }
    FORCEINLINE float SurveyHeight()const{return Bilinear(Q->Height)*.125f-4096.f;}
    FORCEINLINE float Stage()const{
        if(!Q||!Q->Level)return 0.f;
        const auto* p=Q->Level+I;
        if(!(p[0]&&p[1]&&p[NX]&&p[NX+1]))return 0.f;
        // Same diagonal as FPoolMesh::Quad. 0 means outside a chart,
        // 1 is the submerged end of a tidal reach.
        return .0625f*(p[0]*(1.f-FMath::Max(A,B))+p[NX+1]*FMath::Min(A,B)+
            (A>B?p[1]*(A-B):p[NX]*(B-A))-1.f);
    }
};
inline float Stage(double x,double y,float tolerance=.34f){
    FLocal p(x,y);
    const float h=p.Stage();
    return h>0.f&&Alluvium::Top(x,y,p.SurveyHeight())<h+tolerance?h:0.f;
}
inline bool Bank(double x,double y,float margin){
    FLocal p(x,y);
    if(!p.Q||!p.Q->Level)return false;
    const float h=p.Stage();
    return h>.0f&&Alluvium::Top(x,y,p.SurveyHeight())<h+margin;
}
inline bool Current(double x,double y,double& yaw,double& force){
    FLocal p(x,y);
    if(!p.Q||!p.Q->Level)return false;
    const int i=p.I+(p.A>.5f)+(p.B>.5f?NX:0);
    if(!p.Q->Level[i])return false;
    yaw=p.Q->Bearing[i]*(UE_DOUBLE_PI/128.);
    force=p.Q->Power[i]/255.;
    return true;
}
inline void HabitatBlend(FVector& env,float x,float y){
    FLocal p(x,y);
    if(!p.Q||!p.Q->Level)return;
    const float h=p.Stage();
    if(h<=0.f)return;
    const float wet=Ramp(22.f,1.f,p.SurveyHeight()-h);
    env.X=FMath::Lerp(env.X,.952,wet);
    env.Y=FMath::Lerp(env.Y,.743,wet);
}
}
