#pragma once
#include "BirdView.h"

namespace vf {
inline constexpr float ServiceApron = 416.f;
inline constexpr float BedDepth = 264.f;
inline constexpr float StationDepth = 220.f;

struct FixtureOffset { float x, y; };
inline FixtureOffset BedPosition(Blueprint blueprint, unsigned bed, unsigned beds)
{
    const auto& dimensions = GetBlueprint(blueprint);
    const unsigned bays = (beds + 1) / 2;
    const float center = (float(bed / 2) - float(bays - 1) * 0.5f) * 740.f;
    return {center + (bed % 2 ? 160.f : -160.f), -dimensions.depth * TileSize * 0.5f + BedDepth};
}

inline FixtureOffset StationPosition(Blueprint blueprint)
{
    const auto& dimensions = GetBlueprint(blueprint);
    return {0, -dimensions.depth * TileSize * 0.5f + StationDepth};
}
}
