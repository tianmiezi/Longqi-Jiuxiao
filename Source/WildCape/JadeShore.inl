// Small exposures of river-worn stone and low riparian growth. The
// formations live in the existing ground and plant buffers. A separate
// stream keeps the positions stable across renderer presets and tree LODs.
void BankStone(FBrush& soil,const FVector& foot,double a,double b,double h,double spin,FRandomStream& r){
 const FVector out(FMath::Cos(spin),FMath::Sin(spin),0.);
 const auto side=FVector::UpVector^out;
 const double lean=.21*ArcRand(r),ridge=.172*ArcRand(r),phase=6.28*r.FRand();
 const double size=FMath::Max(a,b);
 const int n=size>1.76?9:6;
 const auto grey=Blend(Paint(0x37443f),Paint(0x8b8274),r.FRand());
 const auto tone=Blend(grey,Paint(0x535933),r.FRand()*.32);
 const auto sun=SunVector();
 const int start=soil.P.Num();
 auto add=[&](FVector point,FVector axis,double u){
    const double d=FMath::Max(0.,axis|sun);
    const double occlusion=.435+.565*JadeField::Ease(-.18,.89,u);
    const int k=soil.V(point,tone*float(occlusion));
    soil.UV[k]={.92,4.+d};
 };
 for(int j=0;j<3;++j){
    const double t=j==0?-.81:j==1?.294:.815;
    for(int i=0;i<n;++i){
       const double w=i*(UE_DOUBLE_PI*2./n);
       const double c=FMath::Cos(w),s=FMath::Sin(w);
       const double radial=(j==2?.67:j==0?.88:1.)*(1.+.173*FMath::Cos(w*3.+phase)+.092*ArcRand(r));
       const double u=t+c*lean+s*ridge+.069*ArcRand(r);
       const FVector p=foot+out*(a*(c*radial+t*.135))+side*(b*s*radial)+FVector::UpVector*(h*u);
       const auto axis=SafeUnit(out*(c*b/a)+side*s+FVector::UpVector*(j==0?-.21:j==1?.27:1.61));
       add(p,axis,u);
       if(j){
          const int prev=start+(j-1)*n,here=start+j*n,k=(i+1)%n;
          soil.Quad(prev+i,prev+k,here+k,here+i);
       }
    }
 }
 const int peak=soil.P.Num();
 add(foot+out*(.15*a)+FVector::UpVector*h,SafeUnit(FVector::UpVector-out*lean-side*ridge),1.);
 for(int i=0;i<n;++i)soil.Tri(peak,start+2*n+i,start+2*n+(i+1)%n);
}
void RiverMargins(FJadeChunk& piece,FIntPoint cell,bool compact){
 using namespace JadeField;
 if(Island()||cell.X< -2||cell.X>3||cell.Y< -2||cell.Y>1)return;
 auto& plants=piece.Flora;plants.Map=true;
 auto& shelf=piece.Soil;shelf.Map=true;
 for(int s:{-1,1}){
    for(int j=0;j<39;++j){
       FRandomStream reach(112358+cell.X*16177+j*1117+s*99689);
       const double centre=cell.X*CellSize+(j+reach.FRand())*(CellSize/39.);
       const double pockets=.5+.28*FMath::Sin(centre*.077+s*1.2)+.22*FMath::Cos(centre*.036-s*1.7);
       if(centre>1050.||reach.FRand()>.29+.68*pockets)continue;
       const double v=reach.FRand(),bend=.47+.98*pockets;
       const int count=compact?2:4;
       const double mass=(.88+3.21*v)*bend;
       const double setback=-1.17+5.1*reach.FRand();
       for(int k=0;k<count;k++){
          FRandomStream pool(691+cell.X*22721+j*217+k*9151+s*39639);
          const double x=centre+(k?ArcRand(pool)*mass*1.45:0.);
          const double bank=setback+ArcRand(pool)*(k?2.78:.84);
          const double y=Centre(x)+s*(Width(x)+bank);
          if(FMath::FloorToInt(y/CellSize)!=cell.Y)continue;
          const double z=Stream(x);
          const double scale=mass*(k?(.217+.392*pool.FRand()):1.);
          const double h=scale*(.52+.47*pool.FRand());
          const double bed=Bed(x,y);
          const double bottom=FMath::Max(z-.51,bed)-.37*h;
          const double az=.998*s+ArcRand(pool)*1.43;
          BankStone(shelf,{x,y,bottom},scale,scale*(.48+.284*pool.FRand()),h,az,pool);
          if(compact||k!=0)continue;
          FRandomStream seed(j*13043+s*7517+cell.X*461);
          const int deal=4+int(6.*pockets);
          for(int f=0;f<deal;++f){
             const double u=x+ArcRand(seed)*6.2;
             const double offset=.61+8.46*seed.FRand();
             const double m=Centre(u)+s*(Width(u)+offset);
             const double level=Bed(u,m);
             const double height=(.69+2.21*seed.FRand())*(.62+.64*pockets);
             const FVector root(u,m,level-.56-.12*height);
             const auto hue=Blend(Paint(0x153323),Paint(0x787731),seed.FRand());
             const int kind=offset>3.9?6:4;
             for(int i=0;i<2;++i){
                const double angle=az+i*1.63;
                const FVector a=FVector(FMath::Cos(angle),FMath::Sin(angle),0.)*height*(kind==4?.35:.69);
                const FVector t=root+FVector(.071,-.034*s,1.)*height;
                Sprite(plants,root-a,root+a,t+a,t-a,hue,kind,i==0,.36);
             }
          }
       }
    }
 }
}
