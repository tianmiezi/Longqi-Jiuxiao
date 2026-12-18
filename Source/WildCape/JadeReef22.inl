// Two benthic assemblages. The central cut stays navigable. Prefer
// plate corals on the open rim and branching coral on broken low ledges.
void TableCoral22(FBrush& b,FVector at,double span,double a,FRandomStream& g){
 const auto east=Dir(a),north=Dir(a+UE_DOUBLE_PI*.5);
 auto coral=Blend(Paint(0x995437),Paint(0xe1a462),g.FRand());
 if(g.FRand()<.26)coral=Blend(Paint(0x784058),Paint(0xba7669),g.FRand());
 for(int k=0;k<3;k++){
    auto axis=Dir(a+k*2.39996);
    const double size=span*(1.-k*.219);
    const auto base=at+axis*span*(.047+.311*k)+Z*(.29*span*k);
    const auto center=base+Z*(.46*size);
    b.Frustum(at-Z*.12,center,size*.25,size*.113,coral*.42f,5);
    const int n=11;
    int start=V(b,center,coral*.49f);
    for(int j=0;j<n;j++){
       double t=j*2.*UE_DOUBLE_PI/n;
       const auto direction=east*FMath::Cos(t)+north*(.81*FMath::Sin(t));
       const double fold=.051*FMath::Cos(t*4.+a)+.061*ArcRand(g);
       const auto edge=center+direction*((1.+fold)*size)+Z*(size*(.19+fold));
       V(b,edge-Z*.123*size,coral*.615f);
       V(b,edge,Blend(coral,Paint(0xffdbac),.61));
       V(b,center+direction*(.72*size)+Z*(size*(.23+.53*fold)),coral);
    }
    for(int j=0;j<n;j++){
       int u=start+1+j*3,v=start+1+((j+1)%n)*3;
       b.Tri(start,u+2,v+2);b.Quad(u+2,u+1,v+1,v+2);
       b.Quad(u,u+1,v+1,v);b.Tri(start,v,u);
    }
 }
}
void Antler22(FBrush& b,FVector p,double span,double phase,FRandomStream& g){
    const auto coral=Blend(Paint(0xb95643),Paint(0xe4a15a),g.FRand());
    for(int k=0;k<6;k++){
       const auto v=Dir(phase+2.399963*k),side=Z^v;
       const double h=span*(.44+.42*g.FRand());
       auto root=p+v*(.131*h);
       auto knee=p+(Z*.41+v*.28)*h;
       auto center=knee+(Z*.44+v*.35+side*(.22*ArcRand(g)))*h;
       b.Frustum(root,knee,.116*h,.074*h,coral*.48f,4);
       b.Frustum(knee,center,.081*h,.057*h,coral,4);
       for(int j=-1;j<=1;j++){
          const FVector arm=center+side*(h*.265*j)+Z*(h*(.41+.16*g.FRand()))+v*(h*(.076+.24*g.FRand()));
          b.Frustum(center,arm,h*.067,h*.027,Blend(coral,Paint(0xffddb5),.52),4);
       }
    }
}
void Ribbon22(FBrush& b,FVector p,double h,double angle,FRandomStream& g){
    const auto low=Paint(0x254d36),high=Blend(Paint(0x50a755),Paint(0xb7b04e),g.FRand());
    const auto up=Dir(angle);
    for(int i=0;i<5;i++){
       const double a=angle+i*2.46;
       const auto f=Dir(a),right=Z^f;
       const double len=h*(.57+g.FRand()*.54);
       for(int j=0;j<=7;j++){
          double t=j/7.,theta=t*9.7+angle;
          const auto center=p+Z*(len*t)+f*(.132*len*(.41+t)+.123*FMath::Sin(theta))+up*(.171*len*t*t);
          const auto leaf=(right*FMath::Cos(theta*.41)+f*FMath::Sin(theta*.41))*(h*.036*(1.-.71*t)*(.88+.23*FMath::Sin(theta*4.)));
          auto hue=Blend(low,high,.15+.81*t);
          int k=V(b,center-leaf,hue*.73f,1.4,t*3.3);
          V(b,center+leaf,hue,1.4,t*3.3);
          if(j)b.Quad(k-2,k-1,k+1,k);
       }
    }
}

// Do not leave the underside of a ledge open on the downhill side.
 // The upper two rings and coral anchors stay on the authored crest.
 // Only bend a lower vertex down if it is actually above the corresponding
 // rendered triangle. Local heights are in metres, FBrush stores cm.
void FitSkirt24(FBrush& b,int start,int sides,double radius){
 for(int i=0;i<sides;i++){
    auto& base=b.P[start+i];
    auto& shoulder=b.P[start+sides+i];
    const double bed=100.*Receiver(base.X*.01,base.Y*.01);
    const double sink=(.22+.185*radius)*100.;
    const double gap=FMath::Max(.0,base.Z-bed+sink);
    base.Z-=gap;
    if(gap>1.){
       const double span=FMath::Max(.0,shoulder.Z-base.Z);
       shoulder.Z-=FMath::Min(gap*.48,span*.55);
       auto& c=b.C[start+sides+i];
       const float k=float(1.-.42*FMath::Min(1.,gap/(100.*radius)));
       c.R=uint8(c.R*k);c.G=uint8(c.G*k);c.B=uint8(c.B*k);
    }
 }
}

// Broken shelves occupy the sides of the swimmable cut. Use the actual
// terrain receiver for each outcrop. Narrow mineral layers share one skirt,
// the contact stays buried, and the upper surface can carry small fans.
void GardenBanks23(FBrush& b,double left,double south,FPatch& info,bool sea){
 using namespace JadeField;
 FRandomStream g(int32(0x78c1a191u+uint32(int32(left))*30341u+uint32(int32(south))*818117u));
 auto r=[&](){return double(g.FRand());};
 const int start=b.P.Num();
 for(int j=0;j<58&&b.P.Num()-start<(sea?3560:5280);j++){
    const double x=left+96.*r(),y=south+96.*r();
    const FSite receiver=Site(x,y);
    const double z=Receiver(x,y),depth=receiver.Pool-z;
    if(depth<5.1||depth>(sea?55.:52.)||((receiver.Pool<.15)!=sea))continue;
    const FVector gradient((Bed(x+2.,y)-Bed(x-2.,y))*.25,(Bed(x,y+2.)-Bed(x,y-2.))*.25,0.);
    const double grade=gradient.Size();
    if(grade<.244||grade>2.98)continue;
    const auto normal=SafeUnit(-gradient,FVector::ForwardVector);
    const auto lateral=normal^Z;
    const double mass=.56+.34*Wave(.57*x,.931*y)+.16*Wave(x*3.,y*4.5);
    const double width=(1.5+4.63*r())*(.636+.62*mass);
    const double height=FMath::Min(depth*.336,width*(.42+.48*r()));
    const FVector foot(x,y,z-.207*height);
    const auto stone=Blend(Paint(0x405455),Paint(0x888369),.15+.63*r());
    const auto plants=Blend(Paint(0x2b5843),Paint(0x819354),r());
    const auto top=Blend(stone,plants,.25+.38*mass);
    const double phase=r()*6.283;
    constexpr int n=9;
    const int offset=b.P.Num();
    for(int level=0;level<4;level++)for(int i=0;i<n;i++){
       const double a=i*6.283185307/n;
       const double bend=1.+.13*FMath::Cos(3.*a+phase)+.069*ArcRand(g);
       const FVector axis=lateral*FMath::Cos(a)+normal*.734*FMath::Sin(a);
       const double s=level==0?.927:level==1?.965:level==2?1.:.76;
       const double t=level==0?-.876:level==1?-.093:level==2?.52:.79;
       const auto point=foot+width*(axis*s*bend+normal*(.187*t+.117))+Z*height*(t+.083*FMath::Sin(a*2.+phase)+.047*ArcRand(g));
       const float light=float((level==0?.16:level==1?.349:level==2?.791:1.04)*(.83+.247*(axis|SunVector())));
       V(b,point,Blend(stone,top,.325*level)*light,.18);
       if(level){
          const int l=offset+n*level+i,k=offset+n*level+(i+1)%n;
          b.Quad(l-n,k-n,k,l);
       }
    }
    FitSkirt24(b,offset,n,width);
    const FVector crown=foot+Z*(height*.964)+normal*(width*.18);
    const int peak=V(b,crown,top,.18);
    for(int i=0;i<n;i++)b.Tri(peak,offset+3*n+i,offset+3*n+(i+1)%n);
    info.Stones++;
    const auto root=crown-Z*(height*.16);
    if(sea&&r()<.48){
       const double span=.37*width+.45;
       if(r()<.54)TableCoral22(b,root,span,phase,g);
       else Fan(b,root,span*1.57,phase,g);
       info.Fans++;
    }else if(r()<.62){
       const int leaves=3+int(7*r());
       for(int k=0;k<leaves;k++){
          const double a=phase+2.39996*k;
          const auto stem=root+Dir(a)*(.313*width*r());
          Blade(b,stem,FMath::Min(depth*.26,.87+2.91*r()),a,g);
          info.Fronds++;
       }
    }
 }
}
