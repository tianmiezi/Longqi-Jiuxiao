// Each falling spring follows the underside of the actual graded
// spillway. Its width, travel time, held air and opacity are independent
// variables. Store the layer compactly and create only rendering buffers.
namespace SpringRun {
struct Vertex{
    float x,y,z;
    int16 nx,ny,nz;
    uint16 pad;
    uint8 width,branch,air,amount;
    float u,age;
};
static_assert(sizeof(Vertex)==32);
struct Landing{
    float x,y,level,dx,dy,width,drop,phase;
};
static_assert(sizeof(Landing)==32);
static bool Load(FPoolMesh& sheet,TArray<Landing>& landings){
    const FString folder=FPaths::ProjectContentDir()/TEXT("Survey/Longqi");
    TArray<uint8> file,feet;
    if(!FFileHelper::LoadFileToArray(file,*(folder/TEXT("LayerFilm.bin")))||file.Num()<8||
       !FFileHelper::LoadFileToArray(feet,*(folder/TEXT("BathLanding.bin"))))return false;
    auto read=[&](int p){int32 a;FMemory::Memcpy(&a,file.GetData()+p,4);return a;};
    const int32 n=read(4);
    if(read(0)!=0x52494144||n<1||n>1700||feet.Num()!=n*32)return false;
    landings.SetNumUninitialized(n);
    FMemory::Memcpy(landings.GetData(),feet.GetData(),n*32);
    const int32 total=(file.Num()-8-8*n)/32;
    if(total<=0||total>1800000)return false;
    sheet.Vert.Reserve(total);sheet.N.Reserve(total);sheet.UV.Reserve(total);
    sheet.Faces.Reserve(total*6);sheet.Ink.Reserve(total);sheet.Tan.Reserve(total);
    int32 p=8;
    double minOpen=1.e9;
    int32 occluded=0,airCount=0;
    for(int j=0;j<n;++j){
       if(p>file.Num()-8)return false;
       const int32 rows=read(p),cols=read(p+4);
       if(rows<4||rows>150||cols<3||cols>86||(cols&1)==0)return false;
       p+=8;
       if(p>file.Num()-rows*cols*32)return false;
       const auto* node=reinterpret_cast<const Vertex*>(file.GetData()+p);
       p+=rows*cols*32;
       for(int r=0;r<rows;r++)for(int c=0;c<cols;c++,node++){
          const FVector at(node->x,node->y,node->z);
          const FVector normal=FVector(node->nx,node->ny,node->nz).GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector);
          const int k=sheet.Add(at,normal,FColor(node->width,node->branch,node->air,node->amount),node->u,node->age);
          if(r&&c)sheet.Quad(k-cols-1,k-1,k-cols,k);
          if(c==cols/2){
             const double gap=at.Z-LQ::Rimstone::Floor(at.X,at.Y);
             if(gap<0.)++occluded;
             minOpen=FMath::Min(minOpen,gap);
             ++airCount;
          }
       }
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_FLOW pans=%d vertices=%d axis=%d buried=%d minDistance=%.3f"),n,total,airCount,occluded,minOpen);
    return p==file.Num();
}
static void Foot(FPoolMesh& trickle,const Landing& at,FRandomStream& seed){
    const FVector end(at.x,at.y,at.level),along(at.dx,at.dy,0.),right(-at.dy,at.dx,0.);
    const double radius=at.width,drop=at.drop,phase=at.phase;
    const double distance=FMath::Clamp(.22*drop,.33,1.);
    auto byte=[](double q){return uint8(FMath::Clamp(int(q*255.+.5),0,255));};
    auto accessible=[&](FVector p){
        const double h=LQ::Rimstone::Floor(p.X,p.Y);
        const double z=LQ::Rimstone::Level[LQ::Rimstone::Nearest(p.X,p.Y)]/32.;
        return FMath::Max(FMath::SmoothStep(.021,1.712,double(at.level)-h)*.41,
                FMath::SmoothStep(-.151,.284,double(at.level)-h)*(1.-FMath::SmoothStep(.19,.84,FMath::Abs(z-at.level))));
    };
    const double wide=radius*1.19+FMath::Min(1.51,.078*drop);
    const double travel=wide+1.63+drop*.23;
    // A disturbed lens where the sheet enters the pool. It loses its
    // enclosed air just downstream. Its edges follow the real shoreline.
    for(int k=0;k<=10;k++)for(int j=0;j<=13;j++){
        const double u=2.*j/13.-1.,s=k*.1;
        const double shift=FMath::Sin(3.1*u+7.*s+7.98*phase);
        const FVector site=end+along*(travel*(s-.264)+.471*shift)+right*((u+.121*FMath::Sin(5.1*s+8.62*phase))*wide*(.73+.476*s));
        const int id=trickle.Add({site.X,site.Y,end.Z+.052+.143*(1.-s)*(1.-s)+.023*shift},FVector::UpVector,
            FColor(byte(wide/10.),byte(phase),byte(distance),byte(accessible(site))),4.+u,s);
        if(k&&j)trickle.Quad(id-15,id-14,id-1,id);
    }
    const int jets=FMath::Clamp(int(2.1+.84*radius+.441*drop),4,16);
    for(int j=0;j<jets;++j){
       const double arc=seed.FRandRange(.47f,1.2f)*FMath::Clamp(.131*drop,.33,1.61);
       const FVector a=right*(.46+.86*seed.FRand())+along*(.67*seed.FRand()-.29);
       const FVector v=end+along*seed.FRandRange(-.39f,1.13f)+right*(radius*seed.FRandRange(-.71f,.71f));
       const double off=seed.FRand();
       const int open=byte(FMath::Max(.24,accessible(v)));
       for(int z=0;z<=1;++z)for(int x=0;x<=1;++x){
           int k=trickle.Add(v+a*(arc*(2.*x-1.))+FVector(.09,.0,arc)*z+along*(arc*.63*z),along,
               FColor(byte(arc*.26),byte(off),byte(distance),open),8.+(x*2.-1.),double(z));
           if(x&&z)trickle.Quad(k-3,k-2,k-1,k);
       }
    }
}
}
