// CPU adapter. FishShape uses FMeshDescription on the desktop. Only the
// portable vertex layout and offline light are different on a headset.
namespace Lagoon23 {
using V=FVector;
using I=int32;
const V Up(0.,0.,1.);
inline V Horizontal(double a){return Garden::Dir(a);}
inline int Vertex(FBrush& g,int kind,V p,V n,int part,double u,double v,double side){
 constexpr int back[]={0x90501f,0x233144,0x103689,0x132e3d,0x204267,0xb8373a,0x172736,0x234a3b,0x28372e};
 constexpr int flank[]={0xf8dfac,0xeaddc6,0x205bc3,0x7bb5c0,0x5299be,0xf9713d,0x488ca8,0x93b38d,0x997556};
 constexpr int fin[]={0xf09325,0xf6c235,0xf6c529,0xa2aaa1,0xe9b242,0xcf584b,0x699dab,0x938257,0xd87742};
 const double t=FMath::Clamp(.5+.54*n.Z,.0,1.);
 auto pigment=Blend(Paint(0xdee4d7),Paint(flank[kind]),JadeField::Ease(.0,.43,t));
 pigment=Blend(pigment,Paint(back[kind]),JadeField::Ease(.546,.929,t));
 if(kind==0||kind==1){
    const double dx=FMath::Abs(FMath::Sin((p.X+.223*p.Z)*(kind==0?.014:.0106)+.53));
    if(dx<.59)pigment=kind?Paint(0x142235):Paint(0xeb8521);
 }else if(kind==2&&p.Z>14.&&p.Z<115.)pigment=Blend(pigment,Paint(0x112734),.874);
 if(part>0&&part<=7&&part!=4)pigment=Blend(pigment,Paint(fin[kind]),.53+.4*v);
 if(part==9)pigment*=float(1.09-.67*v*v*v);
 if(part==8)pigment*=float(.52+.36*u);
 if(part==4){
    const double r2=u*u+v*v;
    pigment=r2<.48?Paint(0x010b14):r2<1.22?Paint(0xd59c46):Paint(0x654e38);
    if(v>.28&&v<.69&&u>.04&&u<.574)pigment=Paint(0xade1ea);
 }
 if((kind==3||kind==7||kind==4)&&part==0&&FMath::Abs(u)<.16)
    pigment=Blend(pigment,kind==4?Paint(0xe4b94a):Paint(0xcfe2db),.69);
 if(kind==6&&part==0&&FMath::Abs(u+.50)<.11&&(int(p.X*.015)&1))pigment=Paint(0x6dede7);
 const auto nn=n.GetSafeNormal();
 const double shade=.429+.44*FMath::Max(.0,nn.Z)+.54*FMath::Abs(nn.Y);
 const int i=g.V(p*.001,pigment*float(shade));
 g.C[i].A=part==0?Garden::BodyBand26(kind,u):uint8(255);
 g.UV[i]=FVector2D(0.,FMath::Clamp(.497-p.X*.001,.002,1.16));
 return i;
}
void BuildModel(FBrush& g,int kind){
 g.Map=true;
 #include "JadeSpecies23.inl"
}
static FBrush Bank[9];
void Start(){
 if(Bank[0].P.Num())return;
 int total=0;
 for(int k=0;k<9;k++){
    BuildModel(Bank[k],k);
    total+=Bank[k].I.Num()/3;
    check(Bank[k].P.Num()==Bank[k].UV.Num());
    for(int id:Bank[k].I)check(Bank[k].P.IsValidIndex(id));
 }
 UE_LOG(LogTemp,Display,TEXT("XR_NURSERY23 pc_species=9 source_tris=%d"),total);
}
inline void Place(FBrush& b,V p,double length,double angle,double seed,int kind){
 const auto& g=Bank[kind];
 const auto axis=Horizontal(angle)*length,side=Up^axis;
 const int start=b.P.Num(),n=g.P.Num();
 b.P.AddUninitialized(n);b.C.Append(g.C);b.UV.AddUninitialized(n);
 if(b.SwimXY.Num()==0)b.SwimXY.SetNumZeroed(start);
 b.SwimXY.AddUninitialized(n);
 for(int j=0;j<n;j++){
    const auto& q=g.P[j];
    b.P[start+j]=p*100.+axis*q.X+side*q.Y+Up*(length*q.Z);
    b.UV[start+j]=FVector2D(10.+angle,4.*seed+g.UV[j].Y);
    b.SwimXY[start+j]=FVector2D(q.X*length,q.Y*length);
 }
 const int at=b.I.AddUninitialized(g.I.Num());
 for(int j=0;j<g.I.Num();j++)b.I[at+j]=start+g.I[j];
}
struct FReceiver {
 FBrush& Mesh;
 TArray<int32>& I;
 explicit FReceiver(FBrush& b):Mesh(b),I(b.I){}
 int Point(V p,V n,V color,double mode,double t=0.){
    const double light=.451+.352*FMath::Max(.0,n.Z)+.455*FMath::Max(.0,(n|SunVector()));
    const auto c=color*light;
    const bool soft=mode==1.;
    // Independent material IDs for reef rock, coloured tips, sponges,
    // eelgrass and bells. Only grass responds to the seabed current.
    const double style=mode==0.?.031:soft?1.37:mode==4.?.251:mode==6.?.37:mode==12.?3.03:.32;
    return Garden::V(Mesh,p,FLinearColor(float(c.X),float(c.Y),float(c.Z),1.f),style,soft?t*3.65:mode==12.?t:0.);
 }
 void Strip(int j,int stride){Mesh.Quad(j-stride-1,j-stride,j,j-1);}
};
struct FColony {
 FReceiver reef;
 FRandomStream rng;
 FColony(FBrush& b,int32 seed):reef(b),rng(seed){}
 double R(double l=0.,double h=1.){return l+rng.FRand()*(h-l);}
 bool Chance(double x){return rng.FRand()<x;}
 #include "JadeColonies23.inl"
 #include "JadeLimestone25.inl"
 // At snorkelling distance a colony retains the central stock, individual
 // elbows, daughter branches and pale growth tips. A simpler fork is used
 // on neighbours farther up the same limestone knoll.
 void Antlers25(V root,double h,V pigment,double phase,int n=5){
    const V cream=FMath::Lerp(pigment,V(.976,.847,.733),.29);
    const V axis=(Up+Horizontal(phase)*.22).GetSafeNormal();
    const V knot=root+axis*(.24*h);
    Stem(root-Up*(.09*h),knot,h*.104,h*.073,pigment*.31,pigment*.59);
    for(int q=0;q<n;q++){
       const V arm=Horizontal(phase+q*2.4),across=Up^arm;
       V a=knot+(axis*R(.19,.42)+arm*R(.17,.39))*h;
       V tip=a+(axis*R(.215,.49)+arm*R(.081,.284)+across*R(-.142,.172))*h;
       Stem(knot-axis*(h*.06),a,h*.058,h*.043,pigment*.54,pigment*.92);
       Stem(a,tip,h*.048,h*.016,pigment,cream);
       for(int j=0;j<2;j++){
          V fork=FMath::Lerp(a,tip,.122+j*.30);
          V bud=fork+(axis*R(.087,.26)+across*((j?1.:-1.)*R(.099,.219))+arm*R(-.023,.132))*h;
          Stem(fork,bud,.031*h,.013*h,pigment*.842,cream);
          if(n>3||((q+j)%3==1)){
             const V stem=FMath::Lerp(fork,bud,.48);
             const V twig=stem+h*(axis*R(.126,.204)+arm*R(-.118,.169));
             Stem(stem,twig,.027*h,.009*h,pigment*.913,cream);
          }
       }
    }
 }
};
}
