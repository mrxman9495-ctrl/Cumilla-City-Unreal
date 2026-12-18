#include "CumillaWorldBuilder.h"
#include "CumillaRoute.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

ACumillaWorldBuilder::ACumillaWorldBuilder()
{
    PrimaryActorTick.bCanEverTick = true;
}

UMaterialInterface* ACumillaWorldBuilder::Mat(const FLinearColor& Color)
{
    const FString Key = Color.ToString();
    if (UMaterialInterface** Found = MaterialCache.Find(Key)) return *Found;
    if (!BaseMaterial) return nullptr;
    UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
    if (MID) MID->SetVectorParameterValue(TEXT("Color"), Color);
    MaterialCache.Add(Key, MID);
    return MID;
}

AActor* ACumillaWorldBuilder::Shape(UStaticMesh* Mesh, const FVector& Pos, const FVector& Scale,
                                   const FLinearColor& Color, const FRotator& Rot)
{
    if (!Mesh || !GetWorld()) return nullptr;
    AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(Pos, Rot);
    if (!A) return nullptr;
    UStaticMeshComponent* C = A->GetStaticMeshComponent();
    C->SetStaticMesh(Mesh);
    C->SetMaterial(0, Mat(Color));
    C->SetMobility(EComponentMobility::Movable);
    A->SetActorScale3D(Scale);
    return A;
}

AActor* ACumillaWorldBuilder::Box(const FVector& Pos, const FVector& Size, const FLinearColor& Color,
                                 const FRotator& Rot, bool bCollide)
{
    AActor* A = Shape(CubeMesh, Pos, Size / 100.f, Color, Rot);
    if (A && bCollide)
    {
        if (AStaticMeshActor* SMA = Cast<AStaticMeshActor>(A))
            SMA->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
    }
    else if (A)
    {
        if (AStaticMeshActor* SMA = Cast<AStaticMeshActor>(A))
            SMA->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    return A;
}

void ACumillaWorldBuilder::Sign(const FString& Text, const FVector& Pos, float Width,
                               const FLinearColor& Bg, const FLinearColor& Fg, float YawDeg)
{
    if (!GetWorld()) return;
    const FRotator Rot(0.f, YawDeg, 0.f);
    Box(Pos, FVector(Width, 24.f, 130.f), Bg, Rot);
    const FVector Fwd = Rot.Vector();
    ATextRenderActor* T = GetWorld()->SpawnActor<ATextRenderActor>(Pos + Fwd * 16.f, Rot);
    if (!T) return;
    UTextRenderComponent* TC = T->GetTextRender();
    TC->SetText(FText::FromString(Text));
    TC->SetTextRenderColor(Fg.ToFColor(true));
    TC->SetWorldSize(88.f);
    TC->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
    TC->SetVerticalAlignment(EVerticalTextAligment::EVRTA_TextCenter);
}

void ACumillaWorldBuilder::Building(float X, float Y, float W, float D, float H,
                                   const FLinearColor& Color, const FString& SignText,
                                   const FLinearColor& SignColor)
{
    const float FaceDir = (Y > 0.f) ? -1.f : 1.f;
    Box(FVector(X, Y, H * 0.5f), FVector(W, D, H), Color, FRotator::ZeroRotator, true);
    Box(FVector(X, Y, H + 25.f), FVector(W + 60.f, D + 60.f, 50.f), Color * 0.72f);
    // Window strips (dark glass, some warm lit) on the road face.
    const int32 Rows = FMath::Max(1, int32(H / 320.f));
    const int32 Cols = FMath::Max(2, int32(W / 260.f));
    for (int32 r = 0; r < Rows; ++r)
        for (int32 c = 0; c < Cols; ++c)
        {
            const bool bLit = ((r * 7 + c * 3 + int32(X)) % 5) == 0;
            Box(FVector(X - W * 0.5f + (c + 0.5f) * W / Cols,
                        Y + FaceDir * (D * 0.5f + 6.f), 260.f + r * 320.f),
                FVector(150.f, 12.f, 190.f),
                bLit ? FLinearColor(1.f, 0.78f, 0.42f) : FLinearColor(0.10f, 0.20f, 0.30f));
        }
    if (!SignText.IsEmpty())
        Sign(SignText, FVector(X, Y + FaceDir * (D * 0.5f + 30.f), 430.f),
             FMath::Min(W * 0.92f, 1500.f), SignColor, FLinearColor::White,
             FaceDir > 0.f ? 90.f : -90.f);
    // Shopfront glass + awning at street level.
    Box(FVector(X, Y + FaceDir * (D * 0.5f + 10.f), 150.f), FVector(W * 0.8f, 16.f, 300.f),
        FLinearColor(0.35f, 0.55f, 0.62f));
    Box(FVector(X, Y + FaceDir * (D * 0.5f + 90.f), 330.f), FVector(W * 0.86f, 190.f, 14.f),
        SignColor, FRotator(FaceDir * 12.f, 0.f, 0.f));
}

void ACumillaWorldBuilder::Tree(float X, float Y, float S)
{
    Shape(CylinderMesh, FVector(X, Y, 170.f * S), FVector(0.35f * S, 0.35f * S, 3.4f * S),
          FLinearColor(0.32f, 0.22f, 0.14f));
    const FLinearColor Leaf(0.13f, 0.42f, 0.18f);
    Shape(SphereMesh, FVector(X, Y, 430.f * S), FVector(3.4f * S, 3.4f * S, 2.9f * S), Leaf);
    Shape(SphereMesh, FVector(X + 110.f * S, Y + 60.f * S, 360.f * S),
          FVector(2.3f * S, 2.3f * S, 2.f * S), Leaf * 1.15f);
    Shape(SphereMesh, FVector(X - 110.f * S, Y - 50.f * S, 375.f * S),
          FVector(2.4f * S, 2.4f * S, 2.1f * S), Leaf * 0.88f);
}

void ACumillaWorldBuilder::Lamp(float X, float Y)
{
    Shape(CylinderMesh, FVector(X, Y, 300.f), FVector(0.14f, 0.14f, 6.f),
          FLinearColor(0.25f, 0.27f, 0.30f));
    Shape(SphereMesh, FVector(X, Y, 615.f), FVector(0.42f, 0.42f, 0.42f),
          FLinearColor(1.f, 0.88f, 0.58f));
}

static AActor* AttachBox(ACumillaWorldBuilder* Self, AActor* Parent, UStaticMesh* Mesh,
                         UMaterialInterface* Material, const FVector& LocalPos,
                         const FVector& Size, const FRotator& Rot = FRotator::ZeroRotator)
{
    UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Parent);
    C->SetStaticMesh(Mesh);
    C->SetMaterial(0, Material);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->RegisterComponent();
    C->AttachToComponent(Parent->GetRootComponent(),
                         FAttachmentTransformRules::KeepRelativeTransform);
    C->SetRelativeLocation(LocalPos);
    C->SetRelativeRotation(Rot);
    C->SetRelativeScale3D(Size / 100.f);
    return Parent;
}

AActor* ACumillaWorldBuilder::Vehicle(const FString& Kind, float X, float LaneY, float Dir)
{
    AActor* Root = GetWorld()->SpawnActor<AActor>(FVector(X, LaneY, 0.f),
                                                  FRotator(0.f, Dir > 0.f ? 0.f : 180.f, 0.f));
    if (!Root) return nullptr;
    USceneComponent* Scene = NewObject<USceneComponent>(Root);
    Root->SetRootComponent(Scene);
    Scene->RegisterComponent();
    auto B = [&](const FVector& P, const FVector& S, const FLinearColor& C,
                 const FRotator& R = FRotator::ZeroRotator) {
        AttachBox(this, Root, CubeMesh, Mat(C), P, S, R);
    };
    auto Wheel = [&](float WX, float WY, float R) {
        UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Root);
        C->SetStaticMesh(CylinderMesh);
        C->SetMaterial(0, Mat(FLinearColor(0.05f, 0.05f, 0.06f)));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->RegisterComponent();
        C->AttachToComponent(Root->GetRootComponent(),
                             FAttachmentTransformRules::KeepRelativeTransform);
        C->SetRelativeLocation(FVector(WX, WY, R));
        C->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
        C->SetRelativeScale3D(FVector(R * 2.f / 100.f, R * 2.f / 100.f, 0.28f));
    };
    const FLinearColor Glass(0.10f, 0.22f, 0.34f);
    if (Kind == TEXT("bus"))
    {
        B(FVector(0, 0, 190), FVector(1050, 260, 300), FLinearColor(0.78f, 0.14f, 0.12f));
        B(FVector(0, 0, 300), FVector(1000, 266, 90), Glass);
        B(FVector(0, 0, 85), FVector(1060, 266, 60), FLinearColor(0.92f, 0.90f, 0.86f));
        Wheel(360, 125, 52); Wheel(360, -125, 52); Wheel(-360, 125, 52); Wheel(-360, -125, 52);
    }
    else if (Kind == TEXT("cng"))
    {
        B(FVector(0, 0, 95), FVector(300, 150, 130), FLinearColor(0.08f, 0.55f, 0.25f));
        B(FVector(-15, 0, 195), FVector(250, 146, 90), FLinearColor(0.12f, 0.16f, 0.14f));
        B(FVector(120, 0, 80), FVector(90, 130, 90), FLinearColor(0.08f, 0.48f, 0.22f));
        Wheel(105, 70, 34); Wheel(-105, 70, 34); Wheel(-105, -70, 34);
    }
    else if (Kind == TEXT("bike"))
    {
        B(FVector(0, 0, 75), FVector(210, 36, 55), FLinearColor(0.10f, 0.10f, 0.12f));
        B(FVector(-15, 0, 135), FVector(60, 52, 95), FLinearColor(0.16f, 0.30f, 0.62f)); // rider
        Wheel(88, 0, 36); Wheel(-88, 0, 36);
    }
    else if (Kind == TEXT("rickshaw"))
    {
        B(FVector(-30, 0, 105), FVector(190, 140, 120), FLinearColor(0.85f, 0.55f, 0.10f));
        B(FVector(-30, 0, 195), FVector(200, 150, 45), FLinearColor(0.72f, 0.16f, 0.14f));
        B(FVector(105, 0, 80), FVector(70, 40, 90), FLinearColor(0.20f, 0.22f, 0.25f));
        Wheel(120, 0, 34); Wheel(-95, 72, 36); Wheel(-95, -72, 36);
    }
    else // sedan
    {
        B(FVector(0, 0, 78), FVector(470, 190, 105), FLinearColor(0.06f, 0.06f, 0.08f));
        B(FVector(-25, 0, 155), FVector(250, 176, 72), Glass);
        B(FVector(238, 55, 82), FVector(14, 52, 26), FLinearColor(1.f, 0.92f, 0.66f));
        B(FVector(238, -55, 82), FVector(14, 52, 26), FLinearColor(1.f, 0.92f, 0.66f));
        B(FVector(-238, 55, 88), FVector(14, 52, 24), FLinearColor(0.85f, 0.10f, 0.10f));
        B(FVector(-238, -55, 88), FVector(14, 52, 24), FLinearColor(0.85f, 0.10f, 0.10f));
        Wheel(155, 92, 40); Wheel(155, -92, 40); Wheel(-155, 92, 40); Wheel(-155, -92, 40);
    }
    return Root;
}

AActor* ACumillaWorldBuilder::Pedestrian(float X, float Y, const FCumillaNpcStyle& Style)
{
    AActor* Root = GetWorld()->SpawnActor<AActor>(FVector(X, Y, 0.f), FRotator::ZeroRotator);
    if (!Root) return nullptr;
    USceneComponent* Scene = NewObject<USceneComponent>(Root);
    Root->SetRootComponent(Scene);
    Scene->RegisterComponent();
    auto B = [&](const FVector& P, const FVector& Sz, const FLinearColor& C) {
        AttachBox(this, Root, CubeMesh, Mat(C), P, Sz);
    };
    const float S = Style.HeightScale;
    const FLinearColor Skin(0.55f, 0.36f, 0.24f);
    const float TopH = Style.bLongTop ? 118.f : 82.f;
    const float TopZ = Style.bLongTop ? 105.f : 122.f;
    B(FVector(0, 0, TopZ * S), FVector(42, 58, TopH) * S, Style.Top);       // panjabi/shirt/sari
    B(FVector(0, 0, 38 * S), FVector(38, 50, 76) * S, Style.Bottom);        // pajama/lungi/pants
    B(FVector(0, 38 * S, 108 * S), FVector(30, 20, 92) * S, Style.Top * 0.92f);  // arms
    B(FVector(0, -38 * S, 108 * S), FVector(30, 20, 92) * S, Style.Top * 0.92f);
    if (Style.bBackpack)
        B(FVector(-30 * S, 0, 125 * S), FVector(22, 44, 62) * S, Style.Accent);
    if (Style.Role == ECumillaNpcRole::Rickshawala ||
        Style.Role == ECumillaNpcRole::FruitVendor)
        B(FVector(0, 0, 168 * S), FVector(44, 60, 14) * S, Style.Accent);   // gamchha on shoulder
    UStaticMeshComponent* Head = NewObject<UStaticMeshComponent>(Root);
    Head->SetStaticMesh(SphereMesh);
    Head->SetMaterial(0, Mat(Skin));
    Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Head->RegisterComponent();
    Head->AttachToComponent(Root->GetRootComponent(),
                            FAttachmentTransformRules::KeepRelativeTransform);
    Head->SetRelativeLocation(FVector(0, 0, 188 * S));
    Head->SetRelativeScale3D(FVector(0.46f, 0.46f, 0.52f) * S);
    if (Style.bHeadCover)
        B(FVector(-2 * S, 0, 206 * S), FVector(44, 50, 30) * S, Style.Accent); // tupi / hijab cover
    else
        B(FVector(-4 * S, 0, 214 * S), FVector(40, 46, 20) * S,
          FLinearColor(0.06f, 0.05f, 0.05f));                                   // hair
    return Root;
}

void ACumillaWorldBuilder::BeginPlay()
{
    Super::BeginPlay();
    if (!bBuilt)
    {
        bBuilt = true;
        BuildWorld();
    }
}

void ACumillaWorldBuilder::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    for (FCumillaMover& M : Movers)
    {
        if (!M.Actor) continue;
        if (M.bRoute)
        {
            const TArray<FVector2D>& Route = CumillaRoutePoints();
            if (Route.Num() < 2) continue;
            int32 Next = M.RouteIndex + int32(M.RouteDir);
            if (Next < 0 || Next >= Route.Num())
            {
                M.RouteDir *= -1.f;
                Next = M.RouteIndex + int32(M.RouteDir);
            }
            const FVector Target(Route[Next].X, Route[Next].Y, 0.f);
            FVector P = M.Actor->GetActorLocation();
            const FVector To = Target - P;
            const float Dist = To.Size2D();
            if (Dist < 60.f) { M.RouteIndex = Next; continue; }
            const FVector Step = To.GetSafeNormal2D() * FMath::Min(Dist, M.Speed * DeltaSeconds);
            P += Step;
            M.Actor->SetActorLocation(P);
            M.Actor->SetActorRotation(FRotator(
                0.f, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)), 0.f));
            continue;
        }
        FVector P = M.Actor->GetActorLocation();
        P.X += M.Speed * DeltaSeconds;
        if (P.X > M.MaxX) P.X = M.MinX;
        if (P.X < M.MinX) P.X = M.MaxX;
        if (M.bPedestrian)
        {
            M.Phase += DeltaSeconds * 7.f;
            P.Z = FMath::Abs(FMath::Sin(M.Phase)) * 7.f;
            M.Actor->SetActorRotation(FRotator(0.f, M.Speed > 0.f ? 0.f : 180.f, 0.f));
        }
        M.Actor->SetActorLocation(P);
    }
}

void ACumillaWorldBuilder::BuildWorld()
{
    CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    SphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    CylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    ConeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
    BaseMaterial = LoadObject<UMaterialInterface>(
        nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!CubeMesh || !BaseMaterial) return;

    // Light, sky, fog (kept light for Mali GPUs).
    if (ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(
            FVector(0, 0, 4000), FRotator(-52.f, 35.f, 0.f)))
        Sun->GetLightComponent()->SetIntensity(3.2f);
    GetWorld()->SpawnActor<ASkyLight>(FVector(0, 0, 3000), FRotator::ZeroRotator);
    GetWorld()->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator);
    GetWorld()->SpawnActor<APlayerStart>(FVector(-400.f, 320.f, 140.f), FRotator(0.f, 0.f, 0.f));

    const FLinearColor Asphalt(0.16f, 0.17f, 0.19f);
    const FLinearColor Concrete(0.66f, 0.64f, 0.58f);
    const FLinearColor Grass(0.20f, 0.46f, 0.22f);

    // Ground + main road (X axis), footpaths, kerbs, median hedge + railing.
    Box(FVector(3200, 0, -60), FVector(21000, 9000, 100), Grass, FRotator::ZeroRotator, true);
    Box(FVector(3200, 0, 2), FVector(19500, 1400, 24), Asphalt, FRotator::ZeroRotator, true);
    for (float Side : {-1.f, 1.f})
    {
        Box(FVector(3200, Side * 880.f, 26), FVector(19500, 360, 52), Concrete,
            FRotator::ZeroRotator, true); // tiled footpath
        for (int32 i = 0; i < 64; ++i)    // black/white kerb blocks
            Box(FVector(-6200.f + i * 300.f, Side * 712.f, 34), FVector(300, 26, 68),
                (i % 2 == 0) ? FLinearColor(0.08f, 0.08f, 0.09f) : FLinearColor(0.92f, 0.92f, 0.90f));
        for (int32 i = 0; i < 40; ++i)    // lane dashes
            Box(FVector(-6000.f + i * 480.f, Side * 350.f, 16), FVector(220, 16, 4),
                FLinearColor(0.95f, 0.92f, 0.80f));
    }
    Box(FVector(3200, 0, 40), FVector(19500, 150, 80), FLinearColor(0.14f, 0.40f, 0.18f),
        FRotator::ZeroRotator, true); // median hedge
    for (int32 i = 0; i < 96; ++i)
        Box(FVector(-6300.f + i * 200.f, 0, 118), FVector(14, 14, 76),
            FLinearColor(0.30f, 0.32f, 0.35f));
    Box(FVector(3200, 0, 152), FVector(19500, 10, 10), FLinearColor(0.38f, 0.40f, 0.44f));

    // Cumilla gate across the road at Kandirpar.
    const FLinearColor GateGreen(0.05f, 0.42f, 0.30f);
    for (float Side : {-1.f, 1.f})
        Box(FVector(2500, Side * 760.f, 420), FVector(130, 130, 840), GateGreen,
            FRotator::ZeroRotator, true);
    Box(FVector(2500, 0, 900), FVector(150, 1750, 240), GateGreen);
    Sign(TEXT("কুমিল্লা"), FVector(2420, 0, 955), 1500, GateGreen,
         FLinearColor(1.f, 0.86f, 0.35f), 180.f);
    Sign(TEXT("CUMILLA"), FVector(2420, 0, 800), 1500, GateGreen,
         FLinearColor::White, 180.f);

    // Kandirpar shops both sides.
    const TArray<TPair<FString, FLinearColor>> Shops = {
        {TEXT("OPPO"), FLinearColor(0.05f, 0.55f, 0.35f)},
        {TEXT("SAMSUNG"), FLinearColor(0.08f, 0.18f, 0.55f)},
        {TEXT("Raymond"), FLinearColor(0.72f, 0.14f, 0.14f)},
        {TEXT("TEA STALL"), FLinearColor(0.85f, 0.50f, 0.10f)},
        {TEXT("PHARMACY"), FLinearColor(0.10f, 0.55f, 0.45f)},
        {TEXT("BOOK HOUSE"), FLinearColor(0.42f, 0.24f, 0.55f)},
        {TEXT("HOTEL NOOR"), FLinearColor(0.65f, 0.35f, 0.12f)},
        {TEXT("MOBILE BAZAR"), FLinearColor(0.12f, 0.40f, 0.70f)},
    };
    const TArray<FLinearColor> Facades = {
        FLinearColor(0.86f, 0.72f, 0.58f), FLinearColor(0.72f, 0.78f, 0.84f),
        FLinearColor(0.88f, 0.62f, 0.55f), FLinearColor(0.66f, 0.80f, 0.70f),
        FLinearColor(0.92f, 0.86f, 0.70f), FLinearColor(0.70f, 0.66f, 0.82f)};
    for (int32 i = 0; i < 14; ++i)
    {
        const float X = -1800.f + i * 620.f;
        const auto& S1 = Shops[i % Shops.Num()];
        const auto& S2 = Shops[(i + 3) % Shops.Num()];
        Building(X, 1250.f, 560.f, 520.f, 950.f + (i % 4) * 330.f,
                 Facades[i % Facades.Num()], S1.Key, S1.Value);
        Building(X + 300.f, -1250.f, 560.f, 520.f, 850.f + ((i + 2) % 4) * 330.f,
                 Facades[(i + 2) % Facades.Num()], S2.Key, S2.Value);
    }

    // Heritage billboard, fruit cart, trees, lamps, wires.
    Box(FVector(1500, -1080, 420), FVector(26, 26, 840), FLinearColor(0.30f, 0.32f, 0.35f));
    Sign(TEXT("Cumilla - A City of Heritage"), FVector(1500, -1080, 980), 1700,
         FLinearColor(0.06f, 0.30f, 0.42f), FLinearColor::White, 90.f);
    Box(FVector(900, 860, 85), FVector(240, 130, 90), FLinearColor(0.45f, 0.30f, 0.16f));
    for (int32 i = 0; i < 8; ++i)
        Shape(SphereMesh, FVector(820.f + (i % 4) * 55.f, 835.f + (i / 4) * 55.f, 150.f),
              FVector(0.42f, 0.42f, 0.42f),
              (i % 2) ? FLinearColor(0.95f, 0.55f, 0.10f) : FLinearColor(0.85f, 0.16f, 0.16f));
    Shape(CylinderMesh, FVector(900, 860, 190), FVector(0.08f, 0.08f, 2.6f),
          FLinearColor(0.35f, 0.25f, 0.15f));
    Shape(ConeMesh, FVector(900, 860, 360), FVector(3.6f, 3.6f, 1.5f),
          FLinearColor(0.85f, 0.18f, 0.14f));
    Shape(ConeMesh, FVector(900, 860, 372), FVector(2.4f, 2.4f, 1.1f),
          FLinearColor(0.98f, 0.78f, 0.16f));
    for (int32 i = 0; i < 26; ++i)
    {
        const float X = -2400.f + i * 620.f;
        Tree(X, (i % 2 ? 1020.f : -1020.f), 0.9f + (i % 3) * 0.18f);
        Lamp(X + 300.f, (i % 2 ? -760.f : 760.f));
    }
    for (float Side : {-1.f, 1.f})
        for (int32 w = 0; w < 3; ++w)
            Box(FVector(3200, Side * (980.f + w * 45.f), 880.f - w * 55.f),
                FVector(18000, 5, 5), FLinearColor(0.08f, 0.08f, 0.09f));

    // Districts down the road: Town Hall, Dharmasagar, Circuit House.
    Building(5600.f, 1500.f, 1500.f, 800.f, 1100.f, FLinearColor(0.90f, 0.84f, 0.72f),
             TEXT("TOWN HALL"), FLinearColor(0.45f, 0.16f, 0.14f));
    Sign(TEXT("KANDIRPAR"), FVector(300, 980, 520), 1100, FLinearColor(0.05f, 0.32f, 0.24f),
         FLinearColor(1.f, 0.86f, 0.35f), -90.f);
    Sign(TEXT("TOWN HALL"), FVector(5200, 980, 520), 1100, FLinearColor(0.05f, 0.32f, 0.24f),
         FLinearColor(1.f, 0.86f, 0.35f), -90.f);
    Box(FVector(8600, -2100, 18), FVector(2600, 1900, 36), FLinearColor(0.16f, 0.42f, 0.62f),
        FRotator::ZeroRotator, true); // Dharmasagar lake
    Shape(CylinderMesh, FVector(8600, -2100, 130), FVector(15.f, 11.f, 2.2f),
          FLinearColor(0.78f, 0.76f, 0.70f)); // stadium bowl hint
    Sign(TEXT("DHARMASAGAR"), FVector(7900, -980, 520), 1300,
         FLinearColor(0.05f, 0.32f, 0.42f), FLinearColor::White, 90.f);
    Building(11600.f, 1550.f, 1700.f, 850.f, 950.f, FLinearColor(0.94f, 0.90f, 0.80f),
             TEXT("CIRCUIT HOUSE"), FLinearColor(0.10f, 0.38f, 0.26f));
    Sign(TEXT("CIRCUIT HOUSE"), FVector(10800, 980, 520), 1400,
         FLinearColor(0.05f, 0.32f, 0.24f), FLinearColor(1.f, 0.86f, 0.35f), -90.f);
    for (int32 i = 0; i < 10; ++i)
        Tree(4800.f + i * 780.f, (i % 2 ? 1050.f : -1050.f), 1.0f);

    // Traffic: sedan, CNG, bus, motorcycle, rickshaw on both lanes.
    struct FSpawn { const TCHAR* Kind; float X; float Lane; float Speed; };
    const TArray<FSpawn> Traffic = {
        {TEXT("sedan"), 600.f, 350.f, 780.f}, {TEXT("cng"), 2100.f, 350.f, 520.f},
        {TEXT("bus"), 4200.f, 380.f, 560.f}, {TEXT("bike"), 1200.f, 560.f, 950.f},
        {TEXT("rickshaw"), -600.f, 580.f, 300.f}, {TEXT("sedan"), 6800.f, 350.f, 820.f},
        {TEXT("cng"), 9200.f, 350.f, 540.f}, {TEXT("bus"), -2600.f, -380.f, -580.f},
        {TEXT("sedan"), 1500.f, -350.f, -800.f}, {TEXT("cng"), 5200.f, -350.f, -520.f},
        {TEXT("bike"), 7600.f, -560.f, -980.f}, {TEXT("rickshaw"), 3000.f, -580.f, -310.f},
    };
    for (const FSpawn& S : Traffic)
    {
        FCumillaMover M;
        M.Actor = Vehicle(S.Kind, S.X, S.Lane, S.Speed > 0.f ? 1.f : -1.f);
        M.Speed = S.Speed;
        M.LaneY = S.Lane;
        Movers.Add(M);
    }
    // Street people with role variety (CumillaNPC.h): panjabi elders,
    // shopkeepers, fruit vendors, rickshawala, women, students.
    const TArray<FCumillaNpcStyle>& NpcStyles = CumillaNpcStyles();
    for (int32 i = 0; i < 24; ++i)
    {
        const float Side = (i % 2) ? 860.f : -860.f;
        FCumillaMover M;
        M.Actor = Pedestrian(-2000.f + i * 560.f, Side + ((i % 3) - 1) * 60.f,
                             NpcStyles[i % NpcStyles.Num()]);
        M.Speed = ((i % 3) == 0 ? -1.f : 1.f) * (140.f + (i % 4) * 26.f);
        M.bPedestrian = true;
        M.Phase = i * 1.7f;
        Movers.Add(M);
    }
    // Stationary people at their spots: fruit vendor by the cart,
    // shopkeepers at shopfronts, rickshawala beside a parked rickshaw.
    Pedestrian(900.f, 760.f, NpcStyles[6]);    // fruit vendor at cart
    Pedestrian(300.f, 1080.f, NpcStyles[4]);   // shopkeeper
    Pedestrian(2100.f, -1080.f, NpcStyles[5]); // shopkeeper
    Pedestrian(-300.f, 700.f, NpcStyles[8]);   // rickshawala
    Vehicle(TEXT("rickshaw"), -300.f, 560.f, 1.f);
    BuildOsmDistrict();
}

// ---- Real winding Cumilla network from OpenStreetMap (ODbL) ----
// Roads/buildings/water are instanced boxes following the true OSM
// polylines (aka-baka, not a grid). Scale 40cm per real metre.

static UInstancedStaticMeshComponent* MakeISM(AActor* Owner, UStaticMesh* Mesh,
                                              UMaterialInterface* Material)
{
    UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(Owner);
    ISM->SetStaticMesh(Mesh);
    ISM->SetMaterial(0, Material);
    ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ISM->RegisterComponent();
    ISM->AttachToComponent(Owner->GetRootComponent(),
                           FAttachmentTransformRules::KeepRelativeTransform);
    return ISM;
}

void ACumillaWorldBuilder::BuildOsmDistrict()
{
    const FString Path = FPaths::ProjectContentDir() / TEXT("Data/cumilla-osm.json");
    FString JsonText;
    if (!FFileHelper::LoadFileToString(JsonText, *Path)) return;
    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) return;

    auto* RoadISM = MakeISM(this, CubeMesh, Mat(FLinearColor(0.15f, 0.16f, 0.18f)));
    auto* BuildingISM = MakeISM(this, CubeMesh, Mat(FLinearColor(0.80f, 0.74f, 0.64f)));
    auto* WaterISM = MakeISM(this, CubeMesh, Mat(FLinearColor(0.16f, 0.42f, 0.62f)));

    const TMap<FString, float> Widths = {
        {TEXT("trunk"), 620.f}, {TEXT("primary"), 520.f}, {TEXT("secondary"), 430.f},
        {TEXT("tertiary"), 350.f}, {TEXT("unclassified"), 290.f},
        {TEXT("residential"), 240.f}, {TEXT("living_street"), 220.f}};
    for (const TSharedPtr<FJsonValue>& V : Root->GetArrayField(TEXT("roads")))
    {
        const TSharedPtr<FJsonObject> R = V->AsObject();
        const TArray<TSharedPtr<FJsonValue>>& P = R->GetArrayField(TEXT("p"));
        const float* W = Widths.Find(R->GetStringField(TEXT("c")));
        const float Width = W ? *W : 300.f;
        for (int32 i = 0; i + 3 < P.Num(); i += 2)
        {
            const FVector2D A = CumillaOsmToWorld(P[i]->AsNumber(), P[i + 1]->AsNumber());
            const FVector2D B = CumillaOsmToWorld(P[i + 2]->AsNumber(), P[i + 3]->AsNumber());
            const FVector2D Mid = (A + B) * 0.5f;
            const float Len = FVector2D::Distance(A, B) + Width * 0.6f;
            const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(B.Y - A.Y, B.X - A.X));
            RoadISM->AddInstance(FTransform(FRotator(0.f, Yaw, 0.f),
                                            FVector(Mid.X, Mid.Y, 8.f),
                                            FVector(Len / 100.f, Width / 100.f, 0.16f)));
        }
    }
    for (const TSharedPtr<FJsonValue>& V : Root->GetArrayField(TEXT("buildings")))
    {
        const TSharedPtr<FJsonObject> B = V->AsObject();
        const FVector2D C = CumillaOsmToWorld(B->GetNumberField(TEXT("x")),
                                              B->GetNumberField(TEXT("z")));
        const float H = FMath::Max(260.f, float(B->GetNumberField(TEXT("h"))) * 40.f);
        BuildingISM->AddInstance(FTransform(
            FRotator::ZeroRotator, FVector(C.X, C.Y, H * 0.5f),
            FVector(FMath::Max(2.2f, float(B->GetNumberField(TEXT("w"))) * 0.4f),
                    FMath::Max(2.2f, float(B->GetNumberField(TEXT("d"))) * 0.4f), H / 100.f)));
    }
    for (const TSharedPtr<FJsonValue>& V : Root->GetArrayField(TEXT("water")))
    {
        const TSharedPtr<FJsonObject> Wtr = V->AsObject();
        const FVector2D C = CumillaOsmToWorld(Wtr->GetNumberField(TEXT("x")),
                                              Wtr->GetNumberField(TEXT("z")));
        WaterISM->AddInstance(FTransform(
            FRotator::ZeroRotator, FVector(C.X, C.Y, 14.f),
            FVector(float(Wtr->GetNumberField(TEXT("w"))) * 0.4f,
                    float(Wtr->GetNumberField(TEXT("d"))) * 0.4f, 0.28f)));
    }
    // Named landmark signs at their real OSM positions.
    for (const TSharedPtr<FJsonValue>& V : Root->GetArrayField(TEXT("landmarks")))
    {
        const TSharedPtr<FJsonObject> L = V->AsObject();
        const FString Name = L->GetStringField(TEXT("n"));
        if (Name.Contains(TEXT("Circuit")) || Name.Contains(TEXT("Town Hall")))
        {
            const FVector2D C = CumillaOsmToWorld(L->GetNumberField(TEXT("x")),
                                                  L->GetNumberField(TEXT("z")));
            Sign(Name.ToUpper(), FVector(C.X, C.Y, 620.f), 1500.f,
                 FLinearColor(0.05f, 0.32f, 0.24f), FLinearColor(1.f, 0.86f, 0.35f), 180.f);
        }
    }
    // Stadium on the east bank of Dharmasagar (real landmark position area).
    const FVector2D SC = CumillaOsmToWorld(175.f, 55.f);
    BuildStadium(FVector(SC.X, SC.Y, 0.f));

    // Traffic following the real winding Kandirpar -> Circuit House route.
    const TArray<FVector2D>& Route = CumillaRoutePoints();
    struct FRouteSpawn { const TCHAR* Kind; int32 At; float Speed; };
    const TArray<FRouteSpawn> Spawns = {
        {TEXT("sedan"), 2, 720.f}, {TEXT("cng"), 8, 500.f}, {TEXT("bus"), 14, 540.f},
        {TEXT("bike"), 20, 900.f}, {TEXT("rickshaw"), 5, 300.f}, {TEXT("cng"), 26, -500.f},
        {TEXT("sedan"), 32, -740.f}};
    for (const FRouteSpawn& S : Spawns)
    {
        if (!Route.IsValidIndex(S.At)) continue;
        FCumillaMover M;
        M.Actor = Vehicle(S.Kind, Route[S.At].X, Route[S.At].Y, 1.f);
        M.Speed = FMath::Abs(S.Speed);
        M.bRoute = true;
        M.RouteIndex = S.At;
        M.RouteDir = S.Speed > 0.f ? 1.f : -1.f;
        Movers.Add(M);
    }
}

void ACumillaWorldBuilder::BuildStadium(const FVector& Center)
{
    // Shaheed Dhirendranath Datta Stadium by Dharmasagar: field, track,
    // stepped gallery, four floodlight pylons, entrance sign.
    Box(Center + FVector(0, 0, 20), FVector(5200, 3800, 40),
        FLinearColor(0.62f, 0.30f, 0.20f), FRotator::ZeroRotator, true); // track apron
    Box(Center + FVector(0, 0, 46), FVector(4400, 3000, 26),
        FLinearColor(0.16f, 0.52f, 0.22f));                              // grass field
    Box(Center + FVector(0, 0, 62), FVector(4400, 26, 6), FLinearColor::White);
    Box(Center + FVector(0, 0, 62), FVector(26, 3000, 6), FLinearColor::White);
    const FLinearColor Gallery(0.78f, 0.76f, 0.72f);
    const FLinearColor Seats(0.14f, 0.36f, 0.62f);
    for (int32 Tier = 0; Tier < 5; ++Tier)
    {
        const float Out = Tier * 190.f;
        const float Z = 190.f + Tier * 150.f;
        Box(Center + FVector(0, 2050.f + Out, Z), FVector(5600.f + Out * 2.f, 190, 150),
            Tier % 2 ? Seats : Gallery);
        Box(Center + FVector(0, -2050.f - Out, Z), FVector(5600.f + Out * 2.f, 190, 150),
            Tier % 2 ? Seats : Gallery);
        Box(Center + FVector(2750.f + Out, 0, Z), FVector(190, 3900.f + Out * 2.f, 150),
            Tier % 2 ? Gallery : Seats);
        Box(Center + FVector(-2750.f - Out, 0, Z), FVector(190, 3900.f + Out * 2.f, 150),
            Tier % 2 ? Gallery : Seats);
    }
    for (float SX : {-1.f, 1.f})
        for (float SY : {-1.f, 1.f})
        {
            const FVector Base = Center + FVector(SX * 3300.f, SY * 2600.f, 0.f);
            Shape(CylinderMesh, Base + FVector(0, 0, 950), FVector(0.5f, 0.5f, 19.f),
                  FLinearColor(0.32f, 0.34f, 0.38f));
            Box(Base + FVector(-SX * 60.f, -SY * 60.f, 1980), FVector(90, 460, 300),
                FLinearColor(0.20f, 0.22f, 0.26f), FRotator(0.f, SX * SY * 35.f, 0.f));
            for (int32 LampI = 0; LampI < 6; ++LampI)
                Shape(SphereMesh,
                      Base + FVector(-SX * 115.f, -SY * 60.f + (LampI % 3 - 1) * 140.f,
                                     1900.f + (LampI / 3) * 160.f),
                      FVector(0.55f, 0.55f, 0.55f), FLinearColor(1.f, 0.96f, 0.82f));
        }
    Sign(TEXT("CUMILLA STADIUM"), Center + FVector(-3650.f, 0, 780), 2400,
         FLinearColor(0.06f, 0.30f, 0.20f), FLinearColor(1.f, 0.86f, 0.35f), 180.f);
    Sign(TEXT("কুমিল্লা স্টেডিয়াম"), Center + FVector(-3650.f, 0, 980), 2400,
         FLinearColor(0.06f, 0.30f, 0.20f), FLinearColor::White, 180.f);
}
