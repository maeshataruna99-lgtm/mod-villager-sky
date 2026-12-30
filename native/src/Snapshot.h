#pragma once
#include "Simulation.h"
#include <algorithm>
#include <cstdint>

namespace vf {
using Form = std::uint32_t;
inline constexpr unsigned Parts = 18;
struct Structure {
    Id id{};
    std::array<Form, Parts> refs{};
};
struct Person { Id id{}; Form ref{}; };
struct Snapshot {
    State state{};
    Form returnMarker{};
    std::array<Structure, MaxBuildings> visuals{};
    std::array<Person, MaxWorkers> residents{};
    std::array<Person, 2*MaxBuildings> herd{};
};

inline bool ValidReferenceIndex(const Snapshot& snapshot)
{
    std::array<Form, 1 + MaxBuildings * (Parts + 2) + MaxWorkers> refs{};
    auto end = refs.begin();
    auto add = [&](Form id) {
        if (id == 0) return true;
        if (id < 0xFF000000u) return false;
        *end++ = id;
        return true;
    };
    if (!add(snapshot.returnMarker)) return false;
    for (const auto& model : snapshot.visuals) {
        for (auto id : model.refs)
            if (id && (!model.id || model.id >= snapshot.state.nextId || !add(id))) return false;
    }
    auto people = [&](const auto& tokens) {
        for (const auto& token : tokens) {
            if ((token.id == 0) != (token.ref == 0) || token.id >= snapshot.state.nextId || !add(token.ref))
                return false;
        }
        return true;
    };
    if (!people(snapshot.residents) || !people(snapshot.herd)) return false;
    std::sort(refs.begin(), end);
    return std::adjacent_find(refs.begin(), end) == end;
}
}
