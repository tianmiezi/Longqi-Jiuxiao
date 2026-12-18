// Longitudinal stations shared with the high-resolution FishShape.inl loft.
// Retain the species profile and tail fork, remesh the middle-distance fish at eight points per ring.
// The body latitude fits in the spare vertex alpha byte, including an
// index for one of nine species. 255 leaves fins, eyes and bait untouched.
inline uint8 BodyBand26(int kind,double cosine){
 return uint8(kind*26+FMath::Clamp(FMath::RoundToInt(13.-11.*cosine),2,24));
}
void Fish(FBrush& b,const FVector& p,double length,double yaw,double seed,int species,int morph23=-1){
 const FVector forward=Dir(yaw),side=Dir(yaw+UE_DOUBLE_PI*.5);
 const int kind=morph23>=0?morph23:species==0?3:species==1?4:species==2?7:8;
 struct FSilhouette {
    double Top[19],Keel[19],Breadth[19]; // positive ventral depths point down
    double EyeX,EyeZ,Eye,Cheek,FinX,Turret,Fork,Tip;
 };
 constexpr double Station[]={-345,-318,-282,-235,-175,-105,-32,43,108,168,225,268,304,341,381,419,454,481,496};
 static constexpr FSilhouette Shape[]={
   // Copperband. The long tube of the jaw is much thinner than the forehead.
   {{31,38,61,99,149,173,193,205,204,189,151,110,66,8,-14,-17,-19,-19,-18},
    {34,40,57,90,146,182,206,217,215,191,153,117,85,55,41,36,34,33,30},
    {12,15,21,31,41,48,54,56,56,54,49,44,36,19,15,13,11,10,8},299,20,15,163,139,210,.08,108},
   // Schooling bannerfish. High shoulder, nearly vertical chin and narrow tail.
   {{32,40,68,116,160,201,240,265,268,233,196,159,130,96,60,20,-4,-15,-23},
    {38,43,63,100,153,209,246,257,246,225,195,168,142,120,100,84,69,60,44},
    {11,13,17,23,34,44,51,58,61,61,58,53,47,39,30,23,17,11,6},302,47,24,177,153,182,.12,121},
   // Surgeonfish, steep rounded nape with a small downturned mouth.
   {{32,36,45,73,116,156,185,203,206,199,183,162,141,116,88,64,27,-6,-34},
    {36,39,49,80,117,157,185,198,201,198,182,166,150,134,125,112,98,83,69},
    {12,16,22,30,43,54,63,68,70,69,64,59,54,46,37,29,20,14,8},322,64,22,188,154,210,.347,146},
   // Silver scad. Slim wrist, arched lateral line, gently upturned lower jaw.
   {{14,16,22,29,42,55,71,80,83,84,82,76,70,63,56,46,37,30,19},
    {14,15,19,26,38,55,72,87,97,100,94,86,75,63,54,44,28,15,-1},
    {6,7,11,16,24,32,40,46,49,50,48,45,42,36,31,27,22,17,9},377,12,20,258,251,84,.65,118},
   // Yellowtail fusilier
   {{18,20,27,43,60,79,99,115,122,120,111,102,90,75,64,52,35,24,6},
    {18,20,25,38,57,80,103,119,130,132,122,108,95,77,68,56,38,27,13},
    {8,10,14,21,31,41,52,59,63,65,63,59,54,46,38,31,22,16,9},354,30,24,227,205,155,.62,136},
   // Anthias. High forehead, underslung breast and a protruding jaw.
   {{22,25,34,50,74,106,132,149,153,149,141,127,112,95,73,55,43,31,23},
    {23,25,33,53,80,112,137,157,165,164,152,137,120,100,83,61,35,15,-5},
    {9,12,18,27,40,51,61,70,74,74,70,66,58,49,37,28,20,15,9},336,45,30,204,181,169,.57,153},
   // Lanternfish. Deeper head, larger orbit and longer gape.
   {{16,18,24,35,49,70,90,102,109,115,119,117,111,106,95,79,58,36,23},
    {16,19,24,35,48,70,90,104,114,118,115,109,102,90,77,60,35,14,-9},
    {8,10,13,18,27,37,49,56,61,65,67,68,67,64,59,50,36,23,10},364,40,39,214,193,54,.57,117},
   // River shiner. Tall narrow shoulder, short chin, thin caudal peduncle.
   {{16,21,31,40,56,74,87,95,101,97,91,83,74,62,49,35,27,21,13},
    {16,20,27,33,47,75,96,109,115,119,113,105,95,77,57,38,23,12,3},
    {8,11,15,20,25,31,40,46,51,54,51,48,43,37,30,23,17,12,6},383,12,22,277,256,94,.63,130},
   // Char. Wide tail wrist, blunt maxilla, lower profile, separate adipose fin.
   {{22,26,39,56,75,94,104,111,112,111,104,97,89,79,68,57,46,35,22},
    {20,24,36,44,58,79,95,107,113,116,115,108,97,87,72,59,46,32,13},
    {12,17,22,32,42,52,58,62,64,65,64,60,54,48,41,34,28,21,11},377,27,17,239,212,107,.29,109}
 };

 const auto& sp=Shape[kind];
 const auto back=Paint(kind==8?0x233a2e:0x172a39);
 const auto flank=Paint(kind==0?0xf09f45:kind==1?0xe8dab6:kind==2?0x1e65ba:kind==5?0xee6241:kind==6?0x3d839e:kind==3?0x629faa:kind==4?0x698d9c:kind==7?0x70997e:0x808368);
 const auto belly=Paint(0xbcbeb7);
 const auto fin=Paint((kind<=2||kind==4)?0xdd9b2f:kind==3?0x959e8d:0xad8356);
 auto local=[&](double x,double y,double z,const FLinearColor& col){
    const double along=FMath::Clamp(.497-x*.001,.002,1.16);
    const int i=V(b,p+length*.001*(forward*x+side*y+Z*z),col,10.+yaw,seed*4.+along);
    b.C[i].A=255;
    if(b.SwimXY.IsEmpty())b.SwimXY.SetNumZeroed(i+1);
    b.SwimXY[i]=FVector2D(.1*length*x,.1*length*y);
    return i;
 };
 const int stations[]={0,3,5,8,10,12,14,16,18};
 constexpr int n=8;
 const int start=b.P.Num();
 int j=0;
 for(int index:stations){
   const double x=Station[index];
   for(int k=0;k<n;k++){
     const double a=2.*UE_DOUBLE_PI*k/n,c=FMath::Cos(a),s=FMath::Sin(a);
     const double z=.5*(sp.Top[index]-sp.Keel[index]+(sp.Top[index]+sp.Keel[index])*c);
     const double y=s*sp.Breadth[index]*(1.+.088*c-.19*c*c);
     auto tone=Blend(belly,flank,JadeField::Ease(-.861,.0,c));
     tone=Blend(tone,back,JadeField::Ease(-.01,.631,c));
     if(k==2||k==6)tone=Blend(tone,kind==4?fin:belly,.673);
     if(index==12)tone*=.717f;
     if(kind<2&&(index==4||index==8||index==13))tone=kind?Paint(0x0d1822):Paint(0xd4792e);
     if(kind==2&&k%4==1)tone=Paint(0x0a2552);
     tone*=float((.671+.382*JadeField::Ease(-.681,.06,c))*(k>4?1.:.774));
     const int body=local(x,y,z,tone);
     b.C[body].A=BodyBand26(kind,c);
     int k0=start+j*n+k,k1=start+j*n+(k+1)%n;
     if(j)b.Quad(k0-n,k1-n,k1,k0);
   }
   ++j;
 }
 for(int i=1;i<n-1;i++){
   b.Tri(start,start+i,start+i+1);
   int nose=start+(j-1)*n;b.Tri(nose,nose+i,nose+i+1);
 }
 for(int s:{-1,1}){
   // Scalloped web, with two attenuated lobes.
   for(int k=0;k<=4;k++){
      const double u=k/4.;
      const double x=-531.+sp.Fork*173.*FMath::Pow(1.-u,1.236);
      int a=local(-329.,2.*s,s*(3.+u*sp.Top[0]),flank);
      local(x,7.*FMath::Sin(u*3.14),sp.Tip*s*u,fin*float(.543+.382*u));
      if(k)b.Quad(a-2,a-1,a+1,a);
   }
   int f=local(sp.FinX,sp.Breadth[10]*s,1.,flank);
   local(sp.FinX-166.,sp.Breadth[10]*1.73*s,-58.,fin*.69f);
   local(sp.FinX-98.,sp.Breadth[10]*1.38*s,-46.,flank);
   local(sp.FinX-16.,sp.Breadth[10]*s,-26.,back);b.Quad(f,f+1,f+2,f+3);
   // Align to the actual stations used by this remesh. The old eye sampled
   // stations 13 and 14 even on fish with a much shorter snout.
   auto orbit=[&](double x,double z){
      int id=1;
      while(id<8&&Station[stations[id]]<x)++id;
      const int lo=stations[id-1],hi=stations[id];
      const double t=FMath::Clamp((x-Station[lo])/(Station[hi]-Station[lo]),0.,1.);
      const double top=FMath::Lerp(sp.Top[lo],sp.Top[hi],t);
      const double keel=FMath::Lerp(sp.Keel[lo],sp.Keel[hi],t);
      const double c=FMath::Clamp((2.*z-top+keel)/(top+keel),-.99,.99);
      return FMath::Lerp(sp.Breadth[lo],sp.Breadth[hi],t)*(1.+.088*c-.19*c*c)*FMath::Sqrt(1.-c*c);
   };
   const int pupil=local(sp.EyeX,s*(orbit(sp.EyeX,sp.EyeZ)+sp.Eye*.438),sp.EyeZ,Paint(0x040f19));
   constexpr int iris=10;
   for(int ring=0;ring<2;ring++)for(int k=0;k<iris;k++){
      const double a=k*2.*UE_DOUBLE_PI/iris;
      const double radius=sp.Eye*(ring?1.052:.625);
      const double x=sp.EyeX+FMath::Cos(a)*radius;
      const double z=sp.EyeZ+FMath::Sin(a)*radius;
      const auto tone=ring?Paint(k<5?0x806033:0xe1b673):Paint(k==2?0xa3daf4:0x03131c);
      const int point=local(x,s*(orbit(x,z)+sp.Eye*(ring?.035:.335)),z,tone);
      const int next=pupil+1+ring*iris+(k+1)%iris;
      if(!ring)b.Tri(pupil,point,next);
      else b.Quad(point-iris,next-iris,next,point);
   }
 }
 int a=local(137.,0.,sp.Top[9]*.91,back);
 local(68.,0.,sp.Top[9]*1.52,fin*.72f);local(7.,0.,sp.Top[8]*1.28,flank*.526f);
 local(-168.,0.,sp.Top[4]*.97,back);b.Quad(a,a+1,a+2,a+3);
}
