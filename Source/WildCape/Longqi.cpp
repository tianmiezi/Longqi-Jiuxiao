// Original Longqi chart. Registration stays in metre space until the component boundary.
#include "Cape.h"
#include "FlightPaths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "CapeField.h"
#include "ReefEcology.h"
#include "IsleRootBed.inl"
#include "CrownTraits.h"
#include "EastNames.h"
#include "AlpineFlora.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/RectLightComponent.h"
#include "Sound/SoundWave.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
using namespace Cape;
namespace {
UStaticMesh* IslandShape(const FString& key){
 return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/World/%s.%s"),*key,*key));
}
struct FPoolMesh{
 TArray<FVector> Vert,N;
 TArray<FVector2D> UV;
 TArray<FProcMeshTangent> Tan;
 TArray<FColor> Ink;
 TArray<int32> Faces;
 int Add(FVector p,FVector n,FColor color,double u,double v){
   int k=Vert.Add(p*100.);N.Add(n);Ink.Add(color);UV.Emplace(u,v);
   Tan.Emplace((FVector::ForwardVector-n*n.X).GetSafeNormal(),false);return k;
 }
 void Quad(int a,int b,int c,int d){ Faces.Append({a,c,d,a,d,b}); }
};
// PC VR only. Draw fewer sub-pixel water ribbons from the opposite ridge.
// Do not alter the high-detail section, flow data, collision or height tests.
static bool BuildDistantSurface(UProceduralMeshComponent* component,const FPoolMesh& src,const TCHAR* path){
 const int count=src.Vert.Num(),ntri=src.Faces.Num()/3;
 if(count<4800||ntri<8200||src.Faces.Num()%3!=0||src.N.Num()!=count||src.UV.Num()!=count||src.Tan.Num()!=count||src.Ink.Num()!=count)return false;
 auto has=[path](const TCHAR* q){return FCString::Strstr(path,q)!=nullptr;};
 const bool wet=has(TEXT("M_Swiftwater"));
 const bool course=has(TEXT("M_RiverRide"))||has(TEXT("M_Naiad"))||has(TEXT("M_IceRun"));
 const bool lake=has(TEXT("M_LakeRide"));
 const bool veil=has(TEXT("M_JadeFall"))||has(TEXT("M_VeilGlass"))||has(TEXT("M_WindLace"))||has(TEXT("M_GorgeSpindrift"))
       ||has(TEXT("M_Plunge"))||has(TEXT("M_Cataract"))||has(TEXT("M_WetRavine"))||has(TEXT("M_ReturnFlow"));
 if(!wet&&!course&&!lake&&!veil)return false;
 // Use the same water level and the same local basis as the full surface.
 // Vertical cells stay much smaller on a stream so each terrace keeps its bank.
 const double step=wet?1420.:course?1510.:lake?5970.:628.;
 const double height=(course||lake||wet)?263.:598.;
 TMap<FIntVector,int32> placed;
 TArray<int32> which;
 which.SetNumUninitialized(count);
 FPoolMesh proxy;
 for(int i=0;i<count;i++){
    const FVector& pos=src.Vert[i];
    FIntVector slot(FMath::RoundToInt(pos.X/step),FMath::RoundToInt(pos.Y/step),FMath::RoundToInt(pos.Z/height));
    if(auto* k=placed.Find(slot)){which[i]=*k;continue;}
    const int32 id=proxy.Vert.Add(pos);
    placed.Add(slot,id);which[i]=id;
    proxy.N.Add(src.N[i]);proxy.UV.Add(src.UV[i]);proxy.Ink.Add(src.Ink[i]);proxy.Tan.Add(src.Tan[i]);
 }
 for(int i=0;i<src.Faces.Num();i+=3){
    const int32 a=which[src.Faces[i]],b=which[src.Faces[i+1]],c=which[src.Faces[i+2]];
    if(a!=b&&b!=c&&a!=c)proxy.Faces.Append({a,b,c});
 }
 if(proxy.Faces.Num()<18||proxy.Faces.Num()>src.Faces.Num()*.72)return false;
 component->SetMaterial(1,component->GetMaterial(0));
 component->CreateMeshSection(1,proxy.Vert,proxy.Faces,proxy.N,proxy.UV,proxy.Ink,proxy.Tan,false);
 component->SetMeshSectionVisible(1,false);
 return true;
}
#include "LongqiFalls.inl"
#include "IceGallery.inl"
#include "IsleRainfall.inl"
#include "IsleBranchFalls.inl"
#include "IsleOutlets.inl"
#include "IsleFreestone.inl"
#include "ForestWood.inl"
#include "IsleBrine.inl"
#include "Rimflow.inl"
#include "IsleFlues.inl"
constexpr int Groups=CanopyCount+AlpineTrees+EastCount+1;
const FVector2D Ancient[6]={{-2225,-1450},{25,-1925},{8650,1225},{15350,2325},{2875,-200},{12050,-4075}};
}
void AExplorer::SetPilotClearance(){
 // A wide, soft patch of sky over the mane. Channel 2 belongs to the
 // dragon alone, so the foliage and forest floor never light up as it passes.
 if(ForestSky){
    const auto* d=Spirit.Get();
    const double lit=Riding&&d&&d->Head.Z<2820.&&d->Mode==Eastern::ETravel::Air?
         d->ForestBlend*Ramp(0.,.75,d->ForestBlend):0.;
    const bool show=lit>.016;
    if(ForestSky->IsVisible()!=show)ForestSky->SetVisibility(show);
    if(show){
       const FVector right=FRotator(0.,d->Yaw+90.,0.).Vector();
       const FVector target=d->Head+d->Joints[18].P;
       const FVector offset=FVector::UpVector*6.4-right*3.8+FRotator(0.,d->Yaw,0.).Vector()*2.6;
       ForestSky->SetWorldLocationAndRotation((target+offset)*100.,(-offset).Rotation());
       ForestSky->SetIntensity(float(134000.*lit*lit));
    }
 }
 if(FlightLeaves.IsEmpty())return;
 const bool on=Riding&&Spirit&&Spirit->Head.Z<3160.&&Spirit->Joints.Num()>142;
 FVector h(0.,0.,-90000.),n=h;
 if(on){
    h=Spirit->Head+Spirit->Joints[0].P;
    n=Spirit->Head+Spirit->Joints[142].P;
    if(Spirit->PilotEyes&&Lens){
       // In the skull view both joints sit behind the lens. Protect a
       // short stretch ahead of the eyes, including on a free look.
       const FVector eye=Lens->GetComponentLocation()*.01,dir=Lens->GetForwardVector();
       h=eye+dir*6.4;
       n=eye+dir*2.6;
    }
 }
 static const FName head(TEXT("PilotHead")),neck(TEXT("PilotNeck"));
 for(auto& leaf:FlightLeaves)if(leaf){
    leaf->SetVectorParameterValue(head,FLinearColor(h.X,h.Y,h.Z));
    leaf->SetVectorParameterValue(neck,FLinearColor(n.X,n.Y,n.Z));
 }
}
void AExplorer::LongqiWorld(){
 ReachAudit=FParse::Param(FCommandLine::Get(),TEXT("ReachAudit"));
 NearOnly=FParse::Param(FCommandLine::Get(),TEXT("NearOnly"));
 if(!LongqiPaths::Init()){
    UE_LOG(LogTemp,Error,TEXT("Flight corridors missing or incomplete"));
    return;
 }
 if(!LongqiPaths::Baseline&&Spirit){
    ForestSky=NewObject<URectLightComponent>(this);
    ForestSky->SetupAttachment(RootComponent);ForestSky->SetMobility(EComponentMobility::Movable);
    ForestSky->SetSourceWidth(635.f);ForestSky->SetSourceHeight(420.f);
    ForestSky->SetAttenuationRadius(1760.f);ForestSky->SetIntensityUnits(ELightUnits::Candelas);
    ForestSky->SetLightColor(FLinearColor(.96f,.973f,1.f));
    ForestSky->SetCastShadows(false);ForestSky->SetLightingChannels(false,false,true);
    ForestSky->SetVolumetricScatteringIntensity(0.f);ForestSky->SetIndirectLightingIntensity(0.f);
    ForestSky->SetVisibility(false);ForestSky->RegisterComponent();
    Loong->SetLightingChannels(true,false,true);
 }
 if(!LongqiPaths::Baseline&&!FParse::Param(FCommandLine::Get(),TEXT("KeepLeaves"))){
    for(const TCHAR* name:{TEXT("Sprays"),TEXT("Timberline"),TEXT("Eastern")}){
       auto* mat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/World/M_Path%s.M_Path%s"),name,name));
       if(!mat)UE_LOG(LogTemp,Error,TEXT("Flight canopy %s missing"),name);
       FlightLeaves.Add(mat?UMaterialInstanceDynamic::Create(mat,this):nullptr);
    }
 }
 const auto* stone=TEXT("/Game/World/M_ParkStone.M_ParkStone");
 UMaterialInterface* surface=LoadObject<UMaterialInterface>(nullptr,stone);
 int count=0;
 for(int b=0;b<LQ::Rows;b++)for(int a=0;a<LQ::Cols;a++){
   auto* mesh=IslandShape(LQ::TileName(a,b));if(!mesh)continue;
   auto* part=NewObject<UStaticMeshComponent>(this);
   part->SetupAttachment(RootComponent);part->SetStaticMesh(mesh);
   part->SetMaterial(0,surface);
   part->SetRelativeLocation(M(a*4000-32000,b*4000-24000,0));
   part->SetCollisionEnabled(ECollisionEnabled::NoCollision);part->SetCanEverAffectNavigation(false);
   part->RegisterComponent();Terrain.Add(part);++count;
 }
 auto* softBank=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Travertine.M_Travertine"));
 for(int y=0;y<4;y++)for(int x=0;x<4;x++){
    auto* mesh=IslandShape(LQ::Rimstone::Key(x,y));if(!mesh)continue;
    auto* part=NewObject<UStaticMeshComponent>(this);
    part->SetupAttachment(RootComponent);part->SetStaticMesh(mesh);
    part->SetMaterial(0,softBank);
    part->SetRelativeLocation(M(LQ::Rimstone::West+500*x,LQ::Rimstone::North+500*y,0));
    part->SetCollisionEnabled(ECollisionEnabled::NoCollision);part->SetCanEverAffectNavigation(false);
    part->RegisterComponent();Terrain.Add(part);
 }
 auto* cliff=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_WetRavine.M_WetRavine"));
 for(int i=0;i<=26;i++){
    auto* shape=IslandShape(FString::Printf(TEXT("Longqi_Rib_%02d"),i));
    if(!shape)continue;
    auto* rib=NewObject<UStaticMeshComponent>(this);
    rib->SetupAttachment(RootComponent);rib->SetStaticMesh(shape);
    rib->SetMaterial(0,cliff);rib->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    rib->SetCanEverAffectNavigation(false);rib->RegisterComponent();Terrain.Add(rib);
 }
 LongqiWater();
 for(int i=0;i<Groups;i++){
    FString name=i==Groups-1?FString(TEXT("Plant_East_Bamboo")):i<CanopyCount?FString::Printf(TEXT("Timber_%02d"),i):i<CanopyCount+AlpineTrees?FloraName(i-CanopyCount):EastName(i-CanopyCount-AlpineTrees);
    IslandTrees.Add(IslandShape(name));
 }
 for(int i=0;i<6;i++){
    const auto p=Ancient[i];
    auto* mesh=IslandTrees[CanopyCount+AlpineTrees+i].Get();
    if(!mesh)continue;
    float z=Height(p.X,p.Y)-(i==0?4.2f:i==1?2.f:1.6f);
    auto* wood=NewObject<UStaticMeshComponent>(this);
    wood->SetupAttachment(RootComponent);wood->SetStaticMesh(mesh);
    if(FlightLeaves.Num()>=3)wood->SetMaterial(0,FlightLeaves[2]);
    wood->SetRelativeLocation(M(p.X,p.Y,z));
    wood->SetCollisionEnabled(ECollisionEnabled::NoCollision);wood->SetCanEverAffectNavigation(false);
    wood->SetCullDistance(960000.f);wood->SetWorldPositionOffsetDisableDistance(17600);
    wood->RegisterComponent();
    // Reproject the original, non-circular clearance envelope onto the new site.
    if(Spirit){
       struct FCanopy{int X,Y,Id;float Z;};
       static constexpr FCanopy heights[]={
#include "CrownClearance.inl"
       };
       for(auto cell:heights)if(cell.Id==i){
          const auto src=SacredSites[i];
          const int gx=FMath::RoundToInt(cell.X+(p.X-src.X)/8.);
          const int gy=FMath::RoundToInt(cell.Y+(p.Y-src.Y)/8.);
          float& top=Spirit->Grove.FindOrAdd({gx,gy});
          top=FMath::Max(top,z+cell.Z);
       }
    }
 }
 #include "RelictForest.inl"
 #include "WideBasin.inl"
 #include "IsleWetMargins.inl"
 #include "IsleEscarpments.inl"
 #include "IsleCanopies.inl"
 UE_LOG(LogTemp,Display,TEXT("LONGQI_SITE tiles=%d trees=%d lake=%.2f summit=%.2f platform=%.2f"),count,IslandTrees.Num(),LQ::Water(0,0),Height(-6775,-7200),Height(-4950,-1725));
}
void AExplorer::LongqiWater(){
 Freestone::FReach bores;
 const bool refined=bores.Read();
 FPoolMesh stream,mist,lake;
 FPoolMesh rain,fray,rainCloud,weather,rapid,sluiceLace,rapidMist;
 // The ten-metre-wide upper branches and a nearly vertical waterfall need
 // shared vertices and continuous normals. Padded banks end inside rock.
 TMap<int,int> riverKeys,lakeKeys;
 auto point=[&](int k,bool flat){
    auto& ids=flat?lakeKeys:riverKeys;
    if(const int* prev=ids.Find(k))return *prev;
    float x=(k%LQ::W-1280)*25,y=(k/LQ::W-960)*25,z=LQ::Pools[k]*.125-4096.;
    float bed=Height(x,y),flood=Ramp(30,0,FMath::Abs(y-1180)*.2f);
    auto local=[&](int offset){float h=LQ::Pools[k+offset]*.125-4096.;return h<0.f?z:h;};
    FVector n=FVector(local(-1)-local(1),local(-LQ::W)-local(LQ::W),50.).GetSafeNormal();
    float lip=Ramp(6500,6530,x)*Ramp(6700,6660,x)*flood;
    float basin=Ramp(6500,6590,x)*Ramp(6820,6670,x)*Ramp(126,32,FMath::Abs(y-1182));
    if(!flat&&y<-3600&&y>-8240&&x<-1700&&z>780.)basin=Ramp(.03,.57,float(n.Y));
    if(!flat&&x>9500.&&y<-60.)basin=Ramp(.036,.208,FMath::Sqrt(n.X*n.X+n.Y*n.Y));
    int i=(flat?lake:stream).Add(FVector(x,y,z+.16),n,FColor(255*lip,255*S((z-bed)/42.f),210*basin,255),x*.01,y*.01);
    ids.Add(k,i);return i;
 };
 for(int v=2;v<LQ::H-2;v++)for(int u=2;u<LQ::W-2;u++){
    int k=u+v*LQ::W;
    if(!LQ::Pools[k]||!LQ::Pools[k+1]||!LQ::Pools[k+LQ::W]||!LQ::Pools[k+LQ::W+1])continue;
    // Zero-elevation atlas cells are the estuary. Drawing the river over
    // the sea here used to leave a square of mismatched refraction.
    if(LQ::Pools[k]<=32768&&LQ::Pools[k+1]<=32768&&LQ::Pools[k+LQ::W]<=32768&&LQ::Pools[k+LQ::W+1]<=32768)continue;
    bool touches=false;
    for(int j:{k,k+1,k+LQ::W,k+LQ::W+1})if(int(LQ::Pools[j])+8>int(LQ::Rock[j]))touches=true;
    // Vertical reach is covered by the free-falling ribbons. Do not leave
    // the original 25 m water surface drawn like green paint on the cliff.
    if(u>=1524&&u<1560&&v>=998&&v<1016)continue;
    if(refined&&u>=1655&&u<1914&&v>=775&&v<989)continue;
    if(!LQ::SnowRuns::Lines.IsEmpty()&&v>=631&&v<739&&u>=1030&&u<1124)continue;
    if(touches){
       const bool flat=v>1150||(LQ::Pools[k]==59456&&LQ::Pools[k+1]==59456&&LQ::Pools[k+LQ::W]==59456&&LQ::Pools[k+LQ::W+1]==59456)||(LQ::Pools[k]==37088&&LQ::Pools[k+1]==37088&&LQ::Pools[k+LQ::W]==37088&&LQ::Pools[k+LQ::W+1]==37088);
       (flat?lake:stream).Quad(point(k,flat),point(k+1,flat),point(k+LQ::W,flat),point(k+LQ::W+1,flat));
    }
 }
 RainBasin::Upper(stream);
 FPoolMesh falls,spray,basin,wall,mainfall,lace,peel,plumes,veil,boils,vault,roots;
 int seams[2][13];
 for(int side=0;side<2;side++)for(int n=0;n<=12;n++){
    const int k=(1524+side*36)+(1001+n)*LQ::W;
    seams[side][n]=LQ::Pools[k]?point(k,false):INDEX_NONE;
 }
 Spillways(falls,spray,basin,wall,stream,seams);
 BuildGrotto(vault,lace,stream,roots);
 MountainTorrent(this,mainfall,peel,plumes,wall,veil,boils,spray);
 GrottoFerns(this);
 FPoolMesh tributaries;
 Luoyu::Channels(tributaries);
 Luoyu::Load(mainfall,peel,plumes,boils,veil);
 FPoolMesh mineral,sheet,spills,fizz;
 MineralAir(fizz);
 ThermalBaths(mineral,sheet,spills,mist);
 FPoolMesh wood,talus;
 const bool vrBudget=HasRiderView()&&FParse::Param(FCommandLine::Get(),TEXT("XRBalanced"));
 auto add=[&](FPoolMesh& data,const TCHAR* path,bool shadows,FPoolMesh* source=nullptr){
    if(!source)source=&data;
    auto* q=NewObject<UProceduralMeshComponent>(this);
    q->SetupAttachment(RootComponent);q->SetCastShadow(shadows);
    q->SetCanEverAffectNavigation(false);q->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    q->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,path));
    if(&data==&lake)LakeTrail=q->CreateDynamicMaterialInstance(0);
    if(source==&stream){
       if(!RiverTrail)RiverTrail=q->CreateDynamicMaterialInstance(0);
       else q->SetMaterial(0,RiverTrail.Get());
    }
    if(&data==&mineral)BathTrail=q->CreateDynamicMaterialInstance(0);
    if(&data==&mist){q->SetBoundsScale(1.37f);q->SetCullDistance(447000.f);q->SetTranslucentSortPriority(4);}
    q->CreateMeshSection(0,data.Vert,data.Faces,data.N,data.UV,data.Ink,data.Tan,false);
    if(vrBudget&&BuildDistantSurface(q,data,path))IslandAlternates.Add({q,false});
    if(&data==&wood||&data==&talus)q->SetCullDistance(119000.f);
    if(&data==&lace||&data==&peel){q->SetTranslucentSortPriority(2);q->SetBoundsScale(1.45f);}
    if(&data==&spills){q->SetTranslucentSortPriority(2);q->SetCullDistance(315000.f);}
    if(&data==&sheet)q->SetCullDistance(385000.f);
    if(&data==&veil)q->SetTranslucentSortPriority(-1);
    if(&data==&plumes||&data==&rainCloud||&data==&rapidMist)q->SetBoundsScale(1.32f);
    if(&data==&rain||&data==&rapid){q->SetBoundsScale(1.17f);q->SetCullDistance(1010000.f);}
    if(&data==&fray||&data==&sluiceLace||&data==&rainCloud||&data==&rapidMist)q->SetCullDistance(568000.f);
    if(&data==&weather){q->SetBoundsScale(1.23f);q->SetTranslucentSortPriority(3);q->SetCullDistance(328000.f);}
    if(&data==&spray){q->SetBoundsScale(2.66f);q->SetTranslucentSortPriority(1);}
    if(&data==&fizz){q->SetBoundsScale(1.89f);q->SetCullDistance(159000.f);q->SetLightingChannels(true,true,false);}
    else if(&data==&lake||source==&stream||source==&tributaries||&data==&mineral||
            FCString::Strstr(path,TEXT("M_IceRun"))||FCString::Strstr(path,TEXT("M_Naiad"))||
            FCString::Strstr(path,TEXT("M_Swiftwater"))){
       BasinSurfaces.Add(q);
       if(Spirit){
          // Build the underside once. Swapping a procedural component's
          // material recreates all its vertex/index buffers on each breach.
          auto* pane=NewObject<UFlightMeshComponent>(this);
          pane->SetupAttachment(RootComponent);
          pane->SetCastShadow(false);
          pane->SetCanEverAffectNavigation(false);
          pane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
          pane->Publish(0,UFlightMeshComponent::Prepare(data.Vert,data.Faces,data.N,data.UV,data.Ink,data.Tan,nullptr,nullptr,true));
          BasinWindows.Add(pane);
       }
    }
    else Terrain.Add(q);
    q->RegisterComponent();
    return q;
 };
 // Very long rivers and rock bands can straddle the whole island. Give the
 // visibility manager a local bounding box instead of a single box over
 // the entire watershed. Original faces, normals and UVs stay unchanged.
 auto partition=[&](FPoolMesh& data,const TCHAR* path,bool shadows){
    if(!vrBudget||data.Faces.Num()<60000){
       add(data,path,shadows);
       return;
    }
    TMap<FIntPoint,TArray<int32>> spans;
    for(int i=0;i<data.Faces.Num();i+=3){
       const FVector sum=data.Vert[data.Faces[i]]+data.Vert[data.Faces[i+1]]+data.Vert[data.Faces[i+2]];
       const FIntPoint key(FMath::FloorToInt(sum.X/840000.),FMath::FloorToInt(sum.Y/840000.));
       spans.FindOrAdd(key).Add(i);
    }
    if(spans.Num()<2){
       add(data,path,shadows);
       return;
    }
    for(auto& span:spans){
       TMap<int32,int32> map;
       FPoolMesh chunk;
       for(int index:span.Value){
          for(int j=index;j<index+3;j++){
             const int32 old=data.Faces[j];
             int32* found=map.Find(old);
             if(found){chunk.Faces.Add(*found);continue;}
             const int32 next=chunk.Vert.Add(data.Vert[old]);
             chunk.N.Add(data.N[old]);chunk.UV.Add(data.UV[old]);
             chunk.Tan.Add(data.Tan[old]);chunk.Ink.Add(data.Ink[old]);
             chunk.Faces.Add(next);map.Add(old,next);
          }
       }
       add(chunk,path,shadows,&data);
    }
 };
 if(refined)bores.Place(add,BrookTrail);
 else Outlets::Place(add);
 add(mineral,TEXT("/Game/World/M_SpringPool.M_SpringPool"),false);
 add(sheet,TEXT("/Game/World/M_Filament.M_Filament"),false);
 add(spills,TEXT("/Game/World/M_Filament.M_Filament"),false);
 if(fizz.Vert.Num())add(fizz,TEXT("/Game/World/M_Effervesce.M_Effervesce"),false);
 FPoolMesh thaw;
 IceGallery(thaw);
 add(thaw,TEXT("/Game/World/M_IceRun.M_IceRun"),false);
 RiparianWood(wood,talus);
 add(wood,TEXT("/Game/World/M_NurseLog.M_NurseLog"),true);
 add(talus,TEXT("/Game/World/M_WetRavine.M_WetRavine"),true);
 Coast::Impacts(this);
 RainBasin::Falls(rain,fray,rainCloud,weather);
 RainBasin::Rapid(rapid,sluiceLace,rapidMist);
 partition(tributaries,TEXT("/Game/World/M_Naiad.M_Naiad"),false);
 add(lake,TEXT("/Game/World/M_LakeRide.M_LakeRide"),false);
 partition(stream,TEXT("/Game/World/M_RiverRide.M_RiverRide"),false);
 add(rain,TEXT("/Game/World/M_DolineWater.M_DolineWater"),false);
 add(fray,TEXT("/Game/World/M_DolineVeil.M_DolineVeil"),false);
 add(rainCloud,TEXT("/Game/World/M_DriftCloud.M_DriftCloud"),false);
 // Small crests retain a soft edge on the clear glacial stream.
 add(rapid,TEXT("/Game/World/M_DolineVeil.M_DolineVeil"),false);
 add(sluiceLace,TEXT("/Game/World/M_DolineVeil.M_DolineVeil"),false);
 add(rapidMist,TEXT("/Game/World/M_DriftCloud.M_DriftCloud"),false);
 add(weather,TEXT("/Game/World/M_TreeRain.M_TreeRain"),false);
 partition(wall,TEXT("/Game/World/M_WetRavine.M_WetRavine"),true);
 add(vault,TEXT("/Game/World/M_JadeVault.M_JadeVault"),true);
 add(roots,TEXT("/Game/World/M_NurseLog.M_NurseLog"),true);
 partition(mainfall,TEXT("/Game/World/M_JadeFall.M_JadeFall"),false);
 partition(peel,TEXT("/Game/World/M_WindLace.M_WindLace"),false);
 partition(veil,TEXT("/Game/World/M_VeilGlass.M_VeilGlass"),false);
 partition(boils,TEXT("/Game/World/M_Plunge.M_Plunge"),false);
 if(!FParse::Param(FCommandLine::Get(),TEXT("DrySpray")))
    add(plumes,TEXT("/Game/World/M_DriftCloud.M_DriftCloud"),false);
 add(lace,TEXT("/Game/World/M_SilkRain.M_SilkRain"),false);
 add(falls,TEXT("/Game/World/M_Cataract.M_Cataract"),false);
 add(basin,TEXT("/Game/World/M_ReturnFlow.M_ReturnFlow"),false);
 add(spray,TEXT("/Game/World/M_GorgeSpindrift.M_GorgeSpindrift"),false);
 add(mist,TEXT("/Game/World/M_Steam.M_Steam"),false);
 // Soft light scattered back from the waterfall. Confine it to the
 // chamber and point the emitting side upstream away from the main basin.
 auto* bounce=NewObject<URectLightComponent>(this);
 bounce->SetupAttachment(RootComponent);bounce->SetMobility(EComponentMobility::Movable);
 bounce->SetRelativeLocation(M(6551.,1140.,330.));
 bounce->SetRelativeRotation(FRotator(-6.,180.,0.));
 bounce->SetSourceWidth(5200.f);bounce->SetSourceHeight(1940.f);
 bounce->SetAttenuationRadius(14100.f);bounce->SetIntensityUnits(ELightUnits::Candelas);
 bounce->SetLightColor(FLinearColor(.54f,.83f,1.f));bounce->SetIntensity(2950000.f);
 bounce->SetCastShadows(false);bounce->SetVolumetricScatteringIntensity(.11f);
 bounce->RegisterComponent();
 // Scattered daylight from the two mouths and a soft turquoise reflection
 // at the narrowest section. Short radius avoids washing out the rim.
 const FVector2D sluice[3]={{-9380,9800},{-11100,10640},{-10660,9490}};
 const FVector2D axis[3]={{.754,-.657},{-.921,.390},{-.295,-.956}};
 for(int i=0;i<3;++i){
    for(int k=0;k<3;k++){
       const auto p=sluice[i]+axis[i]*(254.+241.*k);
       const double yaw=FMath::RadiansToDegrees(FMath::Atan2(axis[i].Y,axis[i].X));
       auto* lamp=NewObject<URectLightComponent>(this);
       lamp->SetupAttachment(RootComponent);
       lamp->SetMobility(EComponentMobility::Movable);
       lamp->SetRelativeLocation(M(p.X,p.Y,k==1?948.:1004.));
       lamp->SetRelativeRotation(FRotator(k==1?78.:-7.,k==2?yaw+180.:yaw,0.));
       lamp->SetSourceWidth(7140.f);
       lamp->SetSourceHeight(4350.f);
       lamp->SetAttenuationRadius(21100.f);
       lamp->SetIntensityUnits(ELightUnits::Candelas);
       lamp->SetLightColor(k==1?FLinearColor(.319f,.741f,.683f):FLinearColor(.68f,.853f,.934f));
       lamp->SetIntensity(k==1?860000.f:3780000.f);
       lamp->SetVolumetricScatteringIntensity(.15f);
       lamp->SetCastShadows(false);lamp->RegisterComponent();
    }
 }
 // Spatial attenuation is measured in cm.
 if(auto* roar=LoadObject<USoundWave>(nullptr,TEXT("/Game/World/S_LQDeluge.S_LQDeluge"))){
    auto* sound=NewObject<UAudioComponent>(this);
    sound->SetupAttachment(RootComponent);
    sound->SetRelativeLocation(FVector(6635.,1177.,258.)*100.);
    sound->SetAutoActivate(false);
    sound->SetSound(roar);
    sound->bOverrideAttenuation=true;
    auto& range=sound->AttenuationOverrides;
    range.bSpatialize=true;range.bAttenuate=true;
    range.AttenuationShapeExtents=FVector(17900.,0.,0.);
    range.FalloffDistance=151000.f;
    range.NonSpatializedRadiusStart=24600.f;range.NonSpatializedRadiusEnd=35000.f;
    sound->SetVolumeMultiplier(.56f);
    sound->RegisterComponent();sound->Play();
    // The four small drops now use their own approved source. Keep the
    // old localized emitters only as a fallback when the bank is absent.
    if(!FlightSound)for(int j=0;j<4;j++){
       const FVector beds[4]={FVector(-11625,9879,1038),FVector(-10271,9310,1066),FVector(-8954,9981,1024),FVector(-10968,11431,984)};
       auto* drop=NewObject<UAudioComponent>(this);
       drop->SetupAttachment(RootComponent);drop->SetAutoActivate(false);
       drop->SetRelativeLocation(beds[j]*100.);
       drop->SetSound(roar);drop->bOverrideAttenuation=true;
       drop->AttenuationOverrides=range;
       drop->AttenuationOverrides.AttenuationShapeExtents=FVector(11860.,0.,0.);
       drop->AttenuationOverrides.FalloffDistance=149000.f;
       drop->SetPitchMultiplier(.924f+.046f*j);
       drop->SetVolumeMultiplier(j==3?.11f:.17f);
       drop->RegisterComponent();drop->Play(.37f+.89f*j);
    }
 }
 UE_LOG(LogTemp,Display,TEXT("LONGQI_WATER faces=%d sills=5 benches=2 parcels=%d"),falls.Faces.Num()/3,spray.Faces.Num()/6);
}

// Fixed geographic cells. Each patch joins the game just once on entry
// and survives a short trip back across the boundary.
// Keep low-frequency tree groups visible on neighbouring hills long after
// the close, high-density stands have been unloaded. Their world seed and
// geometry never change during approach.
void AExplorer::RidgeWoods(const FVector& eye){
 constexpr int span=1344;
 const FIntPoint origin(FMath::FloorToInt32(eye.X/span),FMath::FloorToInt32(eye.Y/span));
 const bool out=eye.Z>11200.||eye.Z< -5.||FMath::Abs(eye.X)>40000.||FMath::Abs(eye.Y)>32000.;
 for(auto it=RidgeTiles.CreateIterator();it;++it){
    const auto d=it.Key()-origin;
    if(!out&&FMath::Max(FMath::Abs(d.X),FMath::Abs(d.Y))<=8)continue;
    for(auto& mesh:it.Value())if(auto* c=mesh.Get())c->DestroyComponent();
    it.RemoveCurrent();
 }
 if(out||IslandTrees.Num()!=Groups)return;
 int worked=0;
 for(int ring=0;ring<=7;ring++)for(int i=-ring;i<=ring;i++)for(int j=-ring;j<=ring;j++){
    if(FMath::Max(FMath::Abs(i),FMath::Abs(j))!=ring)continue;
    const FIntPoint key=origin+FIntPoint(i,j);
    if(RidgeTiles.Contains(key))continue;
    // A disc plus a cell diagonal covers the cull distance without building
    // square corners. The first rings stay ahead of the player's climb.
    if(FMath::Square((key.X+.5)*span-eye.X)+FMath::Square((key.Y+.5)*span-eye.Y)>10400.*10400.)continue;
    auto& refs=RidgeTiles.Add(key);
    const double ax=span*key.X,ay=span*key.Y;
    const int ids[]={1,4,CanopyCount,CanopyCount+3};
    TArray<FTransform> forest[4];
    FRandomStream rng(int32(GetTypeHash(key)^0x814d93afu));
    for(int u=0;u<21;u++)for(int v=0;v<21;v++){
       const double x=ax+(u+rng.FRand())*64.,y=ay+(v+rng.FRand())*64.;
       const double height=Height(x,y);
       if(height<9.||height>2290.||height<LQ::Water(x,y)+8.)continue;
       const auto env=LQ::Habitat(x,y);
       if(LQ::Icefield::Has(x,y)&&env.Z>.337)continue;
       const double clump=T(x,y,330.)+.48*T(x,y,98.);
       if(env.Y<.19||rng.FRand()>.281*env.Y+.22*clump||Face(x,y,14.).Z<.805)continue;
       const int id=height>1120.?rng.RandRange(2,3):height>570.?0:1;
       auto* mesh=IslandTrees[ids[id]].Get();
       if(!mesh)continue;
       const double size=FMath::Max(1.,mesh->GetBoundingBox().Max.Z*.01);
       const int family=rng.RandRange(3,8);
       for(int p=0;p<family;p++){
          const double a=x+rng.FRandRange(-39.f,39.f),b=y+rng.FRandRange(-27.f,27.f);
          const double bed=Height(a,b);
          if(RainBasin::Outflow(a,b)||LQ::Spill::Floodway(a,b,9.)||Luoyu::Clear(a,b,7.))continue;
          if(bed<10.+LQ::Water(a,b)||Face(a,b,6.).Z<.747||LongqiPaths::Sample(a,b).Margin()<28.)continue;
          if(FMath::Square(a+4950.)+FMath::Square(b+1725.)<175.*175.||
             (a>6180.&&a<7490.&&b>745.&&b<1730.))continue;
          double baseHeight=0.,roofHeight=0.;
          if(LQ::Hollows::Hit(a,b,baseHeight,roofHeight)&&baseHeight<bed+1.49&&bed+3.4<roofHeight)continue;
          if(LQ::Upland::Bank(a,b,7.37f))continue;
          const double h=rng.FRandRange(15.f,32.f)*(1.+.22*clump)*(1.-.6*Ramp(1490.,2360.,bed));
          const double k=FMath::Max(6.,h)/size,w=k*rng.FRandRange(.93f,1.33f);
          forest[id].Emplace(FRotator(0.,rng.FRand()*360.,0.),M(a,b,bed-1.24),FVector(w,w,k));
       }
    }
    int total=0;
    for(int k=0;k<4;k++){
       if(forest[k].IsEmpty())continue;
       auto* patch=NewObject<UInstancedStaticMeshComponent>(this);
       patch->SetupAttachment(RootComponent);patch->SetStaticMesh(IslandTrees[ids[k]].Get());
       if(FlightLeaves.Num()>=3)patch->SetMaterial(0,FlightLeaves[k<2?0:1]);
       patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
       patch->SetCanEverAffectNavigation(false);patch->InstancingRandomSeed=872513+k;
       patch->SetCullDistances(740000,939000);patch->SetCastShadow(false);patch->SetWorldPositionOffsetDisableDistance(7800);
       patch->RegisterComponent();patch->AddInstances(forest[k],false,false,false);
       refs.Add(patch);total+=forest[k].Num();
    }
    if(ReachAudit&&total)UE_LOG(LogTemp,Display,TEXT("RIDGE_PATCH x=%d y=%d trees=%d"),key.X,key.Y,total);
    if(++worked>=3)return;
 }
}
void AExplorer::LongqiTrees(){
 const auto cam=Lens->GetComponentLocation()*.01;
 FlowerDrifts(cam);
 if(!NearOnly)RidgeWoods(cam);
 constexpr int side=640;
 const FIntPoint center(FMath::FloorToInt(cam.X/side),FMath::FloorToInt(cam.Y/side));
 const bool far=cam.Z>5550.||cam.Z< -2.;
 for(auto it=IslandPatches.CreateIterator();it;++it){
    const FIntPoint offset=it.Key()-center;
    const int ring=FMath::Max(FMath::Abs(offset.X),FMath::Abs(offset.Y));
    if(!far&&ring<=6){
       // Only near stands need dynamic shadows. Preserve both the trunk
       // index and the whole tree across the shadow boundary.
       for(auto& old:it.Value())if(auto* c=old.Get())if(c->CastShadow!=(ring<=2))c->SetCastShadow(ring<=2);
       continue;
    }
    for(auto& old:it.Value())if(auto* c=old.Get())c->DestroyComponent();
    if(Spirit)Spirit->Trunks.Remove(it.Key());
    it.RemoveCurrent();
 }
 if(far||IslandTrees.Num()!=Groups)return;
 int built=0;
 for(int ring=0;ring<=5;ring++)for(int dx=-ring;dx<=ring;dx++)for(int dy=-ring;dy<=ring;dy++){
    const FIntPoint key=center+FIntPoint(dx,dy);
    if(FMath::Max(FMath::Abs(dx),FMath::Abs(dy))!=ring||IslandPatches.Contains(key))continue;
    if(FMath::Square((key.X+.5)*side-cam.X)+FMath::Square((key.Y+.5)*side-cam.Y)>3650.*3650.)continue;
    auto& refs=IslandPatches.Add(key);
    auto* trunks=Spirit?&Spirit->Trunks.Add(key):nullptr;
    if(trunks)if(auto* ancient=AncientBoles.Find(key))*trunks=*ancient;
    const float ax=key.X*side,ay=key.Y*side;
    FRandomStream r(int32(uint32(key.X)*73856093u^uint32(key.Y)*19349663u^289381u));
    TArray<FTransform> list[Groups];
    int stages[5]{};
    constexpr int cells=72;
    constexpr float step=side/float(cells);
    if(FMath::Abs(ax)<32500&&FMath::Abs(ay)<24500)for(int a=0;a<cells;a++)for(int b=0;b<cells;b++){
       float x=ax+step*(a+r.FRandRange(.06f,.94f)),y=ay+step*(b+r.FRandRange(.06f,.94f));
       auto env=LQ::Habitat(x,y);
       if(LQ::Icefield::Has(x,y)&&env.Z>.337)continue;
       if(env.Y<.045)continue;
       float z=Height(x,y);
       if(z<2.8||z>2540||z<LQ::Water(x,y)+1.75||LQ::Upland::Bank(x,y,5.4f))continue;
       float n=T(x-93,y,123.f),m=T(y,x+63,49.f),micro=T(x,y,24.f);
       const float opening=.153f*Ramp(.16f,.73f,T(x-443.f,y+316.f,516.f));
       if(r.FRand()>.793*env.Y+.396*n+.327*m+.181*micro-.061-opening)continue;
       double footHeight=0.,rockHeight=0.;
       if(LQ::Hollows::Hit(x,y,footHeight,rockHeight)&&footHeight<z+1.63&&rockHeight>z+3.1)continue;
       if(Face(x,y,9.).Z<.663)continue;
       bool ok=true;
       for(int i=0;i<6;i++){
          if(FMath::Square(Ancient[i].X-x)+FMath::Square(Ancient[i].Y-y)<((i==0||i==3)?3920.:780.))ok=false;
       }
       if(RainBasin::Outflow(x,y)||LQ::Spill::Floodway(x,y,7.)||Luoyu::Clear(x,y,7.))continue;
       if(FMath::Square(x+15875)+FMath::Square(y-5000)<96*96)continue;
       if(FMath::Square(x+5500)+FMath::Square(y-5600)<4300.)continue;
       if(!ok||FMath::Square(x+4950)+FMath::Square(y+1725)<160*160)continue;
       constexpr int east=CanopyCount+AlpineTrees;
       const float trace=T(x+410,y-108,266);
       const float mix=r.FRand();
       int kind=0;
       const bool bamboo=FMath::Square((x-11000)/1390)+FMath::Square((y+4000)/740)<1.11+.41*n;
       if(bamboo&&mix<.94){
          kind=Groups-1;
       }else if(z>1020+trace*484.f){
          kind=CanopyCount+(mix<.43?0:mix<.65?1:mix<.74?2:3);
       }else if((env.X>.665&&trace>.035&&z<720&&mix<.62)||(z<650&&x<3200&&x>-3100&&FMath::Abs(y)<1900&&mix<.53)){
          kind=east+6+(mix<.29?0:1);
       }else if(z<1140&&trace<-.28f&&m>.14f&&mix<.51){
          kind=east+(n>.036?9:12)+r.RandRange(0,2);
       }else if(z>320&&mix<.36){
          kind=CanopyCount+(mix<.20?4:0);
       }else{
          kind=z<425?(mix<.50?4:mix<.77?5:6):(mix<.38?1:mix<.83?0:3);
       }
       float scale=(.73f+.44f*r.FRand()+.29f*n+.15f*m)*(.91f+.32f*env.X);
       if(kind>=east+6&&kind<east+12)scale*=.675f;
       if(r.FRand()<.14)scale*=.53;
       float width=scale*(kind<CanopyCount?1.31f:1.07f)*r.FRandRange(.81f,1.13f);
       if(kind==Groups-1){scale*=1.19f;width*=1.8f;}
       float yaw=r.FRandRange(-180.f,180.f);
       list[kind].Emplace(FRotator(0,yaw,0),M(x,y,z-.44f),FVector(width,width,scale));
    }
    // Small, broken galleries of trees grow in protected clefts, never on
    // the sheer water face. Use an independent stream for these local details.
    if(ax<7060&&ax+side>6300&&ay<1810&&ay+side>550){
       FRandomStream cleft(7811+key.X*439+key.Y*63);
       for(int i=0;i<5100;i++){
          const double x=ax+cleft.FRand()*side,y=ay+cleft.FRand()*side;
          const double lateral=FMath::Abs(y-1176.);
          if(lateral<145.||lateral>615.||x<6415.||x>6910.)continue;
          const double z=Height(x,y);
          const double cluster=T(y,z,54.)+.47*T(x,y,16.)+.24*T(y,x,120.);
          if(cluster<.115||z<191.||z>626.)continue;
          const double bump=GorgeRelief(x,y,z);
          if(bump<3.)continue;
          const double depth=Height(x+2.,y);
          const double front=depth+GorgeRelief(x+2.,y,depth);
          if(FMath::Abs(front-z-bump)>4.8)continue;
          int kind=cleft.FRand()<.41?4:cleft.FRand()<.46?5:1;
          const double w=cleft.FRandRange(.39f,.94f)+.32*cluster;
          list[kind].Emplace(FRotator(0.,cleft.FRand()*360.,0.),M(x,y,z+bump-2.45),FVector(1.24*w,1.24*w,w*.84));
       }
    }
    // Break the tree line into outcrops of windswept pine, wet gallery
    // woods and occasional golden ginkgo. Each grove has its own seed.
    if(ax<15800&&ax+side> -4650&&ay<3250&&ay+side> -5630){
       FRandomStream shade(59113+key.X*7753+key.Y*661);
       for(int j=0;j<89;j++)for(int i=0;i<89;i++){
          const float x=ax+(i+shade.FRand())*(side/89.f);
          const float y=ay+(j+shade.FRand())*(side/89.f);
          const float relief=LQ::Skin(x,y);
          const float level=LQ::Water(x,y);
          double foot=0.,cap=0.;
          bool pier=LQ::Gate(x,y,foot,cap);
          if(!pier&&level<=0.&&relief<1.)continue;
          if(LQ::Spill::Floodway(x,y,8.)||Luoyu::Clear(x,y,9.))continue;
          float z=Height(x,y);
          if(pier&&cap>z+2.)z=float(cap);
          bool bank=level>0.&&z>level+1.35f&&z-level<67.f;
          if(!pier&&!bank&&relief<1.f)continue;
          if(!pier&&z<level+1.35f)continue;
          if(FMath::Abs(y-1176.)<170.&&x>6320&&x<6750)continue;
          const float grain=T(x-27.f,y,71.f)+.56f*T(y,x+104.f,21.f);
          const float patch=T(y-125.f,x+327.f,161.f);
          const float light=T(x-481.f,y,102.f)+.46f*T(y,x-199.f,38.f);
          const float upper=pier?.56f:bank?.48f:.38f;
          const float grade=Face(x,y,3.6f).Z;
          if(!pier&&grade<.31f)continue;
          if(shade.FRand()>upper+.58f*grain-.42f*(1.f-grade))continue;
          const int east=CanopyCount+AlpineTrees;
          int kind=0;
          const float dice=shade.FRand();
          bool small=grade<.54||dice<.23;
          if(pier||!bank){
             if(pier){
                double bot=0.,top=0.;
                if(!LQ::Gate(x+2,y+2,bot,top)||FMath::Abs(top-cap)>5.)continue;
             }
             kind=small?5:shade.RandRange(0,2);
          }else if(light>.46f&&grain>.045f&&dice<.81f){
             kind=east+9+shade.RandRange(0,2);
          }else if(patch<-.20f&&grain>-.19f&&dice<.66f){
             kind=east+12+shade.RandRange(0,2);
          }else if(patch>.32f&&grade>.7f){
             kind=east+6+shade.RandRange(0,2);
          }else if(grade>.66f&&dice<.41&&x>0){
             kind=Groups-1;
          }else kind=shade.RandRange(4,6);
          float ht=shade.FRandRange(.54f,1.16f)+.23f*grain;
          if(small)ht*=.57f;
          if(kind>=east+6&&kind<east+12)ht*=.68f;
          const float size=ht*(kind<CanopyCount?shade.FRandRange(1.12f,1.65f):1.f);
          const float sink=(pier?1.7f:bank?.65f:1.45f);
          list[kind].Emplace(FRotator(0,shade.FRandRange(-180.f,180.f),0),M(x,y,z-sink),FVector(size,size,ht));
       }
    }
    for(int id=0;id<Groups;id++){
       if(list[id].IsEmpty()||!IslandTrees[id])continue;
       auto* shape=IslandTrees[id].Get();
       // Choose life stage in metres, using the bounds of the particular cultivar.
       // Patch streams are independent so adding understory never moves the trees.
       const double height=FMath::Max(1.,shape->GetBoundingBox().Max.Z*.01);
       FRandomStream stage(int32(GetTypeHash(key)^uint32(308123*id+7921)));
       const bool bamboo=id==Groups-1, alpine=id>=CanopyCount&&id<CanopyCount+AlpineTrees;
       const bool redwood=id>=CanopyCount+AlpineTrees+6&&id<CanopyCount+AlpineTrees+9;
       auto& plants=list[id];
       for(int n=plants.Num()-1;n>=0;--n){
          auto& tree=plants[n];
          const FVector p=tree.GetLocation()*.01;
          const double corridor=FMath::Abs(p.Y-(1454.+.085*(p.X-7000.)));
          const bool grove=p.X>6780.&&p.X<7350.&&corridor<115.;
          const bool river=p.X>5600.&&p.X<8500.&&p.Y>520.&&p.Y<1920.;
          const bool cliff=river&&p.X>6300.&&p.X<6920.&&FMath::Abs(p.Y-1176.)<240.;
          const double grain=T(p.X,p.Y,113.)+.49*T(p.Y,p.X,37.);
          double light=stage.FRand();
          if((grove&&corridor<18.+6.*light)||(cliff&&FMath::Abs(p.Y-1176.)<136.)||
             (!bamboo&&light<.12-.08*grain)){plants.RemoveAtSwap(n);continue;}
          const FVector old=tree.GetScale3D();
          const double age=stage.FRand();
          double h=age<.17?3.4+stage.FRand()*4.4:age<.37?8.8+light*10.7:
             age<.91?15.5+light*13.2+6.*grain:30.+light*10.3;
          if(redwood&&age>.46)h=24.+light*18.+grain*6.;
          if(river&&age>.56)h+=6.+3.*grain;
          if(grove&&age>.82)h=41.+light*18.;
          if(grove&&p.Y<1466.&&((p.X>7020&&p.X<7090)||(p.X>6885&&p.X<6930)))h*=.43;
          if(cliff)h*=.66;
          if(bamboo)h=7.+light*11.8;
          if(alpine)h*=1.-.6*Ramp(1350.,2390.,p.Z);
          if(p.Z>2240)h=FMath::Min(12.,h);
          h=FMath::Max(2.7,h);
          // Spend the *same* stream values whether a tree is shortened or
          // removed. A new path cannot reshuffle an entire 640 m hillside.
          const double stretch=stage.FRandRange(.91f,1.08f);
          FQuat lean=FQuat::Identity;
          if(cliff)lean=FRotator(stage.FRandRange(-17,17),0.,stage.FRandRange(-12,12)).Quaternion();
          if(!LongqiPaths::Baseline){
             auto lane=LongqiPaths::Sample(p.X,p.Y);
             if(lane.Line!=-1){
                // Keep a hard central gap and stagger saplings into the verge.
                // Mature crowns, not just trunks, must fit around a banking neck.
                const double scallop=lane.Line==2?.5:1.;
                const double drift=scallop*(13.*T(p.X,p.Y,82.)+6.*T(p.Y,p.X,31.)+
                    7.6*FMath::Sin(.014*lane.Along+lane.Line)*(lane.Left<0.?-1.:1.));
                const double inlet=FMath::Max(0.,lane.Width-26.)*scallop*
                   Ramp(.16,.74,T(p.X-96,p.Y+31,62.)+.28*T(p.Y-65,p.X,22.));
                const double margin=lane.Margin()-drift+inlet*.79;
                const double clearance=lane.Line==2?18.5:15.5;
                if(lane.Distance<clearance||margin< -8.5||
                   (margin<4.&&age<.64-.057*margin)){plants.RemoveAtSwap(n);continue;}
                const double shoulder=Ramp(-7.5,22.+h*.24,margin);
                const double cap=1.94+light*2.3+shoulder*(h+7.);
                h=FMath::Min(h,cap);
             }
          }
          ++stages[h<8.?0:h<20.?1:h<30.?2:h<45.?3:4];
          const double z=h/height;
          const double w=z*FMath::Clamp(old.X/old.Z,.67,1.28)*(redwood?1.07:h>28.?.80:.92);
          tree.SetScale3D(FVector(w,w*stretch,z));
          if(cliff)tree.ConcatenateRotation(lean);
          if(trunks&&h>7.){
             int gx=FMath::Clamp(int((p.X-ax)/16.),0,39),gy=FMath::Clamp(int((p.Y-ay)/16.),0,39);
             trunks->Add(gx+40*gy,{FVector3f(p),float(h),float(h*(redwood?.018:.013))});
          }
       }
       if(plants.IsEmpty())continue;
       auto* group=NewObject<UInstancedStaticMeshComponent>(this);
       group->SetupAttachment(RootComponent);group->SetStaticMesh(shape);
       if(FlightLeaves.Num()>=3)group->SetMaterial(0,FlightLeaves[id<CanopyCount?0:alpine?1:2]);
       group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
       group->SetCanEverAffectNavigation(false);group->InstancingRandomSeed=1294223+id*197;
       group->SetCastShadow(ring<=2);
       group->SetCullDistances(bamboo?176000:245000,bamboo?232000:317000);
       group->SetWorldPositionOffsetDisableDistance(7800);
       group->RegisterComponent();group->AddInstances(list[id],false,false,false);
       refs.Add(group);
    }
    if(key.X==10&&key.Y==2)UE_LOG(LogTemp,Display,TEXT("STAND cell=10,2 under8=%d h8_20=%d h20_30=%d h30_45=%d h45plus=%d"),stages[0],stages[1],stages[2],stages[3],stages[4]);
    if(++built>=(Probe||Measure?3:1))return;
 }
}
// Low flight practice points. Direction is taken over a full body length;
 // the player controls all subsequent motion including the return trip.
void AExplorer::Trailhead(int i){
 if(i==0){LongqiStop(10);return;}
 if(i==8||i==9){
    const bool low=i==8;
    GotoView(4);
    auto& pilot=*Spirit;
    pilot.Place(low?FVector(19000.,-4000.,26.):FVector(18000.,-1000.,26.),low?-4.:0.);
    pilot.Travel(low?Eastern::ETravel::Dive:Eastern::ETravel::Swim);
    pilot.Head.Z=low?-137.:1.14;pilot.Swim=1.;pilot.Sub=low?1.:0.;
    pilot.SeekingDepth=false;pilot.DiveDepth=low?137.:10.;
    pilot.Speed=pilot.Desired=low?7.:52.;
    pilot.Prime();pilot.Cut(0);
    UE_LOG(LogTemp,Display,TEXT("TIDAL_START id=%d z=%.2f"),i+1,pilot.Head.Z);
    return;
 }
 struct FLaunch {int Line;double Along,Clearance,Speed;int Sky;};
 constexpr FLaunch launch[]={{2,96,12,28,3},{4,90,13,28,7},{5,2250,14,34,11},{6,100,12,34,10},
      {10,240,18,36,12},{3,3710,13,36,4},{8,1950,31,52,13},{14,4170,24,31,17}};
 if(i<0||i>=UE_ARRAY_COUNT(launch))return;
 const auto& q=launch[i];
 FVector2D start,dir,next,unused;
 if(!LongqiPaths::At(q.Line,q.Along,start,dir)||!LongqiPaths::At(q.Line,q.Along+92.,next,unused))return;
 auto& d=*Spirit;
 const double floor=d.Ground(start.X,start.Y);
 const FVector p(start.X,start.Y,floor+q.Clearance);
 const auto direction=FVector(next.X-start.X,next.Y-start.Y,d.Ground(next.X,next.Y)-floor).Rotation();
 GotoView(q.Sky);
 d.Place(p,direction.Yaw,FMath::Clamp(direction.Pitch,-15.,15.));
 d.Speed=d.Desired=q.Speed;
 d.Prime();d.Cut(0);
 UE_LOG(LogTemp,Display,TEXT("TRAILHEAD id=%d line=%d x=%.1f y=%.1f z=%.1f yaw=%.1f pitch=%.1f"),i+1,q.Line,d.Head.X,d.Head.Y,d.Head.Z,d.Yaw,d.Tilt);
}
// Rider locations, also used by the repeatable water traversal.
void AExplorer::LongqiStop(int stop){
 auto& d=*Spirit;
 static const FVector origin[]={{16120.,1475.,-22.5},{403.,1200.,518.},{6055.,1126.,577.},{7350.,1288.,265.},
                                {16540.,1490.,53.},{1060.,420.,593.},{17350.,1560.,-112.},{2050.,594.,541.14},{8036.,1841.,139.85},{-1539.,-2987.,897.44},
                                {6886.,1444.31,201.8},{6471.,1138.,319.5}};
 static const int views[]={4,2,3,3,4,2,4,2,9,17,3,3};
 static const double az[]={0.,0.,7.,-173.,0.,167.,4.,28.6,7.1,103.8,4.86,1.6},pitch[]={-3.,-3.,-6.,7.,-52.,-52.,-12.,0.,0.,-12.,-.58,1.};
 GotoView(views[stop]);
 d.Place(origin[stop],az[stop],pitch[stop]);
 if(stop>=10){
    UE_LOG(LogTemp,Display,TEXT("GROVE_START stop=%d x=%.1f y=%.1f z=%.1f"),stop,d.Head.X,d.Head.Y,d.Head.Z);
    d.Speed=d.Desired=stop==11?7.5:28.;
 }else if(stop>=7){
    d.Travel(Eastern::ETravel::Swim);d.Swim=1.;d.Sub=0.;
    d.Head.Z=LQ::Datum(d.Head)+1.14;
    d.Speed=d.Desired=16.;
 }else if(stop<2||stop==6){
    d.Travel(Eastern::ETravel::Dive);d.Swim=d.Sub=1.;
    d.Head.Z=origin[stop].Z;d.DiveDepth=LQ::Datum(d.Head)-d.Head.Z;
    d.SeekingDepth=false;d.Speed=d.Desired=12.;
 }else d.Speed=d.Desired=stop>=4?92.:68.;
 d.Prime();d.Cut(0);
}
#include "FlowerDrifts.inl"
// A route is a location and a tangent. The player has control from the first frame.
void AExplorer::ParkStart(int site){
 if(site!=1){
    auto& d=*Spirit;
    const bool spring=site==3,tarn=site==4,inside=site==2;
    GotoView(tarn?4:3);
    const double x=spring?-1452.:tarn?-5866.:inside?-1840.:-2575.;
    const double y=spring?2353.:tarn?-8375.:inside?10250.:7140.;
    const double yaw=spring?102.:tarn?-116.:inside?0.:66.;
    const double pitch=spring?3.:tarn?-4.:inside?-1.20:-4.1;
    const double z=spring?LQ::Ground(x,y)+27.:tarn?3389.:inside?LQ::Ground(x,y)+15.:1329.;
    d.Place(FVector(x,y,z),yaw,pitch);
    d.Desired=d.Speed=spring?34.:inside?46.:tarn?41.:51.;
    d.SightSpeed=d.Speed;d.Prime();d.Cut(0);
    UE_LOG(LogTemp,Display,TEXT("PARK_START site=%d x=%.2f y=%.2f z=%.2f"),site,x,y,d.Head.Z);
    return;
 }
 auto& d=*Spirit;
 GotoView(4);
 const double x=-7540.-.148*50.;
 const double y=-8250.;
 const FVector start(x,y,Height(x,y)+103.);
 d.Place(start,-98.4185,-11.94);
 d.Desired=d.Speed=71.;
 d.SightSpeed=d.Speed;
 d.Prime();d.Cut(0);
 UE_LOG(LogTemp,Display,TEXT("PARK_START site=%d x=%.2f y=%.2f z=%.2f"),site,x,y,d.Head.Z);
}
#include "IsleEntries.inl"
