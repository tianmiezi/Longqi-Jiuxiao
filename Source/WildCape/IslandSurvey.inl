// Camera cuts and short tracking shots, using the same streaming, water,
// lighting and game clock as travel. Executed only by -FrameStudy -IslandSurvey.
 if(island&&FParse::Param(FCommandLine::Get(),TEXT("IslandSurvey"))){
    struct FShot{FString key;int light,take;FVector start,finish;FRotator aim,end;double fov;};
    static TArray<FShot> tour;
    static int k=0,t=0,warm=72;
    const FString dir=FPaths::ProjectSavedDir()/TEXT("Survey");
    if(!step){
       FParse::Value(FCommandLine::Get(),TEXT("Warmup="),warm);
       warm=FMath::Clamp(warm,4,900);
       if(FParse::Param(FCommandLine::Get(),TEXT("TerrainProof"))){
#include "IsleProof.inl"
       }
       k=0;t=0;tour.Reset();
       TArray<FString> lines;
       if(!FFileHelper::LoadFileToStringArray(lines,*(dir/TEXT("Angles.txt"))))++BadKeys;
       bool film=false;
       for(auto& line:lines){
          if(line.IsEmpty()||line.StartsWith(TEXT("#")))continue;
          TArray<FString> a;line.ParseIntoArrayWS(a);
          if(a.Num()!=8&&a.Num()!=14){++BadKeys;continue;}
          auto v=[&](int j){return FCString::Atod(*a[j]);};
          auto at=[&](int u){
             double x=v(u),y=v(u+1),z=v(u+2);
             const auto mode=a[u+2].Right(1);
             if(mode==TEXT("g"))z+=Cape::LQ::Ground(x,y);
             if(mode==TEXT("b"))z+=Cape::LQ::Bed(x,y);
             if(mode==TEXT("w"))z+=Cape::LQ::Datum(x,y);
             return FVector(x,y,z);
          };
          FShot cam{a[0],int(v(1)),0,at(2),at(2),FRotator(v(6),v(5),0),FRotator(v(6),v(5),0),v(7)};
          if(a.Num()==14){film=true;cam.finish=at(8);cam.end=FRotator(v(12),v(11),0);cam.take=int(v(13));}
          tour.Add(cam);
       }
       if(film)UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,
         [this](int32 width,int32 height,const TArray<FColor>& colors){
            TArray64<uint8> data;
            const FString filename=FPaths::ChangeExtension(FScreenshotRequest::GetFilename(),TEXT("jpg"));
            if(colors.Num()!=width*height||!FImageUtils::CompressImage(data,TEXT("jpg"),FImageView(colors.GetData(),width,height),97)
               ||!FFileHelper::SaveArrayToFile(data,*filename))++BadKeys;
         });
       UE_LOG(LogTemp,Display,TEXT("ISLE_STUDY start=%d warm=%d movie=%d"),tour.Num(),warm,int(film));
    }
    if(!tour.IsValidIndex(k)){
       UE_LOG(LogTemp,Display,TEXT("ISLE_DONE count=%d fail=%d frames=%d"),k,BadKeys,step);
       Measure=false;FPlatformMisc::RequestExit(false);return;
    }
    auto& v=tour[k];
    if(!t){
       Riding=false;Loong->SetVisibility(false);GotoView(v.light);
       // Paired distance controls. Survey only, leave the material, sky
       // and terrain unchanged and toggle only the distant physical clumps.
       const bool comparison=v.key.StartsWith(TEXT("petal"));
       const bool show=!v.key.StartsWith(TEXT("petalOff"));
       if(comparison|| (k>0&&tour[k-1].key.StartsWith(TEXT("petal")))){
          TInlineComponentArray<UInstancedStaticMeshComponent*> list(this);
          int32 n=0;
          for(auto* q:list)if(q&&q->ComponentHasTag(TEXT("BasinPetals"))){
             q->SetVisibility(show);n+=q->GetInstanceCount();
          }
          UE_LOG(LogTemp,Display,TEXT("ISLE_PETALS shot=%s visible=%d instances=%d"),*v.key,int(show),n);
          if(comparison&&n<32000)++BadKeys;
       }
    }
    const double a=FMath::Clamp((t-warm)/double(FMath::Max(1,v.take-1)),0.,1.);
    FVector eye=FMath::Lerp(v.start,v.finish,a);
    auto look=FMath::Lerp(v.aim,v.end,a);
    if(v.key.StartsWith(TEXT("pod"))&&v.key.Len()>=4){
       const int member=FCString::Atoi(*v.key.Mid(3,1));
       if(!PodView(member,eye,look))++BadKeys;
    }
    Lens->SetWorldLocationAndRotation(eye*100.,look);Lens->SetFieldOfView(v.fov);
    LongqiTrees();GroundCover();Waterline();RefreshSight();UpdateHighSky();
#if WITH_EDITOR
    // Isolate a contour without changing the placement seed or the
    // player's collision. This route exists only in editor photo surveys.
    if(v.key.StartsWith(TEXT("iso_"))||(k>0&&tour[k-1].key.StartsWith(TEXT("iso_"))&&!t)){
       TArray<FString> parts;v.key.ParseIntoArray(parts,TEXT("_"));
       const FString layer=parts.Num()>1?parts[1]:FString();
       if(!t){
          if(WaterSun)WaterSun->SetCastShadows(layer!=TEXT("shadows"));
          TInlineComponentArray<UStaticMeshComponent*> list(this);
          for(auto* q:list)if(q&&q->GetStaticMesh()){
             const FString name=q->GetStaticMesh()->GetName();
             const bool cut=layer==TEXT("all")?name.StartsWith(TEXT("Geo_")):name.StartsWith(FString(TEXT("Geo_"))+layer+TEXT("_"));
             q->SetHiddenInGame(cut);
          }
       }
       for(auto q:Habitat)if(q)q->SetHiddenInGame(layer==TEXT("sand"));
    }
#endif
    if(t>=warm){
       if(t==warm||(t-warm)%20==0){
          auto count=[](const auto& tiles){
             int n=0;
             for(auto& pair:tiles)for(auto& weak:pair.Value)if(auto* q=weak.Get())n+=q->GetInstanceCount();
             return n;
          };
          int gardens=0;for(auto& key:ReefKeys)if(key.X!=MAX_int32)gardens++;
          UE_LOG(LogTemp,Display,TEXT("ISLE_SHOT name=%s t=%d x=%.1f y=%.1f z=%.2f bottom=%.2f water=%.2f wet=%d flowers=%d banks=%d herbs=%d woods=%d ridge=%d reef=%d fish=%d"),
             *v.key,t-warm,eye.X,eye.Y,eye.Z,Cape::LQ::LocalBed(eye),Cape::LQ::Datum(eye),int(Submerged),
             count(BloomTiles),count(BankTiles),count(HerbTiles),count(IslandPatches),count(RidgeTiles),gardens,FishDrawn);
       }
       const auto file=v.take?FString::Printf(TEXT("%s-%04d.png"),*v.key,t-warm):v.key+TEXT(".png");
       FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(dir/file),false,false);
    }
    if(++t>=warm+FMath::Max(1,v.take)){t=0;++k;}
    return;
 }
