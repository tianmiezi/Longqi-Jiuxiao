// Natural bridges, gallery lips and glacial seracs share the survey frame.
// The arch's top and soffit cannot be represented as a single altitude.
for(auto key:{TEXT("Aprons"),TEXT("Shelves"),TEXT("Cleft"),TEXT("Gouges"),TEXT("Tailrace"),TEXT("Arista"),TEXT("Chimney"),TEXT("GlacierToe"),TEXT("Glaze"),TEXT("Seracs"),TEXT("Buttress"),TEXT("Grove"),TEXT("ApronRock"),TEXT("Tendrils"),TEXT("Backwall"),TEXT("Cliff"),TEXT("Batholith"),TEXT("Butte"),TEXT("ApronWest"),TEXT("ApronEast"),TEXT("Headland"),TEXT("Ravine"),TEXT("Ripples"),TEXT("Karst"),TEXT("Rain"),TEXT("Western"),TEXT("Strand"),TEXT("Roost"),TEXT("Sanctum"),TEXT("Cascade"),TEXT("Banks"),TEXT("Tufa"),TEXT("Cushion"),TEXT("Pearl"),TEXT("Flues"),TEXT("Aragonite")}){
   const auto path=FPaths::ProjectContentDir()/TEXT("Survey/Longqi")/(FString(TEXT("Geo_"))+key+TEXT(".txt"));
   TArray<FString> records;
   if(!FPaths::FileExists(path))continue;
   if(!FFileHelper::LoadFileToStringArray(records,*path))continue;
   int places=0;
   for(const auto& line:records){
      TArray<FString> cols;
      line.ParseIntoArrayWS(cols);
      if(cols.Num()!=7)continue;
      auto* part=IslandShape(cols[0]);
      auto* mat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/World/M_%s.M_%s"),*cols[1],*cols[1]));
      if(!part||!mat){UE_LOG(LogTemp,Error,TEXT("Missing stone %s"),*line);continue;}
      auto* q=NewObject<UStaticMeshComponent>(this);
      q->SetupAttachment(RootComponent);q->SetStaticMesh(part);q->SetMaterial(0,mat);
      q->SetCanEverAffectNavigation(false);q->SetCollisionEnabled(ECollisionEnabled::NoCollision);
      auto n=[&](int i){return FCString::Atof(*cols[i]);};
      q->SetRelativeLocation(M(n(2),n(3),n(4)));q->SetCullDistance(n(6)*100.f);
      if(n(5)>0)q->SetLightingChannels(true,true,false);
      else Terrain.Add(q);
      q->RegisterComponent();++places;
   }
   UE_LOG(LogTemp,Display,TEXT("ISLE_STRUCTURE family=%s count=%d"),key,places);
}
