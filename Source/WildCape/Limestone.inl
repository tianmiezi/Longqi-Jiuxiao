// Dual surface of the 2 m survey, in metres. One quad around each
// intersected lattice edge, including vertical cliff risers. Adjacent
// sectors evaluate the same padded field before discarding their halo.
int Bedrock(int i,int j){
    using V=FVector;
    constexpr int N=400,Halo=13,W=N+2*Halo+1;
    constexpr double Dz=1.68;
    struct FCorner {double Z; int K;};
    struct FColumn {
        int Begin=0,Low=0,High=0;
        int Id(int layer)const{return Begin+FMath::Clamp(layer,Low,High)-Low;}
    };
    struct FNode {
        V P,S,Normal,Shade;
        double Count=0,Blend=0;
        int Ref=-1;
    };
    struct FFacet {int A,B,C;bool Keep;};
    TArray<FCorner> field;
    TArray<FColumn> columns;
    TArray<FNode> verts;
    TArray<FFacet> faces;
    field.SetNumUninitialized((W+1)*(W+1));
    columns.SetNum(W*W);
    verts.Reserve(W*W*4);
    faces.Reserve(W*W*8);
    auto sample=[&](int x,int y)->FCorner&{return field[x+y*(W+1)];};
    auto col=[&](int x,int y)->FColumn&{return columns[x+y*W];};
    const int ox=i*Tile-Halo*2,oy=j*Tile-Halo*2;
    double rawMax=0.;
    for(int y=0;y<=W;y++)for(int x=0;x<=W;x++){
        const double z=Height(ox+2*x-1,oy+2*y-1);
        sample(x,y)={z,int(FMath::FloorToInt(z/Dz))};
    }
    for(int y=0;y<W;y++)for(int x=0;x<W;x++){
        const double u=ox+2*x,v=oy+2*y;
        const FCorner c[]={sample(x,y),sample(x+1,y),sample(x+1,y+1),sample(x,y+1)};
        const double base=Height(u,v);
        int lo=c[0].K,hi=lo;
        for(auto& h:c){lo=FMath::Min(lo,h.K);hi=FMath::Max(hi,h.K);}
        double edge=FMath::Min3(u-1600.,4800.-u,1600.-FMath::Abs(v));
        double blend=Ramp(0,18,edge)*Ramp(678,815,base)*Ramp(2392,2360,base);
        if(edge<=0.||blend<1.e-6)hi=lo;
        col(x,y)={verts.Num(),lo,hi};
        const auto& data=Alps[int((v+2400)*.5)*AlpWidth+int((u-800)*.5)];
        const V color(1.,data.Shelter/255.,data.Snow/255.);
        const V corners[4]={V(-1,-1,0),V(1,-1,0),V(1,1,0),V(-1,1,0)};
        for(int k=lo;k<=hi;k++){
            V point(0,0,0);
            int n=0;
            for(int a=0;a<4;a++){
                const int b=(a+1)&3;
                if(c[a].K==k){point+=corners[a]+V(0,0,c[a].Z);n++;}
                for(int t=0;t<=1;t++){
                    const double elev=(k+t)*Dz;
                    if((c[a].Z>elev)==(c[b].Z>elev))continue;
                    const double f=(elev-c[a].Z)/(c[b].Z-c[a].Z);
                    point+=FMath::Lerp(corners[a],corners[b],f)+V(0,0,elev);n++;
                }
            }
            point=n?point/double(n):V(0,0,base);
            point=V(u,v,0)+point;
            // A single vertex on the outer boundary matches the original
            // sector. All elevation samples remain the clearance reference.
            point=FMath::Lerp(V(u,v,base),point,blend);
            verts.Add(FNode{point,V::ZeroVector,V::ZeroVector,color,0.,blend,-1});
            rawMax=FMath::Max(rawMax,double(hi-lo)*Dz);
        }
    }
    bool owned=false;
    auto tri=[&](int a,int b,int c){
        if(a!=b&&a!=c&&b!=c)faces.Add({a,b,c,owned});
    };
    auto quad=[&](int a,int b,int c,int d){
        if(V::DistSquared(verts[a].P,verts[c].P)<V::DistSquared(verts[b].P,verts[d].P)){
            tri(a,b,c);tri(a,c,d);
        }else{tri(a,b,d);tri(b,c,d);}
    };
    for(int y=0;y<W-1;y++)for(int x=0;x<W-1;x++){
        owned=x>=Halo&&x<N+Halo&&y>=Halo&&y<N+Halo;
        const auto& a=col(x,y);const auto& b=col(x+1,y);
        const auto& c=col(x+1,y+1);const auto& d=col(x,y+1);
        const int k=sample(x+1,y+1).K;
        quad(a.Id(k),d.Id(k),c.Id(k),b.Id(k));
        const int left=sample(x,y+1).K,back=sample(x+1,y).K;
        // UE uses clockwise front faces. Outward normals point toward
        // the lower sample on either side of a vertical face.
        for(int m=FMath::Min(k,left);m<FMath::Max(k,left);m++){
            if(k>left)quad(a.Id(m),d.Id(m),d.Id(m+1),a.Id(m+1));
            else quad(a.Id(m),a.Id(m+1),d.Id(m+1),d.Id(m));
        }
        for(int m=FMath::Min(k,back);m<FMath::Max(k,back);m++){
            if(k>back)quad(a.Id(m),a.Id(m+1),b.Id(m+1),b.Id(m));
            else quad(a.Id(m),b.Id(m),b.Id(m+1),a.Id(m+1));
        }
    }
    // Isotropic relaxation damps terracing along the sample directions.
    // Never move the edge touching the surrounding sectors.
    for(int pass=0;pass<6;pass++){
        for(auto& t:faces){
            auto& a=verts[t.A];auto& b=verts[t.B];auto& c=verts[t.C];
            a.S+=b.P+c.P;b.S+=c.P+a.P;c.S+=a.P+b.P;
            if(pass==0){a.Count+=2.;b.Count+=2.;c.Count+=2.;}
        }
        for(auto& a:verts){
            if(a.Count>0.)a.P+=a.Blend*(pass<3?.57:.44)*(a.S/a.Count-a.P);
            a.S=V::ZeroVector;
        }
    }
    // Interpolate steep residual edges where the vertical mesh meets
    // the fixed grassland elevations. Both incident triangles use the
    // same midpoint. Subdivide before erosion so the new points receive
    // actual displacement and take part in smoothing the transition.
    int inserts=0;
    V worstPoint=V::ZeroVector;
    double oldStep=0.;
    for(int pass=0;pass<6;pass++){
        TMap<uint64,int> split;
        const int original=faces.Num();
        for(int k=0;k<original;k++){
            const FFacet t=faces[k];
            if(!t.Keep)continue;
            int idx[]={t.A,t.B,t.C};
            double top=3.75;int edge=-1;
            for(int a=0;a<3;a++){
                auto& va=verts[idx[a]];auto& vb=verts[idx[(a+1)%3]];
                if(va.Blend<.985||vb.Blend<.985)continue;
                double span=FMath::Abs(va.P.Z-vb.P.Z);
                if(span>top){top=span;edge=a;}
            }
            if(edge<0)continue;
            int a=idx[edge],b=idx[(edge+1)%3],c=idx[(edge+2)%3];
            const uint64 key=(uint64(FMath::Min(a,b))<<32)|uint32(FMath::Max(a,b));
            int mid;
            if(int* existing=split.Find(key))mid=*existing;
            else{
                auto& A=verts[a];auto& B=verts[b];
                V p=(A.P+B.P)*.5;
                if(top>oldStep){worstPoint=p;oldStep=top;}
                mid=verts.Add(FNode{p,V::ZeroVector,V::ZeroVector,(A.Shade+B.Shade)*.5,0.,(A.Blend+B.Blend)*.5,-1});
                split.Add(key,mid);inserts++;
            }
            faces[k]=FFacet{a,mid,c,true};
            faces.Add(FFacet{mid,b,c,true});
        }
        if(!split.Num())break;
        if(split.Num()>0){
            // A triangle with two marked edges may have picked the
            // other edge in its first pass. Finish every open split.
            for(int k=0;k<faces.Num();k++){
                const FFacet t=faces[k];
                int idx[]={t.A,t.B,t.C};
                for(int n=0;n<3;n++){
                    int a=idx[n],b=idx[(n+1)%3],c=idx[(n+2)%3];
                    if(FMath::Abs(verts[a].P.Z-verts[b].P.Z)<=3.75)continue;
                    const uint64 key=(uint64(FMath::Min(a,b))<<32)|uint32(FMath::Max(a,b));
                    if(const int* mid=split.Find(key)){
                        faces[k]=FFacet{a,*mid,c,t.Keep};
                        faces.Add(FFacet{*mid,b,c,t.Keep});--k;break;
                    }
                }
            }
        }
    }
    if(inserts)UE_LOG(LogTemp,Display,TEXT("INFILL x=%d y=%d points=%d at=%.2f,%.2f,%.2f"),i,j,inserts,worstPoint.X,worstPoint.Y,worstPoint.Z);
    auto normals=[&](){
        for(auto& v:verts)v.Normal=V::ZeroVector;
        for(auto& t:faces){
            auto& a=verts[t.A];auto& b=verts[t.B];auto& c=verts[t.C];
            V n=(c.P-a.P)^(b.P-a.P);
            n/=FMath::Max(.4,n.Size());
            a.Normal+=n;b.Normal+=n;c.Normal+=n;
        }
        for(auto& a:verts){
            if(!a.Normal.Normalize())a.Normal=V::UpVector;
        }
    };
    normals();
    auto noise=[](const V& p){return double(FMath::PerlinNoise3D(p));};
    double maximum=0.;
    for(auto& v:verts){
        double rock=v.Blend*Ramp(.86,.42,v.Normal.Z)*Ramp(.92,.58,v.Shade.Z);
        if(rock<.001)continue;
        const V q=v.P-V(3440.,-200.,1850.);
        // Broken beds and oblique partings, varying in dip and thickness.
        const double fold=q.Z+.206*q.Y-.231*q.X+38.*FMath::Sin(.0036*q.Y+.001*q.Z);
        const double rake=q.Y*.81-q.X*.47+q.Z*.16;
        const double warp=noise(q*.019);
        const V s(q.X*.042,rake*.038,(fold+9.4*warp+1.11*noise(q*.12))*.129);
        const double packet=noise(s),coarse=noise(q*.047);
        const double notch=1.-Ramp(.02,.144,FMath::Abs(noise(V(rake*.101,q.X*.038,fold*.036)+V(.47*coarse,.18*warp,0.))+.08));
        const double shelf=Ramp(-.128,.035,packet)-.51;
        // Wide, weathered planes separated by narrow scarps. Intersect
        // two oblique crack fields instead of drawing a stack of floors.
        const double vein=noise(V(.077*q.X,.052*rake,.031*fold)+V(0.,.25*warp,.18*coarse));
        const double part=noise(V(.031*q.Y-.015*q.X,.094*rake,.064*fold)+V(.4*warp,0.,0.));
        const double facet=FMath::Clamp(3.7*vein+.11,-.68,.69);
        const double recess=Ramp(.035,.168,-part)*Ramp(-.24,.21,vein)*Ramp(-.18,.31,coarse);
        const double block=.72*facet-.86*recess;
        const double rough=noise(V(.113*q.Y+.049*q.Z,.217*fold,.1*q.X));
        double offset=rock*(.91*coarse+.75*shelf+.37*rough-.55*notch*Ramp(-.19,.24,warp)+.10*noise(q*.29)+block);
        maximum=FMath::Max(maximum,FMath::Abs(offset));
        v.P+=v.Normal*offset;
    }
    normals();
    Body g;
    TArray<FVertexInstanceID> references;references.Reserve(verts.Num());
    int count=0,high=0;double worst=0.;
    auto put=[&](int id){
        auto& v=verts[id];
        if(v.Ref<0){
            V n=v.Normal;
            if(v.Blend<1.)n=FMath::Lerp(Face(v.P.X,v.P.Y,1.36),n,v.Blend).GetSafeNormal();
            const V point=v.P-V(i*Tile,j*Tile,0.);
            v.Ref=references.Add(g.Point(point,n,v.Shade));
        }
        return references[v.Ref];
    };
    for(auto& t:faces)if(t.Keep){
        auto& a=verts[t.A];auto& b=verts[t.B];auto& c=verts[t.C];
        if(((b.P-a.P)^(c.P-a.P)).SizeSquared()<1.e-13)continue;
        double span=FMath::Max3(a.P.Z,b.P.Z,c.P.Z)-FMath::Min3(a.P.Z,b.P.Z,c.P.Z);
        if(a.Blend>.99&&b.Blend>.99&&c.Blend>.99){worst=FMath::Max(span,worst);if(span>6.)high++;}
        g.Tri(put(t.A),put(t.B),put(t.C));count++;
    }
    // Overlap only the outer perimeter with the older 4/5 m sampling.
    // No internal seam walls between the new sectors.
    auto curtain=[&](int x,int y,int dx,int dy){
        FVertexInstanceID a,b;
        for(int k=0;k<=N;k++){
            int id=col(x+Halo+dx*k,y+Halo+dy*k).Begin;
            const auto& v=verts[id];
            auto p=put(id),q=g.Point(v.P-V(i*Tile,j*Tile,18.),v.Normal,v.Shade);
            if(k){g.Tri(a,b,p);g.Tri(b,q,p);count+=2;}
            a=p;b=q;
        }
    };
    if(i==2)curtain(0,0,0,1);
    if(i==5)curtain(N,N,0,-1);
    if(j==-2)curtain(N,0,-1,0);
    if(j==1)curtain(0,N,1,0);
    UE_LOG(LogTemp,Display,TEXT("SCARP x=%d y=%d faces=%d shared=%d original_range=%.2f max_step=%.2f spans_over6=%d max_relief=%.3f"),i,j,count,references.Num(),rawMax,worst,high,maximum);
    g.Save(Sector(i,j),false,nullptr,true);
    return count;
}
