#pragma once
#include "Simulation.h"
#include <algorithm>

namespace vf {
inline constexpr float TileSize = 640.f;
inline constexpr float Origin = 2048.f - GridSize * TileSize / 2;
inline constexpr float Ground = 256.f;

struct BirdView {
    unsigned zoom{1};
    static constexpr unsigned ZoomCount = 3;

    constexpr void zoomIn() { zoom = (zoom + 1) % ZoomCount; }

    struct Pose { float x, y, z, targetX, targetY; };
    [[nodiscard]] constexpr Pose pose(Placement draft) const
    {
        const float distance = zoom == 0 ? 1400.f : zoom == 1 ? 2100.f : 3200.f;
        const float x = Origin + (std::clamp(draft.x, 0, GridSize - 1) + 0.5f) * TileSize;
        const float y = Origin + (std::clamp(draft.y, 0, GridSize - 1) + 0.5f) * TileSize;
        return {x, y - distance * 0.48f, Ground + distance, x, y};
    }
};
}
