// World map only. Replace the distant silhouette as a batch, never per
// tree. One render upload per tick, two independent jobs at most. The
// optical range in water is much smaller than the elevation grid.
void FJadeScenery::StreamLife21(const FVector& eye){
 using namespace Jade;
 const auto range22=[&](FIntPoint key,const FVector& p){
    const bool trees=key.X>50000;const double step=trees?288.:96.;
    const int x=key.X-(trees?100000:0);
    const double dx=p.X-FMath::Clamp(p.X,x*step,(x+1)*step);
    const double dy=p.Y-FMath::Clamp(p.Y,key.Y*step,(key.Y+1)*step);
    return dx*dx+dy*dy;
 };
 const FVector lead22=eye+Prediction22;
 const auto distance=[&](FIntPoint key){return range22(key,eye);};
 const auto priority22=[&](FIntPoint key){
    const double d=distance(key);
    return key.X>50000?FMath::Min(d,.18*d+.82*range22(key,lead22)):d*(Submerged?.50:1.6);
 };
 const auto inRange=[&](FIntPoint key,bool present){
    if(!Near||Remote||CoarseFlight||eye.Z>3526.)return false;
    const bool trees=key.X>50000;
    if(trees){
       if(SkipFoliage||Timber21::Forms.IsEmpty())return false;
       if(Fast25&&Prediction22.Size2D()>169.&&!present)return false;
       const auto* parent=Live.Find(FIntPoint(key.X-100000,key.Y));
       if(!parent||!parent->Ready||!parent->Flora.IsValid())return false;
       const auto& box=parent->Flora->Bounds;
       const double h=FMath::Max(0.,FMath::Abs(box.Origin.Z*.01-eye.Z)-box.BoxExtent.Z*.01);
       const double base=Tight?153.:244.-Grade22*13.;
       return priority22(key)+h*h<FMath::Square(base+(present?49.:0.));
    }
    if(SkipSurface)return false;
    return distance(key)<FMath::Square(present?159.:133.);
 };
 const double pool=JadeField::Water(eye.X,eye.Y);
 const double agl=eye.Z-JadeField::Bed(eye.X,eye.Y);
 // In brine the blue-channel transmission at 185 m is under ten percent.
 // Detail gardens are in addition to the continuous outer shelf. Retain
 // both through a breach. Use the same guard on upload and on traversal.
 const bool saline25=Submerged&&pool<1.;
 const double lifeRange25=saline25?(eye.Z< -99.?74.:103.)-Grade22*8.:
     Submerged?128.-Grade22*7.:98.-Grade22*5.;
 const bool shallows=(!SkipFoliage&&eye.Z<2470.&&agl<82.)||eye.Z-pool<106.||eye.Z<98.||FMath::Abs(eye.Z-540.)<111.||FMath::Abs(eye.Z-3336.)<114.;
 // Never kill a working proxy just to suppress it while crossing water.
 // Keep the command on the render thread by changing section visibility.
 int expired=0;
 int trees=0,full25=0,woodPages25=0,fish=0,plants=0,coral=0,cobbles=0;
 for(auto it=Life21.CreateIterator();it;++it){
    auto& area=it.Value();
    const bool wood=it.Key().X>50000;
    const bool keep=(wood||shallows)&&inRange(it.Key(),true);
    auto* mesh=area.Mesh.Get();
    bool show=keep&&mesh&&(wood?(!Submerged&&distance(it.Key())<FMath::Square((area.Visible?143.75:128.)-Grade22*4.)):distance(it.Key())<FMath::Square(lifeRange25));
    if(show&&!wood){
       const auto& b=mesh->Bounds;
       show=FMath::Abs(eye.Z-b.Origin.Z*.01)<b.BoxExtent.Z*.01+(Submerged?151.:93.);
    }
    if(wood&&area.Visible!=show){FreshTree21=true;if(show)++TreeSwaps22;}
    area.Visible=show;
    if(mesh&&mesh->IsMeshSectionVisible(0)!=show)mesh->SetMeshSectionVisible(0,show);
    if(!keep&&(!mesh||expired<1)){
       BioBytes21-=area.Cost;
       if(mesh){mesh->ClearAllMeshSections();mesh->DestroyComponent();expired++;}
       it.RemoveCurrent();continue;
    }
    if(show){
       if(wood){++woodPages25;full25+=area.FullTrees25;}
       trees+=area.Trees;fish+=area.FishCount;plants+=area.Fronds;coral+=area.Fans;cobbles+=area.Stones;
    }
 }
 for(auto it=Growing21.CreateIterator();it;++it){
    // A terrain or shore upload already used this frame. Delay the swap,
    // keeping the old proxy until the near tree mesh has been created.
    if(Published25&&LifeFrames21%4!=0)break;
    if(!it.Value().IsReady())continue;
    const FIntPoint key=it.Key();const bool wood=key.X>50000;
    auto model=it.Value().Get();it.RemoveCurrent();
    if(!inRange(key,true)||(!wood&&!shallows))continue;
    const auto& m=model->Batch;
    // A patch with no plants is a valid negative lookup. A patch awaiting
    // space is not: never leave an uninitialised entry in the visible map.
    if(m.I.IsEmpty()){Life21.FindOrAdd(key);continue;}
    const int64 cost=int64(m.P.Num())*256+int64(m.I.Num())*16+10240;
    // Keep the old representation if all neighbouring cells are unusually
    // dense. Avoid races with the survey eviction budget.
    if(cost+BioBytes21>(Tight?52ll:146ll)*1024*1024){
       // Make room for a nearby tree tile before a distant preload.
       FIntPoint victim=FIntPoint::ZeroValue;double worst=priority22(key)+8100.;
       bool found=false;
       for(auto& pair:Life21)if(pair.Value.Cost>0&&!pair.Value.Visible&&priority22(pair.Key)>worst){
          victim=pair.Key;worst=priority22(pair.Key);found=true;
       }
       if(found){
          auto& old=Life21.FindChecked(victim);BioBytes21-=old.Cost;
          if(auto* obj=old.Mesh.Get()){obj->ClearAllMeshSections();obj->DestroyComponent();}
          Life21.Remove(victim);Retry22.Add(victim,LifeFrames21+73);
       }
       if(cost+BioBytes21>(Tight?52ll:146ll)*1024*1024){
          ++Rejected22;Retry22.Add(key,LifeFrames21+(distance(key)<6400.?9:47));continue;
       }
    }
    auto& slot=Life21.FindOrAdd(key);
    auto* obj=m.Build(Owner.Get(),Anchor,wood?Grove:Grotto);
    slot.Mesh=obj;slot.Cost=cost;
    if(wood)FreshTree21=true;
    slot.Visible=wood?(!Submerged&&distance(key)<FMath::Square(128.-Grade22*4.)):distance(key)<FMath::Square(lifeRange25);
    if(wood&&slot.Visible)++TreeSwaps22;
    if(!slot.Visible)obj->SetMeshSectionVisible(0,false);
    slot.FullTrees25=model->FullTrees25;
    if(wood&&slot.Visible){++woodPages25;full25+=slot.FullTrees25;trees+=model->Trees;}
    slot.Trees=model->Trees;slot.Stones=model->Stones;slot.Fronds=model->Fronds;
    slot.Fans=model->Fans;slot.FishCount=model->FishCount;
    BioBytes21+=cost;MaxBio21=FMath::Max(BioBytes21,MaxBio21);
    break;
 }
 // Open interval < 144 m around a 288 m square gives at most two
 // neighbours on either axis. Both promotion and retirement obey the cap.
 PeakFull25=FMath::Max(PeakFull25,full25);
 ensureMsgf(woodPages25<=4&&full25<=144,TEXT("XR_CROWNS25 budget violated"));
 ++LifeFrames21;
 if((SurveyMode||PLATFORM_ANDROID)&&LifeFrames21%(SurveyMode?72:216)==12){
    UE_LOG(LogTemp,Display,TEXT("XR_CROWNS25 f=%d full=%d peak=%d limit=144 pages=%d pending=%d retire=%d"),LifeFrames21,full25,PeakFull25,woodPages25,Growing21.Num(),Retire25.Num());
    int farFish23=0,farPlants23=0,farReef23=0,reachCount23=0;
    for(const auto& pair:Live)if(auto* m=pair.Value.Garden[0].Get()){
       if(m->IsVisible()&&m->IsMeshSectionVisible(0)){
          ++reachCount23;farFish23+=pair.Value.WideFish23;farPlants23+=pair.Value.WidePlants23;farReef23+=pair.Value.WideFans23;
       }
    }
    UE_LOG(LogTemp,Display,TEXT("XR_REACH23 f=%d visiblePages=%d fish=%d grass=%d fans=%d depthGateMax=%d range=%d"),
      LifeFrames21,reachCount23,farFish23,farPlants23,farReef23,Submerged?321:201,Submerged?(eye.Z<1.?(eye.Z< -99.?197:263)-Grade22*26:426-Grade22*48):289-Grade22*49);
    UE_LOG(LogTemp,Display,TEXT("XR_LIFE21 f=%d trees=%d fish=%d fronds=%d fans=%d stones=%d bytes=%lld peak=%lld swaps=%d retries=%d grade=%d"),
      LifeFrames21,trees,fish,plants,coral,cobbles,BioBytes21,MaxBio21,TreeSwaps22,Rejected22,Grade22);
 }
 if(!Near||Remote||CoarseFlight||Growing21.Num()>=2||LifeFrames21%2!=1)return;
 for(auto it=Retry22.CreateIterator();it;++it)if(it.Value()<=LifeFrames21)it.RemoveCurrent();
 TArray<FIntPoint,TInlineAllocator<38>> todo;
 const auto admit=[&](FIntPoint key){
    if(!Life21.Contains(key)&&!Retry22.Contains(key)&&!Growing21.Contains(key)&&inRange(key,false))todo.Add(key);
 };
 if((!Submerged||pool-eye.Z<21.)&&eye.Z<2730.){
    FIntPoint cell(FMath::FloorToInt(eye.X/288.)+100000,FMath::FloorToInt(eye.Y/288.));
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)admit(cell+FIntPoint(i,j));
 }
 if(shallows){
    FIntPoint cell(FMath::FloorToInt(eye.X/96.),FMath::FloorToInt(eye.Y/96.));
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++)admit(cell+FIntPoint(i,j));
 }
 todo.Sort([&](FIntPoint a,FIntPoint b){return priority22(a)>priority22(b);});
 while(!todo.IsEmpty()&&Growing21.Num()<2){
    const FIntPoint key=todo.Pop(EAllowShrinking::No);
    const bool plant=!Compact&&!SkipFoliage&&!Tight;
    Growing21.Add(key,Async(EAsyncExecution::ThreadPool,[key,plant](){
       return key.X>50000?Pools21::Land(FIntPoint(key.X-100000,key.Y)):Pools21::Pool(key,plant);
    }));
 }
}
