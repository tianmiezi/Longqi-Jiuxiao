// Five botanical forms. Each mesh has an independent deterministic
// branch graph. The six large specimens also own their root geometry.
struct FEasternTree:FElderPlant {
    int Index,Species,FormId;
    double K=1.,BaseZ=0.;
    V Origin=V::ZeroVector;
    int Pillars=0,Feathers=0,Flowers=0;
    explicit FEasternTree(int number):FElderPlant(number+7),Index(number),Species(number/3),FormId(number%3){
        R.Initialize(80311+Index*25513);
        if(Index<6){
            auto site=SacredSites[Index];
            K=site.Scale;
            BaseZ=Height(site.X,site.Y);
            Origin=V(site.X,site.Y,BaseZ);
        }
    }
    V AtGround(V q,double depth=.6){
        q.Z=Height(Origin.X+q.X,Origin.Y+q.Y)-BaseZ-depth;
        return q;
    }
    // Twisted leaders, elbowed branches and drooping terminal stems.
    struct Curve {
        V a,b,c,d;
        V operator()(double t) const {
            double s=1.-t;
            return a*s*s*s+b*(3.*s*s*t)+c*(3.*s*t*t)+d*t*t*t;
        }
    };
    void axisWood(const Curve& arm,double r0,double r1,int steps,int cross,V c,double ridge=.063){
        Tube(arm,[=](double u){
            return r1+(r0-r1)*(1.-u)*(.968+.037*FMath::Cos(u*12.))*(1.14-.23*FMath::Sqrt(u));
        },steps,cross,c,ridge);
    }
    // A crown consists of interlocking fans of unequal size. Keep open
    // slots below and between the fans to let light reach the scaffold.
    void tuft(V p,V dir,double size,double latitude,bool fig){
        ++Feathers;
        double k=size;
        V side=Up^dir;
        V tip=p+k*(dir*.61+Up*(fig?.32:.18));
        V color=Leaf*r(.68,1.31)*(.84+.36*latitude);
        twig(p,tip,.048*k,.011*k,Bark,4,.12);
        int n=R.RandRange(fig?13:16,fig?20:22);
        for(int i=0;i<n;i++){
            double t=i/double(n);
            double a=i*2.4+latitude*4.;
            V f=ray(a);
            V d=(dir*.49+f*.84+Up*(fig?r(-.72,.65):r(-.23,.57))).GetSafeNormal();
            V v=FMath::Lerp(p,tip,t);
            V norm=(Up*.96+f*.36+side*r(-.38,.38)).GetSafeNormal();
            double len=k*r(.49,1.19);
            V w=(d^norm).GetSafeNormal()*len*r(.19,.331);
            V hue=color*(.61+.56*t)*r(.83,1.28);
            // Offset two shorter, folded sprays on an axis, instead of
            // outlining the entire rosette with one oversized leaf.
            V branch=(d*.62+dir*.38).GetSafeNormal();
            V origin=v+d*(.31*len);
            V drift=ray(a*3.7+latitude*9.41)*.176;
            blade(v,(d+drift)*len*.62,w*.65,norm,hue*.79,1.51+t,fig?8:7);
            blade(origin,(branch-drift+Up*.074)*len*.68,(w*.46+Up*len*.059),norm+drift,hue,1.82+t,fig?8:7);
            if(i%4==1){
                V out=(dir*.68+Up*(fig?-.63:.44)+f*.41).GetSafeNormal();
                blade(v+d*len*.35,out*(len*.48),w*.49,norm,hue*1.23,2.17,fig?8:7);
            }
        }
    }
    void cushion(V center,V dir,double width,bool fig,double high){
        V side=Up^dir;
        int b=R.RandRange(8,12);
        double phase=r(0,6.28);
        for(int j=0;j<b;j++){
            double a=phase+j*2.399963;
            V d=ray(a),e=(d+dir*.28).GetSafeNormal();
            double reach=width*r(.48,1.11);
            V end=center+(dir*.17+d*.91+Up*(fig?r(-.26,.59):r(.04,.31)))*reach;
            Curve c={center,center+d*reach*.56-Up*reach*.125,end-e*.25*reach-Up*reach*.163,end};
            axisWood(c,reach*.036,.018*reach,4,4,Bark,.017);
            for(int h=0;h<6;h++){
                double u=(h+r(.17,.79))/6.;
                V f=(e*.45+ray(a+h*2.45)).GetSafeNormal();
                double len=width*r(.19,.415);
                V at=c(u);
                V q=at+len*(f+Up*(fig?r(-.23,.83):r(.16,.58)));
                twig(at,q,len*.044,len*.012,Bark*.87,4);
                tuft(q,f,len*r(1.12,1.66),high,fig);
            }
        }
    }
    void rootFans(double radius,bool fig){
        int number=fig?29:19;
        for(int j=0;j<number;j++){
            V d=ray(j*2.4+r(-.23,.21)),side=Up^d;
            double len=radius*r(1.55,fig?3.63:2.83),height=radius*r(.74,1.67);
            double curve=r(-.21,.21);
            // Each spurred root independently follows the terrain. The
            // tips sink below the rendered bank even on the seaward side.
            auto foot=[&](double t){
                V p=d*(.34*radius+t*len)+side*len*(curve*t+.053*FMath::Sin(t*6.28));
                double z=AtGround(p,0).Z;
                p.Z=FMath::Lerp(height,z+.12,Ramp(0.,.78,t))+.84*K*FMath::Sin(t*4.)-2.1*Ramp(.83,1.,t);
                return p;
            };
            double w=radius*r(.18,.36);
            Tube(foot,[&](double t){return w*FMath::Pow(1.04-t,.77);},21,13,Bark*r(.81,1.17),.129);
            V at=foot(.69),end=AtGround(at+d*3.+side*len*.32,1.12);
            axisWood({at,at+side*.19*len,end-d*1.12+Up,end},w*.38,.083,7,8,Bark);
        }
    }
    // Long scars and twisting seams that share the sweep of the main bole.
    template<typename Pos,typename Radius>
    void cables(Pos pos,Radius width,int n,double extent,bool fig){
        for(int i=0;i<n;i++){
            double start=r(.0,.24),len=r(.34,.69);
            double a=i*2.4,foot=r(.09,.29)*width(.05);
            auto q=[&](double t){
                double s=(start+t*len)*extent;
                V flank=ray(a+1.53*s+.31*FMath::Sin(s*9.2+a));
                return pos(s)+flank*width(s)*(.91+.089*FMath::Cos(8.*s));
            };
            auto rad=[&](double t){return (.052+.74*FMath::Sin(t*PI))*foot;};
            V color=i%6==0?(fig?V(.075,.096,.03):V(.202,.151,.081)):Bark*r(.54,1.32);
            Tube(q,rad,33,9,color,.127);
        }
    }
    void Pine(){
        Bark=V(.106,.066,.046); Leaf=V(.014,.045,.022);
        double H=K*133.,R0=K*8.6;
        V wind=ray(FormId?2.77+FormId:1.42);
        V lateral=Up^wind;
        auto trunk=[&](double u){
            return Up*(u*H)+K*(wind*(22.*u-16.*FMath::Sin(u*5.72)+4.3*FMath::Sin(u*14.))+
                   lateral*(7.*FMath::Sin(u*6.8)+1.83*FMath::Sin(u*16.)));
        };
        auto rad=[&](double u){return R0*(.059+.94*FMath::Pow(1.-u,.78)+.43*FMath::Exp(-u*20.)+.031*FMath::Sin(u*34.));};
        Tube(trunk,rad,164,104,Bark,.16);
        twig(Up*-5.,trunk(.03),R0*1.2,R0*1.07,Bark*.74,54);
        rootFans(R0,false);cables(trunk,rad,17,.89,false);
        // A strong shoulder below several independent sweeping limbs.
        // Clusters alternate across the silhouette but never form rings.
        int major=FormId==0?19:15;
        for(int j=0;j<major;j++){
            double u=(j+r(.08,.87))/major;
            double z=.157+.789*u;
            double a=j*2.4+1.67+r(-.22,.22)+FormId*.57;
            V d=ray(a),e=Up^d;
            double L=(j==0?76.:r(46.,79.))*K*FMath::Pow(1.-u,.55);
            V origin=trunk(z);
            double skew=r(-.35,.35);
            double rise=K*(5.6+r(1.5,15.)*(1.-u));
            double kink=r(-.19,.13);
            Curve arm={origin,origin+L*(d*.37+e*skew+Up*kink),
              origin+L*(d*.67-e*skew*.4+Up*r(-.11,.17))+Up*(rise*.52),
              origin+d*L+wind*(L*.215)+Up*rise};
            double root=rad(z)*r(.48,.89);
            axisWood(arm,root,K*.47,28,23,Bark,.136);
            // Secondary fork below the pad. Some veteran branches have
            // an exposed silver dead tip between the green masses.
            for(int k=0;k<(FormId?4:5);k++){
                double t=.28+.68*(k+r(.16,.88))/(FormId?4.:5.);
                double sign=k%2?1.:-1.;
                V p=arm(t);
                V spread=(e*sign*r(.52,.93)+d*r(.11,.69)+wind*.27).GetSafeNormal();
                double reach=(r(.17,.38)*L+K*4.5);
                V q=p+spread*reach+Up*(K*r(4.1,11.7)+reach*.18);
                Curve twigArm={p,p+d*(reach*.29)+Up*reach*.43,q-spread*reach*.63-Up*(K*6.1),q};
                axisWood(twigArm,root*(1.-.69*t)*.63,K*.16,12,10,Bark,.082);
                double w=(K*r(9.2,15.6))*(1.02-.31*u);
                cushion(q,spread,w,false,u);
                if(k%3==1){
                    V old=twigArm(.34);
                    V broken=old+(e*sign-d*.24)*reach*.47+Up*K*2.1;
                    axisWood({old,old+e*sign*3.,broken-d*K,broken},root*.174,.07,6,7,V(.181,.134,.088));
                    twig(FMath::Lerp(old,broken,.74),broken+Up*2.2*K,.18*K,.04*K,Bark);
                }
            }
            cushion(arm(1.),d,K*r(9.77,14.51),false,u);
        }
        for(int i=0;i<7;i++){
            V dir=ray(i*2.4);
            V p=trunk(.92+.011*i);
            V q=p+dir*r(5.,14.)*K+Up*r(1.,6.)*K;
            twig(p,q,K*.71,K*.28,Bark,8);
            cushion(q,dir,10.7*K,false,.98);
        }
    }
    void prop(V p,double width,bool land){
        double scale=K,angle=r(0,6.283);
        V drift=ray(angle);
        V low=AtGround(p+drift*width*r(1.36,4.13),1.47);
        double length=p.Z-low.Z;
        if(length<2.*scale)return;
        if(!land)low.Z=FMath::Lerp(low.Z,p.Z,r(.22,.77));
        if(land)Pillars++;
        double phase=r(0.,6.28);
        auto curve=[&](double t){
            double sway=land?FMath::Min(3.64*width,length*.11):width*1.76;
            return FMath::Lerp(p,low,t)+drift*(sway*FMath::Sin(t*PI))+
                ray(t*7.45+phase)*(sway*.53*FMath::Sin(PI*t))+
                ray(t*14.68+phase)*width*.18*FMath::Sin(PI*t);
        };
        auto rad=[&](double t){return width*(land?(.57+.13*FMath::Cos(phase+8.*t)+1.14*FMath::Pow(1.-t,4.)+1.51*FMath::Pow(t,5.)):(1.018-.99*t));};
        Tube(curve,rad,land?22:11,land?11:5,Bark*r(.83,1.22),.107);
        if(land){
            // Fused secondary roots wind around each load-bearing pillar.
            for(int i=0;i<3;i++){
                double a=i*2.0944+r(.0,.41);
                auto strand=[&](double t){return curve(t)+ray(a+t*4.67)*rad(t)*(.98+.68*FMath::Square(FMath::Sin(a+3.*t)));};
                Tube(strand,[&](double t){return width*(.212+.11*FMath::Cos(a+t*7.));},17,5,Bark*.83,.055);
                V v=curve(.91);
                V tip=AtGround(low+ray(a)*width*(4.71+1.32*FMath::Sin(a)),.84);
                axisWood({v,v-Up*width*2.,tip+Up*1.83,tip},width*.66,.18*width,8,7,Bark,.09);
            }
        }
    }
    void Banyan(){
        Bark=V(.147,.116,.086);Leaf=V(.018,.049,.019);
        const double H=K*72.,R0=8.4*K;
        auto bole=[&](double t){return Up*(H*t)+V(K*4.8*FMath::Sin(t*5.6),K*(13.*t+4.*FMath::Sin(7.1*t)),0);};
        auto width=[&](double t){return R0*(.069+.97*FMath::Pow(1.-t,1.39)+.31*FMath::Exp(-17.*t));};
        Tube(bole,width,121,90,Bark,.17);
        twig(Up*-4.,bole(.027),R0*1.19,R0*1.04,Bark,45);
        rootFans(R0,true);cables(bole,width,26,.86,true);
        int arms=FormId?14:21;
        for(int j=0;j<arms;j++){
            double u=(j+r(.18,.91))/arms;
            double a=j*2.39996+FormId*1.18+r(-.087,.172);
            V d=ray(a),side=Up^d;
            V start=bole(.151+.638*u);
            double L=K*r(68.,94.)*FMath::Pow(1.-.815*u,.65);
            double lift=K*(r(17.,27.)-8.*u);
            double kink=r(-.31,.32);
            Curve arm={start,start+(d*.34+side*kink)*L+Up*lift*1.1,
                start+(d*.74-side*kink*.52)*L+Up*lift*.27,start+d*L+Up*lift};
            double thick=R0*r(.43,.75)*(1.-u*.59);
            axisWood(arm,thick,K*.46,28,19,Bark,.145);
            for(int n=0;n<3;n++){
                double f=r(.26,.42)+n*.223;
                if(r(0,1)>.39+.47*u)prop(arm(f),K*r(.63,1.84),true);
                int tassels=R.RandRange(7,16);
                double l=r(.01,.052);
                for(int k=0;k<tassels;k++){
                    V p=arm(f+r(-l,l))+side*r(-.46,.45)*thick*(1.-f);
                    prop(p,K*r(.048,.184),false);
                }
            }
            for(int t=0;t<(FormId?5:7);t++){
                double s=.2+.79*(t+r(.08,.97))/(FormId?5.:7.);
                V p=arm(s);
                V e=(d*r(.31,.64)+side*double(t%2?1:-1)*r(.67,1.26)).GetSafeNormal();
                double len=K*r(8.,22.)*(1.23-.43*u);
                double dz=K*r(9.,22.);
                V q=p+e*len+Up*dz;
                Curve fork={p,p+e*len*.53+Up*dz*.16,q-e*len*.47-Up*dz*.11,q};
                axisWood(fork,thick*.44*(1.-.63*s),K*.18,12,10,Bark,.061);
                if(t%3==0&&u<.55&&r(0,1)<.45)prop(fork(.46),.79*K,true);
                cushion(q,e,K*r(10.5,15.9),true,u);
            }
        }
        for(int j=0;j<9;j++){
            V d=ray(j*2.399);
            V q=bole(.88)+d*r(6.,18.)*K+Up*r(6.2,12.7)*K;
            twig(bole(.82),q,1.2*K,.26*K,Bark,9);
            cushion(q,d,K*14.5,true,.94);
        }
    }
    void dawn(){
        const double h=FormId==0?42.:FormId==1?29.:35.8;
        const double R0=h*(FormId==0?.026:.019);
        Bark=V(.147,.068,.035);
        Leaf=FormId==2?V(.194,.073,.016):V(.047,.117,.036);
        V lean=ray(r(0,6.28))*r(.22,1.68);
        auto pole=[&](double t){
            return Up*h*t+lean*t*t+V(.119*FMath::Sin(t*7.),.086*FMath::Sin(t*14.),0.);
        };
        auto girth=[&](double t){return R0*(1.023-t+.49*FMath::Exp(-18.*t));};
        Tube(pole,girth,46,31,Bark,.139);
        twig(Up*-1.51,pole(.025),1.33*R0,girth(.025),Bark,14);
        for(int i=0;i<14;i++){
            V d=ray(i*2.4);
            V p=Up*R0*r(1.21,3.);
            axisWood({p,p+d*R0*.81,d*R0*1.18,d*R0*r(2.1,3.26)-Up*.83},R0*.52,.06,8,6,Bark);
        }
        int steps=FormId==0?36:29;
        for(int j=0;j<steps;j++){
            double start=FormId==1?.111:FormId==2?.265:.199;
            double u=(j+r(.05,.86))/steps,t=start+(.995-start)*u;
            double angle=2.4*j+r(-.13,.17);
            int whorl=R.RandRange(4,6);
            for(int k=0;k<whorl;k++){
                if(r(0,1)<.092)continue;
                V d=ray(angle+(k+r(-.173,.173))*2.*PI/whorl),s=Up^d;
                V p=pole(t+r(-.009,.009));
                double len=h*r(.121,.206)*FMath::Pow(1.-u,.677);
                double rise=r(-.31,-.025)+u*.44;
                Curve arm={p,p+(d*.43-Up*.05)*len,p+(d*.83+s*r(-.19,.19)+Up*(rise-.26))*len,p+len*(d+Up*rise)};
                axisWood(arm,.028*len+.009,.008,6,5,Bark,.029);
                int pairs=FMath::Clamp(int(3.4*len+4.),6,19);
                for(int m=0;m<pairs;m++){
                    double f=.138+.842*(m+r(.18,.88))/pairs;
                    V at=arm(f);
                    for(double sign:{-1.,1.}){
                        V end=at+FMath::Min(len*.447,1.49)*(d*.43+sign*s*r(.37,.9)+Up*r(-.48,.27))*(1.-.46*f);
                        twig(at,end,.017,.003,Bark,3,.81);
                        int count=R.RandRange(4,7);
                        V hue=Leaf*(.68+.58*u)*r(.81,1.27);
                        for(int a=0;a<count;a++){
                            auto q=FMath::Lerp(at,end,(a+.41)/count);
                            double width=r(.27,.69)*FMath::Min(1.,len*.85);
                            // Opposite lateral shoots on one axis.
                            for(double wing:{-1.,1.}){
                                V v=(s*sign*.44+d*(.19+wing*.62)+Up*r(-.37,.26)).GetSafeNormal();
                                blade(q,v*width,(v^Up).GetSafeNormal()*width*.213,Up+v*.27,hue*r(.83,1.26),1.81,1);
                            }
                        }
                    }
                }
            }
        }
    }
    void fan(V start,V d,double radius,V col){
        V y=(d^Up).GetSafeNormal();
        V n=(y^d).GetSafeNormal();
        V p=start+d*radius*.41;
        auto origin=pt(p,n,col*.69,1.16,9,.1,0);
        auto stalk=pt(start,n,col*.47,.63,9,0,0);
        auto wing=pt(p+y*radius*.055,n,col*.81,1.16,9,.12,.046);
        tri(stalk,origin,wing);
        Id prev=origin;
        double cleft=r(.14,.36);
        for(int j=0;j<=9;j++){
            double u=(j-4.5)/4.5;
            double a=u*1.047;
            double length=radius*r(.96,1.035);
            if(j==4)length*=1.-cleft;
            V f=p+(d*FMath::Cos(a)+y*FMath::Sin(a)+n*(.085*u*u+.037*(j%2)))*length;
            Id tip=pt(f,n+y*(u*.39),col*r(.92,1.21),1.68,9,1,u);
            if(j)tri(origin,prev,tip);
            prev=tip;
        }
    }
    void yulan(V p,double radius,bool bud){
        Flowers++;
        V axis=(Up+ray(r(0,6.28))*r(.06,.46)).GetSafeNormal();
        V s=(axis^V::RightVector).GetSafeNormal(),b=axis^s;
        double turn=r(0,6.28);
        // Three whorls of cupped tepals. A closed bud folds four surfaces
        // towards the same tip. Open flowers have independently rolled lips.
        V blush(.446,.162,.167),ivory(.765,.716,.618);
        V base=p+axis*(.069*radius);
        twig(p-axis*(.043*radius),base,.007,.011,V(.112,.105,.027),4,.52,5);
        if(!bud){
            twig(p,base+axis*(radius*.42),radius*.116,radius*.037,V(.267,.21,.033),6,.81,6);
            for(int j=0;j<8;j++){
                double a=turn+.7854*j;
                V d=s*FMath::Cos(a)+b*FMath::Sin(a);
                blade(base+d*radius*.06,(axis*.235+d*.061)*radius,(axis^d)*radius*.046,d,V(.461,.206,.033),.81,6);
            }
        }
        for(int petal=0;petal<(bud?4:9);petal++){
            double a=turn+petal*2.399963;
            V out=s*FMath::Cos(a)+b*FMath::Sin(a),side=out^axis;
            double t=petal/8.,spread=bud?.042:r(.72,1.034)*(1.14-.65*t);
            double reach=bud?.983:(.731+.613*t+.106*FMath::Sin(3.56*a));
            V c=bud?ivory*.733:ivory*r(.735,1.08);
            const double roll=.09*FMath::Cos(2.11*a);
            Id prev[5];
            for(int j=0;j<5;j++){
                const double u=j*.25;
                const double cup=(j==0||j==4)?0.:FMath::Max(0.,FMath::Sin(UE_DOUBLE_PI*u));
                const double reachOut=spread*(.38*u+.62*u*u)+cup*(bud?.169:.185);
                const double width=bud?.185*cup+.028:.026+.352*FMath::Pow(cup,.66)*(.71+.51*u);
                const double z=u*reach+(bud?.0:.161)*cup;
                const double slope=spread*(.38+1.24*u)+PI*FMath::Cos(PI*u)*(bud?.169:.185);
                V axisN=(out*(reach+(bud?.0:.161)*PI*FMath::Cos(PI*u))-axis*slope).GetSafeNormal();
                Id row[5];
                for(int k=0;k<5;k++){
                    const double f=(k-2)*.5;
                    V q=base+radius*(axis*(z-.113*f*f*cup*u)+out*reachOut+
                        side*(width*f+roll*u*u)-axisN*width*(.36*f*f+.053*FMath::Abs(f)));
                    V n=axisN+side*(f*.79+roll*u);
                    V pigment=FMath::Lerp(blush,c,FMath::Sqrt(u))*(.74+.272*u+.06*FMath::Abs(f));
                    row[k]=pt(q,n,pigment,.78+.27*u,10,u,f);
                    if(j&&k){tri(prev[k-1],prev[k],row[k]);tri(prev[k-1],row[k],row[k-1]);}
                }
                for(int k=0;k<5;k++)prev[k]=row[k];
            }
        }
    }
    void orchard(bool ginkgo){
        double H=ginkgo?(FormId?FormId==1?25.1:21.7:31.4):(FormId?FormId==1?11.1:8.3:13.7);
        Bark=ginkgo?V(.14,.099,.067):V(.157,.136,.122);
        double R0=(ginkgo?.026:.022)*H;
        V lean=ray(r(0.,6.28))*H*r(.018,.094);
        auto trunk=[&](double t){return Up*H*t+lean*t*t+
            V(.027*H*FMath::Sin(7.*t),.013*H*FMath::Sin(13.*t),0.);};
        auto radius=[&](double u){return R0*(1.035-u+.58*FMath::Exp(-u*22.));};
        Tube(trunk,radius,45,19,Bark,ginkgo?.123:.043);
        twig(Up*(-1.22),trunk(.046),R0*1.34,radius(.046),Bark,16);
        for(int i=0;i<10;i++){
            V d=ray(i*2.39);
            twig(Up*.74*R0,d*r(1.73,3.13)*R0-Up*.57,R0*.48,.037,Bark,6);
        }
        int count=ginkgo?34:23;
        V foliage=ginkgo?(FormId==2?V(.177,.21,.031):FormId==1?V(.562,.312,.021):V(.425,.213,.013)):V(.056,.138,.031);
        for(int j=0;j<count;j++){
            double u=(j+r(.21,.97))/count;
            double at=(ginkgo?.243:.139)+(ginkgo?.687:.731)*u;
            double a=j*2.399963+r(-.367,.367);
            V dir=ray(a),side=Up^dir;
            V p=trunk(at);
            double width=(ginkgo?(FormId==1?.267:.344):.411)*H;
            double L=width*r(.65,1.29)*FMath::Pow(1.-u*.936,.52);
            double rise=H*(ginkgo?.34:.327)*r(.63,1.17)*(1.-.6*u);
            V q=p+L*dir+Up*rise;
            Curve arm={p,p+Up*rise*.54+L*(dir*.23+side*r(-.19,.22)),q-Up*rise*.43-dir*(L*.39),q};
            axisWood(arm,R0*r(.42,.79)*(1.-.63*u),.027,12,9,Bark);
            int forks=ginkgo?11:9;
            V leaf=foliage*r(.76,1.28)*(.79+.32*u);
            for(int f=0;f<forks;f++){
                double t=.227+.76*(f+r(.09,.92))/forks;
                V root=arm(t);
                V d=dir*r(.24,.77)+side*(f%2?1.:-1.)*r(.55,.94);
                double extent=(1.-.49*t)*L*r(.39,.79);
                V end=root+d*extent+Up*H*r(.05,.183);
                Curve stick={root,root+extent*d*.63,end-d*extent*.14-Up*(extent*.21),end};
                axisWood(stick,(ginkgo?.081:.047)*(1.04-.59*t),.009,6,5,Bark);
                int sprigs=R.RandRange(ginkgo?10:6,ginkgo?15:10);
                for(int w=0;w<sprigs;w++){
                    double x=.107+.89*(w+r(.19,.88))/sprigs;
                    V start=stick(x);
                    V v=ray(a+w*2.4);
                    double l=H*r(.031,.091);
                    V tip=start+(v*r(.36,.93)+Up*r(.41,.99))*l;
                    auto b=FMath::Lerp(start,tip,.62)+d*.097*l;
                    twig(start,b,ginkgo?.029:.014,.01,Bark,4,.19);
                    twig(b,tip,.009,.004,Bark,4,.45);
                    if(ginkgo){
                        for(int k=0;k<7;k++){
                            V z=ray(a+k*2.4+w);
                            V direction=(z+Up*r(-.78,.39)).GetSafeNormal();
                            V pos=FMath::Lerp(b,tip,(k+.76)/7.);
                            fan(pos,direction,H*r(.007,.0136),leaf*r(.71,1.34));
                            if(k%2==1){
                                V twigTip=pos+z*.23+Up*.052;
                                twig(pos,twigTip,.009,.004,Bark,3,.8);
                                fan(twigTip,direction,H*r(.008,.0141),leaf*1.15);
                            }
                        }
                    }else{
                        double rad=r(.094,.173);
                        yulan(tip,rad,r(0.,1.)<.196);
                        if(w%3!=0){
                            V spur=b+v*.27+Up*.14;
                            twig(b,spur,.009,.005,Bark,4,.67);
                            yulan(spur,rad*.93,r(0.,1.)<.32);
                        }
                        if(r(0.,1.)<(FormId==2?.54:.104))
                            blade(b,v*.18+Up*.082,(Up^v)*.046,Up,leaf,1.28,3);
                    }
                }
            }
        }
    }
    void BakeOrient(){
        if(Species==0)Pine();
        else if(Species==1)Banyan();
        else if(Species==2)dawn();
        else orchard(Species==3);
        double hi=-1.e8,lo=1.e8,wide=0.;
        for(int i=0;i<Points.Num();i+=9){
            lo=FMath::Min(lo,double(Points[i+2]));hi=FMath::Max(hi,double(Points[i+2]));
            wide=FMath::Max(wide,FMath::Sqrt(double(Points[i]*Points[i]+Points[i+1]*Points[i+1])));
        }
        UE_LOG(LogTemp,Display,TEXT("ORIENT_FORM %d crown=%.2f low=%.2f radius=%.2f rootpillars=%d sprays=%d blooms=%d"),Index,hi,lo,wide,Pillars,Feathers,Flowers);
        Archive(EastName(Index),TEXT("EasternRaw"));
    }
};
