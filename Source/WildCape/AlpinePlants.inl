// Curved branch skeletons and folded foliage, with coordinates in metres.
// UV0 holds wind amplitude and surface type, UV1 follows each growing blade.
// Keep an indexed copy of the original geometry for exchange with DCC apps.
struct FAlpinePlant {
    using V=FVector;
    using Id=FVertexInstanceID;
    Body G;
    FRandomStream R;
    TArray<float> Points;
    TArray<uint32> Indices;
    const V Up=V::UpVector;
    const int Kind;
    explicit FAlpinePlant(int sp):R(379032+sp*1997),Kind(sp){G.B.SetNumUVLayers(2);}
    double r(double a,double b){return R.FRandRange(a,b);}
    V ray(double a){return V(FMath::Cos(a),FMath::Sin(a),0.);}
    Id pt(V p,V n,V c,double w,int type,double u=0,double side=0){
        if(n.IsNearlyZero())n=Up;
        n.Normalize();c=c.BoundToBox(V(.001),V(.99));
        Id id=G.Point(p,n,c,w);
        G.B.SetInstanceUV(id,FVector2D(w,type),0);
        G.B.SetInstanceUV(id,FVector2D(u,side),1);
        check(id.GetValue()*9==Points.Num());
        for(double s:{p.X,p.Y,p.Z,n.X,n.Y,n.Z,c.X,c.Y,c.Z})Points.Add(float(s));
        return id;
    }
    void tri(Id a,Id b,Id c){
        auto pos=[&](Id index,int channel=0){int k=index.GetValue()*9+channel;return V(Points[k],Points[k+1],Points[k+2]);};
        V e=(pos(b)-pos(a))^(pos(c)-pos(a));
        if(e.SizeSquared()<1.e-22)return;
        if((e|(pos(a,3)+pos(b,3)+pos(c,3)))>0)Swap(b,c);
        G.Tri(a,b,c);
        Indices.Add(a.GetValue());Indices.Add(b.GetValue());Indices.Add(c.GetValue());
    }
    void twig(V p,V q,double r0,double r1,V bark,int sides=5,double flex=0,int type=0){
        V d=(q-p).GetSafeNormal();if(d.IsNearlyZero())return;
        V axis=(d^(FMath::Abs(d.Z)>.74?V::RightVector:Up)).GetSafeNormal(),side=d^axis;
        Id first[2],prev[2];
        for(int k=0;k<=sides;k++){
            Id pair[2];
            if(k==sides){pair[0]=first[0];pair[1]=first[1];}
            else{
                double angle=2.*PI*k/sides;
                V n=axis*FMath::Cos(angle)+side*FMath::Sin(angle);
                V c=bark*r(.85,1.14);
                pair[0]=pt(p+n*r0,n,c*.88,flex*.86,type);
                pair[1]=pt(q+n*r1,n,c,flex,type);
            }
            if(k){
                tri(prev[0],prev[1],pair[0]);tri(prev[1],pair[1],pair[0]);
            }else{first[0]=pair[0];first[1]=pair[1];}
            prev[0]=pair[0];prev[1]=pair[1];
        }
    }
    // The midrib is raised. The outside silhouette is real geometry. The
    // shader resolves the individual needle gaps at short viewing distances.
    void blade(V p,V d,V span,V lift,V color,double motion,int type){
        V n=(d^span).GetSafeNormal();if((n|lift)<0)n=-n;
        n=(n*.48+lift*.81).GetSafeNormal();
        double bulge=span.Size()*(type==1?.44:.25);
        auto root=pt(p,n,color*.6,motion*.67,type,0,0);
        V f=span.GetSafeNormal();
        auto lo=pt(p+d*.39-span,n-f*.29,color*.85,motion,type,.39,-1);
        auto ridge=pt(p+d*.51+n*bulge,n,color*1.17,motion,type,.51,0);
        auto hi=pt(p+d*.44+span,n+f*.33,color,motion,type,.44,1);
        auto end=pt(p+d,n+d.GetSafeNormal()*.31,color*1.14,motion*1.12,type,1,0);
        tri(root,lo,ridge);tri(lo,end,ridge);tri(root,ridge,hi);tri(hi,ridge,end);
    }
    // A bent, radially segmented azalea or gentian corolla with a true throat.
    void bell(V base,V axis,V col,bool blue){
        double len=axis.Size();V d=axis.GetSafeNormal(),s=(d^V(.13,.84,.33)).GetSafeNormal(),f=d^s;
        constexpr int K=25;
        Id last[K],row[K];
        for(int j=0;j<=3;j++){
            double ht[]={.02,.49,.81,1.},rad[]={.093,.206,.251,.371};
            for(int i=0;i<K;i++){
                double a=2*PI*i/K;
                V ring=s*FMath::Cos(a)+f*FMath::Sin(a);
                double tooth=.5-.5*FMath::Cos(i*2*PI/5);
                V pos=base+axis*(ht[j]+(j==3?.119*tooth:0.))+ring*(rad[j]*len*(blue?.97:1.41));
                V c=j==0?V(.09,.13,.038):j==1?col*.39:j==2?col*.84:col*1.21;
                if(i%5==0&&j==1)c*=.49;
                row[i]=pt(pos,ring+d*(j==3?.61:-.15),c,.24,4);
            }
            if(j)for(int i=0;i<K;i++){
                int m=(i+1)%K;tri(last[i],row[i],last[m]);tri(last[m],row[i],row[m]);
            }
            for(int i=0;i<K;i++)last[i]=row[i];
        }
        for(int i=0;i<(blue?5:3);i++){
            V a=ray(i*2.4)*len*.17;
            twig(base+axis*.42,base+axis*(blue?.79:1.13)+a,.012*len,.024*len,V(.85,.54,.149),3,.23,4);
        }
    }
    void Conifer(){
        const bool fir=Kind==3,wind=Kind==2,slim=Kind==1;
        double H=AlpineHT[Kind],span=AlpineCR[Kind],start=fir?.191:wind?.046:slim?.131:.157;
        V lean=ray(.16)*(wind?1.46:r(.23,.58)),wood=fir?V(.159,.133,.099):V(.108,.067,.043);
        V needle=fir?V(.027,.066,.04):wind?V(.047,.084,.034):slim?V(.02,.048,.025):V(.021,.052,.031);
        auto bole=[&](double t){
            return Up*H*t+lean*(.58*t+.35*t*t+.098*FMath::Sin(t*7))+
                V(0,.095*FMath::Sin(8*t)+.028*FMath::Sin(19*t),0);
        };
        double R0=r(.0115,.0137)*H;
        for(int k=0;k<23;k++){
            double u=k/23.,v=(k+1)/23.;
            twig(bole(u)-Up*(k==0?.92:.021),bole(v),R0*(1.023-u)*(k==0?1.48:1),R0*(1.023-v),wood,k<5?12:7);
        }
        for(int i=0;i<11;i++){
            V v=ray(i*2.4)*R0;
            twig(bole(.023)+v*.33,v*r(1.49,4.2)-Up*.34,R0*.56,.02,wood,6);
        }
        for(int k=0;k<(wind?14:29);k++){
            V o=bole(r(.038,start+.163)),tip=o+ray(r(0,6.28))*r(.28,1.46)-Up*r(.066,.68);
            twig(o,tip,.038,.007,wood,5);
            twig(o+(tip-o)*.57,tip+ray(k)*.25+Up*.102,.012,.002,wood,3);
        }
        int tiers=wind?20:fir?29:slim?24:28;
        for(int band=0;band<tiers;band++){
            double u=(band+r(.04,.81))/tiers;
            double z=start+(.991-start)*u;
            double radius=span*FMath::Pow(1.-u,fir?.415:.68)*(.816+.23*FMath::Sin(u*3.8));
            int whorl=R.RandRange(4,7);
            double a=band*2.39996+r(-.25,.25);
            for(int b=0;b<whorl;b++){
                V dir=ray(a+(b+r(-.19,.19))*2*PI/whorl),side=Up^dir;
                if(r(0,1)<(wind?.21-.23*dir.X:.048))continue;
                double az=FMath::Clamp(z+r(-.037,.037),.035,.992);
                V anchor=bole(az);
                double L=radius*r(.77,1.23)*(wind?1.+dir.X*.54:1.);
                double lift=fir?r(-.149,.151):(u*.337+r(-.343,-.133));
                double sag=fir?r(.04,.153):r(.101,.248);
                double cur=r(-.208,.192);
                auto arc=[&](double t){
                    return anchor+L*(dir*t+side*(cur*t*t)+Up*(lift*t-sag*FMath::Sin(t*2.86)+.132*t*t*t));
                };
                double base=.006+.0135*L;
                for(int i=0;i<5;i++)twig(arc(i*.2),arc((i+1)*.2),base*(1.-.185*i),base*(.815-.185*i),wood,4,.28*i);
                double k=FMath::Min(1.,.27+.84*L);
                int strokes=FMath::Clamp(int(5+4.1*L),6,19);
                V pigment=needle*r(.74,1.11)*(.76+.53*u);
                for(int m=0;m<strokes;m++){
                    double s=(m%2?1.:-1.),t=.168+.813*(m+r(0,.91))/strokes;
                    double curtain=r(.64,1.29)*k*(.51+.56*FMath::Sin(PI*t));
                    V p=arc(t),out=dir*r(.21,.51)+side*(s*r(.32,.8));
                    V drop=out*curtain+Up*curtain*(fir?r(-.57,.205):r(-1.12,-.31)+.16*u);
                    V tint=pigment*r(.75,1.18)*(.76+.36*t);
                    double flex=(1.1+1.48*t)*k;
                    // Paired lateral sprays. Spruce branchlets hang like combs,
                    // fir tips remain horizontal with pale upturned ends.
                    auto spray=[&](double x){return p+drop*x+Up*((fir?.13:.19)*curtain*FMath::Sin(PI*x));};
                    twig(p,spray(.51),.009,.005,wood,3,flex*.68);
                    twig(spray(.51),spray(1),.006,.003,wood,3,flex);
                    int count=R.RandRange(5,8);
                    for(int j=0;j<count;j++){
                        double t1=(j+r(.12,.95))/count,flip=j%2?1.:-1.;
                        double len=k*r(.245,.526)*(.83+.19*t1);
                        V v=(dir*(.76+.46*flip)+side*s*(.48-.54*flip)+Up*(fir?r(-.09,.341):r(-.79,.14))).GetSafeNormal();
                        V n=(dir*.48+Up*.79+side*r(-.81,.81)).GetSafeNormal();
                        V broad=(v^n).GetSafeNormal()*len*r(.176,.276);
                        blade(spray(t1),v*len,broad,n,tint*r(.78,1.24),flex,1);
                        if(j%3==0)blade(spray(t1),v*len*.84+Up*.09*k,broad*.59+Up*.049*k,n,tint*1.07,flex,1);
                    }
                    blade(spray(.87),k*(dir*.354+side*s*.129+Up*r(-.07,.165)),side*.059*k,dir*.41+Up*.67,tint*1.28,flex,1);
                }
                if(u>.53&&u<.86&&r(0,1)<.34){
                    V p=arc(.81),d=Up*(fir?.152:-.145);
                    twig(p,p+d*.52,.022,.034,V(.124,.056,.029),7,1,6);
                    twig(p+d*.52,p+d,.034,.009,V(.19,.09,.044),7,1,6);
                }
            }
        }
        for(int k=0;k<34;k++){
            double t=.955+k*.045/34;
            V d=ray(k*2.4);
            blade(bole(t),d*(.052+(1.-t)*4.)+Up*r(.15,.32), (Up^d)*.05,d+Up,needle*1.35,1.7,1);
        }
    }

    // Five lobes and deep sinuses on the sycamore. Each lamina has
    // asymmetric veins and a different orientation on the petiole.
    void maple(V origin,V d,V color,V light,double radius){
        V s=(d^Up).GetSafeNormal(),normal=(s^d).GetSafeNormal();
        V n=(normal*.63+light*.68).GetSafeNormal();
        auto mid=pt(origin,n,color*1.15,1.27,2,.46,0);
        Id prev;
        for(int i=0;i<=12;i++){
            double a=-2.25+4.5*i/12.;
            double l=(i==0||i==12?.412:i&1?.607:1.)*(1.-.098*FMath::Abs(a));
            double x=l*FMath::Cos(a),y=l*FMath::Sin(a);
            auto edge=pt(origin+radius*(d*x+s*y-normal*(.128*FMath::Abs(y)+.115*x*x)),n+s*.27*y,color*r(.82,1.14),1.57,2,.4+.6*x,y);
            if(i){tri(mid,edge,prev);}prev=edge;
        }
    }
    void broadleaf(bool alder){
        double scale=alder?.22:1.;
        V wood=alder?V(.107,.072,.033):V(.133,.114,.088);
        V green=alder?V(.057,.107,.018):V(.055,.114,.029);
        V knee=alder?V(0):V(.33,-.19,2.57);
        if(!alder){
            twig(V(0,0,-.94),V(0),.495,.41,wood,12);
            twig(V(0),knee,.42,.239,wood,12);
            for(int k=0;k<9;k++)twig(Up*.68,ray(2.4*k)*r(.52,1.43)-Up*.31,.162,.057,wood,6);
        }
        int stems=alder?12:13;
        for(int k=0;k<stems;k++){
            double a=k*2.4+r(-.45,.45);
            V v=ray(a),s=Up^v;
            double climb=alder?0.:k==0?0.:r(.22,4.85);
            V foot=knee+Up*climb;
            if(alder)foot=ray(k*2.4)*.117-Up*.154;
            V elbow=foot+(v*(k?r(1.34,2.97):.15)+Up*(alder?r(1.39,3.27):r(1.12,2.514)))*scale;
            V tip=alder?elbow+(v*r(.21,2.18)+Up*r(2.45,6.7))*scale:
                knee+(k==0?V(0):v)*r(2.86,4.52)+Up*(k==0?11.2:FMath::Min(10.85,climb+r(3.4,7.26)));
            if(!alder&&k==0)elbow=knee+Up*5.25;
            V hinge=(foot+elbow)*.5+(k==0&&!alder?V(0.):s*r(-.26,.26)*scale+Up*.13*scale);
            twig(foot,hinge,(k==0&&!alder?.247:.156)*scale,.127*scale,wood,7);
            twig(hinge,elbow,.139*scale,(k==0&&!alder?.114:.087)*scale,wood,7);
            twig(elbow,tip,.097*scale,.032*scale,wood,6);
            int n=alder?7:9;
            for(int j=0;j<n;j++){
                double t=(j+.69)/n;
                V base=j<2&&k!=0?hinge+(elbow-hinge)*t*2.:elbow+(tip-elbow)*t;
                V out=(v*r(.09,.6)+s*(j%2?-1.:1.)*.9).GetSafeNormal();
                V to=base+(out*r(.83,2.32)+Up*r(.236,1.61))*scale;
                twig(base,to,.049*scale,.016*scale,wood,4,.32*scale);
                V tint=green*r(.74,1.29)*(.74+.43*t);
                for(int b=0;b<(alder?4:8);b++){
                    V dir=ray(a+b*2.4);
                    V p=base+(to-base)*r(.33,.98);
                    V d=(dir*r(.48,1.14)+Up*r(-.35,.84))*scale;
                    twig(p,p+d,.016*scale,.003*scale,wood,3,.81*scale);
                    int m=alder?14:17;
                    for(int x=0;x<m;x++){
                        V leafdir=(ray(x*2.4+b)+Up*r(-.57,.51)).GetSafeNormal();
                        V from=p+d*(x+1.)/m;
                        V lit=(Up*.63+dir*.47+out*.35).GetSafeNormal();
                        V tone=tint*r(.71,1.28);
                        if(!alder)maple(from,leafdir,tone,lit,r(.142,.224));
                        else blade(from,leafdir*r(.121,.21),(Up^leafdir)*r(.048,.085),lit,tone,.61,2);
                    }
                }
            }
        }
    }
    void shrub(bool rose){
        double scale=rose?1.:.57;
        V twigColor(.092,.048,.022);
        int shoots=rose?21:14;
        for(int k=0;k<shoots;k++){
            V dir=ray(k*2.399),root=dir*r(.01,.085)*scale-Up*.084;
            V joint=(dir*r(.071,.218)+Up*r(.018,.086))*scale;
            V high=joint+(Up*r(.145,.42)+dir*r(.032,.141))*scale;
            twig(root,joint,.013*scale,.009*scale,twigColor,5);
            twig(joint,high,.009*scale,.004*scale,twigColor,4,.1);
            for(int j=0;j<4;j++){
                V p=joint+(high-joint)*(.024+.281*j);
                V end=p+(ray(k+j*1.64)*.118+Up*r(.056,.16))*scale;
                twig(p,end,.005*scale,.002*scale,twigColor,4,.14);
                int count=rose?10:8;
                for(int q=0;q<count;q++){
                    V a=ray(q*2.4+j);
                    V p0=p+(end-p)*(rose?.45+.55*q/count:double(q)/count);
                    V color=rose?V(.035,.079,.018):V(.077,.134,.024);
                    blade(p0,(a+Up*r(-.38,.73))*r(.051,.084)*scale,(a^Up)*.023*scale,Up*.84+a*.31,color*r(.76,1.36),.181,3);
                }
                if(rose&&j==3&&r(0,1)<.71){
                    for(int q=0;q<6;q++){
                        V d=(Up*r(.47,1.07)+ray(2.4*q)*r(.26,1.0)).GetSafeNormal();
                        bell(end+d*.008,d*r(.025,.041),V(.67,.065,.152)*r(.8,1.23),false);
                    }
                }else if(!rose&&j>=2&&r(0,1)<.31){
                    V point=end-Up*.016;
                    twig(point,point+Up*.006,.002,.006,V(.018,.023,.056),7,.15,6);
                    twig(point+Up*.006,point+Up*.011,.006,.002,V(.027,.036,.07),7,.15,6);
                }
            }
        }
    }
    void meadow(bool flower){
        if(flower){
            for(int k=0;k<4;k++){
                V root=ray(k*2.4)*(k?.106:0.);
                V d=(Up+ray(k*1.77)*r(.17,.45)).GetSafeNormal();
                V p=root+d*r(.041,.084);
                twig(root-Up*.085,p,.004,.002,V(.057,.124,.018),4,.11,3);
                for(int i=0;i<16;i++){
                    V a=ray(2.4*i);
                    blade(root+d*.014,(a+Up*r(.23,.9))*r(.027,.075),(a^Up)*.014,Up,V(.053,.107,.016)*r(.73,1.28),.16,3);
                }
                bell(p,d*r(.05,.078),V(.025,.061,.73)*r(.67,1.17),true);
            }
            return;
        }
        // Curved sedge leaves and narrow rust-tinted spikes on wiry culms.
        for(int k=0;k<64;k++){
            V a=ray(k*2.4),s=Up^a;
            V root=a*r(.004,.138)-Up*.061;
            double H=r(.15,.38),spread=r(.052,.232);
            V col=(r(0,1)<.24?V(.208,.148,.038):V(.078,.131,.022))*r(.63,1.35);
            V n=Up*.61+a*.52;
            auto arc=[&](double t){return root+a*(spread*t*t)+Up*H*t*(1.53-.79*t);};
            double rad=r(.0025,.0056);
            auto l=pt(root-s*rad,n,col*.32,0,5),rr=pt(root+s*rad,n,col*.32,0,5);
            for(int i=1;i<4;i++){
                double t=i*.25;
                V center=arc(t);
                auto lo=pt(center-s*rad*(1.-t*.63),n,col*(.57+.65*t),t*.65,5,t,-1);
                auto hi=pt(center+s*rad*(1.-t*.63),n,col*(.61+.65*t),t*.65,5,t,1);
                tri(l,lo,rr);tri(rr,lo,hi);l=lo;rr=hi;
            }
            tri(l,pt(arc(1),n,col*1.2,.68,5,1,0),rr);
            if(k%15==0){
                V end=root+Up*H*1.29+a*.091;
                twig(root,end,.0024,.0016,col,3,.76,5);
                twig(end,end+a*.012+Up*.047,.005,.002,V(.236,.12,.038),4,.84,6);
            }
        }
    }
    void Save(){
        if(Kind<4)Conifer();
        else if(Kind<6)broadleaf(Kind==5);
        else if(Kind<8)shrub(Kind==6);
        else meadow(Kind==8);
        Archive(FloraName(Kind),TEXT("AlpineRaw"));
    }
    void Archive(const FString& key,const TCHAR* folder){
        FString dir=FPaths::ProjectSavedDir()/folder;
        IFileManager::Get().MakeDirectory(*dir,true);
        TArrayView<const uint8> p(reinterpret_cast<const uint8*>(Points.GetData()),Points.Num()*sizeof(float));
        TArrayView<const uint8> f(reinterpret_cast<const uint8*>(Indices.GetData()),Indices.Num()*sizeof(uint32));
        if(!FFileHelper::SaveArrayToFile(p,*(dir/(key+TEXT(".pts"))))||!FFileHelper::SaveArrayToFile(f,*(dir/(key+TEXT(".idx")))))UE_LOG(LogTemp,Fatal,TEXT("Plant archive error"));
        UE_LOG(LogTemp,Display,TEXT("PLANT_FORM %s triangles=%d"),*key,Indices.Num()/3);
        G.Save(key,true,nullptr,true);
    }
};
