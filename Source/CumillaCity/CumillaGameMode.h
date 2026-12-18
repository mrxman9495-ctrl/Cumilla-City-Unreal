#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CumillaGameMode.generated.h"

UCLASS()
class CUMILLACITY_API ACumillaGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ACumillaGameMode();
    virtual void BeginPlay() override;
};
