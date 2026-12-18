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
