// Editor-only, authored mesh levels. A tree patch is independent of the
// view direction. Both eyes sample one shared, fully occluded forest.
static int32 BakeTimber18(){
 const FString root=TEXT("E:/DVR/Index/Timber18/");
 FString list;
 if(!FFileHelper::LoadFileToString(list,*(root+TEXT("Patches.txt"))))return 21;
 TArray<FString> rows;list.ParseIntoArrayLines(rows);
 UMaterialInterface* cover=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/XRFlight/M_Grove.M_Grove"));
 if(!cover)return 22;
 TArray<UStaticMesh*> waiting;
 int64 totals[3]={};
 int32 count=0;
 for(const auto& row:rows){
   TArray<FString> words;row.ParseIntoArrayWS(words);
   if(words.Num()!=6)return 24;
   const FString name=words[0],path=TEXT("/Game/XRFlight/")+name;
   const bool exists=FPackageName::DoesPackageExist(path);
   UPackage* box=exists?LoadPackage(nullptr,*path,LOAD_None):CreatePackage(*path);
   if(!box)return 26;
   if(exists)box->FullyLoad();
   auto* mesh=exists?FindObjectChecked<UStaticMesh>(box,*name):NewObject<UStaticMesh>(box,*name,RF_Public|RF_Standalone);
   if(exists){
      FAssetCompilingManager::Get().FinishAllCompilation();
      mesh->GetStaticMaterials().Reset();mesh->SetNumSourceModels(0);
   }
   mesh->GetStaticMaterials().Add(FStaticMaterial(cover,TEXT("Surface"),TEXT("Surface")));
   mesh->SetAutoComputeLODScreenSize(false);
   FMeshNaniteSettings ns;ns.bEnabled=false;mesh->SetNaniteSettings(ns);
   TUniquePtr<FArchive> in(IFileManager::Get().CreateFileReader(*(root+name+TEXT(".bin"))));
   if(!in)return 27;
   struct FSample18 {FVector3f P; FColor Shade;float U,V;};
   static_assert(sizeof(FSample18)==24);
   for(int lod=0;lod<3;lod++){
      int32 nv=0,ni=0;*in<<nv<<ni;
      if(nv<3||nv>200000||ni<3||ni>1600000||ni%3)return 28;
      TArray<FSample18> stream;stream.SetNumUninitialized(nv);
      TArray<int32> idx;idx.SetNumUninitialized(ni);
      in->Serialize(stream.GetData(),nv*24);in->Serialize(idx.GetData(),ni*4);
      if(in->IsError())return 29;
      Body out;
      TArray<FVertexInstanceID> corners;corners.Reserve(nv);
      for(const auto& v:stream){
         auto vi=out.B.AppendInstance(out.B.AppendVertex(FVector(v.P)));
         out.B.SetInstanceTangentSpace(vi,FVector::UpVector,FVector::ForwardVector,1.f);
         const FLinearColor srgb=FLinearColor::FromSRGBColor(v.Shade);
         out.B.SetInstanceColor(vi,FVector4f(srgb.R,srgb.G,srgb.B,1.f));
         out.B.SetInstanceUV(vi,FVector2D(v.U,v.V));corners.Add(vi);
      }
      for(int j=0;j<ni;j+=3)out.Tri(corners[idx[j]],corners[idx[j+1]],corners[idx[j+2]]);
      auto& model=mesh->AddSourceModel();
      auto& cfg=model.BuildSettings;
      cfg.bRecomputeNormals=false;cfg.bRecomputeTangents=false;cfg.bGenerateLightmapUVs=false;
      cfg.bUseFullPrecisionUVs=false;cfg.DistanceFieldResolutionScale=0.f;
      cfg.bBuildReversedIndexBuffer=false;
      model.ScreenSize.Default=lod==0?1.f:lod==1?.673f:.247f;
      model.ReductionSettings.BaseLODModel=lod;
      mesh->CreateMeshDescription(lod,MoveTemp(out.Data));mesh->CommitMeshDescription(lod);
      totals[lod]+=ni/3;
   }
   if(in->Tell()!=in->TotalSize())return 30;
   waiting.Add(mesh);++count;
   if(waiting.Num()>=5)Body::Flush(waiting);
 }
 Body::Flush(waiting);
 UE_LOG(LogTemp,Display,TEXT("XR_TIMBER_BAKED patches=%d near=%lld mid=%lld far=%lld"),count,totals[0],totals[1],totals[2]);
 return count==0?31:0;
}