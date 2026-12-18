// Separate the graded river, lake shelves and tide from terrain chunks.
// A mesh eviction must never change the colour or extent of the water.
void FJadeScenery::Rivers(){
 using namespace Jade;
 using namespace JadeField;
 for(auto m:WaterLevel)if(m.IsValid())m->DestroyComponent();
 WaterLevel.Reset();FirstTributary=MAX_int32;
 auto vertex=[](FBrush& b,double u,double v,double level,double wet,double swell,double wetEdge){
    return b.V({u,v,level},FLinearColor(float(swell),float(Ease(.0,42.,wet)),float(wetEdge),1.f));
 };
 if(!Atlas){
    // Both sides of the mouth share the x=1020 section, and the same
    // optical model. Far rows expand smoothly with distance along the coast.
    constexpr int w=127;
    FBrush channel;
    int rows=0;
    auto row=[&](double x,double half,double midpoint){
       double sea=Ease(925.,1420.,x);
       for(int j=0;j<w;j++){
          const double d=j*2./(w-1.)-1.;
          const double focus=.923*Ease(959.,1210.,x)*(1.-Ease(1910.,3370.,x));
          const double v=midpoint+d*(1.-focus+focus*d*d)*half;
          const double level=JadeField::Stream(x);
          const double wet=level-Landform(x,v);
          const int k=vertex(channel,x,v,level,wet,sea,Ease(3.7,.0,FMath::Abs(wet)));
          if(j&&rows)channel.Quad(k-w-1,k-w,k,k-1);
       }
       ++rows;
    };
    for(int j=0;j<=276;j++){
       const double u=-1188.+j*8.;
       row(u,Width(u)+22.,Centre(u));
    }
    for(int j=1;j<=160;j++){
       const double u=1020.+j*4.;
       const double t=Ease(1020.,1660.,u);
       row(u,Width(u)+22.+t*1880.,Centre(u)*(1.-t));
    }
    // Do not draw a second flat sheet beneath the valley at sea level.
    for(int j=1;j<=62;j++){
       const double v=FMath::Pow(j/62.,2.91);
       row(1660.+v*68400.,2880.+v*65340.,0.);
    }
    // Fill both sides of the demonstration estuary. The old expanding
    // strip exposed an angled edge when looking sideways from cloud level.
    auto wing=[&](double x,double half,double mid,double prev,double prevHalf,double prevMid){
       for(int side:{-1,1}){
          int i=vertex(channel,prev,prevMid+side*prevHalf,.0,90.,1.,.0);
          vertex(channel,x,mid+side*half,.0,90.,1.,.0);
          vertex(channel,x,side*74500.,.0,90.,1.,.0);
          vertex(channel,prev,side*74500.,.0,90.,1.,.0);
          channel.Quad(i,i+1,i+2,i+3);
       }
    };
    double px=1020.,ph=Width(1020.)+22.,py=Centre(1020.);
    for(int j=1;j<=222;j++){
       const double v=j<=160?0.:FMath::Pow((j-160)/62.,2.91);
       const double u=j<=160?1020.+j*4.:1660.+v*68400.;
       const double t=Ease(1020.,1660.,u);
       const double half=j<=160?Width(u)+22.+t*1880.:2880.+v*65340.;
       const double m=Centre(u)*(1.-t);
       wing(u,half,m,px,ph,py);px=u;ph=half;py=m;
    }
    wing(1020.,2510.,0.,-74300.,2510.,0.);
    channel.Face({-74300.,-2510.,0.},{-3650.,-2510.,0.},{-3650.,2510.,0.},{-74300.,2510.,0.},FLinearColor(1.f,1.f,0.f));
    SeaMirror=channel.Build(Owner.Get(),Anchor,Swell);
    // Only the nearby refracting window can be seen from below. Use the
    // same phase, grade and optical material as the full river surface.
    if(!Window){
       FBrush lens;
       constexpr int sides=64;
       for(int j=0;j<=42;j++){
          const double r=338.*FMath::Pow(j/42.,1.86);
          for(int i=0;i<sides;i++){
             const double a=i*2.*UE_DOUBLE_PI/sides;
             int k=vertex(lens,r*FMath::Cos(a),r*FMath::Sin(a),0.,29.,0.,0.);
             int h=i==sides-1?k-sides+1:k+1;
             if(j)lens.Quad(k-sides,h-sides,h,k);
          }
       }
       Window=lens.Build(Owner.Get(),Anchor,OuterWater);
       Window->SetVisibility(false);
    }
    return;
 }
 FBrush ocean;
 constexpr int sides=129;
 for(int j=0;j<=96;j++){
    const double r=j<40?j*2.5:100.*FMath::Pow(1.145,j-40);
    for(int i=0;i<sides;i++){
       const double a=UE_DOUBLE_PI*2.*i/sides;
       const int k=vertex(ocean,r*FMath::Cos(a),r*FMath::Sin(a),0.,100.,1.,0.);
       const int h=(i==sides-1)?k-sides+1:k+1;
       if(j)ocean.Quad(k-sides,h-sides,h,k);
    }
 }
 SeaMirror=ocean.Build(Owner.Get(),Anchor,OuterWater);
 // Close the entire lake to the banks. The assembly is spatially split
 // so neither distant reservoir is submitted when it is behind the eyes.
 auto lake=[&](double left,double top,double right,double bottom,double level,double cell){
    constexpr int n=46,w=n+1;
    for(double y=top;y<bottom;y+=n*cell)for(double x=left;x<right;x+=n*cell){
       FBrush basin;bool water[w*w]{};
       for(int j=0;j<=n;j++)for(int i=0;i<=n;i++){
          const double u=x+i*cell,v=y+j*cell;
          const auto point=Site(u,v);
          const double wet=level-point.Floor;
          const int k=vertex(basin,u,v,level,wet,0.,Ease(2.7,.0,FMath::Abs(wet)));
          water[k]=FMath::Abs(point.Pool-level)<.14&&wet>-1.3;
          if(i&&j&&(water[k]||water[k-1]||water[k-w]||water[k-1-w]))basin.Quad(k-1-w,k-w,k,k-1);
       }
       if(basin.I.Num())WaterLevel.Add(basin.Build(Owner.Get(),Anchor,Inland21));
    }
 };
 lake(-3025.,-2475.,9275.,4250.,540.,25.);
 lake(-7175.,-9640.,-5020.,-7540.,3336.,9.);
 // A continuous graded river beyond the last detailed cell. Stream banks
 // still use the fine receiver in the inner ring. All pages meet in metres.
 TArray<uint8> rivers;
 const auto path=FPaths::ProjectContentDir()/TEXT("XRAtlas/Rivers.lqw");
 if(!FFileHelper::LoadFileToArray(rivers,*path)||rivers.Num()<8){
    UE_LOG(LogTemp,Error,TEXT("XR_WATERS missing stream chart"));return;
 }
 const uint8* ptr=rivers.GetData();
 const uint8* end=ptr+rivers.Num();
 auto next=[&](){uint32 v;FMemory::Memcpy(&v,ptr,4);ptr+=4;return v;};
 if(next()!=0x3357514cu)return;
 FirstTributary=WaterLevel.Num();
 const uint32 blocks=next();
 if(blocks>192)return;
 int triangles=0;
 for(uint32 id=0;id<blocks;id++){
    if(end-ptr<8)return;
    const uint32 vertices=next(),indices=next();
    if(vertices>65535||indices>800000||indices%3||end-ptr<16*vertices+2*indices)return;
    FBrush stream;
    stream.C.Reserve(vertices);stream.P.Reserve(vertices);stream.I.Reserve(indices);
    for(uint32 i=0;i<vertices;i++,ptr+=16){
       float v[4];FMemory::Memcpy(v,ptr,16);
       vertex(stream,v[0],v[1],v[2]-.23,v[3],.25,Ease(3.6,.0,FMath::Abs(double(v[3]))));
    }
    for(uint32 j=0;j<indices;j++,ptr+=2){
       uint16 idx;FMemory::Memcpy(&idx,ptr,2);
       if(idx>=vertices)return;
       stream.I.Add(idx);
    }
    auto* segment=stream.Build(Owner.Get(),Anchor,Inland21);
    segment->SetTranslucentSortPriority(-1);
    WaterLevel.Add(segment);triangles+=indices/3;
 }
 UE_LOG(LogTemp,Display,TEXT("XR_WATERS tributaries=%u triangles=%d valid=%d"),blocks,triangles,int(ptr==end));
}
void FJadeScenery::Horizon(){
 // Compact-range changes replace the grid. Retire its canopy as well.
 if(RidgeWood23){RidgeWood23->DestroyComponent();RidgeWood23=nullptr;}
 using namespace Jade;
 FBrush far;far.Map=true;
 FBrush slopes23;slopes23.Map=true;
 TArray<FIntPoint> ridgeAnchors27;
 FRandomStream grove23(7862351);
 const int nx=Atlas?(Compact?216:248):(Compact?151:212);
 const int ny=Atlas?(Compact?162:186):(Compact?93:132);
 const double sx=Atlas?64000./nx:8100./nx,sy=Atlas?48000./ny:4930./ny;
 for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++){
    const double x=(i-.5*nx)*sx,y=(j-.5*ny)*sy;
    AddPoint(far,x,y,sx*(Atlas?.84:.59),sx*(Atlas?.83:1.1));
    const int k=far.P.Num()-1;
    if(Atlas){
       // This grid is also the raised relief seen through the cloud holes.
       // Leave the depression in place when high-detail pages are nearby.
       far.C[k].A=uint8(FMath::Clamp(FMath::RoundToInt(double(JadeField::Bed(x,y))-far.P[k].Z*.01),0,255));
       far.UV[k].Y+=6.;
       // A permanent treeline is resident even before a single page has
       // streamed. Use the same recessed heights as the silhouette grid.
       if(far.P[k].Z>260.&&far.P[k].Z<241000.){
          const auto tree=JadeField::Site(x,y);
          const double steep=FVector2D(JadeField::Bed(x+38.,y)-tree.Floor,JadeField::Bed(x,y+38.)-tree.Floor).Size()/38.;
          const double amount=LeafCover(tree,x,y,steep);
          if(amount>.156&&grove23.FRand()<amount*1.31){
             const double a=grove23.FRand()*UE_DOUBLE_PI;
             const double w=47.+42.*grove23.FRand();
             const double h=34.+18.*grove23.FRand();
             const int id=4*grove23.RandRange(0,3)+(steep>.49||tree.Floor>1220.?2:0);
             const FVector up(0.,0.,h),at=far.P[k]*.01-FVector(0.,0.,4.6);
             const auto tint=Blend(Paint(0x254127),Paint(0x52652b),grove23.FRand());
             const FVector axis=Garden::Dir(a)*w;
             const int root=slopes23.P.Num();
             ridgeAnchors27.Emplace(k,root);
             Sprite(slopes23,at-axis,at+axis,at+axis*.84+up,at-axis*.78+up,tint,id+(k&1),(k&1)!=0);
             for(int s=0;s<4;s++)slopes23.UV[root+s].X+=6.;
          }
       }
    }
    // Deep open ocean never transmits the horizon grid. Keep a generous
    // shelf below the shoreline, including the 3 x 3 local water meshes.
    if(i&&j&&(!Atlas||FMath::Max(FMath::Max(far.P[k].Z,far.P[k-1].Z),FMath::Max(far.P[k-nx-2].Z,far.P[k-nx-1].Z))>-18400.))
    {
       const int a=k-nx-2,b=k-nx-1,c=k,d=k-1;
       if(!Atlas||!JadeField::FSites22::InGallery(far.P[a],far.P[b],far.P[c]))far.Tri(a,b,c);
       if(!Atlas||!JadeField::FSites22::InGallery(far.P[a],far.P[c],far.P[d]))far.Tri(a,c,d);
    }
 }
 if(!Atlas){
    // Keep the same geographic features when looking back from the cloud tops.
    // Each spine has its own oriented grid so even a narrow summit survives.
    for(const auto& arc:JadeField::Islets){
       const int cols=arc.X<6200.?78:56,rows=arc.X<6200.?48:34;
       for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
          const double u=(2.*i/cols-1.)*1.36*arc.A;
          const double v=(2.*j/rows-1.)*1.47*arc.B;
          const double x=arc.X+arc.Co*u-arc.Si*v,y=arc.Y+arc.Si*u+arc.Co*v;
          AddPoint(far,x,y,FMath::Min(arc.A/cols,arc.B/rows)*1.61,2.4);
          const int k=far.P.Num()-1;
          if(i&&j&&FMath::Max(FMath::Max(far.P[k].Z,far.P[k-1].Z),
              FMath::Max(far.P[k-cols-2].Z,far.P[k-cols-1].Z))> -3200.)far.Quad(k-cols-2,k-cols-1,k,k-1);
       }
    }
 }
 if(Atlas){
    Channel27::Conform(far,nx,ny,true);
    for(const auto& tree:ridgeAnchors27){
       const double z=far.P[tree.X].Z-460.;
       const double shift=z-slopes23.P[tree.Y].Z;
       for(int i=0;i<4;++i)slopes23.P[tree.Y+i].Z+=shift;
    }
 }
 Layer=far.Build(Owner.Get(),Anchor,Terrain);
 if(slopes23.I.Num()){
    RidgeWood23=slopes23.Build(Owner.Get(),Anchor,Grove);
    UE_LOG(LogTemp,Display,TEXT("XR_CANOPY23 ridgeGroups=%d tris=%d"),slopes23.P.Num()/4,slopes23.I.Num()/3);
 }
 Rivers();
 for(UMaterialInstanceDynamic* m:{Terrain,Swell,Inland21,Grove,OuterWater,Sky,Relief,Grotto}){
    m->SetVectorParameterValue(TEXT("Region"),FLinearColor(Atlas?1.f:0.f,PassageRoute?1.f:0.f,0.f,1.f));
 }
 UE_LOG(LogTemp,Display,TEXT("XR_BIOMES world=%d horizon=%dx%d lakes=%d"),Atlas,nx,ny,WaterLevel.Num());
}
void FJadeScenery::UpdateLandscape(const FVector& eye,bool under){
 if(RidgeWood23){
    const bool ridge=!SkipFoliage&&!under&&!Remote&&eye.Z<4970.;
    if(RidgeWood23->IsVisible()!=ridge)RidgeWood23->SetVisibility(ridge);
 }
 const bool water=!SkipSurface&&BlendToSpace<.99999;
 const bool useWindow=water&&!Atlas&&Submerged&&Window;
 if(Window&&Window->IsVisible()!=useWindow)Window->SetVisibility(useWindow);
 if(useWindow)Window->SetWorldLocation(FVector(eye.X,eye.Y,JadeField::Stream(eye.X))*100.);
 const bool inland=Atlas&&FMath::Abs(eye.X)<3600.&&FMath::Abs(eye.Y)<2650.&&eye.Z<832.;
 const bool ocean=water&&!useWindow&&!inland;
 if(SeaMirror->IsMeshSectionVisible(0)!=ocean)SeaMirror->SetMeshSectionVisible(0,ocean);
 if(ocean&&Atlas){
    // A continuous radial mesh, centred on the swimmer. Snapping the finer
    // rings to 1 m avoids sub-pixel crawl; all wave phases use world metres.
    SeaMirror->SetWorldLocation(FVector(FMath::RoundToDouble(eye.X),FMath::RoundToDouble(eye.Y),0.)*100.);
 }
 for(int idx=0;idx<WaterLevel.Num();idx++){
    auto m=WaterLevel[idx];if(!m.IsValid())continue;
    const double range=(m->Bounds.Origin*.01-eye).Size();
    const bool tributary=idx>=FirstTributary;
    // At low altitude the enclosing mountains hide far tributaries.
    // The baked map carries their colour until each ribbon has a footprint.
    const double networkRange=FMath::Lerp(8270.,18100.,JadeField::Ease(820.,2120.,eye.Z));
    const bool active=water&&(!Atlas||eye.Z<5420.)&&range<(tributary?networkRange:36200.)&&(tributary||!inland||m->Bounds.Origin.Z<140000.);
    if(active!=m->IsVisible())m->SetVisibility(active);
    const bool appear=active&&(!under||(!tributary&&range<1510.));
    if(appear!=m->IsMeshSectionVisible(0))m->SetMeshSectionVisible(0,appear);
 }
}
