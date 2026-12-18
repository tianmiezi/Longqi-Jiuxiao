// Small, scattered stands in the sheltered valleys. Site selection never
// consumes the random stream of the original 110,753 canopy instances.
{
    struct FSpecimen {int X,Y,Type;float Size;int Angle,Stand;};
    static constexpr FSpecimen grove[]={
#include "GroveSites.inl"
    };
    constexpr double shapes[]={108.4,74.31,89.73};
    constexpr double spreads[]={17.82,21.06,23.32};
    TArray<FTransform> old[4];
    FRandomStream rain(212765);
    TArray<FVector2D> herbs;
    auto plantLeaf=[&](float x,float y,float size,float angle){
        double z=Height(x,y);
        if(z<3.||z>270.||Face(x,y,1.67).Z<.906)return;
        for(const auto& tree:grove)if(FMath::Square(tree.X-x)+FMath::Square(tree.Y-y)<46.)return;
        for(const auto& h:herbs)if(FMath::Square(h.X-x)+FMath::Square(h.Y-y)<6.35)return;
        herbs.Add(FVector2D(x,y));
        old[3].Emplace(FRotator(0,angle,0),M(x,y,z-.18),FVector(size,size,size));
    };
    plantLeaf(1303,-545,1.067,64.);
    plantLeaf(1300,-543,.78,118.);
    plantLeaf(1316,-556,.95,86.);
    for(const auto& t:grove){
        const double z=Height(t.X,t.Y);
        const double height=shapes[t.Type]*t.Size;
        double span=spreads[t.Type]*t.Size;
        auto face=Face(t.X,t.Y,5.);
        // Probe the outer root plate on the finer terrain and bury tips
        // on the downhill side. Their elevation does not follow a tilt.
        double sink=.64;
        for(int k=0;k<16;k++){
            const double a=k*(2.*PI/16.);
            const double r=t.Size*(t.Type==1?7.1:10.5);
            double drop=z-Height(t.X+r*FMath::Cos(a),t.Y+r*FMath::Sin(a));
            sink=FMath::Max(sink,drop-1.46*t.Size+.17);
        }
        old[t.Type].Emplace(FRotator(0,t.Angle,0),M(t.X,t.Y,z-sink),FVector(t.Size));
        if(Probe)UE_LOG(LogTemp,Display,TEXT("ANCIENT_TREE stand=%d pos=%d,%d type=%d base=%.2f height=%.2f sink=%.2f slope=%.3f"),t.Stand,t.X,t.Y,t.Type,z,height,sink,face.Z);
        if(Spirit)Spirit->Plant(FVector(t.X,t.Y,z-sink),height,span);
        int cohorts=rain.RandRange(1,3);
        for(int k=0;k<cohorts;k++){
            double theta=rain.FRandRange(0,2*PI),rad=rain.FRandRange(9,26);
            for(int step=0;step<6;step++){
                double x=t.X+FMath::Cos(theta)*rad+rain.FRandRange(-5.7,5.7);
                double y=t.Y+FMath::Sin(theta)*rad+rain.FRandRange(-5.7,5.7);
                if(Height(x,y)>z+1.42)continue;
                plantLeaf(x,y,rain.FRandRange(.33,.89),rain.FRandRange(-180.,180.));
            }
        }
    }
    for(int k=0;k<4;k++){
        UStaticMesh* mesh=LoadShape(ElderKey(k));
        if(!mesh){UE_LOG(LogTemp,Error,TEXT("Elder shape %d is missing"),k);continue;}
        auto* group=NewObject<UInstancedStaticMeshComponent>(this);
        group->SetupAttachment(RootComponent);
        group->SetStaticMesh(mesh);
        group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        group->SetCanEverAffectNavigation(false);
        group->SetCullDistances(k==3?24000:610000,k==3?31000:710000);
        group->SetWorldPositionOffsetDisableDistance(k==3?4600:14200);
        group->RegisterComponent();group->AddInstances(old[k],false,false,false);
        UE_LOG(LogTemp,Display,TEXT("GROVE type=%d trees=%d"),k,old[k].Num());
    }
}
