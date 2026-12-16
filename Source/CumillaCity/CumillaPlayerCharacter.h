#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CumillaPlayerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

UENUM(BlueprintType)
enum class ECumillaOutfit : uint8
{
    BunnySuit,
    TattooStreet,
    WhitePlaid,
    ArifCasual
};

UCLASS()
class CUMILLACITY_API ACumillaPlayerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ACumillaPlayerCharacter();
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Cumilla|Outfit")
    ECumillaOutfit CurrentOutfit = ECumillaOutfit::BunnySuit;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    USpringArmComponent* CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    UCameraComponent* FollowCamera;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
    UInputMappingContext* DefaultMappingContext;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
    UInputAction* MoveAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
    UInputAction* LookAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Input")
    UInputAction* JumpAction;

    void Move(const struct FInputActionValue& Value);
    void Look(const struct FInputActionValue& Value);
};
