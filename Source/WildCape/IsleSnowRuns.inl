// The hanging river is an independent surface in world space. A section
// stores a linear X coordinate across each row. Intersect the exact two
// triangles of its irregular trapezoids for flight and diving.
namespace SnowRuns {
inline constexpr int Wd=133,Ht=1621,Stride=12;
inline constexpr float Upper=-8225.f,Lower=-5525.f;
inline TArray<float> Lines;
inline TArray<float> Jets;
inline bool Init(){
    Lines.Reset();Jets.Reset();
    auto dir=FPaths::ProjectContentDir()/TEXT("Survey/Longqi");
    TArray<uint8> file;
    if(!FPaths::FileExists(dir/TEXT("TarnCurrent.bin")))return true;
    if(!FFileHelper::LoadFileToArray(file,*(dir/TEXT("TarnCurrent.bin")))||file.Num()!=16+Wd*Ht*Stride*4)return false;
    const auto* h=reinterpret_cast<const int32*>(file.GetData());
    if(h[0]!=0x5764516c||h[1]!=Ht||h[2]!=Wd||h[3]!=Stride)return false;
    Lines.SetNumUninitialized(Wd*Ht*Stride);
    FMemory::Memcpy(Lines.GetData(),file.GetData()+16,file.Num()-16);
    if(!FFileHelper::LoadFileToArray(file,*(dir/TEXT("TarnCrests.bin")))||file.Num()%40||file.Num()>512*40)return false;
    Jets.SetNumUninitialized(file.Num()/4);
    FMemory::Memcpy(Jets.GetData(),file.GetData(),file.Num());
    UE_LOG(LogTemp,Display,TEXT("ISLE_HANGING rows=%d across=%d plumes=%d"),Ht,Wd,Jets.Num()/10);
    return true;
}
inline bool Region(double x,double y){
    return y>=Upper&&y<=Lower&&x>-6250.&&x< -3900.&&!Lines.IsEmpty();
}
inline double Stage(double x,double y){
    if(!Region(x,y))return 0.;
    const double v=(y-Upper)*.6;
    int j=FMath::Clamp(int(v),0,Ht-2);
    if(j>0&&y<Lines[Stride*j*Wd+1])--j;
    if(j<Ht-2&&y>Lines[Stride*(j+1)*Wd+1])++j;
    const float* cur=Lines.GetData()+Stride*j*Wd;
    const float* down=cur+Wd*Stride;
    const double b=(y-cur[1])/(down[1]-cur[1]);
    const double lo=FMath::Lerp(double(cur[0]),double(down[0]),b);
    const double hi=FMath::Lerp(double(cur[(Wd-1)*Stride]),double(down[(Wd-1)*Stride]),b);
    if(x<lo||x>hi||hi-lo<.1)return 0.;
    const int i=FMath::Clamp(int((Wd-1)*(x-lo)/(hi-lo)),0,Wd-2);
    cur+=i*Stride;down+=i*Stride;
    // Diagonal from the left vertex on this row to the right vertex
    // one row downstream. Test the two planar pieces independently.
    const double mid=FMath::Lerp(double(cur[0]),double(down[Stride]),b);
    const double level=FMath::Lerp(double(cur[2]),double(down[Stride+2]),b);
    const float* r=x>=mid?cur:down;
    const double dx=FMath::Max(.01,double(r[Stride]-r[0]));
    return level+(x-mid)*(r[Stride+2]-r[2])/dx;
}
}
