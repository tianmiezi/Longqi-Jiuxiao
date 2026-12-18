#include "JadeScenery.h"
#include "CapeField.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/PackageName.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"

namespace Jade {
namespace {
constexpr int CellSize=288;
constexpr int StandardRange=2;
constexpr int DrawRange=12; // At sea level keep 10.37 km of 864 m pages plus the whole-island shell.
constexpr int MiddleRange=3;
// Beyond the middle ring, use a single receiver with clustered silhouettes per 3 x 3 outer pages.
constexpr int RidgeRatio=3;
constexpr int RidgeSize=CellSize*3*RidgeRatio;
constexpr int RidgeRange=DrawRange/RidgeRatio;
inline double ArcRand(FRandomStream& rnd){return rnd.FRandRange(-1.f,1.f);}
inline double Wave(double x,double y){
 return FMath::Sin(.033*x+.017*y+.77*FMath::Sin(y*.0088))*.56+
        .31*FMath::Sin(.014*y-.006*x)+.13*FMath::Cos(.1*x+.09*y);
}
#include "JadeGround.inl"
#include "JadeChannel27.inl"
#include "JadeTree21.inl"
#include "JadePlants.inl"
#include "JadeGarden.inl"
void CastForest23(FJadeChunk&,FIntPoint,int,const TArray<FVector4f>&);
namespace Pools21 {inline double Receiver(double x,double y);}
#include "JadeUnderstory.inl"
#include "JadeLagoon23.inl"
namespace Shoals23 { void Bait(FBrush&,FVector,double,double,int,bool,bool); }
#include "JadePools21.inl"
#include "JadeShoals23.inl"
#include "JadeHabitats22.inl"
#include "JadeShore.inl"
TSharedPtr<FJadeChunk> MakeCell(FIntPoint key,bool skipLand,bool skipWater,bool compact,TArray<FVector4f>* canopyBake=nullptr);
#if WITH_EDITOR
// The light-field baker uses the exact game heights and canopy placements.
// All tracing and filtering are offline. No file writing on the headset.
void ExportRiverLight(){
 using namespace JadeField;
 TArray<float> heights;
 const int w=4096,h=2048;
 heights.SetNumUninitialized(w*h);
 ParallelFor(h,[&](int y){
    for(int x=0;x<w;++x)heights[x+y*w]=Bed((x+.5)*.75-1280.,(y+.5)*.75-768.);
 });
 TArray<FVector4f> trees;
 TArray<FVector3f> occluders;
 auto capture=[&](FBrush& mesh,bool ground=false){
    for(int i=0;i<mesh.I.Num();i+=3){
       const int a=mesh.I[i];
       if((ground&&mesh.UV[a].Y<3.5)||mesh.UV[a].X>=4.)continue; // terrain already sampled; fish move
       for(int j=0;j<3;++j)occluders.Emplace(mesh.P[mesh.I[i+j]]*.01);
    }
 };
 for(int y=-3;y<=2;y++)for(int x=-5;x<=6;x++){
    const auto tile=MakeCell(FIntPoint(x,y),false,true,false,&trees);
    capture(tile->Soil,true);
    for(auto& group:tile->Reef)capture(group);
 }
 const FString root=FPaths::ProjectSavedDir();
 auto writeField=[&](const TCHAR* file,const auto& data){
    return FFileHelper::SaveArrayToFile(TArrayView<const uint8>(reinterpret_cast<const uint8*>(data.GetData()),data.Num()*sizeof(data[0])),*(root/file));
 };
 const bool ok=writeField(TEXT("Pass.f32"),heights)&&writeField(TEXT("Crowns.f32"),trees)&&writeField(TEXT("Shore.f32"),occluders);
 UE_LOG(LogTemp,Display,TEXT("XR_BAKE path=%s trees=%d success=%d"),*root,trees.Num(),ok);
}
#endif
TSharedPtr<FJadeChunk> MakeCell(FIntPoint key,bool skipLand,bool skipWater,bool compact,TArray<FVector4f>* canopyBake){
 using namespace JadeField;
 auto tile=MakeShared<FJadeChunk>();
 const bool skyline24=key.X>150000;
 const bool far=key.X>50000;
 const bool middle=key.X< -50000;
 if(far)key.X-=skyline24?200000:100000;
 if(middle)key.X+=100000;
 const int length=CellSize*(skyline24?9:far?3:1);
 const bool channel=!Island()&&!far&&key.X>=2&&key.X<=4&&key.Y>=-1&&key.Y<=0;
 const bool bank=!Island()&&!far&&key.X>=-2&&key.X<2&&key.Y>=-1&&key.Y<=0;
 // In the guided valley budget triangles for the skyline close to the river.
 // Beyond the estuary the survey is submerged and does not need the same grid.
 const bool pass=far&&!Island();
 const bool ridge=pass&&key.X>=-2&&key.X<2&&key.Y>=-1&&key.Y<1;
 const int distant=skyline24?36:!pass?(compact?18:26):ridge?(compact?32:44):
    key.X>=2?10:(compact?16:19);
 const int n=skyline24?40:far?distant:middle?(compact?14:21):channel?(compact?64:132):bank?(compact?42:104):(compact?32:Island()?78:70);
 const int w=n+1;
 const double step=double(length)/n;
 TArray<FSite> points;points.SetNumUninitialized(w*w);
 for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
    double x=key.X*length+i*step,y=key.Y*length+j*step;
    points[i+j*w]=Site(x,y);
 }
 if(pass&&key.X<2){
    // Band-limit the fine erosion before displaying the coarse silhouette.
    // Include a one-vertex halo, so shared vertices see the same neighbours.
    TArray<float> filtered;filtered.SetNumUninitialized(w*w);
    auto height=[&](int i,int j)->double{
       if(i>=0&&i<=n&&j>=0&&j<=n)return double(points[i+j*w].Floor);
       return double(Bed(key.X*length+i*step,key.Y*length+j*step));
    };
    for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
       const double h=height(i,j);
       const double x=key.X*length+i*step,y=key.Y*length+j*step;
       const double inland=Ease(24.,115.,FMath::Abs(y-Centre(x))-Width(x));
       const double sides=height(i-1,j)+height(i+1,j)+height(i,j-1)+height(i,j+1);
       const double corners=height(i-1,j-1)+height(i+1,j-1)+height(i-1,j+1)+height(i+1,j+1);
       filtered[i+j*w]=float(h+inland*(2.*sides+corners-12.*h)/16.);
    }
    for(int k=0;k<w*w;k++)points[k].Floor=filtered[k];
 }
 auto& ground=tile->Soil;ground.Map=true;
 // The ocean, reservoirs and demonstration valley have continuous meshes.
 // Small tributaries still follow the sampled grade of their own tile.
 skipWater|=!Island()||far;
 auto& water=tile->Sea;
 for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
    const int id=i+w*j;
    const double x=key.X*length+i*step,y=key.Y*length+j*step;
    const FSite& sample=points[id];
    double dx=(points[i>0?id-1:id].Floor-points[i<n?id+1:id].Floor)/(step*(i>0&&i<n?2.:1.));
    double dy=(points[j>0?id-w:id].Floor-points[j<n?id+w:id].Floor)/(step*(j>0&&j<n?2.:1.));
    double slope=FMath::Sqrt(dx*dx+dy*dy);
    auto normal=SafeUnit(FVector(dx,dy,1.));
    const double az=(normal|SunVector());
    double lower=skyline24?(8.+FMath::Min(38.,slope*27.)):far?(1.9+FMath::Min(22.,slope*14.)):0.;
    if(pass){
       const double bankDistance=FMath::Abs(y-Centre(x))-Width(x);
       const double recess=1.-Ease(34.,112.,bankDistance);
       const double ramp=1.-FMath::Exp(-1.32*slope);
       lower=(ridge?4.3:6.)+(ridge?10.6:16.5)*ramp+12.*recess;
    }
    SurfacePoint(ground,sample,x,y,slope,az,lower);
    if(!skipWater){
       double stage=sample.Pool;
       // Extend a dry bank's mesh by one sample so the plane actually meets
       // the slope. A river must not fall back to sea level on this edge.
       if(!Island())stage=Stream(x);
       else if(stage<=0.&&sample.Floor>0.){
          for(int k:{1,-1,w,-w})if(id+k>=0&&id+k<w*w&&points[id+k].Pool>0.&&points[id+k].Pool<=sample.Floor+2.)
             stage=FMath::Max(stage,double(points[id+k].Pool));
       }
       float sea=Island()?float(stage<.01&&sample.Brook==0):float(Ease(925.,1420.,x));
       float depth=float(Ease(.0,34.,stage-sample.Floor));
       float line=float(Ease(4.2,.0,FMath::Abs(stage-sample.Floor)));
       water.V({x,y,stage},FLinearColor(sea,depth,line,1.f));
    }
    if(i&&j){
       int a=id-w-1,b=id-w,c=id,d=id-1;
       const bool portal=Island()&&x>6380.&&x<6637.&&y>1081.&&y<1238.;
       if(portal){
          if(!FSites22::InGallery(ground.P[a],ground.P[b],ground.P[c]))ground.Tri(a,b,c);
          if(!FSites22::InGallery(ground.P[a],ground.P[c],ground.P[d]))ground.Tri(a,c,d);
       }else ground.Quad(a,b,c,d);
       if(!skipWater){
          // The highest pool drains over the carved lip into a separate
          // plunge basin. Never triangulate water through the rock curtain.
          const bool falls=x>6360.&&x<6652.&&y>1014.&&y<1264.;
          const auto bridge=[&](int s,int t,int u){
             if(!falls)return false;
             const double lo=FMath::Min3(water.P[s].Z,water.P[t].Z,water.P[u].Z);
             const double hi=FMath::Max3(water.P[s].Z,water.P[t].Z,water.P[u].Z);
             return hi>24000.&&lo<47520.;
          };
          auto wet=[&](int p){
             const double level=points[p].Pool;
             return level>.03&&FMath::Abs(level-540.)>.075&&FMath::Abs(level-3336.)>.075&&points[p].Floor<level+1.46;
          };
          if(wet(a)||wet(b)||wet(c)||wet(d)){
             if(portal||falls){
                if(!bridge(a,b,c)&&!FSites22::InGallery(water.P[a],water.P[b],water.P[c]))water.Tri(a,b,c);
                if(!bridge(a,c,d)&&!FSites22::InGallery(water.P[a],water.P[c],water.P[d]))water.Tri(a,c,d);
             }else water.Quad(a,b,c,d);
          }
       }
    }
 }
 // Vertical skirts guard the different sample steps at the edge of
 // overlapping terrain grids. The shore and crest use separate surfaces.
 auto skirt=[&](int a,int b){
    int c=ground.P.Num();
    for(int k:{a,b}){
       ground.P.Add(ground.P[k]-FVector::UpVector*(far?5600.:1800.));
       const auto color=ground.C[k];
       const auto uv=ground.UV[k];
       ground.C.Add(color);
       ground.UV.Add(uv);
    }
    if(!Island()||!FSites22::InGallery(ground.P[a],ground.P[b],ground.P[c]))ground.Quad(a,b,c+1,c);
 };
 for(int k=0;k<n;k++){
    skirt(k,k+1);skirt(w*n+k,w*n+k+1);
    skirt(k*w,k*w+w);skirt(k*w+n,k*w+w+n);
 }
 if(!skipLand){PlantCell(*tile,key,compact,far,canopyBake,n,middle,false,false,skyline24);if(channel&&!middle)Garden::Populate(*tile,key,compact);if(!far&&!middle)RiverMargins(*tile,key,compact);}
 return tile;
}
#include "JadeSun21.inl"
#include "JadeBatches.inl"
#include "JadeShelf24.inl"
static TSharedPtr<FJadeChunk> Cell22(FIntPoint key,bool bare,bool dry,bool compact,bool prebuilt){
 const bool skyline24=key.X>150000;
 auto tile=skyline24?MakeCell(key,bare,dry,false):Passage::ReadCell(key,bare,dry,compact,prebuilt);
 if(!JadeField::Island()||!tile)return tile;
 if(FMath::Abs(key.X)>50000)Channel27::Page(tile->Soil,skyline24?2592:key.X>50000?864:288);
 if(key.X>50000&&!bare){
    // Cached far patches each have two perpendicular four-vertex sprays.
    // Retain their root and topology; each now shows a group of 8-10 trees.
    auto& m=tile->Flora;
    if(m.P.Num()==tile->Crowns*8&&m.P.Num()==m.UV.Num()){
       for(int i=0;i<m.P.Num();i+=8){
          const FVector root23=(m.P[i]+m.P[i+1])*.5;
          const int k=int(m.UV[i].X*4.);
          const bool pine=k==2;
          const int row=(i/8+key.Y)&3;
          for(int j=0;j<8;j++){
             const int a=i+j;
             const auto diff=m.P[a]-root23;
             const double s=(pine?2.89:1.98)*(skyline24?1.243:1.);
             m.P[a]=root23+FVector(diff.X*s,diff.Y*s,diff.Z*1.125-127.);
             m.UV[a].X=4.+.25*((pine?2:0)+((j/4+i/8)&1))+(m.UV[a].X-.25*k);
             m.UV[a].Y+=.25*row;
          }
       }
       // Thin the outer tree line on a fixed hash, leaving all land covered.
       // Keep UVs and shadow colours in lockstep with the selected roots.
       int keep25=0;
       for(int i=0;i<m.P.Num()/8;++i){
          const uint32 mark25=(uint32(i)*2654435761u+uint32(key.X)*3812015801u+uint32(key.Y)*251598131u);
          if((mark25>>24)<(skyline24?39u:33u))continue;
          if(i!=keep25)for(int j=0;j<8;j++){
             m.P[8*keep25+j]=m.P[8*i+j];m.UV[8*keep25+j]=m.UV[8*i+j];m.C[8*keep25+j]=m.C[8*i+j];
          }
          ++keep25;
       }
       m.P.SetNum(keep25*8,EAllowShrinking::No);m.C.SetNum(keep25*8,EAllowShrinking::No);
       m.UV.SetNum(keep25*8,EAllowShrinking::No);m.I.SetNum(keep25*12,EAllowShrinking::No);
       tile->Crowns=keep25;
       // Beyond two km a grove spans only a few pixels. Interleave the
       // two orientations across the stand. Keep every stand and its seed.
       if(skyline24){
          const int n=m.P.Num()/8;
          m.I.Reset();
          for(int i=0;i<n;++i){
             const int at=i*8+((i+key.Y)&1)*4;
             const int first=i*4;
             for(int j=0;j<4;++j){
                m.P[first+j]=m.P[at+j];m.UV[first+j]=m.UV[at+j];m.C[first+j]=m.C[at+j];
             }
             m.Quad(first,first+1,first+2,first+3);
          }
          m.P.SetNum(n*4,EAllowShrinking::No);m.C.SetNum(n*4,EAllowShrinking::No);
          m.UV.SetNum(n*4,EAllowShrinking::No);
       }
    }
 }
 if(FMath::Abs(key.X)>=50000)return tile;
 if(!bare){
    if(!tile->CachedBytes&&!compact&&tile->Crowns>0)ReceiveForest21(*tile,key,78);
    if(!compact&&!prebuilt)Understory::Edge(*tile,key,false);
 }
 if(!JadeField::FSites22::Touches(key,288))Simplify24(tile->Soil);
 if(!dry)Shoals23::Range(*tile,key);
 if(!bare)Habitats22::Margin(tile->Sites22[0],key);
 if(!dry)Habitats22::Mist(tile->Sites22[1],key);
 if(key==FIntPoint(22,3)){
    Habitats22::Gallery(tile->Sites22[2],tile->Sites22[3],tile->Sites22[1],tile->Sites22[0]);
    if(dry){tile->Sites22[3]={};tile->Sites22[1]={};}
    if(bare)tile->Sites22[0]={};
 }
 return tile;
}
#if WITH_EDITOR
#include "SpaceReefExport.inl"
#endif
} // namespace
} // Jade

#include "JadeFauna27.inl"
#include "JadeLandmarks.inl"
#include "JadeWoods18.inl"
void FJadeScenery::Initialize(AActor* owner,USceneComponent* parent,UMaterialInterface* ink,TArray<TObjectPtr<UMaterialInterface>>& saved){
 Owner=owner;Anchor=parent;Ink=ink;saved.Add(ink);
 const TCHAR* args=FCommandLine::Get();
 SkipFoliage=FParse::Param(args,TEXT("XRNoForest"));
 SkipSurface=FParse::Param(args,TEXT("XRNoWater"));
 SkipDragon=FParse::Param(args,TEXT("XRNoSkin"));
 SkipFX=FParse::Param(args,TEXT("XRNoFX"));
 SurveyMode=FParse::Param(args,TEXT("XRSurvey"));
#if WITH_EDITOR
 if(FParse::Param(args,TEXT("XRBakeCells")))Jade::Passage::BakeCells();
 if(!Atlas&&FParse::Param(args,TEXT("XRRouteBake")))Jade::ExportRiverLight();
#endif
 auto material=[&](const TCHAR* name){
    FString path=FString::Printf(TEXT("/Game/XRFlight/M_%s.M_%s"),name,name);
    UMaterialInterface* base=LoadObject<UMaterialInterface>(nullptr,*path);
    if(!base)UE_LOG(LogTemp,Error,TEXT("XR_UNRESOLVED %s"),*path);
    auto* mid=UMaterialInstanceDynamic::Create(base?base:ink,owner);
    saved.Add(mid);return mid;
 };
 if(JadeField::Lunar()){
    Crest=material(TEXT("Pearl"));
    auto* soil=material(TEXT("Mare33"));
    auto* limb=material(TEXT("SkyMoon33"));
    if(BeginMoon33(soil,limb)){
#if WITH_EDITOR
       if(SurveyMode)FAssetCompilingManager::Get().FinishAllCompilation();
#endif
       return;
    }
    // A broken or partial installation can still return to the island.
    ReleaseMoon33();
    JadeField::Current=JadeField::EMap::Island;
    if(!JadeField::Survey.Load()){FPlatformMisc::RequestExit(false);return;}
    UE_LOG(LogTemp,Error,TEXT("XR_LUNA33 damaged data, returning to island"));
 }
 Relief=material(TEXT("Buttress"));
 Reflection=material(TEXT("LookingGlass"));
 OuterWater=material(TEXT("Reach"));
 if(!LoadFeatures()){
    Sectors.Reset();Packed.Reset();
    UE_LOG(LogTemp,Error,TEXT("XR_SCULPTS invalid map payload"));
 }
 PrepareIce();
 Terrain=material(TEXT("Route"));
 Crest=material(TEXT("Pearl"));
 Swell=material(TEXT("Shallow"));
 Inland21=material(TEXT("Inland21"));
 Sky=material(TEXT("Vault"));
 Grove=material(TEXT("Grove"));
 LoadWoods();
 if(Atlas&&!SkipSurface)Jade::Lagoon23::Start();
#if WITH_EDITOR
 if(Atlas&&!SkipSurface&&SurveyMode&&FParse::Param(args,TEXT("XRReefBake")))Jade::ExportSpaceReef();
#endif
 if(Atlas&&!SkipFoliage&&!Jade::Timber21::Load())UE_LOG(LogTemp,Warning,TEXT("XR_BRANCHES21 invalid bank, using canopy fallback"));
 Grotto=material(TEXT("Nursery"));
 Shore22=material(TEXT("Shore22"));Cascade22=material(TEXT("Cascade22"));
 Mist=material(TEXT("CloudSail"));
 Earth=material(TEXT("Planet"));
 StarInk=material(TEXT("DistantStars"));
 if(Atlas){
    Wild27=material(TEXT("Wild27"));StartWild27();
    Stone32=material(TEXT("Court32"));Swim32=material(TEXT("Swim32"));
 }
 UE_LOG(LogTemp,Display,TEXT("XR_SURVEY23 transmission=128 incident=128 low=1320 base=3540 top=10500 volume=504x504x64 max=15400 cards=0 volumetric25=1"));
 SkyLayers();
 SkyVault();
 Horizon();
 Planet();
#if WITH_EDITOR
 // Cold uncooked previews can otherwise display a black default proxy in orbit.
 if(SurveyMode)FAssetCompilingManager::Get().FinishAllCompilation();
#endif
}
void FJadeScenery::SkyLayers(){
 using namespace Jade;
 FBrush sky;
 // A bounded viewing shell keeps the volume in front of distant terrain.
 // Origin and direction are evaluated per eye, from unmodified tracking.
 for(int j=0;j<=16;j++)for(int i=0;i<=32;i++){
    const double a=i*UE_DOUBLE_PI/16.,b=(j/16.-.5)*UE_DOUBLE_PI;
    const double h=FMath::Cos(b);
    int k=sky.V(FVector(h*FMath::Cos(a),h*FMath::Sin(a),FMath::Sin(b))*18.,
       FLinearColor(.0f,PassageRoute?1.f:0.f,1.f,1.f));
    if(i&&j)sky.Quad(k-34,k-33,k,k-1);
 }
 Sheets=sky.Build(Owner.Get(),Anchor,Mist);
 Sheets->SetTranslucentSortPriority(34);Sheets->SetVisibility(false);
 // The view shell evaluates a 3D extinction field. No free-standing cloud cards.
}
void FJadeScenery::SkyVault(){
 using namespace Jade;
 FBrush shell;
 for(int lat=0;lat<=20;lat++){
    double a=UE_DOUBLE_PI*(lat/20.-.5),r=FMath::Cos(a);
    for(int i=0;i<=48;i++){
       double q=UE_DOUBLE_PI*i/24.;
       int k=shell.V(FVector(r*FMath::Cos(q),r*FMath::Sin(q),FMath::Sin(a))*96000.,FLinearColor::White);
       if(lat&&i)shell.Quad(k-50,k-49,k,k-1);
    }
 }
 Heavens=shell.Build(Owner.Get(),Anchor,Sky);
 FRandomStream r(32711);
 FBrush stars;stars.Map=true;
 for(int i=0;i<4620;i++){
    FVector a=r.VRand(),f,g;a.FindBestAxisVectors(f,g);
    double size=.00116+.00273*FMath::Pow(r.FRand(),7.);
    auto c=Blend(Paint(0xaecfff),Paint(0xffebc2),r.FRand())*(.29f+.71f*r.FRand());
    int v=stars.P.Num();
    for(FVector2D uv:{FVector2D(-1.,-1.),FVector2D(1.,-1.),FVector2D(1.,1.),FVector2D(-1.,1.)}){
       int k=stars.V((a+size*(uv.X*f+uv.Y*g))*87000.,c);
       stars.UV[k]=uv;
    }
    stars.Quad(v,v+1,v+2,v+3);
 }
 Stars=stars.Build(Owner.Get(),Anchor,StarInk);
 Stars->SetVisibility(false);
}
#include "JadeWaters.inl"
void FJadeScenery::Planet(){
 using namespace Jade;
 FBrush sphere;sphere.Map=true;
 const int rows=24,columns=48;
 for(int j=0;j<=rows;j++){
    double tilt=UE_DOUBLE_PI*(j/double(rows)-.5);
    for(int i=0;i<=columns;i++){
       double a=i*UE_DOUBLE_PI*2./columns;
       FVector n(FMath::Cos(a)*FMath::Cos(tilt),FMath::Sin(a)*FMath::Cos(tilt),FMath::Sin(tilt));
       int k=sphere.V(n*1550.,FLinearColor::White);
       sphere.UV[k]={double(i)/columns,double(j)/rows};
       if(i&&j)sphere.Quad(k-columns-2,k-columns-1,k,k-1);
    }
 }
 Globe=sphere.Build(Owner.Get(),Anchor,Earth);Globe->SetTranslucentSortPriority(31);Globe->SetVisibility(false);
}
void FJadeScenery::Stream(const FVector& eye,double yaw,bool first){
 using namespace Jade;
 // High-altitude players use the broad terrain and the planet shell.
 // Hold onto cached cells, but stop generating detail no one can see.
 Published25=false;
 const int32 arrival=ArrivalStop;
 ArrivalStop=-1;
 // DMA uploads and retiring old surveys must not arrive as the same burst.
 // The queue contains only invisible sections. Reuse them before freeing any.
 for(int n25=0;!Retire25.IsEmpty()&&n25<(Retire25.Num()>36?4:2);++n25){
    auto p=Retire25.Pop(EAllowShrinking::No);
    if(!p.IsValid())continue;
    p->ClearAllMeshSections();
    if(Reserve.Num()<(Tight?6:24))Reserve.Add(p);else p->DestroyComponent();
 }
 UpdateFeatures(eye,WasUnder);
 const auto here=JadeField::Site(eye.X,eye.Y);
 if(first){
    BlendToSpace=JadeField::Ease(9000.,25200.,eye.Z);
 }
 const bool ground=BlendToSpace<.99999&&eye.Z<FMath::Max(here.Floor,here.Pool)+(Atlas?(Tight?3220.:4570.):6580.);
 if(!ground&&Near){
    Near=false;
    for(auto& pair:Woods)pair.Value.Show(false);
    // Hide sections without reallocating every buffer on the return dive.
    for(auto& t:Live)for(auto p:t.Value.Parts)if(p.IsValid()&&p->IsVisible()&&p->IsMeshSectionVisible(0))p->SetMeshSectionVisible(0,false);
    CurrentCell={-1000,-1000};
 }
 if(!ground){
    // Only finished buffers are collected. In-flight jobs remain bounded.
    for(auto it=Pending.CreateIterator();it;++it)if(it.Value().IsReady())it.RemoveCurrent();
    Queue.Reset();
    return;
 }
 // The survey is already present at every distance. Change the resolution
 // of cells under the rider, keeping the outer silhouette and cache intact.
 const double altitudeAGL=eye.Z-FMath::Max(here.Floor,here.Pool);
 CoarseFlight=altitudeAGL>(CoarseFlight?912.:1340.);
 // Keep a continuous island underneath the active patches. The baked 864 m
 // pages carry the outer ring. Only a small area needs the 288 m patches.
 // At 288 m/s the previous five-wide inner ring changed up to ten pages
 // per row. Keep nine detailed cells and a full lighter ring beyond them.
 const double advance25=Prediction22.Size2D();
 Fast25=Atlas&&!Submerged&&(advance25>(Fast25?131.:171.)||altitudeAGL>(Fast25?218.:320.));
 const int Sides=CoarseFlight?-1:(Compact||Tight||(Atlas&&(Grade22>0||Fast25))?1:StandardRange);
 // Three contiguous landscape scales, 288 / 864 / 2592 m. Group
 // survey and vegetation submissions in the outer nine kilometres.
 const int Outer=Atlas?3:Compact?6:DrawRange;
 const int Horizon24=RidgeRange;
 const int Mid=Atlas?(CoarseFlight?-1:(Compact||Tight?2:MiddleRange)):Outer;
 if(!Near){
    Near=true;FreshTree21=true;
    // HideOverlaps restores exactly the selected representation this frame.
 }
 const FIntPoint next(FMath::FloorToInt(eye.X/CellSize),FMath::FloorToInt(eye.Y/CellSize));
 const FIntPoint wide(100000+FMath::FloorToInt(eye.X/(3*CellSize)),FMath::FloorToInt(eye.Y/(3*CellSize)));
 const FIntPoint crest24(200000+FMath::FloorToInt(eye.X/(9*CellSize)),FMath::FloorToInt(eye.Y/(9*CellSize)));
 auto location=[&](FIntPoint a){
    if(a.X< -50000)a.X+=100000;
    return a;
 };
 auto shell=[&](FIntPoint a){
    return FMath::Max(FMath::Abs(a.X-next.X),FMath::Abs(a.Y-next.Y));
 };
 auto inside=[&](FIntPoint a){
    if(a.X>150000){
       const int dx=a.X-crest24.X,dy=a.Y-crest24.Y;
       return Atlas&&(dx*dx+dy*dy<=(Compact||Tight?13:RidgeRange*(RidgeRange+1)));
    }
    if(a.X>50000){
       const int dx=a.X-wide.X,dy=a.Y-wide.Y;
       return Atlas?dx*dx+dy*dy<=(Outer+1)*Outer:FMath::Abs(dx)<=Outer&&FMath::Abs(dy)<=Outer;
    }
    return shell(location(a))<=Mid;
 };
 auto wanted=[&](FIntPoint a){
    return inside(a)&&(a.X>50000||((a.X< -50000)==(shell(location(a))>Sides)));
 };
 auto recycle=[&](FJadeSection& section){
    ActiveBytes=FMath::Max<int64>(0,ActiveBytes-section.Bytes);
    section.Bytes=0;
    for(auto p:section.Parts)if(p.IsValid()){
       p->SetVisibility(false);
       if(Atlas&&Retire25.Num()<49){Retire25.Add(p);}
       else{
          p->ClearAllMeshSections();
          if(Reserve.Num()<(Tight?6:24))Reserve.Add(p);else p->DestroyComponent();
       }
    }
 };
 auto other=[&](FIntPoint a){
    return a+FIntPoint(a.X< -50000?100000:-100000,0);
 };
 const FVector forward=FRotator(0.,yaw,0.).Vector();
 auto priority=[&](FIntPoint k){
    // A glimpse through the curtain must never reveal the empty canyon.
    // Its whole ceiling belongs to one key, not necessarily the eye's cell.
    if(Atlas&&k==FIntPoint(22,3)&&FMath::Abs(eye.X-6520.)<415.&&FMath::Abs(eye.Y-1142.)<306.)return -2600.;
    const bool broad=k.X>50000;
    const bool horizon=k.X>150000;
    if(broad)k.X-=horizon?200000:100000;
    else k=location(k);
    const double extent=(horizon?9.:broad?3.:1.)*CellSize;
    const FVector v((k.X+.5)*extent-eye.X,(k.Y+.5)*extent-eye.Y,0.);
    return v.Size()-(broad?.29:.379)*(v|forward)+(horizon?1500.:broad?-223.:.0);
 };
 if(first||CurrentCell!=next||LastRing!=Sides){
    LastRing=Sides;
    CurrentCell=next;
    Queue.Reset();
    if(Building&&!wanted(BuildKey)){
       if(auto* partial=Live.Find(BuildKey)){recycle(*partial);Live.Remove(BuildKey);}
       Building.Reset();
    }
    for(auto it=Live.CreateIterator();it;++it){
       // Keep the old representation until *all* parts of its replacement
       // have reached the renderer. Never leave a hole for a worker to fill.
       if(!inside(it.Key())||(!wanted(it.Key())&&Live.Contains(other(it.Key())))){
          recycle(it.Value());it.RemoveCurrent();
       }
    }
    for(int j=-Mid;j<=Mid;j++)for(int i=-Mid;i<=Mid;i++){
       auto key=next+FIntPoint(i,j);
       if(shell(key)>Sides)key.X-=100000;
       if(!Pending.Contains(key)&&!Live.Contains(key)&&(!Building||key!=BuildKey))Queue.Add(key);
    }
    for(int j=-Outer;j<=Outer;j++)for(int i=-Outer;i<=Outer;i++){
       auto key=wide+FIntPoint(i,j);
       if(!inside(key))continue;
       if(!Pending.Contains(key)&&!Live.Contains(key)&&(!Building||key!=BuildKey))Queue.Add(key);
    }
    if(Atlas)for(int j=-Horizon24;j<=Horizon24;j++)for(int i=-Horizon24;i<=Horizon24;i++){
       const auto key=crest24+FIntPoint(i,j);
       if(!inside(key))continue;
       if(!Pending.Contains(key)&&!Live.Contains(key)&&(!Building||key!=BuildKey))Queue.Add(key);
    }
    Queue.Sort([&](FIntPoint a,FIntPoint b){return priority(a)>priority(b);});
 }
 // A menu cut can cross the entire island. Submit the closest visible
 // patch in full before the first post-cut frame. The coarse survey has no
 // grotto wall or reef relief. Never do synchronous work during ordinary flight.
 const double startArrival=arrival>=0?FPlatformTime::Seconds():0.;
 FIntPoint front=next;
 bool priming=false;
 if(arrival>=0&&Atlas&&!CoarseFlight){
    const auto focus=eye+forward*(Submerged?32.:66.);
    front=arrival==9?FIntPoint(22,3):FIntPoint(FMath::FloorToInt(focus.X/CellSize),FMath::FloorToInt(focus.Y/CellSize));
    if(!wanted(front))front=next;
    if(!Building&&Queue.RemoveSingle(front)){
       BuildKey=front;
       Building=Cell22(front,SkipFoliage,SkipSurface,Compact||Tight,Woods.Contains(front));
       Stage=0;
    }
    priming=Building&&BuildKey==front;
 }
 // Prime the visible departure cells behind the launch screen. Later,
 // publish in a bounded time slice, prioritising the current heading.
 const double budgetEnd=FPlatformTime::Seconds()+(first?.44:Grade22>=2?.00068:.00138);
 int uploads25=0;
 for(int tick=0;tick<(first?70:priming?10:6);tick++){
 if(!Building){
    // Never consume the first ready hash slot unconditionally. Recycling
    // that slot could starve a completed, expensive foreground page while
    // dozens of cheap, distant pages passed it. Inspect at most five jobs.
    FIntPoint best=FIntPoint::ZeroValue;
    double lowest=1.e15;
    for(auto it=Pending.CreateIterator();it;++it){
       if(!it.Value().IsReady())continue;
       if(!wanted(it.Key())){it.RemoveCurrent();continue;}
       const double score=priority(it.Key());
       if(score<lowest){lowest=score;best=it.Key();}
    }
    if(lowest<1.e15){
       BuildKey=best;Building=Pending.FindChecked(best).Get();Stage=0;
       Pending.Remove(best);
    }
    if(first&&!Building&&Live.Num()<21&&Queue.Num()){
       BuildKey=Queue.Pop(EAllowShrinking::No);
       Building=Cell22(BuildKey,SkipFoliage,SkipSurface,Compact,Woods.Contains(BuildKey));Stage=0;
    }
 }
 if(Building){
    auto& entry=Live.FindOrAdd(BuildKey);
    auto& tile=*Building;
    if(Stage==1&&tile.Sea.I.IsEmpty())Stage=2;
    if(Stage==2&&(Woods.Contains(BuildKey)||tile.Flora.I.IsEmpty()))Stage=3;
    const auto& part=Stage==0?tile.Soil:Stage==1?tile.Sea:Stage==2?tile.Flora:Stage<6?tile.Reef[Stage-3]:tile.Sites22[Stage-6];
    if(!part.I.IsEmpty()){
       auto* mat=Stage==0?Terrain:Stage==1?Swell:Stage==2?Grove:Stage<6?Grotto:Stage==6?Shore22:Stage==7?Cascade22:Stage==8?Relief:Swell;
       auto* reuse=Reserve.Num()?Reserve.Pop(EAllowShrinking::No).Get():nullptr;
       if(!reuse&&!Retire25.IsEmpty())reuse=Retire25.Pop(EAllowShrinking::No).Get();
       auto* obj=part.Build(Owner.Get(),Anchor,mat,0,reuse);
       if(reuse){
          if(!obj->IsMeshSectionVisible(0))obj->SetMeshSectionVisible(0,true);
          obj->SetVisibility(true);
       }
       Published25=true;++uploads25;
       entry.Parts.Add(obj);
       const int64 footprint=int64(part.P.Num())*256+int64(part.I.Num())*16+10240;
       entry.Bytes+=footprint;ActiveBytes+=footprint;HighWater=FMath::Max(ActiveBytes,HighWater);
       if(Stage>=6){
          entry.Sites22[Stage-6]=obj;
          if(Stage==7)obj->SetTranslucentSortPriority(12);
          if(SurveyMode)UE_LOG(LogTemp,Display,TEXT("XR_PATCH22 x=%d y=%d layer=%d tris=%d"),BuildKey.X,BuildKey.Y,Stage-6,part.I.Num()/3);
       }
       else if(Stage>=3)entry.Garden[Stage-3]=obj;
       else if(Stage==2)entry.Flora=obj;
       else if(Stage==1)entry.Sea=obj;
       else if(Stage==0)entry.Soil=obj;
       Triangles+=part.I.Num()/3;
    }
    ++Stage;
    if(Stage==1&&tile.Sea.I.IsEmpty())Stage++;
    if(Stage==2&&(Woods.Contains(BuildKey)||tile.Flora.I.IsEmpty()))Stage++;
    while(Stage>=3&&Stage<6&&tile.Reef[Stage-3].I.IsEmpty())Stage++;
    while(Stage>=6&&Stage<10&&tile.Sites22[Stage-6].I.IsEmpty())Stage++;
    if(Stage>=10){
       entry.WideFans23=tile.WideFans23;entry.WideFish23=tile.WideFish23;entry.WidePlants23=tile.WidePlants23;
       entry.Ready=true;
       if(tile.CachedBytes){Hits++;Reads+=tile.CachedBytes;}else Misses++;
       if(BuildKey.X<=50000){
          const auto previous=other(BuildKey);
          if(auto* prior=Live.Find(previous)){recycle(*prior);Live.Remove(previous);}
       }
       Crowns+=tile.Crowns;Building.Reset();
    }
 }else break;
 if(priming){if(!Building)break;continue;}
 if(FPlatformTime::Seconds()>budgetEnd||(!first&&Atlas&&uploads25>=(Grade22>=2?2:3)))break;
 }
#if !UE_BUILD_SHIPPING
 if(arrival>=0){
    const auto* page=Live.Find(front);
    UE_LOG(LogTemp,Display,TEXT("SPACE_LANDING stop=%d cell=%d,%d ready=%d gallery=%d reef=%d primed=%d uploads=%d ms=%.3f"),
       arrival,front.X,front.Y,int(page&&page->Ready),int(page&&page->Sites22[2].IsValid()),
       int(page&&(page->Garden[0].IsValid()||page->Garden[1].IsValid()||page->Garden[2].IsValid())),
       int(priming),uploads25,1000.*(FPlatformTime::Seconds()-startArrival));
 }
#endif
 // Async traffic is bounded independently of how many tiles are visible.
 while(Pending.Num()<(Compact||Tight?2:Atlas&&Grade22>0?3:5)&&Queue.Num()){
    auto key=Queue.Pop(EAllowShrinking::No);
    // Very dense forests can cost more than three times the gorge. Keep
    // every cell, but switch new outer foliage to the smaller cluster mesh
    // before the platform has to reclaim memory. No frame-time trigger.
    const bool limit=PLATFORM_ANDROID&&Atlas&&ActiveBytes>(574ll<<20)&&FMath::Abs(key.X)>50000;
    const bool a=SkipFoliage,b=SkipSurface,c=Compact||Tight||limit;
    const bool staticWood=Woods.Contains(key);
    Pending.Add(key,Async(EAsyncExecution::ThreadPool,[key,a,b,c,staticWood](){return Cell22(key,a,b,c,staticWood);}));
 }
}
#include "JadeDetail21.inl"
void FJadeScenery::HideOverlaps(const FVector& eye){
 if(!Near)return;
 // Hide a broad cell only once all nine matching detailed cells are
 // completely registered. Never suppress the only representation.
 // Evict persistently hidden proxies (otherwise each still pays a
 // visibility query). Only switch sections for the short dive/breach.
 const auto draw=[](UProceduralMeshComponent* mesh,bool on,bool resident=true){
    if(!mesh)return;
    if(mesh->IsVisible()!=resident)mesh->SetVisibility(resident);
    if(resident&&mesh->IsMeshSectionVisible(0)!=on)mesh->SetMeshSectionVisible(0,on);
 };
 const bool high=CoarseFlight&&!Submerged;
 for(auto& patch:Woods){
    const auto* cell=Live.Find(patch.Key);
    patch.Value.Show(cell&&cell->Ready&&!Submerged&&!SkipFoliage);
 }
 const auto dist=[](UProceduralMeshComponent* mesh,const FVector& p){
    if(!mesh)return 1.e14;
    const auto& b=mesh->Bounds;
    const auto d=((b.Origin-p*100.).GetAbs()-b.BoxExtent).ComponentMax(FVector::ZeroVector);
    return d.SizeSquared()*.0001;
 };
 for(auto& item:Live){
    auto& sec=item.Value;
    auto* soil=sec.Soil.Get();
    const bool skyline24=item.Key.X>150000;
    const bool wide=item.Key.X>50000;
    const bool middle=item.Key.X< -50000;
    const bool detail=!wide&&!middle;
    const int mx=item.Key.X+(middle?100000:skyline24?-200000:wide?-100000:0);
    const int my=item.Key.Y;
    const double w=skyline24?double(Jade::RidgeSize):wide?864.:288.;
    const double dx=eye.X-FMath::Clamp(eye.X,mx*w,(mx+1)*w);
    const double dy=eye.Y-FMath::Clamp(eye.Y,my*w,(my+1)*w);
    const double d2=dx*dx+dy*dy;
    bool covered=wide&&d2<FMath::Square(skyline24?6880.:3510.);
    if(covered){
       for(int yy=0;yy<3&&covered;++yy)for(int xx=0;xx<3;++xx){
          const FIntPoint k(3*mx+xx+(skyline24?100000:0),3*my+yy);
          auto ready=[&](FIntPoint cell){
             const auto* match=Live.Find(cell);
             return match&&match->Ready&&match->Soil.IsValid();
          };
          if(!ready(k)&&(skyline24||!ready(FIntPoint(k.X-100000,k.Y)))){covered=false;break;}
       }
    }
    bool bottom=false;
    if(soil&&!SkipSurface){
       const auto& b=soil->Bounds;
       bottom=(b.Origin.Z+b.BoxExtent.Z)<-340.&&d2>1490.*1490.;
    }
    // Full ocean, local basins and the reef use different ranges. Work
    // behind dense underwater extinction is removed in both maps.
    const double soilRange=dist(soil,eye);
    // In the lake, opaque bathymetry at depth is fully extinguished.
    // Preserve the immediate lake floor and all nearby shore geometry.
    if(Atlas&&soil&&!SkipSurface&&d2>769.*769.){
       const auto& b=soil->Bounds;
       const double zmax=(b.Origin.Z+b.BoxExtent.Z)*.01;
       if(zmax<-.64)bottom=true;
       else if(zmax<535.&&FMath::Abs(eye.Z-540.)<318.&&
           JadeField::Water(b.Origin.X*.01,b.Origin.Y*.01)>539.)bottom=true;
    }
    const double optical=eye.Z>225.?764.:eye.Z< -94.?249.:338.;
    const bool ground=!covered&&(!bottom||(!skyline24&&soilRange<optical*optical));
    draw(soil,Submerged?(!skyline24&&soilRange<optical*optical):!bottom,ground);
    const double floraRange=Atlas?(high?9460.:wide?10370.:3750.):(high?2870.:1.e8);
    const bool foliage=!covered&&!bottom&&dist(sec.Flora.Get(),eye)<floraRange*floraRange;
    const auto* local=detail&&Atlas?Life21.Find(FIntPoint(item.Key.X+100000,item.Key.Y)):nullptr;
    draw(sec.Flora.Get(),!Submerged&&!(local&&local->Visible),foliage);
    // Beyond the local bank, the continuous lake and stream meshes
    // take over. Avoid a second translucent draw after the fade.
    draw(sec.Sea.Get(),!Submerged||soilRange<355.*355.,!covered&&(!Atlas||d2<1100.*1100.));
    if(detail){
       for(int layer22=0;layer22<4;layer22++)if(auto* part=sec.Sites22[layer22].Get()){
          const double far22=layer22==0?481.-Grade22*37.:layer22==1?1070.:1730.;
          const bool enabled=layer22==0?!SkipFoliage:layer22==2||!SkipSurface;
          draw(part,enabled&&dist(part,eye)<far22*far22&&(!Submerged||layer22!=1));
       }
       for(auto& garden:sec.Garden)if(auto* part=garden.Get()){
          // Use a conservative nearest point, never the page centre. Retain
          // broad limestone forms after the finer anemones have attenuated.
          const double brine25=(eye.Z< -99.?197.:263.)-Grade22*26.;
          const double threshold=Atlas?(Submerged?(eye.Z<1.?brine25:426.-Grade22*48.):289.-Grade22*49.):(Submerged?986.:574.);
          const auto& box=part->Bounds;
          const double relief=FMath::Abs(eye.Z-box.Origin.Z*.01)-box.BoxExtent.Z*.01;
          const double heightGate=Submerged?321.:(box.Origin.Z>22500.?137.:201.);
          draw(part,relief<heightGate&&dist(part,eye)<threshold*threshold);
       }
    }
 }
}
void FJadeScenery::Render(const FVector& eye,double yaw,double seconds,double dt,bool under){
 using namespace JadeField;
 const double z=eye.Z;
 const double haze=Ease(1150.,9800.,z);
 if(Applied22!=Grade22){
    Applied22=Grade22;FreshTree21=true;
    for(auto* mat:{Terrain,Mist,Swell,OuterWater})
       mat->SetVectorParameterValue(TEXT("Budget22"),FLinearColor(.5f*Grade22,0.f,0.f,1.f));
    UE_LOG(LogTemp,Display,TEXT("XR_BUDGET22 t=%.2f grade=%d h=%.2f"),seconds,Grade22,z);
 }
 // The ground, water and middle terrain stay underneath until the
 // analytic horizon is fully opaque. The exposure and sky use the same dip.
 BlendToSpace=Remote?1.:Ease(9000.,25200.,z);
 Orbit=Ease(8650.,92000.,z);
 Stream(eye,yaw);
 WasUnder=under;
 WaterTint=FMath::Lerp(WaterTint,under?1.:0.,1.-FMath::Exp(-dt*12.));
 // Keep both sides resident for a smooth breach. Only omit objects whose
 // entire receiver is outside the underwater optical range.
 const double localWater=WaterTint>.008?JadeField::Water(eye.X,eye.Y):0.;
 Submerged=under&&WaterTint>.971&&localWater-z>1.74;
 UpdateLandscape(eye,under);
 const FLinearColor tone(float(WaterTint),float(Orbit),float(haze),1.f);
 Terrain->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 if(Atlas){
    // Leave the horizon in place until the surrounding survey has arrived.
    // Restore it before the deck is retired when climbing.
    const double limit=Near?1.-Ease(Compact||Tight?2110.:2860.,Tight?3180.:4370.,z-FMath::Max(double(JadeField::Bed(eye.X,eye.Y)),JadeField::Water(eye.X,eye.Y))):0.;
    const double coverage=limit*Ease(18.,68.,double(Live.Num()));
    Terrain->SetVectorParameterValue(TEXT("NearSurface"),FLinearColor(float(coverage),0,0,0));
 }
 Relief->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 OuterWater->SetVectorParameterValue(TEXT("Surface"),FLinearColor(tone.R,tone.G,tone.B,1.f));
 Sky->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 Grove->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 Grotto->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 if(z<1170.){
    const FVector observer=eye-LocalOffset;
    Grotto->SetVectorParameterValue(TEXT("Observer"),FLinearColor(float(observer.X),float(observer.Y),float(observer.Z),1.f));
 }
 Shore22->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 Cascade22->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 if(Atlas){StreamLife21(eye);Wildlife27(eye,seconds,tone);}
 // Frustum culling and pose tracking still run every frame. The tile
 // residency test only depends on six metres of travel, not eye rotation.
 if(!Atlas||FreshTree21||LastWet21!=Submerged||LastHigh21!=CoarseFlight||
    LastUpload21!=Triangles||(eye-LastCullEye21).SizeSquared()>36.){
    HideOverlaps(eye);
    LastWet21=Submerged;LastHigh21=CoarseFlight;LastCullEye21=eye;
    LastUpload21=Triangles;FreshTree21=false;
 }
 Mist->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 Earth->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 // One cloud integrator stays in front of both terrain and the analytic
 // planet. The deck persists through the transport and floating-origin cuts.
 const bool showMist=WaterTint>.008||(!under&&z>960.&&z<26200.&&!Remote);
#if !UE_BUILD_SHIPPING
 // The shell and the far cloud bank must remain visible in BOTH images.
 if(SkipWeatherQA||FreezeWeatherQA)
    Mist->SetVectorParameterValue(TEXT("Budget22"),FLinearColor(.5f*Grade22,SkipWeatherQA?1.f:0.f,FreezeWeatherQA?1.f:0.f,1.f));
#endif
 if(Sheets->IsVisible()!=showMist)Sheets->SetVisibility(showMist);
 if(showMist){
    Sheets->SetWorldLocation((eye-LocalOffset)*100.);
    // Increase ray baseline with altitude so rebasing to 98 km cannot
    // quantise the phase of the distant weather per eye.
    // The Space shell is already brought to the foreground when wet.
    // Keep a slightly larger shell in the palace so that nearby columns
    // still intersect the short-range shafts.
    const double scale=WaterTint>.008?FMath::Lerp(.39,1.,Ease(.0,.58,double(BasinWeight32))):1.+9.*Ease(11120.,14900.,z)+32.*(1.-Ease(1400.,3060.,z));
    Sheets->SetWorldScale3D(FVector(scale));
 }
 if(showMist){
    const float low=Cape::RideCloudBase;
    const float span=Cape::RideCloudTop-Cape::RideCloudBase;
    Mist->SetVectorParameterValue(TEXT("Deck"),FLinearColor(low,span,float(localWater),1.f));
 }
 Crest->SetVectorParameterValue(TEXT("Atmosphere"),tone);
 Inland21->SetVectorParameterValue(TEXT("Surface"),FLinearColor(tone.R,tone.G,tone.B,1.f));
 Swell->SetVectorParameterValue(TEXT("Surface"),FLinearColor(tone.R,tone.G,tone.B,1.f));
 const FVector visual=eye-LocalOffset;
 Heavens->SetWorldLocation(visual*100.);
 const FVector sunlight=LocalSpace.RotateVector(Jade::SunVector());
 const FLinearColor sun(float(sunlight.X),float(sunlight.Y),float(sunlight.Z),1.f);
 for(auto* mat:{Sky,Swell,Inland21,OuterWater,Mist,Crest,StarInk})mat->SetVectorParameterValue(TEXT("Sun"),sun);
 Earth->SetVectorParameterValue(TEXT("Sun"),sun);
 // The same inclined eccentric lunar orbit and planetary centre as
 // AExplorer::UpdateMoon. All positions remain in kilometres or metres.
 const double radius=Cape::WorldRadius;
 const double altitude=FMath::Max(z,0.);
 const double ratio=radius/(radius+altitude);
 const double dip=FMath::Sqrt(FMath::Max(0.,1.-ratio*ratio));
 double skySeconds27=seconds;
#if WITH_EDITOR
 if(SurveyMode){
    FParse::Value(FCommandLine::Get(),TEXT("XRDayTime27="),skySeconds27);
    double scale27=0.;
    if(FParse::Value(FCommandLine::Get(),TEXT("XRClockScale27="),scale27))skySeconds27+=seconds*scale27;
 }
#endif
 const double mean=FMath::Fmod((skySeconds27-64.)*(2.*UE_DOUBLE_PI/720.),2.*UE_DOUBLE_PI);
 constexpr double ecc=.064;
 double anomaly=mean;
 for(int i=0;i<4;i++)anomaly-=(anomaly-ecc*FMath::Sin(anomaly)-mean)/(1.-ecc*FMath::Cos(anomaly));
 const FVector moonPosition=(FRotator(0.,9.,0.).Vector()*(FMath::Cos(anomaly)-ecc)+
    FRotator(-59.,-81.,0.).Vector()*(FMath::Sqrt(1.-ecc*ecc)*FMath::Sin(anomaly)))*(radius*12.45);
 const FVector radial=WorldRadial.IsNearlyZero()?LocalSpace.UnrotateVector(FVector::UpVector)*(radius+altitude):WorldRadial;
 const FVector lunar=LocalSpace.RotateVector(moonPosition-radial);
 const auto moon=lunar.GetSafeNormal();
 const double phaseMoon=.5-.5*(moon|sunlight);
 const double moonSize=FMath::Asin(FMath::Min(.999,.39*radius/lunar.Size()));
 MoonEnergy=FMath::Pow(phaseMoon,1.65)*FMath::Square(12.45*radius/lunar.Size());
 // Both eyes share slow adaptation to deep space. The solar halo and
 // occlusion remain local per ray. Glancing at the limb never blanks the sky.
 const double nadirAngle=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(-Look.Z,-1.,1.)));
 const double normalView=FMath::Clamp((20.-nadirAngle)/17.,0.,1.);
 const double night=1.-Ease(-.123,.051,sunlight.Z+dip);
 const double openSky=Ease(.035,.79,Look.Z+dip);
 const double targetDark=FMath::Max(openSky,night)*Ease(16200.,35800.,altitude);
 const double relax=1.-FMath::Exp(-FMath::Clamp(dt,0.,.125)*(targetDark>DarkAdapt22?.233:1.08));
 DarkAdapt22+=relax*(targetDark-DarkAdapt22);
 const double far=Ease(43500.,234000.,altitude);
 const double high=Ease(17700.,48800.,altitude);
 const double stellar=high*FMath::Lerp(.047+.076*DarkAdapt22,.44+.56*DarkAdapt22,far);
 const double skyFactor=FMath::Lerp(stellar,Ease(13400.,39200.,altitude),night);
 const double galaxy=FMath::Lerp(.012+.062*DarkAdapt22,1.,FMath::Max(night,far));
 const FLinearColor meter(float(skyFactor*(1.-.86*normalView*(1.-night))),float(galaxy),float(dip),1.f);
 if(SurveyMode&&seconds>ExposureReport22+1.){
    ExposureReport22=seconds;
    UE_LOG(LogTemp,Display,TEXT("XR_OPTICS22 t=%.3f km=%.4f look=%.3f sun=%.3f night=%.3f adapt=%.3f bright=%.4f galaxy=%.4f"),seconds,altitude*.001,Look.Z,sunlight.Z,night,DarkAdapt22,meter.R,meter.R*meter.G);
 }
 const FLinearColor metric(float(altitude*.001),float(moonSize),float(MoonEnergy),1.f);
 const auto tint=[](const FVector& a){return FLinearColor(float(a.X),float(a.Y),float(a.Z),1.f);};
 // Use synchronous mean rotation. Eccentricity and changing observer
 // position yield optical libration without gluing the relief to the eyes.
 const FVector apo27=FRotator(0.,9.,0.).Vector(),quad27=FRotator(-59.,-81.,0.).Vector();
 const FVector north27=(apo27^quad27).GetSafeNormal();
 const FVector face27=-apo27*FMath::Cos(mean)-quad27*FMath::Sin(mean);
 Sky->SetVectorParameterValue(TEXT("LunaEast"),tint(LocalSpace.RotateVector(north27^face27)));
 Sky->SetVectorParameterValue(TEXT("LunaUp"),tint(LocalSpace.RotateVector(north27)));
 if(BlendToSpace>.000001){
    Earth->SetVectorParameterValue(TEXT("AirTime"),FLinearColor(float(skySeconds27),
       float(FMath::Sin(skySeconds27*.017)),float(FMath::Cos(skySeconds27*.023)),1.f));
 }
#if WITH_EDITOR
 LunaDir27=moon;
 if(SurveyMode&&seconds<.03)UE_LOG(LogTemp,Display,TEXT("XR_LUNAR27 seconds=%.3f lit=%.3f angle=%.6f dir=%s"),
       skySeconds27,phaseMoon,moonSize,*moon.ToString());
#endif
 const auto pole=tint(LocalSpace.RotateVector(FVector(.284,-.472,.834)));
 for(auto* m:{Sky,Earth,Mist}){
    m->SetVectorParameterValue(TEXT("HomeX"),tint(LocalSpace.GetAxisX()));
    m->SetVectorParameterValue(TEXT("HomeY"),tint(LocalSpace.GetAxisY()));
    m->SetVectorParameterValue(TEXT("HomeZ"),tint(LocalSpace.GetAxisZ()));
    m->SetVectorParameterValue(TEXT("FrameKm"),metric);
    m->SetVectorParameterValue(TEXT("Moon"),tint(moon));
    m->SetVectorParameterValue(TEXT("Exposure"),meter);
    m->SetVectorParameterValue(TEXT("Pole"),pole);
 }
 StarInk->SetVectorParameterValue(TEXT("Exposure"),meter);
 StarInk->SetVectorParameterValue(TEXT("Moon"),tint(moon));
 StarInk->SetVectorParameterValue(TEXT("FrameKm"),metric);
 bool above=meter.R>.00001;
 if(Stars->IsVisible()!=above)Stars->SetVisibility(above);
 if(above)Stars->SetWorldLocationAndRotation(visual*100.,LocalSpace);
 const bool visible=BlendToSpace>.000001;
 if(Globe->IsVisible()!=visible)Globe->SetVisibility(visible);
 if(visible){
    Globe->SetWorldLocation(visual*100.);
    // View rays, rather than the angular size of a second physical sphere,
    // carry the transition. LocalSpace is the transported tangent frame.
    const FLinearColor transition(float(BlendToSpace),float(dip),PassageRoute?1.f:0.f,1.f);
    Earth->SetVectorParameterValue(TEXT("Bridge"),transition);
    Mist->SetVectorParameterValue(TEXT("Bridge"),transition);
 }else{
    Mist->SetVectorParameterValue(TEXT("Bridge"),FLinearColor(0.f,float(dip),PassageRoute?1.f:0.f,1.f));
 }
 bool outerReceiver=BlendToSpace<.99999&&!Submerged;
#if WITH_EDITOR
 if(SurveyMode&&FParse::Param(FCommandLine::Get(),TEXT("QAHideShell")))outerReceiver=false;
#endif
 if(Layer->IsMeshSectionVisible(0)!=outerReceiver)Layer->SetMeshSectionVisible(0,outerReceiver);
 if(SurveyMode&&seconds-NormalTime>4.){
    NormalTime=seconds;
    UE_LOG(LogTemp,Display,TEXT("XR_RESIDENT estimateMiB=%.1f highMiB=%.1f lowMemory=%d"),double(ActiveBytes)/1048576.,double(HighWater)/1048576.,int(Tight));
    UE_LOG(LogTemp,Display,TEXT("XR_DISTANCE hits=%d generated=%d MiB=%.1f mid_m=%d far_m=%d altitude=%.1f sphere=%.5f"),Hits,Misses,double(Reads)/1048576.,(CoarseFlight?0:Compact||Tight?2:Jade::MiddleRange)*288,(Atlas?(Compact||Tight?9:Jade::DrawRange):Compact?6:Jade::DrawRange)*864,z,BlendToSpace);
    UE_LOG(LogTemp,Display,TEXT("XR_STREAM cells=%d workers=%d queue=%d treesBuilt=%d trisBuilt=%d orbit=%.3f arc_deg=%.6f"),
     Live.Num(),Pending.Num(),Queue.Num(),Crowns,Triangles,Orbit,FMath::RadiansToDegrees(ArcTravel));
 }
}
void FJadeScenery::Effects(const Eastern::FCloudDragon& d,double time){
 using namespace Jade;
 const bool thunder=d.Storm.Held||d.Storm.Driving();
 const bool arc=d.Arc.Fired&&d.Arc.Age<1.91;
 const bool echo=d.EchoPower>.01&&d.EchoTime<2.66;
 if(!thunder&&!arc&&!echo){
    if(Sparks&&Sparks->IsVisible())Sparks->SetVisibility(false);
    return;
 }
 if(time>=LastFx&&time-LastFx<.035)return;
 LastFx=time;
 FBrush ribbon;
 auto stroke=[&](FVector a,FVector b,double w,FLinearColor col){
    FVector up=SafeUnit((a-d.Head)^(b-a),FVector::UpVector);
    a-=LocalOffset;b-=LocalOffset;
    ribbon.Face(a-up*w,a+up*w,b+up*w*.81,b-up*w*.81,col);
 };
 if(thunder){
    const double strength=d.Storm.Held?FMath::Clamp(d.Storm.Age/.71,.05,1.):.76;
    for(int side:{-1,1}){
       FVector last=d.Head;
       for(int k=0;k<52;k++){
          const auto& bone=d.Joints[k*9];
          const double t=side*UE_DOUBLE_PI*.5+k*.34+time*9.1+.31*FMath::Sin(time*38.+k*2.5);
          const double r=1.36+.26*FMath::Cos(t*3.);
          FVector p=d.Head+bone.P+r*(bone.U*FMath::Sin(t)+bone.R*FMath::Cos(t));
          if(k)stroke(last,p,.041*strength,Paint(k%3?0xc1eeff:0x499fff));
          last=p;
       }
    }
 }
 if(arc){
    double u=FMath::Clamp(d.Arc.Age/1.91,0.,1.);
    const auto f=SafeUnit(d.Arc.Launch,FVector::ForwardVector);
    const auto g=SafeUnit(d.Arc.Normal^f,FVector::RightVector);
    const auto c=d.Arc.Start+f*(u*372.);
    FVector prior=c;
    for(int k=-36;k<=36;k++){
       double a=k*.033;
       FVector p=c+(FMath::Cos(a)*f+FMath::Sin(a)*g)*(9.+u*58.);
       if(k>-36)stroke(prior,p,.58*(1.-u)*FMath::Cos(a),Paint(0xa5eee3));
       prior=p;
    }
 }
 if(echo){
    for(int k=0;k<88;k++){
       const double a=k*2.*UE_DOUBLE_PI/88.,b=(k+1)*2.*UE_DOUBLE_PI/88.;
       auto point=[&](double q){return d.EchoSource+FVector(FMath::Cos(q),FMath::Sin(q),.05)*(5.+38.*d.EchoTime);};
       stroke(point(a),point(b),.036+.071*d.EchoPower,Paint(0x61dccf));
    }
 }
 if(ribbon.I.Num()){
    Sparks=ribbon.Build(Owner.Get(),Anchor,Ink,0,Sparks);
    Sparks->SetVisibility(true);
 }
}
void FJadeScenery::End(){
 ReleaseMoon33();
 ReleaseCourt32();
 for(auto& p:IceBuffers){if(p.IsValid())p->DestroyComponent();p.Reset();}
 IceSector=VisibleIce=VisibleMirror=INDEX_NONE;
 for(auto p:Pod27)if(p.IsValid())p->DestroyComponent();
 Live27=0;Pod27.Reset();
 for(auto& cell:Woods)for(auto part:cell.Value.Patches)if(part.IsValid())part->DestroyComponent();
 Woods.Reset();
 for(auto& life:Growing21)life.Value.Wait();
 Growing21.Reset();
 for(auto& patch:Life21)if(patch.Value.Mesh.IsValid())patch.Value.Mesh->DestroyComponent();
 Life21.Reset();
 for(auto& work:Pending)work.Value.Wait();
 Pending.Empty();Queue.Reset();Live.Reset();Building.Reset();
 for(auto p:Retire25)if(p.IsValid())p->DestroyComponent();
 Retire25.Reset();
 for(auto p:Reserve)if(p.IsValid())p->DestroyComponent();
 Reserve.Reset();CurrentCell={-1000,-1000};
}
