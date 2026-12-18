#include "Cape.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Async/ParallelFor.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"

namespace {
UTexture2D* CelestialPlate(const TCHAR* name){
    // Keep the masks linear. Generate resident mip levels once, never while
    // travelling, so the UV footprint stays stable even at a grazing angle.
    constexpr int W=4096,H=2048;
    const FString filename=FPaths::ProjectContentDir()/TEXT("Survey")/(FString(name)+TEXT(".bin"));
    TArray<uint8> pixels;
    if(!FFileHelper::LoadFileToArray(pixels,*filename)||pixels.Num()!=W*H*4){
        UE_LOG(LogTemp,Error,TEXT("Missing sky texture %s"),*filename);
        return nullptr;
    }
    auto* texture=UTexture2D::CreateTransient(W,H,PF_R8G8B8A8);
    texture->SRGB=false;
    texture->NeverStream=true;
    texture->AddressX=TA_Wrap;
    texture->AddressY=FCString::Strcmp(name,TEXT("Incision"))==0?TA_Wrap:TA_Clamp;
    texture->Filter=TF_Trilinear;
    auto& mips=texture->GetPlatformData()->Mips;
    int w=W,h=H;
    for(int k=0;k<=8;++k){
        if(k){
            const int stride=w*4;
            w/=2;h/=2;
            const uint8* input=pixels.GetData();
            TArray<uint8> next;
            next.SetNumUninitialized(w*h*4);
            uint8* output=next.GetData();
            ParallelFor(h,[=](int y){
                for(int x=0;x<w;++x){
                    const uint8* src=input+y*2*stride+x*8;
                    uint8* dst=output+4*(y*w+x);
                    for(int j=0;j<4;++j)
                        dst[j]=(src[j]+src[j+4]+src[j+stride]+src[j+stride+4]+2)>>2;
                }
            });
            pixels=MoveTemp(next);
            mips.Add(new FTexture2DMipMap(w,h,1));
        }
        auto& mip=mips[k];
        mip.BulkData.Lock(LOCK_READ_WRITE);
        void* data=mip.BulkData.Realloc(pixels.Num());
        FMemory::Memcpy(data,pixels.GetData(),pixels.Num());
        mip.BulkData.Unlock();
    }
    texture->UpdateResource();
    UE_LOG(LogTemp,Display,TEXT("CELESTIAL_PLATE %s %dx%d levels=%d"),name,W,H,mips.Num());
    return texture;
}
}

void AExplorer::InitHighSky(){
    auto* material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_HighSky.M_HighSky"));
    if(!ensure(material))return;
#if WITH_EDITOR
    // A cold editor can otherwise draw a default post-process material on
    // the first crossing. Wait only for this shader at initial map load.
    material->EnsureIsComplete();
#endif
    HighSky=UMaterialInstanceDynamic::Create(material,this);
    // A 120 km tangent-plane overview centred on the existing island group.
    // ReadBasin/ReadRanges already populated the same immutable height fields
    // used by the flight and swimming code. 58.6 m per texel. Match the shader's -144 to +3456 m decoder.
    constexpr int side=2048;
    Relief=UTexture2D::CreateTransient(side,side,PF_B8G8R8A8);
    Relief->SRGB=true;
    Relief->NeverStream=true;
    Relief->Filter=TF_Bilinear;
    auto& mip=Relief->GetPlatformData()->Mips[0];
    FColor* texels=static_cast<FColor*>(mip.BulkData.Lock(LOCK_READ_WRITE));
    ParallelFor(side,[texels](int row){
        constexpr int size=side;
        const float y=((row+.5f)/size-.5f)*120000.f;
        for(int col=0;col<size;++col){
            float x=2370.f+((col+.5f)/size-.5f)*120000.f;
            // Open sea is a constant in this atlas; omit the detailed
            // seabed noise, which only matters when the lens is underwater.
            // Keep open ocean negative. Ground() includes the sea datum,
            // so using it here paints a disc of shallow water at the chart limit.
            const float lake=Cape::LQ::Active()?Cape::LQ::Water(x,y):0.f;
            const float bed=Cape::LQ::Active()?Cape::LQ::Bed(x,y):Cape::Outside(x,y)>0.?Cape::Offshore(x,y):Cape::Height(x,y);
            const float metres=lake>0.f?FMath::Max(lake,bed):bed;
            texels[row*size+col]=FLinearColor((metres+144.f)/3600.f,lake>0.f&&lake>bed+.25f?1.f:0.f,0,1).ToFColor(true);
        }
    });
    mip.BulkData.Unlock();
    Relief->UpdateResource();
    HighSky->SetTextureParameterValue(TEXT("CapeRelief"),Relief);
    for(const auto* name:{TEXT("Meridian"),TEXT("Monsoon"),TEXT("Sidereal"),TEXT("Canglu"),TEXT("Incision")}){
        if(auto* plate=CelestialPlate(name))HighSky->SetTextureParameterValue(FName(name),plate);
    }
    OrbitReel=FParse::Param(FCommandLine::Get(),TEXT("OrbitReel"));
    FarReturn=FParse::Param(FCommandLine::Get(),TEXT("FarReturn"));
    OrbitTest=OrbitReel||FarReturn||FParse::Param(FCommandLine::Get(),TEXT("OrbitCheck"));
    // A second pass can start at a different epoch to compare moonlit
    // and unlit views at identical flight coordinates.
    if(OrbitTest&&FParse::Param(FCommandLine::Get(),TEXT("HalfLunation"))){
        SkySeconds=360.;
        UE_LOG(LogTemp,Display,TEXT("ORBIT_EPOCH seconds=360"));
    }
    if(OrbitReel)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("SpaceReel")),true);
    if(OrbitTest)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Circumnavigation")),true);
    RimLight=NewObject<UDirectionalLightComponent>(this,TEXT("ReflectedAtmosphere"));
    RimLight->SetupAttachment(RootComponent);
    RimLight->SetMobility(EComponentMobility::Movable);
    RimLight->SetCastShadows(false);
    RimLight->SetLightColor(FLinearColor(.41,.68,1.));
    RimLight->SetVisibility(false);RimLight->RegisterComponent();
    MoonLight=NewObject<UDirectionalLightComponent>(this,TEXT("LunarReflection"));
    MoonLight->SetupAttachment(RootComponent);
    MoonLight->SetMobility(EComponentMobility::Movable);
    MoonLight->SetAtmosphereSunLight(false);
    MoonLight->SetCastShadows(false);
    MoonLight->SetLightColor(FLinearColor(.50f,.69f,1.f));
    MoonLight->SetVisibility(false);
    MoonLight->RegisterComponent();
    ClimbFilm=FParse::Param(FCommandLine::Get(),TEXT("ClimbFilm"));
    ClimbReview=ClimbFilm||FParse::Param(FCommandLine::Get(),TEXT("ClimbReview"));
    if(ClimbReview)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Climb")),true);
    AscentTest=FParse::Param(FCommandLine::Get(),TEXT("AscentCheck"));
    if(AscentTest)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Ascent")),true);
}
void AExplorer::UpdateHighSky(){
    if(!HighSky||!Lens)return;
    const FVector eye=Lens->GetComponentLocation()*.01;
    const FVector eyeCentred=eye-FVector(2370.,0.,-Cape::WorldRadius);
    const double altitude=Exosphere?eyeCentred.Size()-Cape::WorldRadius:eye.Z;
    const bool active=altitude>8650.;
    if(HighActive!=active){
        HighActive=active;
        auto& blend=Lens->PostProcessSettings.WeightedBlendables.Array;
        if(active)blend.Emplace(1.f,HighSky.Get());
        else blend.RemoveAll([this](const FWeightedBlendable& w){return w.Object==HighSky;});
    }
    if(!active){StarAdaptation=0.;return;}
    auto set=[this](const TCHAR* name,const FVector& v){
        HighSky->SetVectorParameterValue(name,FLinearColor(v.X,v.Y,v.Z,1.f));
    };
    const FRotationMatrix axes(Lens->GetComponentRotation());
    const double lens=FMath::Tan(FMath::DegreesToRadians(Lens->FieldOfView*.5));
    int32 width=0,height=0;
    if(auto* pc=Cast<APlayerController>(GetController()))pc->GetViewportSize(width,height);
    const double aspect=Lens->bConstrainAspectRatio||height<1?Lens->AspectRatio:double(width)/height;
    set(TEXT("LensForward"),axes.GetUnitAxis(EAxis::X));
    set(TEXT("LensRight"),axes.GetUnitAxis(EAxis::Y)*lens);
    set(TEXT("LensUp"),axes.GetUnitAxis(EAxis::Z)*(lens/FMath::Max(.1,aspect)));
    set(TEXT("SkyParams"),FVector(lens*2./FMath::Max(480,width),SkySeconds,Spirit&&Riding&&Spirit->SpacePath.Remote?1.:0.));
    // Meter only luminous objects. Integrate the visible illuminated
    // fraction of the globe through the actual lens, including cropped
    // limbs, above the poles and in a tilted/rolled camera. No GPU readback.
    const FVector up=eyeCentred.GetSafeNormal();
    const FVector view=axes.GetUnitAxis(EAxis::X);
    const FVector right=axes.GetUnitAxis(EAxis::Y);
    const FVector top=axes.GetUnitAxis(EAxis::Z);
    const double halfY=lens/FMath::Max(.1,aspect);
    const double scale=FMath::Clamp(Cape::WorldRadius/eyeCentred.Size(),.0001,.9999999);
    const double horizon=FMath::Sqrt(1.-scale*scale);
    const double footprint=FMath::Max(.00008,scale*halfY*.135);
    double coverage=0.,radiance=0.,weights=0.;
    for(int j=-4;j<=4;j++)for(int i=-8;i<=8;i++){
        const double x=double(i)/8.5,y=double(j)/4.5;
        const FVector dir=(view+right*(x*lens)+top*(y*halfY)).GetSafeNormal();
        const double weight=1.-.235*(x*x+y*y);
        const double c=-(dir|up);
        const double amount=weight*FMath::SmoothStep(horizon-footprint,horizon+footprint,c);
        weights+=weight;
        if(amount<.00001)continue;
        const double nearSide=c-FMath::Sqrt(FMath::Max(0.,c*c-horizon*horizon));
        const FVector normal=(up+dir*nearSide).GetSafeNormal();
        coverage+=amount;
        radiance+=amount*FMath::SmoothStep(-.11,.59,normal|SpaceSun);
    }
    coverage/=weights;
    radiance/=weights;
    // The sun still closes the pupil just beyond the frame. Planetary
    // eclipses and the finite lunar disc reopen it without a camera cut.
    const double dotSun=view|SpaceSun;
    const double sunEdge=FMath::Max(FMath::Abs(SpaceSun|right)/lens,FMath::Abs(SpaceSun|top)/halfY);
    const double sunField=1.-FMath::SmoothStep(.94,1.48,sunEdge/FMath::Max(.01,dotSun));
    const FVector moonRay=MoonKm-eyeCentred*.001;
    const double moonSize=FMath::Asin(FMath::Min(.999,Cape::WorldRadius*.00039/FMath::Max(1.,moonRay.Size())));
    const double angle=FMath::Acos(FMath::Clamp(moonRay.GetSafeNormal()|SpaceSun,-1.,1.));
    const double sunGap=FMath::Asin(FMath::Clamp(up|SpaceSun,-1.,1.))+FMath::Asin(horizon);
    const double exposedSun=sunField*FMath::SmoothStep(.02,.23,dotSun)
        *FMath::SmoothStep(-.009775,.009775,sunGap)*FMath::SmoothStep(moonSize-.009775,moonSize+.009775,angle);
    const double facing=up|view;
    const double centre=FMath::SmoothStep(horizon-footprint,horizon+footprint,-facing);
    const double emptySky=FMath::Exp(-46.*coverage-168.*radiance-7.*exposedSun-4.6*centre);
    // A small crescent still has visual priority. Reveal the dust lanes
    // only after the camera clears the horizon and looks out into space.
    const double outward=FMath::SmoothStep(-.21,.43,facing);
    const double target=emptySky*(.28+.72*FMath::SmoothStep(-.5,.13,facing));
    const double dt=FMath::Clamp(double(GetWorld()->GetDeltaSeconds()),0.,.1);
    if(StarAdaptation<0.)StarAdaptation=target;
    StarAdaptation+=(target-StarAdaptation)*(1.-FMath::Exp(-dt*(target<StarAdaptation?31.:1.52)));
    const double pupil=FMath::Min(StarAdaptation,target+.027);
    set(TEXT("Vision"),FVector(pupil,outward*emptySky,radiance));
    set(TEXT("SunDir"),SpaceSun);
    set(TEXT("MoonCenter"),MoonKm);
    set(TEXT("OriginKm"),Exosphere?eyeCentred*.001:FVector(eye.X-2370.,eye.Y,eye.Z+Cape::WorldRadius)*.001);
    double heat=0.;
    if(Riding&&Spirit)heat=Cape::Ramp(2500,9500,-Spirit->VelocityZ)*Cape::Ramp(14000,46500,altitude)*(1.-Cape::Ramp(86000,142000,altitude));
    set(TEXT("Env"),FVector(Cape::WorldRadius*.001,altitude*.001,heat));
}

// A regression test fed exclusively through the existing key bindings. No
// bookmarks, pose overrides, camera cuts, direct movement or speed injection.
void AExplorer::CheckAscent(APlayerController* pc){
    auto& dragon=*Spirit;
    const double z=dragon.Head.Z;
    const double lensZ=Lens->GetComponentLocation().Z*.01;
    auto key=[pc](FKey k,bool down){pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,down?IE_Pressed:IE_Released,down?1.f:0.f));};
    auto shot=[&](){
        const FString path=FPaths::ProjectSavedDir()/TEXT("Ascent")/FString::Printf(TEXT("Cape-%02d.png"),++AscentSamples);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(path),false,false);
        UE_LOG(LogTemp,Display,TEXT("ASCENT shot=%d f=%d head=%s eye=%.1f tilt=%.1f lens=%.1f radial=%.2f sky=%d"),AscentSamples,Frame,*dragon.Head.ToString(),lensZ,dragon.Tilt,Lens->GetComponentRotation().Pitch,dragon.VelocityZ,HighActive);
    };
    if(Frame==55){shot();key(EKeys::E,true);AscentStage=1;}
    if(Frame>55){
        const double gap=FMath::Abs(z-AscentPrev);
        if(!Riding||dragon.Head.ContainsNaN()||!FMath::IsFinite(lensZ)||gap>8000.||FMath::Abs(lensZ-z)>230.||Loong!=dragon.Mesh)++BadKeys;
        if((lensZ>10000.&&!HighActive)||(lensZ<8000.&&HighActive))++BadKeys;
        AscentPeak=FMath::Max(z,AscentPeak);
        if(AscentStage==1){
            for(double threshold:{1200.,4100.,7350.,9400.,15600.,30000.,90000.,195000.,300000.,485000.})
                if(AscentPrev<threshold&&z>=threshold)shot();
            if(z>=810000.){key(EKeys::E,false);AscentStage=2;AscentMark=Frame;shot();}
        }else if(AscentStage==2){
            if(Frame==AscentMark+36)shot();
            if(Frame>=AscentMark+54){key(EKeys::X,true);AscentStage=3;}
        }else if(AscentStage==3){
            for(double threshold:{660000.,310000.,125000.,60000.,29000.,17500.,9300.,6400.,2900.,1250.})
                if(AscentPrev>threshold&&z<=threshold)shot();
            if(z<1050.){key(EKeys::X,false);AscentStage=4;AscentMark=Frame;}
        }else if(AscentStage==4&&Frame==AscentMark+44)shot();
    }
    AscentPrev=z;
    if(Frame%300==0)UE_LOG(LogTemp,Display,TEXT("ASCENT_PROGRESS frame=%d stage=%d h=%.1f"),Frame,AscentStage,z);
    if(Frame>32000||(AscentStage==4&&Frame>AscentMark+49)){
        if(AscentPeak<800000.||AscentStage!=4||HighActive||z>1100.||AscentSamples!=24)++BadKeys;
        UE_LOG(LogTemp,Display,TEXT("ASCENT_DONE shots=%d peak=%.1f end=%.1f stage=%d failed=%d"),AscentSamples,AscentPeak,z,AscentStage,BadKeys);
        FPlatformMisc::RequestExit(false);
    }
}

// A continuous controller-driven take from the coast. The film and the
// review share the same inputs, timing and camera as normal play.
void AExplorer::CheckClimb(){
    APlayerController* pc=Cast<APlayerController>(GetController());
    if(!pc||!Spirit)return;
    auto key=[pc](FKey k,bool down){pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,down?IE_Pressed:IE_Released,down?1.f:0.f));};
    auto& d=*Spirit;
    const double h=d.Head.Z;
    const FVector loc=Loong->GetComponentLocation()*.01;
    const FVector eye=Lens->GetComponentLocation()*.01;
    if(Frame==55)key(EKeys::E,true);
    if(ClimbEnd==0&&h>=216000.){key(EKeys::E,false);ClimbEnd=Frame;}
    const int elapsed=Frame-ClimbEnd;
    if(ClimbEnd>0){
        if(elapsed==54)key(EKeys::W,true);
        if(elapsed==103)key(EKeys::M,true);
        if(elapsed==204)key(EKeys::M,false);
    }
    if(!Riding||loc.ContainsNaN()||eye.ContainsNaN()||(eye-loc).Size()>160.||
       (Frame>55&&h<AscentPrev-2.&&ClimbEnd==0)||(h>32000.&&!Exosphere))++BadKeys;
    bool sample=Frame==53||(ClimbEnd>0&&(elapsed==49||elapsed==185||elapsed==268));
    for(double mark:{1000.,2300.,3200.,4900.,6500.,8100.,11000.,15000.,21000.,24900.,26300.,32000.,42000.,55000.,72000.,86000.,100000.,117000.,145000.,183000.,215000.})
        if(h>=mark&&AscentPrev<mark)sample=true;
    if(sample){
        ++AscentSamples;
        UE_LOG(LogTemp,Display,TEXT("CLIMB_SHOT %d frame=%d h=%.2f speed=%.1f moon_km=%s phase=%.3f alignment=%.3f bad=%d"),
               AscentSamples,Frame,h,d.VelocityZ,*MoonKm.ToString(),MoonPhase,Lens->GetForwardVector()|(MoonKm-(eye-FVector(2370.,0.,-Cape::WorldRadius))*.001).GetSafeNormal(),BadKeys);
    }
    if(Frame>=12&&(ClimbEnd==0||elapsed<=269)&&(ClimbFilm||sample)){
        const FString name=ClimbFilm?FString::Printf(TEXT("Rise-%04d.png"),FilmFrame++):FString::Printf(TEXT("Sky-%02d.png"),AscentSamples);
        const FString path=FPaths::ProjectSavedDir()/TEXT("Climb")/name;
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(path),false,false);
    }
    AscentPrev=h;
    if(Frame>13200||(ClimbEnd>0&&elapsed>277)){
        if(!ClimbEnd||AscentSamples!=25||h<210000.||h>233000.)++BadKeys;
        UE_LOG(LogTemp,Display,TEXT("CLIMB_DONE shots=%d frames=%d h=%.1f release=%d bad=%d"),AscentSamples,FilmFrame,h,ClimbEnd,BadKeys);
        FPlatformMisc::RequestExit(false);
    }
}
