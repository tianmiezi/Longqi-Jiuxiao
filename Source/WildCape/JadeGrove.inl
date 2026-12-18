// A stand consists of mixed-age curved culms with visible nodes and
// alternating branchlets. Geometry is authored in the same units as trees.
struct FJadeGrove:FAlpinePlant{
 FJadeGrove():FAlpinePlant(0){R.Initialize(204169);}
 void Make(){
    for(int k=0;k<8;k++){
       V b=ray(k*2.4)*r(.24,1.95),dir=ray(k*2.4+r(-.6,.6));
       double h=r(9.,18.),rho=r(.062,.111);
       auto P=[&](double f){return b+Up*h*f+dir*(.124*h*f*f+.16*f);};
       V col=V(.058,.102,.028)*r(.69,1.36);
       twig(P(-.17),P(.001),rho,rho,col,6,.0,3);
       for(int j=0;j<32;j++){
          double f=j/32.,rr=rho*(1.-.928*f*f);
          V a=P(f),q=P(f+1./32.);
          twig(a,q,rr,rr*.982,col,6,.18*f,3);
          twig(a,a+(q-a)*.089,rr*1.12,rr*1.19,col*1.65,6,.18*f,3);
          if(j<13||r(0,1)<.16)continue;
          V d=ray(j*2.41+k*1.643);
          double len=(2.13-1.48*f)*r(.87,1.87);
          V tip=a+(d+Up*r(.15,.63))*len;
          twig(a,tip,.021,.005,col,4,.32*f,3);
          for(int shoot=0;shoot<7;shoot++){
             V origin=FMath::Lerp(a,tip,(shoot+.36)/7.);
             V v=(d*.65+ray(j*2.41+shoot*2.4)+Up*r(-.42,.61)).GetSafeNormal();
             V end=origin+v*r(.31,.87);
             twig(origin,end,.006,.002,col,3,.47,3);
             for(int m=0;m<9;m++){
                V leaf=(v*.72+ray(m*2.4+shoot)+Up*r(-1.2,.4)).GetSafeNormal();
                blade(FMath::Lerp(origin,end,(m+.7)/9.),leaf*r(.21,.54),(leaf^Up).GetSafeNormal()*r(.022,.057),Up,V(.056,.136,.016)*r(.57,1.61),1.54,3);
             }
          }
       }
    }
    Archive(TEXT("Plant_East_Bamboo"),TEXT("EasternRawLongqi"));
 }
};
