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
    ECumillaOutfit CurrentOutfit = ECumillaOutfit::ArifCasual;

    int32 Money = 2500;
    virtual void Tick(float DeltaSeconds) override;
    void SetTouchMove(const FVector2D& V) { TouchMove = V; }
    void SetSprint(bool bOn) { bSprint = bOn; }
    void ToggleCrouch();
    void DoPunch();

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

    FVector2D TouchMove = FVector2D::ZeroVector;
    bool bSprint = false;
    bool bKeyboardSprint = false;
    bool bCrouching = false;
    float PunchTimer = 0.f;
    bool bMissionDone = false;
    class USceneComponent* RightArmPivot = nullptr;
    // Hero part colours, applied as dynamic materials in BeginPlay
    // (UMaterialInstanceDynamic cannot be created in the constructor).
    TArray<TPair<class UStaticMeshComponent*, FLinearColor>> HeroParts;
    class UMaterialInterface* HeroBaseMaterial = nullptr;
    int32 HeroPartCounter = 0;
    void BuildHeroVisual();
    void Move(const struct FInputActionValue& Value);
    void Look(const struct FInputActionValue& Value);
};
