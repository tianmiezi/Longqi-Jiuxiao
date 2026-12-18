// Kilometre sections share a surveyed edge. Split the translucent meshes
// into small watersheds, keeping their bounds tight for depth sorting.
namespace Outlets {
using RainBasin::UnitByte;
template<typename Create> void Place(Create& add){
    using namespace LQ::Upland;
    TArray<int32> ids;ids.SetNumUninitialized(Count);
    int patches=0,links=0,knots=0;
    for(int y=0;y<Down;y+=2)for(int x=0;x<Across;x+=2){
        FPoolMesh mesh;
        for(int b=y;b<y+2;b++)for(int a=x;a<x+2;a++){
            const auto& s=Sections[a+b*Across];
            if(!s.Level)continue;
            FMemory::Memset(ids.GetData(),255,Count*sizeof(int32));
            const int x0=1000*a-32000,y0=1000*b-24000;
            auto elevation=[](uint16 v){return .0625*(double(v)-1.);};
            auto bed=[](uint16 v){return .125*double(v)-4096.;};
            auto write=[&](int k){
                if(ids[k]!=INDEX_NONE)return ids[k];
                const int i=k%LQ::Upland::NX,j=k/LQ::Upland::NX;
                const double X=x0+i*6.25,Y=y0+j*6.25;
                const double h=elevation(s.Level[k]);
                auto sample=[&](int dx,int dy){
                    const int u=i+dx,v=j+dy;
                    uint16 code=0;
                    if(u>=0&&u<LQ::Upland::NX&&v>=0&&v<LQ::Upland::NX)code=s.Level[u+v*LQ::Upland::NX];
                    else{
                        FLocal other(X+dx*6.25,Y+dy*6.25);
                        if(other.Q&&other.Q->Level)code=other.Q->Level[other.I];
                    }
                    return code?elevation(code):h;
                };
                const double sx=(sample(1,0)-sample(-1,0))*.08;
                const double sy=(sample(0,1)-sample(0,-1))*.08;
                const FVector n=FVector(-sx,-sy,1.).GetSafeNormal();
                const double dir=s.Bearing[k]*(UE_DOUBLE_PI/128.);
                const double power=s.Power[k]/255.;
                const double depth=h-bed(s.Height[k]);
                const double strength=Ramp(.06,1.75,h);
                const double ripples=.098*power*T(X+.139*Y,Y-.268*X,12.13);
                const auto tone=FColor(UnitByte(.5+.5*FMath::Cos(dir)),UnitByte(.5+.5*FMath::Sin(dir)),
                    UnitByte(power*strength),UnitByte(Ramp(.01,15.,depth)*strength));
                const double surface=h+.06*strength+ripples*strength-.41*(1.-strength);
                ids[k]=mesh.Add({X,Y,surface},n,tone,X*.01,Y*.01);
                return ids[k];
            };
            for(int j=0;j<CELLS;j++)for(int i=0;i<CELLS;i++){
                const int k=i+j*LQ::Upland::NX;
                const auto* z=s.Level+k;const auto* h=s.Height+k;
                if(!z[0]||!z[1]||!z[LQ::Upland::NX]||!z[LQ::Upland::NX+1])continue;
                if(z[0]<=1&&z[1]<=1&&z[LQ::Upland::NX]<=1&&z[LQ::Upland::NX+1]<=1)continue;
                if(elevation(z[0])+1.37<bed(h[0])&&elevation(z[1])+1.37<bed(h[1])&&
                   elevation(z[LQ::Upland::NX])+1.37<bed(h[LQ::Upland::NX])&&elevation(z[LQ::Upland::NX+1])+1.37<bed(h[LQ::Upland::NX+1]))continue;
                mesh.Quad(write(k),write(k+1),write(k+LQ::Upland::NX),write(k+LQ::Upland::NX+1));
            }
        }
        if(!mesh.Faces.Num())continue;
        auto* chunk=add(mesh,TEXT("/Game/World/M_Naiad.M_Naiad"),false);
        chunk->SetCullDistance(1720000.f);
        ++patches;links+=mesh.Faces.Num()/3;knots+=mesh.Vert.Num();
    }
    UE_LOG(LogTemp,Display,TEXT("LAND_RIVERS sections=%d knots=%d triangles=%d"),patches,knots,links);
}
}
