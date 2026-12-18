#pragma once
#include "CoreMinimal.h"
namespace Cape {
struct FEastSite { int X,Y; double Scale; };
// Positions are metres. Giants are baked at unit actor scale because
// individual stilt roots and buttresses adapt to the actual ground.
inline constexpr FEastSite SacredSites[]={
    {240,-1630,1.0},{2440,2890,.572},{5540,-2430,.517},
    {-280,-630,1.0},{3380,-3050,.605},{2200,2710,.55}
};
inline constexpr int FormsPerTaxon=3, EastCount=15;
inline FString EastName(int i){
    static constexpr const TCHAR* species[]={TEXT("Podocarpus"),TEXT("Ficus"),TEXT("Metasequoia"),TEXT("Ginkgo"),TEXT("Yulania")};
    return FString::Printf(TEXT("Plant_East_%s_%02d"),species[i/FormsPerTaxon],i%FormsPerTaxon+1);
}
}
