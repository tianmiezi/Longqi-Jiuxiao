// The stone, kelp, branching fans and fish in one river reach occupy a
// single streamed mesh. Values in UV0 distinguish the four motion families.
namespace Garden {
const FVector Z(0.,0.,1.);
inline FVector Dir(double a){return {FMath::Cos(a),FMath::Sin(a),0.};}
int V(FBrush& b,FVector p,FLinearColor c,double style=0.,double t=.0){
 const int i=b.V(p,c);b.UV[i]={style,t};return i;
}
void Cobble(FBrush& b,const FVector& foot,double r,double h,double spin,FRandomStream& gen){
 const int sides=12;
 const auto stone=Blend(Paint(0x354747),Paint(0x95805e),gen.FRand());
 const auto alga=Blend(Paint(0x33674e),Paint(0x69913e),gen.FRand());
 const auto U=Dir(spin),W=Dir(spin+UE_DOUBLE_PI*.5);
 const FVector light=SunVector();
 const int start=b.P.Num();
 for(int j=0;j<4;++j)for(int k=0;k<sides;k++){
    const double a=k*UE_DOUBLE_PI*2./sides;
    const double g=(j==0?.82:j==1?1.:j==2?.83:.467)*(.89+.114*FMath::Cos(a*3.+spin)+.08*ArcRand(gen));
    const double level=(j==0?-.65:j==1?.129:j==2?.563:.86)+.089*FMath::Sin(2.*a+spin)+.044*ArcRand(gen);
    const FVector n=U*FMath::Cos(a)+W*FMath::Sin(a);
    FVector p=foot+U*(h*.152*level)+Z*(level*h)+r*g*(U*FMath::Cos(a)+.78*W*FMath::Sin(a));
    const double diffuse=.18+.64*FMath::Clamp((SafeUnit(n*g+level*Z)|light)+.24,.0,1.)+.23*level;
    const auto tone=Blend(stone,alga,JadeField::Ease(.409,.878,level)*.46);
    V(b,p,tone*float(diffuse*(j==0?.45:1.)));
    int a0=start+j*sides+k,a1=start+j*sides+(k+1)%sides;
    if(j>0)b.Quad(a0-sides,a1-sides,a1,a0);
 }
 int top=V(b,foot+U*(h*.122)+Z*(h*.981),Blend(stone,alga,.36));
 for(int k=0;k<sides;k++)b.Tri(top,start+3*sides+k,start+3*sides+(k+1)%sides);
}
void Blade(FBrush& b,FVector root,double height,double spin,FRandomStream& gen){
 const auto out=Dir(spin);
 const auto side=Dir(spin+UE_DOUBLE_PI*.5);
 const double lean=.185+.38*gen.FRand();
 const double width=(.079+.063*gen.FRand())*FMath::Min(2.4,height);
 const double phase=spin*.73;
 const auto bottom=Paint(0x113a32),top=Blend(Paint(0x66a64e),Paint(0xd4bb49),gen.FRand());
 const auto lime=Blend(bottom,top,.72+.26*gen.FRand());
 const int start=b.P.Num();
 for(int j=0;j<4;j++){
    const double u=j*.271;
    const double w=width*(1.2-.81*u);
    const FVector c=root+height*(Z*(u-.21*u*u*u)+out*(.069*u+lean*u*u)+side*(.061*u*FMath::Sin(5.*u+phase)));
    const FVector edge=w*(side*FMath::Cos(.985*u)+out*FMath::Sin(.985*u));
    const auto tone=Blend(bottom,lime,.956*u)*float(.524+.549*u);
    int i=V(b,c-edge,tone*.831f,1.,u*height);
    V(b,c+edge,tone,1.,u*height);
    if(j)b.Quad(i-2,i-1,i+1,i);
 }
 int tip=V(b,root+height*(Z*.815+out*(lean+.087)+side*.071),lime*1.16f,1.,height);
 b.Tri(start+6,start+7,tip);
}
void Fan(FBrush& b,const FVector& base,double size,double spin,FRandomStream& gen){
 const FVector w=Dir(spin),normal=Dir(spin-UE_DOUBLE_PI*.5);
 const auto coral=Blend(Paint(0xdd5344),Paint(0xff9d51),gen.FRand());
 const auto pink=Blend(coral,Paint(0xf3d1ac),.57);
 const int steps=6;
 for(int k=-3;k<=3;k++){
    const double reach=(.84+.16*gen.FRand());
    const double a=k*.304;
    FVector prior=base;
    const double k0=k*.049+spin;
    for(int j=1;j<=steps;j++){
       const double s=j/double(steps);
       const double angle=a*(.87+.428*s);
       const FVector next=base+size*reach*s*(w*(FMath::Sin(angle)+.106*FMath::Sin(8.*s+k0))+normal*(k*.048+.146*FMath::Cos(4.*s+k0))+Z*(.49+.497*FMath::Cos(angle)));
       const auto hue=Blend(coral,pink,s*s)*float(.451+.86*s);
       const double width=(.052-.029*s)*size;
       FVector edge=SafeUnit((next-prior)^normal)*width;
       b.Face(prior-edge,prior+edge,next+edge*.82,next-edge*.82,hue);
       if(j>1){
          auto bud=next+size*(w*((j%2?.115:-.115)+.053*FMath::Sin(a))+Z*.136+normal*(.15*ArcRand(gen)));
          b.Face(prior-edge*.76,prior+edge*.76,bud+edge*.417,bud-edge*.417,hue*.904f);
       }
       prior=next;
    }
 }
}
#include "JadeFry.inl"
void Populate(FJadeChunk& chunk,FIntPoint key,bool compact){
 using namespace JadeField;
 for(auto& part:chunk.Reef)part.Map=true;
 if(Island())return;
 if(key.X<2||key.X>4||key.Y< -1||key.Y>0)return;
 FRandomStream g(int32(3316734U+uint32(key.X)*45917U+uint32(key.Y)*15707U));
 // Scatter colonies around the edges of the unblocked swimming channel.
 for(int j=0;j<137;j++){
    const double x=key.X*CellSize+g.FRand()*CellSize;
    if(x<618.||x>1298.)continue;
    const double y=g.FRand()*149.*(key.Y<0?-1.:1.);
    const double distance=FMath::Abs(y-Centre(x));
    if(distance>85.||distance<7.1)continue;
    const auto site=Site(x,y);double z=site.Floor;
    const double water=site.Pool-z;
    if(water<4.86||water>45.)continue;
    const double u=.48+.29*Wave(x,y)+.23*Wave(y*1.81,x*1.43);
    const double yaw=g.FRand()*6.283185;
    const double size=(1.37+3.93*g.FRand())*(.61+u*.85);
    const double h=FMath::Min(.65*water,size*(.654+.741*g.FRand()));
    const FVector p(x,y,z-.58);
    auto& b=chunk.Reef[FMath::Clamp(int(x/96.)-3*key.X,0,2)];
    Cobble(b,p,size,h,yaw,g);
    if(!compact&&g.FRand()<.714)Cobble(b,p+Dir(yaw)*size*.983,size*.621,h*.76,yaw+.419,g);
    if(u>.255&&g.FRand()<.73)
       Fan(b,p+Z*h*.78,FMath::Min(.313*water,2.37+2.58*g.FRand()),yaw,g);
    if(compact&&g.FRand()<.56)continue;
    const int blades=(compact?7:11)+int(u*11.);
    const double length=FMath::Min(water*.51,2.71+g.FRand()*4.08);
    for(int i=0;i<blades;i++){
       const double a=yaw+i*2.399;
       auto root=p+Dir(a)*(size*(.81+.39*g.FRand()));
       root.Z=Bed(root.X,root.Y)-.29;
       if(root.Z+length*.923>Stream(root.X)-.48)continue;
       Blade(b,root,length*(.51+.47*g.FRand()),a,g);
    }
 }
 // Discrete schools use the same current, with size- and phase-dependent
 // propulsion for each member. Avoid a repeating grid or a band of sprites.
 for(int j=0;j<14;j++){
    const double x=760.+29.2*j+6.3*FMath::Sin(j*7.3);
    const double y=Centre(x)+(j%2?1.:-1.)*(15.6+4.13*FMath::Sin(j*7.93));
    if(FMath::FloorToInt(x/CellSize)!=key.X||FMath::FloorToInt(y/CellSize)!=key.Y)continue;
    const double angle=(j%2==0?1.:-1.)*(1.67+.414*ArcRand(g));
    auto& b=chunk.Reef[FMath::Clamp(int(x/96.)-3*key.X,0,2)];
    const double level=Stream(x)-5.83+1.736*FMath::Sin(j*2.644);
    const int count=(compact?8:13)+int(g.FRand()*6.);
    for(int i=0;i<count;i++){
       const auto pos=FVector(x,y,level)+Dir(angle)*(6.54*ArcRand(g))+Dir(angle+.5*UE_DOUBLE_PI)*(3.5*ArcRand(g))+Z*(1.48*ArcRand(g));
       if(pos.Z<Bed(pos.X,pos.Y)+1.83)continue;
       Fish(b,pos,.81+.745*g.FRand(),angle+.113*ArcRand(g),j+1,(j+1)%4);
    }
 }
}
} // Garden
