void FJadeWood::Show(bool on){
 if(Visible==on)return;
 Visible=on;
 for(auto q:Patches)if(q.IsValid())q->SetVisibility(on);
}
void FJadeScenery::LoadWoods(){
 if(Atlas||SkipFoliage||Compact||FParse::Param(FCommandLine::Get(),TEXT("XRLegacyTrees")))return;
 FString text;
 if(!FFileHelper::LoadFileToString(text,*(FPaths::ProjectContentDir()/TEXT("XRSkin/Timber18.txt"))))return;
 TArray<FString> rows;text.ParseIntoArrayLines(rows);
 TSet<FIntPoint> broken;
 int count=0;
 for(const auto& row:rows){
    TArray<FString> v;row.ParseIntoArrayWS(v);
    if(v.Num()!=6)continue;
    const FIntPoint key(FCString::Atoi(*v[1]),FCString::Atoi(*v[2]));
    FString path=FString::Printf(TEXT("/Game/XRFlight/%s.%s"),*v[0],*v[0]);
    auto* asset=LoadObject<UStaticMesh>(nullptr,*path);
    if(!asset){broken.Add(key);continue;}
    auto* patch=NewObject<UStaticMeshComponent>(Owner.Get());
    patch->SetupAttachment(Anchor);
    patch->SetRelativeLocation(FVector(FCString::Atod(*v[3]),FCString::Atod(*v[4]),FCString::Atod(*v[5]))*100.);
    patch->SetStaticMesh(asset);patch->SetMaterial(0,Grove);
    patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    patch->SetGenerateOverlapEvents(false);patch->SetCanEverAffectNavigation(false);
    patch->SetCastShadow(false);patch->bUseAsOccluder=false;
    patch->SetVisibility(false);patch->RegisterComponent();
    Woods.FindOrAdd(key).Patches.Add(patch);++count;
 }
 for(auto key:broken){
    if(auto* group=Woods.Find(key))for(auto p:group->Patches)if(p.IsValid())p->DestroyComponent();
    Woods.Remove(key);
 }
 UE_LOG(LogTemp,Display,TEXT("XR_TIMBER18 patches=%d pages=%d bad=%d"),count,Woods.Num(),broken.Num());
}