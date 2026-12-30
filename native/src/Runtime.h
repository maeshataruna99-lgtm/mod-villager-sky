#pragma once
#include "Simulation.h"
#include <functional>
#include <optional>
#include <vector>

namespace vf {
using Form = std::uint32_t;
inline constexpr auto File = "VillageFactory.esp";
inline constexpr float TileSize = 640.f;
inline constexpr float Origin = 2048.f - GridSize * TileSize / 2;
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
inline Snapshot save{};
inline State& town = save.state;
inline bool ready{}, locked{}, initialized{};
inline unsigned generation{};
inline std::function<void()> afterClose;
inline bool dialog{};
inline std::uint64_t requestNo{};
inline auto player() { return RE::PlayerCharacter::GetSingleton(); }
template<class T>
T* form(Form key, const char* master = File)
{
    auto data = RE::TESDataHandler::GetSingleton();
    return data ? data->LookupForm<T>(key, master) : nullptr;
}
inline bool atVale() { auto w = form<RE::TESWorldSpace>(0x800); return w && player() && player()->GetWorldspace() == w; }
inline void notify(const std::string& msg) { RE::SendHUDMessage::ShowHUDMessage(msg.c_str()); }
inline void status(Result r, std::string_view ok = "Done")
{
    if (!r) {
        REX::WARN("[board] action failed: {}", ErrorText(r.error));
    } else {
        REX::INFO("[board] action ok: {} (id={}, amount={})", ok, r.id, r.amount);
    }
    notify(std::string(r ? ok : ErrorText(r.error)));
}
bool safe();
Hour now();
void syncWorld();
bool canEditSite(Id site);
void travel();
void exchange(Direction direction, Item item, unsigned count, bool deed = false);
void reconcile();
void manage();
void pollBoard();
void resetBoard();
void prompt(std::string body, std::vector<std::string> choices, std::function<void(unsigned)> action);
void startDraft(Id existing = 0);
void stopDraft();
bool drafting();
void updatePlanner();
void tick(bool hotkey);
void resetSession();
void registerSave();
}
