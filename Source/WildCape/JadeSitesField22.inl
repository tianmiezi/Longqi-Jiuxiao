// Original PC sinter at 1.25 m and the wet margin transforms. Immutable
// while the streaming workers are live. Every height query uses this field.
struct FShoreSeed22 { float Kind,X,Y,Dz,Sx,Sy,Sz,Yaw,Lean; };
struct FSinter22 {
 uint16 Floor,Water;uint8 Carbonate,Heat,Vein,Kind;
};
static_assert(sizeof(FShoreSeed22)==36&&sizeof(FSinter22)==8);
struct FSites22 {
 TArray<uint8> Data;
 TMap<FIntPoint,TArray<int32>> Clusters;
 static constexpr int N=1601;
 bool Load(){
    if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("XRAtlas/Sites22.lqh")))||Data.Num()<16)return false;
    const auto* h=reinterpret_cast<const uint32*>(Data.GetData());
    if(h[0]!=0x3232534cu||h[1]!=N*N||h[2]>60000u||Data.Num()!=16+8*N*N+36*int(h[2])
       ||FCrc::MemCrc32(Data.GetData()+16,Data.Num()-16)!=h[3])return false;
    Clusters.Reset();
    for(uint32 k=0;k<h[2];k++){
       const auto& seed=Seed(k);
       Clusters.FindOrAdd(FIntPoint(FMath::FloorToInt(seed.X/288.),FMath::FloorToInt(seed.Y/288.))).Add(k);
    }
    UE_LOG(LogTemp,Display,TEXT("XR_SITES22 thermal=%u wetland=%u cells=%d"),h[1],h[2],Clusters.Num());
    return true;
 }
 const FShoreSeed22& Seed(int j)const{
    return reinterpret_cast<const FShoreSeed22*>(Data.GetData()+16+8*N*N)[j];
 }
 static bool Bath(double x,double y){return x>=-7100.&&x< -5100.&&y>=4500.&&y<6500.;}
 const FSinter22* Grid()const{return reinterpret_cast<const FSinter22*>(Data.GetData()+16);}
 const FSinter22& Mineral(double x,double y)const{
    return Grid()[FMath::Clamp(FMath::RoundToInt((x+7100.)*.8),0,N-1)+N*FMath::Clamp(FMath::RoundToInt((y-4500.)*.8),0,N-1)];
 }
 void Relief(double x,double y,float& bed,float& water)const{
    if(!Bath(x,y)||Data.IsEmpty())return;
    const double u=(x+7100.)*.8,v=(y-4500.)*.8;
    const auto* q=Grid()+int(u)+int(v)*N;
    const double a=u-int(u),b=v-int(v);
    const double lo=q[0].Floor*(1.-a)+q[1].Floor*a;
    const double hi=q[N].Floor*(1.-a)+q[N+1].Floor*a;
    const double edge=FMath::Min(FMath::Min(x+7100.,-5100.-x),FMath::Min(y-4500.,6500.-y));
    bed=float(FMath::Lerp(double(bed),FMath::Lerp(lo,hi,b)/32.,Ease(0.,34.,edge)));
    const double level=Mineral(x,y).Water/32.;
    if(edge>19.)water=float(level>.0&&bed<level+.31?level:0.);
 }
 static bool Touches(FIntPoint cell,int width){
    const double x=double(cell.X)*width,y=double(cell.Y)*width;
    auto intersect=[&](double l,double t,double r,double b){return x<=r&&x+width>=l&&y<=b&&y+width>=t;};
    return intersect(-7100.,4500.,-5100.,6500.)
        ||intersect(6350.,1002.,6662.,1285.)||intersect(17430.,-3940.,18510.,-2930.);
 }
 // Remove only faces actually entering the gallery. Test bounding boxes
 // conservatively so a distant LOD triangle cannot slice through the room.
 static bool InGallery(const FVector& a,const FVector& b,const FVector& c){
    if(FMath::Min3(a.X,b.X,c.X)>657900.||FMath::Max3(a.X,b.X,c.X)<639000.||
       FMath::Min3(a.Y,b.Y,c.Y)>119200.||FMath::Max3(a.Y,b.Y,c.Y)<108800.||
       FMath::Min3(a.Z,b.Z,c.Z)>37800.||FMath::Max3(a.Z,b.Z,c.Z)<28400.)return false;
    return true;
 }
 static bool Reef(double x,double y){return x>17430.&&x<18510.&&y> -3940.&&y< -2930.;}
 static double Passage25(double x){
    // Keep a sightline along the coral canyon at the free-flight start.
    const double t=x-18064.;
    return -3450.+2.4*FMath::Sin(.047*t)+4.2*FMath::Sin(.017*t);
 }
 static double ReefHeight(double x,double y,double z){
    if(!Reef(x,y)||z>=-8.)return z;
    const double u=x-17985.,v=y+3450.;
    const double d=FMath::Sqrt(u*u+1.19*v*v);
    const double escarpment=Ease(466.,263.,d)*Ease(-8.,-22.,z);
    if(escarpment<.0001)return z;
    const double channel=FMath::Abs(v+13.*FMath::Sin(u*.021)+8.*FMath::Sin(.051*u));
    const double wave=FMath::Sin(x*.077+y*.042)+.75*FMath::Cos(x*.154-y*.124)+.51*FMath::Sin(.315*y+.043*x);
    const double finger=Ease(8.,31.,channel+4.*wave)*Ease(126.,57.,channel);
    const double shoal=-29.+3.62*FMath::Cos(.029*u+.076*v)+2.04*wave+finger*(12.8+1.66*wave);
    const double natural=FMath::Lerp(z,FMath::Max(z,FMath::Min(-7.2,shoal)),escarpment);
    const double cross=FMath::Abs(y-Passage25(x));
    const double banks=Ease(5.,17.,cross+wave*1.24)*Ease(64.,28.,cross);
    const double shelf25=-25.2+1.37*FMath::Cos(u*.076)+wave*.84+banks*(4.24+1.43*wave);
    const double reach=Ease(286.,181.,FMath::Abs(u))*Ease(94.,41.,cross)*escarpment;
    return FMath::Lerp(natural,shelf25,reach);
 }
};
