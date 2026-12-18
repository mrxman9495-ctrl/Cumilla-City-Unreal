#pragma once
#include "CoreMinimal.h"

/** NPC variety for CUMILLA CITY streets (original XENO config).
 *  Colours/roles for the procedural placeholder pedestrians now, and the
 *  same table will drive skeletal-mesh NPC outfits after GLB import:
 *  panjabi elder, shopkeeper, fruit-cart vendor, rickshawala, woman in
 *  sari/burqa colours, school student with backpack. */
enum class ECumillaNpcRole : uint8
{
    Panjabi,
    Shopkeeper,
    FruitVendor,
    Rickshawala,
    Woman,
    Student
};

struct FCumillaNpcStyle
{
    ECumillaNpcRole Role;
    FLinearColor Top;       // panjabi / shirt / sari / uniform
    FLinearColor Bottom;    // pajama / lungi / pants / skirt
    FLinearColor Accent;    // cap, scarf, backpack, gamchha
    float HeightScale;      // 1.0 = adult
    bool bLongTop;          // panjabi/sari length vs shirt
    bool bHeadCover;        // tupi / hijab-style cover
    bool bBackpack;
};

inline const TArray<FCumillaNpcStyle>& CumillaNpcStyles()
{
    static const TArray<FCumillaNpcStyle> Styles = {
        // Panjabi elders / regulars
        {ECumillaNpcRole::Panjabi, FLinearColor(0.94f,0.92f,0.86f), FLinearColor(0.92f,0.90f,0.84f), FLinearColor(0.96f,0.95f,0.92f), 1.00f, true,  true,  false},
        {ECumillaNpcRole::Panjabi, FLinearColor(0.55f,0.72f,0.88f), FLinearColor(0.90f,0.88f,0.82f), FLinearColor(0.96f,0.95f,0.92f), 0.98f, true,  true,  false},
        {ECumillaNpcRole::Panjabi, FLinearColor(0.62f,0.82f,0.66f), FLinearColor(0.88f,0.86f,0.80f), FLinearColor(0.30f,0.34f,0.48f), 1.02f, true,  false, false},
        {ECumillaNpcRole::Panjabi, FLinearColor(0.88f,0.76f,0.58f), FLinearColor(0.92f,0.90f,0.84f), FLinearColor(0.96f,0.95f,0.92f), 0.96f, true,  true,  false},
        // Shopkeepers (shirt + pants, stand at shopfronts)
        {ECumillaNpcRole::Shopkeeper, FLinearColor(0.85f,0.88f,0.92f), FLinearColor(0.22f,0.24f,0.32f), FLinearColor(0.72f,0.14f,0.14f), 1.00f, false, false, false},
        {ECumillaNpcRole::Shopkeeper, FLinearColor(0.30f,0.55f,0.75f), FLinearColor(0.16f,0.16f,0.18f), FLinearColor(0.95f,0.80f,0.30f), 0.99f, false, false, false},
        // Fruit-cart / tea-stall vendors (lungi colours, gamchha accent)
        {ECumillaNpcRole::FruitVendor, FLinearColor(0.92f,0.60f,0.25f), FLinearColor(0.25f,0.55f,0.40f), FLinearColor(0.85f,0.20f,0.20f), 0.97f, false, false, false},
        {ECumillaNpcRole::FruitVendor, FLinearColor(0.45f,0.70f,0.45f), FLinearColor(0.70f,0.35f,0.20f), FLinearColor(0.95f,0.85f,0.40f), 1.00f, false, false, false},
        // Rickshawala (vest/shirt + lungi, gamchha)
        {ECumillaNpcRole::Rickshawala, FLinearColor(0.80f,0.82f,0.85f), FLinearColor(0.30f,0.45f,0.70f), FLinearColor(0.85f,0.20f,0.20f), 0.98f, false, false, false},
        {ECumillaNpcRole::Rickshawala, FLinearColor(0.25f,0.65f,0.55f), FLinearColor(0.75f,0.55f,0.25f), FLinearColor(0.95f,0.85f,0.40f), 1.01f, false, false, false},
        // Women: sari colours and burqa/hijab colours, head cover
        {ECumillaNpcRole::Woman, FLinearColor(0.78f,0.22f,0.35f), FLinearColor(0.60f,0.16f,0.28f), FLinearColor(0.95f,0.80f,0.35f), 0.94f, true,  true,  false},
        {ECumillaNpcRole::Woman, FLinearColor(0.20f,0.55f,0.60f), FLinearColor(0.16f,0.42f,0.48f), FLinearColor(0.92f,0.90f,0.86f), 0.95f, true,  true,  false},
        {ECumillaNpcRole::Woman, FLinearColor(0.12f,0.12f,0.16f), FLinearColor(0.10f,0.10f,0.13f), FLinearColor(0.35f,0.30f,0.45f), 0.94f, true,  true,  false},
        {ECumillaNpcRole::Woman, FLinearColor(0.85f,0.55f,0.70f), FLinearColor(0.70f,0.40f,0.58f), FLinearColor(0.96f,0.94f,0.90f), 0.93f, true,  true,  false},
        // School students: white shirt, navy pants, backpack, shorter
        {ECumillaNpcRole::Student, FLinearColor(0.95f,0.95f,0.96f), FLinearColor(0.14f,0.20f,0.45f), FLinearColor(0.85f,0.25f,0.25f), 0.82f, false, false, true},
        {ECumillaNpcRole::Student, FLinearColor(0.95f,0.95f,0.96f), FLinearColor(0.14f,0.20f,0.45f), FLinearColor(0.20f,0.45f,0.85f), 0.86f, false, false, true},
        {ECumillaNpcRole::Student, FLinearColor(0.80f,0.88f,0.95f), FLinearColor(0.20f,0.25f,0.40f), FLinearColor(0.25f,0.70f,0.40f), 0.80f, false, false, true},
    };
    return Styles;
}
