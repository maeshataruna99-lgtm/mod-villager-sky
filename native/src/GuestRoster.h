#pragma once
#include "Simulation.h"
#include <algorithm>

namespace vf {
inline constexpr unsigned GuestSlots = 8;
using GuestRoster = std::array<std::uint32_t, GuestSlots>;  // Slot 0 corresponds to home bed 1.

inline unsigned GuestCapacity(const State& state, Id home)
{
    if (!home) return 0;
    const auto site = std::find_if(state.buildings.begin(), state.buildings.end(),
        [home](const auto& b) { return b.id == home && b.stage == Stage::Complete; });
    return site == state.buildings.end() ? 0 : GetBlueprint(site->placement.blueprint).proposedGuestBeds;
}

inline bool ValidGuests(const State& state, const GuestRoster& guests, Id home)
{
    const auto capacity = GuestCapacity(state, home);
    for (unsigned i = 0; i < guests.size(); ++i) {
        auto guest = guests[i];
        if (!guest) continue;
        if (i >= capacity || guest >= 0xFF000000u ||
            std::find(guests.begin(), guests.begin() + i, guest) != guests.begin() + i)
            return false;
    }
    return true;
}

inline Result ReserveGuest(const State& state, GuestRoster& guests, std::uint32_t actor)
{
    const auto capacity = GuestCapacity(state, state.playerHome);
    if (!actor || actor >= 0xFF000000u || capacity > guests.size()) return {Error::InvalidArgument};
    if (std::find(guests.begin(), guests.end(), actor) != guests.end()) return {Error::AlreadyRecruited};
    const auto end = guests.begin() + capacity;
    const auto slot = std::find(guests.begin(), end, 0u);
    if (slot == end) return {Error::NoBed};
    *slot = actor;
    return {Error::None, actor, static_cast<Quantity>(slot - guests.begin() + 1)};
}
}
