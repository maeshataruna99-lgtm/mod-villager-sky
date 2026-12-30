#include "Runtime.h"
#include <chrono>
#include <fstream>
#include <cmath>

SKSE_PLUGIN_VERSION = [] {
    SKSE::PluginVersionData v{};
    v.PluginName("VillageFactory");
    v.PluginVersion({1, 0, 0, 0});
    v.CompatibleVersions({SKSE::RUNTIME_SSE_1_7_104});
    v.MinimumRequiredXSEVersion({2, 3, 1, 0});
    return v;
}();

namespace vf {
using namespace std::chrono;
using Clock = steady_clock;

void resetSession()
{
    stopDraft();
    ++generation;
    ++requestNo;
    afterClose = {};
    resetBoard();
    ready = initialized = locked = false;
    save = {};
}

Hour now()
{
    auto cal = RE::Calendar::GetSingleton();
    double hours = cal ? cal->GetHoursPassed() : -1;
    if (!std::isfinite(hours) || hours < 0 || hours > 1e10) return town.lastHour;
    return static_cast<Hour>(hours);
}

bool safe()
{
    auto p = player();
    auto ui = RE::UI::GetSingleton();
    return ready && !locked && p && p->GetParentCell() && p->Get3D() && ui &&
        !ui->GameIsPaused() && !ui->IsMenuOpen("Dialogue Menu") && !ui->IsMenuOpen("Loading Menu") &&
        !ui->IsMenuOpen("Main Menu") && !ui->IsMenuOpen("Console") && !p->IsInCombat() &&
        !p->IsDead() && !p->IsInKillMove() && !p->IsOnMount() && !p->GetCurrentScene() && !p->GetOccupiedFurniture();
}

void tick(bool hotkey)
{
    if (!ready) return;
    pollBoard();
    if (locked) {
        if (hotkey) notify("Village read-only. Restore a matching save and co-save.");
        return;
    }
    if (drafting()) {
        updatePlanner();
        return;
    }
    auto ui = RE::UI::GetSingleton();
    if (!ui || dialog || ui->GameIsPaused()) return;
    if (!safe()) {
        if (afterClose) {
            REX::WARN("[board] event=action_cancelled reason=unsafe_context");
            afterClose = {};
        }
        if (hotkey) notify("Village board unavailable here.");
        return;
    }
    if (!initialized) {
        if (!form<RE::TESWorldSpace>(0x800)) {
            if (hotkey) {
                REX::WARN("[plugin] F7 pressed but VillageFactory.esp (WRLD 0x800) is not loaded");
                notify("Missing VillageFactory.esp.");
            }
            return;
        }
        auto sentinel = form<RE::TESGlobal>(0x810);
        if (!sentinel || sentinel->value != 0) {
            locked = true;
            REX::WARN("[plugin] Missing co-save or settlement sentinel (sentinel={}, value={})",
                sentinel != nullptr, sentinel ? sentinel->value : -1.f);
            return;
        }
        town = NewState(now(), static_cast<Id>(Clock::now().time_since_epoch().count()) | 1);
        initialized = true;
        REX::INFO("[plugin] initialized new settlement state at hour {}", town.lastHour);
    }
    if (town.pending.id) {
        afterClose = {};
        if (hotkey) reconcile();
        return;
    }
    auto elapsed = now();
    if (elapsed > town.lastHour) {
        const State before = town;
        auto a = Advance(town, elapsed, 8);
        if (town.claimed && a.processed) {
            REX::INFO("[clock] event=advanced from={} to={} target={} remaining={}",
                before.lastHour, town.lastHour, elapsed, a.remaining);
            for (size_t i = 0; i < town.buildings.size(); ++i) {
                const auto& b = town.buildings[i];
                if (b.id && b.stage != before.buildings[i].stage)
                    REX::INFO("[construction] event=stage_changed site={} stage={} hour={}",
                        b.id, Name(b.stage), town.lastHour);
            }
            if (before.manual.target && !town.manual.target) {
                if (town.manual.lastError == Error::None)
                    REX::INFO("[work] event=completed site={} task={}", before.manual.target, Name(before.manual.task));
                else
                    REX::WARN("[work] event=interrupted site={} task={} reason={}",
                        before.manual.target, Name(before.manual.task), ErrorText(town.manual.lastError));
            }
            if (before.visitor.id != town.visitor.id)
                REX::INFO("[market] event=window_scheduled buyer={} open={} close={}",
                    town.visitor.id, town.visitor.openHour, town.visitor.closeHour);
            if (before.visitor.sold != town.visitor.sold || before.treasury != town.treasury)
                REX::INFO("[economy] event=balance_changed treasury={} sold={} wages={} sales={}",
                    town.treasury, town.visitor.sold, town.currentWeek.wagesGold, town.currentWeek.salesGold);
        }
        if (a.error != Error::None || a.remaining) {
            if (a.error != Error::None) {
                REX::WARN("[plugin] simulation Advance error={} target={} lastHour={}",
                    ErrorText(a.error), elapsed, town.lastHour);
            }
            if (hotkey) notify(a.remaining ? "Catching up. Open the board again shortly." : "Village clock suspended.");
            return;
        }
    }
    if (afterClose) {
        auto action = std::exchange(afterClose, {});
        action();
    } else if (hotkey) manage();
    if (save.returnMarker || town.claimed)
        if (auto marker = form<RE::TESGlobal>(0x810)) marker->value = 1;
    if (!dialog && !drafting() && atVale()) syncWorld();
}

class Controls final : public RE::BSTEventSink<RE::InputEvent*> {
    Clock::time_point next{};
public:
    RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* events,
        RE::BSTEventSource<RE::InputEvent*>*) override
    {
        bool hotkey = false;
        for (auto e = events ? *events : nullptr; e; e = e->next) {
            auto b = e->AsButtonEvent();
            if (b && b->IsDown() && b->GetDevice() == RE::INPUT_DEVICE::kKeyboard &&
                b->GetIDCode() == RE::BSKeyboardDevice::Keys::kF7) hotkey = true;
        }
        auto t = Clock::now();
        if (ready && (hotkey || t >= next || afterClose)) {
            next = t + milliseconds(250);
            auto epoch = generation;
            SKSE::GetTaskInterface()->AddTask([epoch,hotkey] {
                if (epoch == generation) tick(hotkey);
            });
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

void message(SKSE::MessagingInterface::Message* msg)
{
    using M = SKSE::MessagingInterface;
    switch (msg->type) {
    case M::kDataLoaded: {
        static Controls controls;
        if (auto input = RE::BSInputDeviceManager::GetSingleton()) {
            input->AddEventSink(&controls);
            REX::INFO("[boot] event=board_registered key=F7");
        } else {
            REX::WARN("[boot] event=board_unavailable reason=input_manager_missing");
        }
        break;
    }
    case M::kPreLoadGame:
        REX::INFO("[plugin] kPreLoadGame -> resetSession");
        resetSession();
        break;
    case M::kPostLoadGame:
        ready = msg->data != nullptr;
        REX::INFO("[plugin] kPostLoadGame ready={} initialized={} locked={}", ready, initialized, locked);
        break;
    case M::kNewGame:
        REX::INFO("[plugin] kNewGame -> resetSession");
        resetSession();
        ready = true;
        break;
    }
}

bool database()
{
    std::ifstream stream("Data/SKSE/Plugins/versionlib-1-7-104-0.bin", std::ios::binary);
    std::array<std::uint32_t,24> fields{};
    if (!stream.read(reinterpret_cast<char*>(fields.data()), sizeof(fields))) return false;
    stream.seekg(0, std::ios::end);
    return fields[0]==5 && fields[1]==1 && fields[2]==7 && fields[3]==104 && fields[4]==0 &&
           fields[21]==8 && fields[22]==0 && fields[23]>0 &&
           static_cast<std::uint64_t>(stream.tellg()) == 96ull+4ull*fields[23];
}
}

SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* skse)
{
    if (!skse || skse->IsEditor() || skse->RuntimeVersion()!=SKSE::RUNTIME_SSE_1_7_104 ||
        skse->SKSEVersion()!=REL::Version(2,3,1,0).pack()) {
        REX::W32::OutputDebugStringA("Village Factory requires Steam 1.7.104.0 and SKSE 2.3.1.");
        return false;
    }
    if (!vf::database()) {
        REX::W32::OutputDebugStringA("Village Factory requires the 1.7.104.0 Address Library v5 database.");
        return false;
    }
    SKSE::Init(skse, SKSE::InitInfo{});
    REX::INFO("Village Factory 1.0 development | Steam 1.7.104.0 | SKSE 2.3.1 release {}", SKSE::GetReleaseIndex());
    auto messaging = SKSE::GetMessagingInterface();
    if (!messaging || !SKSE::GetSerializationInterface() || !SKSE::GetTaskInterface() ||
        !messaging->RegisterListener(vf::message)) return false;
    vf::registerSave();
    return true;
}
