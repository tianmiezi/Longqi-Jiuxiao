// Built on terrain workers. Plants retain the original transforms. A clump
// contributes to a shared patch, never an actor or draw call per plant.
namespace Habitats22 {
using namespace Garden;
void Lotus(FBrush& mesh,FVector root,double angle,double reach,FRandomStream& gen){
    const FVector east=Dir(angle),north=Dir(angle+UE_DOUBLE_PI*.5);
    const auto leaf=Blend(Paint(0x2c7650),Paint(0x91b257),gen.FRand());
    const int k=V(mesh,root,leaf*.54f,0.);
    for(int j=0;j<=11;j++){
       double a=.14+j*(5.97/11.);
       const auto ray=FMath::Cos(a)*east+FMath::Sin(a)*north;
       const auto p=root+ray*(reach*(1.+.085*ArcRand(gen)))+Z*(.086+.05*FMath::Sin(4.*a));
       int n=V(mesh,p,leaf*(.76f+.32f*gen.FRand()),.25,.08);
       if(j)mesh.Tri(k,n-1,n);
    }
    if(gen.FRand()>.64f)return;
    const FVector tip=root+east*(.37*reach)+Z*(.52*reach);
    mesh.Frustum(root-Z*.21,tip,.034,.029,leaf,4);
    for(int petal=0;petal<11;petal++){
       const double a=petal*2.39996323;
       const double fold=petal>5?.42:.23;
       const FVector f=Dir(a),g=Dir(a+UE_DOUBLE_PI*.5);
       auto c=Blend(Paint(0xffded2),Paint(0xe77a87),gen.FRand());
       int i=V(mesh,tip,Paint(0xf5d181));
       V(mesh,tip+(f*.17-g*.123+Z*.079)*reach,c);
       V(mesh,tip+(f*(.538-fold*.65)+Z*fold)*reach,Blend(c,Paint(0xfff3e3),.76));
       V(mesh,tip+(f*.17+g*.123+Z*.079)*reach,c);
       mesh.Quad(i,i+1,i+2,i+3);
    }
}
void Margin(FBrush& mesh,const FIntPoint key){
    const auto& field=JadeField::Survey.Sites22;
    const auto* list=field.Clusters.Find(key);
    if(!list||list->IsEmpty())return;
    FRandomStream gen(int32(0x6ca92u+uint32(key.X)*8781u+uint32(key.Y)*369413u));
    mesh.Map=true;
    const int step=FMath::Max(1,(list->Num()+315)/316);
    for(int s=0;s<list->Num();s+=step){
       const auto& seed=field.Seed((*list)[s]);
       const double x=seed.X,y=seed.Y;
       const double a=FMath::DegreesToRadians(double(seed.Yaw));
       const double bed=Pools21::Receiver(x,y),water=JadeField::Water(x,y);
       const int kind=int(seed.Kind+.5f);
       if(kind==5||kind==6){
          if(water>1.&&bed<water-.135)Lotus(mesh,FVector(x,y,water+.104),a,1.35*seed.Sx,gen);
          continue;
       }
       const bool reed=kind<5;
       if(reed&&(water<1.||bed<water-2.68||bed>water+4.1))continue;
       if(!reed&&bed<water+.04)continue;
       const FVector root(x,y,bed-.129+seed.Dz);
       // Splayed, longitudinally folded blades. Displacement is anchored
       // at each foot. Culms carry alternating seed heads.
       const int count=reed?8:5;
       double reach=(reed?2.83:1.46)*FMath::Clamp(double(seed.Sz),.59,2.17);
       FLinearColor base=reed?Paint(0x334528):Paint(0x214332);
       FLinearColor jade=reed?Blend(Paint(0xc8b456),Paint(0x5c9a47),gen.FRand()):Blend(Paint(0x73ae53),Paint(0xa4c04d),gen.FRand());
       for(int j=0;j<count;j++){
          const double angle=a+2.39996*j;
          const auto f=Dir(angle),g=Dir(angle+UE_DOUBLE_PI*.5);
          const auto p=root+f*((.08+.59*gen.FRand())*seed.Sx);
          const double h=reach*(.57+.68*gen.FRand());
          const double span=(reed?.136:.191)*seed.Sy;
          const FVector elbow=p+(f*(reed?.129:.37)+Z*.63)*h;
          const FVector tip=p+(f*(reed?.36:.92)+Z*(reed?1.:.54))*h;
          int i=V(mesh,p-g*span*.46,base,.5);
          V(mesh,p+g*span*.46,base,.5);
          V(mesh,elbow-g*span,jade*.73f,.5,.31);
          V(mesh,elbow+g*span,jade,.5,.31);
          V(mesh,tip,jade*1.22f,.5,1.);
          mesh.Quad(i,i+1,i+3,i+2);mesh.Tri(i+2,i+3,i+4);
          if(reed&&j==2){
             FVector stalk=p+Z*h*1.26+f*.18;
             mesh.Frustum(p,stalk,.029,.019,Paint(0x746a35),3);
             mesh.Frustum(stalk,stalk+Z*.47+f*.16,.098,.023,Paint(0xe1cd8d),4);
          }
       }
    }
}
void Vapour(FBrush& b,FVector p,double w,double h,double angle,double seed){
    const auto f=Dir(angle);
    const int first=b.P.Num();
    for(int row=0;row<4;row++)for(int j=0;j<3;j++){
       const double t=row/3.,u=j*.5;
       const auto point=p+Z*(h*t)+f*(w*(u-.5)*(.62+.52*t))+FVector(h*.32*t*t,-.19*h*t,0.);
       V(b,point,FLinearColor(.91,.978,1.),u+seed*2.,t);
       int k=first+3*row+j;
       if(j&&row)b.Quad(k-4,k-3,k,k-1);
    }
}
void Mist(FBrush& b,FIntPoint key){
    if(key.X< -25||key.X> -18||key.Y<15||key.Y>22)return;
    FRandomStream g(int32(uint32(key.X)*347u+uint32(key.Y)*461u));
    b.Map=true;
    for(int i=0;i<38;i++){
       double x=(key.X+double(g.FRand()))*288.,y=(key.Y+double(g.FRand()))*288.;
       if(!JadeField::FSites22::Bath(x,y))continue;
       auto d=JadeField::Site(x,y);
       if(d.Pool<625.f||d.Floor>d.Pool-.44)continue;
       auto& field=JadeField::Survey.Sites22;
       const auto& c=field.Mineral(x,y);
       if(c.Kind==0||c.Heat<45)continue;
       double scale=.76+.52*g.FRand()+c.Heat*.0017;
       Vapour(b,{x,y,d.Pool-.7},18.*scale,7.8*scale,g.FRand()*6.28,i%8);
    }
}
void Gallery(FBrush& stone,FBrush& water,FBrush& veil,FBrush& foliage){
 using namespace Cape::LQ::Grotto;
 stone.Map=water.Map=veil.Map=foliage.Map=true;
 FRandomStream gen(193717);
 auto loft=[&](int w,int h,auto pos,bool wet=false){
    const int first=stone.P.Num();
    for(int j=0;j<=h;j++)for(int i=0;i<=w;i++){
       const auto p=pos(double(i)/w,double(j)/h);
       const double sun=JadeField::Ease(6398.,6563.,p.X);
       const double relief=.47+.36*Wave(p.X*4.+p.Z*2.9,p.Y*4.1)+.2*Wave(p.Z*17.,p.Y*19.);
       const auto surface=Blend(Paint(0x4c5954),Paint(0xb2a076),relief);
       const auto minerals=Blend(surface,Paint(0x41756a),JadeField::Ease(322.,307.,p.Z)*.781);
       const double light=.178+.749*sun+.411*JadeField::Ease(349.,301.,p.Z);
       const FLinearColor col=minerals*float(light);
       const int n=V(stone,p,FLinearColor(FMath::Sqrt(col.R),FMath::Sqrt(col.G),FMath::Sqrt(col.B)),0.,wet?.81:.27);
       if(i&&j)stone.Quad(n-w-2,n-w-1,n,n-1);
    }
    check(stone.P.Num()==first+(w+1)*(h+1));
 };
 auto section=[](double u,double sign){
    double x=6388.+169.*u;
    for(int i=0;i<3;i++)x=6388.+u*(Rim(Centre(x)+sign*Width(x))-6388.);
    return FVector(x,Centre(x)+sign*Width(x),0.);
 };
 // The overhead basin and the gallery coexist. Their floors are 140 m apart.
 loft(47,40,[&](double u,double v){
    double y=1045.+196.*v,x=6400.+u*(Rim(y)-6400.);
    return FVector(x,y,441.+4.12*Wave(x*2.1,y*1.8)+7.1*Wave(y*.7,x*.7));
 },true);
 loft(84,51,[&](double u,double v){
    auto p=section(u,2.21*(.5-v));
    p.Z=Crown(p.X,p.Y)-.89*FMath::Abs(Wave(p.X*22.,p.Y*21.));return p;
 });
 loft(76,43,[&](double u,double v){
    auto p=section(u,2.25*(v-.5));
    p.Z=Bottom(p.X,p.Y)+.17*Wave(p.X*37.,p.Y*26.);return p;
 },true);
 for(double side:{-1.,1.}){
    loft(58,22,[&](double u,double v){
       auto p=section(u,side);p.Z=294.+79.*v;
       p.Y+=side*(2.6*Wave(p.X*7.,p.Z*8.)+1.17*Wave(p.X*16.,p.Z*29.));return p;
    });
    loft(28,42,[&](double u,double v){
       double z=240.+207.*v,y=1141.+side*(43.+u*69.);
       return FVector(Rim(y)-41.*u+5.2*Wave(y*6.,z*11.)+2.*Wave(y*26.,z*23.),y,z);
    });
 }
 loft(36,24,[&](double u,double v){
    double z=291.+76.*v,y=1096.+u*94.;
    return FVector(6394.+4.*Wave(y*6.,z*9.)+.014*FMath::Square(y-1144.),y,z);
 });
 for(int face=0;face<2;face++)loft(74,32,[&](double u,double v){
    const double y=1036.+223.*u;
    double x=Rim(y);
    double z=(face?Crown(x,y)-1.6:Bottom(x,y)+1.4)+(face?132.:-83.)*v;
    x+=v*(8.9*Wave(y*5.,z*5.)-3.*FMath::Abs(Wave(y*17.,z*14.)))-32.*v*v;
    return FVector(x,y,z);
 });
 for(int j=0;j<=22;j++)for(int i=0;i<=42;i++){
    auto p=section(.09+.91*i/42.,j/11.-1.);p.Z=309.6;
    int k=V(water,p,FLinearColor(.0,.215,.0));
    if(i&&j)water.Quad(k-44,k-43,k,k-1);
 }
 for(int j=0;j<76;j++){
    double y=1094.+gen.FRand()*96.,x=Rim(y)-gen.FRand()*63.;
    const double r=.33+gen.FRand()*1.46;
    FVector p(x,y,Crown(x,y)+1.5);
    stone.Frustum(p,p-Z*(2.28+2.84*r),r,.115*r,Paint(0x8c917d),7,.19*j);
    if(j%2&&FMath::Abs(y-Centre(x))>16.){
       const double len=2.2+gen.FRand()*9.;
       const auto f=Dir(j*2.39);
       for(int l=0;l<6;l++){
          FVector a=p-Z*(l*len/6.)+f*.47*FMath::Sin(l*1.5);
          FVector b=p-Z*((l+1)*len/6.)+f*.47*FMath::Sin((l+1)*1.5);
          foliage.Frustum(a,b,.067,.04,Paint(0x507447),3);
          foliage.Face(a,a+f*.37-Z*.14,a+f*.63-Z*.8,a-Z*.4,Paint(0x729a36));
       }
    }
 }
 for(int row=0;row<21;row++){
    double y=1059.+row*8.+gen.FRand()*4.;
    double w=5.36+gen.FRand()*8.28;
    const double time=FMath::Sqrt(2.*(477.-255.)/9.81);
    for(int j=0;j<=24;j++)for(int i=0;i<=4;i++){
       const double t=time*j/24.,u=i/4.;double z=477.-4.905*t*t;
       double x=6522.+t*(11.61+1.37*FMath::Sin(row*2.27))+.58*FMath::Sin(1.2*t+row);
       double yy=y+(u-.5)*w*(.68+.093*t)+1.64*FMath::Cos(1.64*t+.64*row);
       const float weight=float(.24+.76*JadeField::Ease(6.,29.,FMath::Abs(y-1141.)));
       int k=V(veil,{x,yy,z},FLinearColor(weight,.813,.91),40.+u+2.*(row%7),t);
       if(j&&i)veil.Quad(k-6,k-5,k,k-1);
    }
    Vapour(veil,{6602.,y,255.},23.,24.,.749*row,row%8);
 }
}
}
