// Old-growth trees of the wet coastal hollows. Metres throughout.
// Bark fluting, root buttresses and secondary leaders have actual volume.
// The crown generator is independent of the small-tree whorl generator.
struct FElderPlant : FAlpinePlant {
    explicit FElderPlant(int sp):FAlpinePlant(40+sp),Form(sp){}
    int Form;
    V Bark,Leaf;
    // A connected tube transports its frame along the bent centreline.
    // Close the tip so upturned broken limbs never show through the trunk.
    template<typename Position,typename Radius>
    void Tube(Position P,Radius radius,int steps,int sides,V wood,double furrow=0.) {
        TArray<Id> last,row;
        V flank=V::ForwardVector;
        double seed=r(0.,2.*PI);
        for(int i=0;i<=steps;i++){
            double t=double(i)/steps;
            V a=P(t),dir=(P(FMath::Min(1.,t+.49/steps))-P(FMath::Max(0.,t-.49/steps))).GetSafeNormal();
            if(FMath::Abs(flank|dir)>.98)flank=FMath::Abs(dir.Y)<.9?V::RightVector:Up;
            flank=(flank-dir*(flank|dir)).GetSafeNormal();
            V side=dir^flank;double rad=radius(t);
            row.Reset();
            for(int k=0;k<sides;k++){
                double angle=k*2.*PI/sides;
                double arch=angle+.061*FMath::Sin(4.21*t+seed)+.03*FMath::Sin(11.*t);
                double ridge=.61*FMath::Sin(arch*9.+seed)+.24*FMath::Sin(arch*21.+.67*FMath::Sin(31.*t))+.15*FMath::Sin(arch*34.+17.*t);
                double knot=.5+.5*FMath::PerlinNoise3D(V(2.9*FMath::Cos(angle),2.9*FMath::Sin(angle),6.*t+seed));
                double size=rad*(1.+furrow*(ridge+(.5-knot)*.43)*(.53+.74*FMath::Exp(-7.*t)));
                V n=flank*FMath::Cos(angle)+side*FMath::Sin(angle);
                V nn=n+(side*FMath::Cos(angle)-flank*FMath::Sin(angle))*(-.94*furrow*FMath::Cos(arch*9.+seed));
                V color=wood*(.69+.48*knot+furrow*1.26*ridge)*r(.91,1.06);
                if(furrow>.094&&i>1&&t<.28&&knot>.57)
                    color=FMath::Lerp(color,V(.065,.083,.027),.48);
                row.Add(pt(a+n*size,nn,color,0.,0,t,k/double(sides)));
            }
            if(i)for(int k=0;k<sides;k++){
                int q=(k+1)%sides;
                tri(last[k],row[k],last[q]);tri(row[k],row[q],last[q]);
            }
            if(i==steps){
                auto top=pt(a+dir*rad*.21,dir,wood*1.3,0,0);
                for(int k=0;k<sides;k++)tri(row[k],row[(k+1)%sides],top);
            }
            Swap(last,row);
        }
    }
    void Limb(V anchor,V dir,double L,double height,double vigor,bool dry){
        const bool spruce=Form==1;
        double twist=r(-.19,.19),pitch=r(-.21,.225)+.19*height;
        double bow=(spruce?.234:.105)*r(.58,1.44);
        V side=Up^dir;
        auto arc=[&](double t){
            double drop=bow*FMath::Sin(t*2.98);
            return anchor+L*(dir*t+side*(twist*t*t+.019*FMath::Sin(9*t))+
                Up*(pitch*t-drop+(.196+.154*height)*t*t*t+.018*FMath::Sin(11*t)));
        };
        double root=(.039+.026*L)*r(.74,1.28);
        Tube(arc,[&](double t){return root*(1.07-t)*(1.15-.27*FMath::Sqrt(t));},10,7,Bark,.042);
        if(dry){
            for(int j=0;j<5;j++){
                double x=r(.37,.93);V a=arc(x);
                V b=a+(dir*.45+side*(j%2?-.56:.56)+Up*r(-.63,.51))*r(.19,.56)*L;
                twig(a,b,root*.31,.014,Bark*.81,6);
                if(j%2==0)twig(FMath::Lerp(a,b,.71),b+Up*.46-dir*.27,.032,.013,Bark,4);
            }
            return;
        }
        int fans=FMath::Clamp(int(7.+2.45*L),9,41);
        double k=FMath::Min(1.,.21+L*.22);
        V base=Leaf*r(.78,1.23)*(.81+.43*height)*vigor;
        for(int m=0;m<fans;m++){
            double sign=m%2?1.:-1.;
            double t=.153+.84*(m+r(.12,.9))/fans;
            V p=arc(t);
            double size=k*(.54+.67*FMath::Sin(PI*t))*r(1.68,3.27);
            V d=dir*r(.27,.64)+side*sign*r(.47,1.21);
            V reach=(d+Up*(spruce?r(-.93,-.19):r(-.33,.76)))*size;
            auto spray=[&](double u){return p+reach*u+Up*(size*(spruce?.13:-.147)*FMath::Sin(PI*u));};
            double w=(.012+.014*size)*k;
            twig(p,spray(.53),w,w*.54,Bark,4,.41);
            twig(spray(.53),spray(1.),w*.62,w*.11,Bark,4,1.18);
            V hue=base*r(.72,1.23)*(.81+.26*t);
            int tendrils=R.RandRange(8,13);
            for(int q=0;q<tendrils;q++){
                double u=(q+r(.12,.88))/tendrils;
                V s=spray(u),v=(dir*r(.38,.88)+side*sign*(q%2?-.23:.66)+Up*(spruce?r(-1.25,.18):r(-.59,.75))).GetSafeNormal();
                V n=(Up+side*r(-.81,.81)+dir*.44).GetSafeNormal();
                double len=k*r(.61,1.49)*(.89+.31*FMath::Sin(u*3.));
                V b=(v^n).GetSafeNormal()*len*r(.19,.36);
                V shade=hue*r(.81,1.18);
                blade(s,v*len,b,n,shade,1.75,1);
                // Split the silhouette into drooping fascicles, tip fans
                // and a few pale new shoots above each curtain.
                if(q%3!=1){
                    V tip=s+v*len*.34;
                    V axis=dir*.36+side*sign*r(-.51,.59)+Up*(spruce?r(-.97,-.28):r(-.37,.79));
                    blade(tip,axis*len,b*.49+dir*(.092*len),n,shade*1.12,2.12,1);
                }
            }
            if(m%4==1){
                V high=Up*r(.42,1.19)*k;
                for(int b=0;b<4;b++){
                    V needle=ray(1.6*b+t);
                    blade(spray(.82),high+needle*.41*k,(Up^needle)*.145*k,Up+needle,hue*1.22,1.94,1);
                }
            }
            if(spruce&&t<.63&&r(0,1)<.093){
                V a=spray(.47);
                V l=V(.09,-.12,-1.)*r(.82,2.24);
                for(int n=0;n<4;n++){
                    V e=ray(n*2.39);
                    blade(a,l*r(.54,1.14)+e*.24,e*.133,dir+side,V(.108,.137,.064),1.58,1);
                }
            }
        }
    }
    void Tree(){
        bool spruce=Form==1,old=Form==2;
        double h=spruce?74.3:old?89.6:107.8;
        double R0=spruce?1.91:old?3.21:2.86;
        double shift=r(0,6.28);
        Bark=spruce?V(.115,.082,.053):old?V(.131,.077,.047):V(.172,.081,.041);
        Leaf=spruce?V(.03,.071,.053):old?V(.034,.063,.027):V(.022,.058,.035);
        auto axis=[&](double t){
            return Up*h*t+ray(shift)*t*(spruce?3.8:old?4.1:1.6)+
                V(.55*FMath::Sin(8.*t)+.184*FMath::Sin(17*t),.37*FMath::Sin(12*t)+.79*t*t,0.);
        };
        auto radius=[&](double t){
            double v=FMath::Max(0.,t);
            return R0*(.033+.95*FMath::Pow(1.-v,old?.54:.706)+.533*FMath::Exp(-v*21.)+.019*FMath::Sin(t*31.));
        };
        Tube([&](double t){return axis(1.039*t-.039);},[&](double t){return radius(1.039*t-.039);},121,84,Bark,.129);
        // Raised root plates merge into the trunk several metres up.
        for(int j=0;j<16;j++){
            V d=ray(j*2.399+r(-.13,.13)),side=Up^d;
            double height=r(1.59,3.56)*R0,w=r(.24,.57)*R0,scale=R0*r(2.07,3.37);
            double bend=r(-.26,.26);
            auto buttress=[&](double t){
                return d*(R0*.49+scale*(.54*t+.46*t*t))+side*(.5*FMath::Sin(t*5.6)+bend*scale*t)+
                    Up*(height*FMath::Pow(1.-t,2.78)+.61-2.19*t*t*t);
            };
            Tube(buttress,[&](double t){return w*(.39+.78*FMath::Sin(PI*t))*(1.11-.58*t);},18,13,Bark,.11);
            V a=buttress(.56);
            twig(a,a+d*3.72+side*bend*6.5-Up*2.7,w*.57,.12,Bark,8);
        }
        // Occluded dead limbs and broken branch sockets on the lower trunk.
        for(int k=0;k<31;k++){
            double t=r(.067,old?.545:.407);
            V d=ray(k*2.4);
            double len=r(1.05,3.44)*radius(t);
            Limb(axis(t),d,len,t,.89,true);
        }
        int total=spruce?172:old?121:198;
        double start=spruce?.19:old?.287:.309;
        for(int j=0;j<total;j++){
            double u=(j+r(.03,.95))/total;
            double t=start+(.998-start)*u;
            double a=j*2.3999632+r(-.371,.371);
            V d=ray(a);
            double alive=.5+.5*FMath::Sin(39.*u+.31*FMath::Sin(a)+shift);
            if(alive<.18&&u<.84&&r(0,1)<.68)continue;
            double scale=FMath::Pow(1.-u,spruce?.652:old?.57:.448);
            double span=(spruce?15.5:old?14.2:11.6)*scale*(.86+.31*FMath::Sin(u*3.5));
            span*=r(.78,1.17)*(.75+.22*alive+.138*FMath::Sin(a*2.+t*7));
            if(old)span*=.89+.39*d.X;
            Limb(axis(t),d,radius(t)+span,u,1.,r(0,1)<(1.-u)*.094);
        }
        // Old redwoods carry independent vertical leaders on the upper limbs.
        for(int j=0;j<(old?6:spruce?2:4);j++){
            double u=(old?.294:.427)+.061*j;
            V d=ray(shift+j*2.602);
            V startPos=axis(u);
            double reach=(old&&j==0?1.-u-.072:r(.176,.317))*h;
            double width=old&&j==0?1.61:r(.46,.85);
            double opening=old?r(5.7,11.5):r(3.6,7.5);
            auto leader=[&](double x){
                return startPos+d*(opening*(1.-FMath::Exp(-x*6.63))+.36*FMath::Sin(10.*x))+
                    Up*reach*x+(Up^d)*(.49*FMath::Sin(x*8.5));
            };
            Tube(leader,[&](double x){return width*FMath::Pow(1.029-x,.86);},38,18,Bark,.115);
            for(int a=0;a<22;a++){
                double x=(a+r(.24,.82))/26.+.14;
                V out=(d*.46+ray(a*2.4)).GetSafeNormal();
                Limb(leader(x),out,1.28+5.7*(1.-x)*r(.64,1.25),x,.95,false);
            }
        }
    }
    void Leaves(){
        // Palmate wetland rosettes. Lobes, serrated edges, raised ribs
        // and the concave central funnel are part of the mesh.
        const V base(.041,.135,.025),rib(.116,.183,.053);
        for(int leaf=0;leaf<16;leaf++){
            double theta=leaf*2.4+r(-.23,.23),high=(leaf+r(-1.4,1.4))/16.;
            V d=ray(theta),side=Up^d,root=d*r(.064,.315)-Up*.31;
            V center=d*(1.67-1.29*high)+Up*(1.19+1.64*high+r(-.21,.22));
            V normal=(Up+d*(.36-.92*high)).GetSafeNormal();
            V face=side^normal;
            double rad=r(.96,1.52)*(.84+.28*FMath::Sin(high*3.61));
            auto stalk=[&](double u){return root+(center-root)*u-d*.23*FMath::Sin(PI*u);};
            Tube(stalk,[](double t){return .057-.026*t;},15,8,rib,.025);
            double phase=r(0,6.28);
            auto sheet=[&](double a,double t){
                double lobes=.926+.078*FMath::Cos(a*9.)+.023*FMath::Sin(a*18.)+.016*FMath::Cos(a*57.+phase);
                double l=lobes*rad*t*(1.-.67*FMath::Pow(.5-.5*FMath::Cos(a),18.));
                double curl=(.43*FMath::Sin(t*2.33)-.348*t*t+.052*t*FMath::Cos(9.*a)+.127*t*t*FMath::Sin(3.*a+phase)+.032*t*t*FMath::Sin(17.*a+phase));
                return center+(face*FMath::Cos(a)+side*FMath::Sin(a))*l+normal*(curl*rad+.017*FMath::Sin(31.*t+7.*a)*t);
            };
            constexpr int slices=144;
            Id last[slices],now[slices];
            Id hub=pt(center,normal,rib,.41,2);
            for(int j=1;j<=12;j++){
                double t=j/12.;
                for(int k=0;k<slices;k++){
                    double a=2*PI*k/slices;
                    V n=((sheet(a,t+.01)-sheet(a,t-.01))^(sheet(a+.007,t)-sheet(a-.007,t))).GetSafeNormal();
                    V c=base*(.67+.34*high+.18*t)*r(.92,1.08);
                    if(k%16==0)c=FMath::Lerp(c,rib,.83);
                    double sideUV=1.-FMath::Abs((k%16)*.125-1.);
                    now[k]=pt(sheet(a,t),n,c,.39+1.61*t,2,t,sideUV);
                }
                for(int k=0;k<slices;k++){
                    int b=(k+1)%slices;
                    if(j==1)tri(hub,now[k],now[b]);
                    else{tri(last[k],now[k],now[b]);tri(last[k],now[b],last[b]);}
                }
                for(int k=0;k<slices;k++)last[k]=now[k];
            }
            for(int k=0;k<9;k++){
                double a=k*2*PI/9.;
                for(int j=0;j<10;j++){
                    double t=j*.1;
                    twig(sheet(a,t),sheet(a,t+.1),.018-.014*t,.016-.014*t,rib,4,.6+t,2);
                }
            }
        }
    }
    void Bake(){
        if(Form==3)Leaves();else Tree();
        Archive(ElderKey(Form),TEXT("ElderRaw"));
    }
};
