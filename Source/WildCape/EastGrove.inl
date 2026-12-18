{
    TArray<FTransform> assets[EastCount];
    double baseHeights[6];
    for(int id=0;id<6;id++){
        const auto& p=SacredSites[id];
        const double z=Height(p.X,p.Y);
        baseHeights[id]=z;
        assets[id].Emplace(FRotator::ZeroRotator,M(p.X,p.Y,z),FVector(1.));
        UE_LOG(LogTemp,Display,TEXT("EAST_LANDMARK %d site=%d,%d ground=%.2f"),id,p.X,p.Y,z);
    }
    if(Spirit){
        struct FCrownTop{int X,Y,Id; float Z;};
        static constexpr FCrownTop tops[]={
#include "CrownClearance.inl"
        };
        for(const auto& t:tops){
            auto& level=Spirit->Grove.FindOrAdd(FIntPoint(t.X,t.Y));
            level=FMath::Max(level,float(t.Z+baseHeights[t.Id]));
        }
    }
    struct FEastStem{int X,Y,Kind;float Width,Size;int Yaw,Stand;};
    static constexpr FEastStem stems[]={
#include "GardenPlots.inl"
    };
    for(const auto& s:stems){
        const double z=Height(s.X,s.Y);
        const double slope=Face(s.X,s.Y,3.1).Z;
        const double depth=.32+FMath::Clamp((.92-slope)*2.95,0.,.95)*s.Width;
        assets[s.Kind].Emplace(FRotator(0,s.Yaw,0),M(s.X,s.Y,z-depth),FVector(s.Width,s.Width,s.Size));
        if(Probe)UE_LOG(LogTemp,Display,TEXT("EAST_STEM %d %d %d %d %.2f %.3f"),s.Stand,s.Kind,s.X,s.Y,z,slope);
    }
    for(int i=0;i<EastCount;i++){
        if(assets[i].IsEmpty())continue;
        auto* shape=LoadShape(EastName(i));
        if(!shape){UE_LOG(LogTemp,Error,TEXT("Missing %s"),*EastName(i));continue;}
        if(Spirit&&i>=6){
            const auto bounds=shape->GetBoundingBox();
            const double radius=FMath::Max(bounds.GetExtent().X,bounds.GetExtent().Y)*.01;
            for(const auto& item:assets[i]){
                const auto scale=item.GetScale3D();
                Spirit->Plant(item.GetLocation()*.01,bounds.Max.Z*.01*scale.Z,radius*scale.X);
            }
        }
        auto* group=NewObject<UInstancedStaticMeshComponent>(this);
        group->InstancingRandomSeed=425901+i*117;
        group->SetupAttachment(RootComponent);group->SetStaticMesh(shape);
        group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        group->SetCanEverAffectNavigation(false);
        group->SetCullDistances(i<6?940000:332000,i<6?1090000:395000);
        group->SetWorldPositionOffsetDisableDistance(i<6?21800:7500);
        group->RegisterComponent();group->AddInstances(assets[i],false,false,false);
        UE_LOG(LogTemp,Display,TEXT("EASTERN_GROUP %d count=%d"),i,assets[i].Num());
    }
}
