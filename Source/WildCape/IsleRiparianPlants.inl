// All dimensions are local metres. UV0 stores tissue and wind leverage,
// UV1 follows growth. The small angular bins below are not view-facing cards.
struct FIslandPlant{
 using V=FVector;
 using I=FVertexInstanceID;
 static constexpr double Tau=2.*UE_DOUBLE_PI;
 Body B;
 FRandomStream Rand;
 V Up{0.,0.,1.};
 int variety;
 double height=1.;
 FIslandPlant(int k,int seed):Rand(seed+947*k),variety(k){B.B.SetNumUVLayers(2);}
 double r(double a=0.,double b=1.){return Rand.FRandRange(a,b);}
 V dir(double yaw)const{return {FMath::Cos(yaw),FMath::Sin(yaw),0.};}
 I vertex(V p,V n,V c,double material,double u,double v,double flex=-1.){
    auto a=B.Point(p,n.GetSafeNormal(1.e-12,Up),c,material);
    B.B.SetInstanceUV(a,{material,flex<0.?FMath::Clamp(p.Z/height,0.,1.):flex},0);
    B.B.SetInstanceUV(a,{u,v},1);
    return a;
 }
 void patch(I a,I b,I c,I d){
    B.Tri(a,c,b);B.Tri(a,d,c);
 }
 void face(TArray<I>& grid,int stride,I id,bool draw){
    int k=grid.Add(id);
    if(draw)patch(grid[k-stride-1],grid[k-stride],id,grid[k-1]);
 }
 // Cap the ends of thin branches. Smooth rolled ribs carry an independent
 // colour field so the dark weathered side remains coherent between rings.
 void pipe(V a,V b,double ra,double rb,V ca,V cb,int sides=6,int tissue=1,bool close=false){
    V f=(b-a).GetSafeNormal(1.e-10,Up);
    V x=(f^(FMath::Abs(f.Z)<.8?Up:V::ForwardVector)).GetSafeNormal();
    V y=f^x;
    TArray<I> v;
    const double taper=(ra-rb)/FMath::Max(.001,(b-a).Size());
    for(int i=0;i<=sides;i++){
       const double az=i*Tau/sides;
       V n=x*FMath::Cos(az)+y*FMath::Sin(az),smooth=n+f*taper;
       face(v,2,vertex(a+n*ra,smooth,ca,tissue,i/double(sides),0.),false);
       face(v,2,vertex(b+n*rb,smooth,cb,tissue,i/double(sides),1.),i!=0);
    }
    if(close){
       auto id=vertex(b+f*.04*rb,f,cb*1.21,tissue,.5,.5);
       for(int i=0;i<sides;i++)B.Tri(v[i*2+1],id,v[i*2+3]);
    }
 }
 template<class F> void rod(F path,double radius,double endRadius,V base,V tip,int steps=8,int sides=10,int tissue=1,double lobes=0.){
    TArray<I> ids;
    V x;
    const double seed=r(0.,Tau);
    for(int j=0;j<=steps;++j){
       double u=j/double(steps);
       V p=path(u);
       V f=(path(FMath::Min(1.,u+.003))-path(FMath::Max(0.,u-.003))).GetSafeNormal(1.e-10,Up);
       if(!j)x=(f^(FMath::Abs(f.Z)<.8?Up:V::ForwardVector)).GetSafeNormal();
       else x=(x-f*(x|f)).GetSafeNormal();
       V y=f^x;
       double width=FMath::Lerp(radius,endRadius,FMath::Pow(u,.78));
       V c=FMath::Lerp(base,tip,u);
       for(int i=0;i<=sides;i++){
          double az=Tau*i/sides;
          V n=x*FMath::Cos(az)+y*FMath::Sin(az);
          double trough=.46+.29*FMath::Sin(5.*az+seed+1.2*u)+.15*FMath::Cos(7.*az+u*5.2)+.07*FMath::Sin(13.*az+2.1*seed-2.1*u);
          double age=lobes*FMath::Exp(-7.6*u);
          double w=width*(1.+age*FMath::Square(trough)+.096*(trough-.5));
          V normal=n+f*(.066+.32*age*trough);
          face(ids,sides+1,vertex(p+n*w,normal,c*(.87+.19*trough),tissue,i/double(sides),u),i&&j);
       }
    }
 }
 void bud(V p,V axis,double w,double len,V c,int tissue=4,int n=7,int rings=5){
    V x=(axis^(FMath::Abs(axis.Z)<.7?Up:V::ForwardVector)).GetSafeNormal(),y=axis^x;
    TArray<I> v;
    for(int i=0;i<=n;i++)for(int j=0;j<=rings;j++){
       double a=Tau*i/n,q=(j+.024)/(rings+.048),b=UE_DOUBLE_PI*(q-.5);
       V radial=(x*FMath::Cos(a)+y*FMath::Sin(a))*FMath::Cos(b);
       V pole=axis*FMath::Sin(b);
       face(v,rings+1,vertex(p+radial*w+pole*len,radial*len+pole*w,c*(.61+.39*q),tissue,q,i/double(n)),i&&j);
    }
 }
 // Taper and crease of a linear, lanceolate or ovate blade.
 void blade(V root,V spread,V curl,V side,double breadth,V tone,int sections=5,int type=2,double edge=.18,double taper=.68){
    const double phase=r(-.35,.35);
    TArray<I> v;
    for(int j=0;j<=sections;j++){
       double u=j/double(sections);
       double swell=FMath::Max(0.,FMath::Sin(u*UE_DOUBLE_PI));
       const double width=breadth*(.014+.98*FMath::Pow(swell,taper))*(1.+.05*FMath::Sin(u*27.+phase*11.));
       V p=root+u*spread+curl*(u*u)+side*(phase*breadth*swell);
       V f=(spread+curl*(2.*u)).GetSafeNormal();
       V back=(f^side).GetSafeNormal(1.e-10,Up);
       if(back.Z<-.11)back=-back;
       V n=(back+side*(phase*u*1.22)).GetSafeNormal();
       V lat=(side-back*(phase*u*1.22)).GetSafeNormal();
       for(int k=-1;k<=1;k++){
          V colour=tone*(.56+.46*FMath::Sqrt(u)+.071*(1-FMath::Abs(k)));
          face(v,3,vertex(p+width*(lat*k+n*(k?0.:edge)),n+lat*(k*edge*1.34),colour,type,u,k),j&&k!=-1);
       }
    }
 }
 // Narrow leaves remain individually curved even when a branch bears thousands.
 void spray(V a,V reach,V side,double width,V c,int t=2){
    const V n=(reach^side).GetSafeNormal(1.e-10,Up);
    const V N=n.Z<0.?-n:n;
    const auto m=a+reach*.52+Up*(.093*reach.Size());
    auto x=vertex(a,N,c*.59,t,0,0);
    auto y=vertex(m-side*width,N-.43*side,c*.84,t,.48,-1.);
    auto z=vertex(m+side*width,N+.43*side,c,t,.48,1.);
    auto mid=vertex(m+N*width*.27,N,c*.94,t,.51,0);
    auto tip=vertex(a+reach,N+reach.GetSafeNormal()*.227,c*1.08,t,1,0);
    B.Tri(x,mid,y);B.Tri(x,z,mid);B.Tri(y,mid,tip);B.Tri(mid,z,tip);
 }
 void Save(const TCHAR* tag,TArray<UStaticMesh*>& meshes){
    FString key=FString::Printf(TEXT("Habitat_%s_%02d"),tag,variety);
    UE_LOG(LogTemp,Display,TEXT("ISLE_PLANT key=%s vertices=%d triangles=%d"),*key,B.Data.Vertices().Num(),B.Data.Triangles().Num());
    B.Save(key,true,&meshes,true);
 }
 void Tussock(){
    height=1.12;
    const bool straw=variety==1;
    for(int i=0;i<74;i++){
       V foot=dir(r(0,Tau))*FMath::Sqrt(r(.01,31.))-Up*.18;
       double vigor=r(.53,1.06);
       V c=(straw?V(.419,.478,.174):V(.309,.419,.104))*r(.59,1.217);
       for(int k=0;k<9;k++){
          V f=dir(k*2.39996+r(-.21,.21));
          double len=vigor*r(.67,1.16),a=r(.13,.53);
          V start=foot+f*r(.03,.146);
          blade(start,Up*len+f*.061,f*(len*a)-Up*(len*a*.293),Up^f,r(.014,.039),c*r(.672,1.25),3,5,.28,.47);
       }
       if(r()>(straw?.87:.304))continue;
       V f=dir(r(0,Tau)),tip=foot+Up*r(.8,1.35)+f*.237;
       pipe(foot,tip,.008,.004,c*.57,c*1.19,3,5);
       V head=(Up+f*r(.27,.59)).GetSafeNormal();
       V gold=V(.697,.618,.357)*r(.73,1.18);
       for(int t=0;t<5;t++){
          auto side=dir(t*2.4);
          spray(tip+head*(.029*t),head*.128+side*.061,Up^side,.019,gold,4);
       }
    }
 }
 void Reeds(){
    const bool rush=variety==1,flag=variety==2;
    height=flag?3.37:5.16;
    for(int k=0;k<(flag?22:49);k++){
       V p=dir(r(0,Tau))*FMath::Sqrt(r(.08,33.))-Up*.72;
       V f=dir(k*2.4),g=(Up^f);
       double h=height*r(.68,1.16),lean=r(.07,.31);
       auto cane=[&](double u){return p+(Up+f*(lean*u))*h*u;};
       V leaf=(flag?V(.274,.421,.165):rush?V(.341,.438,.103):V(.475,.513,.217))*r(.649,1.21);
       rod(cane,.028,.012,leaf*.54,leaf*1.07,4,5,5);
       for(int m=0;m<7;m++){
          double a=2.39996*m+r(-.51,.28),q=r(.03,flag?.28:.49);
          V d=dir(a);
          const double length=h*r(.37,.78);
          blade(cane(q),Up*length+d*.07,d*(length*r(.14,.44))-Up*(r(.06,.54)*length),Up^d,
                r(.053,flag?.153:.089),leaf*r(.85,1.15),7,5,.27,.77);
       }
       const V tip=cane(1.),axis=(Up+f*(lean*1.79)).GetSafeNormal();
       if(rush){
          bud(tip,axis,r(.072,.11),r(.31,.51),V(.381,.231,.128),4,10,9);
          pipe(tip+axis*.24,tip+axis*.63,.021,.011,V(.591,.491,.26),V(.754,.69,.385),5,4);
       }else if(flag){
          for(int j=0;j<6;j++){
             auto d=dir(j*Tau/6.+k*.13);
             auto c=j%2?V(.773,.717,.842):V(.692,.614,.811);
             blade(tip,d*(j%2?.34:.21)+Up*.52,Up*(j%2?-.639:-.091)+d*.086,Up^d,r(.14,.196),c,8,6,-.17,.53);
          }
          bud(tip+axis*.104,axis,.057,.14,V(.897,.679,.204),4);
       }else{
          const V tawny=V(.761,.682,.463)*r(.74,1.187);
          for(int j=0;j<11;j++){
             V d=dir(j*2.4);
             V a=tip+axis*(j*.057),b=a+d*((14-j)*.024)+axis*r(.014,.27);
             pipe(a,b,.014,.005,tawny*.66,tawny,3,4);
             for(int i=0;i<6;i++){
                V sway=dir(2.4*i+j);
                spray(FMath::Lerp(a,b,.21+.148*i),axis*r(.097,.22)+sway*.087,Up^sway,.039,tawny*r(.786,1.13),4);
             }
          }
       }
    }
 }
 void Lilies(){
    height=1.28;
    const int count=variety?16:25;
    for(int k=0;k<count;k++){
       const double phase=k*2.39996+r(-.46,.29),rad=r(.58,1.42)*(variety?1.22:.93);
       const double gap=variety?.042:.21;
       V root=dir(phase)*FMath::Sqrt((k+.67)/count)*6.62+Up*r(.031,.106);
       V shade=(variety?V(.247,.427,.232):V(.314,.469,.123))*r(.623,1.18);
       TArray<I> v;
       const double lift=r(.05,variety?.235:.098);
       const double skew=r(-.057,.061);
       for(int i=0;i<=5;i++)for(int j=0;j<=38;j++){
          double u=.006+.994*i/5.,a=phase+gap+(Tau-2.*gap)*j/38.;
          V d=dir(a);
          double fluting=.051*FMath::Cos(9.*a+k)+.03*FMath::Sin(16.*a+2.*k)+.064*FMath::Cos(3.*a+3.);
          double width=rad*u*(1.+.11*FMath::Sin(a+phase)+u*fluting);
          double z=u*(lift*u+skew*d.Y+.318*fluting);
          V p=root+d*width+Up*z;
          V n=Up-d*((lift*u*2.+.48*fluting)/rad);
          V c=shade*(.739+.31*u+.039*FMath::Sin(17.*a));
          face(v,39,vertex(p,n,c,7,u,a/Tau,0.),i&&j);
       }
       pipe(root-Up*1.36,root,.034,.025,shade*.57,shade,5,2);
       if(k%6!=1)continue;
       V offset=dir(phase+1.22)*(.78*rad);
       V cap=root+offset+Up*(variety?r(.47,.99):r(.137,.29));
       pipe(root+offset-Up*1.67,cap,.027,.022,shade*.48,shade,7,2);
       bud(cap+Up*.112,Up,.151,.14,V(.916,.653,.093),4,11,6);
       for(int i=0;i<23;i++){
          auto d=dir(phase+i*2.39996);
          const double age=i/23.,reach=.544-.348*age;
          auto col=(variety?V(.978,.661,.674):V(.994,.945,.793))*r(.95,1.05);
          blade(cap+d*.036,d*reach+Up*(.172+.337*age),d*(.061-.17*age)+Up*.214,Up^d,.171-.049*age,col,7,6,-.33,.69);
       }
    }
 }
 void Frond(){
    const bool broad=variety==2;
    height=broad?7.81:variety?5.4:2.11;
    for(int j=0;j<(broad?8:4);j++){
       V base=dir(j*2.3999)*height*r(.06,.68)-Up*.26;
       V hue=(broad?V(.162,.343,.087):variety?V(.268,.451,.109):V(.399,.544,.138))*r(.71,1.23);
       if(broad){
          for(int i=0;i<8;i++){
             const double alpha=i*2.39996+j;
             V f=dir(alpha),side=Up^f;
             double h=height*r(.49,1.07);
             auto stalk=[&](double u){return base+h*(Up*u*(1.-u*.19)+f*(.16*u+.23*u*u));};
             rod(stalk,.133,.057,hue*.61,hue,6,7,5);
             V joint=stalk(1.),n=(Up+f*r(.34,1.16)).GetSafeNormal();
             V length=side^n;
             V colour=hue*r(.68,1.12);
             TArray<I> v;
             for(int j0=0;j0<=34;j0++)for(int k=0;k<=9;k++){
                double t=k/9.,a=-2.71+5.42*j0/34.;
                double q=FMath::Cos(a),w=FMath::Sin(a);
                double breadth=(.61+.322*q-.13*FMath::Cos(2.*a)+.095*FMath::Cos(4.*a)+.041*FMath::Sin(a*11.+j));
                V p=length*(q*.77)+side*(w*.67);
                double wave=.037*FMath::Sin(a*9.+t*3.+i)+.025*FMath::Sin(17.*a-.44*i);
                V point=joint+h*t*(breadth*.59*p+n*(.036+.077*FMath::Sin(t*UE_DOUBLE_PI)+wave)-Up*(.149*t*t));
                V normal=n-p*(.13+.54*wave-.76*t);
                face(v,10,vertex(point,normal,colour*(.68+.31*t+.15*FMath::Cos(9.*a)*t),7,t,a/Tau),j0&&k);
             }
          }
          continue;
       }
       for(int k=0;k<14;k++){
          const double alpha=k*2.39996+j*.67;
          V f=dir(alpha),side=Up^f;
          double rad=height*r(.51,1.052),z=height*r(.36,1.16),arc=height*r(.15,.53);
          auto spine=[&](double u){return base+f*(rad*u*u)+Up*(z*u+arc*FMath::Sin(u*UE_DOUBLE_PI));};
          rod(spine,height*.009,height*.002,hue*.578,hue*1.17,8,4,2);
          V c=hue*r(.71,1.31);
          for(int m=0;m<19;m++)for(int hand:{-1,1}){
             const double u=.153+.84*(m+(hand<0?.31:0.))/19.;
             double w=height*.184*(.35+.65*FMath::Sin(u*UE_DOUBLE_PI))*r(.83,1.068);
             V root=spine(u),axis=(spine(u+.01)-root).GetSafeNormal();
             V d=(side*hand+axis*(.42+.45*u)).GetSafeNormal();
             V back=(axis^side).GetSafeNormal();
             V tip=d*w+back*w*(.083+u*.19);
             blade(root,tip,axis*.17*w-Up*.12*w,(back^d).GetSafeNormal(),w*.174,c*(.713+.311*u),4,2,.17,.91);
          }
       }
    }
 }
 void Moss(){
    height=1.74;
    for(int j=0;j<58;j++){
       auto root=dir(2.4*j)*FMath::Sqrt(r(.04,6.78))-Up*.11;
       V c=V(.309,.418,.134)*r(.58,1.18);
       for(int k=0;k<12;k++){
          const V d=dir(k*2.4+j);
          auto h=r(.26,.871);
          blade(root,Up*h+d*.062,d*h*r(.16,.79)-Up*h*.31,Up^d,h*.147,c*r(.79,1.21),6,2,.19,.56);
       }
       if(j%3==1){
          const V d=dir(j*2.4);
          auto stem=[&](double u){return root+Up*(1.37*u-.39*u*u*u)+d*.37*u*u;};
          rod(stem,.022,.013,c,c*.64,7,6,1);
          for(int k=0;k<9;k++){
             auto f=dir(k*2.4+j);
             V p=stem(.514+k*.054)+f*.042;
             for(int i=0;i<5;i++){
                V dirPetal=dir(i*Tau/5.+k);
                blade(p,dirPetal*.098+Up*.071,f*.039,Up^dirPetal,.066,V(.941,.754,.701),5,6,-.26,.71);
             }
             bud(p+Up*.076,Up,.028,.032,V(1.,.717,.36),4);
          }
       }
    }
 }
};
static int BakeWetlandPlants(){
 TArray<UStaticMesh*> output;
 auto group=[&](const TCHAR* name,int n,int seed,void(FIslandPlant::*shape)()){
    for(int k=0;k<n;k++){
       FIslandPlant plant(k,seed);
       (plant.*shape)();plant.Save(name,output);
    }
    Body::Flush(output);CollectGarbage(RF_NoFlags);
 };
 group(TEXT("Quill"),2,443,&FIslandPlant::Tussock);
 group(TEXT("Reeds"),3,1755,&FIslandPlant::Reeds);
 group(TEXT("Lotus"),2,4423,&FIslandPlant::Lilies);
 group(TEXT("Fern"),3,6112,&FIslandPlant::Frond);
 group(TEXT("Primula"),1,4402,&FIslandPlant::Moss);
 UE_LOG(LogTemp,Display,TEXT("ISLE_MESH_READY botanics=11"));return 0;
}
