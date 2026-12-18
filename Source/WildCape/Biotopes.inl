 // Waterbody-specific layers. Positions, masks and colours use world
 // coordinates so neither streaming order nor camera rotation moves a bed.
 void Silts(V p,V& tint,double& type,double blend){
    auto w=BodyAt(p.X,p.Y,p.Z);
    switch(w){
    case WaterBody::Gravel: tint=FMath::Lerp(V(.096,.098,.071),V(.455,.369,.232),blend);break;
    case WaterBody::Lake: tint=FMath::Lerp(V(.097,.146,.074),V(.388,.324,.187),blend);break;
    case WaterBody::Fen: tint=FMath::Lerp(V(.069,.076,.039),V(.325,.219,.111),blend);break;
    case WaterBody::Dip: tint=FMath::Lerp(V(.047,.064,.043),V(.292,.173,.069),blend);break;
    case WaterBody::Firn: tint=FMath::Lerp(V(.128,.222,.239),V(.531,.59,.615),blend);break;
    case WaterBody::Calcite: tint=FMath::Lerp(V(.326,.453,.326),V(.896,.769,.502),blend);break;
    case WaterBody::Kelp: tint=FMath::Lerp(V(.082,.139,.124),V(.509,.447,.281),blend);break;
    case WaterBody::Nursery: tint=FMath::Lerp(V(.147,.288,.199),V(.826,.754,.526),blend);break;
    default:return;
    }
    type=-double(int(w));
 }
 // True curved leaves with a folded midrib, a changing section,
 // independent tip phase and a heavier downstream lean in moving water.
 void Ribbons(V root,double size,double heading,int stems,WaterBody basin){
    const bool swift=basin==WaterBody::Gravel;
    const bool brine=basin==WaterBody::Kelp;
    const bool lagoon=basin==WaterBody::Nursery;
    const V current=Horizontal(heading);
    const V green=brine?V(.303,.234,.041):lagoon?V(.182,.393,.092):swift?V(.194,.319,.043):V(.278,.481,.093);
    const V dark=green*.117;
    for(int leaf=0;leaf<stems;leaf++){
       double theta=leaf*2.4+R(-.2,.2),len=size*R(.58,1.04);
       V outward=Horizontal(theta);
       V base=root+outward*R(.023,.122)-Up*.054;
       const double phase=R(-PI,PI),lean=R(.04,.45);
       const double girth=FMath::Clamp(len*R(.017,.044),.021,.146)*(brine?1.7:1.);
       const V light=green*R(.68,1.24);
       const int n=brine?13:7;
       for(int i=0;i<=n;i++){
          double u=i/double(n),fade=.068+.97*FMath::Pow(FMath::Max(0.,FMath::Sin(u*PI)),.59);
          double curl=phase+u*7.1,w=girth*fade*(1.+.18*FMath::Cos(13.*u+theta));
          V az=Horizontal(heading+theta*.64+u*1.04+.29*FMath::Sin(phase+u*6.5));
          V side=Up^az;
          V p=base+len*u*(Up*(1.-u*(swift?.39:.14)-.32*lean*u*u)+current*((swift?.72:.17)*u+.053*FMath::Sin(curl))+outward*(lean+.087*FMath::Cos(curl)));
          V normal=(az-Up*((swift?.65:.17)+lean)*u).GetSafeNormal();
          for(int j=-1;j<=1;j++){
             V c=FMath::Lerp(dark,light,FMath::Sqrt(u))*(j==0?1.095:.84);
             int v=reef.Point(p+side*(w*j)+normal*(j?0.:w*.31),
                    (normal+side*(.46*j)).GetSafeNormal(),c,20.+(brine?1.:0.),u*u);
             if(j>-1&&i)reef.Strip(v,3);
          }
       }
    }
 }
 // Sorted gravel fans. Rubble bars are much coarser on the upstream lip.
 void Pebbles(V p,double r,int count,double yaw,WaterBody w){
    const bool frost=w==WaterBody::Firn,river=w==WaterBody::Gravel;
    const V f=Horizontal(yaw),side=Up^f;
    V pale=frost?V(.38,.447,.46):V(.46,.384,.283);
    V cool=frost?V(.063,.111,.157):V(.075,.089,.077);
    for(int j=0;j<count;j++){
       const double grad=j?R(.18,1.):0.;
       V d=f*(grad*5.*r)+side*R(-1.5,1.5)*r;
       V q=Place(p.X+d.X,p.Y+d.Y);
       double cap=Surface(q)-q.Z;
       if(cap<.33)continue;
       double s=FMath::Min(cap*.64,r*(j?R(.113,.68)*(1.-.57*grad):1.));
       const V pigment=FMath::Lerp(cool,pale,R())*R(.58,1.1);
       V rad(s*R(1.,1.39),s*R(.56,1.02),s*(river?R(.28,.53):R(.39,.78)));
       if(frost&&j==0)Limestone(q-Up*rad.Z*.21,rad,pigment,6,R(0.,11.),yaw);
       else reef.Ellipse(q+Up*rad.Z*.06,rad,pigment,j?6:10,22.,R(0.,4.),yaw+R(-.72,.72));
    }
 }
 void Snag(V base,double len,double yaw,bool upright){
    V h=Horizontal(yaw),f=Horizontal(yaw+.85);
    V oak(.174,.098,.047),old(.369,.314,.21),root(.078,.057,.027);
    V crown=base+Up*len*(upright?R(.67,.91):R(.06,.23))+h*len*(upright?R(.11,.53):R(.74,1.12));
    V elbow=FMath::Lerp(base,crown,.59)+f*len*.113;
    Stem(base-Up*len*.12,elbow,.084*len,.047*len,root,oak,23.);
    Stem(elbow,crown,.048*len,.021*len,oak,old,23.);
    const int limbs=rng.RandRange(3,10);
    for(int j=0;j<limbs;j++){
       V dir=Horizontal(yaw+j*2.4);
       V toe=base+dir*R(.19,.46)*len;
       toe=Place(toe.X,toe.Y);
       Stem(base+(elbow-base)*.18,toe-Up*.11,len*.046,len*.009,oak,root,23.);
       if(j>=limbs-1||Chance(.14))continue;
       V a=FMath::Lerp(elbow,crown,R(.03,.84));
       V b=a+(dir*R(.113,.316)+Up*R(.04,.17))*len;
       Stem(a,b,len*.021,len*.008,oak,old,23.);
       Stem(b,b+(dir*.103+Up*.134)*len,len*.008,len*.002,oak,old,23.);
    }
 }
 void InlandEcology(WaterBody w){
    const bool cold=w==WaterBody::Firn,swift=w==WaterBody::Gravel;
    const bool warm=w==WaterBody::Calcite,peat=w==WaterBody::Fen||w==WaterBody::Dip;
    const bool brine=w==WaterBody::Kelp,salt=brine||w==WaterBody::Nursery;
    const double angle=swift?(origin.X<0.?1.03:.09):brine?-.83:.69;
    const double patch=Cape::T(origin.X,origin.Y,87.f);
    int clumps=0;
    for(int k=0;k<(cold?54:warm?44:swift?112:84);k++){
       const V p=Spot();
       const double level=Surface(p),depthHere=level-p.Z;
       if(depthHere<(warm?.29:.74)||depthHere>(salt?54.:78.)||(!salt&&level<1.))continue;
       double yaw=angle,force=.27;
       if(swift)Cape::LQ::Upland::Current(p.X,p.Y,yaw,force);
       const double bar=Cape::T(p.X+.32*p.Y,p.Y,14.5f)+.38*patch;
       const double fern=Cape::T(p.X,p.Y,8.5f)+.36*bar-(swift?.59*force:0.);
       if(warm){
          if(bar>.14&&Chance(.28)){
             const double d=R(.09,.43);
             reef.Ellipse(p,V(d,d*1.17,.48*d),V(.69,.614,.385)*R(.79,1.1),8,22.,R(),R(-.9,.8));
          }
          continue;
       }
       if((swift&&bar>-.32)||(cold&&bar>-.06)||(bar>.17&&Chance(.33))){
          const double r=R(.14,.36)+FMath::Square(R())*(cold?1.19:swift?.66+.482*force:1.02);
          Pebbles(p,r,swift?rng.RandRange(3,7):3,yaw,w);
       }
       if(cold)continue;
       if(depthHere<=(brine?32.:peat?19.:swift?37.:46.)&&fern>(swift?.089:-.031)&&clumps<(brine?12:26)){
          const double h=brine?R(5.7,15.9):swift?R(1.23,2.64):peat?R(1.9,4.1):salt?R(.51,1.94):R(1.71,4.41);
          const double size=FMath::Min(depthHere*.79,h);
          if(size<.64)continue;
          ++clumps;
          const int n=brine?2:rng.RandRange(2,4);
          for(int k2=0;k2<n;k2++){
             V q=Place(p.X+R(-1.53,1.27),p.Y+R(-1.28,1.19));
             const double clear=Surface(q)-q.Z;
             if(clear>1.02)Ribbons(q,FMath::Min(clear*.81,size*R(.41,1.1)),yaw+R(-.35,.36),rng.RandRange(4,7),w);
          }
       }
       if(!salt&&!swift&&bar<-.13&&Chance(peat?.087:.059)&&depthHere>3.9&&depthHere<57.)
          Snag(p,FMath::Min(depthHere*.88,R(3.4,peat?10.5:15.6)),R(0.,6.28),Chance(.19));
       if(peat&&fern>-.07&&depthHere<16.&&Chance(.34)){
          for(int q=0;q<7;q++){
             V b=Place(p.X+R(-1.5,1.5),p.Y+R(-1.,1.));
             if(Surface(b)-b.Z>.27)reef.Ellipse(b+Up*.036,V(.163,.066,.019),V(.34,.223,.047)*R(.37,1.),6,23.,R(),R(0.,6.28));
          }
       }
       if(reef.P.Num()>27000)break;
    }
 }
 void Tributaries(WaterBody basin){
    if(basin==WaterBody::Calcite||basin==WaterBody::Firn||Chance(.16))return;
    if(basin==WaterBody::Lake&&origin.X> -1130.&&origin.X< -310.&&origin.Y> -581.&&origin.Y<379.){
       const V p=Spot();
       const double axis=-846.+.148*p.Y+19.*FMath::Sin(.021*p.Y-2.07)+14.*FMath::Sin(.011*p.Y+.47);
       const double branchY=-93.+.081*(p.X+777.)+13.*FMath::Sin(p.X*.029);
       const bool mainChannel=FMath::Abs(p.X-axis)<27.;
       const bool sideChannel=p.X> -841.&&FMath::Abs(p.Y-branchY)<16.;
       if((mainChannel||sideChannel)&&Surface(p)-p.Z>112.&&Chance(.59)){
          const double dz=R(8.6,26.7);
          const bool small=Chance(.66);
          School(p+Up*dz,small?7:8,small?rng.RandRange(29,64):rng.RandRange(6,15),
              small?R(.41,.59):R(.94,1.38),sideChannel?.13:1.371);
          return;
       }
    }
    for(int t=0;t<(basin==WaterBody::Lake?2:1);t++){
       for(int k=0;k<9;k++){
          const V p=Spot();
          const double level=Surface(p),d=level-p.Z;
          if(level<=0.||d<4.93||d>104.)continue;
          const bool small=Chance(basin==WaterBody::Gravel?.54:.72);
          double z=level-R(2.37,FMath::Min(.79*d,small?9.7:28.));
          if(t&&d>13.)z=p.Z+R(3.,FMath::Min(.67*d,14.));
          double facing=.0,current=.0;
          Cape::LQ::Upland::Current(p.X,p.Y,facing,current);
          if(current>.73&&d<7.)continue;
          School({p.X,p.Y,z},small?7:8,small?rng.RandRange(14,45):rng.RandRange(4,11),
                 small?R(.267,.391):R(.57,.87),basin==WaterBody::Gravel?facing+R(2.76,3.69):100.);
          if(bodies)break;
       }
    }
 }
