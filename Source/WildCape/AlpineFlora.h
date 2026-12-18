#pragma once
#include "CapeField.h"
namespace Cape {
inline constexpr const TCHAR* AlpineNames[]={
    TEXT("Picea_abies"),TEXT("Picea_columnar"),TEXT("Picea_flag"),
    TEXT("Abies_alba"),TEXT("Acer_pseudoplatanus"),TEXT("Alnus_alnobetula"),
    TEXT("Rhododendron_hirsutum"),TEXT("Vaccinium_myrtillus"),
    TEXT("Gentiana_clusii"),TEXT("Carex_ferruginea")};
inline constexpr int AlpineTrees=5,AlpineCount=UE_ARRAY_COUNT(AlpineNames);
inline constexpr float AlpineHT[]={25.2f,19.3f,10.8f,24.3f,15.2f};
inline constexpr float AlpineCR[]={4.05f,2.95f,2.86f,4.27f,4.66f};
inline FString FloraName(int i){return FString(TEXT("Plant_"))+AlpineNames[i];}

struct FHabitat {
    float High=0,Shade=0,Moist=0,Wind=0,Soil=0,Cover=0,Line=0,Run=0;
};
// A local climatic gradient for the translated massif. Snow chutes cut the
// forest along the fall line. Raised ribs have less soil and hotter summers.
inline FHabitat AlpineSite(float x,float y,float z,const FVector& n){
    float wood=T(x-380,y,137)+.67f*T(y,x+640,52);
    float broad=T(x+.52f*y,y-.42f*x,320), lee=T(x+186,y,98);
    float swale=T(x+244,y-76,26)+.47f*T(y+280,x,87);
    float spine=T(x+73,y-52,54);
    float ribbon=T(x*.31f,y+.17f*x+32*lee,39);
    FHabitat s;
    s.Wind=S(.52f+.29f*n.Y-.16f*n.X+.5f*spine-.41f*lee+.17f*broad);
    s.Run=Ramp(.082f,.012f,FMath::Abs(ribbon+.23f*spine))*Ramp(192,452,z)*Ramp(.979,.76,n.Z);
    s.Moist=S(.44f+.37f*swale+.27f*lee-.36f*n.X+.12f*wood-.11f*s.Wind+.34f*s.Run);
    s.Soil=Ramp(.569f,.864f,n.Z+.098f*swale-.041f*spine);
    s.Line=627.f+85*lee+98*broad+33*spine+40*n.X-125*s.Wind-97*s.Run;
    s.High=Ramp(s.Line-252,s.Line+35,z);
    s.Shade=wood+.51f*broad+.34f*T(x,y,17)+.28f*lee-.34*s.Wind;
    s.Cover=Ramp(-.62f,.12f,s.Shade-.245f*s.High)*s.Soil*
        (1.f-Ramp(s.Line-111,s.Line+61,z))*(1.f-.975f*s.Run);
    return s;
}
}
