#include "Runtime.h"
#include "WorkshopOverlay.h"
#include <atomic>
#include <chrono>
#include <format>
#include <fstream>
#include <cmath>
#include <Windows.h>

SKSE_PLUGIN_VERSION = [] {
    SKSE::PluginVersionData v{};
    v.PluginName("VillageFactory");
    v.PluginVersion({1, 0, 1, 0});
    v.CompatibleVersions({SKSE::RUNTIME_SSE_1_7_104});
    v.MinimumRequiredXSEVersion({2, 3, 1, 0});
    return v;
}();

namespace vf {
using namespace std::chrono;
using Clock = steady_clock;
bool clockRegressionLogged{};
DirectTravel journey{};
TravelKey travelKey{};
Clock::time_point travelDeadline{};

void resetSession()
{
    stopDraft();
    clearApplicantPreview();
    resetResidentRoutes();
    resetGuestSession();
    ++generation;
    ++requestNo;
    afterClose = {};
    resetBoard();
    ready = initialized = locked = false;
    clockRegressionLogged = false;
    journey = {};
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

bool initializeSettlement()
{
    if (initialized) return true;
    if (locked || !form<RE::TESWorldSpace>(0x800)) return false;
    auto sentinel = form<RE::TESGlobal>(0x810);
    if (!sentinel) {
        locked = true;
        REX::WARN("[plugin] Missing settlement sentinel global 0x810");
        return false;
    }
    if (sentinel->value != 0) {
        REX::WARN("[plugin] Resetting stale settlement sentinel (value={}) for updated build", sentinel->value);
        sentinel->value = 0;
    }
    town = NewState(now(), static_cast<Id>(Clock::now().time_since_epoch().count()) | 1);
    initialized = true;
    REX::INFO("[plugin] initialized new settlement state at hour {}", town.lastHour);
    return true;
}

void travel(std::string_view source)
{
    if (journey.request()) {
        REX::INFO("[travel] event=requested source={} vale={}", source, atVale());
    } else {
        REX::INFO("[travel] event=request_coalesced source={} queued={} in_flight={}",
            source, journey.queued, journey.inFlight.has_value());
    }
}

bool processTravel()
{
    if (!journey.queued && !journey.inFlight) return false;
    auto p = player();
    auto ui = RE::UI::GetSingleton();
    const bool loaded = p && p->GetParentCell() && p->Get3D() && !p->IsDead();
    const bool blocked = !ui || dialog || ui->GameIsPaused() || ui->IsMenuOpen("Loading Menu") ||
        ui->IsMenuOpen("Main Menu") || ui->IsMenuOpen("Console") || ui->IsMenuOpen("Dialogue Menu");
    if (journey.inFlight) {
        if (journey.arrived(loaded && !blocked, atVale())) {
            REX::INFO("[travel] event=arrived vale={} cell={:#x}", atVale(), p->GetParentCell()->GetFormID());
            journey.inFlight.reset();
        } else if (!blocked && Clock::now() > travelDeadline) {
            REX::WARN("[travel] event=arrival_unconfirmed vale={}", atVale());
            notify("Travel did not complete. Press F6 to retry.");
            journey.inFlight.reset();
        }
        return true;
    }
    const auto direction = journey.begin(loaded, blocked, atVale());
    if (!direction) {
        if (!journey.deferLogged) {
            journey.deferLogged = true;
            REX::INFO("[travel] event=deferred player_loaded={} menu_or_transition={}", loaded, blocked);
        }
        return false;
    }
    afterClose = {};
    ++requestNo;
    stopDraft();
    (void)initializeSettlement();
    if (!moveDirect(*direction)) journey.inFlight.reset();
    else travelDeadline = Clock::now() + seconds(15);
    return true;
}

void tick(bool hotkey)
{
    if (!ready) return;
    pollBoard();
    if (processTravel()) return;
    if (locked) {
        stopDraft();
        if (hotkey) notify("Village read-only. Restore a matching save and co-save.");
        return;
    }
    if (drafting()) {
        if (hotkey) {
            stopDraft();
            rememberGuestTarget();
            manage();
            return;
        }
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
    if (!initializeSettlement()) {
        if (hotkey && !locked) {
            REX::WARN("[plugin] F7 pressed but VillageFactory.esp (WRLD 0x800) is not loaded");
            notify("Missing VillageFactory.esp.");
        }
        return;
    }
    if (town.pending.id) {
        afterClose = {};
        if (hotkey) reconcile();
        return;
    }
    auto elapsed = now();
    if (elapsed < town.lastHour) {
        if (!clockRegressionLogged) {
            REX::WARN("[clock] event=regression observed={} saved={}", elapsed, town.lastHour);
            clockRegressionLogged = true;
        }
        afterClose = {};
        if (hotkey) notify("Village clock is behind its save. Load a matching save and co-save.");
        return;
    }
    clockRegressionLogged = false;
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
    } else if (hotkey) {
        rememberGuestTarget();
        manage();
    }
    if (save.returnMarker || town.claimed)
        if (auto marker = form<RE::TESGlobal>(0x810)) marker->value = 1;
    if (!dialog && !drafting() && atVale()) {
        syncWorld();
        if (!locked) updateResidentRoutes();
        if (!locked) updateGuestVisit();
    }
}

void queueTravelKey(std::string_view source)
{
    const auto epoch = generation;
    SKSE::GetTaskInterface()->AddTask([epoch, source] {
        if (epoch != generation || !ready) return;
        travel(source);
        tick(false);
    });
}

// Runs on the game's Windows message thread. Only sample F6 while Skyrim has focus.
void CALLBACK pollTravelKey(HWND, UINT, UINT_PTR, DWORD)
{
    DWORD process = 0;
    const auto foreground = ::GetForegroundWindow();
    if (foreground) ::GetWindowThreadProcessId(foreground, &process);
    const bool down = process == ::GetCurrentProcessId() && (::GetAsyncKeyState(VK_F6) & 0x8000) != 0;
    if (travelKey.update(down) && ready) queueTravelKey("F6_window");
}

class Controls final : public RE::BSTEventSink<RE::InputEvent*> {
    Clock::time_point next{};
    std::atomic<bool> tickInFlight{};
public:
    RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* events,
        RE::BSTEventSource<RE::InputEvent*>*) override
    {
        bool hotkey = false;
        bool openWorkshop = false;
        std::optional<bool> direct;
        std::uint32_t workshopKey = 0;
        const bool inWorkshop = drafting();

        for (auto e = events ? *events : nullptr; e; e = e->next) {
            auto b = e->AsButtonEvent();
            if (!b || b->GetDevice() != RE::INPUT_DEVICE::kKeyboard) continue;
            const auto code = b->GetIDCode();
            if (code == RE::BSKeyboardDevice::Keys::kF6) {
                if (b->IsDown()) direct = true;
                else if (b->IsUp()) direct = false;
            }
            if (b->IsDown()) {
                if (code == RE::BSKeyboardDevice::Keys::kF7) hotkey = true;
                else if (inWorkshop) {
                    if (code == RE::BSKeyboardDevice::Keys::kEscape ||
                        code == RE::BSKeyboardDevice::Keys::kB ||
                        code == RE::BSKeyboardDevice::Keys::kEnter ||
                        code == RE::BSKeyboardDevice::Keys::kSpacebar ||
                        code == RE::BSKeyboardDevice::Keys::kW ||
                        code == RE::BSKeyboardDevice::Keys::kA ||
                        code == RE::BSKeyboardDevice::Keys::kS ||
                        code == RE::BSKeyboardDevice::Keys::kD ||
                        code == RE::BSKeyboardDevice::Keys::kZ ||
                        code == RE::BSKeyboardDevice::Keys::kQ ||
                        code == RE::BSKeyboardDevice::Keys::kE ||
                        code == RE::BSKeyboardDevice::Keys::kG ||
                        code == RE::BSKeyboardDevice::Keys::kM ||
                        code == 0x17 ||
                        (code >= 0x02 && code <= 0x06) ||
                        code == RE::BSKeyboardDevice::Keys::kLeft ||
                        code == RE::BSKeyboardDevice::Keys::kRight ||
                        code == RE::BSKeyboardDevice::Keys::kUp ||
                        code == RE::BSKeyboardDevice::Keys::kDown ||
                        code == RE::BSKeyboardDevice::Keys::kBracketLeft ||
                        code == RE::BSKeyboardDevice::Keys::kBracketRight) {
                        workshopKey = code;
                    }
                } else if (code == RE::BSKeyboardDevice::Keys::kB && !dialog && atVale()) {
                    openWorkshop = true;
                }
            }
        }
        auto t = Clock::now();
        const auto interval = inWorkshop ? milliseconds(50) : milliseconds(250);
        const bool urgent = hotkey || direct || workshopKey || openWorkshop || afterClose;
        if (ready && (urgent || (t >= next && !tickInFlight.exchange(true)))) {
            if (!urgent) {
                next = t + interval;
            }
            auto epoch = generation;
            const bool counted = !urgent;
            SKSE::GetTaskInterface()->AddTask([this, epoch, hotkey, direct, workshopKey, openWorkshop, counted] {
                struct Guard {
                    std::atomic<bool>& flag;
                    bool active;
                    ~Guard() { if (active) flag.store(false); }
                } guard{tickInFlight, counted};
                if (epoch != generation) return;
                if (direct && travelKey.update(*direct)) travel("F6_input");
                if (workshopKey) {
                    handleWorkshopKey(workshopKey);
                    return;
                }
                if (openWorkshop && !drafting() && !dialog) {
                    startDraft();
                    return;
                }
                tick(hotkey && !direct.value_or(false));
            });
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

class NoticeBoardSink final : public RE::BSTEventSink<RE::TESActivateEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESActivateEvent* event,
        RE::BSTEventSource<RE::TESActivateEvent>*) override
    {
        if (!event || !ready || dialog || drafting()) return RE::BSEventNotifyControl::kContinue;
        auto* actor = event->actionRef.get();
        auto* target = event->objectActivated.get();
        auto* board = form<RE::TESObjectREFR>(0x806);
        auto* storage = form<RE::TESObjectREFR>(0x807);
        if (actor && actor->IsPlayerRef() && target) {
            const auto epoch = generation;
            if (board && target->GetFormID() == board->GetFormID()) {
                REX::INFO("[board] event=notice_board_activated ref={:#x}", board->GetFormID());
                SKSE::GetTaskInterface()->AddTask([epoch] {
                    if (epoch == generation) tick(true);
                });
            } else if (storage && target->GetFormID() == storage->GetFormID()) {
                REX::INFO("[board] event=universal_storage_activated ref={:#x}", storage->GetFormID());
                SKSE::GetTaskInterface()->AddTask([epoch] {
                    if (epoch == generation) openStorage();
                });
            } else if (const Id siteId = constructionSiteForRef(target->GetFormID()); siteId != 0) {
                SKSE::GetTaskInterface()->AddTask([epoch, siteId] {
                    if (epoch != generation || !atVale() || !safe() || drafting()) return;
                    const auto res = HelpBuild(town, siteId);
                    if (res) {
                        const auto stage = static_cast<Stage>(res.amount);
                        REX::INFO("[build] event=player_helped site={} stage={}", siteId, Name(stage));
                        syncWorld();
                        if (stage == Stage::Complete) {
                            notify(std::format("Construction #{} completed!", siteId));
                        } else {
                            notify(std::format("Building #{}: {} (press E again to help build)", siteId, Name(stage)));
                        }
                    } else {
                        status(res);
                    }
                });
            }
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
        static NoticeBoardSink boardSink;
        installWorkshopOverlay();
        if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
            holder->AddEventSink(&boardSink);
            REX::INFO("[boot] event=notice_board_sink_registered ref=0x806");
        }
        // Start the timer on the game's task thread so both key paths share one latch.
        SKSE::GetTaskInterface()->AddTask([] {
            const auto timer = ::SetTimer(nullptr, 0, 30, &pollTravelKey);
            if (timer) REX::INFO("[boot] event=travel_key_registered key=F6 source=window_and_input");
            else REX::WARN("[boot] event=travel_key_timer_unavailable reason=windows_timer_failed");
        });
        if (auto input = RE::BSInputDeviceManager::GetSingleton()) {
            input->AddEventSink(&controls);
            REX::INFO("[boot] event=board_registered key=F7 travel_key=F6");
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

bool refuseBoot(const char* reason)
{
    REX::W32::OutputDebugStringA(reason);
    // The normal REX file sink is installed by SKSE::Init after the guards pass.
    wchar_t* buffer = nullptr;
    const auto result = REX::W32::SHGetKnownFolderPath(REX::W32::FOLDERID_Documents,
        REX::W32::KF_FLAG_DEFAULT, nullptr, std::addressof(buffer));
    const std::unique_ptr<wchar_t[], decltype(&REX::W32::CoTaskMemFree)>
        docs(buffer, REX::W32::CoTaskMemFree);
    if (result == 0 && docs) {
        try {
            const auto directory = std::filesystem::path(docs.get()) / "My Games" / "Skyrim Special Edition" / "SKSE";
            std::ofstream log(directory / "VillageFactory.log", std::ios::app);
            if (log) log << "[warn] [boot] event=refused reason=" << reason << '\n';
        } catch (const std::exception&) {
            REX::W32::OutputDebugStringA("VillageFactory.log unavailable");
        }
    }
    return false;
}
}

SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* skse)
{
    if (!skse || skse->IsEditor() || skse->RuntimeVersion()!=SKSE::RUNTIME_SSE_1_7_104 ||
        skse->SKSEVersion()!=REL::Version(2,3,1,0).pack()) {
        return vf::refuseBoot("unsupported_runtime_or_skse expected=1.7.104.0/2.3.1");
    }
    if (!vf::database()) {
        return vf::refuseBoot("invalid_address_library expected=versionlib-1-7-104-0.bin/v5");
    }
    SKSE::Init(skse, SKSE::InitInfo{.logName = "VillageFactory"});
    REX::INFO("[boot] event=loaded plugin=1.0.1 runtime=1.7.104.0 skse=2.3.1 release_index={}", SKSE::GetReleaseIndex());
    auto messaging = SKSE::GetMessagingInterface();
    if (!messaging || !SKSE::GetSerializationInterface() || !SKSE::GetTaskInterface() ||
        !messaging->RegisterListener(vf::message)) {
        REX::WARN("[boot] event=registration_failed");
        return false;
    }
    vf::registerSave();
    return true;
}
