// Regional stands use explicit authoring in metres, respecting the same
// valley frame as normal procedural forests. All distant stands are Nanite.
for(const TCHAR* district:{TEXT("Rain"),TEXT("Light"),TEXT("West"),TEXT("Bay"),TEXT("Home"),TEXT("Bottom"),TEXT("Shoal"),TEXT("Eastern"),TEXT("Pines"),TEXT("Rill"),TEXT("Riffle"),TEXT("Alpine"),TEXT("Moon"),TEXT("Waterfall"),TEXT("Shadows"),TEXT("Highlands"),TEXT("Woods"),TEXT("Sinter"),TEXT("Pan"),TEXT("Falls"),TEXT("Hill"),TEXT("Flats")}){
   const auto folder=FPaths::ProjectContentDir()/TEXT("Survey/Longqi");
   const FString stem=FString(TEXT("Canopy_"))+district;
   TArray<uint8> blocks;
   TArray<FString> types;
   if(!FPaths::FileExists(folder/(stem+TEXT(".txt"))))continue;
   if(!FFileHelper::LoadFileToStringArray(types,*(folder/(stem+TEXT(".txt")))))continue;
   if(!FFileHelper::LoadFileToArray(blocks,*(folder/(stem+TEXT(".bin"))))||blocks.Num()%36!=0){
      UE_LOG(LogTemp,Error,TEXT("ISLE_FOREST bad placement file %s"),district);continue;
   }
   const float* data=reinterpret_cast<const float*>(blocks.GetData());
   int total=0;
   const bool aquatic=FCString::Strcmp(district,TEXT("Bottom"))==0;
   int trimmed=0;
   for(const auto& line:types){
      TArray<FString> props;line.ParseIntoArrayWS(props);
      if(props.Num()!=7)continue;
      auto get=[&](int i){return FCString::Atoi(*props[i]);};
      const int start=get(2),plantedCount=get(3),reach=get(4),wet=get(5),shadow=get(6);
      UStaticMesh* mesh=IslandShape(props[0]);
      UMaterialInterface* mat=nullptr;
      int ix=FCString::Atoi(*props[1]);
      if(props[1].StartsWith(TEXT("M_"))){
         mat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/World/%s.%s"),*props[1],*props[1]));
      }else if(ix==3)mat=WetBankLeaf;
      else if(FlightLeaves.IsValidIndex(ix))mat=FlightLeaves[ix];
      if(!mesh||!mat||start<0||plantedCount<1||start+plantedCount>blocks.Num()/36){
         UE_LOG(LogTemp,Error,TEXT("ISLE_FOREST unavailable %s %s"),district,*line);continue;
      }
      const bool forest=props[0].StartsWith(TEXT("Geo_Woods_"));
      const bool bamboo=props[0].StartsWith(TEXT("Geo_Culm_"));
      const bool cypress=props[0].StartsWith(TEXT("Geo_Cypress_"));
      if((forest||bamboo||cypress)&&FlightLeaves.Num()>=3&&FlightLeaves[0]){
         const int slot=forest?3:bamboo?4:5;
         if(FlightLeaves.Num()<6)FlightLeaves.SetNum(6);
         if(!FlightLeaves[slot])FlightLeaves[slot]=UMaterialInstanceDynamic::Create(mat,this);
         if(FlightLeaves[slot])mat=FlightLeaves[slot];
      }
      const bool kelp=props[1]==TEXT("M_Wrack");
      TArray<FTransform> transforms;
      transforms.Reserve(plantedCount);
      const double span=FMath::Max(.05,mesh->GetBoundingBox().Max.Z*.01);
      const auto lateral=mesh->GetBoundingBox().GetExtent().Size2D()*.01;
      const bool waterBlade=props[1]==TEXT("M_Limnophyte");
      for(int j=start;j<start+plantedCount;++j){
         const float* v=data+9*j;
         if(aquatic){
            const Shoal::FBedTie tie(v[0],v[1]);
            if(!tie.Add(transforms,v,span,lateral,waterBlade))++trimmed;
            continue;
         }
         const double scale=v[3]/span;
         const double z=v[8]>.5?Height(v[0],v[1])+v[2]:double(v[2]);
         const FVector p(v[0],v[1],z);
         if(bamboo||cypress||forest){
           const FIntPoint cell(FMath::FloorToInt(p.X/640.),FMath::FloorToInt(p.Y/640.));
           const int gx=FMath::Clamp(int((p.X-640.*cell.X)/16.),0,39);
           const int gy=FMath::Clamp(int((p.Y-640.*cell.Y)/16.),0,39);
           AncientBoles.FindOrAdd(cell).Add(gx+40*gy,{FVector3f(p),v[3],v[3]*v[4]*(cypress?.0372f:forest?.0164f:.00857f)});
         }
         transforms.Emplace(FRotator(v[6],v[5],v[7]),p*100.,FVector(v[4]*scale,v[4]*scale,scale));
      }
      if(transforms.IsEmpty())continue;
      auto* batch=NewObject<UInstancedStaticMeshComponent>(this);
      batch->SetupAttachment(RootComponent);batch->SetStaticMesh(mesh);batch->SetMaterial(0,mat);
      batch->SetCanEverAffectNavigation(false);batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
      batch->SetWorldPositionOffsetDisableDistance(aquatic?26800:bamboo?302000:forest?51500:kelp?30500:props[1]==TEXT("M_Panwall")?43000:props[1]==TEXT("M_Limnophyte")?24600:ix==3?31500:118000);
      batch->SetCastShadow(shadow!=0);batch->bAffectDistanceFieldLighting=false;
      batch->SetBoundsScale(bamboo?1.43f:1.21f);
      batch->SetCullDistances(reach*84,reach*100);
      if(cypress||aquatic||waterBlade){
         batch->SetLightingChannels(!Submerged,Submerged,false);
         LittoralTrunks.Add(batch);
      }else if(wet)batch->SetLightingChannels(true,true,false);
      batch->RegisterComponent();
      batch->AddInstances(transforms,false,false,false);
      total+=batch->GetInstanceCount();
   }
   UE_LOG(LogTemp,Display,TEXT("ISLE_FOREST region=%s census=%d skipped=%d"),district,total,trimmed);
}
