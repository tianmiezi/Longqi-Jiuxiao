#include "Cape.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ReefEcology.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Async/Async.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/DirectionalLight.h"
#include "IslePod.inl"
#include "IsleMirrors.inl"

// Worker jobs only sample the read-only bathymetry and construct vertex
// buffers. The game thread owns all components, materials and mesh uploads.
struct FReefWork {
 // Transparent comb jellies are attached to seabed cells, not the
 // camera, so a school can be left behind, circled and seen again.
 static void CombJellies(Shoal::Mesh& bell,FIntPoint key){
    constexpr int span=Shoal::Width;
    FRandomStream prng(int32(GetTypeHash(key)^0x6b5170d1u));
    auto pick=[&](float a,float b){return prng.FRandRange(a,b);};
    for(int group=0;group<6;group++){
       const FVector centre((key.X+pick(.14,.86))*span,(key.Y+pick(.14,.86))*span,0.);
       const double low=Shoal::Floor(centre.X,centre.Y)+5.;
       if(low>-49.)continue;
       const double z=group==0?low+pick(.8,9.):group<3?pick(FMath::Max(low,-153.),-43.):pick(low,-43.);
       const bool amber=prng.FRand()<.25f;
       const int members=prng.RandRange(4,9);
       for(int j=0;j<members;j++){
          const FVector p=centre+FVector(pick(-9.,9.),pick(-4.,4.),z+pick(-3.,3.));
          if(p.Z<Shoal::Floor(p.X,p.Y)+2.8)continue;
          const FQuat tilt=FRotator(pick(-32.,38.),pick(-180.,180.),pick(-34.,34.)).Quaternion();
          const double size=j?pick(.159,.391):pick(.41,.73);
          const FVector seed(prng.FRand(),amber?.91:.13,size);
          for(int v=0;v<=12;v++)for(int k=0;k<=24;k++){
             const double u=k/24.,t=v/12.,a=u*2.*UE_DOUBLE_PI;
             const double phi=UE_DOUBLE_PI*(t-.5),h=FMath::Sin(phi),r=FMath::Cos(phi);
             const FVector side(FMath::Cos(a),FMath::Sin(a)*.80,0.);
             const double radius=r*(.72-.24*h+.072*FMath::Cos(8.*a));
             const FVector pos=side*radius+FVector(0.,0.,h-.18*FMath::Square(h));
             const FVector n=(side*r+FVector(0.,0.,.72*h)).GetSafeNormal();
             int id=bell.Point(p+tilt.RotateVector(pos*size),tilt.RotateVector(n),seed,u,t);
             if(k&&v)bell.Strip(id,25);
          }
       }
    }
 }
 // Pack and bound the native sections while the worker owns the arrays.
 // The main thread only publishes the finished geometry to UE components.
 struct Patch {
    FFlightSurface reef,fish,bells;
    FFishPatch population;
    TArray<FBox> ledges;
    int colonies=0,bodies=0,rays=0,vertices=0,swimmers=0;
    static FFlightSurface Pack(const Shoal::Mesh& m,const Shoal::Garden* creatures=nullptr){
       return UFlightMeshComponent::Prepare(m.P,m.I,m.N,m.UV,m.Tint,m.Tan,
          creatures?&creatures->band:nullptr,creatures?&creatures->depth:nullptr);
    }
    explicit Patch(FIntPoint key){
       Shoal::Garden garden(key);
       garden.Populate();garden.Swim();
       population=MoveTemp(garden.nursery);
       vertices=garden.reef.P.Num();swimmers=garden.fish.P.Num();
       if(Cape::LQ::Active()){Shoal::Mesh gleam;CombJellies(gleam,key);bells=Pack(gleam);}
    reef=Pack(garden.reef);fish=Pack(garden.fish,&garden);
       ledges=MoveTemp(garden.ledges);
       colonies=garden.colonies;bodies=garden.bodies;rays=garden.rays;
    }
 };
 using Buffer=TSharedRef<Patch,ESPMode::ThreadSafe>;
 TMap<FIntPoint,TFuture<Buffer>> Jobs;
 ~FReefWork(){for(auto& entry:Jobs)entry.Value.Wait();}
};
void AExplorer::EndPlay(const EEndPlayReason::Type reason){
 StopPassages();
 UpdateCliffShadows(false);
 ReefWork.Reset();Fisheries.Reset();WhaleRun.Reset();
 Super::EndPlay(reason);
}

void AExplorer::Reef(){
 using namespace Shoal;
 auto component=[this](){
   auto* m=NewObject<UProceduralMeshComponent>(this);
   m->SetupAttachment(RootComponent);m->RegisterComponent();
   m->SetBoundsScale(1.13f);return m;
 };
 ReefWork=MakeShared<FReefWork>();
 BeginShoals();
 if(Cape::LQ::Active()){
    WhaleRun=MakeShared<FIslePod>();WhaleRun->Init(this);
 }
 Spirit->SubseaBanks.SetNum(Count);
 Roof=component();
 auto* lamp=GetWorld()->SpawnActor<ADirectionalLight>();
 WaterSun=CastChecked<UDirectionalLightComponent>(lamp->GetLightComponent());
 WaterSun->SetMobility(EComponentMobility::Movable);
 WaterSun->SetVisibility(false);
 WaterSun->SetAtmosphereSunLight(false);
 WaterSun->SetLightingChannels(false,true,false);
 WaterSun->SetLightSourceAngle(4.3f);
 WaterSun->SetForwardShadingPriority(3);
 WaterSun->SetLightColor(FLinearColor(1.f,.986f,.892f));
 WaterSun->SetIntensity(49400.f);
 WaterSun->SetIndirectLightingIntensity(.33f);
 WaterSun->SetCastShadows(true);
 WaterSun->SetCastVolumetricShadow(true);
 WaterSun->SetVolumetricScatteringIntensity(1.3f);
 // Near-contact darkening is evaluated against metric scene depth in
 // PearlSight. A second screen-space pass on the back of a fast current
 // aliases the low-angle faces of the bed. Leave occlusion to the VSM.
 WaterSun->ContactShadowLength=Cape::LQ::Active()?0.f:.018f;
 WaveLight=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,Cape::LQ::Active()?TEXT("/Game/World/M_ClearSun.M_ClearSun"):TEXT("/Game/World/M_RefractedSun.M_RefractedSun")),this);
 WaterSun->SetLightFunctionMaterial(WaveLight);
 WaterSun->SetLightFunctionFadeDistance(30000.f);
 Below=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,Cape::LQ::Active()?TEXT("/Game/World/M_PearlSight.M_PearlSight"):TEXT("/Game/World/M_Below.M_Below")),this);
 if(Below)Below->SetVectorParameterValue(TEXT("SpanCenter"),FLinearColor(Cape::FSeaSpan::X,Cape::FSeaSpan::Y,Cape::FSeaSpan::Z,1));
 {
   Mesh sky;
   if(Cape::LQ::Active()){
      // A second regularly sampled disc uses the same construction as the
      // ocean top. Only the near interval is resolved on a diving camera.
      constexpr int count=353,mid=count/2;
      double distances[count+1]={};
      for(int k=1;k<=mid+1;k++){
         const double step=.64*FMath::Pow(1.054,FMath::Max(0,k-100));
         distances[mid+k]=distances[mid+k-1]+step;
         if(k<=mid)distances[mid-k]=-distances[mid+k];
      }
      for(int j=0;j<count;j++)for(int i=0;i<count;i++){
         const double x=distances[i],y=distances[j];
         const double interval=FMath::Max(distances[i+1]-x,distances[j+1]-y);
         int k=sky.Point({x,y,0.},Up,Up,interval,FMath::Sqrt(x*x+y*y));
         if(i&&j){
            if((i^j)&1)sky.Quad(k-count-1,k-1,k,k-count);
            else sky.Quad(k-1,k,k-count,k-count-1);
         }
      }
      sky.Build(Roof,TEXT("/Game/World/M_KeelSky.M_KeelSky"));
      Roof->SetBoundsScale(171.f);
      FreshView=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_RillSky.M_RillSky")),this);
   }else{
      for(int i=0;i<4;i++)sky.Point({(i&1)?72000.:-72000.,(i&2)?72000.:-72000.,1.7},-Up,Up);
      sky.Quad(0,1,3,2);
      sky.Build(Roof,TEXT("/Game/World/M_GlassCeiling.M_GlassCeiling"));
   }
   Window=Roof->CreateDynamicMaterialInstance(0);
   Roof->SetMeshSectionVisible(0,false);
   for(auto& pane:BasinWindows){
      pane->SetMaterial(0,FreshView.Get());
      pane->RegisterComponent();
   }
 }
 SchoolMotion=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Shoaling.M_Shoaling")),this);
 auto* material=LoadObject<UMaterialInterface>(nullptr,Cape::LQ::Active()?TEXT("/Game/World/M_ReefFringe.M_ReefFringe"):TEXT("/Game/World/M_Reef.M_Reef"));
 if(Cape::LQ::Active()){
    LivingBed=UMaterialInstanceDynamic::Create(material,this);
    material=LivingBed.Get();
 }
 for(int i=0;i<Count;i++){
    auto* coral=NewObject<UFlightMeshComponent>(this);
    auto* school=NewObject<UFlightMeshComponent>(this);
    for(auto* item:{coral,school}){
       item->SetupAttachment(RootComponent);item->SetVisibility(false);
       item->SetBoundsScale(1.13f);
       item->SetCastShadow(true);
       item->SetLightingChannels(false,true,false);
       item->bCastShadowAsTwoSided=!Cape::LQ::Active()||item!=coral;
       item->SetCanEverAffectNavigation(false);
       item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    coral->SetMaterial(0,material);
    school->SetMaterial(0,SchoolMotion);
    school->SetBoundsScale(1.54f);
    coral->RegisterComponent();school->RegisterComponent();
    if(Cape::LQ::Active()){
       auto* group=NewObject<UFlightMeshComponent>(this);
       group->SetupAttachment(RootComponent);group->SetVisibility(false);
       group->SetCastShadow(false);group->SetCanEverAffectNavigation(false);
       group->SetCollisionEnabled(ECollisionEnabled::NoCollision);group->SetBoundsScale(1.27f);
       group->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_CombLight.M_CombLight")));
       group->RegisterComponent();Jellies.Add(group);
    }
    Habitat.Add(coral);Shoals.Add(school);
    ReefKeys.Emplace(MAX_int32,MAX_int32);
 }
}
void AExplorer::UpdateReef(FVector eye){
 using namespace Shoal;
 // Keep one 48 m cell of leading room beyond visible reef detail.
 // Prioritise the footprint under the camera, even after a fast cut.
 const int radius=Cape::LQ::Active()?Cells/2:2;
 const FIntPoint at=Cell(eye);
 auto& jobs=ReefWork->Jobs;
 for(auto it=jobs.CreateIterator();it;++it){
    const auto delta=it.Key()-at;
    if(FMath::Max(FMath::Abs(delta.X),FMath::Abs(delta.Y))>radius&&it.Value().IsReady())it.RemoveCurrent();
 }
 int made=0;
 const double begin=FPlatformTime::Seconds();
 for(int id=0;id<Count;id++){
    if(ReefKeys[id].X==MAX_int32)continue;
    const FIntPoint d=ReefKeys[id]-at;
    if(FMath::Max(FMath::Abs(d.X),FMath::Abs(d.Y))<=radius)continue;
    Habitat[id]->SetVisibility(false);Shoals[id]->SetVisibility(false);
    if(Jellies.IsValidIndex(id))Jellies[id]->SetVisibility(false);
    Spirit->SubseaBanks[id].Reset();ReserveShoalCell(id);
    ReefKeys[id]=FIntPoint(MAX_int32,MAX_int32);
 }
 for(int r=0;r<=radius;r++)for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){
    if(FMath::Max(FMath::Abs(i),FMath::Abs(j))!=r)continue;
    const FIntPoint key(at.X+i,at.Y+j);
    const int slot=Slot(key);
    if(ReefKeys[slot]==key)continue;
    auto* work=jobs.Find(key);
    if(!work){
       if(jobs.Num()<(radius>2?6:4)){
          jobs.Add(key,Async(EAsyncExecution::ThreadPool,[key](){
             return MakeShared<FReefWork::Patch,ESPMode::ThreadSafe>(key);
          }));
       }
       continue;
    }
    if(!work->IsReady()||made>=(radius>2?3:2)||(made&&(FPlatformTime::Seconds()-begin)>.002))continue;
    auto result=work->Get();
    jobs.Remove(key);
    ++made;
    const auto& garden=*result;

    Habitat[slot]->Publish(0,garden.reef);
    Shoals[slot]->Publish(0,garden.fish);
    if(Jellies.IsValidIndex(slot)){
       Jellies[slot]->Publish(0,garden.bells);
       Jellies[slot]->SetVisibility(Submerged);
    }
    Spirit->SubseaBanks[slot]=MoveTemp(result->ledges);
    StockShoalCell(slot,MoveTemp(result->population));
    ReefKeys[slot]=key;
    if(Cape::LQ::Active()){
       Habitat[slot]->SetLightingChannels(ThroughWater,!ThroughWater,false);
       Shoals[slot]->SetLightingChannels(ThroughWater,!ThroughWater,false);
    }
    Habitat[slot]->SetVisibility(Submerged);
    Shoals[slot]->SetVisibility(Submerged);
    if(ReefCheck||(Measure&&Cape::LQ::Active()))UE_LOG(LogTemp,Display,TEXT("GARDEN_READY x=%d y=%d reef=%d swimmers=%d colonies=%d fish=%d rays=%d"),
        key.X,key.Y,garden.vertices,garden.swimmers,garden.colonies,garden.bodies,garden.rays);
 }
 // Retire old cells immediately on a bookmark jump. Only nearby patches
 // cast virtual shadows. The water column obscures detail past that range.
 if(made||!Submerged){
    for(int id=0;id<Count;id++){
       auto key=ReefKeys[id];
       if(key.X==MAX_int32)continue;
       auto d=key-at;
       const bool near=FMath::Max(FMath::Abs(d.X),FMath::Abs(d.Y))<=1;
       Habitat[id]->SetCastShadow(near);
       Shoals[id]->SetCastShadow(near);
    }
 }
 if(ReefCheck&&made)UE_LOG(LogTemp,Display,TEXT("GARDEN_UPDATE sections=%d ms=%.3f"),made,(FPlatformTime::Seconds()-begin)*1000.);
}
bool AExplorer::PodView(int member,FVector& eye,FRotator& bearing) const{
 if(!WhaleRun.IsValid()||!WhaleRun->school.IsValidIndex(member))return false;
 const auto& animal=WhaleRun->school[member];
 const FRotator yaw(0.,animal.turn.Yaw,0.);
 eye=animal.at+yaw.RotateVector(eye);
 bearing.Yaw+=yaw.Yaw;
 return true;
}
void AExplorer::Waterline(){
 if(WhaleRun.IsValid())WhaleRun->Advance(SkySeconds,GetWorld()->GetTimeSeconds(),Lens->GetComponentLocation()*.01,Offing);
 if(!Roof)return;
 // Shade the near-surface band on both sides before switching the geometry.
 const FVector eyeMetres=Lens->GetComponentLocation()*.01;
 const double datum=Cape::LQ::Datum(eyeMetres);
 const bool local=Cape::LQ::Active();
 const bool openSea=local&&datum<.011&&eyeMetres.Z<33.;
 double tide=0.;
 if(openSea){
    const double waterDepth=-Cape::Height(eyeMetres.X,eyeMetres.Y);
    if(waterDepth>.09){
       tide=Cape::OceanLift(eyeMetres.X,eyeMetres.Y,GetWorld()->GetTimeSeconds(),waterDepth,true);
       tide*=1.-FMath::SmoothStep(22.,32.,eyeMetres.Z);
    }
 }
 const double waterHeight=datum+tide;
 const double height=(eyeMetres.Z-waterHeight)*100.;
 if(local){
    const FLinearColor state(tide,datum,openSea?1.f:0.f,1.);
    if(Offing)Offing->SetVectorParameterValue(TEXT("TideState"),state);
    if(Window)Window->SetVectorParameterValue(TEXT("TideState"),state);
 }
 if(PlaneHeight!=waterHeight||height<5310.){
    PlaneHeight=waterHeight;
    FLinearColor incidence=WaterAngles(eyeMetres,datum);
    incidence.R=waterHeight;
    const FLinearColor kind(incidence.A,eyeMetres.Z-datum,float(tide),1.f);
    if(local&&WaveLight)WaveLight->SetVectorParameterValue(TEXT("WaterObserver"),FLinearColor(eyeMetres.X,eyeMetres.Y,eyeMetres.Z,1.));
    for(auto* mi:{WaveLight.Get(),Below.Get(),Window.Get(),FreshView.Get()})if(mi){
       mi->SetVectorParameterValue(TEXT("WaterPlane"),incidence);
       if(local)mi->SetVectorParameterValue(TEXT("WaterClass"),kind);
    }
 }
 // At 235 m/s the camera can skip the entire 1.3 metre transition
 // between rendered frames. Bind the blendable before that step. It passes
 // through the original scene colour while the lens is above the spray.
 const bool approaching=Riding&&Spirit&&Spirit->Tilt<-15.&&Spirit->Speed>18.;
 const bool active=height<(approaching?5200.:131.);
 if(active!=NearSurfaceFX){
    NearSurfaceFX=active;
    auto& post=Lens->PostProcessSettings.WeightedBlendables.Array;
    post.RemoveAll([this](const FWeightedBlendable& w){return w.Object==Below;});
    if(active&&Below)post.Emplace(1.f,Below.Get());
 }
 if(active&&Below){
    const FRotationMatrix axes(Lens->GetComponentRotation());
    const double h=FMath::Tan(Lens->FieldOfView*PI/360.);
    auto put=[this](const TCHAR* id,FVector v){Below->SetVectorParameterValue(id,FLinearColor(v.X,v.Y,v.Z,1));};
    if(Spirit){
       put(TEXT("CallSite"),Spirit->EchoSource-FVector(0.,0.,waterHeight));
       put(TEXT("Ping"),FVector(Spirit->EchoTime,Spirit->EchoPower,0.));
    }
    put(TEXT("LensForward"),axes.GetUnitAxis(EAxis::X));
    put(TEXT("LensRight"),axes.GetUnitAxis(EAxis::Y)*h);
    put(TEXT("LensUp"),axes.GetUnitAxis(EAxis::Z)*(h/FMath::Max(1.f,Lens->AspectRatio)));
 }
 // Build the first reef tiles during the approach instead of first
 // requesting them in the last frame above the water. Reuse the same
 // bounded worker pool and the same streaming grid as the dive itself.
 bool predictive=false;
 if(Riding&&Spirit&&height>=(Cape::LQ::Active()?9400.:660.)&&Spirit->Tilt<-21.&&Spirit->Speed>12.&&
    height<100.*FMath::Min(380.,24.+1.05*FMath::Max(0.,-Spirit->VelocityZ))){
    const FVector path=FRotator(Spirit->Tilt,Spirit->Yaw,0.).Vector();
    const FVector shore=Spirit->Head+path*((Spirit->Head.Z-datum)/-path.Z);
    if(Cape::Height(shore.X,shore.Y)-Cape::LQ::Datum(shore)<-5.){UpdateReef(shore);predictive=true;}
 }
 const bool under=height<(local?(Submerged?21.:6.):(Submerged?57.:45.));
 if(FlightSound&&!Composing){
    double nearest=1.e9;
    if(under&&WhaleRun.IsValid()){
       for(const auto& member:WhaleRun->school)nearest=FMath::Min(nearest,FVector::Dist(eyeMetres,member.at));
    }
    HearPassages(eyeMetres,waterHeight,under,nearest);
 }
 if(Spume){
    // Wind-driven spray belongs to the open sea. A freshwater lens can be
    // 3 m above MSL while still 11 m below the surface of the fen.
    const bool show=!under&&eyeMetres.Z<102.&&eyeMetres.Z>.50;
    if(Spume->IsMeshSectionVisible(0)!=show)Spume->SetMeshSectionVisible(0,show);
 }
 // A waterline must also be transparent when standing on a bank. Work
 // from the whole camera footprint, with no bearing or named-bay gates.
 const bool chamber=Cape::LQ::Active()&&Cape::LQ::Grotto::Level(eyeMetres);
 bool through=false;
 double threshold=ThroughWater?359.:341.;
 double plane=datum;
 if(Cape::LQ::Active()&&!chamber&&!under&&eyeMetres.Z<4550.){
    const auto tryWater=[&](FVector p){
       const double level=Cape::LQ::Water(p.X,p.Y);
       const double alt=eyeMetres.Z-level;
       if(alt<-.32||alt>threshold)return false;
       const double depth=level-Cape::Height(p.X,p.Y);
       if(depth<.16||depth>186.)return false;
       plane=level;
       return true;
    };
    through=tryWater(eyeMetres);
    if(!through&&eyeMetres.Z-Cape::Height(eyeMetres.X,eyeMetres.Y)<threshold+134.){
       for(const double r:{39.,92.,156.}){
          for(int k=0;k<10;k++)if(tryWater(eyeMetres+Shoal::Horizontal(2.*PI*k/10.+.012*r)*r)){
             through=true;break;
          }
          if(through)break;
       }
    }
 }
 if(LivingBed)LivingBed->SetVectorParameterValue(TEXT("ReefLevel"),FLinearColor(plane,0,0,1));
 if(!predictive&&(under||through||height<660.))UpdateReef(eyeMetres);
 SubseaLight(under,under!=Submerged);
 if(under!=Submerged){
    Submerged=under;
    LastSight=FVector(1.e9,0.,0.); // Refresh land and water backing even on a vertical crossing.
    if(!local)Roof->SetMeshSectionVisible(0,under);
    for(int id=0;id<ReefKeys.Num();id++){
       const bool visible=under&&ReefKeys[id].X!=MAX_int32;
       if(Jellies.IsValidIndex(id))Jellies[id]->SetVisibility(visible);
       // On the island, the through-water pass below decides visibility
       // once, including cells visible from both sides of the surface.
       if(!local||(!under&&!through)){
          Habitat[id]->SetVisibility(visible);Shoals[id]->SetVisibility(visible);
       }
    }
    Breakers->SetVisibility(!under);
    if(Spindrift)Spindrift->SetVisibility(!under);
    UE_LOG(LogTemp,Display,TEXT("WATERLINE under=%d land=%d panes=%d"),under?1:0,Terrain.Num(),BasinWindows.Num());
 }
 if(local){
    const bool showSea=under&&(datum<4.3||chamber);
    if(Roof->IsMeshSectionVisible(0)!=showSea)Roof->SetMeshSectionVisible(0,showSea);
    if(showSea){
       const double target=chamber?datum+.5:0.;
       if(FMath::Abs(Roof->GetRelativeLocation().Z-target*100.)>.01)Roof->SetRelativeLocation(FVector(0.,0.,target*100.));
    }
    if(under||height<350.)MeasureSkyline(eyeMetres,datum);
 }
 if(Cape::LQ::Active()&&(under||through||ThroughWater)){
    const FIntPoint at=Shoal::Cell(eyeMetres);
    for(int i=0;i<ReefKeys.Num();i++){
       const auto k=ReefKeys[i];
       if(k.X==MAX_int32)continue;
       const bool nearby=FMath::Abs(k.X-at.X)<=Shoal::Cells/2&&FMath::Abs(k.Y-at.Y)<=Shoal::Cells/2;
       const bool show=!chamber&&nearby&&(under||through);
       if(ThroughWater!=through){
          Habitat[i]->SetLightingChannels(through,!through,false);
          Shoals[i]->SetLightingChannels(through,!through,false);
       }
       if(Habitat[i]->IsVisible()!=show)Habitat[i]->SetVisibility(show);
       if(Shoals[i]->IsVisible()!=show)Shoals[i]->SetVisibility(show);
    }
    ThroughWater=through;
 }
 if(Fisheries&&!Composing)TickShoals();
 else if(Composing)for(auto& group:Swimmers)group->SetVisibility(Submerged||through);
 if(SchoolMotion&&under){
    FVector p=Riding&&Spirit?Spirit->Head:Lens->GetComponentLocation()*.01;
    SchoolMotion->SetVectorParameterValue(TEXT("Diver"),FLinearColor(p.X,p.Y,p.Z-datum,1));
 }
 if(Offing){
    // SLW normally integrates several metres of turbid water between
    // the eye and the head before the underwater pass can take over.
    double entry=0.;
    if(Riding&&Spirit&&height<1900.&&height>-300.){
       const double pitch=-Lens->GetForwardVector().Z;
       entry=FMath::SmoothStep(-.04,.16,pitch)*FMath::SmoothStep(-3.,4.,datum-Spirit->Head.Z)*
             (1.-FMath::SmoothStep(500.,1750.,height));
    }
    Offing->SetVectorParameterValue(TEXT("EntryView"),FLinearColor(entry,0,0,1));
    // Leave the keel wakes on the surface. A plunging head should never
    // carry a disk of foam through the lens on entry.
    const bool moving=Spirit&&Riding&&FMath::Abs(Spirit->Head.Z-Cape::LQ::Datum(Spirit->Head))<73.&&
        Spirit->Mode!=Eastern::ETravel::Dive&&Spirit->VelocityZ>-4.&&Spirit->Tilt>-15.;
    static FName names[13];
    for(int i=0;i<=12;i++){
       if(names[i].IsNone())names[i]=FName(*FString::Printf(TEXT("Keel%d"),i));
       FLinearColor data(55000,55000,0,1);
       if(moving){
          const double distance=i*5.75;
          FVector p=Spirit->Follow(distance).P;
          if(i*46<Spirit->Joints.Num())p=Spirit->Head+Spirit->Joints[i*46].P;
          double level=FMath::Clamp((2.98-FMath::Abs(p.Z-Cape::LQ::Datum(p)))/1.61,0.,1.);
          double amp=level*FMath::Clamp(Spirit->Speed/9.,0.,1.21);
          data=FLinearColor(p.X,p.Y,amp,1);
       }
       Offing->SetVectorParameterValue(names[i],data);
       if(LakeTrail)LakeTrail->SetVectorParameterValue(names[i],data);
       if(RiverTrail)RiverTrail->SetVectorParameterValue(names[i],data);
       if(BathTrail)BathTrail->SetVectorParameterValue(names[i],data);
       if(BrookTrail)BrookTrail->SetVectorParameterValue(names[i],data);
    }
 }
}
void AExplorer::SubseaLight(bool under,bool change){
 if(change){
    if(under){
       AirFogDistance=Fog->VolumetricFogDistance;
       AirExtinction=Fog->VolumetricFogExtinctionScale;
       AirDistribution=Fog->VolumetricFogScatteringDistribution;
       AirAlbedo=Fog->VolumetricFogAlbedo;
    }
    WaterSun->SetVisibility(under);
    for(auto tree:LittoralTrunks)if(tree)tree->SetLightingChannels(!under,under,false);
    // Keep the atmospheric light registered across the waterline. Only
    // the local refracted source and the dragon change lighting channels.
    if(Loong)Loong->SetLightingChannels(!under,under,!under&&ForestSky!=nullptr);
    Fog->SetVolumetricFogDistance(under?(Cape::LQ::Active()?21600.f:14500.f):AirFogDistance);
    Fog->SetVolumetricFogExtinctionScale(under?(Cape::LQ::Active()?1.57f:2.2f):AirExtinction);
    Fog->SetVolumetricFogScatteringDistribution(under?.38f:AirDistribution);
    Fog->SetVolumetricFogAlbedo(under?FColor(87,187,214):AirAlbedo);
 }
 if(!under)return;
 auto beam=-Sun->GetForwardVector();
 const double eta=1./1.334;
 FVector refracted(beam.X*eta,beam.Y*eta,FMath::Sqrt(FMath::Max(.001,1.-eta*eta*beam.SizeSquared2D())));
 const FRotator aim=(-refracted).Rotation();
 if(!WaterSun->GetComponentRotation().Equals(aim,.001))WaterSun->GetOwner()->SetActorRotation(aim);
 FLinearColor light(refracted.X,refracted.Y,refracted.Z,1.);
 for(auto* mi:{WaveLight.Get(),Below.Get(),Window.Get(),FreshView.Get()})if(mi)mi->SetVectorParameterValue(TEXT("RefractedSun"),light);
}
