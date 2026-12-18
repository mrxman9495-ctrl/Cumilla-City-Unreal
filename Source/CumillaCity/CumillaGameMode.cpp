#include "CumillaGameMode.h"
#include "CumillaPlayerCharacter.h"
#include "CumillaWorldBuilder.h"
#include "CumillaHUD.h"

ACumillaGameMode::ACumillaGameMode()
{
    DefaultPawnClass = ACumillaPlayerCharacter::StaticClass();
    HUDClass = ACumillaHUD::StaticClass();
}

void ACumillaGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (GetWorld())
        GetWorld()->SpawnActor<ACumillaWorldBuilder>(FVector::ZeroVector, FRotator::ZeroRotator);
}
