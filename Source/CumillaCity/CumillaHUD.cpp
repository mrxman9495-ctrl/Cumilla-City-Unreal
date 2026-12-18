#include "CumillaHUD.h"
#include "CumillaPlayerCharacter.h"
#include "CumillaRoute.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Kismet/GameplayStatics.h"

ACumillaPlayerCharacter* ACumillaHUD::Hero() const
{
    return Cast<ACumillaPlayerCharacter>(GetOwningPawn());
}

void ACumillaHUD::LoadMinimapRoads()
{
    bMinimapLoaded = true;
    FString JsonText;
    const FString Path = FPaths::ProjectContentDir() / TEXT("Data/cumilla-osm.json");
    if (!FFileHelper::LoadFileToString(JsonText, *Path)) return;
    TSharedPtr<FJsonObject> Root;
    const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
    if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid()) return;
    for (const TSharedPtr<FJsonValue>& V : Root->GetArrayField(TEXT("roads")))
    {
        const TSharedPtr<FJsonObject> R = V->AsObject();
        const FString Class = R->GetStringField(TEXT("c"));
        if (Class == TEXT("residential") || Class == TEXT("unclassified")) continue;
        const TArray<TSharedPtr<FJsonValue>>& P = R->GetArrayField(TEXT("p"));
        TArray<FVector2D> Line;
        for (int32 i = 0; i + 1 < P.Num(); i += 2)
            Line.Add(CumillaOsmToWorld(P[i]->AsNumber(), P[i + 1]->AsNumber()));
        if (Line.Num() > 1) MinimapRoads.Add(Line);
    }
}

FVector2D ACumillaHUD::WorldToMinimap(const FVector2D& World, const FVector2D& Center,
                                      float Scale) const
{
    return Center + World * Scale;
}

void ACumillaHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    APlayerController* PC = GetOwningPlayerController();
    ACumillaPlayerCharacter* H = Hero();
    if (!PC || !H || !Canvas) return;
    const float W = Canvas->SizeX, Ht = Canvas->SizeY;
    const FVector2D JoyCenter(150.f, Ht - 150.f);
    struct FBtn { FVector2D C; float R; int32 Role; };
    const TArray<FBtn> Buttons = {
        {FVector2D(W - 110.f, Ht - 150.f), 62.f, 3},  // JUMP
        {FVector2D(W - 250.f, Ht - 110.f), 54.f, 4},  // SPRINT
        {FVector2D(W - 110.f, Ht - 300.f), 54.f, 5},  // CROUCH
        {FVector2D(W - 260.f, Ht - 250.f), 54.f, 6},  // PUNCH
        {FVector2D(52.f, 150.f), 40.f, 7},            // PAUSE
    };
    bool bSprintHeld = false;
    JoyVector = FVector2D::ZeroVector;
    for (int32 i = 0; i < 6; ++i)
    {
        float X = 0.f, Y = 0.f;
        bool bDown = false;
        PC->GetInputTouchState(ETouchIndex(i), X, Y, bDown);
        FTouchTrack& T = Touches[i];
        if (bDown && !T.bActive)
        {
            T.bActive = true;
            T.Start = T.Pos = FVector2D(X, Y);
            T.Role = 2; // camera drag by default
            if (FVector2D::Distance(T.Pos, JoyCenter) < 150.f) T.Role = 1;
            for (const FBtn& B : Buttons)
                if (FVector2D::Distance(T.Pos, B.C) < B.R + 18.f) T.Role = B.Role;
            if (T.Role == 3) H->Jump();
            if (T.Role == 5) H->ToggleCrouch();
            if (T.Role == 6) H->DoPunch();
            if (T.Role == 7)
            {
                bPaused = !bPaused;
                UGameplayStatics::SetGamePaused(GetWorld(), bPaused);
            }
        }
        else if (bDown && T.bActive)
        {
            const FVector2D NewPos(X, Y);
            if (T.Role == 2 && !bPaused)
            {
                const FVector2D Delta = NewPos - T.Pos;
                PC->AddYawInput(Delta.X * 0.22f);
                PC->AddPitchInput(-Delta.Y * 0.16f);
            }
            T.Pos = NewPos;
            if (T.Role == 1)
            {
                FVector2D V = (T.Pos - JoyCenter) / 95.f;
                if (V.Size() > 1.f) V = V.GetSafeNormal();
                JoyVector = FVector2D(V.X, -V.Y);
            }
            if (T.Role == 4) bSprintHeld = true;
        }
        else if (!bDown && T.bActive)
        {
            if (T.Role == 3) H->StopJumping();
            T.bActive = false;
            T.Role = 0;
        }
    }
    if (!bPaused)
    {
        H->SetTouchMove(JoyVector);
        H->SetSprint(bSprintHeld || JoyVector.Size() > 0.92f);
    }
}

void ACumillaHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) return;
    if (!bMinimapLoaded) LoadMinimapRoads();
    ACumillaPlayerCharacter* H = Hero();
    const float W = Canvas->SizeX, Ht = Canvas->SizeY;
    UFont* Font = GEngine ? GEngine->GetMediumFont() : nullptr;
    const FLinearColor Panel(0.f, 0.f, 0.f, 0.42f);
    const FLinearColor White(1.f, 1.f, 1.f, 0.95f);
    const FLinearColor Gold(1.f, 0.84f, 0.30f, 1.f);

    // Player card: YASIN Lv.1, money, wanted stars.
    DrawRect(Panel, 24.f, 20.f, 300.f, 104.f);
    DrawText(TEXT("YASIN  Lv.1"), White, 40.f, 30.f, Font, 1.15f);
    const int32 Money = H ? H->Money : 2500;
    DrawText(FString::Printf(TEXT("$ %s"), *FText::AsNumber(Money).ToString()),
             Gold, 40.f, 64.f, Font, 1.1f);
    DrawText(TEXT("* * * * *"), FLinearColor(0.55f, 0.55f, 0.55f, 0.8f),
             190.f, 64.f, Font, 1.0f);
    DrawRect(Panel, 24.f, 132.f, 56.f, 40.f);
    DrawText(TEXT("II"), White, 42.f, 140.f, Font, 1.0f);

    // Mission with live distance to Circuit House (end of OSM route).
    const TArray<FVector2D>& Route = CumillaRoutePoints();
    float DistM = 0.f;
    if (H && Route.Num() > 0)
        DistM = FVector2D::Distance(FVector2D(H->GetActorLocation()), Route.Last()) / 40.f;
    DrawRect(Panel, W * 0.5f - 270.f, 20.f, 540.f, 64.f);
    DrawText(FString::Printf(TEXT("Main Mission: Go to Cumilla Circuit House (%d m)"),
                             int32(DistM)),
             White, W * 0.5f - 252.f, 30.f, Font, 1.0f);
    DrawText(TEXT("Cumilla City"), Gold, W * 0.5f - 252.f, 56.f, Font, 0.9f);

    // Minimap: real winding OSM roads + gold route to Circuit House.
    const FVector2D MapCenter(W - 150.f, 150.f);
    const float MapR = 128.f;
    DrawRect(FLinearColor(0.05f, 0.10f, 0.08f, 0.72f), MapCenter.X - MapR,
             MapCenter.Y - MapR, MapR * 2.f, MapR * 2.f);
    const FVector2D PlayerPos = H ? FVector2D(H->GetActorLocation()) : FVector2D::ZeroVector;
    const float Scale = MapR / 26000.f; // ~650 real metres visible radius
    auto ToMap = [&](const FVector2D& World) {
        FVector2D P = MapCenter + (World - PlayerPos) * Scale;
        P.X = FMath::Clamp(P.X, MapCenter.X - MapR + 4.f, MapCenter.X + MapR - 4.f);
        P.Y = FMath::Clamp(P.Y, MapCenter.Y - MapR + 4.f, MapCenter.Y + MapR - 4.f);
        return P;
    };
    for (const TArray<FVector2D>& Line : MinimapRoads)
        for (int32 i = 0; i + 1 < Line.Num(); ++i)
        {
            const FVector2D A = ToMap(Line[i]);
            const FVector2D B = ToMap(Line[i + 1]);
            DrawLine(A.X, A.Y, B.X, B.Y, FLinearColor(0.75f, 0.78f, 0.80f, 0.85f), 2.f);
        }
    for (int32 i = 0; i + 1 < Route.Num(); ++i)
    {
        const FVector2D A = ToMap(Route[i]);
        const FVector2D B = ToMap(Route[i + 1]);
        DrawLine(A.X, A.Y, B.X, B.Y, Gold, 3.5f);
    }
    if (Route.Num() > 0)
    {
        const FVector2D Goal = ToMap(Route.Last());
        DrawRect(Gold, Goal.X - 6.f, Goal.Y - 6.f, 12.f, 12.f);
    }
    DrawRect(White, MapCenter.X - 5.f, MapCenter.Y - 5.f, 10.f, 10.f);
    DrawText(TEXT("N"), White, MapCenter.X - 7.f, MapCenter.Y - MapR + 6.f, Font, 0.95f);

    // Joystick + buttons (transparent GTA style).
    const FVector2D JoyCenter(150.f, Ht - 150.f);
    DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.16f), JoyCenter.X - 95.f, JoyCenter.Y - 95.f,
             190.f, 190.f);
    const FVector2D Knob = JoyCenter + FVector2D(JoyVector.X, -JoyVector.Y) * 62.f;
    DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.38f), Knob.X - 42.f, Knob.Y - 42.f, 84.f, 84.f);
    struct FLabel { FVector2D C; float R; const TCHAR* Text; };
    const TArray<FLabel> Labels = {
        {FVector2D(W - 110.f, Ht - 150.f), 62.f, TEXT("JUMP")},
        {FVector2D(W - 250.f, Ht - 110.f), 54.f, TEXT("SPRINT")},
        {FVector2D(W - 110.f, Ht - 300.f), 54.f, TEXT("CROUCH")},
        {FVector2D(W - 260.f, Ht - 250.f), 54.f, TEXT("PUNCH")},
    };
    for (const FLabel& L : Labels)
    {
        DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.18f), L.C.X - L.R, L.C.Y - L.R,
                 L.R * 2.f, L.R * 2.f);
        DrawText(L.Text, White, L.C.X - 34.f, L.C.Y - 11.f, Font, 0.95f);
    }
    if (bPaused)
    {
        DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), 0.f, 0.f, W, Ht);
        DrawText(TEXT("PAUSED - tap II to resume"), White, W * 0.5f - 170.f,
                 Ht * 0.5f, Font, 1.4f);
    }
}
