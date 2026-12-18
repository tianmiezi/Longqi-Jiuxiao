#include "StrataCommandlet.h"
#include "CapeField.h"
#include "CrownTraits.h"
#include "AlpineFlora.h"
#include "ElderNames.h"
#include "EastNames.h"
#if WITH_EDITOR
#include "StaticMeshAttributes.h"
#include "MeshDescriptionBuilder.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "UObject/SavePackage.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/PackageName.h"
#include "AssetCompilingManager.h"
#include "Async/ParallelFor.h"
namespace {
using namespace Cape;
struct Body {
 FMeshDescription Data;
 FMeshDescriptionBuilder B;
 FPolygonGroupID Group;
 Body(){
  FStaticMeshAttributes(Data).Register();B.SetMeshDescription(&Data);
  B.SetNumUVLayers(1); Group=B.AppendPolygonGroup(TEXT("Surface"));
 }
 FVertexInstanceID Point(FVector p,FVector normal,FVector color=FVector::ZeroVector,float flex=0){
    auto a=B.AppendInstance(B.AppendVertex(p*100.));
    FVector axis=FMath::Abs(normal.X)<.8?FVector::ForwardVector:FVector::RightVector;
    B.SetInstanceTangentSpace(a,normal,(axis-normal*(axis|normal)).GetSafeNormal(),1.f);
    B.SetInstanceColor(a,FVector4f(color.X,color.Y,color.Z,1));
    B.SetInstanceUV(a,FVector2D(flex,p.Z));return a;
 }
 void Tri(FVertexInstanceID a,FVertexInstanceID b,FVertexInstanceID c){B.AppendTriangle(a,b,c,Group);}
 static void Write(UStaticMesh* mesh){
    auto* pack=mesh->GetOutermost();
    FString path=pack->GetName(),Key=mesh->GetName();
    mesh->MarkPackageDirty();FAssetRegistryModule::AssetCreated(mesh);
    FSavePackageArgs args;args.TopLevelFlags=RF_Standalone|RF_Public;
    FString file=FPackageName::LongPackageNameToFilename(path,FPackageName::GetAssetPackageExtension());
    if(!UPackage::SavePackage(pack,mesh,*file,args))UE_LOG(LogTemp,Fatal,TEXT("Save failed %s"),*Key);
    UE_LOG(LogTemp,Display,TEXT("CAPE_SAVED %s"),*Key);
 }
 static void Flush(TArray<UStaticMesh*>& tiles){
    if(tiles.IsEmpty())return;
    UStaticMesh::BatchBuild(tiles,true);
    FAssetCompilingManager::Get().FinishAllCompilation();
    for(auto* mesh:tiles)Write(mesh);
    tiles.Reset();
 }
 void Save(FString Key,bool leaves=false,TArray<UStaticMesh*>* batch=nullptr,bool rebake=false){
    FString path=TEXT("/Game/World/")+Key;
    const bool fish=Key.StartsWith(TEXT("Fry_"));
    const bool exists=FPackageName::DoesPackageExist(path);
    if(!fish&&exists&&!rebake)return;
    UPackage* pack=exists?LoadPackage(nullptr,*path,LOAD_None):CreatePackage(*path);
    check(pack);
    if(exists)pack->FullyLoad();
    auto* mesh=exists?FindObjectChecked<UStaticMesh>(pack,*Key):NewObject<UStaticMesh>(pack,*Key,RF_Public|RF_Standalone);
    if(exists){
       FAssetCompilingManager::Get().FinishAllCompilation();
       mesh->GetStaticMaterials().Reset();
       mesh->SetNumSourceModels(0);
    }
    const bool ancient=Key==ElderKey(0)||Key==ElderKey(1)||Key==ElderKey(2)||Key==ElderKey(3);
    auto* material=LoadObject<UMaterialInterface>(nullptr,Key.StartsWith(TEXT("Plant_East_"))?TEXT("/Game/World/M_Eastern.M_Eastern"):ancient?TEXT("/Game/World/M_Elders.M_Elders"):Key.StartsWith(TEXT("Plant_"))?TEXT("/Game/World/M_Timberline.M_Timberline"):fish?TEXT("/Game/World/M_Pelagic.M_Pelagic"):Key.StartsWith(TEXT("Timber_"))?TEXT("/Game/World/M_Sprays.M_Sprays"):leaves?TEXT("/Game/World/M_Needles.M_Needles"):TEXT("/Game/World/M_Headland.M_Headland"));
    check(material);
    mesh->GetStaticMaterials().Add(FStaticMaterial(material,TEXT("Surface"),TEXT("Surface")));
    if(fish){
       auto* membrane=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/World/M_FinWeb.M_FinWeb"));
       check(membrane);
       mesh->GetStaticMaterials().Add(FStaticMaterial(membrane,TEXT("FinWeb"),TEXT("FinWeb")));
    }
    auto& build=mesh->AddSourceModel().BuildSettings;
    build.bRecomputeNormals=false;build.bRecomputeTangents=false;build.bGenerateLightmapUVs=false;
    build.bUseFullPrecisionUVs=false;
    build.DistanceFieldResolutionScale=Key.StartsWith(TEXT("Longqi_"))?.065f:Key.StartsWith(TEXT("Geo_"))?.18f:fish?0.f:leaves?.45f:1.f;
    FMeshNaniteSettings ns;ns.bEnabled=!fish;if(leaves)ns.ShapePreservation=ENaniteShapePreservation::PreserveArea;
    ns.FallbackPercentTriangles=.075f;ns.FallbackRelativeError=1.f;mesh->SetNaniteSettings(ns);
    mesh->CreateMeshDescription(0,MoveTemp(Data));mesh->CommitMeshDescription(0);
    if(batch){batch->Add(mesh);return;}
    mesh->Build(true);Write(mesh);
 }
};

#include "Timber18Bake.inl"
#include "IsleStoneBake.inl"
#include "IsleRiparianPlants.inl"
#include "LongqiBake.inl"
#include "FishShape.inl"
#include "Limestone.inl"
#include "AlpinePlants.inl"
#include "OldGrowth.inl"
#include "EasternTrees.inl"
#include "JadeGrove.inl"

// A coarse drainage pass cuts valleys. The finer pass resolves tributaries.
// Splitting runoff among downslope neighbours avoids grid-aligned creases.
void Drainage(){
 TArray<float> coarse;
 for(int octave=0;octave<2;octave++){
  const int stride=octave?1:4;
  const int w=(BedW-1)/stride+1,h=(BedH-1)/stride+1,total=w*h;
  const float cell=3.125f*stride;
  TArray<float> initial,level,water,hard,delta;
  initial.SetNumUninitialized(total);level.SetNumUninitialized(total);hard.SetNumUninitialized(total);
  water.SetNumUninitialized(total);delta.SetNumUninitialized(total);
  ParallelFor(h,[&](int row){
   float y=row*cell-3600;
   for(int col=0;col<w;col++){
    const int k=row*w+col;
    float x=400+col*cell,z=Mass(x,y);
    initial[k]=level[k]=z;hard[k]=1;
    if(z<=10)continue;
    float a=.82f*x-.38f*y,b=.71f*y+.48f*x;
    float relief=Ramp(45,645,z);
    float band=z+x*.27f-y*.17f+34*T(a,b,276)+7*T(x,-y,59);
    hard[k]=S(.46f+.19f*FMath::Sin(band*.106f)+.54f*T(a*.45f,b,88)+.62f*T(b,a,225));
    if(octave){
      level[k]+=Interpolate(coarse,(BedW-1)/4+1,FMath::Min(447.99f,col*.25f),FMath::Min(575.99f,row*.25f));
      float step=FMath::Tanh(2.15f*FMath::Sin(band*.163f+T(a,b,28)*.48f));
      float breaks=(.21f-FMath::Abs(T(a*.59f,b,36)))*7.4f+T(y,x,14)*3.9f+T(x,y,7)*1.32f;
      level[k]+=relief*(step*(.55f+2.85f*hard[k])+breaks);
    }else{
      float spur=40.f*T(a,b,411)+64.f*(.24f-FMath::Abs(T(a*.67f,b,170)))+21.f*T(b,a,97);
      level[k]+=relief*(spur+18.f*(hard[k]-.5f));
    }
   }
  });
  TArray<int> order;order.Reserve(total);
  for(int r=1;r<h-1;r++)for(int c=1;c<w-1;c++)if(initial[r*w+c]>12)order.Add(r*w+c);
  const int neigh[8]={-1,1,w,-w,-w-1,w-1,w+1,1-w};
  for(int pass=0;pass<(octave?3:7);pass++){
    order.Sort([&](int a,int b){return level[a]>level[b];});
    for(int k=0;k<total;k++){water[k]=1;delta[k]=0;}
    for(int k:order){
      float mass=0,grade=0,parts[8];
      for(int n=0;n<8;n++){
        float slope=FMath::Max(0.f,level[k]-level[k+neigh[n]])*(n<4?1.f:.7071f)/cell;
        grade=FMath::Max(grade,slope);
        parts[n]=FMath::Square(FMath::Square(slope));mass+=parts[n];
      }
      if(mass<.000001f)continue;
      for(int n=0;n<8;n++)water[k+neigh[n]]+=.991f*water[k]*parts[n]/mass;
      float power=FMath::Min(4.1f,FMath::Pow(water[k],.36f)-.67f);
      float soil=(1.32f-.67f*hard[k])*Ramp(22,195,initial[k]);
      delta[k]=-cell*(octave?.275f:.164f)*power*soil*FMath::Min(1.4f,grade);
    }
    for(int k:order)level[k]+=delta[k];
    // Relax loose scree; resistant strata keep their long exposed edges.
    for(int sweep=0;sweep<3;sweep++)for(int k:order){
       float cap=cell*(.71f+hard[k]*1.01f+.27f*Ramp(350,870,initial[k]));
       float jump=0;int low=k;
       for(int j=0;j<8;j++){
          int to=k+neigh[j];float d=level[k]-level[to]-cap*(j<4?1.f:1.4142f);
          if(d>jump){jump=d;low=to;}
       }
       level[k]-=jump*.34f;level[low]+=jump*.15f;
    }
  }
  if(!octave)coarse.SetNumUninitialized(total);else Basin.SetNumUninitialized(total);
  for(int i=0;i<total;i++){
    float x=i%w*cell,y=i/w*cell;
    float blend=Ramp(0,199,FMath::Min(FMath::Min(x,5600-x),FMath::Min(y,7200-y)));
    float diff=blend*(level[i]-initial[i]);
    if(octave)Basin[i]=int16(FMath::RoundToInt(FMath::Clamp(diff,-350.f,350.f)*16.f));
    else coarse[i]=diff;
  }
 }
 TArrayView<const uint8> data(reinterpret_cast<const uint8*>(Basin.GetData()),Basin.Num()*2);
 if(!FFileHelper::SaveArrayToFile(data,*BasinFile()))UE_LOG(LogTemp,Fatal,TEXT("Drainage write failed"));
 UE_LOG(LogTemp,Display,TEXT("CAPE_DRAINAGE %d points"),Basin.Num());
}
void SectorMesh(int i,int j,int n,bool rebake=false){
 Body g;int w=n+3;TArray<FVertexInstanceID> pts;pts.Reserve(w*w);
 float step=float(Tile)/n;
 for(int r=0;r<w;r++)for(int c=0;c<w;c++){
   const float x=FMath::Clamp(c-1,0,n)*step,y=FMath::Clamp(r-1,0,n)*step;
   const float ax=i*Tile+x,ay=j*Tile+y;
   const float z=Height(ax,ay);
   const bool wall=r==0||c==0||r==w-1||c==w-1;
   const FVector normal=Face(ax,ay,step*.68f);
   FVector color(1,0,0);
   if(AlpineTile(i,j)&&Alps.Num()){
      const auto& p=Alps[FMath::Clamp(FMath::RoundToInt((ay+2400)*.5f),0,2400)*AlpWidth+FMath::Clamp(FMath::RoundToInt((ax-800)*.5f),0,2400)];
      color.Y=p.Shelter/255.;color.Z=p.Snow/255.;
   }
   int k=pts.Add(g.Point({x,y,z-(wall?step*3.5f:0.f)},normal,color));
   if(c&&r){g.Tri(pts[k-w-1],pts[k-1],pts[k]);g.Tri(pts[k-w-1],pts[k],pts[k-w]);}
 }
 g.Save(Sector(i,j),false,nullptr,rebake);
}

// Editor only. Each texel covers 2x2 m. Two depth ranges keep the surf
// accurate to a few centimetres without a floating point texture.
void Soundings(bool ocean=false){
 const FString path=ocean?TEXT("/Game/World/T_Offshore"):TEXT("/Game/World/T_Soundings");
 if(FPackageName::DoesPackageExist(path))return;
 constexpr int width=4096;
 TArray<FColor> pixels;
 pixels.SetNumUninitialized(width*width);
 ParallelFor(width,[&](int y){
   auto byte=[](float v){return uint8(255.f*S(v)+.5f);};
   const float b=ocean?8*y-16380.f:2*y-4095.f;
   for(int x=0;x<width;x++){
     const float a=ocean?8*x-13980.f:2*x-1023.f;
     const float depth=ocean?-OuterHeight(a,b):-Height(a,b);
     // The alpha channel records the splash zone. Shoreward distance is
     // smoothed below so that waves turn around the edges of a headland.
     pixels[y*width+x]=FColor(byte((depth+3.f)*.05f),byte(depth/101.f),byte((depth+12.f)/41.f),byte((depth+1.4f)/3.f));
   }
 });
 TArray<FColor> temp;
 temp.SetNumUninitialized(width*width);
 auto blur=[&](const TArray<FColor>& from,TArray<FColor>& to,int step){
   ParallelFor(width,[&](int y){
     for(int x=0;x<width;x++){
       const int pos=y*width+x;
       FColor c=from[pos];
       if(x>=12&&y>=12&&x<width-12&&y<width-12){
          int z=0,a=0;
          for(int k=-12;k<=12;k++){
            const FColor v=from[pos+k*step];
            if(k>=-4&&k<=4)z+=int(v.B)*(5-FMath::Abs(k));
            a+=int(v.A)*(13-FMath::Abs(k));
          }
          c.B=uint8((z+12)/25);c.A=uint8((a+84)/169);
       }
       to[pos]=c;
     }
   });
 };
 blur(pixels,temp,1);blur(temp,pixels,width);
 UPackage* pkg=CreatePackage(*path);
 auto* tex=NewObject<UTexture2D>(pkg,ocean?TEXT("T_Offshore"):TEXT("T_Soundings"),RF_Public|RF_Standalone);
 tex->Source.Init(width,width,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(pixels.GetData()));
 tex->SRGB=false;tex->NeverStream=true;tex->MipGenSettings=TMGS_NoMipmaps;
 tex->CompressionSettings=TC_VectorDisplacementmap;tex->AddressX=TA_Clamp;tex->AddressY=TA_Clamp;tex->Filter=TF_Bilinear;
 tex->UpdateResource();tex->MarkPackageDirty();FAssetRegistryModule::AssetCreated(tex);
 FAssetCompilingManager::Get().FinishAllCompilation();
 FSavePackageArgs args;args.TopLevelFlags=RF_Standalone|RF_Public;
 FString file=FPackageName::LongPackageNameToFilename(path,FPackageName::GetAssetPackageExtension());
 if(!UPackage::SavePackage(pkg,tex,*file,args))UE_LOG(LogTemp,Fatal,TEXT("Cannot save T_Soundings"));
 UE_LOG(LogTemp,Display,TEXT("CAPE_DEPTH_READY %d"),pixels.Num());
}

#include "WatershedBake.inl"
void OceanTerrain(){
 TArray<UStaticMesh*> batch;
 int tiles=0;
 for(int i=TileLo+TileShift;i<TileHi+TileShift;i++)for(int j=TileLo;j<TileHi;j++){
    if(i>=-1&&i<8&&j>=-5&&j<5)continue;
    float peak=-160;
    for(int y=0;y<=Tile;y+=44)for(int x=0;x<=Tile;x+=44)
       peak=FMath::Max(peak,OuterHeight(i*Tile+x,j*Tile+y));
    if(peak<-31)continue;
    ++tiles;
    if(FPackageName::DoesPackageExist(TEXT("/Game/World/")+ReefKey(i,j)))continue;
    int n=176;
    for(const auto& spot:Benches)if(FMath::Abs(i*800+400-spot.X)<490&&FMath::Abs(j*800+400-spot.Y)<490)n=224;
    const int w=n+3;
    const float step=800.f/n;
    TArray<float> heights;TArray<FVector> hues;
    heights.SetNumUninitialized(w*w);hues.Init(FVector(1,0,0),w*w);
    ParallelFor(w,[&](int row){
       for(int col=0;col<w;col++){
          int k=row*w+col;
          heights[k]=OuterHeight(i*Tile+(col-1)*step,j*Tile+(row-1)*step,&hues[k]);
       }
    });
    Body g;TArray<FVertexInstanceID> pts;pts.Reserve(w*w);
    for(int row=0;row<w;row++)for(int col=0;col<w;col++){
       int x=FMath::Clamp(col,1,w-2),y=FMath::Clamp(row,1,w-2),id=y*w+x;
       FVector normal(heights[id-1]-heights[id+1],heights[id-w]-heights[id+w],step*2.f);
       float z=heights[id]-((x!=col||y!=row)?step*4:0);
       int k=pts.Add(g.Point({(x-1)*step,(y-1)*step,z},normal.GetSafeNormal(),hues[id]));
       if(row&&col){g.Tri(pts[k-w-1],pts[k-1],pts[k]);g.Tri(pts[k-w-1],pts[k],pts[k-w]);}
    }
    g.Save(ReefKey(i,j),false,&batch);
    if(batch.Num()==12){Body::Flush(batch);CollectGarbage(RF_NoFlags);}
 }
 Body::Flush(batch);
 UE_LOG(LogTemp,Display,TEXT("ISLAND_MESHES %d"),tiles);
}
#include "LittoralGeometry.inl"

// Wood and leaves are modelled in metres. The same dimensions drive spacing in Cape.cpp.
void Canopy(int species){
 Body tree;tree.B.SetNumUVLayers(2);
 FRandomStream seq(33667+species*9283);
 auto r=[&](double lo,double hi){return double(seq.FRandRange(lo,hi));};
 const FVector up=FVector::UpVector;
 auto unit=[](double a){return FVector(FMath::Cos(a),FMath::Sin(a),0);};
 const double H=ForestHeight[species];
 const double R=ForestRadius[species];
 const bool fir=species<4, pine=species>=4&&species<9, salt=species==7||species==8;
 const bool birch=species==10||species==12;
 const FVector wood=birch?FVector(.263,.221,.17):pine?FVector(.114,.065,.037):FVector(.073,.051,.034);
 // Swept limbs taper from the heartwood outwards.
 auto limb=[&](FVector a,FVector b,double l,double h,int seg){
    const FVector ax=(b-a).GetSafeNormal();
    if(ax.IsNearlyZero())return;
    FVector e,f;ax.FindBestAxisVectors(e,f);
    FVertexInstanceID lo,hi;
    for(int j=0;j<=seg;j++){
      const double turn=2*PI*j/seg;
      const FVector side=e*FMath::Cos(turn)+f*FMath::Sin(turn);
      const FVector bark=wood*r(.71,1.18);
      auto i0=tree.Point(a+side*l,side,bark*.82), i1=tree.Point(b+side*h,side,bark);
      tree.B.SetInstanceUV(i0,FVector2D(-2,0),1);tree.B.SetInstanceUV(i1,FVector2D(-2,1),1);
      if(j){tree.Tri(lo,hi,i1);tree.Tri(lo,i1,i0);}
      lo=i0; hi=i1;
    }
 };
 // A folded leaf or needle spray. Lighting normals follow the outer branch envelope.
 auto feather=[&](FVector p,FVector stem,FVector half,FVector n,FVector color,double flex){
    const FVector blade=stem.GetSafeNormal(),edge=half.GetSafeNormal();
    const FVector m=(n+up*.56+blade*.51).GetSafeNormal();
    auto A=tree.Point(p,m,color*.56,flex);
    auto B=tree.Point(p+stem*.38+half,(m+edge*.285).GetSafeNormal(),color*.93,flex+.11);
    auto C=tree.Point(p+stem*.54+up*(half.Size()*.36),m,color,flex+.18);
    auto D=tree.Point(p+stem*.39-half,(m-edge*.285).GetSafeNormal(),color*.87,flex+.11);
    auto E=tree.Point(p+stem,(m+blade*.29).GetSafeNormal(),color*1.16,flex+.3);
    const double leaf=birch||species>=9?2.:0.;
    tree.B.SetInstanceUV(A,{leaf,0},1);tree.B.SetInstanceUV(B,{leaf+.48,1},1);
    tree.B.SetInstanceUV(C,{leaf+.5,0},1);tree.B.SetInstanceUV(D,{leaf+.48,-1},1);
    tree.B.SetInstanceUV(E,{leaf+1,0},1);
    tree.Tri(A,B,C);tree.Tri(C,B,E);tree.Tri(A,C,D);tree.Tri(D,C,E);
 };
 const FVector wind=unit(r(0.,6.283));
 const double bend=H*(salt?r(.19,.39):pine?r(.055,.145):fir?r(.006,.048):r(.05,.12));
 const double kink=r(1.4,3.3);
 auto trunk=[&](double t){
   return up*(H*t)+wind*(bend*t*(.87-.17*FMath::Cos(5*t)))+(wind^up)*(.31*bend*t*FMath::Sin(kink+6*t));
 };
 const double girth=salt?.237:fir?.205:pine?.248:.175;
 const double end=fir?1.:pine?.91:.833;
 for(int j=0;j<16;j++){
    double t0=j*end/16.,t1=(j+1)*end/16.;
    auto p0=trunk(t0)-up*(j==0?.71:.038),p1=trunk(t1);
    limb(p0,p1,girth*(1.03-t0)*(j==0?1.51:1.),girth*(1.03-t1),j<6?10:7);
 }
 for(int j=0;j<7;j++)limb(up*.46,unit(j*.91)*girth*r(2.1,3.9)-up*.22,.098,.027,5);
 if(fir||pine){
   // Leaders on spruce produce tiers. Mature pines lose lower limbs, retain
   // sun-facing boughs and develop clusters at the ends of their scaffolds.
   const int tiers=fir?(species==1?15:19):(salt?8:10);
   const double start=fir?(species==2?.279:.14):salt?.233:species==5?.52:.365;
   const FVector hue=fir?(species%2?FVector(.022,.058,.034):FVector(.026,.062,.04)):
                         (species%2?FVector(.041,.079,.032):FVector(.051,.088,.039));
   for(int stub=0;stub<(fir?12:22);stub++){
      FVector p=trunk(r(.064,start+.14));
      limb(p,p+unit(r(0,6.29))*r(.16,.83)+up*r(-.34,.12),.031,.008,4);
   }
   for(int i=0;i<tiers;i++){
     double u=double(i)/tiers;
     double z=start+(end-start)*u;
     const int count=fir?int(r(4.,7.9)):int(r(3.4,5.95));
     double angle=2.39996*i+r(-.46,.46);
     double profile=fir?FMath::Pow(1.-u,.72)*(.79+.26*FMath::Sin(u*PI*1.27)):
                         (.56+.51*FMath::Sin(u*PI))*(1.-.186*u);
     const double breadth=R*profile*r(.84,1.09);
     for(int k=0;k<count;k++){
       double t=FMath::Clamp(z+r(-.021,.021),.055,.98);
       auto dir=unit(angle+2*PI*(k+r(-.27,.27))/count);
       double favored=dir|wind;
       if(r(0,1)<(salt?.21-.15*favored:fir?.051:.146))continue;
       FVector side=dir^up;
       const double len=breadth*r(.74,1.17)*(1.+(salt?.39:.108)*favored);
       const double reach=FMath::Min(len,1.08*(1.-t)*H+.48);
       const FVector root=trunk(t);
       const double grade=fir?r(-.3,.065)+.235*u:pine?r(.052,.39):.16;
       const double sag=fir?r(.09,.26):r(-.14,.086);
       const double lateral=r(-.23,.23);
       auto at=[&](double a){
         return root+dir*reach*a+side*reach*lateral*a*a+up*reach*(a*grade-sag*FMath::Sin(PI*a)+.13*a*a*a);
       };
       double diam=(.011+.014*reach)*(pine?1.35:1.);
       for(int j=0;j<4;j++)limb(at(j*.25),at(j*.25+.25),diam*(1.-j*.2),diam*(.8-j*.2),5);
       const int shoots=fir?11:16;
       const double tone=r(.72,1.18)*(.8+.27*u);
       for(int j=0;j<shoots;j++){
          double v=(j+r(.02,.98))/shoots;
          if(pine)v=.22+v*.78;
          const double sign=j%2?-1.:1.;
          FVector hub=at(v);
          const double width=FMath::Min(reach*.44+.11,(fir?.97:1.17))*(1.08-.58*v);
          auto fan=(dir*r(.26,.84)+side*sign*r(.56,1.33)+up*(fir?r(-.71,.23):r(.06,.76)))*width;
          if(pine||j%2==0)limb(hub,hub+fan,.014,.004,3);
          const FVector sunward=(dir+sign*side*.57+up*(.53*u-.15)).GetSafeNormal();
          for(int q=0;q<(fir?6:8);q++){
             double a=(q+.24)/8.;
             FVector startPoint=hub+fan*a;
             FVector run=(fan.GetSafeNormal()*.68+dir*.49+up*(fir?r(-.52,.39):r(.016,.713))+side*((q%2?-1:1)*r(.17,.75))).GetSafeNormal();
             double length=(fir?r(.29,.63):r(.34,.75))*(.63+.46*FMath::Min(reach,1.));
             auto cross=(run^(up+dir*r(-.61,.61))).GetSafeNormal();
             FVector colour=hue*float(r(.7,1.31)*tone*(.75+.33*v+.21*a));
             feather(startPoint,run*length,cross*length*r(.145,.25),sunward,colour,.53+1.68*t);
             if(q%2==0||q==3)feather(startPoint+run*.11,run*length*.77+up*length*.26,(cross+up)*length*.134,sunward,colour*1.07,.62+1.68*t);
          }
       }
     }
   }
 }else{
    // Deciduous crowns have repeated splits, offset leaders and loose, sunlit edges.
    const FVector hue=birch?FVector(.083,.133,.029):species==13?FVector(.102,.136,.036):FVector(.052,.106,.028);
    const int leaders=birch?19:23;
    for(int l=0;l<leaders;l++){
      double u=(l+r(.04,.9))/leaders;
      const double phase=l*2.39996+r(-.37,.37);
      const FVector d=unit(phase),side=d^up;
      const double x=H*(birch?.12:.03);
      const FVector start=trunk((species==13?.11:.23)+.595*u);
      const double radius=R*FMath::Sqrt(FMath::Max(.1,1.-FMath::Square((u-.36)*1.33)))*r(.62,1.08);
      const FVector target=trunk(.91)+d*radius+up*(x*.31-H*(.45*(1.-u)*(1.-u)+r(-.015,.14)));
      const FVector elbow=FMath::Lerp(start,target,.43)+side*r(-.4,.38)+up*r(-.09,.46);
      limb(start,elbow,.098-u*.061,.047,6);limb(elbow,target,.05,.014,5);
      for(int j=0;j<8;j++){
        double v=r(.19,1.);
        FVector from=FMath::Lerp(elbow,target,v);
        FVector tip=from+unit(phase+r(-1.49,1.49))*r(.43,1.24)+up*r(.19,1.46);
        limb(from,tip,.024,.006,4);
        auto outward=(tip-trunk(.54)).GetSafeNormal();
        auto tint=hue*(r(.76,1.27)*(.77+.29*u));
        for(int m=0;m<7;m++){
           FVector dir=unit(2.4*m+r(-.48,.48));
           auto twigStart=FMath::Lerp(from,tip,r(.48,1.));
           auto twigTip=twigStart+dir*r(.27,.86)+up*r(-.31,.51);
           if(m%2==0)limb(twigStart,twigTip,.008,.002,3);
           for(int k=0;k<13;k++){
             FVector p=FMath::Lerp(twigStart,twigTip,r(.04,1.));
             FVector face=unit(k*2.4+phase+r(-.34,.34));
             FVector axis=(face+dir*.65+up*r(-1.24,.85)).GetSafeNormal()*r(.109,.241);
             auto half=(axis^(up+dir*r(-.43,.42))).GetSafeNormal()*(axis.Size()*r(.33,.54));
             auto n=(outward*.93+dir*.42+face*.33).GetSafeNormal();
             feather(p,axis,half,n,tint*r(.67,1.36),1.+.95*u);
           }
        }
      }
    }
 }
 tree.Save(FString::Printf(TEXT("Timber_%02d"),species),true);
}
void Understory(int kind){
 Body tree;FRandomStream rng(77817+kind*84);
 const FVector up=FVector::UpVector;
 auto rnd=[&](double a,double b){return double(rng.FRandRange(a,b));};
 auto radial=[](double a){return FVector(FMath::Cos(a),FMath::Sin(a),0);};
 auto twig=[&](FVector base,FVector axis,FVector spread,FVector tint,double flex){
   FVector norm=(up+.43*axis.GetSafeNormal()+.22*spread.GetSafeNormal()).GetSafeNormal();
   auto root=tree.Point(base,norm,tint*.49,flex*.37);
   auto tip=tree.Point(base+axis,norm,tint*1.32,flex);
   auto left=tree.Point(base+.46*axis-spread-up*spread.Size()*.34,norm,tint*.74,flex*.72);
   auto right=tree.Point(base+.43*axis+spread-up*spread.Size()*.21,norm,tint,flex*.77);
   tree.Tri(root,left,tip);tree.Tri(root,tip,right);
 };
 auto branch=[&](FVector base,FVector delta,double width,double end,int n){
    FVector a,b;delta.GetSafeNormal().FindBestAxisVectors(a,b);
    TArray<FVertexInstanceID> ring;
    for(int j=0;j<=n;j++){
      auto side=a*FMath::Cos(2*PI*j/n)+b*FMath::Sin(2*PI*j/n);
      FVector bark=FVector(.078,.049,.027)*rnd(.68,1.24);
      int s=ring.Add(tree.Point(base+side*width,side,bark));
      ring.Add(tree.Point(base+delta+side*end,side,bark));
      if(j){tree.Tri(ring[s-2],ring[s-1],ring[s+1]);tree.Tri(ring[s-2],ring[s+1],ring[s]);}
    }
 };
 if(kind==5||kind==6){
    for(int j=0;j<114;j++){
       FVector d=radial(rnd(0,6.283)),base=d*rnd(.0,.48)-up*.10;
       double q=rnd(.18,.81);
       FVector axis=d*rnd(.09,.42)+up*q;
       FVector straw=(kind==5?FVector(.171,.22,.053):FVector(.39,.302,.114))*rnd(.42,1.2);
       auto spread=(d^up)*rnd(.009,.023);
       auto a=tree.Point(base,up,straw*.32),b=tree.Point(base+spread*1.67,up,straw*.45);
       auto c=tree.Point(base+.58*axis+up*.07,up,straw,.7);
       auto e=tree.Point(base+.58*axis+up*.07+spread,up,straw,.7);
       auto f=tree.Point(base+axis,up,straw*1.53,2.83);
       tree.Tri(a,b,c);tree.Tri(b,e,c);tree.Tri(c,e,f);
    }
 }else{
    for(int j=0;j<41;j++){
       FVector d=radial(j*2.4),base=-up*.21;
       FVector axis=d*rnd(.43,1.1)+up*rnd(.62,1.57);
       branch(base,axis,.012,.001,3);
       for(int q=0;q<18;q++){
          FVector v=radial(q*2.4+j);
          twig(base+axis*rnd(.34,1.02),v*rnd(.16,.32)+up*rnd(-.02,.21),(up^v)*.079,FVector(.086,.133,.035)*rnd(.49,1.5),2.5);
       }
    }
 }
 tree.Save(FString::Printf(TEXT("Spray_%d"),kind),true);
}
}
#endif
UStrataCommandlet::UStrataCommandlet(){IsEditor=true;IsClient=false;IsServer=false;LogToConsole=true;}
int32 UStrataCommandlet::Main(const FString& Parameters){
#if WITH_EDITOR
 using namespace Cape;
 if(Parameters.Contains(TEXT("Timber18")))return BakeTimber18();
 if(Parameters.Contains(TEXT("JadeGrove"))){FJadeGrove().Make();FAssetCompilingManager::Get().FinishAllCompilation();return 0;}
 if(Parameters.Contains(TEXT("Carved=")))return BakeCarved(Parameters);
 if(Parameters.Contains(TEXT("Reedbeds")))return BakeWetlandPlants();
 if(Parameters.Contains(TEXT("FreshFish"))){
    BakeSwimmer(7);BakeSwimmer(8);
    UE_LOG(LogTemp,Display,TEXT("ISLE_FISH_READY"));
    return 0;
 }
 if(Parameters.Contains(TEXT("LongqiLand")))return LongqiBake(Parameters);
 if(Parameters.Contains(TEXT("EasternOnly"))){
    ReadBasin();ReadRanges();
    if(Basin.IsEmpty()||Alps.IsEmpty())return 1;
    int first=0,last=EastCount-1;
    FParse::Value(*Parameters,TEXT("FirstTree="),first);
    FParse::Value(*Parameters,TEXT("LastTree="),last);
    if(first<0||last>=EastCount||first>last)return 2;
    for(int k=first;k<=last;k++){
        FEasternTree(k).BakeOrient();
        FAssetCompilingManager::Get().FinishAllCompilation();
        CollectGarbage(RF_NoFlags);
    }
    UE_LOG(LogTemp,Display,TEXT("EASTERN_BUILT %d"),last-first+1);return 0;
 }
 if(Parameters.Contains(TEXT("EldersOnly"))){
    for(int k=0;k<4;k++){
        FElderPlant(k).Bake();
        FAssetCompilingManager::Get().FinishAllCompilation();
        CollectGarbage(RF_NoFlags);
    }
    UE_LOG(LogTemp,Display,TEXT("ELDERS_BUILT"));
    return 0;
 }
 if(Parameters.Contains(TEXT("BotanyOnly"))){
    for(int k=0;k<AlpineCount;k++){
        FAlpinePlant(k).Save();
        if(k%2==1)FAssetCompilingManager::Get().FinishAllCompilation();
    }
    UE_LOG(LogTemp,Display,TEXT("ALPINE_BUILT species=%d"),AlpineCount);
    return 0;
 }
 if(Parameters.Contains(TEXT("LedgesOnly"))){
    ReadBasin();if(Alps.IsEmpty()||Basin.IsEmpty())return 1;
    int total=0;
    int onlyX=0,onlyY=0;
    const bool subset=FParse::Value(*Parameters,TEXT("ScarpX="),onlyX)&&FParse::Value(*Parameters,TEXT("ScarpY="),onlyY);
    for(int i=2;i<=5;i++)for(int j=-2;j<=1;j++){
        if(subset&&(i!=onlyX||j!=onlyY))continue;
        total+=Bedrock(i,j);
        if(j==1){FAssetCompilingManager::Get().FinishAllCompilation();CollectGarbage(RF_NoFlags);}
    }
    UE_LOG(LogTemp,Display,TEXT("LEDGES_DONE triangles=%d"),total);
    return total>0?0:1;
 }
 if(Parameters.Contains(TEXT("IslandAudit"))){
    ReadBasin();ReadRanges();if(Alps.IsEmpty()||Basin.IsEmpty()||Watersheds.IsEmpty())return 1;
    // Metres, clockwise rotation from geographic north/west in the new summit
    // survey. Cover the entire low flight circle at uniform 20 m spacing.
    constexpr int step=20,side=5600;
    TArray<int16> relief;relief.SetNumUninitialized(side*side);
    int dry=0,central=0;
    for(int row=0;row<side;row++)for(int col=0;col<side;col++){
       float dx=(col-side/2)*step+step*.5f,y=(row-side/2)*step+step*.5f;
       float x=2370+dx;
       if(double(dx)*dx+double(y)*y>Limit*Limit){relief[row*side+col]=MIN_int16;continue;}
       bool home=Outside(x,y)<=0;
       float z=home?Height(x,y):Offshore(x,y);
       int deci=FMath::RoundToInt(z*10.f);
       if(z>0.f){++dry;if(home)++central;deci=FMath::Max(deci,1);}
       relief[row*side+col]=int16(FMath::Clamp(deci,-32767,32767));
    }
    FString file=FPaths::ProjectSavedDir()/TEXT("CapeIslandHeights.i16");
    TArrayView<const uint8> bytes(reinterpret_cast<const uint8*>(relief.GetData()),relief.Num()*2);
    if(!FFileHelper::SaveArrayToFile(bytes,*file))return 1;
    double land=.0004*dry;
    UE_LOG(LogTemp,Display,TEXT("ISLAND_AUDIT points=%d home=%d dry_km2=%.4f land_percent=%.5f"),dry,central,land,land*1.e8/(UE_DOUBLE_PI*Limit*Limit));
    return 0;
 }
 if(Parameters.Contains(TEXT("EigerOnly"))){
    ReadBasin();if(Alps.IsEmpty()||Basin.IsEmpty())return 1;
    int total=0,count=0;double squared=0.,worst=0.;float peak=0.f;
    for(int y=-1460;y<=1020;y+=2)for(int x=2000;x<=3920;x+=2){
        float z=Height(x,y),ref=Alps[(y+2400)/2*AlpWidth+(x-800)/2].Dm*.1f;
        double gap=FMath::Abs(z-ref);squared+=gap*gap;
        peak=FMath::Max(peak,z);worst=FMath::Max(worst,gap);++total;if(gap<.006)++count;
    }
    UE_LOG(LogTemp,Display,TEXT("EIGER_CHECK total=%d matched=%d rmse=%.5f max=%.3f peak=%.2f summit=%.2f"),total,count,FMath::Sqrt(squared/total),worst,peak,Height(3440,-200));
    int tiles=0;
    for(int i=1;i<=6;++i)for(int j=-3;j<=2;++j){
        if(!FPackageName::DoesPackageExist(TEXT("/Game/World/")+Sector(i,j)))continue;
        const bool core=i>=2&&i<=4&&j>=-2&&j<=1;
        const int n=core?400:(i>=2&&i<=5?200:160);
        SectorMesh(i,j,n,true);++tiles;
        if(tiles%4==0){FAssetCompilingManager::Get().FinishAllCompilation();CollectGarbage(RF_NoFlags);}
    }
    UE_LOG(LogTemp,Display,TEXT("EIGER_BAKED tiles=%d"),tiles);return 0;
 }
 if(Parameters.Contains(TEXT("PelagicOnly"))){
    for(int i=0;i<9;++i)BakeSwimmer(i);
    FAssetCompilingManager::Get().FinishAllCompilation();
    return 0;
 }
 if(Parameters.Contains(TEXT("Archipelago"))){
   BakeWatersheds();
   for(auto& p:Benches)UE_LOG(LogTemp,Display,TEXT("BENCH %.0f %.0f height=%.2f"),p.X,p.Y,OuterHeight(p.X,p.Y));
   Soundings(true); OceanTerrain(); return 0;
 }
 if(Parameters.Contains(TEXT("Soundings"))){ReadBasin();Soundings();return 0;}
 if(Parameters.Contains(TEXT("Littoral"))){
    for(int i=0;i<8;i++)GroundFlora(i);
    FAssetCompilingManager::Get().FinishAllCompilation();
    UE_LOG(LogTemp,Display,TEXT("CAPE_TIDELINE_READY"));return 0;
 }
 if(!Parameters.Contains(TEXT("OnlyDetails"))){
 Drainage();ReadAlps();
 for(int i=-1;i<8;i++)for(int j=-5;j<5;j++){
   float hi=-999;
   for(int x=0;x<=800;x+=80)for(int y=0;y<=800;y+=80)hi=FMath::Max(hi,Height(i*800+x,j*800+y));
   if(hi<-15)continue;
   int n=(i<=0&&j>=-1&&j<=0)?448:i<5&&j>=-2&&j<=1?240:144;
   if(AlpineTile(i,j))n=i>=2&&i<=4&&j>=-2&&j<=1?400:i>=2&&i<=5?200:160;
   SectorMesh(i,j,n);
   if((j+5)%4==0){FAssetCompilingManager::Get().FinishAllCompilation();CollectGarbage(RF_NoFlags);}
 }
 }
 if(Parameters.Contains(TEXT("OnlyLand")))return 0;
 for(int j=5;j<8;j++)Understory(j);
 for(int j=0;j<CanopyCount;j++)Canopy(j);
 FAssetCompilingManager::Get().FinishAllCompilation();
 UE_LOG(LogTemp,Display,TEXT("CAPE_BAKE_READY"));
#endif
 return 0;
}
