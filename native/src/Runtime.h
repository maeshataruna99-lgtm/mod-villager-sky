#pragma once
#include "Snapshot.h"
#include "BirdView.h"
#include "GuestRoster.h"
#include "DirectTravel.h"
#include "WorkshopMath.h"
#include <functional>
#include <optional>
#include <vector>

namespace vf {
inline constexpr auto File = "VillageFactory.esp";
inline Snapshot save{};
inline State& town = save.state;
inline GuestRoster guests{};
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
    if (!data) return nullptr;
    if constexpr (std::is_same_v<T, RE::TESBoundObject>) {
        auto* raw = data->LookupForm(key, master);
        return (raw && raw->IsBoundObject()) ? static_cast<RE::TESBoundObject*>(raw) : nullptr;
    } else {
        return data->LookupForm<T>(key, master);
    }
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
void showApplicantPreview(const Candidate& candidate);
void clearApplicantPreview();
RE::TESObjectREFR* siteFixture(Id site, Form base, unsigned ordinal = 0);
void updateResidentRoutes();
void resetResidentRoutes();
void endLocalVisits();
void rememberGuestTarget();
void resetGuestSession();
void updateGuestVisit();
void privateResidence(Id home);
bool canEditSite(Id site);
void travel(std::string_view source = "board");
bool moveDirect(TravelDirection direction);
void exchange(Direction direction, Item item, unsigned count, bool deed = false);
void reconcile();
void manage();
void openStorage();
void pollBoard();
void resetBoard();
void prompt(std::string body, std::vector<std::string> choices, std::function<void(unsigned)> action);
struct PartSpec {
    Form base{};
    bool localFile{};
    float x{}, y{}, z{}, yaw{};
    bool ghost{};
};
std::vector<PartSpec> blueprintParts(const Placement& p, Stage stage, bool withCrops, std::uint8_t tier = 1);
Id constructionSiteForRef(Form refId);
void setWorkshopPause(bool paused);
void startDraft(Id existing = 0);
void stopDraft();
bool drafting();
void handleWorkshopKey(std::uint32_t key);
void updatePlanner();
bool sampleWorkshopTarget(Vec2& outTarget);
void updateGhostPreview(const Placement& plan, bool valid);
void clearGhostPreview();
bool updateBirdView(const BirdView::Pose& pose);
void restoreBirdView();
void tick(bool hotkey);
void resetSession();
void registerSave();
}
