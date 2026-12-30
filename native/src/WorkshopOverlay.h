#pragma once
#include "WorkshopMath.h"
#include <string>

namespace vf {
struct OverlaySnapshot {
    bool visible{};
    std::size_t categoryIndex{};
    std::size_t itemIndex{};
    Blueprint blueprint{};
    Material material{};
    bool freePlace{};
    bool instantBuild{};
    int rotation{};
    bool valid{};
    std::string statusText;
    std::string purposeText;
    Quantity costTimber{};
    Quantity costStone{};
    Quantity stockTimber{};
    Quantity stockStone{};
    Quantity treasury{};
    std::uint8_t villageLevel{1};
};

void installWorkshopOverlay();
void setWorkshopOverlay(const OverlaySnapshot& snapshot);
void hideWorkshopOverlay();
} // namespace vf
