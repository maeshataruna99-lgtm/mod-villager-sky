#pragma once
#include "Simulation.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string_view>
#include <utility>

namespace vf {
inline constexpr float WorkshopTileSize = 640.f;
inline constexpr float WorkshopOrigin = 2048.f - GridSize * WorkshopTileSize / 2.f;
inline constexpr float WorkshopGroundZ = 256.f;

struct Vec2 {
    float x{};
    float y{};
};

struct BoxCorners {
    std::array<Vec2, 4> corners{};
    Vec2 frontCenter{};
    Vec2 center{};
    float halfW{};
    float halfD{};
    float yawRad{};
};

struct RayHit {
    bool hit{};
    float x{};
    float y{};
};

struct WorkshopCategory {
    std::string_view name;
    std::string_view shortTag;
    std::array<Blueprint, 5> items;
    std::size_t count;
};

inline constexpr std::array<WorkshopCategory, 5> kWorkshopCategories{{
    {"Housing",          "HOUSING",    {Blueprint::House, Blueprint::Cottage, Blueprint::GuestCottage, Blueprint::Estate, Blueprint::Mansion}, 5},
    {"Farming",          "FARMING",    {Blueprint::Field, Blueprint::CowPen}, 2},
    {"Production",       "PRODUCTION", {Blueprint::Blacksmith, Blueprint::Dairy}, 2},
    {"Market & Storage", "MARKET",     {Blueprint::Warehouse, Blueprint::Market}, 2},
    {"Civic & Decor",    "CIVIC",      {Blueprint::Chapel, Blueprint::Path, Blueprint::Fence, Blueprint::Garden}, 4},
}};

[[nodiscard]] inline Vec2 PlacementWorldCenter(const Placement& p)
{
    if (p.freePlace) {
        return {p.worldX, p.worldY};
    }
    const auto& def = GetBlueprint(p.blueprint);
    int w = def.width;
    int h = def.depth;
    if (p.rotation == 90 || p.rotation == 270) {
        std::swap(w, h);
    }
    return {
        WorkshopOrigin + (p.x + w * 0.5f) * WorkshopTileSize,
        WorkshopOrigin + (p.y + h * 0.5f) * WorkshopTileSize
    };
}

[[nodiscard]] inline float PlacementYawRad(const Placement& p)
{
    return static_cast<float>(p.rotation) * (std::numbers::pi_v<float> / 180.f);
}

[[nodiscard]] inline BoxCorners ComputeFootprintBox(const Placement& p)
{
    const auto& def = GetBlueprint(p.blueprint);
    const Vec2 c = PlacementWorldCenter(p);
    const float yaw = PlacementYawRad(p);
    const float halfW = def.width * WorkshopTileSize * 0.5f;
    const float halfD = def.depth * WorkshopTileSize * 0.5f;
    const float cs = std::cos(yaw);
    const float sn = std::sin(yaw);
    auto rot = [&](float lx, float ly) -> Vec2 {
        return {c.x + lx * cs - ly * sn, c.y + lx * sn + ly * cs};
    };
    BoxCorners box{};
    box.center = c;
    box.halfW = halfW;
    box.halfD = halfD;
    box.yawRad = yaw;
    // Counter-clockwise corners around footprint rectangle
    box.corners[0] = rot(-halfW, -halfD);
    box.corners[1] = rot( halfW, -halfD);
    box.corners[2] = rot( halfW,  halfD);
    box.corners[3] = rot(-halfW,  halfD);
    // Front edge midpoint (rotation 0 faces -Y, matching Access() in Simulation.cpp)
    box.frontCenter = rot(0.f, -halfD - 120.f);
    return box;
}

[[nodiscard]] inline bool BoxesOverlapOBB(const BoxCorners& a, const BoxCorners& b, float margin = 8.f)
{
    auto overlapOnAxis = [&](Vec2 axis) -> bool {
        const float len = std::hypot(axis.x, axis.y);
        if (len < 1e-5f) return true;
        axis.x /= len;
        axis.y /= len;
        auto project = [&](const BoxCorners& box) {
            float mn = box.corners[0].x * axis.x + box.corners[0].y * axis.y;
            float mx = mn;
            for (std::size_t i = 1; i < 4; ++i) {
                const float v = box.corners[i].x * axis.x + box.corners[i].y * axis.y;
                mn = std::min(mn, v);
                mx = std::max(mx, v);
            }
            return std::pair{mn, mx};
        };
        const auto [aMin, aMax] = project(a);
        const auto [bMin, bMax] = project(b);
        return (aMax + margin) > bMin && (bMax + margin) > aMin;
    };

    const std::array<Vec2, 4> axes{{
        {a.corners[1].x - a.corners[0].x, a.corners[1].y - a.corners[0].y},
        {a.corners[3].x - a.corners[0].x, a.corners[3].y - a.corners[0].y},
        {b.corners[1].x - b.corners[0].x, b.corners[1].y - b.corners[0].y},
        {b.corners[3].x - b.corners[0].x, b.corners[3].y - b.corners[0].y},
    }};
    for (const auto& ax : axes) {
        if (!overlapOnAxis(ax)) return false;
    }
    return true;
}

[[nodiscard]] inline RayHit ProjectCameraToGround(
    float camX, float camY, float camZ,
    float dirX, float dirY, float dirZ,
    float groundZ = WorkshopGroundZ,
    float minDist = 280.f,
    float maxDist = 2600.f)
{
    const float mag = std::sqrt(dirX * dirX + dirY * dirY + dirZ * dirZ);
    if (!std::isfinite(mag) || mag < 1e-5f) {
        return {};
    }
    dirX /= mag;
    dirY /= mag;
    dirZ /= mag;

    float wx{}, wy{};
    if (dirZ < -0.05f && camZ > groundZ) {
        const float t = std::clamp((groundZ - camZ) / dirZ, minDist, maxDist);
        wx = camX + dirX * t;
        wy = camY + dirY * t;
    } else {
        // Camera looking near horizon/upward: project forward along horizontal view at comfortable build distance.
        const float hMag = std::hypot(dirX, dirY);
        if (hMag < 1e-4f) return {};
        const float dist = 900.f;
        wx = camX + (dirX / hMag) * dist;
        wy = camY + (dirY / hMag) * dist;
    }
    const float minBound = WorkshopOrigin + WorkshopTileSize * 0.5f;
    const float maxBound = WorkshopOrigin + (GridSize - 0.5f) * WorkshopTileSize;
    return {true, std::clamp(wx, minBound, maxBound), std::clamp(wy, minBound, maxBound)};
}

[[nodiscard]] inline std::pair<int, int> SnapWorldToGrid(float wx, float wy, Blueprint bp, int rotation)
{
    const auto& def = GetBlueprint(bp);
    int w = def.width;
    int h = def.depth;
    if (rotation == 90 || rotation == 270) {
        std::swap(w, h);
    }
    const int gx = static_cast<int>(std::floor((wx - WorkshopOrigin) / WorkshopTileSize - w * 0.5f + 0.5f));
    const int gy = static_cast<int>(std::floor((wy - WorkshopOrigin) / WorkshopTileSize - h * 0.5f + 0.5f));
    return {
        std::clamp(gx, 0, std::max(0, GridSize - w)),
        std::clamp(gy, 0, std::max(0, GridSize - h))
    };
}
} // namespace vf
