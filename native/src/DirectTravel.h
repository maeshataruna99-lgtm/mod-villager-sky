#pragma once
#include <optional>

namespace vf {
enum class TravelDirection { EnterVale, LeaveVale };

struct TravelKey {
    bool held{};

    bool update(bool down)
    {
        const bool pressed = down && !held;
        held = down;
        return pressed;
    }
};

struct DirectTravel {
    bool queued{};
    bool deferLogged{};
    std::optional<TravelDirection> inFlight{};

    bool request()
    {
        if (queued || inFlight) return false;
        queued = true;
        deferLogged = false;
        return true;
    }

    std::optional<TravelDirection> begin(bool playerLoaded, bool menuOpen, bool insideVale)
    {
        if (!queued || !playerLoaded || menuOpen || inFlight) return {};
        queued = false;
        inFlight = insideVale ? TravelDirection::LeaveVale : TravelDirection::EnterVale;
        return inFlight;
    }

    bool arrived(bool playerLoaded, bool insideVale) const
    {
        return inFlight && playerLoaded && (insideVale == (*inFlight == TravelDirection::EnterVale));
    }
};
}
