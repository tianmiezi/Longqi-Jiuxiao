// Wave-centred banks in permanent island coordinates. Aquatic plants
// cross the waterline and stay in both surface and dive light channels.
{
 WetBankLeaf=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_Waterside.M_Waterside"));
 for(int i=0;i<2;i++)GrassClumps.Add(IslandShape(FString::Printf(TEXT("Habitat_Quill_%02d"),i)));
 TArray<uint8> packed;
 const TCHAR* names[]={TEXT("Reeds_00"),TEXT("Reeds_01"),TEXT("Reeds_02"),TEXT("Lotus_00"),TEXT("Lotus_01"),
                       TEXT("Fern_00"),TEXT("Fern_01"),TEXT("Fern_02"),TEXT("Primula_00")};
 TArray<FTransform> coverage[UE_ARRAY_COUNT(names)];
 if(FFileHelper::LoadFileToArray(packed,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/WetBanks.bin")))&&
    packed.Num()%36==0&&WetBankLeaf){
    const float* p=reinterpret_cast<const float*>(packed.GetData());
    int planted=0;
    for(int i=0;i<packed.Num()/36;i++,p+=9){
       int kind=FMath::RoundToInt(p[0])-2;
       if(kind<0||kind>=int(UE_ARRAY_COUNT(names)))continue;
       const float ground=Height(p[1],p[2]),water=LQ::Water(p[1],p[2]);
       const bool aquatic=kind==3||kind==4;
       const bool shore=kind<3;
       if(aquatic&&(ground+.15f>=water||water<.1f))continue;
       if(shore&&(ground<water-2.55f||ground>water+5.))continue;
       if(!shore&&!aquatic&&ground<water+.05)continue;
       float z=(aquatic?water:ground)+p[3];
       FVector n=FVector::UpVector;
       if(p[8]>.01) n=FMath::Lerp(n,Face(p[1],p[2],3.1f),p[8]).GetSafeNormal();
       FQuat turn=FQuat::FindBetweenNormals(FVector::UpVector,n)*FQuat(FVector::UpVector,p[7]*UE_DOUBLE_PI/180.);
       coverage[kind].Emplace(turn,M(p[1],p[2],z),FVector(p[4],p[5],p[6]));
    }
    for(int i=0;i<int(UE_ARRAY_COUNT(names));i++){
       auto* mesh=IslandShape(FString(TEXT("Habitat_"))+names[i]);
       if(!mesh||coverage[i].IsEmpty())continue;
       auto* batch=NewObject<UInstancedStaticMeshComponent>(this);
       batch->SetupAttachment(RootComponent);batch->SetStaticMesh(mesh);
       batch->SetMaterial(0,WetBankLeaf);
       batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);batch->SetCanEverAffectNavigation(false);
       batch->SetLightingChannels(true,true,false);
       batch->SetCastShadow(i<3||i==6||i==7);batch->bAffectDistanceFieldLighting=false;
       batch->SetWorldPositionOffsetDisableDistance(31400);
       const double range=i==7?2890.:i<5?1760.:1460.;
       batch->SetBoundsScale(1.28);batch->SetCullDistances(range*83.,range*100.);
       batch->RegisterComponent();batch->AddInstances(coverage[i],false,false,false);
       planted+=batch->GetInstanceCount();
       UE_LOG(LogTemp,Display,TEXT("ISLE_PLANTING_CENSUS family=%s stands=%d"),names[i],coverage[i].Num());
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_PLANTING census=%d"),planted);
 }else UE_LOG(LogTemp,Error,TEXT("Wet bank data unavailable"));
}
