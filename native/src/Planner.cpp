#include "Runtime.h"
#include "WorkshopOverlay.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <format>
#include <mutex>
#include <ranges>

namespace vf {
namespace {
using Clock = std::chrono::steady_clock;

std::mutex plannerMutex;
std::atomic<bool> active{};
Id editingId{};
Placement draft{};
BirdView view{};
std::size_t activeCategory{};
std::size_t activeItem{};
bool instantBuild{false}; // Default false: placed buildings start as ghost construction sites for workers & player!
std::optional<Error> lastShownError;
Clock::time_point lastBannerAt{};

void syncCategoryFromBlueprint(Blueprint bp)
{
    for (std::size_t c = 0; c < kWorkshopCategories.size(); ++c) {
        for (std::size_t i = 0; i < kWorkshopCategories[c].count; ++i) {
            if (kWorkshopCategories[c].items[i] == bp) {
                activeCategory = c;
                activeItem = i;
                return;
            }
        }
    }
    activeCategory = 0;
    activeItem = 0;
}

PlacementQuote evaluateDraft()
{
    if (editingId) {
        return {QuoteMove(town, editingId, draft).error, {}, {}};
    }
    return QuotePlacement(town, draft);
}

BirdView::Pose workshopCameraPose()
{
    const Vec2 c = PlacementWorldCenter(draft);
    const float distance = view.zoom == 0 ? 1500.f : view.zoom == 1 ? 2200.f : 3200.f;
    return {c.x, c.y - distance * 0.48f, WorkshopGroundZ + distance, c.x, c.y};
}

void pushOverlayAndVisuals(bool announceToast = false)
{
    const auto quote = evaluateDraft();
    const bool valid = bool(quote);
    updateBirdView(workshopCameraPose());
    updateGhostPreview(draft, valid);

    OverlaySnapshot snap{};
    snap.visible = true;
    snap.categoryIndex = activeCategory;
    snap.itemIndex = activeItem;
    snap.blueprint = draft.blueprint;
    snap.material = draft.material;
    snap.freePlace = draft.freePlace != 0;
    snap.instantBuild = instantBuild;
    snap.rotation = draft.rotation;
    snap.valid = valid;
    snap.statusText = valid ? "READY TO PLACE" : std::string(ErrorText(quote.error));
    snap.purposeText = std::string(BlueprintPurpose(draft.blueprint));
    snap.costTimber = quote.cost.timber;
    snap.costStone = quote.cost.stone;
    snap.stockTimber = Stock(town, Item::Timber).available;
    snap.stockStone = Stock(town, Item::Stone).available;
    snap.treasury = town.treasury;
    snap.villageLevel = town.level;
    setWorkshopOverlay(snap);

    const auto nowTp = Clock::now();
    if (!announceToast && lastShownError == quote.error && nowTp - lastBannerAt < std::chrono::seconds(2)) {
        return;
    }
    lastShownError = quote.error;
    lastBannerAt = nowTp;

    const auto& cat = kWorkshopCategories[activeCategory];
    const auto& def = GetBlueprint(draft.blueprint);
    notify(std::format("[{}] {} ({}x{}, Lv{}) | {} | {}",
        cat.shortTag, def.name, def.width, def.depth, RequiredLevel(draft.blueprint),
        draft.freePlace ? "FREE" : "GRID", valid ? "READY" : ErrorText(quote.error)));
}

void closeWorkshopLocked()
{
    hideWorkshopOverlay();
    clearGhostPreview();
    restoreBirdView();
    if (active.load()) {
        REX::INFO("[workshop] event=closed id={}", editingId);
    }
    active.store(false);
    editingId = 0;
    lastShownError.reset();
}

void commitDraftLocked()
{
    if (!active.load()) return;
    if (!atVale() || locked || !town.claimed) {
        REX::WARN("[workshop] event=commit_rejected reason=unsafe_context id={}", editingId);
        notify("Workshop placement unavailable here.");
        return;
    }
    if (editingId && !canEditSite(editingId)) return;

    const auto result = editingId
        ? MoveBuilding(town, editingId, draft)
        : CommitPlacement(town, draft, instantBuild);

    if (!result) {
        REX::WARN("[workshop] event=place_failed bp={} free={} rot={} err={}",
            GetBlueprint(draft.blueprint).name, draft.freePlace, draft.rotation, ErrorText(result.error));
        notify(std::string(ErrorText(result.error)));
        return;
    }

    const auto placedName = GetBlueprint(draft.blueprint).name;
    REX::INFO("[workshop] event=placed action={} id={} bp={} free={} x={} y={} wx={:.1f} wy={:.1f} rot={} mat={} instant={}",
        editingId ? "move" : "build", result.id, placedName, draft.freePlace,
        draft.x, draft.y, draft.worldX, draft.worldY, draft.rotation,
        Name(draft.material), instantBuild);

    clearGhostPreview();
    if (auto* sentinel = form<RE::TESGlobal>(0x810)) sentinel->value = 1;

    if (editingId) {
        const Id moved = editingId;
        closeWorkshopLocked();
        syncWorld();
        notify(std::format("Moved {} #{}.", placedName, moved));
        return;
    }

    // Materialize the new construction ghost (or instant building) in the world immediately!
    active.store(false);
    syncWorld();
    active.store(true);

    notify(std::format("Placed {} #{}! ({})", placedName, result.id,
        instantBuild ? "Complete" : "Ghost construction site — exit Workshop for workers/player to build"));
    lastShownError.reset();
    pushOverlayAndVisuals(false);
}
} // namespace

bool drafting() { return active.load(std::memory_order_acquire); }

void startDraft(Id existing)
{
    std::scoped_lock lock(plannerMutex);
    if (active.load()) {
        closeWorkshopLocked();
        notify("Workshop closed.");
        return;
    }
    if (!atVale() || !safe() || !town.claimed) {
        REX::WARN("[workshop] event=entry_rejected id={} atVale={} claimed={}", existing, atVale(), town.claimed);
        return notify(town.claimed ? "Workshop unavailable here." : "Claim Birchwater Vale first (use Notice Board / F7).");
    }
    if (existing && !canEditSite(existing)) return;
    editingId = existing;
    // Default cursor near player's current position in buildable north zone
    draft = {Blueprint::Blacksmith, 10, 8, 0, Material::Wood, 0, 0.f, 0.f};
    if (auto* p = player()) {
        const auto [gx, gy] = SnapWorldToGrid(p->GetPositionX(), p->GetPositionY() + 640.f, draft.blueprint, 0);
        draft.x = gx;
        draft.y = gy;
    }
    const Vec2 initCenter = PlacementWorldCenter(draft);
    draft.worldX = initCenter.x;
    draft.worldY = initCenter.y;
    if (existing) {
        auto it = std::ranges::find(town.buildings, existing, &Building::id);
        if (it == town.buildings.end()) {
            editingId = 0;
            return notify("Site not found.");
        }
        draft = it->placement;
    }
    syncCategoryFromBlueprint(draft.blueprint);
    view = {};
    lastShownError.reset();
    active.store(true);
    setWorkshopPause(true);
    REX::INFO("[workshop] event=opened id={} category={} bp={} free={} instant={} bird_view=true paused=true",
        editingId, kWorkshopCategories[activeCategory].name,
        GetBlueprint(draft.blueprint).name, draft.freePlace, instantBuild);
    pushOverlayAndVisuals(true);
}

void stopDraft()
{
    std::scoped_lock lock(plannerMutex);
    closeWorkshopLocked();
}

void handleWorkshopKey(std::uint32_t key)
{
    std::scoped_lock lock(plannerMutex);
    if (!active.load()) return;
    REX::INFO("[workshop] event=key code={:#x} bp={} free={} rot={}",
        key, GetBlueprint(draft.blueprint).name, draft.freePlace, draft.rotation);
    using K = RE::BSKeyboardDevice::Keys;

    if (key == K::kEscape || key == K::kB) {
        closeWorkshopLocked();
        notify("Workshop closed. Workers can now construct ghost sites!");
        return;
    }
    if (key == K::kEnter || key == K::kSpacebar) {
        commitDraftLocked();
        return;
    }
    // Bird View Pan: W / A / S / D
    if (key == K::kW || key == K::kS || key == K::kA || key == K::kD) {
        const float freeStep = 160.f;
        const float minBound = WorkshopOrigin + WorkshopTileSize;
        const float maxBound = WorkshopOrigin + (GridSize - 1) * WorkshopTileSize;
        if (draft.freePlace) {
            if (key == K::kA) draft.worldX = std::max(minBound, draft.worldX - freeStep);
            if (key == K::kD) draft.worldX = std::min(maxBound, draft.worldX + freeStep);
            if (key == K::kS) draft.worldY = std::max(minBound, draft.worldY - freeStep);
            if (key == K::kW) draft.worldY = std::min(maxBound, draft.worldY + freeStep);
        } else {
            if (key == K::kA) draft.x = std::max(0, draft.x - 1);
            if (key == K::kD) draft.x = std::min(GridSize - 1, draft.x + 1);
            if (key == K::kS) draft.y = std::max(0, draft.y - 1);
            if (key == K::kW) draft.y = std::min(GridSize - 1, draft.y + 1);
            const Vec2 c = PlacementWorldCenter(draft);
            draft.worldX = c.x;
            draft.worldY = c.y;
        }
        pushOverlayAndVisuals(false);
        return;
    }
    if (key == K::kZ) {
        view.zoomIn();
        pushOverlayAndVisuals(false);
        return;
    }
    if (key == K::kQ || key == K::kE) {
        const int step = draft.freePlace ? 15 : 90;
        const int delta = (key == K::kQ) ? -step : step;
        draft.rotation = (draft.rotation + delta + 360) % 360;
        pushOverlayAndVisuals(true);
        return;
    }
    if (key == K::kG) {
        if (!draft.freePlace) {
            const Vec2 c = PlacementWorldCenter(draft);
            draft.freePlace = 1;
            draft.worldX = c.x;
            draft.worldY = c.y;
        } else {
            draft.freePlace = 0;
            draft.rotation = ((draft.rotation + 45) / 90 * 90) % 360;
            const auto [gx, gy] = SnapWorldToGrid(draft.worldX, draft.worldY, draft.blueprint, draft.rotation);
            draft.x = gx;
            draft.y = gy;
        }
        REX::INFO("[workshop] event=mode_toggled free={} rot={}", draft.freePlace, draft.rotation);
        pushOverlayAndVisuals(true);
        return;
    }

    if (editingId) return;

    // Category tabs: 1..5 or Left/Right
    if (key >= 0x02 && key <= 0x06) {
        activeCategory = static_cast<std::size_t>(key - 0x02);
        activeItem = 0;
        draft.blueprint = kWorkshopCategories[activeCategory].items[0];
        pushOverlayAndVisuals(true);
        return;
    }
    if (key == K::kLeft || key == K::kRight) {
        const std::size_t n = kWorkshopCategories.size();
        activeCategory = (key == K::kLeft) ? (activeCategory + n - 1) % n : (activeCategory + 1) % n;
        activeItem = 0;
        draft.blueprint = kWorkshopCategories[activeCategory].items[0];
        pushOverlayAndVisuals(true);
        return;
    }
    if (key == K::kUp || key == K::kDown || key == K::kBracketLeft || key == K::kBracketRight) {
        const auto& cat = kWorkshopCategories[activeCategory];
        const bool prev = (key == K::kUp || key == K::kBracketLeft);
        activeItem = prev ? (activeItem + cat.count - 1) % cat.count : (activeItem + 1) % cat.count;
        draft.blueprint = cat.items[activeItem];
        pushOverlayAndVisuals(true);
        return;
    }
    if (key == K::kM) {
        draft.material = draft.material == Material::Wood ? Material::Stone : Material::Wood;
        pushOverlayAndVisuals(true);
        return;
    }
    if (key == 0x17) { // kI = toggle Ghost Construction vs Instant Build
        instantBuild = !instantBuild;
        pushOverlayAndVisuals(true);
        return;
    }
}

void updatePlanner()
{
    std::scoped_lock lock(plannerMutex);
    if (!active.load()) return;
    if (!atVale() || locked) {
        REX::WARN("[workshop] event=aborted reason=left_vale_or_locked id={}", editingId);
        closeWorkshopLocked();
        return;
    }
    pushOverlayAndVisuals(false);
}
} // namespace vf
