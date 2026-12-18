// Branch sections and folded leaves. The same vertex tags drive wind
// weight and subsurface response on the blades and flowering stems.
void GroundFlora(int kind){
 Body g;FRandomStream seq(252114+kind*4581);
 auto r=[&](double a,double b){return double(seq.FRandRange(a,b));};
 const FVector up(0,0,1);
 auto radial=[](double a){return FVector(FMath::Cos(a),FMath::Sin(a),0);};
 auto stick=[&](FVector a,FVector b,double width,double tip,FVector tint,double f,double l){
    FVector v,w;
    (b-a).GetSafeNormal().FindBestAxisVectors(v,w);
    FVertexInstanceID o,p;
    for(int j=0;j<=4;j++){
       FVector n=v*FMath::Cos(.5*PI*j)+w*FMath::Sin(.5*PI*j);
       auto i=g.Point(a+n*width,n,tint*.69,f);
       auto k=g.Point(b+n*tip,n,tint,l);
       if(j){g.Tri(o,p,k);g.Tri(o,k,i);}
       o=i;p=k;
    }
 };
 auto lamina=[&](FVector a,FVector dir,FVector half,FVector tint,double f,double bend){
    auto n=(up+dir.GetSafeNormal()*.39).GetSafeNormal();
    auto s=half.GetSafeNormal()*.26;
    FVector m=a+dir*.43+up*bend;
    auto i=g.Point(a,n,tint*.41,f);
    auto b=g.Point(m-half,(n-s).GetSafeNormal(),tint*.93,f+.09);
    auto c=g.Point(m+half,(n+s).GetSafeNormal(),tint,f+.09);
    auto j=g.Point(a+dir,n,tint*1.21,f+.22);
    auto mid=g.Point(m+up*(half.Size()*.43),n,tint*1.08,f+.09);
    g.Tri(i,b,mid);g.Tri(i,mid,c);g.Tri(b,j,mid);g.Tri(mid,j,c);
 };
 const FVector stem(.119,.165,.035),bark(.087,.043,.023);
 if(kind<2){ // Arching sword ferns, old and young rosettes.
   for(int i=0;i<(kind==0?14:9);i++){
     const FVector d=radial(i*2.4+r(-.29,.29)),s=d^up;
     const double len=r(.46,.89),h=r(.57,.91);
     const double arc=kind==0?.68:.33;
     auto point=[&](double t){return d*(len*t*t)+up*(h*t*(1.31-arc*t*t)-.088);};
     FVector hue=(kind==0?FVector(.057,.147,.019):FVector(.14,.214,.028))*r(.62,1.18);
     for(int j=0;j<15;j++){
        double u=j/15.,v=u+1./15.;
        stick(point(u),point(v),.0085-.005*u,.0085-.005*v,stem,u,v);
        if(j<3)continue;
        for(int k:{-1,1}){
          auto a=point(u+(k+1)*.014);
          auto along=(point(v)-point(u)).GetSafeNormal();
          double extent=(.038+.119*FMath::Sin((u-.15)*PI))*r(.8,1.16);
          lamina(a,(s*k+along*(.31+.38*u))*extent+up*.021,along*(.011+.018*u),hue*r(.81,1.11),u,.018);
        }
     }
   }
 }else if(kind==2||kind==3){ // Bent sedge and small ears of straw.
   for(int j=0;j<112;j++){
     FVector d=radial(2.4*j+r(-.3,.3)),v=d^up;
     const double spread=r(.02,.48);
     FVector a=d*spread-up*.091;
     const double length=r(.43,1.01)*(1.-spread*.81);
     FVector w=FVector(.14,.05,0)+d*r(.09,.41);
     auto at=[&](double u){return a+up*(length*u*(1.25-.36*u*u))+w*(u*u);};
     auto color=(kind==2?FVector(.115,.176,.041):FVector(.32,.244,.083))*r(.53,1.37);
     FVertexInstanceID l,h;
     for(int m=0;m<=4;m++){
        const double u=m*.25;
        auto p=at(u),half=v*(.0142*(1.-u)+.001);
        auto n=(up*.83+d*.41+v*.17).GetSafeNormal();
        auto i=g.Point(p-half,n,color*(.26+u),u*2.35),k=g.Point(p+half,n,color*(.26+u),u*2.35);
        if(m){g.Tri(l,h,i);g.Tri(i,h,k);}
        l=i;h=k;
     }
     if(j%9==0){
        auto head=at(1.)+up*.18+w*.23;
        stick(at(1.),head,.003,.0018,color,2.35,2.76);
        for(int k=0;k<8;k++){
          FVector f=radial(k*2.4);
          lamina(head-up*(.067-.008*k),f*.014+up*.045,(up^f)*.006,FVector(.59,.407,.153),2.76,.0);
        }
     }
   }
 }else if(kind<6){ // Heath flowers and cream umbels.
   const bool heather=kind==4;
   for(int j=0;j<24;j++){
     FVector d=radial(j*2.4),base=d*r(.06,.38)-up*.089;
     FVector shoot=d*r(.05,.24)+up*r(.29,heather?.62:.79);
     stick(base,base+shoot,.006,.002,stem,0,1.5);
     for(int k=1;k<12;k++){
       double u=k*.069;auto q=radial(2.41*k+j);
       lamina(base+shoot*u,q*.069+up*.065,(up^q)*.021,stem*r(.54,1.15),u*1.5,.009);
     }
     if(j%4==2)continue;
     FVector color=(heather?FVector(.49,.115,.217):FVector(.87,.69,.384))*r(.61,1.02);
     for(int k=0;k<9;k++){
       FVector d1=radial(k*2.4),step=(heather?up*.012:d1*.0065);
       FVector p=base+shoot+step*(k-4);
       if(!heather)p+=d1*.025;
       lamina(p,d1*.019+up*.018,(up^d1)*.015,color,1.5,.003);
       lamina(p,(d1^up)*.019+up*.017,d1*.012,color*1.14,1.5,.004);
     }
   }
 }else{ // Multi-stemmed scrub with wind-pruned tips.
   const bool lee=kind==6;
   const FVector hue=lee?FVector(.027,.094,.041):FVector(.133,.153,.026);
   for(int j=0;j<23;j++){
      FVector d=radial(j*2.4+r(-.31,.31)),base=d*r(0,.26)-up*.21;
      FVector tip=d*r(.47,1.12)+up*r(.52,lee?1.93:1.36)+FVector(.38,.05,0);
      FVector joint=base+d*.18+up*r(.28,.71);
      stick(base,joint,.033,.018,bark,0,.32);stick(joint,tip,.019,.006,bark,.32,1.19);
      for(int k=1;k<=7;k++){
        FVector origin=FMath::Lerp(joint,tip,k*.141);
        FVector v=radial(k*2.32+j);
        FVector small=v*r(.19,.45)+up*r(.052,.429);
        stick(origin,origin+small,.009,.002,bark,k*.17,1.36);
        for(int t=1;t<=13;t++){
           FVector leaf=radial(t*2.41+k);
           lamina(origin+small*(t*.074),leaf*r(.095,.183)+up*r(-.034,.089),(up^leaf)*r(.036,.062),hue*r(.66,1.49),1.36,.021);
        }
      }
   }
 }
 g.Save(FString::Printf(TEXT("Thicket_%02d"),kind),true);
}
