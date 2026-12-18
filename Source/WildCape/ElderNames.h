#pragma once
#include "CoreMinimal.h"
namespace Cape {
inline FString ElderKey(int kind){
    static constexpr const TCHAR* Names[]={TEXT("Plant_MistSpire"),TEXT("Plant_SoundSpruce"),TEXT("Plant_SplitCrown"),TEXT("Plant_RainLeaf")};
    return Names[kind];
}
}
