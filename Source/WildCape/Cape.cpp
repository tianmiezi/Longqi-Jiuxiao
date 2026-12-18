#include "Cape.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "InputKeyEventArgs.h"
#include "CapeField.h"
#include "CrownTraits.h"
#include "AlpineFlora.h"
#include "ElderNames.h"
#include "EastNames.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/ScopeExit.h"
#include "Kismet/KismetSystemLibrary.h"
using namespace Cape;
namespace {
UStaticMesh* LoadShape(const FString& key){
 return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/World/%s.%s"),*key,*key),nullptr,LOAD_NoWarn);
}
}
ACapeMode::ACapeMode(){PlayerControllerClass=ACapePilot::StaticClass();DefaultPawnClass=AExplorer::StaticClass();HUDClass=nullptr;}
AExplorer::AExplorer(){
 PrimaryActorTick.bCanEverTick=true;
 PrimaryActorTick.bTickEvenWhenPaused=true;
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Headland"));
 Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("SurveyGlass"));
 FlightFrame=CreateDefaultSubobject<USceneComponent>(TEXT("LocalHorizon"));
 FlightFrame->SetupAttachment(RootComponent);
 Lens->SetupAttachment(FlightFrame);
 Lens->bUsePawnControlRotation=false;
 Loong=CreateDefaultSubobject<UFlightMeshComponent>(TEXT("RiverSpirit"));
 Loong->SetupAttachment(FlightFrame);
}
void AExplorer::BeginPlay(){
 Super::BeginPlay();
 SetActorTransform(FTransform::Identity);
 const bool altitude=FParse::Param(FCommandLine::Get(),TEXT("SkySurvey"));
 Probe=altitude||FParse::Param(FCommandLine::Get(),TEXT("Survey"));
 if(Probe)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Views")),true);
 FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/(altitude?TEXT("Survey/Altitude.txt"):TEXT("Survey/Views.txt"))));
 CoastFilm=FParse::Param(FCommandLine::Get(),TEXT("CoastFilm"));
 if(CoastFilm){
    Probe=true;
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(FParse::Param(FCommandLine::Get(),TEXT("Massif"))?TEXT("MassifFilm"):TEXT("TideFilm"))),true);
 }
 if(CoastFilm||FParse::Param(FCommandLine::Get(),TEXT("ShoreStudy")))
    FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/TEXT("Survey/Coast.txt")));
 if(FParse::Param(FCommandLine::Get(),TEXT("Massif")))
    FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/TEXT("Survey/EigerViews.txt")));
 if(FParse::Param(FCommandLine::Get(),TEXT("Woodland")))
    FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/TEXT("Survey/Woodland.txt")));
 if(FParse::Param(FCommandLine::Get(),TEXT("AlpineStudy")))
    FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/TEXT("Survey/Alpine.txt")));
 if(FParse::Param(FCommandLine::Get(),TEXT("RockProbe")))
    FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/TEXT("Survey/Rock.txt")));
 if(FParse::Param(FCommandLine::Get(),TEXT("Elders")))
    FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/TEXT("Survey/Elders.txt")));
 if(FParse::Param(FCommandLine::Get(),TEXT("EastGarden")))
    FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/TEXT("Survey/EastGarden.txt")));
 if(GetWorld()->GetMapName().EndsWith(TEXT("XR_Island"))||FParse::Param(FCommandLine::Get(),TEXT("Longqi"))||FPaths::FileExists(FString(FPlatformProcess::BaseDir())/TEXT("Longqi.profile"))){
    if(!LQ::Load()){FPlatformMisc::RequestExit(false);return;}
    FFileHelper::LoadFileToStringArray(Shots,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Views.txt")));
 }
 if(LQ::Active()&&Probe&&FParse::Param(FCommandLine::Get(),TEXT("SurgeViews"))){
    Shots.Reset();
    Shots.Add(TEXT("7550 1350 332 -169 3 55 32 -46 -12.49 .0038 1.48"));
    Shots.Add(TEXT("7000 1160 251 178 15 74 29 -52 -12.25 .0037 1.53"));
    Shots.Add(TEXT("7105 1565 495 -147 -13 70 28 -74 -12.37 .0036 1.5"));
    Shots.Add(TEXT("6530 1624 690 -80 -42 73 26 -61 -12.4 .0039 1.5"));
    Shots.Add(TEXT("6452 1161 541 7 -17 75 29 -50 -12.33 .0034 1.51"));
    Shots.Add(TEXT("6810 1260 191 -152 26 85 28 -47 -12.28 .0035 1.5"));
    Shots.Add(TEXT("17040 1540 381 -176 -5 72 27 -49 -12.32 .0034 1.42"));
    Shots.Add(TEXT("16211 1488 45 -117 -41 78 38 -42 -12.4 .0039 1.47"));
    Shots.Add(TEXT("483 1199 571 -14 -23 81 32 -67 -12.34 .0036 1.53"));
    Shots.Add(TEXT("-2610 -480 1045 8 -12 75 28 -66 -12.48 .0036 1.47"));
    Shots.Add(TEXT("-9815 11077 1425 -158 -10 55 31 -20 -12.39 .0041 1.64"));
 }
 Shots.RemoveAll([](const FString& s){return s.TrimStartAndEnd().IsEmpty();});
 if(Shots.IsEmpty())Shots.Add(TEXT("-153 -38 16 12 4 62 21 63 -12.3 .008 1.0"));
 if(!Probe)Spirit=MakeShared<Eastern::FCloudDragon>();
 if(LQ::Active()){
    if(Spirit)StartPassages();
    Light();InitHighSky();LongqiWorld();Outliers();Littoral();Tide();
 }else{
    ReadBasin();ReadRanges();Light();InitHighSky();Coast();Outliers();Scatter();Littoral();Tide();
 }
 if(!Probe)Reef();
#if WITH_EDITOR
 if(Probe&&FParse::Param(FCommandLine::Get(),TEXT("ForestStudy"))){
    Shots.Add(TEXT("244 -155 16 15 3 60 24 122 -12.2 .009 1.48"));
    Shots.Add(TEXT("26 140 15 40 5 53 21 -56 -12.19 .009 1.47"));
    Shots.Add(TEXT("88 -89 6 -26 5 63 23 -143 -12.28 .009 1.47"));
    Shots.Add(TEXT("-143 -71 11 -29 6 58 26 98 -12.24 .009 1.48"));
 }
#endif
 if(Spirit){
   SkyRide=FParse::Param(FCommandLine::Get(),TEXT("SkyRide"));
   if(SkyRide)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("SkyRide")),true);
   ArcWitness=FParse::Param(FCommandLine::Get(),TEXT("ArcWitness"));
   if(ArcWitness)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("ArcProof")),true);
   FishStudy=FParse::Param(FCommandLine::Get(),TEXT("FishStudy"));
   Measure=FParse::Param(FCommandLine::Get(),TEXT("FrameStudy"));
   KeyReef=FParse::Param(FCommandLine::Get(),TEXT("ReefKeys"));
   if(KeyReef)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("ReefKeys")),true);
   ReefCheck=FParse::Param(FCommandLine::Get(),TEXT("ReefCheck"));
   GaleFilm=FParse::Param(FCommandLine::Get(),TEXT("GaleFilm"));
   GaleCheck=GaleFilm||FParse::Param(FCommandLine::Get(),TEXT("GaleCheck"));
   if(GaleCheck)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(GaleFilm?TEXT("GaleReel"):TEXT("Gale"))),true);
   ArcFilm=FParse::Param(FCommandLine::Get(),TEXT("ArcFilm"));
   ArcCheck=ArcFilm||FParse::Param(FCommandLine::Get(),TEXT("ArcCheck"));
   if(ArcCheck)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(ArcFilm?TEXT("ArcReel"):TEXT("ArcFrames"))),true);
   Passage=FParse::Param(FCommandLine::Get(),TEXT("Passage"));
   if(Passage)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Passage")),true);
   HavenKeys=FParse::Param(FCommandLine::Get(),TEXT("HavenKeys"));
   HavenFilm=FParse::Param(FCommandLine::Get(),TEXT("HavenFilm"));
   HavenCheck=HavenFilm||FParse::Param(FCommandLine::Get(),TEXT("HavenCheck"));
   if(HavenCheck)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(HavenFilm?TEXT("HavenReel"):TEXT("Havens"))),true);
   TalonFilm=FParse::Param(FCommandLine::Get(),TEXT("TalonFilm"));
   TalonCheck=TalonFilm||FParse::Param(FCommandLine::Get(),TEXT("TalonCheck"));
   if(TalonCheck)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(TalonFilm?TEXT("TalonReel"):TEXT("Talons"))),true);
   CrownFilm=FParse::Param(FCommandLine::Get(),TEXT("CrownFilm"));
   CrownTest=CrownFilm||FParse::Param(FCommandLine::Get(),TEXT("CrownCheck"));
   if(CrownTest)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(CrownFilm?TEXT("CrownReel"):TEXT("Crown"))),true);
   StormFilm=FParse::Param(FCommandLine::Get(),TEXT("StormFilm"));
   StormTest=StormFilm||FParse::Param(FCommandLine::Get(),TEXT("StormCheck"));
   if(StormTest)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(StormFilm?TEXT("StormReel"):TEXT("Storm"))),true);
   FlowFilm=FParse::Param(FCommandLine::Get(),TEXT("FlowFilm"));
   FlowTest=FlowFilm||FParse::Param(FCommandLine::Get(),TEXT("FlowCheck"));
   if(FlowTest)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(FlowFilm?TEXT("FlowReel"):TEXT("Flow"))),true);
   ModeTest=FParse::Param(FCommandLine::Get(),TEXT("ModeCheck"));
   if(ModeTest)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Crossings")),true);
   VoyageTest=FParse::Param(FCommandLine::Get(),TEXT("Voyage"));

   if(VoyageTest)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Voyage")),true);
   TransitFilm=FParse::Param(FCommandLine::Get(),TEXT("TransitFilm"));
   TransitReview=TransitFilm||FParse::Param(FCommandLine::Get(),TEXT("TransitCheck"));
   if(TransitReview){
       FParse::Value(FCommandLine::Get(),TEXT("TransitRoute="),TransitRoute);
       IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Transit")),true);
   }
   EchoFilm=FParse::Param(FCommandLine::Get(),TEXT("EchoFilm"));
   EchoReview=EchoFilm||FParse::Param(FCommandLine::Get(),TEXT("EchoCheck"));
   if(EchoReview)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("EchoStudy")),true);
   TestKeys=FParse::Param(FCommandLine::Get(),TEXT("FlightKeys"));
   Spirit->Film=FParse::Param(FCommandLine::Get(),TEXT("FlightFilm"));
   if(Spirit->Film)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Reel")),true);
   Spirit->Survey=FParse::Param(FCommandLine::Get(),TEXT("DragonCheck"));
   if(Spirit->Survey)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Flight")),true);
   Riding=!FParse::Param(FCommandLine::Get(),TEXT("Landscape"));
   GotoView(1);
   Spirit->Mist=CloudBank;Spirit->SurfaceFX=Offing;
   Spirit->InHeadset=HasRiderView();
   Spirit->Init(Loong,Lens);
   if(LQ::Active()){GotoView(0);Spirit->Place({-4950.,-1725.,1926.},18.,-10.);Spirit->LookPitch=0.;Spirit->Cut(0);}
   if(Riding&&LQ::Active()&&FParse::Param(FCommandLine::Get(),TEXT("OuterSky"))){
       Spirit->Place({2370.,0.,20900000.},18.,0.);
       Spirit->Speed=Spirit->Desired=64.;
       Spirit->Cut(1);Spirit->PanoramaIntro=true;
       UE_LOG(LogTemp,Display,TEXT("OUTER_SKY_START h=20900000"));
   }
   if(Riding&&LQ::Active()&&FParse::Param(FCommandLine::Get(),TEXT("OldForest")))LongqiStop(10);
   int trail=0;
   if(Riding&&LQ::Active()&&FParse::Value(FCommandLine::Get(),TEXT("Trail="),trail)&&trail>=1&&trail<=10)Trailhead(trail-1);
   if(Riding&&LQ::Active()&&FParse::Param(FCommandLine::Get(),TEXT("BehindFalls")))LongqiStop(11);
   if(Riding&&LQ::Active()&&FParse::Param(FCommandLine::Get(),TEXT("CloudGorge")))ParkStart(1);
   if(Riding&&LQ::Active()&&FParse::Param(FCommandLine::Get(),TEXT("FlowerSea")))ParkStart(0);
   if(Riding&&LQ::Active()&&FParse::Param(FCommandLine::Get(),TEXT("IceTarn")))ParkStart(4);
   if(Riding&&LQ::Active()&&FParse::Param(FCommandLine::Get(),TEXT("GreenWay")))ParkStart(3);
   int scenic=0;
   if(Riding&&LQ::Active()&&FParse::Value(FCommandLine::Get(),TEXT("Scenic="),scenic))IslandStart(scenic);
   Loong->SetVisibility(Riding);
 }
 if(!Riding)GotoView(0);
 UE_LOG(LogTemp,Display,TEXT("CAPE_ONLINE %d views"),Shots.Num());
}
void AExplorer::Light(){
 auto* actor=GetWorld()->SpawnActor<ADirectionalLight>();
 Sun=CastChecked<UDirectionalLightComponent>(actor->GetLightComponent());
 Sun->SetMobility(EComponentMobility::Movable);
 Sun->SetAtmosphereSunLight(true);
 Sun->SetLightSourceAngle(.69f);
 Sun->SetIntensity(57000.f);Sun->SetLightColor(FLinearColor(1,.936f,.852f));
 Sun->SetVolumetricScatteringIntensity(1.17f);
 Sun->ContactShadowLength=.02f;
 Sun->bCastCloudShadows=true;Sun->bCastShadowsOnAtmosphere=true;Sun->bCastShadowsOnClouds=true;
 Sun->CloudShadowStrength=.76f;Sun->CloudShadowExtent=12;Sun->CloudShadowMapResolutionScale=2.f;
 auto* air=NewObject<USkyAtmosphereComponent>(this);air->SetupAttachment(RootComponent);
 air->SetMieScatteringScale(.00328f);air->SetMieAnisotropy(.826f);
 air->SetSkyLuminanceFactor(FLinearColor(.96f,1.018f,1.074f));
 air->SetAerialPespectiveViewDistanceScale(1.035f);
 air->RegisterComponent();Air=air;
 auto* cloud=NewObject<UVolumetricCloudComponent>(this);cloud->SetupAttachment(RootComponent);
 // Leave both the summit and a broad flight corridor above the cloud tops clear.
 auto* vapour=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_CloudReaches.M_CloudReaches"));
 if(vapour){
    CloudBank=UMaterialInstanceDynamic::Create(vapour,this);
    cloud->SetMaterial(CloudBank);
    CloudBank->SetVectorParameterValue(TEXT("Deck"),FLinearColor(Cape::CloudBase,Cape::CloudGate,Cape::CloudTop,1));
    cloud->SetLayerBottomAltitude(Cape::CloudBase*.001f-.092f);
    cloud->SetLayerHeight((Cape::CloudTop-Cape::CloudBase)*.001f+.17f);
    cloud->SetTracingStartMaxDistance(220.f);cloud->SetTracingMaxDistance(48.f);
    cloud->SetViewSampleCountScale(3.7f);cloud->SetShadowViewSampleCountScale(1.6f);
    cloud->SetShadowTracingDistance(6.5f);cloud->SetStopTracingTransmittanceThreshold(.009f);
    cloud->SetbUsePerSampleAtmosphericLightTransmittance(true);
    cloud->SetSkyLightCloudBottomOcclusion(.28f);
    Sun->CloudShadowStrength=.59f;
 }else{
    cloud->SetLayerBottomAltitude(2.01f);cloud->SetLayerHeight(3.9f);
 }
 cloud->RegisterComponent();LowClouds=cloud;
 Fog=GetWorld()->SpawnActor<AExponentialHeightFog>()->GetComponent();
 Fog->SetFogHeightFalloff(.103f);Fog->SetStartDistance(3500.f);
 Fog->SetVolumetricFog(true);Fog->SetVolumetricFogDistance(72000.f);
 Sky=GetWorld()->SpawnActor<ASkyLight>()->GetLightComponent();
 Sky->SetMobility(EComponentMobility::Movable);Sky->SetRealTimeCaptureEnabled(true);
 auto& p=Lens->PostProcessSettings;
 p.bOverride_AutoExposureMethod=true;p.AutoExposureMethod=AEM_Manual;
 p.bOverride_AutoExposureApplyPhysicalCameraExposure=true;p.AutoExposureApplyPhysicalCameraExposure=false;
 p.bOverride_AutoExposureBias=true;
 p.bOverride_BloomIntensity=true;p.BloomIntensity=.235f;
 p.bOverride_VignetteIntensity=true;p.VignetteIntensity=.245f;
 p.bOverride_ColorSaturation=true;p.ColorSaturation=FVector4(1,1,1,1.01);
 p.bOverride_ColorContrast=true;p.ColorContrast=FVector4(1.,1.,1.,1.045);
 p.bOverride_ColorGainShadows=true;p.ColorGainShadows=FVector4(.938,1.005,1.059,1.);
 p.bOverride_ColorGainHighlights=true;p.ColorGainHighlights=FVector4(1.025,1.005,.979,1.);
 p.bOverride_LumenSceneDetail=true;p.LumenSceneDetail=1.5f;
 p.bOverride_LumenSceneViewDistance=true;p.LumenSceneViewDistance=64000;
 p.bOverride_LumenFinalGatherQuality=true;p.LumenFinalGatherQuality=1.55f;
 p.bOverride_LumenReflectionQuality=true;p.LumenReflectionQuality=1.6f;
}
void AExplorer::Coast(){
 auto* wall=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Northwall.M_Northwall"));
 if(FParse::Param(FCommandLine::Get(),TEXT("StoneClay")))wall=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 int n=0;
 for(int i=-1;i<8;i++)for(int j=-5;j<5;j++){
    auto key=Sector(i,j);
    if(!FPackageName::DoesPackageExist(TEXT("/Game/World/")+key))continue;
    auto* mesh=LoadShape(key);if(!mesh)continue;
    auto* land=NewObject<UStaticMeshComponent>(this);
    land->SetupAttachment(RootComponent);land->SetStaticMesh(mesh);
    if(wall&&Cape::AlpineTile(i,j))land->SetMaterial(0,wall);
    land->SetRelativeLocation(M(i*800,j*800,0));land->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    land->SetCanEverAffectNavigation(false);land->RegisterComponent();Terrain.Add(land);n++;
 }
 UE_LOG(LogTemp,Display,TEXT("CAPE_GEO %d"),n);
}
void AExplorer::Scatter(){
 FRandomStream rng(95513);auto randf=[&](float a,float b){return rng.FRandRange(a,b);};
 TArray<FTransform> buckets[3+CanopyCount+AlpineTrees];
 const bool survey=FParse::Param(FCommandLine::Get(),TEXT("AlpineStudy"));
 TArray<float> inventory;
 if(survey)inventory.Reserve(900000);
 // Mixed-age stands. The stand sets both the crown mix and the typical
 // height. Saplings occupy gaps, with a smaller exclusion radius than adults.
 rng.Initialize(645733);
 struct Root {float X,Y,Space;};
 TMultiMap<FIntPoint,Root> rooted;
 int counts[3]={};double heightSum[3]={};
 float shortest=100.f,tallest=0.f;
 // Preserve the first cohort. Infill is restricted to core, sheltered
 // woodland, with the original spacing checks against older neighbours.
 for(int i=0;i<1600000;i++){
   bool fill=i>=838000,outer=i>=427000;
   if(i==838000)rng.Initialize(324527);
   const float x=fill?randf(-369,6190):outer?randf(-268,5740):randf(-230,4090);
   const float y=fill?randf(-3680,3680):outer?randf(-3270,3330):randf(-2170,2150);
   if(!fill&&outer&&x<4090&&FMath::Abs(y)<2150&&T(x-380,y,137)+.73f*T(y,x+640,52)<.21f)continue;
   const float z=Height(x,y);if(z<2.66f||z>876||Clearing(x,y))continue;
   if(x<128&&y>-94+14*T(x,y,66)&&y<57+12*T(x,y,54))continue;
   const auto normal=Face(x,y,3.5);
   if(normal.Z<.661)continue;
   auto site=AlpineSite(x,y,z,normal);
   const float edge=Ramp(41,4,z);
   const float high=site.High;
   if(fill&&(site.Cover<.285||site.Moist<.233||site.Run>.27||z<40.||site.Soil<.55))continue;
   if(randf(0,1)>site.Cover*(1.f-.56f*edge)*(.942f-.22f*high))continue;
   if(normal.Z<.688+.047*high)continue;
   // Reserve openings for avalanche tracks and grassland. Larger trees
   // need better soils and shelter; young trees can root at the margins.
   float select=randf(0,1);
   int species=0;
   const float stand=T(x+34,y-191,89);
   if(z<39.f&&randf(0,1)<edge*.87f)species=rng.RandRange(7,13);
   else if(select<(.064f+.32f*site.Moist+.19f*stand)*(1.f-Ramp(93,332,z)))species=CanopyCount+4;
   else if(high>.46f&&randf(0,1)<S(.18f+high*.64f+.26f*site.Wind))species=CanopyCount+2;
   else if(randf(0,1)<(.131f+.52f*site.Moist+.39f*stand)*(1.f-Ramp(158,473,z)))species=CanopyCount+3;
   else if(randf(0,1)<.42f+.37f*high+.27f*site.Wind-.19f*stand)species=CanopyCount+1;
   else species=CanopyCount;
   bool alpine=species>=CanopyCount;
   int sp=species-CanopyCount;
   const float natural=alpine?AlpineHT[sp]:ForestHeight[species];
   const float spread=alpine?AlpineCR[sp]:ForestRadius[species];
   float youth=randf(0,1);
   bool sapling=youth<.134f+.094f*high+.094f*edge;
   float age=sapling?randf(.23,.52):.69f+.47f*(randf(0,1)+randf(0,1))*.5f;
   float vigor=.852f+.176f*stand+.195f*site.Moist+.102f*site.Soil-.276f*edge-.32f*high-.078f*site.Wind;
   float size=FMath::Clamp(age*vigor,.18f,1.18f);
   float height=FMath::Max(1.65f,size*natural);
   float w=FMath::Clamp(FMath::Pow(size,.79f)*randf(.841,1.14),.25f,1.23f);
   float radius=spread*w;
   float space=FMath::Clamp(.588f*radius,.73f,2.94f);
   FIntPoint cell(FMath::FloorToInt(x/6.f),FMath::FloorToInt(y/6.f));
   bool gap=true;
   for(int ix=-1;ix<=1&&gap;ix++)for(int iy=-1;iy<=1&&gap;iy++){
     for(auto it=rooted.CreateConstKeyIterator(cell+FIntPoint(ix,iy));it;++it){
       const Root& a=it.Value();
       if(FMath::Square(a.X-x)+FMath::Square(a.Y-y)<FMath::Square(a.Space+space)){gap=false;break;}
     }
   }
   if(!gap)continue;
   rooted.Add(cell,Root{x,y,space});
   if(alpine){
      float release=1.f+.16f*site.Moist+.053f*(1.f-high);
      w*=release;radius*=release;
   }
   if(Spirit)Spirit->Plant(FVector(x,y,z),height,radius);
   const float scale=height/natural;
   float yaw=sp==2?randf(-39,32)+site.Wind*33.:randf(-180,180);
   if(survey){for(float v:{x,y,z,height,radius,float(sp),site.Cover})inventory.Add(v);}
   buckets[3+species].Emplace(FRotator(randf(-1.61,1.61),yaw,randf(-1.71,1.71)),
        M(x,y,z-.29),FVector(w,w*randf(.89,1.12),scale));
   int zone=z<35?0:z<360?1:2;
   counts[zone]++;heightSum[zone]+=height;
   shortest=FMath::Min(shortest,height);tallest=FMath::Max(tallest,height);
 }
 UE_LOG(LogTemp,Display,TEXT("CANOPY n=%d design height %.2f..%.2fm, mean coastal=%.2f valley=%.2f alpine=%.2f"),rooted.Num(),shortest,tallest,heightSum[0]/FMath::Max(1,counts[0]),heightSum[1]/FMath::Max(1,counts[1]),heightSum[2]/FMath::Max(1,counts[2]));
 if(survey){
    TArrayView<const uint8> bytes(reinterpret_cast<const uint8*>(inventory.GetData()),inventory.Num()*sizeof(float));
    if(!FFileHelper::SaveArrayToFile(bytes,*(FPaths::ProjectSavedDir()/TEXT("AlpineInventory.f32"))))UE_LOG(LogTemp,Error,TEXT("Failed to save stand survey"));
 }
 // Thin at the salt line and ridges. Match crown height, species and
 // ground shade to the island, keeping a clear approach to the roosts.
 FRandomStream treeSeed(617819);
 int outsideTrees=0;
 for(int island=0;island<UE_ARRAY_COUNT(Isles);++island){
    const auto a=WorldIsle(island);
    float sn,cs;FMath::SinCos(&sn,&cs,a.Angle*(PI/180.f));
    int tries=int(Isles[island].L*Isles[island].W*FMath::Min(1.75f,Reaches[island].Scale)*(a.Kind==Highland?.0182:.0338));
    for(int k=0;k<tries;k++){
       float u=treeSeed.FRandRange(-1.f,1.f),v=treeSeed.FRandRange(-1.f,1.f);
       if(a.L<1300&&u*u+v*v>1.12)continue;
       float x=a.X+a.L*u*cs-a.W*v*sn,y=a.Y+a.W*v*cs+a.L*u*sn;
       if(Outside(x,y)<1||Clearing(x,y))continue;
       float z=Height(x,y);
       if(z<3.7f||z>637.f)continue;
       float patch=T(x,y,114)+.57f*T(y,x,41)+.18f*T(x,y,13);
       float thin=Ramp(327.f,657.f,z);
       if(treeSeed.FRand()>Ramp(-.49f,.208f,patch)*(1.02f-.66f*thin)||Face(x,y,4.6).Z<.697)continue;
       bool leafy=treeSeed.FRand()<(a.Kind==Birch?.79f:a.Kind==Lagoon?.89f:.28f)*(1-thin);
       int id=leafy?treeSeed.RandRange(9,13):treeSeed.RandRange(0,z<37?8:6);
       if(a.Kind==Basalt&&treeSeed.FRand()<.55f)id=treeSeed.RandRange(7,8);
       float scale=treeSeed.FRandRange(.61f,1.32f)*(1.f-.46f*thin)*(.79f+.23f*Ramp(0,70,z));
       float h=ForestHeight[id]*scale,r=ForestRadius[id]*scale;
       FIntPoint cell(FMath::FloorToInt(x/6),FMath::FloorToInt(y/6));
       if(rooted.Contains(cell))continue;
       rooted.Add(cell,Root{x,y,r});
       if(Spirit)Spirit->Plant(FVector(x,y,z),h,r);
       buckets[id+3].Emplace(FRotator(treeSeed.FRandRange(-3.f,3.f),treeSeed.FRand()*360.f,0.),M(x,y,z-.49f),FVector(scale,scale,scale));
       ++outsideTrees;
    }
 }
 UE_LOG(LogTemp,Display,TEXT("OUTER_FOREST trees=%d"),outsideTrees);
 rng.Initialize(204766);
 for(int i=0;i<122000;i++){
   float x=randf(-207,201),y=randf(-260,220),z=Height(x,y);
   if(z<1.21||z>63||T(x,y,16)<-.33f)continue;
   auto normal=Face(x,y,1.2);if(normal.Z<.72)continue;
   int id=randf(0,1)<.038?13:(T(x,y,6)>.11?12:11);
   float v=randf(.48,1.77);
   buckets[id-11].Emplace(FRotator(0,randf(-180,180),0),M(x,y,z-.075),FVector(v,v,v*randf(.58,1.22)));
 }
 // Broken ground cover around the close islet, with clearings between groups.
 for(int j=0;j<35500;j++){
    const float x=randf(177,481),y=randf(-271,14);
    const float z=Height(x,y);
    if(z<1.48||z>57||T(x,y,13)+.37*T(y,x,28)<-.22f)continue;
    if(Face(x,y,2.1).Z<.79)continue;
    const float s=randf(.35,1.168);
    const int index=randf(0,1)<.061?8:T(x,y,11)>.19?7:6;
    buckets[index-6].Emplace(FRotator(0,randf(0,360),0),M(x,y,z-.11),FVector(s,s,s*randf(.74,1.37)));
 }
 for(int i=0;i<3+CanopyCount+AlpineTrees;i++){
    auto* mesh=LoadShape(i<3?FString::Printf(TEXT("Spray_%d"),i+5):i>=3+CanopyCount?FloraName(i-3-CanopyCount):FString::Printf(TEXT("Timber_%02d"),i-3));if(!mesh)continue;
    auto* group=NewObject<UInstancedStaticMeshComponent>(this);
    group->SetupAttachment(RootComponent);group->SetStaticMesh(mesh);
    group->SetCollisionEnabled(ECollisionEnabled::NoCollision);group->SetCanEverAffectNavigation(false);
    int end=i>=3?638000:21900;
    group->SetCullDistances(end*.88,end);
    group->SetWorldPositionOffsetDisableDistance(i>=3?2850:5800);
    group->RegisterComponent();group->AddInstances(buckets[i],false,false,false);
    UE_LOG(LogTemp,Display,TEXT("CAPE_GROUP %d %d"),i,buckets[i].Num());
 }
#include "ElderGrove.inl"
#include "EastGrove.inl"
}
void AExplorer::Tide(){
 auto* sea=NewObject<UFlightMeshComponent>(this);Breakers=sea;sea->SetupAttachment(RootComponent);
 sea->SetCastShadow(false);sea->SetCollisionEnabled(ECollisionEnabled::NoCollision);sea->SetCanEverAffectNavigation(false);
 sea->RegisterComponent();Offing=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,LQ::Active()?TEXT("/Game/World/M_ClearShelf.M_ClearShelf"):TEXT("/Game/World/M_Breakwater.M_Breakwater")),this);
 sea->SetMaterial(0,Offing);sea->SetBoundsScale(1.1f);
 // The shader centres this continuous grid on the view in 32 cm steps.
 // Coordinate samples for light, waves and bathymetry stay in world metres.
 TArray<FVector> p,n;TArray<FVector2D> uv;TArray<FProcMeshTangent> t;TArray<int32> tri;TArray<FColor> colors;
 const bool xrBudget=HasRiderView()&&!FParse::Param(FCommandLine::Get(),TEXT("XRFullSea"));
 const int w=xrBudget?289:1025;
 float dense[1026];dense[512]=0;
 for(int k=1;k<=513;k++){
   float e=FMath::Max(k-144,0);
   float far=FMath::Max(k-466,0);
   float s=.32f*FMath::Pow(1.0166f,e)+.00047f*far*far*far*far;
   // Extra reach only beyond the near-field wave mesh. Preserve the
   // full sampling rate around the dragon and the original beaches.
   s+=.008f*FMath::Pow(float(FMath::Max(0,k-486)),5.f);
   float v=dense[512+k-1]+s;dense[512+k]=v;
   if(k<=512)dense[512-k]=-v;
 }
 // Equal near-water spacing, same far horizon, fewer off-screen vertices
 // submitted twice to the single layer water and depth passes.
 float axis[1026];
 const int halfWidth=w/2;
 for(int j=0;j<=halfWidth;j++){
    float q=float(j);
    if(xrBudget&&j>26){
       const float u=(j-26.f)/(halfWidth-26.f);
       q+=368.f*u*u;
    }
    const int low=FMath::Min(FMath::FloorToInt(q),511);
    const float d=FMath::Lerp(dense[512+low],dense[513+low],q-low);
    axis[halfWidth+j]=d;axis[halfWidth-j]=-d;
 }
 axis[w]=dense[1025];
 p.Reserve(w*w);n.Reserve(w*w);uv.Reserve(w*w);t.Reserve(w*w);tri.Reserve((w-1)*(w-1)*6);
 for(int j=0;j<w;j++)for(int i=0;i<w;i++){
   const float dx=axis[i+1]-axis[i],dy=axis[j+1]-axis[j];
   // Curve only the distant open sea, outside every island. A flat
   // rectangular mesh exposes its corners when looking out from 7 km.
   float radius=FMath::Sqrt(axis[i]*axis[i]+axis[j]*axis[j]);
   float drop=FMath::Square(FMath::Max(0.f,radius-119000.f))/12720000.f;
   int k=p.Add(M(axis[i],axis[j],-drop));
   uv.Emplace(FMath::Max(dx,dy),radius);
   n.Emplace(0,0,1);t.Emplace(1,0,0);
   if(i&&j){
     if((i^j)&1)tri.Append({k-w-1,k-1,k,k-w-1,k,k-w});
     else tri.Append({k-w-1,k-1,k-w,k-w,k-1,k});
   }
 }
 sea->Publish(0,UFlightMeshComponent::Prepare(p,tri,n,uv,colors,t));
 // Wind strips foam from just the steep crests. Material sampling is
 // locked to world cells and shares the main ocean's displacement.
 Spume=NewObject<UProceduralMeshComponent>(this);
 Spume->SetupAttachment(RootComponent);Spume->SetCastShadow(false);
 Spume->SetCollisionEnabled(ECollisionEnabled::NoCollision);Spume->SetCanEverAffectNavigation(false);
 Spume->RegisterComponent();Spume->SetBoundsScale(225.);
 Spume->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,LQ::Active()?TEXT("/Game/World/M_ClearSpindrift.M_ClearSpindrift"):TEXT("/Game/World/M_WindSpume.M_WindSpume")));
 p.Reset();uv.Reset();tri.Reset();
 for(int j=-51;j<=51;j++)for(int i=-51;i<=51;i++){
    int k=p.Num();
    for(int n0=0;n0<4;n0++){
       int u=n0%2,v=n0/2;
       p.Emplace(i*204.+(u-.5)*20.,j*204.+(v-.5)*20.,0.);
       uv.Emplace(u,v);
    }
    tri.Append({k,k+1,k+2,k+2,k+1,k+3});
 }
 Spume->CreateMeshSection(0,p,tri,{},uv,{}, {},false);
 // Fill gaps between cooked bathymetry tiles. Single Layer Water reads
 // opaque depth behind it, so the entire deep ocean needs the same bed.
 auto* abyss=NewObject<UProceduralMeshComponent>(this);
 abyss->SetupAttachment(RootComponent);abyss->SetCastShadow(false);
 abyss->SetCollisionEnabled(ECollisionEnabled::NoCollision);abyss->SetCanEverAffectNavigation(false);
 abyss->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Headland.M_Headland")));
 abyss->RegisterComponent();Terrain.Add(abyss);
 p.Reset();n.Reset();uv.Reset();colors.Reset();tri.Reset();t.Reset();
 for(int j=-32;j<=32;++j)for(int i=-32;i<=32;++i){
    float x=i*5500.f,y=j*5500.f;
    int k=p.Add(M(x,y,(LQ::Active()?-2160.f:-124.16f)-FMath::Square(FMath::Max(0.f,FMath::Sqrt(x*x+y*y)-120000.f))/1100000.f));
    n.Emplace(0,0,1);t.Emplace(1,0,0);uv.Emplace(0,0);colors.Add(FColor(255,0,0));
    if(i>-32&&j>-32)tri.Append({k-66,k-1,k,k-66,k,k-65});
 }
 abyss->CreateMeshSection(0,p,tri,n,uv,colors,t,false);
 UE_LOG(LogTemp,Display,TEXT("SWELL grid=%d step=0.32m radius=%.0fm"),w,axis[w-1]);
}
void AExplorer::GotoView(int32 i){
 Index=FMath::Clamp(i,0,Shots.Num()-1); TArray<FString> data;Shots[Index].ParseIntoArrayWS(data);
 if(data.Num()<11)return;
 auto v=[&](int k){return FCString::Atof(*data[k]);};
 Velocity=FVector::ZeroVector;
 const float viewZ=v(2)+(data.Num()>11&&data[11]==TEXT("rel")?Height(v(0),v(1)):0.f);
 Lens->SetWorldLocationAndRotation(M(v(0),v(1),viewZ),FRotator(v(4),v(3),0));
 Lens->SetFieldOfView(v(5));
 Sun->GetOwner()->SetActorRotation(FRotator(-v(6),v(7)+180,0));
 Lens->PostProcessSettings.AutoExposureBias=DayExposure=v(8);
 Fog->SetFogDensity(LQ::Active()?v(9)*1.48f:v(9));Sky->SetIntensity(v(10));
 if(LQ::Active()){
    Sun->SetLightSourceAngle(1.12f);
    Sun->SetLightColor(FLinearColor(1.f,.894f,.753f));
    Fog->SetFogHeightFalloff(.146f);
    Fog->SetVolumetricFogDistance(110000.f);
    Fog->SetVolumetricFogScatteringDistribution(.53f);
 }
 // Light-space pages from the previous solar orientation must not survive
 // a bookmark cut. Recreate only this directional light; keep VSM caching.
 ShadowCut=Frame+5;
 UpdateCliffShadows(true);
 if(auto* pc=Cast<APlayerController>(GetController()))if(pc->PlayerCameraManager)pc->PlayerCameraManager->SetGameCameraCutThisFrame();
 UE_LOG(LogTemp,Display,TEXT("CAPE_CAMERA %d height %.2f eye %.2f"),Index,Height(v(0),v(1)),viewZ);
}
void AExplorer::UpdateCliffShadows(bool active){
    // Directional VSM pages on very steep faces can inherit occluders
    // from the previous camera cut. Request a fresh projection at a cut.
    if(active==CliffShadowGuard)return;
    auto* mode=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.Cache.ForceInvalidateDirectional"));
    if(!mode)return;
    if(active&&mode->GetInt()!=0)return;
    mode->Set(active?1:0,ECVF_SetByCode);
    if(!active)mode->Unset(ECVF_SetByCode);
    CliffShadowGuard=active;
}
void AExplorer::Tick(float Dt){
 Super::Tick(Dt);++Frame;
 UpdateCliffShadows(Frame<=ShadowCut);
 if(!Composing)SkySeconds+=(OrbitTest||AscentTest||ClimbReview||TransitReview||EchoReview)?1./30.:double(Dt);
 // Evaluate the original canopy probes, gestures and waterline in the
 // island tangent frame before publishing the world transform for rendering.
 if(!FlightFrame->GetRelativeTransform().Equals(FTransform::Identity))
    FlightFrame->SetRelativeTransform(FTransform::Identity);
 if(Measure){
    if(auto* pc=Cast<APlayerController>(GetController()))StudyFrames(pc);
    return;
 }
 if(!Composing){if(LQ::Active())LongqiTrees();GroundCover();}
 // Include free cameras, bookmarks and the replay paths; use the actual
 // end-of-frame lens instead of the dragon position or the previous view.
 ON_SCOPE_EXIT {RefreshSight();SetPilotClearance();ProjectFlight();UpdateHighSky();if(OrbitTest)MeasureOrbit();if(TransitReview)TransitReadout();if(ClimbReview)CheckClimb();if(EchoReview)InspectEcho();};
 if(CoastFilm){RecordCoast();return;}
 if(Probe){
    if(Frame==2)FParse::Value(FCommandLine::Get(),TEXT("Frames="),Interval);
    Interval=FMath::Clamp(Interval,24,600);
    if(Frame%Interval==Interval-5){
       FString path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Views")/FString::Printf(TEXT("Cape-%02d.png"),Index+1));
       FScreenshotRequest::RequestScreenshot(path,false,false);
    }
    if(Frame%Interval==0){
      if(Index+1>=Shots.Num()){UE_LOG(LogTemp,Display,TEXT("CAPE_COMPLETE %d"),Frame);FPlatformMisc::RequestExit(false);}
      else GotoView(Index+1);
    }
    return;
 }
 if(CrownTest){StudyCrown();return;}
 if(Passage){Tour();return;}
 if(VoyageTest){Voyage();return;}
 if(Spirit&&Spirit->Film){
    if(!Spirit->Frame)GotoView(Spirit->Shot==2?3:1);
    Spirit->FilmPass();
    return;
 }
 if(Spirit&&Spirit->Survey){
    if(!Spirit->Frame){
       static const int sky[]={1,1,1,2,1,3,6,0};
       if(Spirit->Shot<UE_ARRAY_COUNT(sky))GotoView(sky[Spirit->Shot]);
    }
    Spirit->Inspect();
    return;
 }
 auto* pc=Cast<APlayerController>(GetController());if(!pc)return;
#if !UE_BUILD_SHIPPING
 static const bool orbitLightCheck=FParse::Param(FCommandLine::Get(),TEXT("OrbitLightCheck"));
 if(orbitLightCheck&&Riding&&LQ::Active()&&Spirit){
    auto& d=*Spirit;
    auto key=[pc](FKey k,bool down){pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,down?IE_Pressed:IE_Released,down?1.f:0.f));};
    auto shoot=[](const TCHAR* name){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/name),false,false);};
    auto rise=[&](double h,double yaw,double pitch){d.Place(FVector(2370.,0.,h),yaw,pitch);d.Speed=d.Desired=64.;d.Cut(0);};
    if(Frame==19)shoot(TEXT("Orbit-Welcome.png"));
    if(Frame==23)rise(55999000.,18.,0.);
    if(Frame==27)key(EKeys::I,true);
    if(Frame==63)shoot(TEXT("Orbit-Disc.png"));
    if(Frame==67)key(EKeys::I,false);
    if(Frame==91)key(EKeys::U,true);
    if(Frame==135)shoot(TEXT("Orbit-Light.png"));
    if(Frame==148){key(EKeys::U,false);SkySeconds=550.;rise(5200000.,18.,0.);}
    if(Frame==153)key(EKeys::M,true);
    if(Frame==215)shoot(TEXT("Orbit-Moon.png"));
    if(Frame==218){key(EKeys::M,false);d.MoonFocus=0.;rise(522000.,-28.,-5.);}
    if(Frame==246)shoot(TEXT("Orbit-Coast.png"));
    if(Frame==252)rise(3910000.,8.,77.);
    if(Frame==254)key(EKeys::RightMouseButton,true);
    if(Frame==255){d.FreePitch=68.;d.FreeYaw=18.;}
    if(Frame==271)shoot(TEXT("Orbit-Opening.png"));
    if(Frame==343)shoot(TEXT("Orbit-Wide.png"));
    if(Frame==345)key(EKeys::RightMouseButton,false);
 }
 static const bool senseCheck=FParse::Param(FCommandLine::Get(),TEXT("SenseCheck"));
 if(senseCheck&&Riding&&LQ::Active()&&Spirit){
    auto& d=*Spirit;
    auto press=[pc](FKey k,bool down){pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,down?IE_Pressed:IE_Released,down?1.f:0.f));};
    auto shoot=[](const TCHAR* name){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/name),false,false);};
    auto rise=[&](double h){d.Place(FVector(2370.,0.,h),18.,0.);d.Speed=d.Desired=64.;d.Cut(0);};
    // -Trail=10 -SenseCheck. Steer diagonally through both crossings.
    if(Frame==9)d.Aim(32.,-14.,1./30.);
    if(Frame==28)d.Aim(228.,-138.,1./30.);
    if(Frame==39)d.Aim(48.,-24.,1./30.);
    if(Frame==77)d.Aim(-295.,322.,1./30.);
    if(Frame==85)d.Aim(-48.,21.,1./30.);
    if(Frame==137)LongqiStop(10);
    if(Frame==153)d.Aim(550.,-35.,1./30.);
    if(Frame==202)rise(53000.);
    if(Frame==221)rise(100000.);
    if(Frame==241)rise(55999000.);
    if(Frame==244)press(EKeys::I,true);
    if(Frame==290)shoot(TEXT("Sense-Planet.png"));
    if(Frame==296)press(EKeys::I,false);
    if(Frame==329)press(EKeys::U,true);
    if(Frame==389)shoot(TEXT("Sense-Sun.png"));
    if(Frame==392){press(EKeys::U,false);SkySeconds=550.;rise(5200000.);}
    if(Frame==396)press(EKeys::M,true);
    if(Frame==468)shoot(TEXT("Sense-Moon.png"));
    if(Frame==470)press(EKeys::M,false);
    if((Frame<137&&Frame%3==0)||Frame%10==0||Frame==28||Frame==77)
       UE_LOG(LogTemp,Display,TEXT("SENSE f=%d mode=%d glide=%d h=%.2f yaw=%.2f/%.2f pitch=%.2f/%.2f camera=%.2f,%.2f turn=%.1f whisker=%.4f,%.4f gain=%.5f home=%.2f moon=%.2f fov=%.1f"),
          Frame,int(d.Mode),int(d.Glide),d.Head.Z,d.Yaw,d.LookYaw,d.Tilt,d.LookPitch,Lens->GetComponentRotation().Yaw,Lens->GetComponentRotation().Pitch,d.TurnRate,d.Feelers[0].Lift,d.Feelers[1].Lift,d.AirGain,d.PlanetFocus,d.MoonFocus,Lens->FieldOfView);
 }
#endif
 if(TestKeys)ExerciseFlight(pc);
 if(EchoReview)EchoInputs(pc);
 if(!HasRiderView()&&FramePhoto(pc))return;
 if(TalonCheck){StudyTalons(pc);return;}
 if(FishStudy){StudyFish();return;}
 if(ReefCheck){StudyReef(pc);return;}
 if(GaleCheck){StudyGale(pc);return;}
 if(ArcCheck){StudyArc(pc);return;}
 if(HavenCheck){SurveyHavens(pc);return;}
 if(StormTest){TestStorm(pc);return;}
 if(FlowTest){CheckFlow(pc);return;}
 if(OrbitTest)OrbitInputs(pc);
 if(TransitReview)TransitInputs(pc);
 if(AscentTest)CheckAscent(pc);
 if(SkyRide)CheckAltitude(pc);
 if(ArcWitness)ExerciseArc(pc);
 if(HavenKeys)ExerciseRoosts(pc);
 if(KeyReef)ReefShortcuts(pc);
 if(ModeTest)CheckModes(pc);

 auto tap=[pc](FKey k){return pc->WasInputKeyJustPressed(k);};
 auto key=[pc](FKey k){return pc->IsInputKeyDown(k)?1.:0.;};
 auto mount=[this](){
    auto dir=Lens->GetComponentRotation();
    Spirit->Place(Lens->GetComponentLocation()*.01+FVector(0,0,6),dir.Yaw,FMath::Clamp(dir.Pitch,-51.,51.));
    if(Lens->GetComponentLocation().Z<100.*(LQ::Datum(Lens->GetComponentLocation()*.01)-1.)){
       Spirit->Travel(Eastern::ETravel::Dive);Spirit->Head.Z=Lens->GetComponentLocation().Z*.01;
       Spirit->SeekingDepth=false;Spirit->Swim=Spirit->Sub=1.;Spirit->Speed=10.;Spirit->Prime();
    }
    Spirit->Cut(0);
 };


 if(!HasRiderView()&&tap(EKeys::F)){
    Riding=!Riding;
    Loong->SetVisibility(Riding);
    Velocity=FVector::ZeroVector;
    if(!Riding){Spirit->Silence();Spirit->ClearSlip();Spirit->ResetBlade();Spirit->FireStorm(true);Spirit->QuietStorm();Spirit->HideStorm();}
    if(Riding){
       if(!Lens->GetComponentTransform().Equals(Dismount,.001))mount();
    }else{
       auto dir=Lens->GetComponentRotation();dir.Roll=0;
       Lens->SetWorldRotation(dir);Lens->SetFieldOfView(74.f);
       Dismount=Lens->GetComponentTransform();
    }
 }
 if(Riding&&LQ::Active()&&key(EKeys::LeftShift)){
    const FKey stations[]={EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10,EKeys::F11,EKeys::F12};
    for(int i=0;i<UE_ARRAY_COUNT(stations);i++)if(tap(stations[i]))LongqiStop(i);
 }
 if(Riding&&!LQ::Active()){
   if(key(EKeys::LeftShift)&&(tap(EKeys::F5)||tap(EKeys::F6)||tap(EKeys::F7))){
       GotoView(1);Spirit->Bookmark(tap(EKeys::F5)?11:tap(EKeys::F6)?12:13);
       Sun->GetOwner()->SetActorRotation(tap(EKeys::F7)?FRotator(-32.,285.,0.):FRotator(-31.,156.,0.));
   }
   if(key(EKeys::LeftShift)&&tap(EKeys::F8)){
      GotoView(1);Spirit->Bookmark(NextAbyss?19:18);NextAbyss=!NextAbyss;
   }
   FKey presets[]={EKeys::F1,EKeys::F2,EKeys::F3,EKeys::F4};
   if(key(EKeys::LeftShift))for(int i=0;i<4;i++)if(tap(presets[i])){GotoView(1);Spirit->Bookmark(i+1);}
 }
 if(Riding&&LQ::Active()&&key(EKeys::LeftAlt)){
    if(tap(EKeys::Hyphen))ParkStart(0);
    if(tap(EKeys::Equals))ParkStart(key(EKeys::LeftShift)?4:1);
 }
 FKey keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
 for(int i=0;i<FMath::Min(10,Shots.Num());i++)if(tap(keys[i])){
    if(Riding&&LQ::Active()&&Spirit&&Spirit->Head.Z<31900.&&key(EKeys::RightAlt)){
       IslandStart(i+1);continue;
    }
    if(Riding&&Spirit&&Spirit->Head.Z>31900.&&key(EKeys::LeftAlt)){
       auto& path=Spirit->SpacePath;
       path.Site=i==9?-1:i;path.Captured=false;
       UE_LOG(LogTemp,Display,TEXT("ORBIT_SITE %d"),path.Site);
       continue;
    }
    if(Riding&&LQ::Active()&&key(EKeys::LeftAlt)&&i<10&&Spirit->Head.Z<31900.){
       if(key(EKeys::LeftControl))IslandStart(i+1);else Trailhead(i);
       continue;
    }
    if(LQ::Active()&&key(EKeys::LeftShift)&&i+10<Shots.Num()){
       GotoView(i+10);if(Riding)mount();continue;
    }
    if(Riding&&key(EKeys::LeftShift)){
       GotoView(1);Spirit->Bookmark(i>=4?i+1:14+i);
       if(i==4||i==5)Sun->GetOwner()->SetActorRotation(FRotator(-27.,i==5?209.:179.,0.));
       continue;
    }
    GotoView(i);if(Riding)mount();
 }

 if(tap(EKeys::R)){
    GotoView(Riding?1:0);
    if(Riding){if(LQ::Active()){GotoView(0);Spirit->Place({-4950.,-1725.,1926.},18.,-10.);Spirit->LookPitch=0.;}else Spirit->Place({-315,12,134},13.5,2.2);Spirit->Cut(0);}
 }
 double az=key(EKeys::Right)-key(EKeys::Left),alt=key(EKeys::Up)-key(EKeys::Down);
 if(az!=0||alt!=0){
    auto dir=Sun->GetOwner()->GetActorRotation();
    dir.Yaw+=az*22.*FMath::Min(.06f,Dt);
    dir.Pitch=FMath::Clamp(dir.Pitch-alt*11.*FMath::Min(.06f,Dt),-77.,-4.);
    Sun->GetOwner()->SetActorRotation(dir);
 }
 if(tap(EKeys::Escape))UKismetSystemLibrary::QuitGame(this,pc,EQuitPreference::Quit,false);
 if(tap(EKeys::F9))FScreenshotRequest::RequestScreenshot(false);
 if(Riding){
   Spirit->Tick(pc,(ModeTest||HavenKeys||ArcWitness||SkyRide||KeyReef||AscentTest||OrbitTest||ClimbReview||TransitReview||EchoReview)?(1./30.):Dt);
   if(ArcWitness)WitnessArc();
   MountAfterFlight();
   Waterline();return;
 }
 if(tap(EKeys::MouseScrollUp))Speed=FMath::Min(1150.,Speed*1.46);
 if(tap(EKeys::MouseScrollDown))Speed=FMath::Max(.95,Speed/1.46);
 float a=0,b=0;pc->GetInputMouseDelta(a,b);auto look=Lens->GetComponentRotation();
 look.Yaw+=a*.135;look.Pitch=FMath::Clamp(look.Pitch+b*.135,-88.,88.);
 const FVector drift=look.Vector()*(key(EKeys::W)-key(EKeys::S))+FRotationMatrix(look).GetUnitAxis(EAxis::Y)*(key(EKeys::D)-key(EKeys::A))+FVector::UpVector*(key(EKeys::E)-key(EKeys::Q));
 auto target=drift.GetSafeNormal()*Speed*(key(EKeys::LeftShift)?5.:key(EKeys::LeftControl)?.17:1.);
 double dt=FMath::Min(.07f,Dt);
 Velocity=FMath::Lerp(Velocity,target,1.-FMath::Exp(-7.*dt));
 FVector p=Lens->GetComponentLocation()*.01+Velocity*dt;
 p.X=FMath::Clamp(p.X,2370.-Cape::Limit,2370.+Cape::Limit);p.Y=FMath::Clamp(p.Y,-Cape::Limit,Cape::Limit);
 bool descend=Submerged||key(EKeys::Q)>0;
 if(LQ::Active()&&LQ::Grotto::Under(p))p=LQ::Grotto::Constrain(p,1.65);
 const double floorZ=Spirit?Spirit->LensFloor(p):double(Height(p.X,p.Y));
 p.Z=FMath::Clamp(p.Z,FMath::Max(descend?(LQ::Active()?-2200.:-320.):LQ::Datum(p)+1.32,floorZ+1.85),Cape::SurveyCeiling);
 p.Z=Cape::FSeaSpan::Clear(p,floorZ,1.1);
 Lens->SetWorldLocationAndRotation(p*100.,look);Waterline();
}
void AExplorer::ExerciseFlight(APlayerController* pc){
 auto send=[&](FKey key,bool down){
   pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,down?IE_Pressed:IE_Released,down?1.f:0.f));
 };
 auto press=[&](FKey k,int start,int stop){
    if(Frame==start)send(k,true);
    if(Frame==stop)send(k,false);
 };
 press(EKeys::D,14,47);
 press(EKeys::LeftShift,14,47);
 press(EKeys::C,48,50);
 press(EKeys::P,58,60);
 press(EKeys::C,63,65);
 press(EKeys::C,69,71);
 press(EKeys::P,76,78);
 press(EKeys::F,81,83);
 press(EKeys::F,95,97);
 press(EKeys::Two,106,108);
 press(EKeys::X,112,138);
 press(EKeys::R,144,146);
 press(EKeys::W,156,187);
 press(EKeys::E,156,178);
 press(EKeys::SpaceBar,191,193);
 bool ok=true;
 switch(Frame){
   case 46:ok=Spirit->Lean>6.&&Spirit->Speed>43.&&Spirit->Yaw>18.;break;
   case 55:ok=Spirit->View==1;break;
   case 62:ok=Spirit->Frozen;break;
   case 67:ok=Spirit->Frozen&&PhotoPreset==2;break;
   case 74:ok=Spirit->Frozen&&PhotoPreset==3;break;
   case 80:ok=!Spirit->Frozen;break;
   case 88:ok=!Riding&&!Loong->IsVisible();break;
   case 102:ok=Riding&&Loong->IsVisible();break;
   case 141:ok=Index==1&&Spirit->Head.Z>4.7&&Spirit->Head.Z<13.;break;
   case 152:ok=Spirit->View==0&&Spirit->Speed==34.&&Spirit->Yaw==13.5;break;
   case 186:ok=Spirit->Desired>35.&&Spirit->Tilt>4.;break;
   case 198:ok=Spirit->LookPitch==0.;break;
   case 206:
      UE_LOG(LogTemp,Display,TEXT("FLIGHT_INPUT_END failed=%d"),BadKeys);
      FPlatformMisc::RequestExit(false);
      return;
   default:return;
 }
 if(!ok)++BadKeys;
 UE_LOG(LogTemp,Display,TEXT("FLIGHT_KEY %d ok=%d view=%d flight=%d alt=%.2f yaw=%.2f speed=%.1f"),Frame,int(ok),Spirit->View,int(Riding),Spirit->Head.Z,Spirit->Yaw,Spirit->Speed);
}
void AExplorer::Voyage(){
 using namespace Eastern;
 auto& d=*Spirit;
 const int shot=d.Shot;
 constexpr int count=10;
 if(shot>=count)return;
 if(d.Frame==0){
   GotoView(1);
   if(shot<4)d.Bookmark(shot+1);
   if(shot==3)for(int i=0;i<238;i++)d.Integrate(FControls{},1./60.);
   if(shot==4){d.Bookmark(3);d.Cut(2);d.Elevation=2;}
   if(shot==5){d.Bookmark(3);d.Cut(3);d.Elevation=-14;}
   if(shot==6){d.Bookmark(2);d.Cut(1);d.Zoom=.86;}
   if(shot==7){d.Place({-502,115,1128},-14,-61);d.Cut(0);}
   if(shot==8){d.Place({-211,-15,129},73,0);d.Cut(2);}
   if(shot==9){d.Place({-105,27,162},62,0);d.Cut(3);d.Zoom=1.18;d.Elevation=6.;}
 }
 FControls c;
 if(shot==8&&d.Frame==0)d.Request(EGesture::Return,1.);
 if(shot==9&&d.Frame==13)d.Request(EGesture::Call,1.);
 if(shot==3&&d.Frame==20)d.Request(EGesture::Look,1.);
 if(shot==6)c.Steer=.56;
 
 d.Integrate(c,1./60.);d.Pose();d.Camera(1./60.,d.Frame==0);Waterline();
 if(++d.Frame==58){
   FString name=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Voyage")/FString::Printf(TEXT("Run-%02d.png"),shot+1));
   FScreenshotRequest::RequestScreenshot(name,false,false);
   UE_LOG(LogTemp,Display,TEXT("VOYAGE_STEP %d mode=%d head=%s lens=%s under=%d"),shot+1,int(d.Mode),*d.Head.ToString(),*(Lens->GetComponentLocation()*.01).ToString(),int(Submerged));
 }
 if(d.Frame>=64){
   d.Frame=0;
   if(++d.Shot>=count){
      UE_LOG(LogTemp,Display,TEXT("VOYAGE_DONE %d"),count);
      FPlatformMisc::RequestExit(false);
   }
 }
}


void AExplorer::CheckModes(APlayerController* pc){
 auto press=[&](FKey k,int start,int stop){
    auto send=[&](EInputEvent e){pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,e,e==IE_Pressed?1.f:0.f));};
    if(Frame==start)send(IE_Pressed);
    if(Frame==stop)send(IE_Released);
 };
 auto preset=[&](FKey k,int at){press(EKeys::LeftShift,at,at+2);press(k,at,at+2);};
 preset(EKeys::F1,10);
 preset(EKeys::F2,32);
 press(EKeys::F3,56,58);
 press(EKeys::F2,140,142);
 press(EKeys::B,235,237);
 press(EKeys::B,265,267);
 press(EKeys::SpaceBar,318,320);
 press(EKeys::LeftShift,361,365);press(EKeys::Z,362,364);
 press(EKeys::F4,455,457);
 preset(EKeys::F4,523);
 press(EKeys::R,560,562);
 press(EKeys::W,867,885);
 press(EKeys::V,947,949);
 preset(EKeys::F3,1068);
 press(EKeys::SpaceBar,1091,1093);
 preset(EKeys::F2,1146);
 press(EKeys::D,1152,1188);
 press(EKeys::R,1206,1208);
 if(Frame==1220)pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,360.f,1));
 press(EKeys::RightBracket,1257,1259);
 press(EKeys::LeftBracket,1264,1266);
 press(EKeys::Z,1270,1272);
 press(EKeys::D,1306,1314);
 press(EKeys::Two,1350,1352);
 press(EKeys::R,1435,1437);
 press(EKeys::LeftControl,1445,1560);
 press(EKeys::SpaceBar,1572,1574);
 press(EKeys::G,1357,1359);
 if(Frame==66||Frame==87||Frame==141||Frame==181||Frame==209||Frame==226||Frame==296||Frame==441||Frame==886||Frame==980){
   FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Crossings")/FString::Printf(TEXT("Move-%04d.png"),Frame));
   FScreenshotRequest::RequestScreenshot(file,false,false);
 }
 // Four taps before the previous poses have recovered.
 preset(EKeys::F4,1610);
 press(EKeys::J,1710,1712);
 press(EKeys::H,1716,1718);
 press(EKeys::K,1720,1722);
 press(EKeys::L,1726,1728);
 press(EKeys::R,1860,1862);
 press(EKeys::A,1868,1871);
 press(EKeys::J,1868,1870);
 press(EKeys::V,1876,1878);
 preset(EKeys::F3,2010);
 press(EKeys::K,2024,2026);
 press(EKeys::L,2029,2031);
 preset(EKeys::F1,2150);
 press(EKeys::H,2162,2164);
 press(EKeys::K,2166,2168);
 press(EKeys::LeftControl,2170,2194);
 press(EKeys::K,2222,2224);
 press(EKeys::L,2231,2233);
 if(Frame==1731||Frame==1748||Frame==1773||Frame==1796||Frame==1845||
    Frame==1899||Frame==2056||Frame==2073||Frame==2240||Frame==2266){
   FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Crossings")/FString::Printf(TEXT("Chain-%04d.png"),Frame));
   FScreenshotRequest::RequestScreenshot(file,false,false);
 }
 auto& d=*Spirit;
 auto& a=d.Act;
 using G=Eastern::EGesture;
 if(Frame>1610){
   if(a.Started!=LastStart&&a.Started>0){
     UE_LOG(LogTemp,Display,TEXT("GESTURE frame=%d cue=%d left=%d z=%.2f"),Frame,int(a.Last),a.Queued,d.Head.Z);
   }
   LastStart=a.Started;
   double angle=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(PriorSkull|d.Joints[0].F,-1.,1.)));
   if(Frame>1614&&Frame!=1862&&Frame!=2012&&Frame!=2152&&Frame!=1861&&Frame!=2011&&Frame!=2151)
      PeakStep=FMath::Max(PeakStep,angle);
   PriorSkull=d.Joints[0].F;
   double length=0.;
   for(int i=1;i<d.Joints.Num();i++){
      length+=FVector::Dist(d.Joints[i].P,d.Joints[i-1].P);
      if(i>=8){
        double k=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(d.Joints[i].F|d.Joints[i-8].F,-1.,1.)));
        if(k>PeakArc){PeakArc=k;PeakJoint=i;PeakFrame=Frame;}
      }
   }
   MinSpine=FMath::Min(MinSpine,length);
   PeakJaw=FMath::Max(PeakJaw,a.Jaw);
   PeakLook=FMath::Max(PeakLook,FMath::Abs(a.PoseYaw));
   PeakSpin=FMath::Max(PeakSpin,FMath::Abs(a.Live.Roll-a.Read(.97).Roll));
 }

 FVector arm=Lens->GetComponentLocation()*.01-d.Head;
 if(Frame>=46&&Frame<=315){
   MaxHeadStep=FMath::Max(MaxHeadStep,FVector::Dist(d.Head,PriorHead));
   MaxBoomStep=FMath::Max(MaxBoomStep,FVector::Dist(arm,PriorArm));
   MaxEyeStep=FMath::Max(MaxEyeStep,FVector::Dist(arm+d.Head,PriorArm+PriorHead));
   if(Submerged!=LastUnder)++SurfaceChanges;
 }
 LastUnder=Submerged;PriorHead=d.Head;PriorArm=arm;
 if(Frame==800){HoldPoint=d.Head;HoldBearing=d.Yaw;}
 if(Frame>800&&Frame<867){
    MaxDrift=FMath::Max(MaxDrift,FVector::Dist(d.Head,HoldPoint));
    MaxYawDrift=FMath::Max(MaxYawDrift,FMath::Abs(d.Yaw-HoldBearing));
 }
 if(Frame>=567&&Frame<=1066){
   double length=0.,largest=0.;
   for(int i=1;i<d.Joints.Num();++i){
      double step=(d.Joints[i].P-d.Joints[i-1].P).Size();
      length+=step;largest=FMath::Max(step,largest);
      if(i>7)MaxBend=FMath::Max(MaxBend,FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(d.Joints[i].F|d.Joints[i-8].F,-1.,1.))));
   }
   const double yaw=Lens->GetComponentRotation().Yaw;
   const double delta=FMath::Abs(FMath::UnwindDegrees(yaw-PreviousBearing));
   if(Frame>567&&Frame<944)MaxCameraStep=FMath::Max(MaxCameraStep,delta);
   PreviousBearing=yaw;
   MaxStretch=FMath::Max(MaxStretch,largest);
   MinLength=FMath::Min(MinLength,length);
   if(Frame==975){
      double head=FMath::UnwindDegrees(d.Joints[0].F.Rotation().Yaw-d.Yaw);
      double tail=FMath::UnwindDegrees(d.Joints[d.Links*3/4].F.Rotation().Yaw-d.Yaw);
      UE_LOG(LogTemp,Display,TEXT("ARTICULATION head_vs_course=%.1f rear_vs_course=%.1f"),head,tail);
   }
 }
 using M=Eastern::ETravel;
 bool ok=true;
 switch(Frame){
  case 28:ok=d.Mode==M::Walk&&d.Foot>.92;break;
  case 49:ok=d.Mode==M::Swim&&d.Head.Z<1.7;break;
  case 62:ok=d.Mode==M::Dive&&d.Head.Z>-.55&&!Submerged;break;
  case 130:ok=d.Mode==M::Dive&&Submerged&&d.Head.Z<-6.;break;
  case 145:ok=d.Mode==M::Swim&&Submerged&&d.Head.Z<-5.;break;
  case 226:ok=d.Mode==M::Swim&&!Submerged&&d.Head.Z>.72;break;
  case 263:ok=d.Mode==M::Dive&&Submerged;break;
  case 311:
   UE_LOG(LogTemp,Display,TEXT("WATER_TRACK head_step=%.4f boom_step=%.4f eye_step=%.4f crossings=%d"),MaxHeadStep,MaxBoomStep,MaxEyeStep,SurfaceChanges);
   ok=d.Mode==M::Swim&&!Submerged&&MaxHeadStep<.59&&MaxBoomStep<.32&&MaxEyeStep<.75&&SurfaceChanges==4;break;
  case 354:ok=d.Mode==M::Air&&d.Head.Z>7.&&d.Head.Z<12.;break;
  case 445:ok=d.Mode==M::Coil&&d.Tuck>.99&&d.Speed<.01&&FMath::Abs(d.TurnRate)<.01;break;
  case 481:ok=d.Mode==M::Air&&d.Speed>20.;break;
  case 546:ok=d.Mode==M::Coil;break;
  case 697:ok=d.Mode==M::Air;break;
  case 720:ok=d.Mode==M::Coil&&d.Automatic;break;
  case 858:{
    double width=0.,height=0.;
    for(auto& j:d.Joints){width=FMath::Max(width,j.P.Size2D());height=FMath::Max(height,-j.P.Z);}
    UE_LOG(LogTemp,Display,TEXT("REST drift=%.5f yaw_drift=%.5f radius=%.3f height=%.3f speed=%.3f"),MaxDrift,MaxYawDrift,width,height,d.Speed);
    ok=d.Mode==M::Coil&&MaxDrift<.02&&MaxYawDrift<.01&&d.Speed<.01&&width<11.&&height>10.;break;
  }
  case 876:ok=d.Mode==M::Air&&!d.Automatic&&d.CamBlend>.45&&d.CamBlend<1.&&d.Unfurl>39.;break;
  case 938:ok=d.Mode==M::Air&&d.Speed>32.&&d.CamBlend<.001&&d.Unfurl<.5;break;
  case 975:ok=d.TurningBack&&FMath::Abs(d.Gaze)>4.;break;
  case 1056:ok=!d.TurningBack&&FMath::Abs(d.Yaw-d.ReturnYaw)<5.;break;
  case 1097:ok=d.Glide==1&&d.Mode==M::Dive&&d.Head.Z<-9.&&d.Head.Z>-11.;break;
  case 1145:ok=d.Mode==M::Air&&d.Head.Z>1.2&&d.Head.Z<4.&&d.Glide==1&&!Submerged;break;
  case 1184:ok=d.Mode==M::Swim&&d.TurnRate>27.;break;
  case 1232:
    UE_LOG(LogTemp,Display,TEXT("DAMPED_TURN t=0.37 angle=%.3f rate=%.3f"),d.Yaw-13.5,d.TurnRate);
    ok=d.Yaw>22.5&&d.Yaw<33.5&&d.TurnRate>50.&&d.TurnRate<69.;break;
  case 1255:
    UE_LOG(LogTemp,Display,TEXT("MOUSE raw=360 turn=%.3f scale=%.2f"),d.Yaw-13.5,d.SteerGain);
    ok=FMath::Abs(d.Yaw-13.5-40.32)<1.;break;
  case 1262:ok=d.SteerGain>1.2;break;
  case 1300:ok=d.Mode==M::Coil&&d.CoilSide<0&&d.SteerGain<1.01;break;
  case 1347:ok=d.Mode==M::Air;break;
  case 1429:ok=d.Surface();break;
  case 1555:ok=d.Mode==M::Coil&&d.Automatic&&d.Speed<.01;break;
  case 1569:ok=d.Mode==M::Coil;break;
  case 1597:ok=d.Mode==M::Air&&d.Speed>17.;break;
  case 1722:ok=a.Last==G::Look&&a.Queued==2&&d.Mode==M::Coil;break;
  case 1749:ok=a.Last==G::Call&&a.Jaw>.58&&d.Mode==M::Coil;break;
  case 1759:ok=a.Last==G::Leap&&!a.Pushed&&d.Mode==M::Coil;break;
  case 1772:ok=d.Mode==M::Air&&a.Pushed&&d.Unfurl>34.;break;
  case 1798:ok=a.Last==G::Roll&&a.Live.Roll>95.&&a.Read(.97).Roll<3.&&a.Started==4;break;
  case 1849:ok=FMath::Abs(a.Read(.97).Roll-360.)<.1&&a.Queued==0;break;
  case 1887:ok=d.TurningBack&&d.ReturnYaw<0&&a.PoseYaw< -15.;break;
  case 1989:ok=!d.TurningBack&&FMath::Abs(d.ReturnYaw-d.Yaw)<5.;break;
  case 2030:ok=d.Mode==M::Dive&&!a.Pushed&&Submerged;break;
  case 2077:ok=d.Mode==M::Air&&d.Head.Z>3.2&&a.Last==G::Roll;break;
  case 2145:ok=a.Read(.97).Roll>359.;break;
  case 2210:ok=a.Queued==0&&a.Started==1&&d.Mode==M::Walk;break;
  case 2230:ok=d.Mode==M::Walk&&!a.Pushed&&a.Crouch>.58;break;
  case 2250:ok=d.Mode==M::Air&&a.Last==G::Roll&&d.Head.Z>7.;break;
  case 2322:
    UE_LOG(LogTemp,Display,TEXT("PERFORMANCE look=%.2f jaw=%.3f spin_lag=%.2f skull_step=%.2f max_arc=%.2f at=%d joint=%d min_spine=%.3f"),PeakLook,PeakJaw,PeakSpin,PeakStep,PeakArc,PeakFrame,PeakJoint,MinSpine);
    ok=PeakLook>51.&&PeakJaw>.75&&PeakSpin>270.&&PeakStep<15.&&MinSpine>d.Length-.15&&PeakArc<40.;break;
  case 2325:
    UE_LOG(LogTemp,Display,TEXT("ARC_STATS min_length=%.3f largest_link=%.4f max_idle_camera_delta=%.2f max_bend_per_m=%.2f"),MinLength,MaxStretch,MaxCameraStep,MaxBend);
    UE_LOG(LogTemp,Display,TEXT("TRANSIT_COMPLETE failed=%d"),BadKeys);
    FPlatformMisc::RequestExit(false);return;
  default:return;
 }
 if(!ok)BadKeys++;
 UE_LOG(LogTemp,Display,TEXT("TRANSIT_STEP %d ok=%d mode=%d z=%.2f under=%d speed=%.2f yaw=%.2f rate=%.1f gaze=%.1f"),Frame,int(ok),int(d.Mode),d.Head.Z,int(Submerged),d.Speed,d.Yaw,d.TurnRate,d.Gaze);
}

void AExplorer::Tour(){
 static constexpr int duration[]={152,140,100,133,165};
 using namespace Eastern;
 auto& d=*Spirit;
 int shot=d.Shot;
 if(shot>=UE_ARRAY_COUNT(duration))return;
 if(!d.Frame){
   GotoView(1);
   if(shot==0){d.Bookmark(4);for(int j=0;j<103;j++)d.Integrate(FControls{},1./30.);d.Orbit=-15.;d.Zoom=1.04;}
   if(shot==1){d.Place({-206,-34,198},80,0);d.Cut(2);d.Zoom=1.04;}
   if(shot==2){d.Place({-105,27,162},62,0);d.Cut(3);d.Zoom=1.26;d.Elevation=6.;}
   if(shot==3){d.Bookmark(1);d.Orbit=-11.;d.Elevation=7.;}
   if(shot==4){d.Place({217.,21.,5.},1);d.Travel(ETravel::Swim);d.Swim=1.;d.Head.Z=1.2;d.Speed=11.;d.Cut(0);d.Prime();}
 }
 FControls c;
 auto cue=[&](int t,EGesture move,double side=1.){if(d.Frame==t)d.Request(move,side);};
 if(shot==0){cue(27,EGesture::Look);cue(45,EGesture::Call);cue(89,EGesture::Leap);cue(103,EGesture::Roll);}
 if(shot==1){cue(31,EGesture::Look);cue(39,EGesture::Return);}
 if(shot==2){cue(24,EGesture::Call);cue(76,EGesture::Look);}
 if(shot==3){cue(54,EGesture::Leap);cue(66,EGesture::Roll,-1.);}
 if(shot==4){if(d.Frame==29)d.WaterRequest(true);cue(87,EGesture::Leap);cue(96,EGesture::Roll);}
 d.Integrate(c,1./30.);d.Pose();d.Camera(1./30.,d.Frame==0);Waterline();
 if(d.Frame>=19){
    FString path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Passage")/FString::Printf(TEXT("Cut-%04d.png"),d.Captures++));
    FScreenshotRequest::RequestScreenshot(path,false,false);
 }
 if(++d.Frame>=duration[shot]+19){
    UE_LOG(LogTemp,Display,TEXT("PASSAGE_CUT %d frames=%d"),shot,d.Captures);
    d.Frame=0;
    if(++d.Shot>=UE_ARRAY_COUNT(duration))FPlatformMisc::RequestExit(false);
 }
}

// Exercise the real PlayerInput axis path and the game camera at a fixed dt.
// Only the detail shot uses a separate camera, following the right forepaw.
void AExplorer::CheckFlow(APlayerController* pc){
 using namespace Eastern;
 auto& d=*Spirit;
 const int shot=d.Shot,t=d.Frame;
 constexpr int frames[]={352,175,103,165,165,190};
 const int total=FlowFilm?5:6;
 constexpr int warm=25;
 if(shot>=total)return;
 if(!t){
    GotoView(1);
    if(shot==0){d.Place({143,21,9.3},1.,0.);d.Speed=d.Desired=20.;d.Cut(0);}
    if(shot==1){d.Bookmark(4);for(int n=0;n<65;++n)d.Integrate({},1./30.);d.Zoom=.89;}
    if(shot==2){d.Place({-165,-10,147},47.,0);d.Cut(3);}
    if(shot==3){d.Place({-145,-64,153},62.,0);d.Cut(2);d.Zoom=1.06;}
    if(shot==4||shot==5){d.Bookmark(2);if(shot==4){d.Cut(2);d.Zoom=1.1;}}
 }
 auto axis=[&](FKey k,float value){pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Axis,value,1));};
 if(shot==0){
    if(t==12)axis(EKeys::MouseY,-18.f);
    if(t>=45&&t<50)axis(EKeys::MouseY,-34.f);
    if(t>=232&&t<237)axis(EKeys::MouseY,34.f);
 }
 if(shot==1&&t==163)axis(EKeys::MouseX,256.f);
 if(shot==2&&t==43)d.Request(EGesture::Call,1.);
 if(shot==3&&t>=41&&t<49)axis(EKeys::MouseX,142.f);
 if(shot==4&&t>=48&&t<=52)axis(EKeys::MouseY,32.f);
 if(shot==5){
    auto key=[&](FKey k,int first,int last){
       if(t==first)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Pressed,1.f));
       if(t==last)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Released,0.f));
    };
    key(EKeys::RightMouseButton,12,21);
    if(t==16||t==48)axis(EKeys::MouseY,-190.f);
    if(t==34)axis(EKeys::MouseY,-53.f);
    if(t==123)axis(EKeys::MouseY,173.f);
    key(EKeys::C,152,155);
 }
 d.Tick(pc,1./30.);
 if(shot==2){
    FVector target=FVector::ZeroVector;
    int count=0;
    for(int i=0;i<d.Scales.Bind.Num();i++){
       int id=d.Scales.Bind[i].Control;
       if(id>=13&&id<18){target+=d.Scales.Position[i];++count;}
    }
    if(count){
       target=target*(.01/count)+d.Head+FVector(0,0,.054);
       auto& joint=d.Joints[52];
       auto eye=target+joint.R*4.05+joint.F*(2.75-.013*t)+joint.U*(1.84-.009*t);
       Lens->SetWorldLocationAndRotation(eye*100.,(target-eye).Rotation());
       Lens->SetFieldOfView(48.f);
    }else ++BadKeys;
 }
 Waterline();
 if(shot==0){
    constexpr int markers[]={0,52,244,int(FCloudDragon::Hind*8),FCloudDragon::Links-20};
    for(int i=0;i<5;i++){
       double height=d.Head.Z+d.Joints[markers[i]].P.Z;
       if(!WaterDown[i]&&height<0.)WaterDown[i]=t;
       if(WaterDown[i]&&!WaterUp[i]&&height>0.)WaterUp[i]=t;
       if(t==frames[0]+warm-1&&(!WaterDown[i]||!WaterUp[i]||WaterUp[i]<=WaterDown[i]||
           (i&&(WaterUp[i]<=WaterUp[i-1]||WaterDown[i]<=WaterDown[i-1]))))++BadKeys;
    }
    FVector eye=Lens->GetComponentLocation()*.01;
    if(t>1){
       MaxHeadStep=FMath::Max(MaxHeadStep,FVector::Dist(d.Head,PriorHead));
       MaxEyeStep=FMath::Max(MaxEyeStep,FVector::Dist(eye,PriorArm));
       MaxPitchStep=FMath::Max(MaxPitchStep,FMath::Abs(Lens->GetComponentRotation().Pitch-PrevPitch));
       if(Submerged!=LastUnder)++SurfaceChanges;
       if(FMath::Abs(d.Head.Z)<4.)HeadRise=FMath::Max(HeadRise,FMath::Abs(d.Head.Z-PriorHead.Z));
    }
    PriorHead=d.Head;PriorArm=eye;PrevPitch=Lens->GetComponentRotation().Pitch;LastUnder=Submerged;
    if((t==42&&(d.Glide||d.Mode!=ETravel::Air))||(t==52&&d.Glide!=-1)||
       (t==186&&(!Submerged||d.Mode!=ETravel::Dive))||(t==239&&d.Glide!=1)||
       (t==348&&(d.Mode!=ETravel::Air||Submerged))||d.Act.Started!=0)++BadKeys;
    if(t%30==0||t==52||t==239)UE_LOG(LogTemp,Display,TEXT("SWIPE t=%d z=%.2f eye=%.2f speed=%.2f glide=%d bed=%.2f"),t,d.Head.Z,eye.Z,d.Speed,d.Glide,Cape::Height(d.Head.X,d.Head.Y));
    if(t==frames[0]+warm-1){
       UE_LOG(LogTemp,Display,TEXT("CHAIN in=%d,%d,%d,%d,%d out=%d,%d,%d,%d,%d crossings=%d dz=%.3f head=%.3f eye=%.3f pitch=%.3f"),
          WaterDown[0],WaterDown[1],WaterDown[2],WaterDown[3],WaterDown[4],WaterUp[0],WaterUp[1],WaterUp[2],WaterUp[3],WaterUp[4],
          SurfaceChanges,HeadRise,MaxHeadStep,MaxEyeStep,MaxPitchStep);
       if(SurfaceChanges!=2||HeadRise>.48||MaxPitchStep>3.||MaxHeadStep>1.16||MaxEyeStep>1.36)++BadKeys;
    }
 }
 if(shot==1&&t==133&&(FMath::Abs(d.Act.Live.Paw)<.4||d.Mode!=ETravel::Coil))++BadKeys;
 if(shot==3&&t==136&&(d.Yaw<181.||d.Yaw>192.))++BadKeys;
 if(shot==4){
    // Preserve the original 56 m dragon's checkpoint (52.5 m down its
    // spine). The current 74 m dragon also has to lift its actual rear.
    constexpr int station=448-28;
    static_assert(station<=FCloudDragon::Links-28);
    const double aft=d.Head.Z+d.Joints[station].P.Z;
    const double rear=d.Head.Z+d.Joints[d.Links-28].P.Z;
    if(t==66||t==95||t==147||t==187||(t>=148&&t%5==0))
       UE_LOG(LogTemp,Display,TEXT("SURFACE_EXIT t=%d z=%.2f rear=%.2f at52=%.2f path70=%.2f"),
          t,d.Head.Z,rear,aft,d.Follow(d.Length-3.5).P.Z);
    if((t==66&&(d.Head.Z<2.||rear>1.7))||(t==95&&(d.Head.Z<8.||rear>1.7))||
       (t==147&&(aft<5.||rear>=aft))||(t==187&&(rear<5.||aft<5.)))++BadKeys;
 }
 if(shot==5){
    if(t==41&&(d.Mode!=ETravel::Swim||d.Glide))++BadKeys;
    if(t==56&&d.Glide!=-1)++BadKeys;
    if(t==121&&(d.Mode!=ETravel::Dive||!Submerged))++BadKeys;
    if(t==127&&d.Glide!=1)++BadKeys;
    if(t==160&&(d.View!=1||d.ViewEase<.45))++BadKeys;
    if(t==202&&(d.Mode!=ETravel::Air||d.ViewEase>.01))++BadKeys;
    if(t==41||t==56||t==121||t==160||t==202)UE_LOG(LogTemp,Display,TEXT("SURFACE_INPUT t=%d z=%.2f bed=%.2f mode=%d glide=%d view=%d ease=%.2f bad=%d"),t,d.Head.Z,Cape::Height(d.Head.X,d.Head.Y),int(d.Mode),d.Glide,d.View,d.ViewEase,BadKeys);
 }
 bool sample=shot==0?(t==36||t==64||t==82||t==112||t==167||t==244||t==268||t==297||t==332):
        shot==1?(t==48||t==132||t==185):shot==2?(t==37||t==64||t==94):shot==3?(t==58||t==99||t==136):shot==4&&(t==41||t==78||t==109||t==148);
 if(t>=warm&&(FlowFilm||sample)){
    FString folder=FlowFilm?TEXT("FlowReel"):TEXT("Flow");
    FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/folder/FString::Printf(TEXT("Flow-%04d.png"),FlowFilm?d.Captures:shot*1000+t));
    FScreenshotRequest::RequestScreenshot(file,false,false);++d.Captures;
 }
 if(++d.Frame==frames[shot]+warm){
    UE_LOG(LogTemp,Display,TEXT("FLOW_SHOT %d frames=%d failed=%d yaw=%.2f"),shot,d.Captures,BadKeys,d.Yaw);
    d.Frame=0;
    if(++d.Shot>=total){
       UE_LOG(LogTemp,Display,TEXT("FLOW_DONE failed=%d frames=%d"),BadKeys,d.Captures);
       FPlatformMisc::RequestExit(false);
    }
 }
}

void AExplorer::TestStorm(APlayerController* pc){
 using namespace Eastern;
 auto& d=*Spirit;
 int shot=d.Shot,t=d.Frame;
 constexpr int warm=21;
 const int total=StormFilm?3:6;
 constexpr int durations[]={365,365,365,158,158,375};
 if(shot>=total)return;
 if(t==0){
    GotoView(1);
    if(shot==0&&!StormFilm){
       ProbeStorm();
       if(FParse::Param(FCommandLine::Get(),TEXT("StormFast"))){
          UE_LOG(LogTemp,Display,TEXT("STORM_AUX_DONE bad=%d"),BadKeys);
          FPlatformMisc::RequestExit(false);return;
       }
    }
    // Keep the bearing test above the ridge now crossed by the longer dash.
    if(shot==0){d.Place({-315.,12.,934.},13.5,2.2);d.Cut(0);}
    if(shot==1){d.Place({-1420.,-935.,772.},85.,2.4);d.Cut(2);d.Zoom=1.04;}
    if(shot==2){d.Place({-1645.,-1380.,1460.},4.,0.);d.Gather(1.,false);d.Cut(0);for(int i=0;i<102;i++)d.Integrate({},1./30.);d.Zoom=.97;}
    if(shot==3){d.Bookmark(3);}
    if(shot==5){d.Bookmark(1);d.Cut(2);}
    if(shot==4){d.Place({-203.,14.,169.},12.,1.1);d.Cut(0);}
    MinLength=100.;StormExcess=StormVelocity=0.;
    StormSpan=StormInitial=StormDisplacement=StormError=StormSpin=StormLag=StormStep=StormCamera=0.;
 }
 auto press=[&](FKey key,int start,int stop){
    if(t==start)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Pressed,1.f));
    if(t==stop)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,IE_Released,0.f));
 };
 int down=shot==2?30:35,up=shot==0?108:shot==1?109:shot==2?105:shot==3?54:93;
 press(EKeys::T,down,up);
 if(shot==4)press(EKeys::LeftControl,74,85);
 // Recast just after the extended ground launch recovers.
 constexpr int recast=350;
 if(shot==5){press(EKeys::T,recast,recast+8);press(EKeys::LeftControl,recast+15,recast+19);}
 if(shot==0&&t>=52&&t<=58)pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,24.f,1));
 if(shot==0&&t>=58&&t<=63)pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,12.f,1));
 d.Tick(pc,1./30.);Waterline();
 const auto& s=d.Storm;
 bool visible=d.Arcs&&d.Arcs->IsVisible();
 if(t==down-2){
    StormInitial=FVector::Dist(d.Joints[0].P,d.Joints[d.Links-2].P);
    if(visible)++BadKeys;
 }
 if(t==down+12&&(!s.Held||!visible))++BadKeys;
 if((t==down+12||t==up+12||t==up+55)&&d.ThunderSound[0]&&d.ThunderSound[1]){
    UE_LOG(LogTemp,Display,TEXT("STORM_AUDIO shot=%d t=%d hold=%d pass=%d"),shot,t,int(d.ThunderSound[0]->IsPlaying()),int(d.ThunderSound[1]->IsPlaying()));
 }
 if(t==up-2&&shot!=4){
    StormSpan=FVector::Dist(d.Joints[0].P,d.Joints[d.Links-2].P);
    if(!s.Held||!visible)++BadKeys;
    if(shot<2&&(StormSpan>StormInitial*.83||d.Speed>.12))++BadKeys;
    if(shot==0&&(d.Yaw<30.||d.Tilt<7.))++BadKeys;
 }
 // Sample at the old one-second and cooldown marks too. The complete
 // run is measured at the first simulation frame back at cruise speed.
 if(shot!=4&&t>up&&(t==up+30||t==up+44||(s.Time>=s.End()&&s.Time<s.End()+1./30.))){
    const FVector length=d.Head-s.Launch;
    UE_LOG(LogTemp,Display,TEXT("STORM_METER shot=%d at=%.3f charge=%.3f peak=%.2f distance=%.2f projected=%.2f speed=%.2f off=%.3f"),shot,s.Time,s.Age,s.Peak,length.Size(),length|s.Axis,d.Speed,(length-s.Axis*(length|s.Axis)).Size());
    if(shot==0&&s.Time>=s.End()&&(length.Size()<4800.||s.Peak<679.||FMath::Abs(d.Speed-34.)>1.))++BadKeys;
 }
 if(t>up+1&&t<=up+30&&shot!=4){
    const FVector path=d.Head-s.Launch;
    StormDisplacement=FMath::Max(StormDisplacement,path|s.Axis);
    StormError=FMath::Max(StormError,(path-s.Axis*(path|s.Axis)).Size());
 }
 if(t>up&&t<=up+116&&shot!=4){
    StormSpin=FMath::Max(StormSpin,FMath::Abs(d.Act.Live.Roll));
    StormLag=FMath::Max(StormLag,FMath::Abs(d.Act.Live.Roll-d.Act.Read(.92).Roll));
 }
 auto end=d.Head+d.Joints[d.Links-8].P;
 double yaw=Lens->GetComponentRotation().Yaw;
 if(t>down){
    const double tailStep=FVector::Dist(end,StormTail);
    StormStep=FMath::Max(StormStep,tailStep);
    StormExcess=FMath::Max(StormExcess,tailStep-FMath::Max(d.Speed,StormVelocity)/30.);
    StormVelocity=d.Speed;
    StormCamera=FMath::Max(StormCamera,FMath::Abs(FMath::UnwindDegrees(yaw-PreviousBearing)));
    double len=0.;
    for(int i=1;i<d.Joints.Num();i++)len+=FVector::Dist(d.Joints[i].P,d.Joints[i-1].P);
    MinLength=FMath::Min(MinLength,len);
 }
 StormTail=end;PreviousBearing=yaw;
 if(t==up+11&&shot!=4&&(s.Held||s.Burst<.5||!visible))++BadKeys;
 if(t==up+(shot==3||shot==4?59:shot==5?249:254)){
    if(visible||s.Held||FMath::Abs(Lens->GetComponentRotation().Roll)>6.)++BadKeys;
    if(shot<4&&(StormSpin<359.||StormLag<180.||s.Peak<(shot==3?33.:130.)||StormDisplacement<(shot==3?20.:90.)))++BadKeys;
    if(shot<3&&(StormSpin<719.||StormError>3.||s.Power<.999||s.Peak<679.||StormDisplacement<550.))++BadKeys;
    if(shot==5&&(s.Peak<130.||StormSpin<359.||d.Mode!=ETravel::Air))++BadKeys;
    if(shot==4&&(s.Peak>0.||d.Act.HasSpin||!s.Cancelled))++BadKeys;
    if(StormExcess>5.9||s.Busy()||s.Burst>.001)++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("STORM_RANGE shot=%d excess=%.3f peak=%.2f recovered=%.2f"),shot,StormExcess,s.Peak,d.Speed);
    UE_LOG(LogTemp,Display,TEXT("STORM_RUN %d span=%.2f to=%.2f power=%.2f peak=%.2f distance=%.2f off=%.3f spin=%.1f lag=%.1f cam=%.2f tail_step=%.3f length=%.3f bad=%d"),
       shot,StormInitial,StormSpan,s.Power,s.Peak,StormDisplacement,StormError,StormSpin,StormLag,StormCamera,StormStep,MinLength,BadKeys);
 }
 if(shot==5&&t==recast+4&&!s.Held)++BadKeys;
 if(shot==5&&t==recast+13&&(s.Held||s.Burst<.21))++BadKeys;
 if(shot==5&&t==recast+24&&(!s.Cancelled||s.Burst>.001||d.Speed>50.))++BadKeys;
 if(t==up-4||t==up+5||t==up+14||t==up+32||t==up+54||t==up+90||t==up+106||t==up+185)
    UE_LOG(LogTemp,Display,TEXT("STORM_POSE %d t=%d speed=%.2f aim=%.2f/%.2f roll=%.1f charge=%.2f glow=%.2f visible=%d"),shot,t,d.Speed,d.Yaw,d.Tilt,d.Act.Live.Roll,s.Charge,s.Halo,int(visible));
 bool sample=t==down-3||t==down+17||t==up-5||t==up+4||t==up+10||t==up+18||t==up+29||t==up+54;
 if(t>=warm&&(StormFilm||sample)){
    FString folder=StormFilm?TEXT("StormReel"):TEXT("Storm");
    FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/folder/FString::Printf(TEXT("Bolt-%04d.png"),StormFilm?d.Captures:shot*1000+t));
    FScreenshotRequest::RequestScreenshot(file,false,false);++d.Captures;
 }
 if(++d.Frame>=durations[shot]+warm){
    d.Frame=0;
    if(++d.Shot>=total){
       UE_LOG(LogTemp,Display,TEXT("STORM_DONE failed=%d frames=%d"),BadKeys,d.Captures);
       FPlatformMisc::RequestExit(false);
    }
 }
}

// Inspection angles are relative to anatomy, so before/after frames match
// even while the eyes, jaw, paws and tail are animated by the live rig.
void AExplorer::StudyCrown(){
 using namespace Eastern;
 auto& d=*Spirit;
 // Orbit, gaze, call, backlit profile, storm. The contact sheet still
 // uses all fourteen original cuts including claw, tail and the N key.
 constexpr int order[]={0,1,2,4,7};
 constexpr int lengths[]={116,80,116,75,93};
 int t=d.Frame;
 if(d.Shot>=(CrownFilm?5:13))return;
 int shot=CrownFilm?order[d.Shot]:d.Shot;
 int warm=CrownFilm?19:0;
 int count=CrownFilm?lengths[d.Shot]:shot==12?125:33;
 double u=FMath::Clamp((t-warm)/double(count),0.,1.);
 if(!t){
    GotoView(1);
    d.Place({-185.,-113.,151.},60.,-.6);d.Cut(0);
    if(shot==8)d.Bookmark(4);
    if(shot==10)d.Bookmark(3);
    if(shot==11){d.Bookmark(1);d.Head.X+=9.;d.Head.Z=Cape::Height(d.Head.X,d.Head.Y)+3.59;d.Prime();}
    if(shot<9||shot==12)Sun->GetOwner()->SetActorRotation(FRotator(-27.,60.+180.+(shot==4?-46.:39.),0));
    if(shot==8)for(int j=0;j<105;++j)d.Integrate({},1./30.);
 }
 if((shot==3&&t==7)||(CrownFilm&&shot==2&&t==54))d.Request(EGesture::Call,1.);
 if(shot==7&&t==2)d.ArmStorm();
 if(shot==11)d.Desired=0.;
 if(shot==12){
    auto* pc=CastChecked<APlayerController>(GetController());
    if(t==4||t==6||t==68||t==70){
       bool down=t==4||t==68;
       pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::N,down?IE_Pressed:IE_Released,down?1.f:0.f));
    }
    d.Tick(pc,1./30.);
    if(t==59||t==121){
       const auto& skull=d.Joints[0];
       FVector ray=(Lens->GetComponentLocation()*.01-d.Head-skull.P).GetSafeNormal();
       double facing=ray|skull.F;
       bool good=t==59?d.View==4&&facing>.88:d.View==0&&facing<-.46;
       UE_LOG(LogTemp,Display,TEXT("CROWN_PORTRAIT view=%d facing=%.3f ok=%d"),d.View,facing,int(good));
       if(!good)++BadKeys;
    }
 }else{d.Integrate({},1./30.);d.Pose();d.Camera(1./30.,t==0);}
 auto b=d.Joints[0];
 auto point=d.Head+b.P;
 FVector center=point+b.U*.45+b.F*.4,delta;
 double field=40.;
 if(shot==5||shot==11){
    center=FVector::ZeroVector;
    int n=0;
    for(int i=0;i<d.Scales.Bind.Num();++i){
       int id=d.Scales.Bind[i].Control;
       if(id>=13&&id<18){center+=d.Scales.Position[i];++n;}
    }
    const auto& wrist=d.Joints[52];
    center=d.Head+center*(.01/FMath::Max(n,1))+wrist.U*.08;
    double angle=shot==11?1.36:.97;
    delta=wrist.R*(4.5*FMath::Cos(angle))+wrist.F*(4.5*FMath::Sin(angle))+wrist.U*1.65;
    field=shot==11?51.:54.;
 }else if(shot==6){
    const auto& tail=d.Joints[d.Links-20];
    center=d.Head+tail.P-tail.F*1.25+FVector(0.,0.,.47);
    delta=tail.R*15.+tail.F*(-1.6)+FVector(0,0,4.1);
    field=54.;
 }else{
    double yaw=shot==2?39.:shot==3?19.:shot==4?82.:shot==7?-18.:0.;
    double elev=shot==0?19.:shot==1?4.:shot==2?14.:shot==3?-4.:shot==4?6.:shot==7?14.:9.;
    double dist=shot==1?9.6:shot==4?18.:shot==3?20.3:shot==7?21.:17.6;
    if(shot==0&&!CrownFilm){dist=20.85;center=point+b.F*.42+b.U*.52;}
    if(shot==1){field=33.;center=point+b.F*.68+b.U*.165;}
    if(CrownFilm&&shot==0){yaw=-23.+u*35.;elev=23.-12.*u;dist=23.1-u*4.1;}
    if(CrownFilm&&shot==1){yaw=13.-u*24.;elev=6.+6.*u;dist=11.64-1.52*u;center=point+b.F*.76+b.U*.44;}
    if(CrownFilm&&shot==2){yaw=23.+u*46.;elev=13.-u*14.;dist=21.1+1.8*u;}
    if(CrownFilm&&shot==4){yaw=94.-u*28.;elev=7.-u*6.;dist=20.8-2.4*u;}
    if(CrownFilm&&shot==7){yaw=-33.+u*29.;elev=10.+u*9.;dist=19.7+3.1*u;}
    FVector angles=FRotator(elev,yaw,0.).Vector();
    delta=(b.F*angles.X+b.R*angles.Y+b.U*angles.Z)*dist;
 }
 if(shot<8||shot==10||shot==11){
    Lens->SetWorldLocationAndRotation((center+delta)*100.,(-delta).Rotation());
    Lens->SetFieldOfView(field);
 }
 if(shot==7)d.DrawStorm();
 Waterline();
 if(CrownFilm?t>=warm:(shot==12?(t==59||t==121):t==count-5)){
    auto folder=CrownFilm?TEXT("CrownReel"):TEXT("Crown");
    FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/folder/FString::Printf(TEXT("Spirit-%04d.png"),CrownFilm?d.Captures:d.Captures+1));
    FScreenshotRequest::RequestScreenshot(file,false,false);
    ++d.Captures;
    if(CrownFilm&&d.Act.Blink>.93)UE_LOG(LogTemp,Display,TEXT("CROWN_BLINK frame=%d shut=%.3f"),d.Captures-1,d.Act.Blink);
    if(!CrownFilm)UE_LOG(LogTemp,Display,TEXT("CROWN_SHOT %d jaw=%.3f blink=%.3f"),d.Captures,d.Act.Jaw,d.Act.Blink);
 }
 if(++d.Frame>=count+warm){
    d.Frame=0;
    if(++d.Shot>=(CrownFilm?5:13)){
       UE_LOG(LogTemp,Display,TEXT("CROWN_DONE frames=%d failed=%d"),d.Captures,BadKeys);
       FPlatformMisc::RequestExit(false);
    }
 }
}

// Repeatable daylight survey. Input uses the ordinary player controller,
// including the live trace and camera on both sides of each transition.
void AExplorer::SurveyHavens(APlayerController* pc){
 using namespace Eastern;
 using V=FVector;
 auto& d=*Spirit;
 struct FVista {V eye,look;double angle,azimuth;};
 static const FVista scenes[]={
    {{-1060,-3240,560},{-2480,-2300,42},28.,68.},
    {{-1490,410,289},{-2480,897,108},35.,75.},
    {{-3470,3070,1260},{-6600,3580,960},26.,-116.},
    {{2950,6120,1040},{1070,9450,530},27.,-74.},
    {{8470,4210,1240},{11040,7370,652},25.,-34.},
    {{9730,-690,750},{12920,-1460,440},21.,-135.},
    {{5210,-4870,1322},{5890,-9970,835},24.,61.},
    {{-7460,-5610,830},{-4900,-7840,470},26.,-158.}
 };
 const int order[]={0,1,2,8,9};
 if(d.Shot>=(HavenFilm?5:10))return;
 int shot=HavenFilm?order[d.Shot]:d.Shot,t=d.Frame;
 bool stage=shot>=8,tor=shot==9;
 int wake=tor?414:642;
 int warm=stage?18:22;
 int frames=stage?(tor?516:738):(HavenFilm?72:10);
 bool snap=false;
 if(t==0){
    GotoView(1);
    Loong->SetVisibility(stage);Riding=stage;
    if(stage){
       d.Bookmark(tor?6:5);
       Sun->GetOwner()->SetActorRotation(FRotator(-27.,tor?209.:179.,0.));
       MaxHavenStep=MaxHavenCam=0.;MinRadial=999.;ShortestSpine=FCloudDragon::Length;
    }else{
       const auto& scene=scenes[shot];
       Sun->GetOwner()->SetActorRotation(FRotator(-scene.angle,scene.azimuth+180.,0.));
       Fog->SetFogDensity(.0068f);
    }
 }
 if(!stage){
    const auto& scene=scenes[shot];
    V pos=scene.eye,look=scene.look;
    constexpr int mapping[]={1,0,2,3,4,5,6,7};
    const auto& extent=Cape::Reaches[mapping[shot]];
    for(V* q:{&pos,&look})*q=V(extent.Easting(q->X),extent.Northing(q->Y),extent.Vertical*q->Z);
    double q=FMath::Max(0.,double(t-warm)/frames);
    if(HavenFilm)pos+=(look-pos).GetSafeNormal()*q*164.+V(0,0,-53.*q);
    Lens->SetWorldLocationAndRotation(pos*100.,(look-pos).Rotation());
    Lens->SetFieldOfView(78.);
    snap=t==warm+3;
 }else{
    V prior=d.Head,oldEye=Lens->GetComponentLocation()*.01;
    auto key=[&](FKey k,int start,int stop){
       if(t==start)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Pressed,1.f));
       if(t==stop)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Released,0.f));
    };
    if(!tor){key(EKeys::W,wake,wake+32);key(EKeys::SpaceBar,wake+49,wake+51);}
    else key(EKeys::SpaceBar,wake,wake+3);
    d.Tick(pc,1./30.);
    V eye=Lens->GetComponentLocation()*.01;
    if(t>1){
       MaxHavenStep=FMath::Max(MaxHavenStep,(prior-d.Head).Size());
       MaxHavenCam=FMath::Max(MaxHavenCam,(oldEye-eye).Size());
    }
    double span=0;
    for(int i=1;i<=d.Links;i++){
       const auto& p=d.Joints[i].P;
       span+=(p-d.Joints[i-1].P).Size();
       if(tor&&t>wake-50&&t<wake&&i<425)MinRadial=FMath::Min(MinRadial,(p+d.Head-d.HavenCenter).Size2D());
    }
    ShortestSpine=FMath::Min(ShortestSpine,span);
    if(!tor&&t==448){
       UE_LOG(LogTemp,Display,TEXT("HAVEN_NAP weight=%.3f blink=%.3f"),d.Doze,d.Act.Blink);
       if(d.Doze<.9||d.Act.Blink<.86)++BadKeys;
    }
    if(!tor&&t==602){
       UE_LOG(LogTemp,Display,TEXT("HAVEN_RISE weight=%.3f"),d.StretchRest);
       if(d.StretchRest<.76)++BadKeys;
    }
    if(t==wake-12){
       bool valid=tor?(d.Haven==FCloudDragon::EHaven::Tor&&d.Wrap>.98&&d.Head.Z-d.HavenCenter.Z>24&&MinRadial>3.)
          :(d.Haven==FCloudDragon::EHaven::Meadow&&d.Recline>.98);
       if(!valid)++BadKeys;
    }
    if(t==wake+22&&(d.Haven!=FCloudDragon::EHaven::None||d.Mode!=(tor?ETravel::Air:ETravel::Walk)))++BadKeys;
    if(t==wake+89&&(d.Mode!=ETravel::Air||d.Speed<12.))++BadKeys;
    snap=t==61||t==137||t==203||t==wake-12||t==wake+18||t==wake+77||(tor&&(t==265||t==321))||(!tor&&(t==289||t==448));
    if(snap)UE_LOG(LogTemp,Display,TEXT("HAVEN_POSE n=%d t=%d mode=%d haven=%d z=%.2f r=%.2f fold=%.2f wrap=%.2f"),d.Captures+1,t,int(d.Mode),int(d.Haven),d.Head.Z,(d.Head-d.HavenCenter).Size2D(),d.Recline,d.Wrap);
 }
 Waterline();
 if(HavenFilm?t>=warm:snap){
    auto dir=HavenFilm?TEXT("HavenReel"):TEXT("Havens");
    FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/dir/FString::Printf(TEXT("Spirit-%04d.png"),d.Captures+(HavenFilm?0:1)));
    FScreenshotRequest::RequestScreenshot(file,false,false);
    ++d.Captures;
 }
 if(++d.Frame>=frames+warm){
    if(stage){
       if(MaxHavenStep>1.65||MaxHavenCam>4.6||ShortestSpine<d.Length-.3)++BadKeys;
       UE_LOG(LogTemp,Display,TEXT("HAVEN_RUN %d step=%.3f camera=%.3f spine=%.3f radial=%.3f failed=%d"),shot,MaxHavenStep,MaxHavenCam,ShortestSpine,MinRadial,BadKeys);
    }
    d.Frame=0;
    if(++d.Shot>=(HavenFilm?5:10)||(!stage&&d.Shot==8&&FParse::Param(FCommandLine::Get(),TEXT("HavenVista")))){
       UE_LOG(LogTemp,Display,TEXT("HAVEN_DONE frames=%d failed=%d"),d.Captures,BadKeys);
       FPlatformMisc::RequestExit(false);
    }
 }
}
void AExplorer::ExerciseRoosts(APlayerController* pc){
 using namespace Eastern;
 auto& d=*Spirit;
 auto press=[&](FKey key,int f,int end){
   if(Frame==f||Frame==end)pc->InputKey(FInputKeyEventArgs::CreateSimulated(key,Frame==f?IE_Pressed:IE_Released,Frame==f?1.f:0.f));
 };
 auto jump=[&](FKey key,int f){press(EKeys::LeftShift,f-1,f+3);press(key,f,f+2);};
 auto inspectInput=[&](int f,bool ok){
    if(Frame!=f)return;
    if(!ok)++BadKeys;
    UE_LOG(LogTemp,Display,TEXT("ROOST_KEY %d ok=%d mode=%d rest=%d x=%.1f y=%.1f"),f,int(ok),int(d.Mode),int(d.Haven),d.Head.X,d.Head.Y);
 };
 using H=FCloudDragon::EHaven;
 jump(EKeys::Five,6);
 inspectInput(14,d.Mode==ETravel::Walk&&d.Head.X< -2400.);
 inspectInput(124,d.Haven==H::Meadow);
 press(EKeys::W,131,149);
 inspectInput(143,d.Haven==H::None&&d.Mode==ETravel::Walk&&d.Speed>.12);
 press(EKeys::F4,161,164);
 inspectInput(183,d.Haven==H::Meadow);
 press(EKeys::K,189,192);
 inspectInput(225,d.Haven==H::None&&d.Mode==ETravel::Air);
 jump(EKeys::Six,238);
 inspectInput(251,d.Mode==ETravel::Walk&&d.Head.X< -1330.);
 inspectInput(364,d.Haven==H::Tor);
 press(EKeys::SpaceBar,381,384);
 inspectInput(406,d.Haven==H::None&&d.Mode==ETravel::Air);
 jump(EKeys::Seven,421);inspectInput(434,d.Head.X< -1010.&&d.Head.Y< -3050.);
 jump(EKeys::Eight,441);inspectInput(452,d.Head.Y>890.&&d.Head.X< -1590.);
 jump(EKeys::Nine,461);inspectInput(474,d.Head.X< -449.&&d.Head.Y>139.);
 jump(EKeys::Zero,481);inspectInput(493,d.Head.X>6500.);
 if(Frame==496){
    UE_LOG(LogTemp,Display,TEXT("ROOST_KEYS_DONE failed=%d"),BadKeys);
    FPlatformMisc::RequestExit(false);
 }
}

// Drive the regular bindings without overriding the gameplay camera. Read
// the previous frame's pose before advancing input for the next frame.
void AExplorer::CheckAltitude(APlayerController* pc){
 auto& d=*Spirit;
 auto key=[&](FKey k,int press,int lift){
    if(Frame==press||Frame==lift)
       pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,Frame==press?IE_Pressed:IE_Released,Frame==press?1.f:0.f));
 };
 key(EKeys::LeftShift,5,11);key(EKeys::F7,6,9);
 key(EKeys::W,47,308);key(EKeys::LeftShift,49,302);
 key(EKeys::E,50,238);key(EKeys::X,244,305);
 if(Frame>10){
    const double height=d.Head.Z;
    if(!FMath::IsFinite(height)||height>Cape::FlightCeiling+8.||d.View!=1)++BadKeys;
    if(Frame==38&&(height<7200.||Lens->GetComponentRotation().Pitch>-33.))++BadKeys;
    if(Frame==236&&(height<=Cape::CloudLookout+800.||d.Tilt<39.))++BadKeys;
    if(Frame==297&&(d.Tilt>-34.||d.VelocityZ>=0.))++BadKeys;
    if(Frame==38||Frame==236||Frame==297){
       FString folder=FPaths::ProjectSavedDir()/TEXT("SkyRide");
       FString path=folder/FString::Printf(TEXT("Spirit-%04d.png"),++d.Captures);
       FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(path),false,false);
       UE_LOG(LogTemp,Display,TEXT("SKY_RIDE shot=%d z=%.2f pitch=%.2f camera=%.2f failed=%d"),
              d.Captures,height,d.Tilt,Lens->GetComponentRotation().Pitch,BadKeys);
    }
 }
 if(Frame==314){
    UE_LOG(LogTemp,Display,TEXT("SKY_RIDE_DONE shots=%d failed=%d"),d.Captures,BadKeys);
    FPlatformMisc::RequestExit(false);
 }
}
