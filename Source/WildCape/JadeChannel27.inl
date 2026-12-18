// All positions in the brush are centimetres. A remote cell can be wider
// than the whole river. Its two end samples can sit on opposing escarpments.
// Bound the two linear facets against the same floor the dragon swims over.
// Work only on load, apply each correction once and keep the grid watertight.
namespace Channel27 {
inline bool InReach(double x,double y,double pad=.0){
 return x>=1910.-pad&&x<=16240.+pad&&y>=285.-pad&&y<=2940.+pad;
}
inline void Conform(FBrush& mesh,int nx,int ny,bool horizon=false){
 const int stride=nx+1,count=stride*(ny+1);
 if(!JadeField::Island()||mesh.P.Num()<count||nx<1||ny<1)return;
 const FVector o=mesh.P[0]*.01;
 const double step=(mesh.P[1].X-mesh.P[0].X)*.01;
 const double dy=(mesh.P[stride].Y-mesh.P[0].Y)*.01;
 if(step<7.||dy<7.||!InReach(o.X,o.Y,FMath::Max(step*nx,dy*ny)))return;
 const int x0=FMath::Max(0,FMath::FloorToInt((1910.-o.X)/step));
 const int x1=FMath::Min(nx,FMath::CeilToInt((16240.-o.X)/step));
 const int y0=FMath::Max(0,FMath::FloorToInt((285.-o.Y)/dy));
 const int y1=FMath::Min(ny,FMath::CeilToInt((2940.-o.Y)/dy));
 if(x0>=x1||y0>=y1)return;
 const int divisions=FMath::Clamp(FMath::CeilToInt(step/8.5),2,32);
 TArray<float> delta;
 delta.SetNumZeroed(count);
 for(int j=y0;j<y1;++j)for(int i=x0;i<x1;++i){
    const int a=j*stride+i,b=a+1,d=a+stride,c=d+1;
    const double za=.01*mesh.P[a].Z,zb=.01*mesh.P[b].Z,zc=.01*mesh.P[c].Z,zd=.01*mesh.P[d].Z;
    float abc=0.f,acd=0.f;
    for(int row=0;row<=divisions;row++)for(int col=0;col<=divisions;col++){
       const double u=double(col)/divisions,v=double(row)/divisions;
       const double x=o.X+(i+u)*step,y=o.Y+(j+v)*dy;
       const auto sample=JadeField::Site(x,y);
       // Include the actual littoral and the first strip of dry bank.
       // Leave peaks, the cave roof and the western lake alone.
       if(sample.Floor>598.f||sample.Floor< -68.f)continue;
       if(sample.Pool<=0.f&&sample.Floor>6.f)continue;
       if(sample.Pool>0.f&&sample.Floor>sample.Pool+2.f)continue;
       const double plane=u>=v?za+(zb-za)*u+(zc-zb)*v:za+(zd-za)*v+(zc-zd)*u;
       const float over=float(plane-sample.Floor+FMath::Clamp(step*.09,.72,6.0));
       if(col>=row)abc=FMath::Max(abc,over);
       if(col<=row)acd=FMath::Max(acd,over);
    }
    const float both=FMath::Max(abc,acd);
    delta[a]=FMath::Max(delta[a],both);delta[c]=FMath::Max(delta[c],both);
    delta[b]=FMath::Max(delta[b],abc);delta[d]=FMath::Max(delta[d],acd);
 }
 int changed=0;
 double worst=0.;
 for(int i=0;i<count;i++)if(delta[i]>.001f){
    mesh.P[i].Z-=100.*delta[i];
    if(horizon)mesh.C[i].A=uint8(FMath::Min(255,int(mesh.C[i].A)+FMath::CeilToInt(delta[i])));
    ++changed;worst=FMath::Max(worst,double(delta[i]));
 }
 // Skirts must follow exactly the same offsets as their source vertices.
 if(!horizon)for(int i=count;i<mesh.P.Num();i++){
    auto& p=mesh.P[i];
    const int u=FMath::Clamp(FMath::RoundToInt((p.X*.01-o.X)/step),0,nx);
    const int v=FMath::Clamp(FMath::RoundToInt((p.Y*.01-o.Y)/dy),0,ny);
    p.Z-=100.*delta[u+v*stride];
 }
 if(horizon)UE_LOG(LogTemp,Display,TEXT("XR_CHANNEL27 vertices=%d deepest_correction_m=%.2f"),changed,worst);
}
inline void Page(FBrush& mesh,int span){
 if(mesh.P.Num()<4||!InReach(mesh.P[0].X*.01,mesh.P[0].Y*.01,span))return;
 const double step=(mesh.P[1].X-mesh.P[0].X)*.01;
 if(step<7.)return;
 const int n=FMath::RoundToInt(span/step);
 if(n<=0||n>128||mesh.P.Num()<(n+1)*(n+1))return;
 Conform(mesh,n,n);
}
}
