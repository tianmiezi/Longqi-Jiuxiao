#pragma once
#include "XRBrush.h"
#include "RideBudget22.h"
#include "CloudDragon.h"
#include "JadeField.h"
#include "Async/Async.h"
#include "Materials/MaterialInstanceDynamic.h"

struct FJadeLandmark {
 FVector Centre=FVector::ZeroVector;
 float Radius=0.;
 int32 Kind=0,Index[2]{},Vertices[2]{},Offset[2]{},Slot=-1;
 TWeakObjectPtr<UProceduralMeshComponent> Section,Glint;
 bool LargeIce()const{return Kind==2&&Vertices[0]>12000;}
 uint32 PlateId=0;
 FString PlateName(int pass)const;
 void Decode(const TArray<uint8>& data,int tier,bool mirror,Jade::FBrush& mesh)const;
};
struct FJadeChunk {
 Jade::FBrush Soil,Sea,Flora,Reef[3],Sites22[4];
 int32 FullTrees25=0;
 int32 Crowns=0,CachedBytes=0,WideFans23=0,WideFish23=0,WidePlants23=0;
};
struct FJadePatch21 {
 Jade::FBrush Batch;
 int Trees=0,FullTrees25=0,Stones=0,Fronds=0,Fans=0,FishCount=0;
};
struct FJadeLife21 {
 TWeakObjectPtr<UProceduralMeshComponent> Mesh;
 int64 Cost=0;
 int Trees=0,FullTrees25=0,Stones=0,Fronds=0,Fans=0,FishCount=0;
 bool Visible=false;
};
struct FJadeWood {
 TArray<TWeakObjectPtr<class UStaticMeshComponent>> Patches;
 bool Visible=false;
 void Show(bool on);
};
struct FJadeSection {
 int WideFans23=0,WideFish23=0,WidePlants23=0;
 int64 Bytes=0;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
 TWeakObjectPtr<UProceduralMeshComponent> Soil,Sea,Flora,Garden[3],Sites22[4];
 bool Ready=false;
 void Clear(){
    for(auto p:Parts)if(p.IsValid())p->DestroyComponent();
    Parts.Reset();
 }
};
struct FJadeScenery {
 TWeakObjectPtr<AActor> Owner;
 UMaterialInstanceDynamic *Shore22=nullptr,*Cascade22=nullptr,*Inland21=nullptr,*Grotto=nullptr,*Terrain=nullptr,*Crest=nullptr,*Swell=nullptr,*Sky=nullptr,*Grove=nullptr,*Mist=nullptr,*Earth=nullptr,*StarInk=nullptr;
 UMaterialInterface* Ink=nullptr;
 UMaterialInstanceDynamic* Wild27=nullptr;
 TSharedPtr<struct FJadeMoon33> Moon33;
 bool BeginMoon33(UMaterialInstanceDynamic* soil,UMaterialInstanceDynamic* sky);
 void DrawMoon33(const FVector& eye,const FVector& focus,double elapsed);
 void ReleaseMoon33();
 TSharedPtr<struct FJadeCourt32> Court32;
 float BasinWeight32=0.f;
 UMaterialInstanceDynamic *Stone32=nullptr,*Swim32=nullptr;
 void UpdateCourt32(Eastern::FCloudDragon& dragon,const FVector& eye,bool enterNow);
 void ReleaseCourt32();
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> Pod27;
 int Live27=0,FarWild28=0;
 // Additional lift/dive when the rider enters an animal's flight line.
 double LastLife28=-1.,Yield28[19]{};
 FVector2D Herd27=FVector2D::ZeroVector;
 FVector HerdOrigin27=FVector::ZeroVector;
 void StartWild27();
 void Wildlife27(const FVector& eye,double sec,const FLinearColor& fog);
 UProceduralMeshComponent *Heavens=nullptr,*Globe=nullptr,*Stars=nullptr,*SeaMirror=nullptr,*Layer=nullptr,*Sheets=nullptr,*RidgeWood23=nullptr;
 UProceduralMeshComponent *Window=nullptr,*Sparks=nullptr,*Fin=nullptr;
 USceneComponent* Anchor=nullptr;
 UMaterialInstanceDynamic *Relief=nullptr,*Reflection=nullptr,*OuterWater=nullptr;
 TArray<uint8> Packed;
 TArray<FJadeLandmark> Sectors;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> Outcrops;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> WaterLevel;
 int32 FirstTributary=MAX_int32;
 bool WasUnder=false,Submerged=false;
 bool LoadFeatures();
 int IceSector=INDEX_NONE,VisibleIce=INDEX_NONE,VisibleMirror=INDEX_NONE;
 TWeakObjectPtr<class UStaticMeshComponent> IceBuffers[4];
 void PrepareIce();
 void ShowIce(int face,int mirror,const FVector& eye);
 void UpdateFeatures(const FVector& eye,bool under);
 void Rivers();
 void UpdateLandscape(const FVector& eye,bool under);
 TMap<FIntPoint,FJadeSection> Live;
 TMap<FIntPoint,FJadeWood> Woods;
 void LoadWoods();
 TMap<FIntPoint,TFuture<TSharedPtr<FJadeChunk>>> Pending;
 TArray<FIntPoint> Queue;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> Reserve;
 TArray<TWeakObjectPtr<UProceduralMeshComponent>> Retire25;
 bool Published25=false,Fast25=false;
 int PeakFull25=0;
 TSharedPtr<FJadeChunk> Building;
 FIntPoint BuildKey=FIntPoint::ZeroValue;
 int Stage=0;
 bool Tight=false;
 int LastRing=-1;
 bool CoarseFlight=false;
 void HideOverlaps(const FVector& eye);
 void StreamLife21(const FVector& eye);
 TMap<FIntPoint,TFuture<TSharedPtr<FJadePatch21>>> Growing21;
 TMap<FIntPoint,FJadeLife21> Life21;
 int64 BioBytes21=0,MaxBio21=0;
 int32 LifeFrames21=0;
 int32 LastUpload21=-1;
 FVector LastCullEye21=FVector::ZeroVector;
 FRideBudget22 FlightBudget22;
#if !UE_BUILD_SHIPPING
 bool SkipWeatherQA=false,FreezeWeatherQA=false;
#endif
 int Grade22=0,Applied22=-1;
 FVector Prediction22=FVector::ZeroVector;
 TMap<FIntPoint,int32> Retry22;
 int32 Rejected22=0,TreeSwaps22=0;
 bool FreshTree21=true,LastWet21=false,LastHigh21=false;
 FVector Look=FVector::ForwardVector;
 double DarkAdapt22=0.,ExposureReport22=-1.;
 FQuat LocalSpace=FQuat::Identity;
 FVector LocalOffset=FVector::ZeroVector;
 double ArcTravel=0.,TraceTime=-2.,MoonEnergy=0.;
#if WITH_EDITOR
 FVector LunaDir27=FVector::ForwardVector;
#endif
 bool Remote=false;
 FVector3d WorldRadial=FVector3d::ZeroVector;
 double BlendToSpace=0.,Orbit=0.,WaterTint=0.,MaxLight=0.,DiveAt=0.,EndAt=0.,FlyAt=0.;
 double SkimTime=0.;
 double GateX=0.,LastFx=0.,NormalTime=0.;
 bool Compact=false,Born=false,PassageRoute=false,Atlas=false,Complete=false,SkipFoliage=false,SkipSurface=false,SkipDragon=false,SkipFX=false;
 bool SurveyMode=false,Near=true,OpenWater=false,HideSky=false;
 // Only armed on in-place atlas travel, consumed on the next render.
 int32 ArrivalStop=-1;
 int32 Crowns=0,Triangles=0,Hits=0,Misses=0;
 int64 Reads=0,ActiveBytes=0,HighWater=0;
 FIntPoint CurrentCell=FIntPoint(-1000,-1000);
 void Initialize(AActor* owner,USceneComponent* parent,UMaterialInterface* ink,TArray<TObjectPtr<UMaterialInterface>>& saved);
 void Render(const FVector& eye,double yaw,double seconds,double dt,bool under);
 void Stream(const FVector& eye,double yaw,bool first=false);
 void End();
 void Horizon();
 void SkyLayers();
 void SkyVault();
 void Planet();
 void Effects(const Eastern::FCloudDragon& d,double time);
};
