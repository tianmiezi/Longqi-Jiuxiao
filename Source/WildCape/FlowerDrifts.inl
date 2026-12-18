namespace Cape {
namespace Flowers {
    // The same two-channel chart places the permanent horizon stands,
    // full mid-distance cups and large flowers visible from the saddle.
    inline FVector Seed(const TArray<uint8>& map,float x,float y){
        if(map.IsEmpty())return LQ::Habitat(x,y);
        const double u=(x+7000.)*.16,v=(y-1300.)*.16;
        if(u<0.||v<0.||u>=2048.||v>=2048.)return FVector::ZeroVector;
        constexpr int stride=4098;
        const int i=int(u),j=int(v);
        const uint8* p=map.GetData()+i*2+j*stride;
        auto lerp=[&](int k){
           const double a=u-i,b=v-j;
           return ((1.-b)*((1.-a)*p[k]+a*p[k+2])+b*((1.-a)*p[k+stride]+a*p[k+stride+2]))/255.;
        };
        return FVector(lerp(1),.0,lerp(0));
    }
}
}
// Big clumps of cups, stems and leaves between the individual petals and
// the albedo layer. Keep both meshes alive across their whole overlap.
void AExplorer::FlowerBanks(const FVector& eye){
 using namespace Cape;
 constexpr int size=224;
 const FIntPoint here(FMath::FloorToInt(eye.X/size),FMath::FloorToInt(eye.Y/size));
 const bool inside=eye.X> -7090.&&eye.X<5290.&&eye.Y>1230.&&eye.Y<13600.&&
                   eye.Z>270.&&eye.Z<3700.&&eye.Z-Height(eye.X,eye.Y)<1900.;
 for(auto it=BankTiles.CreateIterator();it;++it){
    const auto d=it.Key()-here;
    if(inside&&FMath::Max(FMath::Abs(d.X),FMath::Abs(d.Y))<=9)continue;
    for(auto& c:it.Value())if(auto* q=c.Get())q->DestroyComponent();
    it.RemoveCurrent();
 }
 if(!inside)return;
 if(BankMeshes.IsEmpty()){
    BankColours=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_MeadowBank.M_MeadowBank"));
    for(int i=0;i<6;i++)BankMeshes.Add(IslandShape(FString::Printf(TEXT("LQMeadowBank_%02d"),i)));
 }
 if(!BankColours)return;
 const FVector front=Lens->GetForwardVector().GetSafeNormal2D();
 const FVector ahead=eye+front*356.;
 for(int batch=0;batch<4;batch++){
    double best=1.e18;
    FIntPoint cell=here;
    for(int i=-8;i<=8;++i)for(int j=-8;j<=8;++j){
       const auto id=here+FIntPoint(i,j);
       if(BankTiles.Contains(id))continue;
       const FVector loc((id.X+.5)*size,(id.Y+.5)*size,eye.Z);
       if((loc-eye).SizeSquared()>1890.*1890.)continue;
       const double rank=FMath::Min((loc-eye).SizeSquared(),(loc-ahead).SizeSquared()+3400.);
       if(rank<best){best=rank;cell=id;}
    }
    if(best>1.e15)break;
    auto& refs=BankTiles.Add(cell);
    TArray<FTransform> list[6];
    FRandomStream r(int32(uint32(cell.X)*25377353u^uint32(cell.Y)*125123821u^523251u));
    constexpr int side=21;
    for(int i=0;i<side;++i)for(int j=0;j<side;++j){
       const float x=size*(cell.X+r.FRand()),y=size*(cell.Y+r.FRand());
       if(y<2020.f||x< -6550.f||x>4700.f||y>13100.f)continue;
       const FVector soil=Flowers::Seed(FlowerDensity,x,y);
       if(soil.Z<.1)continue;
       const float vigor=T(x,y,51.)+.49*T(y,x,15.)+.25*T(x-64,y,7.);
       if(r.FRand()>soil.Z*(.836+.273*vigor))continue;
       const float z=Height(x,y);
       if(z<LQ::Water(x,y)+.52f)continue;
       const FVector n=Face(x,y,8.);
       if(n.Z<.971)continue;
       const double tint=soil.X+.063*T(x+453,y,64.)+.061*T(y-87,x,19.)+r.FRandRange(-.08,.08);
       const int slot=tint<.196?0:tint<.344?1:tint<.449?2:tint<.562?3:tint<.721?4:5;
       const FQuat turn=FQuat::FindBetweenNormals(FVector::UpVector,n)*FQuat(FVector::UpVector,double(r.FRand())*UE_TWO_PI);
       const double wide=r.FRandRange(.90,1.54);
       list[slot].Emplace(turn,M(x,y,z-.092f),FVector(wide,wide*r.FRandRange(.85,1.27),r.FRandRange(1.03,1.48)));
    }
    for(int i=0;i<6;i++)if(BankMeshes[i]&&!list[i].IsEmpty()){
       auto* q=NewObject<UInstancedStaticMeshComponent>(this);
       q->SetupAttachment(RootComponent);q->SetStaticMesh(BankMeshes[i]);
       q->SetCollisionEnabled(ECollisionEnabled::NoCollision);q->SetCanEverAffectNavigation(false);
       q->ComponentTags.Add(TEXT("MiddlePetals"));q->SetMaterial(0,BankColours);q->SetCastShadow(false);q->bAffectDistanceFieldLighting=false;
       q->SetBoundsScale(1.18f);q->SetCullDistances(151000,173000);
       q->RegisterComponent();q->AddInstances(list[i],false,false,false);refs.Add(q);
    }
 }
}

// South meadow. Keep the blossom locations fixed in island coordinates.
// Load near-field corollas ahead of a fast pass, not just under the lens.
void AExplorer::FlowerDrifts(const FVector& eye){
 using namespace Cape;
 if(!NearOnly)FlowerBanks(eye);
 constexpr int size=64;
 const FIntPoint here(FMath::FloorToInt(eye.X/size),FMath::FloorToInt(eye.Y/size));
 const bool live=eye.X> -6790.&&eye.X<5040.&&eye.Y>1680.&&eye.Y<13400.&&
                 eye.Z<2330.&&eye.Z>300.&&eye.Z-Height(eye.X,eye.Y)<390.;
 for(auto it=BloomTiles.CreateIterator();it;++it){
    const auto d=it.Key()-here;
    if(live&&FMath::Max(FMath::Abs(d.X),FMath::Abs(d.Y))<=6)continue;
    for(auto& item:it.Value())if(auto* c=item.Get())c->DestroyComponent();
    it.RemoveCurrent();
 }
 if(!live){FlowerTrace.Reset();if(Fluff)Fluff->SetVisibility(false);return;}
 if(!BloomWind){
    auto* source=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_SouthBloom.M_SouthBloom"));
    if(!source)return;
    BloomWind=UMaterialInstanceDynamic::Create(source,this);
    for(int i=0;i<6;i++)FlowerMeshes.Add(IslandShape(FString::Printf(TEXT("LQWildflower_%02d"),i)));
 }
 const FVector none(0.,0.,-9000.);
 const bool low=Riding&&Spirit&&Spirit->Joints.Num()>435;
 const FVector p0=low?Spirit->Head+Spirit->Joints[0].P:none;
 const FVector p1=low?Spirit->Head+Spirit->Joints[176].P:none;
 const FVector p2=low?Spirit->Head+Spirit->Joints[435].P:none;
 if(!FlowerTrace.IsEmpty()&&(FlowerTrace[0]-p2).SizeSquared()>62500.)FlowerTrace.Reset();
 if(FlowerTrace.IsEmpty()||SkySeconds-LastFlowerTrace>.061){
    LastFlowerTrace=SkySeconds;FlowerTrace.Insert(p2,0);
    if(FlowerTrace.Num()>26)FlowerTrace.Pop(EAllowShrinking::No);
 }
 const FVector points[]={p0,p1,p2,FlowerTrace[FMath::Min(4,FlowerTrace.Num()-1)],FlowerTrace[FMath::Min(10,FlowerTrace.Num()-1)],
     FlowerTrace[FMath::Min(17,FlowerTrace.Num()-1)],FlowerTrace.Last()};
 static const FName bends[]={TEXT("Wake0"),TEXT("Wake1"),TEXT("Wake2"),TEXT("Wake3"),TEXT("Wake4"),TEXT("Wake5"),TEXT("Wake6")};
 for(int i=0;i<7;i++)BloomWind->SetVectorParameterValue(bends[i],FLinearColor(points[i].X,points[i].Y,points[i].Z,1.));
 const FVector aim=eye+Lens->GetForwardVector().GetSafeNormal2D()*105.;
 for(int pending=0;pending<4;pending++){
    double best=1.e18;
    FIntPoint cell=here;
    for(int i=-5;i<=5;i++)for(int j=-5;j<=5;j++){
       const auto id=here+FIntPoint(i,j);
       if(BloomTiles.Contains(id))continue;
       const FVector at((id.X+.5)*size,(id.Y+.5)*size,eye.Z);
       if((at-eye).SizeSquared()>377.*377.)continue;
       const double rank=FMath::Min((at-eye).SizeSquared(),(at-aim).SizeSquared()+825.);
       if(rank<best){best=rank;cell=id;}
    }
    if(best>1.e15)break;
    auto& refs=BloomTiles.Add(cell);
    TArray<FTransform> beds[6];
    FRandomStream r(int32(uint32(cell.X)*25377353u^uint32(cell.Y)*125123821u^240568u));
    constexpr int steps=11;
    for(int i=0;i<steps;i++)for(int j=0;j<steps;j++){
       const float x=size*(cell.X+r.FRand()),y=size*(cell.Y+r.FRand());
       const FVector soil=Flowers::Seed(FlowerDensity,x,y);
       if(soil.Z<.075)continue;
       const float vigor=T(x,y,51.)+.49*T(y,x,15.)+.25*T(x-64,y,7.);
       if(r.FRand()>soil.Z*(.677+.489*vigor))continue;
       const float h=Height(x,y);
       if(h<LQ::Water(x,y)+.32f)continue;
       const FVector normal=Face(x,y,6.f);
       if(normal.Z<.969)continue;
       const float tint=soil.X+.063*T(x+453,y,64.f)+.061*T(y-87,x,19.f)+r.FRandRange(-.082,.082);
       const int slot=tint<.196?0:tint<.344?1:tint<.449?2:tint<.562?3:tint<.721?4:5;
       const FQuat rot=FQuat::FindBetweenNormals(FVector::UpVector,normal)*FQuat(FVector::UpVector,double(r.FRand())*UE_TWO_PI);
       const double wide=r.FRandRange(1.025,1.47);
       beds[slot].Emplace(rot,M(x,y,h-.044f),FVector(wide,wide*r.FRandRange(.81,1.14),r.FRandRange(.95,1.47)*(.952+.13*vigor)));
    }
    for(int i=0;i<6;i++)if(FlowerMeshes[i]&&!beds[i].IsEmpty()){
       auto* q=NewObject<UInstancedStaticMeshComponent>(this);
       q->SetupAttachment(RootComponent);q->SetStaticMesh(FlowerMeshes[i]);
       q->SetCollisionEnabled(ECollisionEnabled::NoCollision);q->SetCanEverAffectNavigation(false);
       q->ComponentTags.Add(TEXT("ClosePetals"));q->SetMaterial(0,BloomWind);q->SetCastShadow(false);q->bAffectDistanceFieldLighting=false;
       q->SetBoundsScale(1.2f);q->SetCullDistances(26300,32100);
       q->RegisterComponent();q->AddInstances(beds[i],false,false,false);refs.Add(q);
    }
 }
 // Wind-carried floss is world-anchored and recycles outside the view.
 if(!Fluff){
    Fluff=NewObject<UProceduralMeshComponent>(this);
    Fluff->SetupAttachment(RootComponent);Fluff->SetCastShadow(false);
    Fluff->SetCanEverAffectNavigation(false);Fluff->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Fluff->SetMaterial(0,BloomWind);Fluff->RegisterComponent();
 }
 const bool airy=LQ::Habitat(eye.X,eye.Y).Z>.16&&eye.Z-Height(eye.X,eye.Y)<43.;
 Fluff->SetVisibility(airy);
 if(!airy)return;
 FPoolMesh seeds;
 const double now=FMath::Fmod(SkySeconds,100000.);
 FRandomStream seed(2037);
 const FVector right=Lens->GetRightVector(),up=Lens->GetUpVector();
 const auto wrap=[](double v){return v-144.*FMath::FloorToDouble(v/144.+.5);};
 for(int i=0;i<536;i++){
    double phase=i*4.723+.83*now;
    double x=eye.X+wrap(seed.FRandRange(-72.,72.)+now*3.34+FMath::Sin(phase)-eye.X);
    double y=eye.Y+wrap(seed.FRandRange(-72.,72.)+now*.97+FMath::Cos(phase)-eye.Y);
    double z=Height(x,y)+seed.FRandRange(2.,14.)+FMath::Sin(phase*1.5);
    FVector m(x,y,z);
    double d=(m-eye).Size();
    double radius=seed.FRandRange(.024,.077)*Ramp(2.,9.,d)*Ramp(69.,45.,d);
    FVector a=right*radius*(.68+.32*FMath::Sin(phase*2.23)),b=up*radius+right*radius*.55;
    auto n=FVector(0.,0.,1.);
    FColor c(248,221,163);
    int first=seeds.Add(m-b,n,c,0.,0.);
    seeds.Add(m+a,n,c,0.,0.);seeds.Add(m+b,n,c,0.,0.);seeds.Add(m-a,n,c,0.,0.);
    seeds.Quad(first,first+1,first+2,first+3);
 }
 if(!Fluff->GetNumSections())Fluff->CreateMeshSection(0,seeds.Vert,seeds.Faces,seeds.N,seeds.UV,seeds.Ink,seeds.Tan,false);
 else Fluff->UpdateMeshSection(0,seeds.Vert,seeds.N,seeds.UV,seeds.Ink,seeds.Tan);
}
