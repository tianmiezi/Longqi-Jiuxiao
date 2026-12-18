// A longitudinal loft with independent contours. Dimensions are thousandths
// of a body length (including caudal fin), +X toward the snout. The same
// surface sampler seats the lids, gill covers, paired fins and split lip.
void BakeSwimmer(int kind){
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
 Body g;
 g.B.SetNumUVLayers(3);
 const auto solid=g.Group,web=g.B.AppendPolygonGroup(TEXT("FinWeb"));
 using I=FVertexInstanceID;
 using V=FVector;
 auto vertex=[&](V p,V n,int part,double u=0.,double v=0.,double sign=0.){
    auto id=g.Point(p*.001,n.GetSafeNormal(),{.5+.5*sign,.5,.5},0.);
    g.B.SetInstanceUV(id,{p.X*.001,p.Z*.001},0);
    g.B.SetInstanceUV(id,{double(kind*16+part),v},1);
    g.B.SetInstanceUV(id,{u,p.Y*.001},2);
    return id;
 };
 auto quad=[&](I a,I b,I c,I d){g.Tri(a,b,c);g.Tri(a,c,d);};
 // C1 shape-preserving Hermite interpolation avoids the corners of a lathe.
 auto sample=[&](const double* y,double x){
    int i=0;
    while(i<17&&x>Station[i+1])++i;
    auto slope=[&](int j){return (y[j+1]-y[j])/(Station[j+1]-Station[j]);};
    auto deriv=[&](int j){
       if(!j||j==18)return slope(j==0?0:17);
       double l=slope(j-1),r=slope(j);
       return l*r<=0.?0.:2.*l*r/(l+r);
    };
    const double span=Station[i+1]-Station[i],f=FMath::Clamp((x-Station[i])/span,0.,1.);
    return FMath::Lerp(y[i],y[i+1],f*f*(3.-2.*f))+span*f*(1.-f)*((1.-f)*deriv(i)-f*deriv(i+1));
 };
 auto bulge=[&](double x,double z){
    const double orbit=FMath::Square((x-sp.EyeX)/sp.Eye)+FMath::Square((z-sp.EyeZ)/sp.Eye);
    double cover=x-sp.Cheek-.00215*z*z-.11*z;
    return 1.-.105*FMath::Exp(-orbit*.78)+.037*FMath::Exp(-FMath::Square((orbit-1.5)*1.6))
            +.061*FMath::Exp(-FMath::Square((cover-16.)/25.))-.039*FMath::Exp(-FMath::Square(cover/9.));
 };
 auto surface=[&](double x,double z,double side){
    const double top=sample(sp.Top,x),under=sample(sp.Keel,x);
    double c=(2.*z+under-top)/(top+under);
    double w=sample(sp.Breadth,x)*FMath::Sqrt(FMath::Max(.0001,1.-c*c));
    return V(x,side*w*(1.+.088*c-.19*c*c)*bulge(x,z),z);
 };
 auto normal=[&](double x,double z,double side){
    V dx=surface(x+.6,z,side)-surface(x-.6,z,side),dz=surface(x,z+.6,side)-surface(x,z-.6,side);
    return ((dz^dx)*side).GetSafeNormal();
 };
 constexpr int Sides=20;
 I hoop[2][Sides];
 for(int i=0;i<=36;i++){
    const double x=FMath::Lerp(Station[i/2],Station[FMath::Min(18,i/2+1)],.5*(i%2));
    const double t=sample(sp.Top,x),k=sample(sp.Keel,x);
    for(int j=0;j<Sides;j++){
       double a=2.*PI*j/Sides,c=FMath::Cos(a),side=j<Sides/2?1.:-1.;
       const double z=.5*(t-k+(t+k)*c);
       V p=surface(x,z,side),n=normal(x,z,side);
       if(j==0||j==Sides/2){
          p.Y=0.;
          const double* curve=j==0?sp.Top:sp.Keel;
          n=V(sample(curve,x-1.)-sample(curve,x+1.),0.,c*2.).GetSafeNormal();
       }
       hoop[i%2][j]=vertex(p,n,0,c);
    }
    if(i)for(int j=0;j<Sides;j++){
       int h=(j+1)%Sides;
       auto* last=hoop[(i+1)%2];auto* curr=hoop[i%2];
       quad(last[j],last[h],curr[h],curr[j]);
    }
    if(i==0||i==36)for(int j=1;j<Sides-1;j++)g.Tri(hoop[0][0],hoop[0][j],hoop[0][j+1]);
 }
 // Model the fin web as a bowed sheet between articulated rays. The thin
 // ridges run out from the sockets, splay toward the edge and end in scallops.
 auto fan=[&](int part,int rays,double side,auto point){
    const bool thin=part==1||part==3||part==6||kind>=3;
    g.Group=thin?web:solid;
    I prev[4];
    int count=rays*2;
    for(int i=0;i<=count;i++){
       const double u=double(i)/count;
       I row[4];
       for(int j=0;j<=3;j++){
          const double v=j/3.;
          V p=point(u,v);
          if(i%2){
             p=FMath::Lerp(p,point(u,0.),.033*v*v*v);
             p.Y-=1.18*v;
          }
          V du=point(FMath::Min(u+.002,1.),v)-point(FMath::Max(u-.002,0.),v);
          V dv=point(u,FMath::Min(v+.002,1.))-point(u,FMath::Max(v-.002,0.));
          V n=(du^dv).GetSafeNormal();
          if(n.Y*(side==0.?1.:side)<0.)n=-n;
          if(n.IsNearlyZero())n=V::RightVector;
          row[j]=vertex(p,n,part,u,v,side);
          if(i&&j)quad(prev[j-1],prev[j],row[j],row[j-1]);
       }
       for(int j=0;j<4;j++)prev[j]=row[j];
    }
    g.Group=solid;
 };
 fan(1,18,0.,[&](double u,double v){
    double r=u*2.-1.,a=FMath::Abs(r),f=sp.Fork;
    double x=-506.+f*(1.-FMath::Pow(a,1.13))*175.+(1.-f)*a*a*25.+8.*FMath::Pow(a,12.);
    double w=FMath::Lerp(sp.Top[0]*.84,sp.Tip,v);
    double notch=kind==5?38.*FMath::Pow(a,12.):0.;
    return V(FMath::Lerp(-318.,x-notch,v)-8.*FMath::Sin(v*PI),5.*v*FMath::Sin(5.*r+.42),
       w*r*(r>0.?1.03:.97)+v*notch*r);
 });
 for(double face:{1.,-1.}){
    const bool upper=face>0.;
    const bool high=kind<3;
    const double* contour=upper?sp.Top:sp.Keel;
    const double front=kind>=7?(upper?sp.Turret:-89.):upper?sp.Turret:kind<2?52.:kind==2?79.:-39.;
    const double rear=kind>=7?(upper?-68.:-205.):kind==6?-144.:kind==5?-209.:kind==3&&!upper?-244.:-272.;
    fan(upper?2:5,high?24:16,0.,[&](double u,double v){
       const double x=FMath::Lerp(front,rear,u);
       const double base=sample(contour,x),a=FMath::Max(0.,FMath::Sin(PI*u));
       double tipX=x-49.*FMath::Pow(a,.7)-15.*u;
       double h=base+(upper?58.:36.)*(.44+.75*FMath::Exp(-FMath::Square(6.*(u-.26))))*FMath::Pow(a,.47);
       if(kind==0){
          // Deep posterior lobes with rounded outer corners and a straight
          // trailing margin. Pigment continues from the flank into the web.
          const double edge=upper?286.:245.;
          const double factor=upper?1.19:1.;
          h=base+(edge-base)*FMath::Min(1.,FMath::Pow(a,.58)*factor);
          h+=upper?20.*FMath::Sin((u-.33)*3.):-9.;
          h+=u*u*(upper?42.:23.);
          tipX=x-(upper?98.:103.)*FMath::Pow(u,.84)-31.*a+46.*FMath::Pow(u,12.);
       }else if(kind==1){
          h=base+FMath::Pow(a,.52)*(upper?102.+65.*FMath::Exp(-FMath::Square(7.*(u-.13))):96.);
          tipX=x-99.*FMath::Pow(u,.8)-45.*a+55.*FMath::Pow(u,10.);
       }else if(kind==2){
          h=base+(upper?69.:56.)*FMath::Pow(a,.66);
          tipX=x-86.*FMath::Pow(a,.65)-18.*u;
       }else if(kind==3){
          h=base+FMath::Pow(a,.56)*((upper?33.:24.)+43.*FMath::Exp(-FMath::Square((u-.18)*10.)));
       }else if(kind>=7){
          tipX=x-63.*FMath::Pow(a,.69)-25.*u;
          h=base+FMath::Pow(a,.40)*((upper?89.:63.)*(1.-.74*u)+16.*FMath::Sin(PI*u));
       }else if(kind==5){
          h=base+FMath::Pow(a,.61)*((upper?52.:60.)+FMath::Exp(-FMath::Square((u-.19)*18.))*(upper?73.:15.));
       }
       return V(FMath::Lerp(x,tipX,v)+4.*a*FMath::Sin(PI*v),4.1*v*FMath::Sin(u*8.7),
          face*FMath::Lerp(base*.76,h,v));
    });
 }
 if(kind==1){
    // Sample along the length of the trailing spine, including its arched
    // root. The swept filament tapers continuously, even in profile.
    I band[2][4];
    for(int i=0;i<=24;i++){
       double t=i/24.,a=1.-t,w=72.*a*a*a+16.*a+4.;
       for(int j=0;j<4;j++){
          double u=j/3.;
          V p(134.-228.*t-362.*t*t-w*u,24.*FMath::Sin(4.2*t)*t+2.*FMath::Sin(u*PI),
             311.+512.*t-323.*t*t+42.*FMath::Sin(t*4.2)-u*w*.87);
          band[i%2][j]=vertex(p,V(-.05,1.,.28*u),7,u,t);
          if(i&&j)quad(band[(i+1)%2][j-1],band[(i+1)%2][j],band[i%2][j],band[i%2][j-1]);
       }
    }
 }
 if(kind==6||kind==8)fan(2,6,0.,[&](double u,double t){
    double x=-192.-54.*u;
    return V(x-t*22.,0.,sample(sp.Top,x)*.81+t*(16.+18.*FMath::Sin(u*PI)));
 });
 for(double side:{-1.,1.}){
    const bool reef=kind<3;
    fan(3,13,side,[&](double u,double v){
       const double x=sp.FinX-17.*u+4.*FMath::Sin(PI*u),h=sample(sp.Keel,x);
       double z=FMath::Lerp(.032,-.197,u)*h;
       V root=surface(x,z,side);
       const double arc=FMath::Sin(PI*u);
       double reach=(reef?186.:142.)+25.*arc-97.*u;
       if(kind==3||kind==4)reach=(187.-115.*u+18.*arc);
       else if(reef)reach=reach*.86;
       return root+V(-v*reach,side*(-6.+v*(47.+13.*arc)+17.*FMath::Sin(PI*v)),
            v*((reef?2.:18.)-u*(reef?101.:69.)-26.*arc)+15.*FMath::Sin(PI*v));
    });
    fan(6,6,side,[&](double u,double v){
       double x=sp.FinX-(reef?7.:45.)-35.*u;
       V root=surface(x,-.87*sample(sp.Keel,x),side);
       const double reach=(kind<2?162.:103.)*(1.-.38*u);
       return root+V(-reach*v,side*(.5+16.*v),-v*(kind<2?137.-76.*u:64.-35.*u));
    });
    // A curved opercular plate with a rolled rim. Preserve continuity of
    // the lateral pattern; only the edge lifts away from the branchial slit.
    I last[5];
    for(int i=0;i<=14;i++){
       double u=i/14.,arc=FMath::Sin(PI*u);
       double z=FMath::Lerp(-.78*sample(sp.Keel,sp.Cheek),.60*sample(sp.Top,sp.Cheek),u);
       I row[5];
       for(int j=0;j<=4;j++){
          double t=.25*j,x=sp.Cheek+.00215*z*z+.11*z+(1.-t)*(4.+55.*arc)-5.;
          V p=surface(x,z,side);
          p.Y+=side*(arc*(.29+5.8*t*t+1.6*FMath::Sin(PI*t))-1.4);
          V n=normal(x,z,side)+V(-.18*t*t,0.,.062*(u*2.-1.));
          row[j]=vertex(p,n,9,u,t,side);
          if(i&&j)quad(last[j-1],last[j],row[j],row[j-1]);
       }
       for(int j=0;j<5;j++)last[j]=row[j];
    }
    // A single domed cornea, sunken orbital fold and fleshy rim. Polar UVs
    // put the pupil beneath the moving corneal reflection, with no decal.
    constexpr int A=16;
    constexpr double breadth[]={1.29,1.12,.94,.78,.53,.016};
    constexpr double rise[]={-.09,.098,.159,.314,.426,.531};
    I bands[2][A];
    for(int j=0;j<6;j++){
       for(int k=0;k<A;k++){
          double a=2.*PI*k/A,u=FMath::Cos(a)*breadth[j],v=FMath::Sin(a)*breadth[j];
          double x=sp.EyeX+u*sp.Eye*1.06,z=sp.EyeZ+v*sp.Eye;
          V p=surface(x,z,side);
          p.Y+=side*sp.Eye*(.82*rise[j]);
          V n=normal(sp.EyeX,sp.EyeZ,side)+V(.52*u,0.,.59*v);
          bands[j%2][k]=vertex(p,n,4,u,v,side);
       }
       if(j)for(int k=0;k<A;k++){
          int b=(k+1)%A;
          auto* inner=bands[j%2];auto* outer=bands[(j+1)%2];
          quad(outer[k],outer[b],inner[b],inner[k]);
       }
    }
    for(int k=1;k<A-1;k++)g.Tri(bands[1][0],bands[1][k],bands[1][k+1]);
    // Slightly projecting upper and lower lips instead of a painted smile.
    const double reach=kind==8?136.:kind==7?54.:kind==0?23.:kind==6?154.:kind<3?38.:82.;
    for(double jaw:{-1.,1.})for(int i=0;i<=9;i++){
       double t=i/9.,x=496.-reach*t;
       double end=(sp.Top[18]-sp.Keel[18])*.5;
       double z=FMath::Lerp(end,end+(kind==0?-2.:kind==2?2.:kind<3?-6.:kind==6?-38.:-20.),t);
       I row[4];
       for(int j=0;j<4;j++){
          double b=j/3.;
          V p=surface(x,z+jaw*(.68+b*(kind==0?4.:6.5))*(1.-.7*t),side);
          p.Y+=side*(.36+2.5*FMath::Sin(b*PI))*(1.-.6*t);
          p.X+=FMath::Square(1.-t)*(4.+(jaw>0.?0.:1.))*FMath::Sin(.29+2.4*b);
          row[j]=vertex(p,V(.49,side,jaw*(b-.5)),8,t,b,side);
          if(i&&j)quad(last[j-1],last[j],row[j],row[j-1]);
       }
       for(int j=0;j<4;j++)last[j]=row[j];
    }
 }
 g.Save(FString::Printf(TEXT("Fry_%02d"),kind));
}
