#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "StrataCommandlet.generated.h"

UCLASS()
class WILDCAPE_API UStrataCommandlet : public UCommandlet {
 GENERATED_BODY()
public:
 UStrataCommandlet();
 virtual int32 Main(const FString& Parameters) override;
};