#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "CumillaHUD.generated.h"

class ACumillaPlayerCharacter;

/** Code-only GTA-style HUD: YASIN Lv.1, money, stars, mission, minimap with
 *  the real OSM winding route, analog joystick, drag camera and
 *  JUMP/SPRINT/CROUCH/PUNCH touch buttons. No emoji, no fake buttons. */
UCLASS()
class CUMILLACITY_API ACumillaHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    virtual void Tick(float DeltaSeconds) override;

private:
    struct FTouchTrack { bool bActive = false; FVector2D Start = FVector2D::ZeroVector;
                         FVector2D Pos = FVector2D::ZeroVector; int32 Role = 0; };
    // Role: 0 none, 1 joystick, 2 camera, 3 jump, 4 sprint, 5 crouch, 6 punch, 7 pause
    FTouchTrack Touches[6];
    FVector2D JoyVector = FVector2D::ZeroVector;
    bool bPaused = false;
    TArray<TArray<FVector2D>> MinimapRoads;
    bool bMinimapLoaded = false;

    ACumillaPlayerCharacter* Hero() const;
    void LoadMinimapRoads();
    FVector2D WorldToMinimap(const FVector2D& World, const FVector2D& Center,
                             float Scale) const;
};
