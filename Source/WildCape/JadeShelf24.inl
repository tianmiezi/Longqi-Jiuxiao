// Workers can coalesce a flat part of the 78 x 78 bed. Check every
// original vertex against the replacement facets. Never span a bank,
// gallery, submerged cut, changing illumination or discontinuity. The
// entire perimeter of each block stays in the mesh, including UVs.
static void Simplify24(FBrush& m){
 constexpr int n=78,w=79,q=6;
 constexpr int count=n*n*6;
 if(m.P.Num()<w*w||m.I.Num()!=count+n*4*6||m.UV.Num()!=m.P.Num())return;
 TArray<int32> out;out.Reserve(m.I.Num());
 for(int j=0;j<n;j+=q)for(int i=0;i<n;i+=q){
    const int a=j*w+i,c=a+(q/2)*(w+1);
    bool ok=true;
    const bool water=m.UV[c].X<-.196;
    // Smooth plains receive the same test as silt, at a stricter error.
    const double maxError=water?(m.UV[c].X< -1.76?88.:19.):9.;
    for(int y=0;y<=q&&ok;y++)for(int x=0;x<=q;x++){
       const int index=a+y*w+x;
       if((m.UV[index].X<-.196)!=water||
           FMath::Abs(m.UV[index].Y-m.UV[c].Y)>.164||
           FMath::Abs(int(m.C[index].A)-int(m.C[c].A))>51){ok=false;break;}
       const int u=x-3,v=y-3;
       const int s=FMath::Max(FMath::Abs(u),FMath::Abs(v));
       if(s==3||!s)continue;
       const double f=3./s;
       const double rx=u*f,ry=v*f;
       const int x0=FMath::FloorToInt(rx),y0=FMath::FloorToInt(ry);
       const int x1=FMath::CeilToInt(rx),y1=FMath::CeilToInt(ry);
       const double z0=m.P[c+x0+w*y0].Z,z1=m.P[c+x1+w*y1].Z;
       const double z=FMath::Lerp(m.P[c].Z,FMath::Lerp(z0,z1,rx-x0+ry-y0),1./f);
       if(FMath::Abs(z-m.P[index].Z)>maxError){ok=false;break;}
    }
    if(ok){
       for(int s=0;s<q;s++){
          out.Append({c,a+s,a+s+1,c,a+q+s*w,a+q+(s+1)*w,
                      c,a+q*w+s+1,a+q*w+s,c,a+(s+1)*w,a+s*w});
       }
    }else for(int y=0;y<q;y++)out.Append(m.I.GetData()+((j+y)*n+i)*6,q*6);
 }
 out.Append(m.I.GetData()+count,m.I.Num()-count);
 m.I=MoveTemp(out);
}
