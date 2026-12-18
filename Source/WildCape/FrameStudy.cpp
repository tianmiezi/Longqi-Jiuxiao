#include "Cape.h"
#include "FlightPaths.h"
#include "Engine/GameViewportClient.h"
#include "ImageUtils.h"
#include "CapeField.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "RenderTimer.h"
#include "Components/DirectionalLightComponent.h"
#include "DynamicRHI.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"

// Fixed input replay. Wall intervals are measured independently of simulation
// time. Record draw/RHI/GPU counters as reported (these can lag by a few frames).
void AExplorer::StudyFrames(APlayerController* pc){
 const int step=Frame-1;
 const bool island=Cape::LQ::Active();
#include "IslandSurvey.inl"
 if(island&&FParse::Param(FCommandLine::Get(),TEXT("VistaTour"))){
    if(!step){
        UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,
            [this](int32 w,int32 h,const TArray<FColor>& colors){
                TArray64<uint8> data;
                const FString file=FPaths::ChangeExtension(FScreenshotRequest::GetFilename(),TEXT("jpg"));
                if(colors.Num()!=w*h||!FImageUtils::CompressImage(data,TEXT("jpg"),FImageView(colors.GetData(),w,h),97)
                   ||!FFileHelper::SaveArrayToFile(data,*file)){
                    if(++BadKeys<4)UE_LOG(LogTemp,Warning,TEXT("TRANSIT_FAIL write frame %s"),*file);
                }
            });
    }

    const int t=step%252,k=step/252;
    const FString dir=FPaths::ProjectSavedDir()/TEXT("VistaTour");
    if(k==6){
       UE_LOG(LogTemp,Display,TEXT("TOUR_END frames=%d failed=%d"),step,BadKeys);
       Measure=false;FPlatformMisc::RequestExit(false);return;
    }
    if(!t){
       Riding=false;Loong->SetVisibility(false);GotoView(k==2||k==3?3:4);
       IFileManager::Get().MakeDirectory(*dir,true);
    }
    const double u=FMath::Max(0.,(t-72.)/179.);
    FVector eye;
    FRotator aim;
    if(k<4){
       // Follow the same open routes available to a rider. Smooth only
       // the survey camera, leaving all ride controls untouched.
       const double d=k==0?5040.+1370.*u:k==1?7380.+767.*u:k==2?3040.+1375.*u:4390.+1510.*u;
       const int line=k<2?5:6;
       const double agl=k==0?25.:k==1?137.-39.*u:k==2?27.+24.*u:66.-28.*u;
       auto follow=[&](double distance){
          FVector2D p(0.,0.),forward;
          LongqiPaths::At(line,FMath::Min(distance,line==5?8330.:8540.),p,forward);
          return FVector(p.X,p.Y,Cape::LQ::Ground(p.X,p.Y));
       };
       eye=FVector::ZeroVector;
       for(int i=-6;i<=6;i++)eye+=follow(d+15.*i)/13.;
       eye.Z+=agl;
       aim=FRotator(k==0?-4.:k==1?-11.-13.*u:k==2?5.-19.*FMath::SmoothStep(.015,.50,u):-13.,
           k<2?(k==0?151.+6.*u:158.):k==2?61.-11.*u:50.-27.*u,0.);
    }else if(k==4){
       eye=FVector(-6540.+654.*u,-9410.+779.*u,3920.-414.*u);
       aim=FRotator(-27.+14.*u,49.+15.*u,0.);
    }else{
       eye=FVector(-5920.+754.*u,-8290.+1257.*u,3620.-825.*u);
       aim=FRotator(-32.+4.*u,61.+7.*u,0.);
    }
    Lens->SetWorldLocationAndRotation(eye*100.,aim);Lens->SetFieldOfView(72.);
    SkySeconds+=1./30.;
    LongqiTrees();GroundCover();Waterline();RefreshSight();UpdateHighSky();
    if(t>=72){
       if(t%15==0)UE_LOG(LogTemp,Display,TEXT("TOUR key=%d frame=%d gap=%.2f"),k,t,eye.Z-Cape::LQ::Ground(eye.X,eye.Y));
       FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(dir/FString::Printf(TEXT("Pass-%d-%03d.png"),k,t-72)),false,false);
    }
    return;
 }
 if(island&&FParse::Param(FCommandLine::Get(),TEXT("VistaViews"))){
    struct View {int daylight;double x,y,h,yaw,pitch,fov;};
    static const View views[]={
       {3,-1452,2353,23,103,-3,71},{3,-3854,4942,17,158,-4,70},
       {4,-5010,5455,136,162,-19,64},{4,-5956,5480,87,18,-11,71},
       {3,-3006,6683,37,53,11,71},{3,-2565,7350,21,61,-9,73},
       {3,-2463,8298,45,39,-8,68},{3,-1763,9014,23,29,-6,72},
       {4,920,10240,7.6,-152,-6,70},{4,870,10202,5.7,170,-5,73},
       {3,2540,10647,512,-164,-18,74},{4,3743,14640,2940,-117,-39,74},
       {4,-7970,-11140,91,84,17,74},{3,-7600,-8570,125,-99,-8,80},
       {4,-7000,-11950,2340,89,-25,69},{3,-6510,-9140,454,44,-25,67},
       {4,-6200,-8780,29,56,-6,71},{4,-5660,-7910,206,66,-29,75},
       {4,-5170,-7050,177,67,-29,68},{3,-4860,-5925,394,53,-32,66},
       {3,-1655,-6510,3110,196,-19,69},{4,-6080,-8620,-36,56,-26,76},
       {4,16182,1476,-19,0,-9,80},{2,412,1201,-19,0,-8,79},
       {4,-1386,10208,13,8,-3,67},{4,2085,10690,42,-165,-8,68},
       {3,-1613,2984,179,125,-13,66},{4,-5434,5580,-11,170,-6,76}
    };
    constexpr int length=87;
    const int k=step/length,t=step%length;
    if(k>=int(UE_ARRAY_COUNT(views))){
       UE_LOG(LogTemp,Display,TEXT("VISTA_END frames=%d"),step);Measure=false;FPlatformMisc::RequestExit(false);return;
    }
    const auto& v=views[k];const auto dir=FPaths::ProjectSavedDir()/TEXT("Vista");
    if(!t){Riding=false;Loong->SetVisibility(false);GotoView(v.daylight);IFileManager::Get().MakeDirectory(*dir,true);}
    const double level=Cape::LQ::Datum(v.x,v.y);
    const FVector eye(v.x,v.y,FMath::Max(double(Cape::Height(v.x,v.y)),level)+v.h);
    Lens->SetWorldLocationAndRotation(eye*100.,FRotator(v.pitch,v.yaw,0.));Lens->SetFieldOfView(v.fov);
    SkySeconds+=1./30.;
    LongqiTrees();GroundCover();Waterline();RefreshSight();UpdateHighSky();
    if(t==length-3){
        auto count=[](const auto& tiles){
           int n=0;
           for(auto& pair:tiles)for(auto& weak:pair.Value)if(auto* q=weak.Get())n+=q->GetInstanceCount();
           return n;
        };
        int gardens=0;for(auto& key:ReefKeys)if(key.X!=MAX_int32)gardens++;
        UE_LOG(LogTemp,Display,TEXT("VISTA_SHOT id=%d z=%.1f water=%.1f wet=%d flowers=%d banks=%d herbs=%d woods=%d ridge=%d reef=%d fish=%d"),k,eye.Z,level,int(Submerged),count(BloomTiles),count(BankTiles),count(HerbTiles),count(IslandPatches),count(RidgeTiles),gardens,FishDrawn);
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(dir/FString::Printf(TEXT("Site-%02d.png"),k)),false,false);
    }
    return;
 }
 if(island&&FParse::Param(FCommandLine::Get(),TEXT("ParkViews"))){
    struct ParkView{int light;double x,y,agl,yaw,pitch,fov;};
    static const ParkView views[]={
       {4,-2390,10416,2.15,-167,-8,70},{3,1830,9890,3.42,-119,-9,64},
       {3,-1450,10210,12,-122,-4,67},{4,3040,10385,43,53,-7,76},
       {3,4850,9450,248,-167,-9,74},{4,4270,12380,1470,-131,-28,74},
       {4,-3210,9100,5,-34,-6,66},{4,-440,10180,3.68,-84,-5,71},
       {4,-7788,-9580,71,-93,9,76},{3,-7960,-10770,113,81,5,68},
       {4,-8070,-11820,837,79,-21,71},{4,-3230,-12360,3420,131,-19,74},
       {3,-5590,-4720,2360,-112,-12,69},{4,-7970,-11140,91,84,17,74},
       {3,-7600,-8570,125,-99,-8,80},{3,-4350,12550,135,-55,-19,62},
       {4,-7990,-10525,188,80,3,71},{3,-1700,11580,5.4,-61,1,68},
       {4,-1180,10600,4.1,-88,0,66},{3,-7950,-11300,12,89,-2,72},
       {4,-6930,-13580,2770,99,-15,64},{4,2450,11230,45,-62,-5,74}
    };
    const int duration=35,k=step/duration,frame=step%duration;
    if(k>=int(UE_ARRAY_COUNT(views))){
       UE_LOG(LogTemp,Display,TEXT("PARK_END frames=%d"),step);Measure=false;FPlatformMisc::RequestExit(false);return;
    }
    const auto& c=views[k];
    const auto dir=FPaths::ProjectSavedDir()/TEXT("ParkViews");
    if(!frame){Riding=false;Loong->SetVisibility(false);GotoView(c.light);IFileManager::Get().MakeDirectory(*dir,true);}
    const FVector loc(c.x,c.y,FMath::Max(double(Cape::Height(c.x,c.y)),Cape::LQ::Datum(c.x,c.y))+c.agl);
    Lens->SetWorldLocationAndRotation(loc*100.,FRotator(c.pitch,c.yaw,0.));Lens->SetFieldOfView(c.fov);
    SkySeconds+=1./30.;
    LongqiTrees();GroundCover();Waterline();RefreshSight();UpdateHighSky();
    if(frame==33){
       int count=0;
       for(auto& tile:BloomTiles)for(auto& weak:tile.Value)if(auto* flowers=weak.Get())count+=flowers->GetInstanceCount();
       UE_LOG(LogTemp,Display,TEXT("PARK_VIEW id=%d z=%.2f clumps=%d blossoms=%d"),k,loc.Z,count,count*48);
       FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(dir/FString::Printf(TEXT("Vista-%02d.png"),k)),false,false);
    }
    return;
 }
 if(island&&FParse::Param(FCommandLine::Get(),TEXT("RiverRun"))){
    const bool film=FParse::Param(FCommandLine::Get(),TEXT("RiverFilm"));
    const int duration=film?157:300;
    // The hanging lake was extended during the grotto build. Preserve the
    // original control samples and allow two more seconds to exit the lip.
    const int extra=(!film&&FParse::Param(FCommandLine::Get(),TEXT("LongBrink")))?60:0;
    const int site=step<6*duration?step/duration:step<6*duration+extra?5:(step-extra)/duration;
    const int t=step-site*duration-(site>5?extra:0);
    auto& d=*Spirit;
    if(site>=7){UE_LOG(LogTemp,Display,TEXT("RIVER_END frames=%d"),step);
       Measure=false;FPlatformMisc::RequestExit(false);return;
    }
    const auto dir=FPaths::ProjectSavedDir()/(film?TEXT("RiverReel"):TEXT("Waterway"));
    if(!t){
       Riding=true;
       IFileManager::Get().MakeDirectory(*dir,true);
       if(site<3)LongqiStop(site+7);
       else{
          static constexpr double station[][4]={{15662.,1611.,-13.2,4.},{3855.,876.,9.,2.},{6320.,1193.,-1.5,3.},{8198.,1853.,1.9,9.}};
          const double* at=station[site-3];
          GotoView(int(at[3]));
          const FVector p(at[0],at[1],Cape::LQ::Datum(at[0],at[1])+1.14);
          d.Place(p,at[2],0.);d.Travel(Eastern::ETravel::Swim);d.Swim=1.;d.Sub=0.;d.Head=p;
          d.Speed=d.Desired=18.;d.Prime();d.Cut(0);
       }
    }
    const int diveAt=film?50:68;
    if((film?(site==2||site==3):site<5)&&(t==diveAt||t==diveAt+1||t==210||t==211))
       pc->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::B,(t==diveAt||t==210)?IE_Pressed:IE_Released,1.f));
    LongqiTrees();GroundCover();d.Tick(pc,1./30.);Waterline();RefreshSight();UpdateHighSky();
    const double sheet=Cape::LQ::Datum(d.Head);
    const double bed=Cape::Height(d.Head.X,d.Head.Y);
    UE_LOG(LogTemp,Display,TEXT("RIVER_FRAME %d %d %d %.3f %.3f %.3f %.3f %.3f %.3f %d"),site,t,int(d.Mode),d.Head.X,d.Head.Y,d.Head.Z,sheet,bed,
       PlaneHeight-Lens->GetComponentLocation().Z*.01,int(Submerged));
    if(film?t>=37:(t==47||t==111||t==173||t==275)){
       const FString file=FPaths::ConvertRelativePathToFull(dir/FString::Printf(TEXT("Flow-%d-%03d.png"),site,t));
       FScreenshotRequest::RequestScreenshot(file,false,false);
    }
    return;
 }
 if(island&&FParse::Param(FCommandLine::Get(),TEXT("Optics"))){
    const bool sequence=FParse::Param(FCommandLine::Get(),TEXT("OpticsFilm"));
    struct View {int light;double x,y,z,yaw,pitch,fov;};
    static const View views[]={
       {3,7550,1350,332,-169,3,55},{16,7000,1160,251,178,15,74},
       {3,7105,1565,495,-147,-13,70},{3,6530,1624,690,-80,-42,73},{3,6452,1161,541,7,-17,75},
       {3,6819,1250,192,-152,26,85},{4,16160,1476,27,5,-52,73},{2,481,1200,563,0,-48,76},
       {4,16186,1461,84,31,-69,64},{2,540,1172,549,32,-29,78},
       {4,16182,1476,-19,0,-9,80},{2,412,1201,521,0,-8,79},{4,14900,1780,59,-170,-36,68},
       {3,7063,1219,205,-173,5,83},{3,6892,991,361,146,3,69},
       {2,2010,576,589,27,-11,68},{9,7900,1793,184,14,-5,65},{17,-1543,-3035,925,98,-15,71},
       {2,3970,870,568,15,-6,65},{3,10960,1742,122,-51,-7,69},{3,6430,1195,577,0,-28,74},
       {9,8020,1841,149,3,9,68},{9,8146,1853,144,3,13,80},{3,8498,1874,164,-175,7,68},
       {3,6900,1123,252,174,14,74},{3,6568,1690,887,-96,-54,67},
       {3,6830,1030,532,157,-24,79},{3,6535,1114,331,42,-4,82},
       {3,6202,1169,532,1,-10,77},{3,6383,1161,482,-174,11,78},
       {3,6872,1444,198,4,5,76},{3,7011,1451,196,9,12,76},
       {3,7055,1231,163,-173,13,76},{3,7191,1502,420,-141,-16,80},
       {3,6932,1196,177,-174,19,82},{3,6856,1224,166,-157,9,76},
       {3,6928,1446,192.7,22,13,78},{3,6910,1447,195,4,5,77},
       {3,6473,1143,320,1,1,82},{3,6500,1132,315,9,5,92},
       {3,6530,1113,323,28,7,91},{3,6537,1153,313,-19,6,85},
       {3,6439,1138,322,2,-2,80},{3,6543,1147,316,179,5,84},
       {3,6653,1140,325,178,1,76},{3,6944,1163,346,179,3,78},
       {3,6605,1454,450,-105,-14,80},{3,6474,1130,491,-6,-10,82},
       {3,6510,1142,322,180,1,82},{3,6480,1142,322,180,1,82},
       {3,6440,1142,322,180,1,82},{3,6505,1165,318,-15,6,84},
       {3,6462,1142,317,0,3,76},{3,6473,1154,314,-7,6,83},
       {3,6520,1118,315,31,3,78},{3,6564,1145,314,181,4,82},
       {3,6627,1023,297,98,0,81},{3,6701,1351,396,-132,-28,74},
       {3,6753,1062,358,168,-17,82},{3,6657,1121,470,175,-42,78},
       {3,6663,1287,286,-117,-7,86},{3,6844,1347,520,-150,-24,77},
       {3,6664,1188,303,-144,-24,78},{3,6574,1141,320,0,2,82}};
    const bool valley=FParse::Param(FCommandLine::Get(),TEXT("ValleyViews")),water=FParse::Param(FCommandLine::Get(),TEXT("WaterViews")),cliff=FParse::Param(FCommandLine::Get(),TEXT("FallViews"));
    const bool inspectFalls=FParse::Param(FCommandLine::Get(),TEXT("VeilStudy"));
    const bool grotto=inspectFalls||FParse::Param(FCommandLine::Get(),TEXT("GrottoStudy"));
    const bool forest=grotto||FParse::Param(FCommandLine::Get(),TEXT("CanopyStudy"));
    const int duration=inspectFalls?23:forest?31:sequence?152:48;
    const int k=step/duration,frame=step%duration;
    static constexpr int scenes[]={0,2,23,6,7,10};
    const bool onlyFalls=sequence&&FParse::Param(FCommandLine::Get(),TEXT("VeilFilm"));
    static constexpr int cliffs[]={0,2,13,1,3,5,14,4};
    static constexpr int forestShots[]={0,2,24,25,26,27,28,29,30,31,32,33,34,35,36,37};
    static constexpr int gallery[]={0,2,38,39,40,41,42,43,44,45,46,47,24,32,33,26,48,49,50,51,52,53,54,55};
    static constexpr int cascade[]={2,45,46,52,39,26,56,57,58,59,60,61,62,63,0,38,44};
    if(k>=(inspectFalls?UE_ARRAY_COUNT(cascade):grotto?UE_ARRAY_COUNT(gallery):forest?UE_ARRAY_COUNT(forestShots):onlyFalls?2:sequence?UE_ARRAY_COUNT(scenes):cliff?UE_ARRAY_COUNT(cliffs):water?7:valley?9:UE_ARRAY_COUNT(views))){
       UE_LOG(LogTemp,Display,TEXT("OPTICS_END frames=%d"),step);
       Measure=false;FPlatformMisc::RequestExit(false);return;
    }
    const int id=inspectFalls?cascade[k]:grotto?gallery[k]:forest?forestShots[k]:sequence?scenes[k]:cliff?cliffs[k]:water?6+k:valley?15+k:k;
    const auto& c=views[id];
    const auto dir=FPaths::ProjectSavedDir()/(inspectFalls?TEXT("VeilStudy"):grotto?TEXT("GrottoStudy"):forest?TEXT("CanopyStudy"):sequence?TEXT("FlowReel"):TEXT("Optics"));
    if(!frame){
       Riding=false; Loong->SetVisibility(false);GotoView(c.light);
       IFileManager::Get().MakeDirectory(*dir,true);
    }
    const double u=sequence?FMath::Max(0.,(frame-32.)/119.):0.;
    FVector loc(c.x,c.y,c.z);
    if(grotto&&Cape::LQ::Grotto::Under(loc))loc=Cape::LQ::Grotto::Constrain(loc,1.85);
    const FRotator rot(c.pitch,c.yaw,0.);
    const FVector shift=rot.Vector()*(u*(k==0?280.:k==1?132.:k==2?135.:k==5?29.:12.));
    Lens->SetWorldLocationAndRotation((loc+shift)*100.,rot);
    Lens->SetFieldOfView(c.fov);
    LongqiTrees();GroundCover();Waterline();RefreshSight();UpdateHighSky();
    if(inspectFalls?frame==21:forest?frame==28:sequence?frame>=32:frame==43){
       const FString file=FPaths::ConvertRelativePathToFull(dir/FString::Printf(TEXT("View-%02d-%03d.png"),id,frame));
       FScreenshotRequest::RequestScreenshot(file,false,false);
    }
    return;
 }
 const bool surge=island&&FParse::Param(FCommandLine::Get(),TEXT("SurgeRun"));
 const bool movie=surge&&FParse::Param(FCommandLine::Get(),TEXT("BasinMovie"));
 const bool gardens=island||FParse::Param(FCommandLine::Get(),TEXT("EastGarden"));
 const bool giants=gardens||FParse::Param(FCommandLine::Get(),TEXT("Elders"));
 const int t=step%240, route=(step/240)%6;
 const double now=FPlatformTime::Seconds();
 if(!step){
   MeasureRows=TEXT("route,frame,ms,game,draw,rhi,gpu,grass,dragon,water,sight,depth,speed,under,fishms,activefish,drawnfish\n");
   FParse::Value(FCommandLine::Get(),TEXT("FrameLaps="),MeasureLaps);
   MeasureLaps=FMath::Clamp(MeasureLaps,1,10);
   MeasureRows.Reserve(200000*MeasureLaps);
 }else{
   auto ms=[](uint32 ticks){return FPlatformTime::ToMilliseconds(ticks);};
   MeasureRows+=FString::Printf(TEXT("%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.2f,%.2f,%d,%.3f,%d,%d\n"),
     ((step-1)/240)%6,(step-1)%240,(now-MeasureStart)*1000.,ms(GGameThreadTime),ms(GRenderThreadTime),ms(GRHIThreadTime),
     ms(RHIGetGPUFrameCycles()),MeasureGrass,MeasureDragon,MeasureWater,MeasureSight,PlaneHeight-Lens->GetComponentLocation().Z*.01,Spirit->Speed,int(Submerged),FishTime,FishActive,FishDrawn);
 }
 if(!t)UE_LOG(LogTemp,Display,TEXT("FRAME_REPLAY step=%d elapsed=%.2f"),step,step?now-MeasureBegin:0.);
 if(step>=1440*MeasureLaps){
    const auto path=FPaths::ProjectSavedDir()/(movie?TEXT("BasinMovie.csv"):surge?TEXT("SurgeFlight.csv"):island?TEXT("LongqiFlight.csv"):gardens?TEXT("GardenFlight.csv"):giants?TEXT("Elders.csv"):FParse::Param(FCommandLine::Get(),TEXT("Woodland"))?TEXT("AlpineFrames.csv"):TEXT("FrameStudy.csv"));
    if(!FFileHelper::SaveStringToFile(MeasureRows,*path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
       UE_LOG(LogTemp,Error,TEXT("Cannot write %s"),*path);
    Measure=false;
    FPlatformMisc::RequestExit(false);return;
 }
 if(!step)MeasureBegin=now;
 MeasureStart=now;
 auto& d=*Spirit;
 if(island)LongqiTrees();
 GroundCover();
 double ts=FPlatformTime::Seconds();
 MeasureGrass=(ts-now)*1000.;
 if(!t&&surge){
    LongqiStop(route);
    IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(movie?TEXT("BasinMovie"):TEXT("SurgeFlight"))),true);
 }else if(!t&&gardens){
    constexpr int marks[]={0,2,4,5,6,8};
    constexpr int course[]={0,2,3,4,7,15};
    auto site=island?course[route]:marks[route];
    GotoView(site);
    const auto view=Lens->GetComponentRotation();
    const auto start=Lens->GetComponentLocation()*.01+FVector(0.,0.,6.);
    d.Place(start,view.Yaw,view.Pitch);
    d.Cut(0);
    if(!route)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/(surge?TEXT("SurgeFlight"):island?TEXT("LongqiFlight"):TEXT("GardenFlight"))),true);
    UE_LOG(LogTemp,Display,TEXT("GARDEN_RUN site=%d elevation=%.2f"),site+1,d.Head.Z);
 }else if(!t&&giants){
    constexpr int anchors[]={0,1,4,5,6,8};
    GotoView(anchors[route]);
    FRotator view=Lens->GetComponentRotation();
    auto pos=Lens->GetComponentLocation()*.01;
    // Fly the centre of the main grove, the split leaders, the coastal
    // stand and two traverses of the rebuilt wall. Keep normal avoidance.
    if(route==1){pos=FVector(1308.,-737.,129.);view=FRotator(-5.,90.,0);}
    if(route>=4)view.Yaw+=63.;
    d.Place(pos,view.Yaw,view.Pitch);
    d.Cut(0);
    if(!route)IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Ancient")),true);
    UE_LOG(LogTemp,Display,TEXT("ELDER_RUN site=%d elevation=%.2f"),anchors[route]+1,d.Head.Z);
 }else if(!t&&FParse::Param(FCommandLine::Get(),TEXT("Woodland"))){
    // A separate, repeatable rider benchmark, through the actual forest
    // and the north wall. Leave the original six routes unchanged.
    constexpr int marks[]={0,1,3,5,6,9};
    GotoView(marks[route]);
    auto view=Lens->GetComponentRotation();
    d.Place(Lens->GetComponentLocation()*.01+FVector(0,0,14.),view.Yaw,view.Pitch);
    d.Cut(0);
    UE_LOG(LogTemp,Display,TEXT("FLORA_RIDE %d site=%d z=%.1f"),route,marks[route]+1,d.Head.Z);
 }else if(!t){
    if(route==0&&step){d.Place({-315.,12.,134.},13.5,2.2);d.Cut(0);}
    if(route==1){d.Place({-7350.,-9120.,458.},151.,0.);d.Cut(0);}
    if(route==2)d.Bookmark(2);
    if(route==3){d.Place({-12900.,3200.,215.},114.,0.);d.Cut(0);d.Speed=d.Desired=138.;}
    if(route==4)d.Bookmark(3);
    if(route==5)d.Bookmark(19);
 }
 auto hold=[&](FKey k,int a,int b){
    if(t==a)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Pressed,1.f));
    if(t==b)pc->InputKey(FInputKeyEventArgs::CreateSimulated(k,IE_Released,0.f));
 };
 if(surge){
    hold(EKeys::W,3,231);
    if(route==2)hold(EKeys::LeftShift,29,204);
    if(route>=4){
       hold(EKeys::X,1,18);
       hold(EKeys::SpaceBar,113,116);
    }
 }else if(route==3){hold(EKeys::LeftShift,3,79);hold(EKeys::X,21,70);hold(EKeys::W,90,235);}
 else{
    hold(EKeys::W,4,235);hold(EKeys::LeftShift,33,228);
    if(route<=1&&!giants){hold(EKeys::D,84,107);hold(EKeys::A,120,144);}
 }
 d.Tick(pc,1./30.);
 if(giants){
    double gap=d.Head.Z-(surge?Cape::Height(d.Head.X,d.Head.Y):d.Ground(d.Head.X,d.Head.Y));
    if(surge){
       FBox extent(ForceInit);
       for(auto* g:{&d.Scales,&d.Silk})for(const auto& v:g->Position)extent+=v;
       const double level=Cape::LQ::Datum(d.Head);
       if(route<2&&!movie){
          double minGap=1.e4,tailGap=1.e4;
          for(auto* g:{&d.Scales,&d.Silk})for(int k=0;k<g->Position.Num();++k){
             FVector p=d.Head+g->Position[k]*.01;
             double gapAt=p.Z-Cape::Height(p.X,p.Y);
             minGap=FMath::Min(minGap,gapAt);
             if(g->Bind[k].Distance>.8*d.Links)tailGap=FMath::Min(tailGap,gapAt);
          }
          UE_LOG(LogTemp,Display,TEXT("SCALE_GAP %d %d %.3f %.3f"),route,t,minGap,tailGap);
       }
       UE_LOG(LogTemp,Display,TEXT("BASIN %d %d %d %.2f %.2f %.2f %.2f %.2f"),route,t,int(d.Mode),level,
          level-Cape::Height(d.Head.X,d.Head.Y),level-d.Head.Z,extent.Min.Z*.01,extent.Max.Z*.01);
    }
    UE_LOG(LogTemp,Display,TEXT("ELDER_SAMPLE %d %d %.2f %.2f %.2f %.2f"),route,t,d.Head.X,d.Head.Y,d.Head.Z,gap);
    if(movie){
       const FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("BasinMovie")/FString::Printf(TEXT("Ride-%d-%03d.png"),route,t));
       FScreenshotRequest::RequestScreenshot(file,false,false);
    }else if(t==22||t==51||t==88||t==129||(surge&&(t==12||t==174||t==220))){
       const FString file=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(surge?TEXT("SurgeFlight"):island?TEXT("LongqiFlight"):gardens?TEXT("GardenFlight"):TEXT("Ancient"))/FString::Printf(TEXT("Fly-%d-%03d.png"),route+1,t));
       FScreenshotRequest::RequestScreenshot(file,false,false);
    }
 }
 double te=FPlatformTime::Seconds();
 Waterline();
 double tw=FPlatformTime::Seconds();
 RefreshSight();
 MeasureDragon=(te-ts)*1000.;MeasureWater=(tw-te)*1000.;MeasureSight=(FPlatformTime::Seconds()-tw)*1000.;
}
