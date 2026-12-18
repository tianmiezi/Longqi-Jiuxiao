#include "IsleSluice.inl"
// Thermal water has its own mineral chemistry and level per pan.
// Dry edging is part of the same surface baked for the shore and ground.
// A suspended, wind-stretched, optically thin volume. Source and height
// are local to a vent, an active plume on a pool, or an impact at a sill.
static void Exhale(FPoolMesh& mist,FVector p,double width,double height,double amount,double phase){
 auto byte=[](double q){return uint8(FMath::Clamp(FMath::RoundToInt(q*255.),0,255));};
 FColor c(byte(amount),byte(width/102.),byte(height/54.),byte(phase));
 for(int b:{-1,1})for(int a:{-1,1}){
    const int k=mist.Add(p+FVector(.071*a,.071*b,.0),FVector::UpVector,c,a,b);
    if(a==1&&b==1)mist.Quad(k-3,k-2,k-1,k);
 }
}
static void SteamWells(FPoolMesh& mist,const TArray<uint8>& heat,FRandomStream& seed){
 using namespace LQ::Rimstone;
 auto vary=[&](float a,float b)->double{return seed.FRandRange(a,b);};
 for(int r=4;r<Wd-4;r+=3)for(int c=4;c<Wd-4;c+=3){
    const int k=c+r*Wd;
    if(Base[k]+19>=Level[k])continue;
    const double temp=heat[k]/255.;
    const double pressure=FMath::SmoothStep(.231,.877,temp);
    const double chance=.00121+.0248*pressure*pressure;
    if(seed.FRand()>chance)continue;
    const FVector p(West+c*1.25,North+r*1.25,Level[k]/32.+.071);
    const double width=vary(14.,36.)+pressure*23.;
    const double h=vary(4.11,9.87)+pressure*vary(1.,19.);
    const double opacity=(.101+.473*pressure)*vary(.371,.87);
    Exhale(mist,p,width,h,opacity,seed.FRand());
    if(temp>.51||seed.FRand()<.32){
       Exhale(mist,p+FVector(5.,2.1,.19),width*1.37,h*.39,opacity*.61,seed.FRand());
    }
 }
 TArray<uint8> active;
 if(!FFileHelper::LoadFileToArray(active,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/Vents.bin")))||active.Num()%20)return;
 const float* a=reinterpret_cast<const float*>(active.GetData());
 for(int i=0;i<active.Num()/20;++i,a+=5){
    const double temp=heat[Nearest(a[0],a[1])]/255.;
    const double strength=FMath::Clamp(temp*.601+.023,.099,.64);
    const FVector p(a[0],a[1],a[3]+.043);
    const double size=vary(7.5,16.)+1.373*a[4],h=vary(9.,26.)*(.59+.39*temp);
    Exhale(mist,p,size,h,strength,seed.FRand());
    Exhale(mist,p+FVector(2.,1.,.11),size*1.37,h*.48,strength*.743,seed.FRand());
    Exhale(mist,p-FVector(2.,.2,.0),size*2.48,h*.18,strength*.432,seed.FRand());
 }
}
static void Simmer(FPoolMesh& water){
 using namespace LQ::Rimstone;
 // Use 1.25 m triangles at lips and inlets, 5 m flat faces on open
 // water. Every intermediate boundary is level and in the same XY frame.
 TMap<int32,int32> shared;
 shared.Reserve(187000);
 auto quad=[&](int k,int step){
    const int z=Level[k];
    if(z==0)return;
    const uint8 kind=WaterType[k];
    const int q0=k+step,q1=k+step*Wd,q2=q1+step;
    if(FMath::Min(FMath::Min(int(Base[k]),int(Base[q0])),FMath::Min(int(Base[q1]),int(Base[q2])))>z+21)return;
    auto point=[&](int i)->int{
       const bool common=(Level[i]==z);
       if(common)if(const int* key=shared.Find(i))return *key;
       const double x=West+1.25*(i%Wd),y=North+1.25*(i/Wd);
       const uint8 depth=uint8(FMath::Clamp((z-int(Base[i]))/3,0,255));
       const int id=water.Add({x,y,z/32.+.022},FVector::UpVector,FColor(kind,depth,Deposits[i*3+1]),x*.01,y*.01);
       if(common)shared.Add(i,id);
       return id;
    };
    water.Quad(point(k),point(q0),point(q1),point(q2));
 };
 for(int r=0;r<Wd-4;r+=4)for(int c=0;c<Wd-4;c+=4){
    const int k=c+r*Wd;
    const int z=Level[k];
    bool uniform=true;
    for(int y=0;y<5&&uniform;y++)for(int x=0;x<5;x++){
       const int j=k+y*Wd+x;
       if(Level[j]!=z||(z>0&&Base[j]+13>=z)){uniform=false;break;}
    }
    if(uniform){if(z>0)quad(k,4);continue;}
    for(int j=0;j<4;j++)for(int i=0;i<4;i++){
       const int top=k+i+j*Wd;
       if(!Level[top]&&!Level[top+1]&&!Level[top+Wd]&&!Level[top+Wd+1])continue;
       if(Level[top]&&Level[top]==Level[top+1]&&Level[top]==Level[top+Wd]&&Level[top]==Level[top+1+Wd]){
          quad(top,1);continue;
       }
       // At unlike hydraulic levels assign an exact half-cell to each
       // measured node. The same nearest-node predicate is used in Pool().
       for(int b=0;b<2;b++)for(int a=0;a<2;a++){
          const int m=top+b*Wd+a;
          if(Level[m]==0||int(Base[m])>int(Level[m])+88)continue;
          const double x=West+1.25*(m%Wd),y=North+1.25*(m/Wd);
          const double stage=Level[m]/32.+.022;
          const FColor col(WaterType[m],uint8(FMath::Clamp((int(Level[m])-int(Base[m]))/3,0,255)),Deposits[m*3+1]);
          const int start=water.Vert.Num();
          for(int yy=0;yy<2;yy++)for(int xx=0;xx<2;xx++){
             const double X=x+(xx-a)*.625,Y=y+(yy-b)*.625;
             water.Add({X,Y,stage},FVector::UpVector,col,X*.01,Y*.01);
          }
          water.Quad(start,start+1,start+2,start+3);
       }
    }
 }
}
static void ThermalBaths(FPoolMesh& water,FPoolMesh& sheet,FPoolMesh& trickle,FPoolMesh& vapour){
 using namespace LQ::Rimstone;
 FRandomStream seed(841930);
 TArray<uint8> heat;
 if(!FFileHelper::LoadFileToArray(heat,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/PoolHeat.bin")))||heat.Num()!=Count){
    UE_LOG(LogTemp,Error,TEXT("Spring chemistry grid unavailable"));return;
 }
 Simmer(water);
 SteamWells(vapour,heat,seed);
 TArray<SpringRun::Landing> outlets;
 if(!SpringRun::Load(sheet,outlets)){
     UE_LOG(LogTemp,Error,TEXT("Missing measured spring films"));return;
 }
 for(const auto& foot:outlets){
    SpringRun::Foot(trickle,foot,seed);
    if(foot.drop>3.76){
       Exhale(vapour,FVector(foot.x,foot.y,foot.level),5.61+foot.width*2.73,
              1.41+foot.drop*.377,.096+.021*foot.drop,foot.phase);
    }
 }
 UE_LOG(LogTemp,Display,TEXT("ISLE_SPRING pansurface=%d sills=%d steam=%d ribbons=%d"),water.Faces.Num()/3,outlets.Num(),vapour.Vert.Num()/4,sheet.Faces.Num()/3);
}
