#include "Runtime.h"
#include <cmath>
#include <mutex>
#include <ranges>

namespace vf {
namespace {
std::mutex ghostMutex;
RE::NiPointer<RE::NiCamera> camera;
RE::NiTransform savedTransform, appliedTransform;
RE::NiNode* cameraParent{};
std::vector<RE::NiPointer<RE::NiAVObject>> hidden;

struct GhostEntry {
    Form refId{};
    float lx{}, ly{}, lz{}, lyaw{};
    bool isCorner{};
    bool isFront{};
};

std::vector<GhostEntry> ghostEntries;
std::optional<Blueprint> ghostBlueprint;
std::optional<Material> ghostMaterial;
std::optional<bool> ghostValid;
bool ghostSpawnAttempted{};
bool workshopPaused{};
bool priorFreezeTime{};

constexpr Form kValidShaderId = 0x5D606;   // EnchGreenFXShader (Skyrim.esm)
constexpr Form kInvalidShaderId = 0xFE68C; // GhostRedFXShader (Skyrim.esm)
constexpr Form kCornerPostId = 0x3AF9D;    // RoadSignPost slim vertical pillar
constexpr Form kFrontMarkerId = 0x5F227;   // ImpBrazier01 front/door indicator

RE::NiCamera* findCamera(RE::NiAVObject* root)
{
    if (!root) return nullptr;
    if (auto result = netimmerse_cast<RE::NiCamera*>(root)) return result;
    if (auto node = root->AsNode()) {
        for (const auto& child : node->GetChildren())
            if (auto found = findCamera(child.get())) return found;
    }
    return nullptr;
}

void refresh(RE::NiCamera& node)
{
    RE::NiUpdateData update{};
    node.UpdateWorldData(&update);
}

void hideNode(RE::NiAVObject* root)
{
    if (!root || root->GetAppCulled()) return;
    if (std::ranges::none_of(hidden, [root](const auto& p){ return p.get() == root; }))
        hidden.emplace_back(root);
    root->SetAppCulled(true);
}

void hideActor(RE::Actor* actor)
{
    if (actor && actor->GetWorldspace() == form<RE::TESWorldSpace>(0x800)) hideNode(actor->Get3D());
}

RE::TESObjectCELL* ghostCellAt(float x, float y)
{
    const int cx = static_cast<int>(std::floor(x / 4096.f));
    const int cy = static_cast<int>(std::floor(y / 4096.f));
    if (std::abs(cx) > 2 || std::abs(cy) > 2) return nullptr;
    auto* anchor = form<RE::TESObjectREFR>(0x820 + (cy + 2) * 5 + cx + 2);
    auto* engine = RE::TES::GetSingleton();
    auto* cell = anchor && engine ? engine->GetCell(RE::NiPoint3{x, y, WorkshopGroundZ}) : nullptr;
    return cell && cell->IsAttached() ? cell : nullptr;
}

RE::NiPoint3 ghostWorldPoint(const Vec2& center, float yawRad, float lx, float ly, float lz)
{
    const float cs = std::cos(yawRad);
    const float sn = std::sin(yawRad);
    return {
        center.x + lx * cs - ly * sn,
        center.y + lx * sn + ly * cs,
        WorkshopGroundZ + lz
    };
}

void applyGhostHighlight(RE::TESObjectREFR* ref, bool valid)
{
    if (!ref) return;
    ref->SetCollision(false);
    if (auto* shader = form<RE::TESEffectShader>(valid ? kValidShaderId : kInvalidShaderId, "Skyrim.esm")) {
        ref->ApplyEffectShader(shader, -1.f);
    }
}

void spawnGhostSetLocked(const Placement& plan, bool valid)
{
    for (const auto& entry : ghostEntries) {
        if (!entry.refId) continue;
        if (auto* ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(entry.refId)) {
            if (ref->IsDynamicForm() && !ref->IsMarkedForDeletion()) {
                ref->Disable();
                ref->SetDelete(true);
            }
        }
    }
    ghostEntries.clear();

    auto* p = player();
    if (!p || !p->GetParentCell() || !p->GetParentCell()->IsAttached()) {
        REX::WARN("[workshop] event=ghost_spawn_skipped reason=player_cell_unattached");
        return;
    }

    const Vec2 center = PlacementWorldCenter(plan);
    const float yawRad = PlacementYawRad(plan);
    unsigned failedCount = 0;

    auto spawnPart = [&](Form baseId, bool localFile, float lx, float ly, float lz, float lyaw, bool corner, bool front) {
        auto* base = form<RE::TESBoundObject>(baseId, localFile ? File : "Skyrim.esm");
        if (!base) {
            ++failedCount;
            REX::WARN("[workshop] event=part_spawn_failed reason=base_missing form={:#x} local={}", baseId, localFile);
            return;
        }
        auto ref = p->PlaceObjectAtMe(base, false);
        if (!ref) {
            ++failedCount;
            REX::WARN("[workshop] event=part_spawn_failed reason=place_returned_null form={:#x}", baseId);
            return;
        }
        const auto pos = ghostWorldPoint(center, yawRad, lx, ly, lz);
        const float rotZ = lyaw - yawRad;
        ref->SetCollision(false);
        ref->SetPosition(pos);
        ref->SetAngle({0.f, 0.f, rotZ});
        ref->Update3DPosition(true);
        applyGhostHighlight(ref.get(), valid);
        ghostEntries.push_back({ref->GetFormID(), lx, ly, lz, lyaw, corner, front});
    };

    // 1:1 complete structure preview parts
    const auto specs = blueprintParts(plan, Stage::Complete, true);
    for (const auto& sp : specs) {
        spawnPart(sp.base, sp.localFile, sp.x, sp.y, sp.z, sp.yaw, false, false);
    }

    // Rectangular box pattern: 4 corner posts marking exact footprint + front entrance marker
    const auto& def = GetBlueprint(plan.blueprint);
    const float hw = def.width * WorkshopTileSize * 0.5f;
    const float hd = def.depth * WorkshopTileSize * 0.5f;
    spawnPart(kCornerPostId, false, -hw, -hd, 0.f, 0.f, true, false);
    spawnPart(kCornerPostId, false,  hw, -hd, 0.f, 0.f, true, false);
    spawnPart(kCornerPostId, false,  hw,  hd, 0.f, 0.f, true, false);
    spawnPart(kCornerPostId, false, -hw,  hd, 0.f, 0.f, true, false);
    if (def.access) {
        spawnPart(kFrontMarkerId, false, 0.f, -hd - 120.f, 0.f, 0.f, false, true);
    }

    ghostBlueprint = plan.blueprint;
    ghostMaterial = plan.material;
    ghostValid = valid;
    ghostSpawnAttempted = true;
    REX::INFO("[workshop] event=ghost_spawned bp={} parts={} failed={} valid={} center=({:.0f},{:.0f})",
        def.name, ghostEntries.size(), failedCount, valid, center.x, center.y);
}
} // namespace

void clearGhostPreview()
{
    std::scoped_lock lock(ghostMutex);
    for (const auto& entry : ghostEntries) {
        if (!entry.refId) continue;
        if (auto* ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(entry.refId)) {
            if (ref->IsDynamicForm() && !ref->IsMarkedForDeletion()) {
                ref->Disable();
                ref->SetDelete(true);
            }
        }
    }
    if (!ghostEntries.empty()) {
        REX::INFO("[workshop] event=ghost_cleared count={}", ghostEntries.size());
    }
    ghostEntries.clear();
    ghostBlueprint.reset();
    ghostMaterial.reset();
    ghostValid.reset();
    ghostSpawnAttempted = false;
}

void updateGhostPreview(const Placement& plan, bool valid)
{
    if (!atVale() || locked) {
        clearGhostPreview();
        return;
    }
    std::scoped_lock lock(ghostMutex);
    const bool configChanged =
        ghostBlueprint != plan.blueprint ||
        ghostMaterial != plan.material ||
        ghostValid != valid;
    if (configChanged || (!ghostSpawnAttempted && ghostEntries.empty())) {
        spawnGhostSetLocked(plan, valid);
        return;
    }
    if (ghostEntries.empty()) {
        // Avoid infinite 25x/sec respawn spam if spawn already failed for this config.
        return;
    }

    const Vec2 center = PlacementWorldCenter(plan);
    const float yawRad = PlacementYawRad(plan);
    for (const auto& entry : ghostEntries) {
        auto* ref = RE::TESForm::LookupByID<RE::TESObjectREFR>(entry.refId);
        if (!ref || ref->IsMarkedForDeletion()) {
            spawnGhostSetLocked(plan, valid);
            return;
        }
        const auto pos = ghostWorldPoint(center, yawRad, entry.lx, entry.ly, entry.lz);
        const float rotZ = entry.lyaw - yawRad;
        ref->SetCollision(false);
        ref->SetPosition(pos);
        ref->SetAngle({0.f, 0.f, rotZ});
        ref->Update3DPosition(true);
    }
}

bool sampleWorkshopTarget(Vec2& outTarget)
{
    auto* p = player();
    if (!p || !atVale()) return false;
    if (auto* camMgr = RE::PlayerCamera::GetSingleton()) {
        if (auto* node = findCamera(camMgr->cameraRoot.get())) {
            const auto& pos = node->world.translate;
            // Column 0 of NiCamera world rotation is the camera forward direction.
            const float dx = node->world.rotate.entry[0][0];
            const float dy = node->world.rotate.entry[1][0];
            const float dz = node->world.rotate.entry[2][0];
            const auto hit = ProjectCameraToGround(pos.x, pos.y, pos.z, dx, dy, dz, WorkshopGroundZ);
            if (hit.hit) {
                outTarget = {hit.x, hit.y};
                return true;
            }
        }
    }
    const float yaw = p->GetAngleZ();
    const auto hit = ProjectCameraToGround(
        p->GetPositionX(), p->GetPositionY(), p->GetPositionZ() + 120.f,
        std::sin(yaw), std::cos(yaw), -0.15f, WorkshopGroundZ);
    if (!hit.hit) return false;
    outTarget = {hit.x, hit.y};
    return true;
}

void setWorkshopPause(bool paused)
{
    auto* main = RE::Main::GetSingleton();
    if (!main) return;
    if (paused && !workshopPaused) {
        priorFreezeTime = main->freezeTime;
        main->freezeTime = true;
        workshopPaused = true;
        REX::INFO("[workshop] event=game_paused prior_freeze={}", priorFreezeTime);
    } else if (!paused && workshopPaused) {
        main->freezeTime = priorFreezeTime;
        workshopPaused = false;
        REX::INFO("[workshop] event=game_resumed freeze={}", main->freezeTime);
    }
}

void restoreBirdView()
{
    setWorkshopPause(false);
    if (camera && camera->parent == cameraParent && camera->local == appliedTransform) {
        camera->local = savedTransform;
        if (camera->parent) refresh(*camera);
    }
    if (camera || !hidden.empty())
        REX::INFO("[planner] event=presentation_restored camera={} nodes={}", bool(camera), hidden.size());
    camera.reset();
    cameraParent = nullptr;
    for (const auto& node : hidden) node->SetAppCulled(false);
    hidden.clear();
}

bool updateBirdView(const BirdView::Pose& pose)
{
    auto actorList = RE::ProcessLists::GetSingleton();
    auto current = RE::PlayerCamera::GetSingleton();
    if (!actorList || !current || !atVale()) return false;
    auto node = findCamera(current->cameraRoot.get());
    if (!node || !node->parent || node->parent->world.scale <= 0.f) return false;
    const bool entering = !camera;
    if (camera && (camera.get() != node || cameraParent != node->parent)) restoreBirdView();
    if (!camera || node->local != appliedTransform) savedTransform = node->local;
    camera = RE::NiPointer<RE::NiCamera>(node);
    cameraParent = node->parent;

    RE::NiTransform world = node->world;
    world.translate = {pose.x, pose.y, pose.z};
    const RE::NiPoint3 focus{pose.targetX, pose.targetY, Ground};
    const auto delta = focus - world.translate;
    const auto length = std::hypot(delta.y, delta.z);
    const float north = delta.y / length;
    const float down = -delta.z / length;
    world.rotate.entry[0][0] = 0;     world.rotate.entry[0][1] = 0;    world.rotate.entry[0][2] = 1;
    world.rotate.entry[1][0] = north; world.rotate.entry[1][1] = down; world.rotate.entry[1][2] = 0;
    world.rotate.entry[2][0] = -down; world.rotate.entry[2][1] = north;world.rotate.entry[2][2] = 0;
    appliedTransform = cameraParent->world.Invert() * world;
    node->local = appliedTransform;
    refresh(*node);
    float x{}, y{}, z{};
    if (!node->WorldPtToScreenPt3(focus, x, y, z, 1e-5f) ||
        !std::isfinite(x) || !std::isfinite(y) || x < 0.f || x > 1.f || y < 0.f || y > 1.f) {
        REX::WARN("[planner] event=camera_projection_rejected x={} y={} z={}", x, y, z);
        restoreBirdView();
        return false;
    }
    hideActor(player());
    if (auto character = player()) hideNode(character->Get3D(true));
    actorList->ForAllActors([](RE::Actor* actor) {
        hideActor(actor);
        return RE::BSContainer::ForEachResult::kContinue;
    });
    if (entering) REX::INFO("[planner] event=bird_view_applied hidden_nodes={}", hidden.size());
    return true;
}
} // namespace vf
