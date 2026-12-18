// Single bubble motes rise from known vent mouths. Heights are in metres,
// travel/phase/size in vertex colour. No screen overlay is attached to the eye.
static void MineralAir(FPoolMesh& fizz){
 const FString path=FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Vents.bin");
 if(!FPaths::FileExists(path))return;
 TArray<uint8> data;
 if(!FFileHelper::LoadFileToArray(data,*path)||data.Num()%20)return;
 const float* p=reinterpret_cast<const float*>(data.GetData());
 FRandomStream seed(32087);
 for(int i=0;i<data.Num()/20;i++,p+=5){
   const double height=p[3]-p[2]-.227;
   if(height<=.21||height>45.)continue;
   const double span=p[4];
   const int clusters=FMath::RoundToInt32(19.+span*4.+2.2*height);
   for(int k=0;k<clusters;++k){
      const double angle=seed.FRand()*UE_DOUBLE_TWO_PI;
      const double radius=span*.163*seed.FRand();
      const int phase=seed.RandRange(0,254);
      const double size=seed.FRand()*.97;
      const FColor hue(FMath::Clamp(FMath::RoundToInt32(height*5.),1,255),phase,
          uint8(31.+223.*size*size*size),seed.RandRange(0,254));
      const FVector centre(p[0]+FMath::Cos(angle)*radius,p[1]+FMath::Sin(angle)*radius,p[2]);
      for(int v:{-1,1})for(int u:{-1,1}){
         const int j=fizz.Add(centre+FVector(.043*u,.043*v,0.),FVector::UpVector,hue,u,v);
         if(v==1&&u==1)fizz.Quad(j-3,j-2,j-1,j);
      }
   }
 }
 UE_LOG(LogTemp,Display,TEXT("ISLE_WELLHEAD beds=%d motes=%d"),data.Num()/20,fizz.Vert.Num()/4);
}
