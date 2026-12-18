// Petals, veined leaves and bracts share a local 0..1 length. UV1 is
// independent of global position so wind cannot slide the veins off a leaf.
static int BakeSouthFlowers(){
 using V=FVector;
 using I=FVertexInstanceID;
 constexpr double tau=2.*UE_DOUBLE_PI;
 const V up(0,0,1);
 const V flowers[]={{.934,.697,.592},{.99,.79,.654},{1.,.869,.69},
                     {.997,.902,.787},{1.,.951,.887},{.956,.966,.915}};
 TArray<UStaticMesh*> shapes;
 for(int type=0;type<6;type++){
    FRandomStream rng(81224+type*971);
    auto r=[&](double a,double b){return double(rng.FRandRange(a,b));};
    auto dir=[](double a){return V(FMath::Cos(a),FMath::Sin(a),0.);};
    Body m;
    m.B.SetNumUVLayers(2);
    auto pt=[&](V p,V n,V c,double kind=0.,double u=0.,double v=0.){
       auto id=m.Point(p,n.GetSafeNormal(1.e-10,up),c,kind);
       m.B.SetInstanceUV(id,FVector2D(u,v),1);return id;
    };
    auto quad=[&](I a,I b,I c,I d){m.Tri(a,c,b);m.Tri(a,d,c);};
    auto stalk=[&](V a,V b,double base,double tip,V c0,V c1,int seg,double kind){
       V d=(b-a).GetSafeNormal();
       V x=(d^(FMath::Abs(d.Z)<.7?up:V::ForwardVector)).GetSafeNormal();
       V y=d^x;
       I last0,last1;
       for(int i=0;i<=seg;i++){
          double q=i*tau/seg;
          V n=x*FMath::Cos(q)+y*FMath::Sin(q);
          I a0=pt(a+n*base,n,c0,kind,0.,i/double(seg));
          I a1=pt(b+n*tip,n,c1,kind,1.,i/double(seg));
          if(i)quad(last0,a0,a1,last1);
          last0=a0;last1=a1;
       }
    };
    // Spindle-shaped pollen heads and the padded domed receptacle.
    auto oval=[&](V p,V axis,double len,double rad,V c,int ring,int steps,double kind){
       auto x=(axis^(FMath::Abs(axis.Z)<.8?up:V::ForwardVector)).GetSafeNormal();
       auto y=axis^x;
       TArray<I> ids;
       for(int t=0;t<=steps;t++)for(int i=0;i<=ring;i++){
          const double a=tau*i/ring,b=UE_DOUBLE_PI*((t+.065)/(steps+.13)-.5);
          const auto n=(x*FMath::Cos(a)+y*FMath::Sin(a))*FMath::Cos(b);
          const auto pole=axis*FMath::Sin(b);
          int idx=ids.Add(pt(p+n*rad+pole*len,n*len+pole*rad,c*(.79+.21*FMath::Sin(b)+.09*FMath::Cos(a*4.)),kind,t/double(steps),i/double(ring)));
          if(i&&t)quad(ids[idx-ring-2],ids[idx-ring-1],ids[idx],ids[idx-1]);
       }
    };
    // Folded lanceolate blade with a raised central vein, recurve and split tips.
    auto leaf=[&](V p,V f,double span,double z,double arc,double width,V colour,int count,double kind){
       const auto side=up^f;
       const double bend=r(-.1,.13),twist=r(-.61,.57),saw=r(.02,.10);
       I last[3];
       for(int i=0;i<=count;i++){
          double u=i/double(count),a=FMath::Sin(UE_DOUBLE_PI*u);
          V center=p+f*(span*u*(.43+.57*u))+up*(z*u+arc*a)+side*span*bend*u*u;
          V normal=(up*span*(.43+1.14*u)-f*(z+arc*UE_DOUBLE_PI*FMath::Cos(UE_DOUBLE_PI*u))).GetSafeNormal();
          V axis=(side+normal*(twist*u)).GetSafeNormal();
          normal=(normal-side*(twist*u)).GetSafeNormal();
          const double w=width*(.032+.959*FMath::Pow(FMath::Max(.0,a),kind==1.?.83:.54))*(1.+saw*FMath::Sin(21.*u));
          I row[3];
          for(int j=0;j<3;j++){
             V c=colour*(.49+.57*u+.16*(j==1));
             row[j]=pt(center+axis*(w*(j-1))+normal*((j==1?.23:0.)*w),normal+axis*((j-1)*.38),c,kind,u,j-1.);
             if(j&&i)quad(last[j-1],row[j-1],row[j],last[j]);
          }
          for(int j=0;j<3;j++)last[j]=row[j];
       }
    };
    const V green(.282,.418,.093);
    for(int j=0;j<136;++j){
       const V root=dir(r(0,tau))*FMath::Sqrt(r(.03,12.2))-up*.235;
       const double angle=r(0,tau);
       const double height=r(.73,1.61);
       const V tint=V(.384,.499,.117)*r(.54,1.21);
       leaf(root,dir(angle),r(.16,.86),height,r(.034,.175),r(.018,.046),tint,3,1.);
       if(j%4)continue;
       for(int i=0;i<3;i++)leaf(root,dir(angle+2.337*i),r(.16,.63),height*r(.51,.89),.161,r(.022,.037),tint*.84,3,1.);
       if(j%12)continue;
       V end=root+up*(height+.26)+dir(angle)*.34;
       stalk(root,end,.009,.005,green*.6,green*1.4,3,1.);
       for(int i=0;i<7;i++){
          V axis=(up+dir(angle+2.4*i)*.4).GetSafeNormal();
          V p=end+up*.041*i;
          oval(p+axis*.059,axis,.081,.016,V(.726,.651,.315),4,2,3.);
       }
    }
    const bool poppy=type<2,lily=type==2||type==3;
    const int count=poppy?5:lily?6:type==4?8:12;
    const int nFlowers=type==5?39:lily?32:36;
    for(int j=0;j<nFlowers;++j){
       const double yaw=j*2.399963+r(-.43,.43);
       V root=dir(yaw)*FMath::Sqrt((j+r(.026,.96))*11.3/nFlowers)-up*.197;
       const double h=r(1.49,2.74)+(lily?.26:0.)-(type==5?.28:0.);
       const V offset=dir(yaw+.64)*r(.16,.531);
       const bool bud=j%8==5;
       const double size=r(.319,.462)*(lily?1.12:type==5?.76:1.);
       const V N=(up+dir(yaw)*r(.118,bud?1.43:.79)).GetSafeNormal();
       const V U=(N^dir(yaw+.376)).GetSafeNormal(),W=N^U;
       auto rot=[&](double a){return U*FMath::Cos(a)+W*FMath::Sin(a);};
       auto stem=[&](double u){return root+up*h*u+offset*u*u+dir(yaw+1.28)*(.072*FMath::Sin(UE_DOUBLE_PI*u));};
       const V centre=stem(1.);
       const V tint=flowers[type]*r(.871,1.042);
       const V greens=green*r(.61,1.03);
       const V gold=poppy?V(.503,.241,.064):lily?V(.761,.412,.084):V(.857,.531,.121);
       for(int i=0;i<4;i++){
          double a=i*.25,b=a+.25;
          stalk(stem(a),stem(b),.023-.008*a,.023-.008*b,greens*(.49+.48*a),greens*(.49+.48*b),6,4.);
          double u=.195+.166*i;
          leaf(stem(u),dir(yaw+2.4*i),r(.344,.67),r(.15,.42),r(.081,.277),r(.058,lily?.105:.152),greens*r(.841,1.15),6,1.);
       }
       const V base=centre-N*.058;
       oval(centre,N,size*.118,size*.163,greens*.86,8,4,4.);
       for(int i=0;i<5;i++){
          V radial=rot(yaw+tau*i/5.);
          leaf(base,radial.GetSafeNormal2D(),size*.34,size*.164,.019,.033,greens*1.06,4,4.);
       }
       if(bud){
          oval(centre+N*.32*size,N,.439*size,.227*size,greens*1.113,9,5,1.);
          oval(centre+N*.617*size,N,.267*size,.17*size,tint*.966,9,4,2.);
          continue;
       }
       oval(centre+N*.147*size,N,.132*size,.199*size,gold,11,5,3.);
       const double opened=r(.07,poppy?.48:.28);
       for(int k=0;k<count;k++){
          const double a=yaw+tau*k/count+r(-.047,.047);
          V span=rot(a),side=N^span;
          const double amp=r(.74,1.116);
          const double width=(poppy?.591:lily?(k%2?.32:.41):type==4?.292:.199)*r(.873,1.044);
          const double slope=(k%2?.056:-.027)+r(-.094,.089)+opened;
          const double shift=r(-.097,.093);
          const double tip=r(-.104,.08);
          const double phase=r(0.,tau);
          const V coral=tint*r(.946,1.048);
          // Pack surface samples towards the lip. The final few millimetres
          // turn back over the main surface, particularly in the lilies.
          const int nu=poppy?14:13,nv=poppy?10:lily?8:6;
          auto surface=[&](double u,double v){
             const double arch=FMath::Max(.001,FMath::Sin(u*UE_DOUBLE_PI));
             const double profile=poppy?.049+FMath::Pow(arch,.43)*(.36+.897*u):
                lily?.025+FMath::Pow(arch,.796)*(.73+.43*u):.031+FMath::Pow(arch,.42)*(.46+.87*u);
             const double edge=FMath::Abs(v);
             const double ribs=FMath::Sin(10.*v+u*3.1+phase);
             const double scallop=(poppy?.023:.013)*FMath::Sin(8.3*v+phase);
             const double split=(poppy||lily?0.:.048)*FMath::Exp(-v*v*49.);
             const double reach=.09+amp*u+FMath::Pow(u,5.)*(scallop-split-.057*v*v-.014*FMath::Cos(v*3.6));
             const double inside=u*.31+FMath::Sin(UE_DOUBLE_PI*u)*.085;
             const double turn=lily?.479:poppy?.16:.359;
             double rise=.064+inside+u*slope-turn*u*u*u*u+tip*u*u;
             rise+=width*profile*(v*v*(lily?.192:.31)+.146*v*FMath::Sin(3.5*u+phase)+.054*ribs*edge);
             const double pleat=(poppy?.027:lily?.014:.009);
             rise+=pleat*u*u*FMath::Sin(7.*v+phase+u*2.84)*(.5+edge)
                   -FMath::Pow(u,7.)*(lily?.081:.042)*(1.-.436*v*v);
             double sweep=profile*v*width+shift*u*u+.035*FMath::Sin(4.*u+phase)*u;
             return centre+size*(span*reach+side*sweep+N*rise);
          };
          I prev[11];
          for(int u0=0;u0<=nu;u0++){
             const double eta=u0/double(nu);
             const double u=.43*eta+.285*(1.-FMath::Cos(UE_DOUBLE_PI*eta));
             I row[11];
             for(int v0=0;v0<=nv;v0++){
                const double v=2.*v0/nv-1.;
                const auto dorsum=surface(FMath::Min(1.,u+.009),v)-surface(FMath::Max(0.,u-.009),v);
                const auto transverse=surface(u,v+.011)-surface(u,v-.011);
                const V normal=(dorsum^transverse).GetSafeNormal(1.e-9,N);
                V colour=FMath::Lerp(coral*V(.557,.411,.247),coral,FMath::SmoothStep(.02,.65,u));
                colour*=.93+.048*v*v+.044*FMath::Sin(5.*u+phase);
                row[v0]=pt(surface(u,v),normal,colour,2.,u,v);
                if(u0&&v0)quad(prev[v0-1],row[v0-1],row[v0],prev[v0]);
             }
             for(int j0=0;j0<=nv;j0++)prev[j0]=row[j0];
          }
       }
       const int filaments=lily?6:poppy?18:12;
       for(int i=0;i<filaments;i++){
          double a=i*2.399963;
          const V ray=rot(a);
          const V axis=(N+ray*r(.189,.649)).GetSafeNormal();
          const V ca=centre+size*(.101*ray+N*.128);
          const V cb=ca+axis*size*r(lily?.422:.08,lily?.69:.241);
          stalk(ca,cb,size*.013,.009*size,gold,flowers[3],4,3.);
          const V tipAxis=(ray*.61+N).GetSafeNormal();
          oval(cb,tipAxis,size*(lily?.083:.043),size*(lily?.028:.023),lily?V(.554,.275,.076):gold*r(.912,1.15),5,3,3.);
       }
       if(lily){
          const V head=centre+N*(size*.58);
          stalk(centre,head,size*.032,size*.016,greens,V(.941,.852,.436),6,3.);
          oval(head,N,.056*size,.046*size,V(.853,.782,.313),7,3,3.);
       }
    }
    UE_LOG(LogTemp,Display,TEXT("ISLE_FLOWER_BAKE variant=%d flowers=%d triangles=%d"),type,nFlowers,m.Data.Triangles().Num());
    m.Save(FString::Printf(TEXT("LQWildflower_%02d"),type),true,&shapes,true);
 }
 Body::Flush(shapes);
 UE_LOG(LogTemp,Display,TEXT("LQ_FLOWER_BUILT variants=6 blossoms=211"));
 return 0;
}

// Beyond individual stamens the silhouette of a whole tuft carries the colour.
// A low triangle count allows a very wide continuous layer of these same flowers.
static int BakeFlowerBanks(){
 const FVector up(0,0,1);
 const FVector colours[]={{.946,.659,.581},{.984,.753,.646},{.982,.848,.684},
                          {1.,.899,.759},{1.,.935,.849},{.953,.956,.897}};
 TArray<UStaticMesh*> shapes;
 for(int type=0;type<6;++type){
    FRandomStream rand(567740+type*373);
    auto r=[&](float a,float b){return double(rand.FRandRange(a,b));};
    auto dir=[](double a){return FVector(FMath::Cos(a),FMath::Sin(a),0.);};
    Body m;
    for(int j=0;j<46;++j){
       const double a=r(0,6.284),s=r(.76,1.35);
       const FVector v=dir(a),w=up^v;
       const FVector base=v*FMath::Sqrt(r(.12,51.))-.20*up;
       const FVector crown=base+s*(up*(1.91+r(-.19,.49))+.43*v);
       const FVector tint=colours[type]*r(.8,1.16);
       const FVector n=(up-.36*v).GetSafeNormal();
       // The stem and leaf silhouettes still carry mass when the bloom
       // is just over one pixel. Each flower has its own asymmetric plane.
       const auto green=FVector(.133,.238,.043)*r(.697,1.213);
       const double breadth=r(.068,.123)*s;
       const FVector elbow=.61*crown+.39*base-.127*v;
       auto a0=m.Point(base-breadth*w,n,green*.16,1.);
       auto a1=m.Point(base+breadth*w,n,green*.21,1.);
       auto a2=m.Point(crown,n,green*1.04,1.);
       m.Tri(a0,a2,a1);
       auto mainStem=m.Point(elbow,n,green*.68,1.);
       for(double sign:{-1.,1.}){
          const FVector f=dir(a+sign*r(.73,1.207));
          const FVector reach=elbow+s*(f*r(.46,.89)+up*r(.073,.472));
          const FVector root=elbow+(reach-elbow)*.38;
          auto i=m.Point(root+sign*w*.226,(n-.23*f).GetSafeNormal(),green,1.);
          auto b=m.Point(reach,(n-.31*f).GetSafeNormal(),green*1.21,1.);
          auto c=m.Point(root-sign*w*.203,(n-.33*f).GetSafeNormal(),green*.85,1.);
          m.Tri(mainStem,i,b);m.Tri(mainStem,b,c);
       }
       const double rad=s*r(.673,.893)*(type==5?.894:1.);
       const FVector axis=(up+v*r(-.189,.681)).GetSafeNormal();
       const FVector fwd=(w^axis).GetSafeNormal();
       int petals=type<2?5:type<4?6:type==4?7:9;
       if(j%9==1)petals=4;
       const bool bud=(j%13==5);
       auto center=m.Point(crown-axis*.026,axis,tint*.582,2.);
       for(int i=0;i<petals;i++){
          const double pitch=2.*UE_DOUBLE_PI/petals;
          const double t=i*pitch+a+r(-.043,.043);
          const FVector radial=fwd*FMath::Cos(t)+w*FMath::Sin(t);
          const auto cross=axis^radial;
          const double lean=bud?.85:r(.07,.421);
          const FVector tip=crown+rad*(radial*(bud?.39:r(.891,1.15))+axis*lean);
          const FVector along=tip-crown;
          const FVector side=cross*(rad*(bud?.17:.684)*FMath::Sin(.7*pitch));
          const auto inside=(axis-radial*lean).GetSafeNormal();
          auto b=m.Point(crown+.71*along+side+.106*axis,inside,tint*.962,2.);
          auto c=m.Point(tip,(inside+.17*radial).GetSafeNormal(),tint*1.058,2.);
          auto d=m.Point(crown+.652*along-side+.087*axis,inside,tint,2.);
          m.Tri(center,c,b);m.Tri(center,d,c);
       }
       const FVector pollen(.618,.293,.057);
       auto core=m.Point(crown+(.139*rad+.041)*axis,axis,pollen,3.);
       auto a3=m.Point(crown+.23*rad*fwd+.034*axis,axis,pollen,3.);
       auto a4=m.Point(crown+.22*rad*w+.034*axis,axis,pollen,3.);
       auto a5=m.Point(crown-.23*rad*fwd+.034*axis,axis,pollen,3.);
       auto a6=m.Point(crown-.22*rad*w+.034*axis,axis,pollen,3.);
       m.Tri(core,a4,a3);m.Tri(core,a5,a4);m.Tri(core,a6,a5);m.Tri(core,a3,a6);
    }
    m.Save(FString::Printf(TEXT("LQMeadowBank_%02d"),type),true,&shapes,true);
 }
 Body::Flush(shapes);
 UE_LOG(LogTemp,Display,TEXT("BANK_FLOWERS_BUILT kinds=6 florets=46"));
 return 0;
}

// Render the relief of a whole colony at ranges where the individual heads
// occupy less than a pixel. Every mesh is three-dimensional, never camera-facing.
static int BakePetalHorizon(){
 const FVector up(0,0,1);
 const FVector flowers[]={{.968,.764,.633},{.996,.817,.659},{.992,.892,.722},
                          {1.,.908,.794},{1.,.954,.867},{.987,.962,.91}};
 TArray<UStaticMesh*> shapes;
 for(int type=0;type<6;type++){
    FRandomStream rng(11984+157*type);
    Body m;
    auto random=[&](double a,double b){return double(rng.FRandRange(a,b));};
    auto dir=[](double a){return FVector(FMath::Cos(a),FMath::Sin(a),0.);};
    for(int patch=0;patch<6;patch++){
       const double phase=patch*2.39996+type*.9;
       const FVector hub=dir(phase)*random(1.8,8.5);
       const double h=random(1.38,2.04);
       const FVector turf(.184,.331,.047);
       // Twin-sided seed plumes around the perimeter of a colony.
       for(int n=0;n<14;n++){
          const double heading=phase+random(-3.1,3.1);
          const auto lateral=dir(heading);
          const auto perp=up^lateral;
          const FVector stem=hub+lateral*random(.66,4.78)-up*.45;
          const FVector front=stem+up*(.49+h*random(.81,1.18))+lateral*.43;
          const FVector norm=(up-lateral*.34).GetSafeNormal();
          const double radius=random(.43,1.16);
          auto a=m.Point(stem-perp*radius,norm,turf*.55);
          auto b=m.Point(stem+perp*radius,norm,turf*.56);
          auto c=m.Point(front,norm,turf*random(.91,1.42));
          m.Tri(a,c,b);
          if(n%5==0)continue;
          // From the air these caps read as clustered blooms, from the
          // meadow a scalloped fore-edge, lit through the foliage model.
          const double size=random(.751,1.371);
          const FVector tilt=dir(heading-.78);
          const FVector side=up^tilt;
          const FVector tint=flowers[type]*random(.79,1.056);
          const auto middle=m.Point(front-up*.17,up,tint*.69);
          auto point=[&](double u,double v,double f){
             auto n0=(up+tilt*(u*.29)+side*(v*.33)).GetSafeNormal();
             return m.Point(front+size*(tilt*u+side*v+up*f),n0,tint*random(.84,1.11));
          };
          auto p0=point(1.,0.,.18),p1=point(.32,.91,.27),p2=point(-.96,.49,.06);
          auto p3=point(-.61,-.73,.25),p4=point(.48,-.86,.03);
          m.Tri(middle,p1,p0);m.Tri(middle,p2,p1);m.Tri(middle,p3,p2);
          m.Tri(middle,p4,p3);m.Tri(middle,p0,p4);
       }
    }
    m.Save(FString::Printf(TEXT("LQHorizon_%02d"),type),true,&shapes,true);
 }
 Body::Flush(shapes);
 UE_LOG(LogTemp,Display,TEXT("ISLE_MESH_READY petals=6 florets=66 blades=84 tris=414"));
 return 0;
}
