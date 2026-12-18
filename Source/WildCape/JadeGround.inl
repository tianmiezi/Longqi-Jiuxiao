// A common daylight frame for the island, river, vegetation and ice.
inline FVector SunVector(){
 return (JadeField::Island()?FVector(.34,.706,.628):FVector(.817,-.447,.4)).GetSafeNormal();
}
inline double LeafCover(const JadeField::FSite& site,double x,double y,double gradient){
 using namespace JadeField;
 const double z=site.Floor,level=z-site.Pool;
 const double grove=.51+.43*Wave(y*.68,x*.81)+.23*Wave(-x*1.94,y*2.65);
 const double outlying=Ease(1810.,2330.,x)*Ease(5.6,34.,level)*(.38+.413*grove);
 const double reach=Island()?Ease(6.,132.,site.Tree):
    (.67+.33*grove)*Ease(1185.,940.,x)+outlying;
 const double slope=Ease(1.86,.54,gradient);
 double forest=reach*(.58+.57*grove)*slope*Ease(.43,5.1,level)*Ease(Island()?2520.:615.,Island()?1730.:283.,z);
 if(Island()&&site.Blossom>15)forest*=Ease(122.,12.,site.Blossom);
 return FMath::Clamp(forest,0.,1.);
}
void SurfacePoint(FBrush& ground,const JadeField::FSite& site,double x,double y,double slope,double azimuth,double lower){
 using namespace JadeField;
 const double z=site.Floor,wet=site.Pool;
 const double w=Wave(x,y),alt=Island()?z*.001:z*.0032;
 const double field=Wave(-y*.19,x*.12);
 const double forest=LeafCover(site,x,y,slope);
 const double depth=wet-z;
 const double boulder=FMath::Max(Ease(.419,1.125,slope),Ease(1.79,2.93,alt));
 const double snow=FMath::Max(double(site.Snow)/255.,Ease(2.65,3.34,alt+.29*field))*Ease(1.56,.49,slope);
 FLinearColor tone;
 if(depth>.05){
    const auto bed=Blend(Paint(0xd6c39a),Paint(0xa6976b),w*.43+.49);
    const auto tint=Blend(Paint(0x527966),Paint(0xb1ada0),.54+.42*w+.28*field);
    tone=Blend(bed,tint,Ease(3.,18.,depth)*.51);
    tone=Blend(tone,Paint(wet>0.?0x205858:0x17516a),Ease(19.,68.,depth));
    tone=Blend(tone,Paint(0x0b243d),Ease(62.,196.,depth));
 }else{
    const double fieldV=FMath::Clamp(.47+.43*w+.42*field,.0,1.);
    tone=Blend(Paint(0x54632a),Paint(0x9eaa49),fieldV);
    tone=Blend(tone,Blend(Paint(0x102f24),Paint(0x465e26),.5+.55*field),1.-FMath::Exp(-forest*3.7));
    tone=Blend(tone,Paint(0x545c3d),Ease(1.47,2.25,alt));
    if(!Island()&&x>1730.){
       const double verge=Wave(x*.284-y*.363,y*.131+x*.173);
       const double cover=Ease(1.24,.345,slope)*Ease(4.1,22.,z-wet)*Ease(444.,134.,z);
       tone=Blend(tone,Blend(Paint(0x123f35),Paint(0x536335),.47+.46*verge),cover*.737);
    }
    const double ledge=Wave(y*.28-x*.074,x*.32);
    const auto mineral=Blend(Paint(0x3b4143),Paint(0x95836c),.44+.31*ledge+.31*field+.27*w);
    tone=Blend(tone,mineral,boulder);
    tone=Blend(tone,Paint(0xcedde3),snow);
    tone=Blend(Blend(Paint(0xc5af7a),Paint(0x8d8667),.37+.51*w),tone,Ease(-.42,3.31,z-wet));
 }
 if(Island()&&FSites22::Bath(x,y)){
    const auto& c=Survey.Sites22.Mineral(x,y);
    const double carbonate=c.Carbonate/255.,trace=c.Vein/255.;
    const auto white=Blend(Paint(0xd9cab1),Paint(0xf6ebce),.38+.48*w);
    tone=Blend(tone,white,carbonate*.958);
    tone=Blend(tone,Paint(0xb27c41),trace*.63);
    tone=Blend(tone,Paint(0x238e84),Ease(.11,7.1,depth)*.854);
 }
 const double sun=1.;
 // UV0.x retains surface class independently of distance. Negative values
 // carry bed depth; UV0.y stores a nonnegative diffuse term for the short route.
 int k=ground.V({x,y,z-lower},tone);
 ground.UV[k]={depth>.05?-FMath::Min(2.9,depth*.056+.19):boulder+snow*1.38,
      (Island()?1.:0.)*2.+FMath::Clamp(azimuth*sun,.0,1.)};
}
inline void AddPoint(FBrush& m,double x,double y,double step,double skirt){
 using namespace JadeField;
 const auto a=Site(x,y);
 double dx=(Bed(x-step,y)-Bed(x+step,y))/(2.*step);
 double dy=(Bed(x,y-step)-Bed(x,y+step))/(2.*step);
 double steep=FMath::Sqrt(dx*dx+dy*dy);
 const FVector normal=SafeUnit({dx,dy,1.});
 double tuck=skirt*(.128+FMath::Min(1.,steep)*.69);
 if(!Island()&&FMath::Abs(y-Centre(x))-Width(x)<62.)tuck+=skirt*.62;
 SurfacePoint(m,a,x,y,steep,normal|SunVector(),tuck);
}
