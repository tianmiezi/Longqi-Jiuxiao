// Tile origins and edge knots coincide exactly at each 25 m survey sample.
// The low ridges and the river valley get denser, irregular interior triangles.
static void LongqiMesh(int id,TArray<UStaticMesh*>& pending,bool rebuild){
 const int a=id%LQ::Cols,b=id/LQ::Cols;
 const auto key=LQ::TileName(a,b);
 if(!rebuild&&FPackageName::DoesPackageExist(TEXT("/Game/World/")+key))return;
 const int f=LQ::Factor(a,b),n=160*f,w=n+1;
 const float gap=25.f/f,x0=a*4000-32000,y0=b*4000-24000;
 Body mesh;
 TArray<FVertexInstanceID> idx;idx.Reserve(w*w);
 TArray<float> heights;heights.Reserve(w*w);
 FRandomStream rng(id*3937+9190);
 auto shared=[&](int p,int q){
    if(!LQ::Upland::Occupied[id]||p<0||q<0||p>=16||q>=12||!LQ::Upland::Occupied[p+16*q])return f;
    int one=f,two=LQ::Factor(p,q);
    while(two){const int r=one%two;one=two;two=r;}
    return f/one;
 };
 const int west=shared(a-1,b),east=shared(a+1,b),north=shared(a,b-1),south=shared(a,b+1);
 for(int r=0;r<=n;r++)for(int c=0;c<=n;c++){
    float x=c*gap+x0,y=r*gap+y0;
    const bool sinter=a==6&&b==7&&c>=36*f&&r>=20*f&&c<=116*f&&r<=100*f;
    const bool tributary=a==9&&b==6&&LQ::Spill::Fits(x,y);
    const bool inner=c>0&&r>0&&c<n&&r<n&&!sinter&&!tributary;
    float z=LQ::Bed(x,y);
    // Keep the base survey vertices. Jitter sub-samples in the tangent plane.
    const bool channel=LQ::Upland::Flowing[id]&&LQ::Upland::Bank(x,y,8.f);
    if(inner&&!channel&&f>1&&(c%f||r%f)&&z>10&&LQ::Water(x,y)==0){
       x+=gap*rng.FRandRange(-.192f,.192f);y+=gap*rng.FRandRange(-.192f,.192f);z=LQ::Bed(x,y);
    }
    // Common tangent along a tile boundary. Resolve finer normals inside
    // the patch. Do not extrude every second vertex along the same grid.
    const bool border=c==0||r==0||c==n||r==n;
    const float span=border?10.f:FMath::Clamp(.91f*gap,2.6f,14.f);
    FVector norm=Face(x,y,span);
    const bool icySeam=border&&f==8&&y> -13320.f&&y< -8130.f&&x> -8520.f&&x< -7250.f;
    const int edge=c==0?west:c==n?east:r==0?north:south;
    if(border&&!icySeam&&edge>1&&((c%edge)||(r%edge))){
       const float p=c%edge?float(c%edge)/edge:float(r%edge)/edge;
       const float dx=c%edge?edge*gap:0.f,dy=r%edge?edge*gap:0.f;
       z=FMath::Lerp(LQ::Bed(x-p*dx,y-p*dy),LQ::Bed(x+(1-p)*dx,y+(1-p)*dy),p);
    }
    if(inner&&!channel&&f>1&&z>=34.f&&norm.Z<.72f&&LQ::Water(x,y)==0.f&&!(y<-4400.f&&z>1870.f)){
       const float a1=T(.82f*x-.3f*y,.26f*x+.87f*y+.32f*z,42.f);
       const float a2=T(.76f*x+.27f*y,.67f*z+.44f*y,18.f);
       z+=(FMath::Abs(.58f*a1+.36f*a2)-.21f)*7.6f*Ramp(.72f,.34f,norm.Z);
    }
    // Vertex channels are moisture, forest potential and summit snow.
    FVector eco=LQ::Habitat(x,y);
    int k=idx.Add(mesh.Point(FVector(x-x0,y-y0,z),norm,eco));
    heights.Add(z);
    if(c&&r){
       if(sinter&&c>36*f&&r>20*f)continue;
       // North and south cut through tile 105. Preserve the existing
       // water curtain and grotto in the open end of the inset.
       if(a==9&&b==6&&c>84*f&&c<=140*f&&r>7*f&&r<=87*f&&
          !(c<=110*f&&r>41*f&&r<=53*f))continue;
       // Open only the near-vertical section which used to seal the cave.
       // The procedural vault includes its own hanging-lake floor and apron.
       if(a==9&&b==6&&x>=6450.&&x<=6531.5&&y>=1068.&&y<=1212.)continue;
        const int u=k-w-1,l=k-1,t=k-w;
        if(FMath::Abs(heights[u]-z)+rng.FRandRange(-.28,.28)<FMath::Abs(heights[l]-heights[t])){
           mesh.Tri(idx[u],idx[l],idx[k]);mesh.Tri(idx[u],idx[k],idx[t]);
        }else{
           mesh.Tri(idx[u],idx[l],idx[t]);mesh.Tri(idx[t],idx[l],idx[k]);
        }
    }
 }
 mesh.Save(key,false,&pending,rebuild);
}
#include "FlowerBake.inl"
// Sixteen connected Nanite patches resolve the smaller carbonate steps.
// Position, level and mineral front come from the same registered samples.
static int SinterMeshes(){
 using namespace LQ::Rimstone;
 if(!LQ::Load())return 1;
 TArray<UStaticMesh*> parts;
 for(int r=0;r<4;r++)for(int c=0;c<4;c++){
    Body body;TArray<FVertexInstanceID> verts;verts.Reserve(401*401);
    int x0=West+c*500,y0=North+r*500;
    for(int y=0;y<=400;y++)for(int x=0;x<=400;x++){
       const int i=x+400*c+(y+400*r)*Wd;
       const auto K=Deposits.GetData()+i*3;
       const float wx=x0+x*1.25f,wy=y0+y*1.25f;
       const FVector colour(K[0]/255.,K[1]/255.,K[2]/255.);
       auto a=body.Point({x*1.25,y*1.25,Base[i]/32.},Face(wx,wy,1.48f),colour,WaterType[i]/255.f);
       const int k=verts.Add(a);
       if(x&&y){
          if(FMath::Abs(int(Base[i])-Base[i-Wd-1])<=FMath::Abs(int(Base[i-1])-Base[i-Wd])){
             body.Tri(verts[k-402],verts[k-1],a);body.Tri(verts[k-402],a,verts[k-401]);
          }else{
             body.Tri(verts[k-402],verts[k-1],verts[k-401]);body.Tri(verts[k-401],verts[k-1],a);
          }
       }
    }
    body.Save(Key(c,r),false,&parts,true);
    if(c==3){Body::Flush(parts);CollectGarbage(RF_NoFlags);}
 }
 UE_LOG(LogTemp,Display,TEXT("ISLE_MESH_READY sinter=16"));return 0;
}
static int LongqiBake(const FString& args){
 if(args.Contains(TEXT("HorizonPetals")))return BakePetalHorizon();
 if(args.Contains(TEXT("RimstoneOnly")))return SinterMeshes();
 if(args.Contains(TEXT("FarPetals")))return BakeFlowerBanks();
 if(args.Contains(TEXT("Wildflowers")))return BakeSouthFlowers();
 if(!LQ::Load())return 1;
 if(args.Contains(TEXT("ReachSurvey"))){
    // Export the same lip, cave and banks that the rider encounters.
    // No Karst height addendum here. Its overhanging meshes are separate.
    constexpr int nx=1121,ny=1601;
    TArray<uint8> raw;raw.SetNumUninitialized(nx*ny*3*sizeof(float));
    auto* data=reinterpret_cast<float*>(raw.GetData());
    for(int i=0;i<ny;++i){
       float y=175.f+1.25f*i;
       for(int j=0;j<nx;++j){
          const float x=6100.f+1.25f*j;
          const float z=LQ::Z(LQ::Rock,x,y);
          const int k=(i*nx+j)*3;
          data[k]=LQ::Reach::Cut(x,y,LQ::Mountain(x,y,z));
          data[k+1]=LQ::Reach::Inside(x,y)?float(LQ::Reach::Surface(x,y)):FMath::Max(0.f,LQ::Z(LQ::Pools,x,y));
          data[k+2]=z;
       }
    }
    if(!FFileHelper::SaveArrayToFile(raw,*(FPaths::ProjectSavedDir()/TEXT("Biosphere/ReachBefore.f32"))))return 1;
    UE_LOG(LogTemp,Display,TEXT("ISLE_MESH_READY reach_samples=%d"),nx*ny);return 0;
 }
 if(args.Contains(TEXT("KarstOnly"))){
    TArray<UStaticMesh*> shapes;
    for(int i=0;i<=26;i++){
       const auto file=FPaths::ProjectSavedDir()/TEXT("RiverRock")/FString::Printf(TEXT("Rock_%02d.bin"),i);
       TArray<uint8> packed;
       if(!FFileHelper::LoadFileToArray(packed,*file)||packed.Num()<8)return 1;
       int32 count=0,tris=0;FMemory::Memcpy(&count,packed.GetData(),4);FMemory::Memcpy(&tris,packed.GetData()+4,4);
       if(count<=0||tris<=0||8+int64(count)*24+int64(tris)*12!=packed.Num())return 1;
       Body mesh;TArray<FVertexInstanceID> ids;ids.Reserve(count);
       const float* p=reinterpret_cast<const float*>(packed.GetData()+8);
       for(int j=0;j<count;j++,p+=6){
          ids.Add(mesh.Point(FVector(p[0],p[1],p[2]),FVector(p[3],p[4],p[5]),FVector(.4,.08,.01)));
       }
       const int32* face=reinterpret_cast<const int32*>(p);
       for(int j=0;j<tris;j++,face+=3)mesh.Tri(ids[face[0]],ids[face[1]],ids[face[2]]);
       mesh.Save(FString::Printf(TEXT("Longqi_Rib_%02d"),i),false,&shapes,true);
       if(shapes.Num()>=5||i==26){Body::Flush(shapes);CollectGarbage(RF_NoFlags);}
    }
    UE_LOG(LogTemp,Display,TEXT("LONGQI_GATE_READY surfaces=27"));return 0;
 }
 // These are collision envelopes of separate draw meshes. Burning them
 // into the coarse floor a second time creates floating rock facets.
 LQ::Snowline::All.Reset();
 LQ::Icefield::Scallops.Reset();
 LQ::Pediment::Near.Reset();
 LQ::Pediment::Grounds.Reset();
 int start=0,stop=LQ::Cols*LQ::Rows-1;
 FParse::Value(*args,TEXT("StartBlock="),start);FParse::Value(*args,TEXT("StopBlock="),stop);
 TArray<UStaticMesh*> pending;
 int budget=0;
 const bool parks=args.Contains(TEXT("ParksOnly"));
 for(int id=start;id<=stop;id++){
    if(args.Contains(TEXT("Backslope"))&&!LQ::Upland::Occupied[id])continue;
    if(args.Contains(TEXT("IceSheet"))&&(id%16<5||id%16>6||id/16<2||id/16>4))continue;
    if(parks){
       const int a=id%16,b=id/16;
       if(!((a>=5&&a<=6&&b>=2&&b<=4)||(a>=6&&a<=10&&b>=7&&b<=9)||
             (a==7&&b==6)||(a>=6&&a<=9&&b==10)||(a==6&&b==6)))continue;
    }
    LongqiMesh(id,pending,args.Contains(TEXT("Rework")));
    const int f=LQ::Factor(id%16,id/16);
    budget+=f*f;
    if(id==stop||budget>=23||pending.Num()>=16){
       Body::Flush(pending);CollectGarbage(RF_NoFlags);budget=0;
       UE_LOG(LogTemp,Display,TEXT("LONGQI_TILE %d / %d"),id+1,stop+1);
    }
 }
 if(!pending.IsEmpty())Body::Flush(pending);
 UE_LOG(LogTemp,Display,TEXT("LONGQI_LAND_DONE"));return 0;
}
