// A metre grade line follows the melt incisions. The translucent edge
// intersects the actual banks on both sides, including the terminal pool.
void IceGallery(FPoolMesh& brook){
 using namespace LQ::Icefield;
 if(MeltProfile.Num()!=MeltCount*3)return;
 constexpr int across=33;
 for(int i=0;i<MeltCount;i+=2){
    const int lo=FMath::Max(0,i-4),hi=FMath::Min(i+4,MeltCount-1);
    const float* row=MeltProfile.GetData()+3*i;
    const double s=MeltStart+i,y=-8200.-s;
    const double grade=(MeltProfile[3*hi+1]-MeltProfile[3*lo+1])/(hi-lo);
    const double bend=(MeltProfile[3*hi]-MeltProfile[3*lo])/(hi-lo);
    const FVector motion=FVector(bend,-1.,0.).GetSafeNormal();
    for(int j=0;j<=across;++j){
       const double t=2.*j/across-1.;
       const double x=row[0]+t*row[2];
       const double bottom=Height(x,y),level=row[1];
       const double thin=Ramp(4.8,.217,level-bottom);
       const double pressure=Ramp(.032,.492,-grade);
       const double ripple=Ramp(24.,9.,row[2])*.054+.071*pressure;
       const double surface=level+.068+ripple*T(y,x,7.)-.193*t*t*t*t*t*t;
       FVector n=FVector(.038*t,grade,1.).GetSafeNormal();
       FColor c(uint8(255.*thin),uint8(255.*pressure),uint8(127.*(1.+motion.X)),uint8(255.*Ramp(.0,17.,level-bottom)));
       const int k=brook.Add(FVector(x,y,surface),n,c,t,s*.014);
       if(j&&i)brook.Quad(k-across-1,k-across-2,k,k-1);
    }
 }
 UE_LOG(LogTemp,Display,TEXT("ICE_GALLERY shells=Shelves walls=Cleft melt=%d"),brook.Vert.Num());
}
