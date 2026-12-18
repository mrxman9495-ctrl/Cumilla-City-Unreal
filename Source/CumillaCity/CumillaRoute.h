#pragma once
#include "CoreMinimal.h"
// Real winding route Kandirpar -> Circuit House, shortest path over the
// OpenStreetMap road graph in Content/Data/cumilla-osm.json
// (c) OpenStreetMap contributors, ODbL. Coordinates are UE cm in the
// OSM district: X = 2500 + east_m*40, Y = -4200 - north_m*40.
inline const TArray<FVector2D>& CumillaRoutePoints()
{
    static const TArray<FVector2D> Points = {
    FVector2D(5440.f, 15416.f),
    FVector2D(2476.f, 13172.f),
    FVector2D(848.f, 11888.f),
    FVector2D(-468.f, 10808.f),
    FVector2D(-2512.f, 9032.f),
    FVector2D(-5080.f, 6768.f),
    FVector2D(-6460.f, 5584.f),
    FVector2D(-6304.f, 3740.f),
    FVector2D(-6116.f, -2652.f),
    FVector2D(-5944.f, -5720.f),
    FVector2D(-5944.f, -7276.f),
    FVector2D(-6516.f, -8760.f),
    FVector2D(-6844.f, -10304.f),
    FVector2D(-7104.f, -11720.f),
    FVector2D(-7124.f, -12920.f),
    FVector2D(-7000.f, -14472.f),
    FVector2D(-6936.f, -16340.f),
    FVector2D(-7052.f, -19280.f),
    FVector2D(-7880.f, -20092.f),
    FVector2D(-8712.f, -20136.f),
    FVector2D(-7060.f, -21660.f),
    FVector2D(-6048.f, -22088.f),
    FVector2D(-5020.f, -22152.f),
    FVector2D(-3244.f, -22176.f),
    FVector2D(-1324.f, -22180.f),
    FVector2D(3032.f, -22148.f),
    FVector2D(4808.f, -22172.f),
    FVector2D(5388.f, -20960.f),
    FVector2D(6028.f, -18488.f),
    FVector2D(8064.f, -16496.f),
    FVector2D(9612.f, -15404.f),
    FVector2D(10740.f, -14580.f),
    FVector2D(11564.f, -13484.f),
    FVector2D(12012.f, -12060.f),
    FVector2D(12456.f, -11052.f),
    FVector2D(14328.f, -10428.f),
    FVector2D(15300.f, -10148.f)
    };
    return Points;
}
inline FVector2D CumillaOsmToWorld(float EastM, float NorthM)
{
    return FVector2D(2500.f + EastM * 40.f, -4200.f - NorthM * 40.f);
}
