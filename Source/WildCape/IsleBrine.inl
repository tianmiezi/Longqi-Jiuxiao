// Windward sheets. Each group lives close to its own culling centre even at
// the far end of the island, so the 54 km view does not draw all the spray.
namespace Coast {
inline void Impacts(AExplorer* owner){
 TArray<uint8> file;
 const auto path=FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Swash.bin");
 if(!FFileHelper::LoadFileToArray(file,*path)||file.Num()%24!=0)return;
 auto* coat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_SaltWind.M_SaltWind"));
 if(!coat)return;
 const float* data=reinterpret_cast<const float*>(file.GetData());
 const int markers=file.Num()/24;
 FRandomStream rng(50213);
 TMap<FIntPoint,FPoolMesh> groups;
 for(int m=0;m<markers;m++){
    const float* q=data+6*m;
    const FVector at(q[0],q[1],-.89),outward(q[2],q[3],0.);
    const FIntPoint sector(FMath::FloorToInt(at.X/540.),FMath::FloorToInt(at.Y/540.));
    const FVector offset((sector.X+.5)*540.,(sector.Y+.5)*540.,0.);
    FPoolMesh& section=groups.FindOrAdd(sector);
    const double latitude=.0211*at.X+.0092*at.Y;
    for(int lane=0;lane<4;lane++){
       const FVector press=outward.RotateAngleAxis(rng.FRandRange(-24.,24.)+46.*lane,FVector::UpVector);
       const FVector along(press.Y,-press.X,0.);
       const double amp=q[4]*rng.FRandRange(.61,1.28);
       const double height=amp*rng.FRandRange(6.15,16.8);
       const double spread=amp*rng.FRandRange(3.6,8.9);
       const double beat=FMath::Frac(200.+latitude/(2.*PI)+.081*q[5]+rng.FRandRange(-.025,.05));
       const auto color=FColor(RainBasin::UnitByte(beat),RainBasin::UnitByte(rng.FRand()),RainBasin::UnitByte(amp*.61),lane==0?252:158);
       const FVector home=at-offset+along*rng.FRandRange(-4.,4.);
       constexpr int w=4,h=6;
       for(int j=0;j<=h;j++)for(int i=0;i<=w;i++){
          const double t=j/double(h),u=2.*i/w-1.;
          FVector p=home+FVector(0.,0.,t*height)+along*(spread*u*(.774+.58*t))
                        +outward*(height*t*t*.67);
          const int k=section.Add(p,press,color,u,t);
          if(i&&j)section.Quad(k-w-2,k-w-1,k-1,k);
       }
    }
 }
 for(auto& group:groups){
    FPoolMesh& m=group.Value;
    auto* surf=NewObject<UProceduralMeshComponent>(owner);
    surf->SetupAttachment(owner->GetRootComponent());
    surf->SetRelativeLocation(FVector((group.Key.X+.5)*54000.,(group.Key.Y+.5)*54000.,0.));
    surf->SetMaterial(0,coat);
    surf->SetCollisionEnabled(ECollisionEnabled::NoCollision);surf->SetCanEverAffectNavigation(false);
    surf->SetCastShadow(false);surf->SetCullDistance(390000.f);surf->SetBoundsScale(1.86f);
    surf->SetTranslucentSortPriority(2);
    surf->CreateMeshSection(0,m.Vert,m.Faces,m.N,m.UV,m.Ink,m.Tan,false);surf->RegisterComponent();
 }
 UE_LOG(LogTemp,Display,TEXT("ISLE_WAVES mouths=%d sectors=%d"),markers,groups.Num());
}
}
