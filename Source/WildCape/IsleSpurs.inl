// Two nested pitches on the Ming River. This atlas is empty in the
// hanging lake and at the entrance of the water-curtain cave. One source
// for the Nanite shoreline, channel surface, flight and swimming queries.
namespace Spill {
inline constexpr int NX=1121,NY=1601,Count=NX*NY;
inline TArray<uint16> Land,Wash;
inline TArray<uint8> Aeration,Direction;
inline bool Fits(double x,double y){
    return x>=6100.&&x<=7500.&&y>=175.&&y<=2175.&&!(x<6750.&&y>1025.&&y<1325.);
}
inline bool Init(){
    TArray<uint8> raw;
    if(!FFileHelper::LoadFileToArray(raw,*(FPaths::ProjectContentDir()/TEXT("Survey/Longqi/ValleySide.bin")))||
       raw.Num()!=Count*6+24)return false;
    const auto* h=reinterpret_cast<const uint32*>(raw.GetData());
    if(h[0]!=0x4354564c||h[1]!=6100||h[2]!=175||h[3]!=NX||h[4]!=NY||h[5]!=32)return false;
    int k=24;
    auto load=[&](auto& field){
       field.SetNumUninitialized(Count);
       const int bytes=Count*sizeof(field[0]);
       FMemory::Memcpy(field.GetData(),raw.GetData()+k,bytes);
       k+=bytes;
    };
    load(Land);load(Wash);load(Aeration);load(Direction);
    return true;
}
inline bool In(double x,double y){return Fits(x,y)&&Land.Num()==Count;}
inline float Floor(float x,float y){
    return .03125f*Interpolate(Land,NX,FMath::Clamp((x-6100.f)*.8f,0.f,1119.9998f),
        FMath::Clamp((y-175.f)*.8f,0.f,1599.9998f));
}
inline float Stage(double x,double y){
    if(!In(x,y))return 0.f;
    const double a=FMath::Clamp((x-6100.)*.8,.0,1119.99999),b=FMath::Clamp((y-175.)*.8,.0,1599.99999);
    const int i=int(a),j=int(b);
    const uint16* row=Wash.GetData()+i+j*NX;
    if(!row[0]||!row[1]||!row[NX]||!row[NX+1])return 0.f;
    const double s=a-i,t=b-j;
    const double surface=(row[0]*(1.-FMath::Max(s,t))+row[NX+1]*FMath::Min(s,t)+
        (s>t?row[1]*(s-t):row[NX]*(t-s)))*.03125;
    // In a dry cell the riverbed and the vegetation own the surface.
    return Floor(x,y)>surface+.27?0.f:float(surface);
}
inline bool Floodway(double x,double y,double pad){
    if(!In(x,y))return false;
    const int i=FMath::Clamp(FMath::RoundToInt32((x-6100.)*.8),0,NX-1);
    const int j=FMath::Clamp(FMath::RoundToInt32((y-175.)*.8),0,NY-1);
    const int k=i+j*NX;
    if(Wash[k]>0&&Land[k]<Wash[k]+32.*pad)return true;
    return Aeration[k]>190;
}
}
