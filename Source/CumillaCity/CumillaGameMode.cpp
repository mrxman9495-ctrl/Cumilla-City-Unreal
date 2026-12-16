#include "CumillaGameMode.h"
#include "CumillaPlayerCharacter.h"

ACumillaGameMode::ACumillaGameMode()
{
    DefaultPawnClass = ACumillaPlayerCharacter::StaticClass();
}
