// Occupy the exposed limestone with several successional layers. All polyps
// share the two-sided opaque garden batch. Keep an open sand lane at the toe.
// Coordinates are metres in this file, centimetres inside FBrush.
namespace Ledge {
using V=FVector;
using Lagoon23::FColony;

// Several generations of foliose coral. One common foot and real scalloped
// growth lips. A smaller rosette can spend the saved underside rings on a bud.
inline void Shelf(FColony& g,V p,double size,V colour,double spin,int n){
    auto& m=g.reef;
    const V x=Horizontal(spin),y=Up^x;
    const double phase=g.R(0.,6.2);
    constexpr double radius[]={.0,.61,1.,1.03,.71,.0};
    constexpr double rise[]={-.061,.023,.195,.143,-.018,-.302};
    constexpr double tint[]={.57,1.,1.,.78,.51,.34};
    for(int j=0;j<6;++j){
        for(int k=0;k<=n;++k){
            const double a=k*2.*PI/n;
            const double r=radius[j];
            const double lobes=.138*FMath::Cos(4.*a+phase)+.072*FMath::Cos(6.*a-phase);
            const V outward=x*FMath::Cos(a)+y*(.81*FMath::Sin(a));
            const V normal=((j<3?Up:-Up)+outward*(j<=1?-.54:1.08)).GetSafeNormal();
            const double ripple=.105*FMath::Cos(a+phase)+.112*FMath::Sin(4.*a+phase)+.061*FMath::Sin(3.*a-phase);
            const V q=p+size*(outward*(r*(1.+lobes))+Up*(rise[j]+r*ripple));
            V pigment=colour*(tint[j]*(.904+.156*FMath::Cos(6.*a)));
            if(j==2)pigment=FMath::Lerp(pigment,V(1.,.884,.632),.68);
            const int i=m.Point(q,normal,pigment,5.);
            if(j&&k){
                if(j==1)m.Mesh.Tri(i-n-2,i,i-1);
                else if(j==5)m.Mesh.Tri(i-n-2,i-n-1,i);
                else m.Strip(i,n+1);
            }
        }
    }
}
// Short orange tube sponges. Dark inner wall, occluded bowl and a narrow
// golden rim. Shared indices round the silhouette without a duplicate seam.
inline void Vents(FColony& g,V p,double h,int count,double phase){
    const V red=FMath::Lerp(V(.938,.194,.038),V(.992,.611,.139),g.R());
    auto& b=g.reef.Mesh;
    for(int k=0;k<count;++k){
        const V ray=Horizontal(phase+k*2.39996);
        const double tall=h*(k?g.R(.51,.936):1.);
        const double width=tall*g.R(.151,.224);
        const V foot=p+ray*(k?.257*h:0.)-Up*(.188*h);
        const V lean=ray*(k?.31:.089);
        constexpr double level[]={.0,.581,.928,1.,.966,.631};
        constexpr double tube[]={1.17,.782,1.06,1.,.76,.12};
        constexpr double glow[]={.241,.89,.977,1.092,.359,.049};
        constexpr int n=7;
        const int start=b.P.Num();
        for(int ring=0;ring<6;++ring)for(int j=0;j<n;++j){
            const double a=2.*PI*j/n;
            const V side=Horizontal(a);
            const double t=level[ring];
            const double bend=.219*FMath::Cos(a+phase)+.115*FMath::Sin(3.*a-phase);
            const V q=foot+(Up+lean*t)*(tall*t)+width*(side*(tube[ring]*(.911+.153*FMath::Cos(2.*a+phase)))+Up*(bend*t*t));
            const V normal=(ring>=4?-side:ring==3?Up:side);
            const V col=ring==3?FMath::Lerp(red,V(.99,.878,.612),.572):red*glow[ring];
            g.reef.Point(q,normal,col,6.);
            if(ring){
                const int i=start+ring*n+j,next=start+ring*n+(j+1)%n;
                b.Quad(i-n,next-n,next,i);
            }
        }
        const int centre=g.reef.Point(foot+(Up+lean*.625)*(tall*.625),Up,red*.029,6.);
        for(int j=0;j<n;++j)b.Tri(start+5*n+j,start+5*n+(j+1)%n,centre);
    }
}
// Fingers form low mats, leaving the larger branching colonies visible above.
// Every calice is closed with three sloping sides and a lighter growing tip.
inline void Fingers(FColony& g,V foot,double h,V wax,double spin,int count){
    const V pale=FMath::Lerp(wax,V(.998,.822,.68),.63);
    auto& b=g.reef.Mesh;
    for(int k=0;k<count;++k){
        const V ray=Horizontal(spin+2.39996*k);
        const double spread=FMath::Sqrt((k+.01)/count);
        const double tall=h*(1.-.396*spread*spread)*g.R(.84,1.18);
        const V base=foot+(ray*(.143*spread)-Up*.154)*h;
        const double angle=g.R(-.34,.34);
        const V axis=(Up+ray*(spread*.795)+(Up^ray)*angle).GetSafeNormal();
        const V side=(Up^axis).GetSafeNormal(1.e-6,V::ForwardVector);
        const V edge=axis^side;
        const int start=b.P.Num();
        for(int j=0;j<3;++j){
            const double a=2.*PI*j/3.+spin;
            const V n=side*FMath::Sin(a)+edge*FMath::Cos(a);
            g.reef.Point(base+n*(h*.105),n,wax*.37,4.);
            g.reef.Point(base+axis*tall+n*(h*.067),(n+Up*.43).GetSafeNormal(),wax,4.);
        }
        const int tip=g.reef.Point(base+axis*(tall+.106*h),axis,pale,4.);
        for(int j=0;j<3;++j){
            int a=start+j*2,c=start+((j+1)%3)*2;
            b.Quad(a,c,c+1,a+1);
            b.Tri(a+1,c+1,tip);
        }
    }
}
// Eroded blocks fractured from the footwall. A wide submerged lip anchors
// against the actual sloping bed. Pass the top point back to the colony.
inline V Block(FColony& g,V p,double width,double z,double phase,V colour){
    auto& b=g.reef.Mesh;
    const V x=Horizontal(phase),y=Up^x;
    constexpr int n=7;
    const int start=b.P.Num();
    for(int k=0;k<n;++k){
        const double a=2.*PI*k/n;
        const V side=x*FMath::Cos(a)+y*(.63*FMath::Sin(a));
        const double r=width*g.R(.84,1.16);
        const double cut=z*(.624+.151*FMath::Sin(a+phase)+g.R(-.136,.194));
        g.reef.Point(p+side*r-Up*(.63*z),side,colour*.39,0.);
        g.reef.Point(p+side*(r*.814)+Up*cut,(side+Up*.33).GetSafeNormal(),colour*g.R(.64,1.17),0.);
    }
    const V top=p+Up*z+x*(width*.133);
    const int ridge=g.reef.Point(top,Up,colour*1.189,0.);
    for(int k=0;k<n;++k){
        int i=start+k*2,j=start+((k+1)%n)*2;
        b.Quad(i,j,j+1,i+1);
        b.Tri(i+1,j+1,ridge);
    }
    return top-Up*(z*.096);
}
inline void Fronds(FColony& g,V root,double h,double spin,int count){
    for(int k=0;k<count;++k){
        const double a=spin+2.39996*k;
        const double radius=g.R(.04,.209)*h;
        Garden::Blade(g.reef.Mesh,root+Horizontal(a)*radius-Up*.21,h*g.R(.64,1.18),a,g.rng);
    }
}
} // Ledge
