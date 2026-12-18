// Localities are selected against the centre of both eyes. Keep the raw
// byte stream for fast return trips. Only a few decoded meshes are resident.
bool FJadeScenery::LoadFeatures(){
 if(!Atlas)return true;
 const FString file=FPaths::ProjectContentDir()/TEXT("XRAtlas/Landmarks.lqm");
 if(!FFileHelper::LoadFileToArray(Packed,*file)||Packed.Num()<8)return false;
 int at=0;
 auto next=[&](){uint32 x;FMemory::Memcpy(&x,Packed.GetData()+at,4);at+=4;return x;};
 auto scalar=[&](){float x;FMemory::Memcpy(&x,Packed.GetData()+at,4);at+=4;return x;};
 const uint32 magic=next(),count=next();
 if(magic!=0x314d514c||count<1||count>2000)return false;
 Sectors.Reserve(count);
 int fine=0,coarse=0;
 for(uint32 n=0;n<count;n++){
    if(Packed.Num()-at<36)return false;
    auto& s=Sectors.AddDefaulted_GetRef();
    s.Kind=int32(next());
    s.Centre.X=scalar();s.Centre.Y=scalar();s.Centre.Z=scalar();
    s.Radius=scalar();
    if(s.Centre.ContainsNaN()||!FMath::IsFinite(s.Radius)||s.Radius<=0.||s.Radius>4096.f)return false;
    for(int i=0;i<2;i++){
       s.Vertices[i]=int32(next());s.Index[i]=int32(next());
       if(s.Vertices[i]<3||s.Vertices[i]>65535||s.Index[i]<3||s.Index[i]%3||s.Index[i]>700000)return false;
    }
    for(int i=0;i<2;i++){
       s.Offset[i]=at;
       at+=s.Vertices[i]*12+s.Index[i]*2;
       if(at>Packed.Num())return false;
    }
    if(s.LargeIce()){
       const int32 start=s.Offset[0]-36;
       s.PlateId=FCrc::MemCrc32(Packed.GetData()+start,at-start);
    }
    fine+=s.Index[0]/3;coarse+=s.Index[1]/3;
 }
 UE_LOG(LogTemp,Display,TEXT("XR_SCULPTS count=%d triangles=%d distance=%d bytes=%d"),Sectors.Num(),fine,coarse,at);
 return at==Packed.Num();
}
void FJadeLandmark::Decode(const TArray<uint8>& data,int tier,bool mirror,Jade::FBrush& mesh)const{
 const auto& s=*this;
 mesh.Map=true;
 const int n=s.Vertices[tier],ni=s.Index[tier];
 mesh.P.Reserve(n);mesh.UV.Reserve(n);mesh.C.Reserve(n);mesh.I.Reserve(ni);
 const uint8* src=data.GetData()+s.Offset[tier];
 for(int i=0;i<n;i++,src+=12){
    const auto* pos=reinterpret_cast<const int16*>(src);
    auto p=s.Centre+FVector(pos[0],pos[1],pos[2])*.0625;
    if(mirror)p.Z=3335.89-FMath::Max(0.,p.Z-3336.);
    mesh.P.Add(p*100.);
    mesh.C.Add(FColor(src[6],src[7],src[8],255));
    const double up=(int(src[11])-128)/127.;
    mesh.UV.Add({s.Kind+.35*(int(src[9])-128)/127.,up});
 }
 const auto* ind=reinterpret_cast<const uint16*>(src);
 for(int i=0;i<ni;i+=3){
    int a=ind[i],b=ind[i+1],c=ind[i+2];
    if(a>=n||b>=n||c>=n)continue;
    if(mirror&&FMath::Min3(mesh.P[a].Z,mesh.P[b].Z,mesh.P[c].Z)>333575.)continue;
    if(!mirror&&JadeField::FSites22::InGallery(mesh.P[a],mesh.P[b],mesh.P[c]))continue;
    mesh.Tri(a,b,c);
 }
}

// Only the large glacier uses static render buffers. Each source is named
// by the bytes of its header and both LODs; stale assets cannot be selected.
FString FJadeLandmark::PlateName(int pass)const{
 return FString::Printf(TEXT("SM_SpaceIce_%08X_%s_%s"),PlateId,
    pass>=2?TEXT("Mirror"):TEXT("Face"),(pass&1)?TEXT("Far"):TEXT("Near"));
}
void FJadeScenery::PrepareIce(){
 if(!Atlas)return;
#if !UE_BUILD_SHIPPING
 if(FParse::Param(FCommandLine::Get(),TEXT("SpaceLegacyIce")))return;
#endif
 const int idx=Sectors.IndexOfByPredicate([](const FJadeLandmark& s){return s.LargeIce();});
 if(idx==INDEX_NONE)return;
 auto& s=Sectors[idx];
 UStaticMesh* models[4]={};
 for(int pass=0;pass<4;++pass){
    const FString key=s.PlateName(pass);
    const FString name=TEXT("/Game/XRFlight/")+key;
    if(!FPackageName::DoesPackageExist(name))break;
    const FString path=name+TEXT(".")+key;
    models[pass]=LoadObject<UStaticMesh>(nullptr,*path);
    if(!models[pass])break;
 }
 if(!models[3]){
    UE_LOG(LogTemp,Warning,TEXT("SPACE_ICE fallback id=%08X using packed source"),s.PlateId);
    return;
 }
#if WITH_EDITOR
 FAssetCompilingManager::Get().FinishAllCompilation();
#endif
 for(int pass=0;pass<4;++pass){
    auto* component=NewObject<UStaticMeshComponent>(Owner.Get());
    component->SetupAttachment(Anchor);
    component->SetRelativeLocation(s.Centre*100.);
    component->SetMobility(EComponentMobility::Movable);
    component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    component->SetGenerateOverlapEvents(false);
    component->SetCanEverAffectNavigation(false);
    component->SetCastShadow(false);
    component->bUseAsOccluder=false;
    component->SetBoundsScale(1.15f);
    component->SetVisibility(false);
    component->SetStaticMesh(models[pass]);
    component->SetMaterial(0,pass>=2?Reflection:Relief);
    component->RegisterComponent();
    IceBuffers[pass]=component;
 }
 IceSector=idx;
 UE_LOG(LogTemp,Display,TEXT("SPACE_ICE resident id=%08X sector=%d meshes=4 face_tris=%d far_tris=%d"),
    s.PlateId,idx,s.Index[0]/3,s.Index[1]/3);
}
void FJadeScenery::ShowIce(int face,int mirror,const FVector& eye){
 if(VisibleIce==face&&VisibleMirror==mirror)return;
 const double t0=FPlatformTime::Seconds();
 for(int pass=0;pass<4;++pass){
    const bool shown=pass<2?pass==face:pass-2==mirror;
    if(auto* c=IceBuffers[pass].Get();c&&c->IsVisible()!=shown)c->SetVisibility(shown);
 }
 VisibleIce=face;VisibleMirror=mirror;
#if !UE_BUILD_SHIPPING
 UE_LOG(LogTemp,Display,TEXT("SPACE_ICE swap face=%d mirror=%d height_m=%.2f game_ms=%.4f"),
    face,mirror,eye.Z,(FPlatformTime::Seconds()-t0)*1000.);
#endif
}

void FJadeScenery::UpdateFeatures(const FVector& eye,bool under){
 if(Sectors.IsEmpty())return;
 using namespace Jade;
 const double reach=Compact?12900.:Tight?18500.:26700.;
 const double close=Compact?2550.:Tight?4100.:5560.;
 FJadeLandmark* best=nullptr;int chosen=-1;
 double lowest=1.e20;
 auto stash=[&](TWeakObjectPtr<UProceduralMeshComponent>& handle){
    if(auto* m=handle.Get()){
       m->SetVisibility(false);
       if(Outcrops.Num()<5)Outcrops.Add(m);
       else m->DestroyComponent();
    }
    handle.Reset();
 };
 bool iceVisible=!under&&!SkipSurface&&eye.Z>=3335.92&&eye.Z<5320.;
 FJadeLandmark* baked=Sectors.IsValidIndex(IceSector)?&Sectors[IceSector]:nullptr;
 for(auto& s:Sectors){
    const FVector to=s.Centre-eye;
    const double distance=FMath::Max(0.,to.Size()-s.Radius);
    if(distance>reach+(s.Slot>=0?420.:0.)||eye.Z>41200.){
       if(&s==baked){ShowIce(-1,-1,eye);s.Slot=-1;continue;}
       if(s.Slot>=0){stash(s.Section);stash(s.Glint);s.Slot=-1;}
       continue;
    }
    const bool resident=!Submerged||distance<417.;
    if(&s==baked){
       if(!resident){ShowIce(-1,-1,eye);continue;}
       const int tier=distance<close*1.33+(s.Slot==0?210.:0.)?0:1;
       const int mirror=iceVisible&&distance<5170.?(tier==0&&!Compact&&!Tight?0:1):-1;
       ShowIce(tier,mirror,eye);
       s.Slot=tier;continue;
    }
    if(auto* mesh=s.Section.Get();mesh&&mesh->IsMeshSectionVisible(0)!=resident)mesh->SetMeshSectionVisible(0,resident);
    if(!resident)continue;
    const bool front=s.Kind==2||s.Kind==3;
    int wanted=distance<close*(front?1.33:1.)+(s.Slot==0?210.:0.)?0:1;
    const bool glow=iceVisible&&front&&distance<5170.;
    if(s.Glint.IsValid()&&s.Glint->IsVisible()!=glow)s.Glint->SetVisibility(glow);
    if(s.Slot==wanted&&(!glow||s.Glint.IsValid()))continue;
    double cost=distance+.28*(to.Size()-(to|Look))+(s.Slot>=0?240.:0.)-(front?450.:0.);
    if(cost<lowest){best=&s;chosen=wanted;lowest=cost;}
 }
 if(!best)return;
 auto& s=*best;
 auto build=[&](int tier,bool mirror){
    const double startIce=s.LargeIce()?FPlatformTime::Seconds():0.;
    FBrush mesh;
    s.Decode(Packed,tier,mirror,mesh);
    auto& slot=mirror?s.Glint:s.Section;
    if(mesh.I.IsEmpty()){stash(slot);return;}
    auto* reuse=slot.Get();
    if(!reuse&&Outcrops.Num())reuse=Outcrops.Pop(EAllowShrinking::No).Get();
    auto* fresh=mesh.Build(Owner.Get(),Anchor,mirror?Reflection:Relief,0,reuse);
    fresh->SetVisibility(true);
    slot=fresh;
    if(startIce>0.)UE_LOG(LogTemp,Display,TEXT("SPACE_ICE legacy face=%d mirror=%d height_m=%.2f game_ms=%.4f"),
       tier,mirror,eye.Z,(FPlatformTime::Seconds()-startIce)*1000.);
 };
 if(chosen!=s.Slot){build(chosen,false);s.Slot=chosen;}
 if(iceVisible&&(s.Kind==2||s.Kind==3)&&!s.Glint.IsValid()&&(s.Centre-eye).Size()-s.Radius<5170.)build((s.Kind==2&&chosen==0&&!Compact&&!Tight)?0:1,true);
}
