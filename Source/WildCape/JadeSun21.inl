// Only terrain workers see the tree list. Store tree shadow transmittance
// on existing ground vertices. No shadow map, decals or extra material pass.
void ReceiveForest21(FJadeChunk& cell,FIntPoint key,int n){
 auto& soil=cell.Soil;
 if(!cell.Crowns||soil.P.Num()<(n+1)*(n+1))return;
 TArray<FVector4f> trees;
 trees.Reserve(cell.Crowns);
 cell.Flora=FBrush();cell.Crowns=0;
 PlantCell(cell,key,false,false,&trees,0,false,false,false);
 const double factor=double(n)/CellSize;
 const FVector direction=SunVector();
 const FVector side=SafeUnit(direction*FVector(1.,1.,0.));
 auto stamp=[&](double x,double y,double width,double reach,double opacity,bool fringe){
    const double cx=(x-key.X*CellSize)*factor,cy=(y-key.Y*CellSize)*factor;
    const double span=FMath::Max(width,reach)*factor;
    const int x0=FMath::Max(0,int(cx-span)),x1=FMath::Min(n,int(cx+span+1.));
    const int y0=FMath::Max(0,int(cy-span)),y1=FMath::Min(n,int(cy+span+1.));
    const double scale=factor*width,longAxis=factor*reach;
    for(int v=y0;v<=y1;v++)for(int u=x0;u<=x1;u++){
       const double sx=u-cx,sy=v-cy;
       const double a=(sx*side.X+sy*side.Y)/longAxis;
       const double b=(sx*side.Y-sy*side.X)/scale;
       const double dist=a*a+b*b;
       if(dist>=1.)continue;
       const int id=(n+1)*v+u;
       if(soil.UV[id].X<-.19)continue;
       const double wave=fringe?.69+.34*FMath::Abs(Wave(x+sx*7.2,y+sy*6.)):1.;
       const double shade=1.-opacity*wave*(1.-dist)*(1.-dist*.64);
       auto& c=soil.C[id];c.A=uint8(FMath::Clamp(double(c.A)*shade,46.,255.));
    }
 };
 for(const auto& t:trees){
    const int type=int(t.W*.01);
    const double h=t.W-100.*type;
    const bool needle=type==2||type==5;
    stamp(t.X,t.Y,FMath::Max(4.2,h*.179),FMath::Max(5.,h*.25),.76,false);
    const double along=h*.604/direction.Z;
    stamp(t.X-direction.X*along,t.Y-direction.Y*along,(needle?.257:.386)*h,(needle?.48:.545)*h,.81,true);
    stamp(t.X-.62*direction.X*along,t.Y-.62*direction.Y*along,h*.10,h*.46,.423,false);
 }
}
