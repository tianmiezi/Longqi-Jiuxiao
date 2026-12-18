// Small vegetation is part of the 96 m habitat patch. Use a separate
// random stream so changing flower density never moves fish or coral.
namespace Understory {
using namespace JadeField;
using namespace Garden;

inline double Band(double x,double y){
 return .48+.36*Wave(x*1.37-y*.4,y*1.82)+.234*Wave(-y*4.37,x*2.94)+.13*Wave(x*8.,-y*6.);
}
// Same rooted thickets in both tree tiers. Let the centre of the south
// grassland stay open for low flight. The larger groups follow contours.
void Edge(FJadeChunk& tile,FIntPoint k,bool detail){
 if(!Island())return;
 const double x0=k.X*288.,y0=k.Y*288.;
 const bool south=x0<4620.&&x0>-6920.&&y0>1440.&&y0<13600.;
 const bool fen=x0>8680.&&x0<11970.&&y0>8400.&&y0<12170.;
 if(!south&&!fen)return;
 TArray<FVector4f> grove;
 auto& b=tile.Flora;b.Map=true;
 FRandomStream gen(int32(0x5a6e12U+uint32(k.X)*970919U+uint32(k.Y)*570331U));
 auto r=[&](){return double(gen.FRand());};
 for(int i=0;i<(south?34:23);i++){
    const double mx=x0+24.+240.*r(),my=y0+24.+240.*r();
    const double patch=Band(mx*.43,my*.43);
    if(patch<.47||r()>.14+patch*.72)continue;
    const double spin=r()*6.2831853;
    const auto axis=Dir(spin),side=Dir(spin+1.5707963);
    const int count=int(5+12*r());
    for(int j=0;j<count;j++){
       const FVector xy=FVector(mx,my,0.)+axis*(ArcRand(gen)*21.)+side*(ArcRand(gen)*10.);
       const double x=xy.X,y=xy.Y;
       const auto sample=Site(x,y);
       const double z=sample.Floor,h=z-sample.Pool;
       if(h<.67||z>1960.||sample.Snow>32||sample.Tree>152||(fen&&z>92.))continue;
       const double grade=FMath::Sqrt(FMath::Square(Bed(x+4.,y)-z)+FMath::Square(Bed(x,y+4.)-z))*.25;
       if(grade>.67)continue;
       const bool solitary=j<4&&patch>.57&&(fen||sample.Blossom<210);
       const int kind=fen?(solitary?1:4):(solitary?(patch>.76?3:1):6);
       const double size=solitary?13.+r()*16.:1.7+4.3*r();
       const double yaw=r()*6.2831853;
       FRandomStream form(gen.GetUnsignedInt());
       const FVector foot(x,y,z-.23-.51*grade);
       if(detail&&solitary&&!Timber21::Forms.IsEmpty()&&tile.FullTrees25<36){
          Timber21::Instance(b,foot,size,kind,.9,yaw,form);++tile.FullTrees25;
       }
       else Canopy(b,foot,size,kind,.62+.35*patch,yaw,form,!detail,true);
       if(!detail)grove.Emplace(float(x),float(y),float(foot.Z),float(size+100.*kind));
       tile.Crowns++;
    }
 }
 if(!detail)CastForest23(tile,k,78,grove);
}
// Thin swords and the seed heads use negative U. Water plants and fish
// retain their original motion family and material. Roots use the rendered
// triangle below the stem, including on the banks of very narrow rivers.
void Floor(FJadePatch21& patch,FIntPoint key){
 const double x0=key.X*96.,y0=key.Y*96.;
 const bool grassland=x0>-6820.&&x0<5000.&&y0>1550.&&y0<13400.;
 auto& b=patch.Batch;
 const int start=b.P.Num();
 FRandomStream gen(int32(0x785ca417U+uint32(key.X)*0x1143dU+uint32(key.Y)*0x27D4EB2DU));
 auto r=[&](){return double(gen.FRand());};
 const int side=grassland?18:14;
 for(int i=0;i<side*side&&b.P.Num()-start<10800;i++){
    // 137 is coprime to 14^2 and 18^2. Even when the vertex cap is
    // reached, cover the full patch instead of stopping on a straight row.
    const int cell=(137*i)%(side*side);
    const double x=x0+(cell%side+r())*96./side,y=y0+(cell/side+r())*96./side;
    const auto site=Site(x,y);
    const double z=site.Floor,h=z-site.Pool;
    const bool rush=site.Pool>.5&&h<1.55&&h> -1.55&&site.Pool<698.;
    const bool shore=x0>8680.&&x0<11970.&&y0>8400.&&y0<12170.&&z>10.&&z<25.;
    if(!rush&&!shore&&(h<.39||z>2290.||site.Snow>51||site.Tree>169||z<2.5))continue;
    const double slope=FMath::Max(FMath::Abs(Bed(x+3.,y)-z),FMath::Abs(Bed(x,y+3.)-z))/3.;
    if(slope>(rush?.41:.59))continue;
    const double mass=Band(x,y);
    const double field=.5+.38*Wave(-x*.473,y*.724)+.19*Wave(y*1.72,x*1.38);
    if(r()>FMath::Clamp((rush||shore?.69:grassland?.34:.1)+mass*.87-.6*slope,.0,1.))continue;
    const double spin=r()*6.2831853;
    const bool bloom=!rush&&(site.Blossom>15||mass>.59||grassland)&&r()<.22+field*.47;
    const auto gold=Blend(Paint(0xe2a049),Paint(0xfcebad),r());
    const auto cooler=Blend(Paint(0x756bbc),Paint(0xc3baf6),r());
    const auto flower=field>.57?gold:field<.43?cooler:Paint(0xffe5d8);
    const auto leaves=rush?Blend(Paint(0x2c6446),Paint(0x9bab43),r()):Blend(Paint(0x40581e),Paint(0xa9a93b),.29*field+.34*mass+.28*r());
    const auto warm=Blend(leaves,Paint(rush?0xb9ce63:0xf0cd73),rush?.29:.10+.48*field);
    const int tufts=rush?7:grassland||shore?6:4;
    for(int j=0;j<tufts;j++){
       const double angle=spin+2.39996323*j;
       const FVector point=FVector(x,y,0.)+Dir(angle)*(.19+2.62*r());
       const double bed=Pools21::Receiver(point.X,point.Y);
       const double depth=Water(point.X,point.Y)-bed;
       if(depth>(rush?1.36:.05)||(!rush&&bed<.72))continue;
       const FVector root(point.X,point.Y,bed-.09);
       const double height=(rush?1.29+1.63*r():.77+1.48*r())*(.69+.63*mass);
       const auto tip=Blend(warm,Paint(0xc6bd59),.24*r());
       for(int l=0;l<(rush?5:3);l++){
          const double a=angle+2.39996323*l+.25*r();
          const FVector u=Dir(a),v=Dir(a+1.5707963);
          const double size=height*(.71+.39*r());
          const FVector base=root+u*.085;
          const FVector end=base+(Z+u*(.24+.54*r()))*size;
          const FVector width=v*FMath::Min(rush?.081:.129,.158*size);
          const int m=V(b,base-width,leaves*.22f,-1.,0.);
          V(b,base+width,leaves*.39f,-1.,0.);
          V(b,end,tip,-1.,1.);
          if(l==0||rush){
             const FVector mid=base*.51+end*.49+Z*(.153*size);
             V(b,mid+width*.73,warm*.76f,-1.,.55);
             V(b,mid-width*.79,leaves*.95f,-1.,.55);
             b.Quad(m,m+1,m+3,m+4);b.Tri(m+4,m+3,m+2);
          }else b.Tri(m,m+1,m+2);
       }
       if((bloom&&j<3)||(rush&&j==0)){
          const FVector u=Dir(angle),v=Dir(angle+1.5707963);
          const FVector end=root+Z*(height*1.18)+u*(height*.13);
          const FVector w=v*(rush?.027:.021);
          int m=V(b,root-w,leaves*.48f,-1.,0.);
          V(b,root+w,leaves*.48f,-1.,0.);
          V(b,end+w,warm,-1.,1.);
          V(b,end-w,warm,-1.,1.);b.Quad(m,m+1,m+2,m+3);
          if(rush){
             const auto plume=Blend(Paint(0x955523),Paint(0xe6b969),r());
             m=V(b,end,plume*.52f,-2.,1.);
             V(b,end+Z*.28-v*.112,plume,-2.,1.);
             V(b,end+Z*.53+u*.11,Paint(0xffe6b9),-2.,1.);
             V(b,end+Z*.28+v*.112,plume,-2.,1.);
             b.Quad(m,m+1,m+2,m+3);
          }else{
             const double width=.19+.137*r();
             m=V(b,end,Paint(0xffb52a),-2.,1.);
             for(int l=0;l<6;l++){
                const FVector petal=Dir(angle+l*1.04719755);
                const FVector q=end+(petal+Z*(l%2?.4:.69))*width;
                V(b,q,flower,-2.,1.);
                b.Tri(m,m+1+l,m+1+(l+1)%6);
             }
          }
       }
       patch.Fronds++;
    }
 }
}
} // Understory
