#include "Runtime.h"
#include "ValeRoutes.h"
#include <chrono>
#include <ranges>

namespace vf {
namespace {
using Clock = std::chrono::steady_clock;
constexpr auto Bed = 0x30091u;
constexpr auto WorkTable = 0xC234Du;
constexpr auto CookingPot = 0x1010B3u;
struct Destination {
    const Building* site{};
    bool resting{};
};
struct Request {
    Id actor{};
    Form fixture{};
    Form idle{};
    unsigned attempts{};
    bool arrived{};
    Clock::time_point next{}, stopAt{};
};
std::array<Request, MaxWorkers> requests{};

Destination destination(const Worker& worker)
{
    auto find = [](Id id) -> const Building* {
        if (!id) return nullptr;
        auto site = std::ranges::find(town.buildings, id, &Building::id);
        return site == town.buildings.end() ? nullptr : &*site;
    };
    const auto shiftHour = (town.lastHour % 24 + 24 - worker.shiftStart) % 24;
    if (town.policy.autoWork && worker.needs >= 25 && shiftHour < 8) {
        if (const auto* assigned = find(worker.worksite); assigned && CanAssignWorksite(*assigned, worker.role))
            return {assigned, false};
        const Building* selected = nullptr;
        for (const auto& site : town.buildings) {
            if (!site.priority || !CanAssignWorksite(site, worker.role) || !ServiceConnected(town.parcel, site.placement))
                continue;
            if (!selected || site.priority > selected->priority ||
                (site.priority == selected->priority && site.id < selected->id)) selected = &site;
        }
        if (selected) return {selected, false};
    }
    return {find(worker.home), true};
}

Form workIdle(Role role)
{
    switch (role) {
    case Role::Builder: return 0xC432D;     // IdleHammerTableEnter
    case Role::Blacksmith: return 0xCAE0E;  // IdleBlacksmithForgeEnter
    case Role::Farmer: return 0x640FE;      // IdleLooseSweepingStart
    case Role::DairyWorker: return 0x1018EE;  // CraftingCookingPotRoot
    default: return 0;
    }
}

void stopWork(RE::Actor& actor, Request& request)
{
    if (!request.idle) return;
    if (auto process = actor.GetActorRuntimeData().currentProcess) {
        auto current = process->GetCurrentProcessIdle();
        if (current && current == form<RE::TESIdleForm>(request.idle, "Skyrim.esm"))
            process->StopCurrentIdle(&actor, false);
    }
    REX::INFO("[animation] event=work_cycle_released worker={} idle={:#x}", request.actor, request.idle);
    request.idle = 0;
}

void arrive(RE::Actor& actor, RE::TESObjectREFR& fixture, const Worker& worker, const Destination& goal,
            Request& request, Clock::time_point time)
{
    request.arrived = true;
    REX::INFO("[route] event=fixture_reached worker={} site={} ref={:#x} resting={}",
        worker.id, goal.site->id, fixture.GetFormID(), goal.resting);
    if (goal.resting) {
        const bool requested = fixture.ActivateRef(&actor, 0, nullptr, 1, true);
        REX::INFO("[route] event=bed_activation worker={} ref={:#x} result={}",
            worker.id, fixture.GetFormID(), requested);
        return;
    }
    const auto formID = workIdle(worker.role);
    auto process = actor.GetActorRuntimeData().currentProcess;
    auto idle = formID ? form<RE::TESIdleForm>(formID, "Skyrim.esm") : nullptr;
    if (process && idle && !process->GetCurrentProcessIdle() && process->PlayIdle(&actor, idle, &fixture)) {
        request.idle = formID;
        request.stopAt = time + std::chrono::seconds(8);
        REX::INFO("[animation] event=work_cycle_started worker={} site={} idle={:#x}", worker.id, goal.site->id, formID);
    } else if (formID) {
        REX::WARN("[animation] event=work_cycle_unavailable worker={} site={} idle={:#x}", worker.id, goal.site->id, formID);
    }
}
}

void resetResidentRoutes() { requests = {}; }

void updateResidentRoutes()
{
    if (!safe() || !atVale() || drafting()) return;
    const auto time = Clock::now();
    for (size_t i = 0; i < requests.size(); ++i) {
        const auto& worker = town.workers[i];
        auto& request = requests[i];
        if (!worker.id || !worker.present) { request = {}; continue; }
        const auto token = std::ranges::find(save.residents, worker.id, &Person::id);
        if (token == save.residents.end() || !token->ref) continue;
        auto actor = RE::TESForm::LookupByID<RE::Actor>(token->ref);
        if (!actor || !actor->IsDynamicForm() || !actor->Get3D() || actor->IsDead() ||
            actor->GetWorldspace() != form<RE::TESWorldSpace>(0x800)) continue;
        const auto candidate = GetCandidate(town, worker.candidate);
        const auto base = form<RE::TESNPC>(0x850 + candidate.appearance % 8);
        if (!base || actor->GetActorBase() != base) continue;
        if (actor->IsInCombat() || actor->GetCurrentScene() || time >= request.stopAt) stopWork(*actor, request);
        if (actor->IsInCombat() || actor->GetCurrentScene() || actor->IsInKillMove()) continue;

        const auto goal = destination(worker);
        const auto connected = goal.site && ServiceConnected(town.parcel, goal.site->placement);
        const auto fixture = connected ? siteFixture(goal.site->id,
            goal.resting ? Bed : worker.role == Role::DairyWorker ? CookingPot : WorkTable,
            goal.resting ? worker.bed : 0) : nullptr;
        const Form target = fixture ? fixture->GetFormID() : 0;
        if (request.actor != worker.id || request.fixture != target) {
            stopWork(*actor, request);
            request = {worker.id, target};
            if (!target) REX::INFO("[route] event=fixture_pending worker={} site={} connected={}",
                worker.id, goal.site ? goal.site->id : 0, connected);
        }
        if (!fixture || request.arrived || time < request.next) continue;
        if (actor->GetOccupiedFurniture()) {
            // Let the authored package release its furniture before issuing a path.
            if (request.attempts < 3) {
                actor->EvaluatePackage(true, false);
                ++request.attempts;
                request.next = time + std::chrono::seconds(3);
            } else if (request.attempts == 3) {
                REX::WARN("[route] event=furniture_release_timeout worker={} site={} ref={:#x}",
                    worker.id, goal.site->id, target);
                ++request.attempts;
            }
            continue;
        }
        if (actor->GetPosition().GetDistance(fixture->GetPosition()) < 128.f) {
            arrive(*actor, *fixture, worker, goal, request, time);
            continue;
        }
        if (request.attempts == 3) {
            REX::WARN("[route] event=fixture_retry_limit worker={} site={} ref={:#x}", worker.id, goal.site->id, target);
            ++request.attempts;
        }
        if (request.attempts >= 3) continue;
        const auto result = actor->StartPathToReference(fixture, 0.f);
        ++request.attempts;
        request.next = time + std::chrono::seconds(12);
        REX::INFO("[route] event=fixture_requested worker={} site={} ref={:#x} attempt={} engine_result={}",
            worker.id, goal.site->id, target, request.attempts, result);
    }
}
}
