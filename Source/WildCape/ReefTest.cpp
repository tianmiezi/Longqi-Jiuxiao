#include "Cape.h"
#include "CapeField.h"
#include "ReefEcology.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Use the normal Waterline path for the same shots before and after editing.
void AExplorer::StudyReef(APlayerController* pc){
 auto& d=*Spirit;
 int i=d.Shot,t=d.Frame;
 const bool tour=FParse::Param(FCommandLine::Get(),TEXT("TrenchReel"));
 const bool film=tour||FParse::Param(FCommandLine::Get(),TEXT("ReefFilm"));
 const bool sounding=FParse::Param(FCommandLine::Get(),TEXT("Sounding"));
 const bool bridge=FParse::Param(FCommandLine::Get(),TEXT("Keystone"));
 const bool old=FParse::Param(FCommandLine::Get(),TEXT("ReefBefore"));
 if(!i&&!t)FParse::Value(FCommandLine::Get(),TEXT("ReefFrom="),i);
 if(bridge&&i<29)i=29;
 else if(tour&&i<24)i=24;
 else if(sounding&&i<8)i=8;
 d.Shot=i;
 const bool ride=i==0||i==26;
 const int span=tour?(i==26?196:136):film?(ride?166:115):40;
 const FString dir=FPaths::ProjectSavedDir()/(bridge?TEXT("Keystone"):tour?TEXT("TrenchReel"):sounding?TEXT("Sounding"):old?TEXT("ReefBefore"):film?TEXT("ReefReel"):TEXT("Reef"));
 if(!t){
    GotoView(1);
    if(FParse::Param(FCommandLine::Get(),TEXT("LightTurn")))Sun->GetOwner()->SetActorRotation(FRotator(-32.,87.,0.));
    IFileManager::Get().MakeDirectory(*dir,true);
    Riding=ride;Loong->SetVisibility(ride);
    if(ride)d.Bookmark(i==26?19:3);
    if(i==0)for(int y=-10;y<=50;y+=10){
       FString profile;
       for(int x=190;x<=370;x+=10)profile+=FString::Printf(TEXT(" %.0f"),Cape::Height(x,y));
       UE_LOG(LogTemp,Display,TEXT("CORAL_PROFILE y=%d x190-370=%s"),y,*profile);
    }
 }
 if(ride)d.Tick(pc,1./30.);
 else{
    const double u=(t-28.)/30.;
    FVector eye;FRotator rot;
    switch(i){
      case 24:case 1:eye={232.+u*3.5,21.,-10.5};rot={-11.,4.,0.};break;
      case 2:eye={252.+u*1.4,32.,-13.4};rot={-8.,-18.,0.};break;
      case 3:eye={248.+u*2.,13.,-12.};rot={23.,24.,0.};break;
      case 25:case 4:eye={-20600.+u*4.,-8150.,-35.};rot={8.,-4.,0.};break;
      case 5:eye={44100.+u*2.,-17680.,-118.};rot={-10.,-5.,0.};break;
      case 8:case 9:case 10:case 11:case 12:case 13:{
         const double depths[]={36.,77.,105.,116.,121.7,121.7};
         eye={44100.,-17680.,-depths[i-8]};
         rot={i==13?14.:0.,-5.,0.};break;
      }
      case 14:case 15:case 16:case 17:{
         double x=44200.+double(i-14)*52.,y=-17530.;
         eye={x,y,Cape::Height(x,y)+(i==15?7.:1.9)};
         rot={i==16?-7.:0.,-8.+(i-14)*36.,0.};break;
      }
      case 18:case 19:case 20:case 21:{
         double x=236.+double(i-18)*22.,y=21.;
         eye={x,y,Cape::Height(x,y)+1.85};
         rot={i==21?12.:0.,-4.,0.};break;
      }
      case 22:case 23:{
         double x=i==22?-20608.:12577.,y=i==22?-8147.:21610.;
         eye={x,y,Cape::Height(x,y)+4.3};rot={-3.,32.,0.};break;
      }
      case 29:case 30:case 31:case 32:case 33:{
         const double x[]={44099.,44116.,44127.,44136.,44154.};
         eye={x[i-29],-17682.,i==33?-113.7:i==30?-113.4:i==31?-114.:-116.4};
         rot={i==31?58.:i==30?12.:i==32?-21.:i==33?12.:7.,i==33?177.:i==32?34.:-3.,0.};break;
      }
      case 27:{
         eye={44100.+u*2.5,-17681.5-u*.59,-120.7+u*.46};
         rot={2.-u*.33,-4.+u*1.1,0.};break;
      }
      case 28:{
         const double now=GetWorld()->GetTimeSeconds();
         const FVector bell(44112.5,-17679.8,-114.52);
         const FVector drift(1.74*FMath::Sin(.207*now+1.41),.87*FMath::Cos(.31*now+1.41),.86*FMath::Sin(.58*now+1.41));
         eye={44103.7+u*.94,-17683.1,-115.6+.08*u};
         rot=(bell+drift-FVector(0.,0.,.68)-eye).Rotation();break;
      }
      case 7:{
         double a=.36+.135*GetWorld()->GetTimeSeconds();
         FVector target(267.+10.5*FMath::Sin(a),24.-6.8*FMath::Cos(a),-9.4+.44*FMath::Sin(a*2.));
         FVector f=FVector(10.5*FMath::Cos(a),6.8*FMath::Sin(a),0.).GetSafeNormal();
         eye=target+(f*3.-(FVector::UpVector^f)*5.7)+FVector(0.,0.,2.86+u*.21);
         rot=(target-eye).Rotation();
         break;
      }
      default:eye={286.+u*2.,12.,-9.7};rot={-10.,23.,0.};break;
    }
    const double floorZ=sounding?d.LensFloor(eye):Cape::Height(eye.X,eye.Y);
    eye.Z=FMath::Max(eye.Z,floorZ+(sounding?1.85:2.7));
    eye.Z=Cape::FSeaSpan::Clear(eye,floorZ,1.1);
    Lens->SetWorldLocationAndRotation(eye*100.,rot);
    Lens->SetFieldOfView(i==7?52.f:i==28?57.f:78.f);
 }
 Waterline();
 const auto p=Lens->GetComponentLocation()*.01;
 if(i==26&&t>=16){
    const double gap=p.Z-d.LensFloor(p);
    if(gap<1.14||(p-d.Head).Size2D()<8.5||(t>16&&(p-PriorArm).Size()>1.1))++BadKeys;
    PriorArm=p;
    if(t%8==0)UE_LOG(LogTemp,Display,TEXT("CORAL_BOOM tick=%d eye=%s clearance=%.2f"),t,*p.ToString(),gap);
 }
 if(t==28){
    if(!WaterSun||!WaterSun->IsVisible()||!WaveLight||!WaterSun->CastShadows||!Sun->CastShadows)++BadKeys;
    if(HiddenLand!=Terrain.Num())++BadKeys;
    if(!Submerged||!Roof->IsMeshSectionVisible(0)||Breakers->IsVisible()||!Below||!Shoals[0]->IsVisible()||!Habitat[0]->IsVisible())++BadKeys;
    FIntPoint c=Shoal::Cell(p);
    for(int x=-2;x<=2;x++)for(int y=-2;y<=2;y++){
       FIntPoint key=c+FIntPoint(x,y);
       int id=Shoal::Slot(key);
       if(ReefKeys[id]!=key||!Habitat[id]->GetNumSections())++BadKeys;
    }
    UE_LOG(LogTemp,Display,TEXT("CORAL_EYE id=%d eye=%s floor=%.2f bad=%d"),i,*p.ToString(),Cape::Height(p.X,p.Y),BadKeys);
 }
 if(film?t>=16:t==28){
   auto name=dir/FString::Printf(TEXT("Spirit-%04d.png"),film?d.Captures:i);
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(name),false,false);++d.Captures;
 }
 if(++d.Frame==span){
   d.Frame=0;++d.Shot;
   const int limit=bridge?33:tour?28:sounding?23:7;
   int last=limit;FParse::Value(FCommandLine::Get(),TEXT("ReefThrough="),last);
   if(i>=last||i>=limit){
      UE_LOG(LogTemp,Display,TEXT("CORAL_DONE frames=%d bad=%d"),d.Captures,BadKeys);
      FPlatformMisc::RequestExit(false);
   }
 }
}

// Exercise the regular keyboard path, including a return to the first tile.
void AExplorer::ReefShortcuts(APlayerController* pc){
 const FKey path[]={EKeys::F3,EKeys::F8,EKeys::F8,EKeys::F8,EKeys::F3,EKeys::F2};
 const int scene=(Frame-1)/52,t=(Frame-1)%52;
 if(scene>=UE_ARRAY_COUNT(path))return;
 auto key=[&](FKey k,int start,int end){
    if(t==start)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Pressed,1.f));
    if(t==end)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Released,0.f));
 };
 key(EKeys::LeftShift,4,10);key(path[scene],5,8);
 if(t==44){
    bool wet=scene!=5;
    const double expected[]={-11.,-35.,-116.,-35.,-11.,1.14};
    auto& d=*Spirit;
    if(Submerged!=wet||FMath::Abs(d.Head.Z-expected[scene])>1.9||
       d.Mode!=(wet?Eastern::ETravel::Dive:Eastern::ETravel::Swim))++BadKeys;
    if(!WaterSun||WaterSun->IsVisible()!=wet||!Sun->CastShadows||
       Loong->LightingChannels.bChannel1!=wet||Loong->LightingChannels.bChannel0==wet)++BadKeys;
    if(!wet&&(!FMath::IsNearlyEqual(Fog->VolumetricFogDistance,AirFogDistance)||
       Fog->VolumetricFogAlbedo!=AirAlbedo))++BadKeys;
    if((HiddenLand==Terrain.Num())!=wet)++BadKeys;
    if(wet){
       FIntPoint k=Shoal::Cell(Lens->GetComponentLocation()*.01);
       if(ReefKeys[Shoal::Slot(k)]!=k)++BadKeys;
    }
    UE_LOG(LogTemp,Display,TEXT("CORAL_KEY step=%d z=%.2f submerged=%d bad=%d"),scene,d.Head.Z,int(Submerged),BadKeys);
    auto file=FPaths::ProjectSavedDir()/TEXT("ReefKeys")/FString::Printf(TEXT("Spirit-%04d.png"),scene);
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(file),false,false);
 }
 if(scene==5&&t==51){
    UE_LOG(LogTemp,Display,TEXT("CORAL_KEYS_DONE bad=%d"),BadKeys);
    FPlatformMisc::RequestExit(false);
 }
}
