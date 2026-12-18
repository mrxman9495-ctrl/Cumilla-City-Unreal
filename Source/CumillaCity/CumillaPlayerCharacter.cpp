#include "CumillaPlayerCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "CumillaRoute.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

ACumillaPlayerCharacter::ACumillaPlayerCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
    GetCharacterMovement()->JumpZVelocity = 650.f;
    GetCharacterMovement()->AirControl = 0.35f;
    GetCharacterMovement()->MaxWalkSpeed = 520.f;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 420.f;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 9.f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    BuildHeroVisual();
}

void ACumillaPlayerCharacter::BeginPlay()
{
    Super::BeginPlay();
    for (auto& PartColor : HeroParts)
    {
        if (!PartColor.Key || !HeroBaseMaterial) continue;
        if (UMaterialInstanceDynamic* MID =
                UMaterialInstanceDynamic::Create(HeroBaseMaterial, this))
        {
            MID->SetVectorParameterValue(TEXT("Color"), PartColor.Value);
            PartColor.Key->SetMaterial(0, MID);
        }
    }
    if (APlayerController* PC = Cast<APlayerController>(Controller))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
            ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            if (DefaultMappingContext)
            {
                Subsystem->AddMappingContext(DefaultMappingContext, 0);
            }
        }
    }
}

void ACumillaPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        if (MoveAction) Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ACumillaPlayerCharacter::Move);
        if (LookAction) Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ACumillaPlayerCharacter::Look);
        if (JumpAction)
        {
            Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
            Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
        }
    }
}

void ACumillaPlayerCharacter::Move(const FInputActionValue& Value)
{
    const FVector2D Movement = Value.Get<FVector2D>();
    if (!Controller) return;
    const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Movement.Y);
    AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Movement.X);
}

void ACumillaPlayerCharacter::Look(const FInputActionValue& Value)
{
    const FVector2D LookAxis = Value.Get<FVector2D>();
    AddControllerYawInput(LookAxis.X);
    AddControllerPitchInput(LookAxis.Y);
}


// Original hero visual from basic shapes: black XENO hoodie (white X on the
// back), black cargo, white sneakers. Placeholder until a skeletal mesh.
void ACumillaPlayerCharacter::BuildHeroVisual()
{
    UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    HeroBaseMaterial = LoadObject<UMaterialInterface>(
        nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Cube || !HeroBaseMaterial) return;
    auto Part = [&](USceneComponent* Parent, UStaticMesh* Mesh, const FVector& Pos,
                    const FVector& Size, const FLinearColor& Color,
                    const FRotator& Rot = FRotator::ZeroRotator) {
        UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(
            *FString::Printf(TEXT("HeroPart%d"), HeroPartCounter++));
        C->SetStaticMesh(Mesh);
        HeroParts.Emplace(C, Color); // material applied in BeginPlay
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetupAttachment(Parent ? Parent : RootComponent);
        C->SetRelativeLocation(Pos);
        C->SetRelativeRotation(Rot);
        C->SetRelativeScale3D(Size / 100.f);
        return C;
    };
    const FLinearColor Hoodie(0.05f, 0.05f, 0.07f);
    const FLinearColor Skin(0.55f, 0.36f, 0.24f);
    Part(nullptr, Cube, FVector(0, 0, 18), FVector(46, 62, 78), Hoodie);          // torso
    Part(nullptr, Cube, FVector(-14, 0, 52), FVector(30, 52, 34), Hoodie);        // hood
    Part(nullptr, Sphere, FVector(2, 0, 82), FVector(40, 40, 46), Skin);          // head
    Part(nullptr, Cube, FVector(-6, 0, 102), FVector(38, 42, 18),
         FLinearColor(0.06f, 0.05f, 0.05f));                                      // hair
    // White X on the back of the hoodie.
    Part(nullptr, Cube, FVector(-25, 0, 26), FVector(4, 16, 66), FLinearColor::White,
         FRotator(0, 0, 38));
    Part(nullptr, Cube, FVector(-25, 0, 26), FVector(4, 16, 66), FLinearColor::White,
         FRotator(0, 0, -38));
    Part(nullptr, Cube, FVector(0, 17, -48), FVector(34, 26, 62),
         FLinearColor(0.09f, 0.09f, 0.11f));                                      // cargo legs
    Part(nullptr, Cube, FVector(0, -17, -48), FVector(34, 26, 62),
         FLinearColor(0.09f, 0.09f, 0.11f));
    Part(nullptr, Cube, FVector(8, 17, -86), FVector(46, 24, 14), FLinearColor::White);
    Part(nullptr, Cube, FVector(8, -17, -86), FVector(46, 24, 14), FLinearColor::White);
    Part(nullptr, Cube, FVector(0, -42, 22), FVector(30, 20, 70), Hoodie);        // left arm
    RightArmPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightArmPivot"));
    RightArmPivot->SetupAttachment(RootComponent);
    RightArmPivot->SetRelativeLocation(FVector(0, 42, 48));
    Part(RightArmPivot, Cube, FVector(0, 0, -30), FVector(30, 20, 70), Hoodie);   // right arm
}

void ACumillaPlayerCharacter::ToggleCrouch()
{
    bCrouching = !bCrouching;
    if (bCrouching) Crouch(); else UnCrouch();
}

void ACumillaPlayerCharacter::DoPunch()
{
    if (PunchTimer <= 0.f) PunchTimer = 0.38f;
}

void ACumillaPlayerCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = Cast<APlayerController>(Controller);
    FVector2D Input = TouchMove;
    if (PC)
    {
        if (PC->IsInputKeyDown(EKeys::W)) Input.Y += 1.f;
        if (PC->IsInputKeyDown(EKeys::S)) Input.Y -= 1.f;
        if (PC->IsInputKeyDown(EKeys::D)) Input.X += 1.f;
        if (PC->IsInputKeyDown(EKeys::A)) Input.X -= 1.f;
        if (PC->WasInputKeyJustPressed(EKeys::SpaceBar)) Jump();
        if (PC->WasInputKeyJustPressed(EKeys::C)) ToggleCrouch();
        if (PC->WasInputKeyJustPressed(EKeys::F)) DoPunch();
        bKeyboardSprint = PC->IsInputKeyDown(EKeys::LeftShift);
    }
    if (Input.Size() > 1.f) Input = Input.GetSafeNormal();
    GetCharacterMovement()->MaxWalkSpeed =
        bCrouching ? 240.f : ((bSprint || bKeyboardSprint) ? 820.f : 520.f);
    if (!Input.IsNearlyZero() && Controller)
    {
        const FRotator YawRot(0.f, Controller->GetControlRotation().Yaw, 0.f);
        AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), Input.Y);
        AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), Input.X);
    }
    if (PunchTimer > 0.f)
    {
        PunchTimer -= DeltaSeconds;
        if (RightArmPivot)
        {
            const float Swing = FMath::Sin((0.38f - PunchTimer) / 0.38f * PI);
            RightArmPivot->SetRelativeRotation(FRotator(-95.f * Swing, 0.f, 0.f));
        }
    }
    else if (RightArmPivot)
    {
        RightArmPivot->SetRelativeRotation(FRotator::ZeroRotator);
    }
    // Mission complete at Circuit House (end of the real OSM route).
    if (!bMissionDone && CumillaRoutePoints().Num() > 0)
    {
        const FVector2D Goal = CumillaRoutePoints().Last();
        if (FVector2D::Distance(FVector2D(GetActorLocation()), Goal) < 900.f)
        {
            bMissionDone = true;
            Money += 500;
        }
    }
}
