// The full southern meadow stays in fixed world coordinates. Unlike the
// close-view clumps, the distant colony layer never waits for camera tiles.
{
 constexpr int span=2049;
 const auto meadowFile=FPaths::ProjectContentDir()/TEXT("Survey/Longqi/FlowerBands.bin");
 if(!FFileHelper::LoadFileToArray(FlowerDensity,*meadowFile)||FlowerDensity.Num()!=2*span*span){
    FlowerDensity.Reset();
 }else UE_LOG(LogTemp,Display,TEXT("ISLE_BANDS registered=%d spacing=6.25"),span);
 TArray<uint8> packed;
 if(FFileHelper::LoadFileToArray(packed,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/FlowerLine.bin")))&&packed.Num()%28==0){
    const float* src=reinterpret_cast<const float*>(packed.GetData());
    TArray<FTransform> transforms[6];
    for(int k=0;k<packed.Num()/28;k++,src+=7){
       const int id=FMath::Clamp(int(src[6]),0,5);
       const FVector n=Face(src[0],src[1],9.);
       const FQuat pose=FQuat::FindBetweenNormals(FVector::UpVector,n)*FQuat(FVector::UpVector,double(src[3])*UE_DOUBLE_PI/180.);
       const float bed=Height(src[0],src[1]);
       if(n.Z<.938||bed<LQ::Water(src[0],src[1])+.36)continue;
       transforms[id].Emplace(pose,M(src[0],src[1],bed-.237f),FVector(src[4],src[4],src[5]));
    }
    auto* pale=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_FarFloret.M_FarFloret"));
    int ready=0;
    for(int key=0;key<6;key++){
       auto* mesh=IslandShape(FString::Printf(TEXT("LQHorizon_%02d"),key));if(!pale||!mesh)continue;
       auto* q=NewObject<UInstancedStaticMeshComponent>(this);
       q->SetupAttachment(RootComponent);q->SetStaticMesh(mesh);
       q->SetCollisionEnabled(ECollisionEnabled::NoCollision);q->SetCanEverAffectNavigation(false);
       q->SetMaterial(0,pale);q->SetCastShadow(false);q->bAffectDistanceFieldLighting=false;
       q->ComponentTags.Add(TEXT("BasinPetals"));
       q->SetBoundsScale(1.32f);q->SetCullDistances(807000,972000);
       q->RegisterComponent();q->AddInstances(transforms[key],false,false,false);
       ready+=q->GetInstanceCount();
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_MEADOW groups=%d end=9720"),ready);
 }
}
