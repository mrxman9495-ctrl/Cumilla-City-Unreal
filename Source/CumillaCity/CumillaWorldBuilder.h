#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CumillaNPC.h"
#include "CumillaWorldBuilder.generated.h"

class UStaticMesh;
class UMaterialInterface;

USTRUCT()
struct FCumillaMover
{
    GENERATED_BODY()
    UPROPERTY() AActor* Actor = nullptr;
    float Speed = 0.f;
    float LaneY = 0.f;
    float MinX = -6000.f;
    float MaxX = 12500.f;
    float Phase = 0.f;
    bool bPedestrian = false;
    bool bRoute = false;      // follows CumillaRoutePoints() winding road
    int32 RouteIndex = 0;
    float RouteDir = 1.f;
};

/** Procedural original Kandirpar slice: road, gate, shops, traffic, people.
 *  Everything is built from engine basic shapes + dynamic materials, so the
 *  project needs no external assets to open. Placeholder geometry only;
 *  photorealism needs real GLB models, photo PBR textures and skeletal
 *  animation later. */
UCLASS()
class CUMILLACITY_API ACumillaWorldBuilder : public AActor
{
    GENERATED_BODY()
public:
    ACumillaWorldBuilder();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

private:
    UStaticMesh* CubeMesh = nullptr;
    UStaticMesh* SphereMesh = nullptr;
    UStaticMesh* CylinderMesh = nullptr;
    UStaticMesh* ConeMesh = nullptr;
    UMaterialInterface* BaseMaterial = nullptr;
    TMap<FString, UMaterialInterface*> MaterialCache;
    TArray<FCumillaMover> Movers;
    bool bBuilt = false;

    UMaterialInterface* Mat(const FLinearColor& Color);
    AActor* Box(const FVector& Pos, const FVector& Size, const FLinearColor& Color,
                const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = false);
    AActor* Shape(UStaticMesh* Mesh, const FVector& Pos, const FVector& Scale,
                  const FLinearColor& Color, const FRotator& Rot = FRotator::ZeroRotator);
    void Sign(const FString& Text, const FVector& Pos, float Width, const FLinearColor& Bg,
              const FLinearColor& Fg, float YawDeg);
    void Building(float X, float Y, float W, float D, float H, const FLinearColor& Color,
                  const FString& SignText, const FLinearColor& SignColor);
    void Tree(float X, float Y, float S);
    void Lamp(float X, float Y);
    AActor* Vehicle(const FString& Kind, float X, float LaneY, float Dir);
    AActor* Pedestrian(float X, float Y, const FCumillaNpcStyle& Style);
    void BuildWorld();
    void BuildOsmDistrict();
    void BuildStadium(const FVector& Center);
};
