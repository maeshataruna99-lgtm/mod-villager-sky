#include "Runtime.h"
#include "ValeRoutes.h"
#include <chrono>
#include <format>
#include <ranges>

namespace vf {
namespace {
constexpr Form CommonBed = 0x30091;
constexpr Form CurrentFollowerFaction = 0x5C84E;
Form inspectedGuest{};
struct Visit {
    Form actor{};
    Form bed{};
    unsigned requests{};
    std::chrono::steady_clock::time_point retry{};
} visit;

auto actorFor(Form id) { return id ? RE::TESForm::LookupByID<RE::Actor>(id) : nullptr; }

bool activeFollower(RE::Actor& actor)
{
    auto faction = form<RE::TESFaction>(CurrentFollowerFaction, "Skyrim.esm");
    return !faction || actor.IsPlayerTeammate() || actor.GetFactionRank(faction, false) >= 0;
}

bool guestLocal(RE::Actor* actor)
{
    return actor && actor != player() && !actor->IsDynamicForm() && actor->Get3D() &&
        !actor->IsDead() && !actor->IsInCombat() && !actor->GetCurrentScene() &&
        !actor->IsCommandedActor() && !actor->IsInKillMove() &&
        actor->GetWorldspace() == form<RE::TESWorldSpace>(0x800);
}

bool guestBedConnected(Id home, unsigned bed)
{
    const auto site = std::ranges::find(town.buildings, home, &Building::id);
    return site != town.buildings.end() && ServiceConnected(town.parcel, site->placement) &&
        siteFixture(home, CommonBed, bed) != nullptr;
}

void addGuest()
{
    auto actor = actorFor(inspectedGuest);
    auto faction = form<RE::TESFaction>(CurrentFollowerFaction, "Skyrim.esm");
    if (!guestLocal(actor) || !faction || !actor->IsPlayerTeammate() || actor->GetFactionRank(faction, false) < 0 ||
        player()->GetPosition().GetDistance(actor->GetPosition()) > 600.f)
        return notify("Look at a nearby active vanilla follower when opening F7.");

    auto proposed = guests;
    const auto result = ReserveGuest(town, proposed, inspectedGuest);
    if (!result) return status(result);
    if (!guestBedConnected(town.playerHome, static_cast<unsigned>(result.amount))) {
        REX::WARN("[guest] event=reservation_rejected reason=bed_unavailable home={} slot={}", town.playerHome, result.amount);
        return notify("The guest bed needs a connected frontage and a loaded home.");
    }
    guests = proposed;
    REX::INFO("[guest] event=reserved ref={:#x} home={} slot={}", inspectedGuest, town.playerHome, result.amount);
    notify("Bed reserved. Your active follower keeps their normal orders.");
}

void invite(Form id, unsigned bed)
{
    auto actor = actorFor(id);
    if (!guestLocal(actor) || activeFollower(*actor) || actor->GetOccupiedFurniture()) {
        REX::WARN("[guest] event=visit_rejected ref={:#x} reason=follower_unavailable_or_busy", id);
        return notify("A guest must be in the Vale, dismissed and free to walk.");
    }
    if (!guestBedConnected(town.playerHome, bed)) return notify("The guest bed is unavailable.");
    auto ref = siteFixture(town.playerHome, CommonBed, bed);
    if (!ref) return;
    visit = {id, ref->GetFormID()};
    REX::INFO("[guest] event=visit_requested ref={:#x} bed={:#x}", id, ref->GetFormID());
    notify("The guest can now walk to their bed.");
}

void guestBoard(unsigned current = 0)
{
    const auto capacity = GuestCapacity(town, town.playerHome);
    if (!capacity || capacity > guests.size()) return notify("Select a residence with guest beds.");
    const auto slot = current % capacity;
    const auto id = guests[slot];
    const auto actor = actorFor(id);
    const auto label = actor && actor->GetName() ? actor->GetName() : id ? "Unavailable guest" : "Vacant";
    prompt(std::format("GUEST RESIDENCE | Bed {} of {}\n{}\nAim at your follower before opening F7 to reserve a bed.",
        slot + 1, capacity, label),
        {"Reserve bed", "Next", "Invite to bed", "Release", "Close"}, [=](unsigned n) {
            if (n == 0) addGuest();
            if (n == 1) guestBoard(slot + 1);
            if (n == 2 && id) invite(id, slot + 1);
            if (n == 3 && id) {
                if (visit.actor == id) visit = {};
                guests[slot] = 0;
                REX::INFO("[guest] event=released ref={:#x} slot={}", id, slot + 1);
                notify("Guest bed released.");
            }
        });
}
}

void rememberGuestTarget()
{
    inspectedGuest = 0;
    auto picker = RE::CrosshairPickData::GetSingleton();
    auto ref = picker ? picker->GetActiveTarget().get() : RE::NiPointer<RE::TESObjectREFR>();
    if (auto actor = ref ? ref->As<RE::Actor>() : nullptr; guestLocal(actor))
        inspectedGuest = actor->GetFormID();
}

void resetGuestSession()
{
    guests = {};
    visit = {};
    inspectedGuest = 0;
}

void endLocalVisits()
{
    if (visit.actor) REX::INFO("[guest] event=visit_cancelled ref={:#x} reason=left_vale", visit.actor);
    visit = {};
    inspectedGuest = 0;
}

void privateResidence(Id home)
{
    if (town.playerHome == home) return guestBoard();
    prompt("Select this site as your private residence?", {"Select home","Cancel"}, [home](unsigned choice) {
        if (choice) return;
        if (!ValidGuests(town, guests, home)) return notify("Release guest beds above the new home's capacity first.");
        for (unsigned i = 0; i < guests.size(); ++i)
            if (guests[i] && !guestBedConnected(home, i+1)) return notify("The new residence has unavailable guest beds.");
        const auto result = SetPlayerHome(town, home);
        status(result, "Private home selected.");
        if (result) {
            visit = {};
            REX::INFO("[guest] event=home_selected home={} capacity={}", home, GuestCapacity(town,home));
        }
    });
}

void updateGuestVisit()
{
    if (!visit.actor || !safe() || !atVale()) return;
    auto actor = actorFor(visit.actor);
    auto bed = RE::TESForm::LookupByID<RE::TESObjectREFR>(visit.bed);
    if (!guestLocal(actor) || activeFollower(*actor) || !bed || !bed->Get3D() ||
        bed->GetWorldspace() != form<RE::TESWorldSpace>(0x800) ||
        bed->GetBaseObject() != form<RE::TESBoundObject>(CommonBed, "Skyrim.esm")) {
        REX::INFO("[guest] event=visit_cancelled ref={:#x} reason=context_changed", visit.actor);
        visit = {};
        return;
    }
    const auto occupied = actor->GetOccupiedFurniture().get();
    if (occupied || actor->GetPosition().GetDistance(bed->GetPosition()) < 128.f) {
        const bool used = occupied ? occupied.get() == bed : bed->ActivateRef(actor,0,nullptr,1,true);
        REX::INFO("[guest] event=visit_finished ref={:#x} bed={:#x} accepted={}", visit.actor, visit.bed, used);
        visit = {};
        return;
    }
    const auto time = std::chrono::steady_clock::now();
    if (time < visit.retry) return;
    if (visit.requests >= 3) {
        REX::WARN("[guest] event=visit_timeout ref={:#x} bed={:#x}", visit.actor, visit.bed);
        visit = {};
        return;
    }
    const auto result = actor->StartPathToReference(bed, 0.f);
    visit.retry = time + std::chrono::seconds(12);
    REX::INFO("[guest] event=path_requested ref={:#x} attempt={} engine_result={}", visit.actor, ++visit.requests, result);
}
}
