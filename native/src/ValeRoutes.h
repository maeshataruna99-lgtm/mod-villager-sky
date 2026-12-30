#pragma once
#include "Simulation.h"
#include <optional>

namespace vf {
struct RouteTile { int x{}, y{}; };
inline constexpr bool IsValeRoute(int x, int y)
{
    return (x >= 1 && x < GridSize-1 && (y == 5 || y == 12 || y == 19))
           || (x == 1 && y >= 5 && y <= 19);
}
inline constexpr std::uint32_t RouteMarker(RouteTile tile)
{
    return 0xB00 + tile.y * GridSize + tile.x;
}
[[nodiscard]] std::optional<RouteTile> SiteRoute(const Parcel& parcel, const Placement& placement);
[[nodiscard]] bool ServiceConnected(const Parcel& parcel, const Placement& placement);
[[nodiscard]] bool ReserveValeRoutes(State& state);
}
