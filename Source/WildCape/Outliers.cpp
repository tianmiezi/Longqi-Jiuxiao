// Fell-tops, exposed tors and small leeward broadleaf stands.
#include "Cape.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "CrownTraits.h"

void AExplorer::Outliers(){
 using namespace Cape;
 int count=0;
 if(!LQ::Active()){
 for(int i=TileLo+TileShift;i<TileHi+TileShift;i++)for(int j=TileLo;j<TileHi;j++){
    FString path=TEXT("/Game/World/")+ReefKey(i,j);
    if(!FPackageName::DoesPackageExist(path))continue;
    auto* mesh=LoadObject<UStaticMesh>(nullptr,*(path+TEXT(".")+ReefKey(i,j)));
    if(!mesh)continue;
    auto* land=NewObject<UStaticMeshComponent>(this);
    land->SetupAttachment(RootComponent);land->SetStaticMesh(mesh);
    const auto* r=ChartAt((i+.5f)*Tile,(j+.5f)*Tile);
    checkf(r,TEXT("Missing position for %s"),*path);
    land->SetRelativeLocation(M(r->Easting(i*Tile),r->Northing(j*Tile),0));
    land->SetRelativeScale3D(FVector(r->Scale,r->Scale,r->Vertical));
    land->SetCollisionEnabled(ECollisionEnabled::NoCollision);land->SetCanEverAffectNavigation(false);
    land->RegisterComponent();Terrain.Add(land);++count;
 }
 Pillars.Reset();
 for(int i=1;i<UE_ARRAY_COUNT(Benches);++i){
    auto p=WorldBench(i);
    Pillars.Emplace(p.X,p.Y,Height(p.X,p.Y));
 }
 // Search for local shelves on the original mountains without changing their height map.
 for(auto seed:{FVector2D(475,-623),{740,844},{1445,-1027},{1790,1126},{2345,-115},
                {3096,-438},{3540,1337},{4269,-1958},{4460,1958},{5116,317}}){
    double best=1.e9;FVector spot=FVector::ZeroVector;
    for(int x=-14;x<=14;x++)for(int y=-14;y<=14;y++){
       float u=seed.X+x*11,v=seed.Y+y*11,z=Height(u,v);
       if(z<78)continue;
       double spread=0;
       for(int k=0;k<12;k++){
          double a=k*(PI/6.);
          spread=FMath::Max(spread,FMath::Abs(Height(u+13.*FMath::Cos(a),v+13.*FMath::Sin(a))-z));
       }
       double score=spread+.005*(x*x+y*y);
       if(score<best){best=score;spot=FVector(u,v,z);}
    }
    if(best<9.4)Pillars.Add(spot);
 }
 }else{
    Pillars.Reset();
    for(const FVector2D p:{FVector2D(-15875,5000),FVector2D(-15946,4967),FVector2D(-15811,5048),FVector2D(-20000,-4000)})Pillars.Emplace(p.X,p.Y,Height(p.X,p.Y));
 }
 auto* stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Headland.M_Headland"));
 auto* transition=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_SeaHaze.M_SeaHaze"));
 if(transition){
    Haze=UMaterialInstanceDynamic::Create(transition,this);
    Lens->PostProcessSettings.WeightedBlendables.Array.Emplace(1.f,Haze.Get());
 }
 int idx=0;
 for(const auto& p:Pillars){
    auto* rock=NewObject<UProceduralMeshComponent>(this);
    rock->SetupAttachment(RootComponent);rock->SetRelativeLocation(p*100.);
    rock->SetCollisionEnabled(ECollisionEnabled::NoCollision);rock->SetCanEverAffectNavigation(false);
    rock->SetMaterial(0,stone);
    TArray<FVector> verts,norm;TArray<FProcMeshTangent> tang;
    TArray<FVector2D> uv;TArray<FColor> colors;TArray<int32> tri;
    // Fractured basalt, rooted in a flaring skirt. A narrower exposed shaft
    // keeps the upper two turns clear of the surrounding talus.
    FRandomStream rng(7331+idx*63);
    auto column=[&](FVector base,double h,double width,double lean){
       constexpr int sides=38,steps=46;
       double spin=rng.FRandRange(0.f,6.f);
       auto surface=[&](double a,double t){
          double joint=.043*FMath::Sin(6.*a+spin)+.027*FMath::Cos(9.*a+.3*t)+.019*FMath::Cos(17.*a+spin);
          double fracture=.053*FMath::Sin(t*29.+spin+.84*FMath::Sin(2.*a))+.044*FMath::Cos(14.*t+spin+a);
          double cleft=.57*FMath::Abs(FMath::Sin(4.*a+.37*spin+.146*FMath::Sin(11.*t)))+.43*FMath::Abs(FMath::Sin(6.*a+spin));
          double ledge=FMath::FloorToInt(6.*t+.34*FMath::Sin(2.*a+1.8*t)+.27*spin);
          double crag=.978+.7*(1.-Ramp(.025f,.29f,t))-.076*t-.22*Ramp(.88f,.99f,t)+.71*fracture+joint;
          crag+=.06*FMath::Sin(ledge*2.73+spin)+.226*(cleft-.58)+.062*FMath::Sin(3.*a+spin);
          double z=h*t+1.24*FMath::Sin(2.*a+spin)*Ramp(.81f,1.f,t)+.224*FMath::Sin(3.*a+spin);
          return base+FVector(width*crag*FMath::Cos(a)+lean*t,width*crag*FMath::Sin(a)+.135*FMath::Sin(10.*t),z);
       };
       int first=verts.Num();
       for(int k=0;k<=steps;k++)for(int a=0;a<sides;a++){
          double f=double(k)/steps,ang=2.*PI*a/sides;
          FVector v=surface(ang,f),across=surface(ang+.03,f)-surface(ang-.03,f);
          FVector n=(across^(surface(ang,f+.006)-surface(ang,f-.006))).GetSafeNormal();
          int m=verts.Add(v*100.);norm.Add(n);tang.Emplace(across.GetSafeNormal(),false);
          uv.Emplace(ang,f);colors.Add(FColor(0,92,79));
          if(k){int next=first+k*sides+(a+1)%sides;tri.Append({m-sides,m,next,next,next-sides,m-sides});}
       }
       int top=verts.Add((base+FVector(lean,0,h+.23))*100.);
       norm.Add(FVector::UpVector);tang.Emplace(FVector::ForwardVector,false);
       uv.Emplace(0.,1.);colors.Add(FColor(134,63,98));
       for(int a=0;a<sides;a++)tri.Append({top,top-sides+(a+1)%sides,top-sides+a});
    };
    column({0,0,-2.2},26.4,2.67,.19);
    for(int j=0;j<9;j++){
       double ang=2*PI*(j+.22*rng.FRand())/9.;
       double dist=3.71+rng.FRand()*2.56;
       column({dist*FMath::Cos(ang),dist*FMath::Sin(ang),-4.1},5.45+rng.FRand()*2.24,1.39+rng.FRand()*.83,.41);
    }
    // Broken ribs around the shaft give the talons fractures to catch.
    for(int j=0;j<6;j++){
       double a=PI*j/3.+.29*idx,dist=1.64+.3*rng.FRand();
       column({dist*FMath::Cos(a),dist*FMath::Sin(a),-1.8},14.3+rng.FRand()*11.1,.68+rng.FRand()*.22,-.17);
    }
    rock->CreateMeshSection(0,verts,tri,norm,uv,colors,tang,false);rock->RegisterComponent();Terrain.Add(rock);
    ++idx;
 }
 UE_LOG(LogTemp,Display,TEXT("ARCHIPELAGO terrain=%d ridges=%d pillars=%d limit=%.0f"),count,int(UE_ARRAY_COUNT(Isles)),Pillars.Num(),Limit);
}
// UE builds this list per local view, including both stereo eyes. Preserve
// unrelated controller exclusions. Keep terrain and cascades registered so
// surfacing cannot force all procedural meshes to re-upload in one frame.
void ACapePilot::UpdateHiddenComponents(const FVector& view,TSet<FPrimitiveComponentId>& hidden){
 Super::UpdateHiddenComponents(view,hidden);
 if(const auto* rider=Cast<AExplorer>(GetPawn())){
    hidden.Reserve(hidden.Num()+rider->SightMask.Num());
    for(const auto id:rider->SightMask)hidden.Add(id);
 }
}
void AExplorer::RefreshSight(){
 if(!Haze||!Lens)return;
 const FVector eye=Lens->GetComponentLocation()*.01;
 if(Cape::LQ::Active()){
    // The surrounding canopy shades the player for several hundred metres.
    // Compensate the manual daylight exposure smoothly below the crown base.
    const double forest=Cape::Ramp(6550,6840,eye.X)*Cape::Ramp(7540,7290,eye.X)
        *Cape::Ramp(158.,48.,FMath::Abs(eye.Y-Cape::LQ::Reach::Terrace(eye.X)));
    const double shade=forest>0.?Cape::Ramp(63.,13.,eye.Z-Cape::Height(eye.X,eye.Y)):0.;
    Lens->PostProcessSettings.AutoExposureBias=DayExposure+forest*shade*.89;
 }
 const double z=FMath::Max(0.,eye.Z);
 const FRotationMatrix axes(Lens->GetComponentRotation());
 const double h=FMath::Tan(Lens->FieldOfView*PI/360.);
 auto put=[this](const TCHAR* id,FVector v){Haze->SetVectorParameterValue(id,FLinearColor(v.X,v.Y,v.Z,1));};
 put(TEXT("Aim"),axes.GetUnitAxis(EAxis::X));
 put(TEXT("Side"),axes.GetUnitAxis(EAxis::Y)*h);
 put(TEXT("Rise"),axes.GetUnitAxis(EAxis::Z)*(h/FMath::Max(1.f,Lens->AspectRatio)));
 put(TEXT("Sun"),-Sun->GetForwardVector());
 // In flight only nearby peaks break the haze. Above the flight ceiling
 // the survey camera gradually gains the overview needed for navigation.
 const double extra=FMath::Min(7600.,z)*1.59+FMath::Max(0.,z-7600.)*1.11;
 const float inner=Cape::LQ::Active()?float(15200.+extra):float(7900.+extra*.68);
 const float outer=Cape::LQ::Active()?float(26800.+extra*1.52):float(15800.+extra);
 constexpr float peak=2800.f;
 if(FMath::Abs(outer-SightBand.G)>1.f){
    SightBand=FLinearColor(inner,outer,peak,1);
    Haze->SetVectorParameterValue(TEXT("SightBand"),SightBand);
    if(Offing)Offing->SetVectorParameterValue(TEXT("SightBand"),SightBand);
 }
 // Margin covers a full refresh step in both vertical and horizontal flight.
 if((eye-LastSight).SizeSquared()<96.*96.)return;
 LastSight=eye;
 HiddenLand=FadingLand=0;
 SightMask.Reset(Terrain.Num()+BasinSurfaces.Num()+BasinWindows.Num());
 MirrorBasin(eye,outer+peak+520.);
 for(UPrimitiveComponent* land:Terrain){
    const auto& box=land->Bounds;
    const double dist=(eye-box.Origin*.01).Size2D();
    const double radius=box.BoxExtent.Size2D()*.01;
    // The air-side backing plane and baked islands contain the old
    // flat water depths. A submerged view uses only the streaming floor.
    const bool show=!Submerged&&dist-radius<outer+peak+520.;
    if(!show){
       SightMask.Add(land->GetPrimitiveSceneId());
       ++HiddenLand;continue;
    }
    const bool fading=dist+radius>inner-520.;
    if(fading)++FadingLand;
 }
}
