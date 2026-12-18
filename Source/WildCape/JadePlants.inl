// All canopies and understory share a single masked material. The four
// channels of a species contain coverage, lighting, branches and petals.
void Sprite(FBrush& m,FVector a,FVector b,FVector c,FVector d,FLinearColor tint,int species,bool flip,double root=.56){
 int i=m.V(a,tint*float(root));m.V(b,tint*float(root*1.11));m.V(c,tint*1.12f);m.V(d,tint*1.04f);
 const double u=(species%4)*.25,v=(species/4)*.25;
 const double l=flip?.248:.002,r=.25-l;
 m.UV[i]={u+l,v+.248};m.UV[i+1]={u+r,v+.248};
 m.UV[i+2]={u+r,v+.002};m.UV[i+3]={u+l,v+.002};
 m.Quad(i,i+1,i+2,i+3);
}
// Give close riverbank foliage a bowed crown and directional leaf lighting.
// All branches use the existing atlas and draw call. Distant crowns stay cheap.
void BowedSpray(FBrush& m,const FVector& base,const FVector& tip,const FVector& a,
                const FVector& b,double taper,FLinearColor tint,int kind,int layer){
 const double u0=.25*(kind%4),v0=.25*(kind/4);
 const bool flip=layer==1;
 const FVector sun=SunVector();
 const double bend=(layer==1?-.36:.39);
 const double sine=(sun|a)/a.Size();
 const double leafSide=(sun|b)/b.Size();
 for(int i=0;i<=3;i++){
    const double s=i/3.,q=2.*s-1.;
    const double curve=(1.-q*q)*bend;
    const double side=FMath::Clamp(.51+.49*(q*sine+curve*leafSide),0.,1.);
    const double lean=.064*q*(layer==1?-1.:1.);
    const FVector low=base+a*q+b*(.63*curve);
    const FVector high=tip+a*(q*taper)+b*curve+(tip-base)*lean;
    const float light=float(.736+.413*side+.124*(1.-q*q));
    int k=m.V(low,tint*(light*.478f));
    m.V(high,tint*(light*1.105f));
    const double u=u0+.002+.246*(flip?1.-s:s);
    m.UV[k]={u,v0+.248};m.UV[k+1]={u,v0+.002};
    if(i)m.Quad(k-2,k,k+1,k-1);
 }
}
void Canopy(FBrush& m,FVector p,double h,int kind,double sun,double spin,FRandomStream& rng,bool far,bool shore=false){
 const bool needle=kind==2||kind==5;
 const bool reed=kind==4;
 double w=h*(needle?.258:reed?.226:kind==1?.535:.432)*(.916+.233*rng.FRand());
 const FVector mast(h*.048*ArcRand(rng),h*.047*ArcRand(rng),h);
 auto foliage=needle?Blend(Paint(0x113526),Paint(0x4c642d),rng.FRand()):
    kind==3?Blend(Paint(0x815021),Paint(0xc6a04f),rng.FRand()):
    reed?Blend(Paint(0x315826),Paint(0x81963e),rng.FRand()):
    kind==6?Blend(Paint(0x446034),Paint(0x647238),rng.FRand()):
    Blend(Paint(0x153a28),Paint(0x85923a),rng.FRand());
 foliage=foliage*float(.33+.765*sun);
 const double foot=needle?.06:reed?.03:.218;
 if(!far&&!reed){
    const auto timber=Blend(Paint(0x2f251f),Paint(0x574132),rng.FRand());
    m.Frustum(p,p+mast*.63,h*(needle?.014:.022),h*.005,timber,3,spin);
 }
 FVector base=p+mast*(far?0.:foot);
 const int pieces=far?2:3;
 for(int i=0;i<pieces;i++){
    const double angle=spin+i*UE_DOUBLE_PI/pieces;
    FVector a=FVector(FMath::Cos(angle),FMath::Sin(angle),0.)*w;
    FVector b=FVector(-a.Y,a.X,.0);
    const auto tip=p+mast*(1.+ArcRand(rng)*.037)+b*ArcRand(rng)*.201;
    const double k=.95+.174*ArcRand(rng);
    if(shore&&!far){
       const auto hue=foliage*FLinearColor(.859f,.916f,1.075f,1.f);
       BowedSpray(m,base,tip,a,b,k,hue*(.862f+.104f*i),kind,i);
       if(reed&&i==0){
          const FVector v=p+mast*.14+b*.41;
          const FVector high=v+mast*.54-a*.236;
          Sprite(m,v-a*.72,v+a*.72,high+a*.56,high-a*.56,hue*.72f,kind,true,.39);
       }
    }else Sprite(m,base-a,base+a,tip+a*k,tip-a*k,foliage*(.833f+.115f*i),kind,(i==1));
 }
}
void Cups(FBrush& m,const FVector& point,double spin,FRandomStream& g,double scale){
 const auto gold=Paint(0xfbba46),warm=Blend(Paint(0xffccb5),Paint(0xfff5d7),g.FRand());
 const auto green=Blend(Paint(0x4e6b17),Paint(0x817e33),g.FRand());
 const double lean=.21*scale;
 const FVector a=FVector(FMath::Cos(spin),FMath::Sin(spin),0.),b=a^FVector::UpVector;
 const FVector tip=point+FVector::UpVector*(1.17*scale)+a*lean;
 int stem=m.V(point-.043*b,green*.35f);
 m.V(point+.043*b,green*.45f);m.V(tip,green);m.Tri(stem,stem+1,stem+2);
 const double size=scale*(.241+.112*g.FRand());
 int centre=m.V(tip,gold);
 for(int k=0;k<8;k++){
    const double u=k*(2.*UE_DOUBLE_PI/8.);
    FVector f=a*FMath::Cos(u)+b*FMath::Sin(u),r=f^FVector::UpVector;
    FVector rise=FVector::UpVector*(.46+.28*FMath::Cos(u+spin));
    const double light=.78+.2*(f|SunVector());
    int first=m.V(tip+(f*.56-r*.26+rise*.67)*size,warm*float(light*.76));
    m.V(tip+(f*.99-r*.24+rise)*size,warm*float(light*1.16));
    m.V(tip+(f*1.052+r*.16+rise)*size,warm*float(light*1.16));
    m.V(tip+(f*.5+r*.236+rise*.61)*size,warm*float(light*.89));
    m.Quad(first,first+1,first+2,first+3);
    m.Tri(centre,first,first+3);
 }
}
// Return the world-space receiver under a trunk. The draw mesh uses the A-C
// diagonal (see FBrush::Quad). Bilinear interpolation can float above that
// diagonal on a convex ridge. Ground points include the actual survey offset.
struct FRootSupport {
 double Z=0.,Grade=0.;
};
FRootSupport RootSupport(const FBrush& ground,int n,double u,double v){
 const double ax=FMath::Clamp(u,0.,double(n)),ay=FMath::Clamp(v,0.,double(n));
 const int x=FMath::Min(n-1,int(ax)),y=FMath::Min(n-1,int(ay)),i=x+(n+1)*y;
 const double s=ax-x,t=ay-y;
 const FVector& a=ground.P[i];
 const FVector& b=ground.P[i+1];
 const FVector& c=ground.P[i+n+2];
 const FVector& d=ground.P[i+n+1];
 const double dx=s>=t?b.Z-a.Z:c.Z-d.Z,dy=s>=t?c.Z-b.Z:d.Z-a.Z;
 return {(.01*(a.Z+dx*s+dy*t)),FMath::Sqrt(dx*dx+dy*dy)/(b.X-a.X)};
}
void PlantCell(FJadeChunk& chunk,FIntPoint key,bool compact,bool far,TArray<FVector4f>* canopyBake=nullptr,int subdivisions=0,bool middle=false,bool detailed=false,bool listOnly=false,bool skyline24=false){
 using namespace JadeField;
 const int32 seed=int32(0x63a1af29U+uint32(key.X)*0x84825aefU+uint32(key.Y)*0xbd0d69d3U);
 FRandomStream gen(seed);
 auto& grass=chunk.Flora;grass.Map=true;
 const int length=skyline24?CellSize*9:far?CellSize*3:CellSize;
 const double baseX=key.X*length,baseY=key.Y*length;
 const bool meadow=Island()&&baseX>-6800-length&&baseX<4950&&baseY>1500-length&&baseY<13400;
 const int grid=skyline24?36:far?(compact?16:22):meadow?(compact?31:43):(compact&&Island()?18:24);
 const double step=double(length)/grid;
 const bool settle=subdivisions>0&&!Island();
 // One sculpted tree per 48 m square, maximum 36 per detailed 288 m page.
 // Read the same placement stream in every LOD. No per-frame tree sorting.
 uint64 filled25=0;
 const double cells=double(subdivisions)/length;
 for(int i=0;i<grid;i++)for(int j=0;j<grid;j++){
    const double x=baseX+(i+gen.FRand())*step,y=baseY+(j+gen.FRand())*step;
    const auto sample=Site(x,y);const double z=sample.Floor;
    const double above=z-sample.Pool;
    const double patch=.5+Wave(x*.87,y*.96)*.5;
    FVector p(x,y,z);
    const double spin=gen.FRand()*UE_DOUBLE_PI*2.,choice=gen.FRand();
    if(z>2510.||sample.Snow>105||above<.19)continue;
    const double dx=Bed(x+4.,y)-z,dy=Bed(x,y+4.)-z;
    const double slope=FMath::Sqrt(dx*dx+dy*dy)*.25;
    if(slope>1.93)continue;
    const double forest=LeafCover(sample,x,y,slope);
    const FRootSupport support=settle?RootSupport(chunk.Soil,subdivisions,(x-baseX)*cells,(y-baseY)*cells):FRootSupport{z,slope};
    if(far){
       if(forest<.081||choice>forest*1.54)continue;
       // Distant clusters follow the reduced survey. Rejected clusters have
       // an independent shape seed to keep adjacent groups stable.
       const int species=z>1280.||slope>.56?2:patch>.68?1:0;
       const double height=(23.+gen.FRand()*22.)*(1.-.145*slope)*(skyline24?1.29:1.);
       const double sink=skyline24?11.+FMath::Min(25.,slope*18.):4.+FMath::Min(12.,slope*16.);
       const double footing=settle?support.Z-height*.118:z-sink;
       FRandomStream sub;
       if(settle){
          sub.Initialize(gen.GetUnsignedInt());
          if(support.Grade>1.41||support.Z<Stream(x)+1.85)continue;
       }
       Canopy(grass,FVector(x,y,footing),height,species,.57+patch*.24,spin,settle?sub:gen,true);
       chunk.Crowns++;continue;
    }
    if(sample.Blossom>17&&slope<.57&&above>1.3){
       if(!compact&&choice<.027*Ease(19.,194.,sample.Blossom))
          Cups(grass,p,spin,gen,1.28+.85*gen.FRand());
       continue;
    }
    if(above<2.68)continue;
    if(choice>forest*(meadow?.56:1.35)||forest<.036)continue;
    const double sun=Island()?.55+.39*patch:.91+.09*patch;
    int type=(z>1220.||slope>.66||patch<.21)?(choice<.28?5:2):(patch>.53?0:1);
    if(!Island()&&z<169.&&x<1060.){
       if(above<34.&&patch>.46&&choice>.13)type=4;
       else if(above<76.&&patch>.651&&choice<.19&&Wave(x*.36,y*.4)>.21)type=3;
       else if(above<24.&&patch<.38)type=6;
    }else if(Island()&&type<2){
       if(sample.Shade>211&&patch>.57)type=3;
       else if(sample.Brook&&z<770.)type=4;
       else if(meadow&&patch>.7)type=6;
    }
    double size=(14.7+22.6*gen.FRand())*(.81+.39*patch);
    if(type==4||type==6)size*=.72;
    if(type==3)size*=.86;
    if(type==2)size*=1.08;
    const FVector root=FVector(x,y,support.Z)-FVector::UpVector*(.91+slope*1.36+(type==4?.142*size:0.));
    FRandomStream crownGen(gen.GetUnsignedInt());
    if(settle&&(support.Grade>1.77||support.Z<Stream(x)+.42))continue;
    // Apply the same thinning after the deterministic placement stream has
    // advanced. The shadow, proxy and branch mesh therefore share one root.
    const uint32 seed23=uint32(crownGen.GetInitialSeed());
    const double slot23=double((seed23>>9)&65535u)*(1./65536.);
    if(Island()){
       const double inside25=Ease(.16,.61,forest);
       const double trim25=.279+.245*Ease(.38,.94,forest)+.092*(1.-inside25);
       if(slot23<trim25*(size>=37.5?.576:1.))continue;
    }
    if(canopyBake)canopyBake->Emplace(float(x),float(y),float(root.Z),float(size+type*100.));
    if(listOnly)continue;
    const bool bank=settle&&FMath::Abs(y-Centre(x))-Width(x)<95.&&support.Z<171.;
    // Keep the largest crowns with raised branches. Secondary trees use
    // bowed sprays around a tapered stem on the same opaque depth test.
    const int ix25=FMath::Clamp(int((x-baseX)/48.),0,5);
    const int iy25=FMath::Clamp(int((y-baseY)/48.),0,5);
    const uint64 patch25=uint64(1)<<(ix25+6*iy25);
    const bool candidate25=(size>=27.6||((seed23&255u)<82&&size>18.)||forest<.285);
    if(detailed&&!Timber21::Forms.IsEmpty()&&candidate25&&!(filled25&patch25)){
       filled25|=patch25;
       ++chunk.FullTrees25;
       const auto foot=subdivisions?RootSupport(chunk.Soil,subdivisions,(x-baseX)*cells,(y-baseY)*cells):support;
       Timber21::Instance(grass,FVector(x,y,foot.Z-.14-.39*slope),size,type,sun,spin,crownGen);
    }else if(detailed&&Island()&&(size>28.6||((seed23&7u)<3u))){
       Canopy(grass,root,size,type,sun*.932,spin,crownGen,false,true);
    }else Canopy(grass,root,size,type,sun,spin,crownGen,compact||middle||Island(),bank);
    chunk.Crowns++;
 }
}
