#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "XRMakeCommandlet.generated.h"

UCLASS()
class WILDCAPE_API UXRMakeCommandlet : public UCommandlet {
 GENERATED_BODY()
public:
 UXRMakeCommandlet();
 int32 Main(const FString& Params) override;
};
