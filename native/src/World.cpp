#include "Runtime.h"
#include "ValeRoutes.h"
#include "ServiceBay.h"
#include <cmath>
#include <numbers>
#include <ranges>

namespace vf {
namespace {
using Ref = RE::TESObjectREFR;
constexpr float quarter = std::numbers::pi_v<float> / 2;
struct Transform {
    RE::NiPoint3 center;
    float angle;
    Transform(Placement p)
    {
        const Vec2 c = PlacementWorldCenter(p);
        center = {c.x, c.y, WorkshopGroundZ};
        angle = PlacementYawRad(p);
    }
    RE::NiPoint3 point(float x, float y, float z=0) const
    {
        return center+RE::NiPoint3{x*std::cos(angle)-y*std::sin(angle),
            x*std::sin(angle)+y*std::cos(angle),z};
    }
};

RE::TESObjectCELL* loadedCell(RE::NiPoint3 p)
{
    int x = int(std::floor(p.x/4096)), y = int(std::floor(p.y/4096));
    if (std::abs(x)>2 || std::abs(y)>2) return nullptr;
    auto r = form<Ref>(0x820+(y+2)*5+x+2);
    auto engine = RE::TES::GetSingleton();
    auto cell = r && engine ? engine->GetCell(p) : nullptr;
    return cell && cell->IsAttached() ? cell : nullptr;
}

RE::NiPointer<Ref> spawnInCell(RE::TESBoundObject* base, RE::TESObjectCELL* cell, RE::NiPoint3 position, float yaw)
{
    if (!base || !cell || !cell->IsAttached()) return {};
    Ref* origin = nullptr;
    const int cx = static_cast<int>(std::floor(position.x / 4096.f));
    const int cy = static_cast<int>(std::floor(position.y / 4096.f));
    if (std::abs(cx) <= 2 && std::abs(cy) <= 2) {
        origin = form<Ref>(0x820 + (cy + 2) * 5 + cx + 2);
    }
    if (!origin) origin = player();
    if (!origin) return {};
    auto ref = origin->PlaceObjectAtMe(base, true);
    if (!ref) return {};
    ref->SetPosition(position);
    ref->SetAngle({0.f, 0.f, yaw});
    ref->Update3DPosition(true);
    return ref;
}

Ref* owned(Form id)
{
    if (!id) return nullptr;
    auto r = RE::TESForm::LookupByID<Ref>(id);
    if (!r || !r->IsDynamicForm() || r->IsMarkedForDeletion()) {
        REX::WARN("[world] owned ref {:#x} missing, non-dynamic, or deleted; locking read-only", id);
        locked = true;
        return nullptr;
    }
    return r;
}

void removePart(Form& id)
{
    if (locked) return;
    if (auto r = owned(id)) {
        if (r->As<RE::Actor>() || r->GetWorldspace() != form<RE::TESWorldSpace>(0x800) ||
            (r->GetBaseObject() && r->GetBaseObject()->As<RE::TESObjectCONT>() && r->GetInventoryCount() != 0)) {
            REX::WARN("[world] event=remove_ref_rejected form={:#x}", id);
            locked = true;
            return;
        }
        r->Disable();
        r->SetDelete(true);
        REX::INFO("[world] event=ref_removed form={:#x}", id);
        id = 0;
    }
}

void place(Form& id, RE::TESBoundObject* base, RE::NiPoint3 point, float yaw, bool ghost = false)
{
    if (locked) return;
    if (!base) {
        REX::WARN("[world] event=placement_refused reason=asset_missing x={} y={}", point.x, point.y);
        locked = true;
        return;
    }
    auto targetCell = loadedCell(point);
    if (!targetCell) return;
    if (auto ref = owned(id)) {
        if (ref->GetBaseObject() == base) {
            if (ref->GetPosition().GetDistance(point)>1.f || std::abs(ref->GetAngleZ()-yaw)>0.005f) {
                ref->SetPosition(point);
                ref->SetAngle({0,0,yaw});
                ref->Update3DPosition(true);
            }
            ref->SetCollision(!ghost);
            return;
        }
        removePart(id);
    }
    if (locked) return;
    auto r = spawnInCell(base, targetCell, point, yaw);
    if (!r) {
        REX::WARN("[world] event=placement_failed base={:#x} cell={:#x}", base->GetFormID(), targetCell->GetFormID());
        locked = true;
        return;
    }
    r->SetCollision(!ghost);
    if (ghost) {
        if (auto* shader = form<RE::TESEffectShader>(0x64D67, "Skyrim.esm")) { // GhostEtherealFXShader
            r->ApplyEffectShader(shader, -1.f);
        }
    }
    id = r->GetFormID();
    REX::INFO("[world] event=ref_placed form={:#x} base={:#x} ghost={} x={:.0f} y={:.0f}",
        id, base->GetFormID(), ghost, point.x, point.y);
}
} // namespace

std::vector<PartSpec> blueprintParts(const Placement& p, Stage stage, bool withCrops, std::uint8_t tier)
{
    std::vector<PartSpec> out;
    const auto bp = p.blueprint;
    const bool stone = p.material == Material::Stone;
    auto add = [&](Form obj, float x = 0, float y = 0, float z = 0, float a = 0, bool ghost = false) {
        if (out.size() >= Parts) return;
        out.push_back({obj, obj == 0x811, x, y, z, a, ghost});
    };

    if (stage != Stage::Complete) {
        auto targetParts = blueprintParts(p, Stage::Complete, false, tier);
        const std::size_t maxGhost = Parts >= 2 ? Parts - 2 : 0;
        for (std::size_t i = 0; i < targetParts.size() && i < maxGhost; ++i) {
            targetParts[i].ghost = true;
            out.push_back(targetParts[i]);
        }
        const auto station = StationPosition(bp);
        add(0xC4323, station.x, station.y, 0.f, 0.f, false); // HammerWallMarker (solid, activatable by player E + Builder NPCs)
        add(0xC2C1A, station.x - 120.f, station.y, 24.f, 0.f, false); // Material crate
        return out;
    }

    switch (bp) {
    case Blueprint::House:
    case Blueprint::Cottage:
    case Blueprint::GuestCottage:
    case Blueprint::Estate:
    case Blueprint::Mansion: {
        bool privateHome = bp != Blueprint::House;
        unsigned beds = privateHome ? 1 + GetBlueprint(bp).proposedGuestBeds : 2;
        int bays = int((beds + 1) / 2);
        for (int i = 0; i < bays; ++i) {
            float x = (i - (bays - 1) * 0.5f) * 740;
            const auto left = BedPosition(bp, static_cast<unsigned>(i * 2), beds);
            add(0xB11C0, x, left.y + 110);
            add(0x30091, left.x, left.y);
            if (unsigned(i * 2 + 1) < beds) {
                const auto right = BedPosition(bp, static_cast<unsigned>(i * 2 + 1), beds);
                add(0x30091, right.x, right.y);
            }
        }
        if (privateHome) add(0xF8478, 0, -320);
        add(stone ? 0x18195 : 0x2F590, 320, 180);
        break;
    }
    case Blueprint::Blacksmith:
        // Enterable open smithy: Bed + Chest inside shelter, Smelter & Anvil outside, upgraded stations per Tier 1..5
        add(0xB11C0,    0.f,  140.f);          // Open shelter roof/frame
        add(0x30091, -140.f,  120.f);          // Blacksmith bed inside shelter
        add(0xF8478,  180.f,  140.f);          // Smithy supply chest inside shelter
        add(0x9C6CE, -440.f, -220.f);          // Outside Smelter (Lv 1+)
        add(0x1A2AD,   80.f, -280.f);          // Outside Anvil (Lv 1+)
        add(0xC234D,  380.f, -220.f);          // Sales/work counter (Lv 1+)
        if (tier >= 2) {
            add(0xCAE0B,  360.f,  160.f);      // Blacksmith Forge (Lv 2+)
            add(0x6E9C2, -200.f, -380.f);      // Grindstone / Sharpening Wheel (Lv 2+)
        }
        if (tier >= 3) {
            add(0xD932F,  280.f, -420.f);      // Armor Workbench (Lv 3+)
            add(0x727A1, -440.f,  180.f);      // Tanning Rack (Lv 3+)
        }
        if (tier >= 4) {
            add(0x5F227, -260.f, -540.f);      // Front left brazier (Lv 4+)
            add(0x5F227,  260.f, -540.f);      // Front right brazier (Lv 4+)
        }
        if (tier >= 5) {
            add(0x1097E7, -520.f, -540.f);     // Grand left lamp post (Lv 5)
            add(0x1097E7,  520.f, -540.f);     // Grand right lamp post (Lv 5)
        }
        break;
    case Blueprint::Chapel: add(0x51925, 0, 100); add(0x100780, 0, -700); break;
    case Blueprint::Warehouse:
        add(0xB11C0); add(0xC2C1A, 0, -120, 24); add(0xC234D, 0, StationPosition(bp).y); break;
    case Blueprint::Field:
        for (int x = -1; x <= 1; ++x) for (int y = -2; y <= 2; ++y)
            if (withCrops) add(0x811, x * 260.f, y * 240.f);
        add(0x8A6, 0, 760);
        add(0xC234D, 0, StationPosition(bp).y);
        break;
    case Blueprint::CowPen:
        for (int i = -2; i <= 2; ++i) {
            add(0x8A6, i * 278.f, 696);
            for (float side : {-696.f, 696.f}) add(0x8A6, side, i * 278.f, 0, quarter);
        }
        add(0x8A6, -550, -696); add(0x8A6, 550, -696);
        add(0xC234D, 0, StationPosition(bp).y); break;
    case Blueprint::Dairy: add(0xB11C0); add(0xC234D, 0, -90); add(0x1010B3, 0, StationPosition(bp).y, 35); break;
    case Blueprint::Market: add(0x5B2E2); add(0xC234D, 0, StationPosition(bp).y); break;
    case Blueprint::Path: add(0x7BA2C, 0, 0, 2); break;
    case Blueprint::Fence:
        for (int i = -1; i <= 1; ++i) add(stone ? 0x6EAAB : 0x6EAAD, 0, i * 256.f);
        break;
    case Blueprint::Garden:
        add(0xBCF3C, -65, -30); add(0xBCF3D, 70, 40); add(0xB91F0, -30, 100); break;
    default: break;
    }
    return out;
}

namespace {
std::array<bool, MaxBuildings> ghostState{};

void structure(const Building& b, Structure& model, std::size_t slotIndex)
{
    const bool nowGhost = b.stage != Stage::Complete;
    if (ghostState[slotIndex] && !nowGhost) {
        // Clear ethereal ghost shader refs completely when construction finishes.
        for (auto& r : model.refs) removePart(r);
    }
    ghostState[slotIndex] = nowGhost;

    Transform t(b.placement);
    const auto specs = blueprintParts(b.placement, b.stage, b.harvestHour != 0, b.tier);
    unsigned n = 0;
    for (const auto& sp : specs) {
        if (n >= Parts) break;
        auto base = form<RE::TESBoundObject>(sp.base, sp.localFile ? File : "Skyrim.esm");
        place(model.refs[n++], base, t.point(sp.x, sp.y, sp.z), sp.yaw - t.angle, sp.ghost);
    }
    for (; n < Parts; ++n) removePart(model.refs[n]);
}

void spawn(Person& token, Id id, RE::TESNPC* base, RE::NiPoint3 pos, const std::string& name)
{
    if (!base || !id || token.ref || locked) return;
    auto cell = loadedCell(pos);
    if (!cell) return;
    auto ref = spawnInCell(base, cell, pos, 0);
    if (!ref) {
        REX::WARN("[world] event=actor_spawn_failed id={} base={:#x}", id, base->GetFormID());
        locked = true;
        return;
    }
    token = {id,ref->GetFormID()};
    if (auto actor = ref->As<RE::Actor>()) {
        actor->SetDisplayName(RE::BSFixedString(name.c_str()),true);
    }
    REX::INFO("[world] event=actor_spawned id={} form={:#x} base={:#x}", id, token.ref, base->GetFormID());
}

void retire(Person& token, bool cattle)
{
    if (!token.ref || locked) return;
    auto ref = owned(token.ref);
    if (!ref) return;
    auto actor = ref->As<RE::Actor>();
    const auto base = ref->GetBaseObject();
    bool matches = cattle && base && base == form<RE::TESNPC>(0x23A90, "Skyrim.esm");
    if (!cattle) {
        for (Form i = 0; i < 8; ++i) {
            if (base && base == form<RE::TESNPC>(0x850 + i)) matches = true;
        }
    }
    if (!actor || !matches || ref->GetWorldspace() != form<RE::TESWorldSpace>(0x800)) {
        REX::WARN("[world] event=retire_rejected id={} form={:#x}", token.id, token.ref);
        locked = true;
        return;
    }
    if (actor->IsInCombat() || actor->GetCurrentScene() || actor->GetOccupiedFurniture()) return;
    actor->Disable();
    actor->SetDelete(true);
    REX::INFO("[world] event=actor_retired id={} form={:#x} cattle={}", token.id, token.ref, cattle);
    token = {};
}
}

bool canEditSite(Id site)
{
    if (!safe() || !atVale()) return false;
    const auto model = std::ranges::find(save.visuals, site, &Structure::id);
    if (model == save.visuals.end()) return true;
    for (auto id : model->refs) {
        auto ref = owned(id);
        if (locked) return false;
        if (!ref || !ref->GetBaseObject() || !ref->GetBaseObject()->As<RE::TESObjectCONT>()) continue;
        const auto cell = ref->GetParentCell();
        if (!cell || !cell->IsAttached() || ref->GetInventoryCount() != 0) {
            REX::WARN("[world] event=edit_rejected reason=container_not_empty_or_unloaded site={} form={:#x}", site, id);
            notify("Empty the site's private chest first. Stay near the site.");
            return false;
        }
    }
    return true;
}

RE::TESObjectREFR* siteFixture(Id site, Form base, unsigned ordinal)
{
    const auto object = form<RE::TESBoundObject>(base, "Skyrim.esm");
    const auto model = std::ranges::find(save.visuals, site, &Structure::id);
    if (!object || !site || model == save.visuals.end()) return nullptr;
    for (auto id : model->refs) {
        auto ref = id ? RE::TESForm::LookupByID<Ref>(id) : nullptr;
        if (!ref || !ref->IsDynamicForm() || ref->IsMarkedForDeletion() ||
            ref->GetWorldspace() != form<RE::TESWorldSpace>(0x800) || ref->GetBaseObject() != object) continue;
        if (ordinal-- == 0) {
            auto cell = ref->GetParentCell();
            return cell && cell->IsAttached() && ref->Get3D() ? ref : nullptr;
        }
    }
    return nullptr;
}

bool moveDirect(TravelDirection direction)
{
    auto p = player();
    const auto vale = form<RE::TESWorldSpace>(0x800);
    const auto entry = form<Ref>(0x802);
    // Reuse the vanilla XMarkerHeading base the engine already resolved for the Vale entrance.
    const auto marker = entry ? entry->GetBaseObject() : nullptr;
    auto validReturn = [marker, vale](const Ref* ref) {
        return ref && marker && ref->IsDynamicForm() && !ref->IsMarkedForDeletion() &&
            !ref->IsDisabled() && ref->GetBaseObject() == marker &&
            ref->GetParentCell() && ref->GetWorldspace() != vale;
    };
    auto returnRef = initialized && !locked && save.returnMarker ? RE::TESForm::LookupByID<Ref>(save.returnMarker) : nullptr;
    const bool hasReturn = validReturn(returnRef);

    if (direction == TravelDirection::LeaveVale) {
        auto target = hasReturn ? returnRef : nullptr;
        if (!target) {
            // This vanilla reference lives in the persistent Tamriel cell.
            target = RE::TESForm::LookupByID<Ref>(0x13806); // RiverwoodStartMarker
            REX::INFO("[travel] event=return_fallback marker=RiverwoodStartMarker saved_ref={:#x}",
                save.returnMarker);
        }
        if (!p || !target || !target->GetParentCell() || target->IsMarkedForDeletion() || target->IsDisabled()) {
            REX::WARN("[travel] event=unavailable reason=return_destination_missing");
            notify("Village Factory could not resolve the return destination.");
            return false;
        }
        endLocalVisits();
        REX::INFO("[travel] event=departed direction=leave destination={:#x}", target->GetFormID());
        p->MoveTo(target);
        return true;
    }

    if (!p || !p->GetParentCell() || !entry || !vale || entry->GetWorldspace() != vale || entry->IsDeleted()) {
        REX::WARN("[travel] event=unavailable reason=vale_entry_missing");
        notify("Village Factory could not resolve the Vale entrance.");
        return false;
    }
    if (initialized && !locked) {
        auto atOrigin = [p, &validReturn](const Ref* ref) {
            return validReturn(ref) && ref->GetWorldspace() == p->GetWorldspace() &&
                ref->GetPosition().GetDistance(p->GetPosition()) <= 32.f;
        };
        if (hasReturn) {
            returnRef->MoveTo(p);
        }
        if (atOrigin(returnRef)) {
            save.returnMarker = returnRef->GetFormID();
        } else {
            const auto created = marker ? p->PlaceObjectAtMe(marker, true) : RE::NiPointer<Ref>{};
            save.returnMarker = atOrigin(created.get()) ? created->GetFormID() : 0;
        }
        if (save.returnMarker) {
            if (auto sentinel = form<RE::TESGlobal>(0x810)) sentinel->value = 1;
        } else {
            REX::WARN("[travel] event=return_marker_unavailable reason={} fallback=Riverwood",
                marker ? "capture_failed" : "marker_base_missing");
        }
    } else {
        REX::WARN("[travel] event=return_marker_unavailable reason=settlement_read_only fallback=Riverwood");
    }
    REX::INFO("[travel] event=departed direction=enter origin_cell={:#x} return_marker={:#x}",
        p->GetParentCell()->GetFormID(), save.returnMarker);
    p->MoveTo(entry);
    return true;
}

void syncWorld()
{
    if (!town.claimed || !atVale() || !safe() || drafting()) return;
    for (auto& resident : save.residents) {
        if (!resident.id || locked) continue;
        const auto worker = std::ranges::find(town.workers, resident.id, &Worker::id);
        if (worker == town.workers.end()) retire(resident, false);
        else if (worker->present) {
            const auto ref = owned(resident.ref);
            const auto actor = ref ? ref->As<RE::Actor>() : nullptr;
            if (actor && actor->IsDead()) {
                REX::WARN("[world] event=resident_died id={} form={:#x}", worker->id, resident.ref);
                const auto result = SetWorkerPresent(town, worker->id, false);
                if (!result) REX::WARN("[world] event=resident_lifecycle_error error={}", ErrorText(result.error));
            }
        }
    }
    for (size_t i=0;i<town.buildings.size();++i) {
        const auto& b = town.buildings[i];
        auto& model = save.visuals[i];
        if (model.id != b.id) {
            for (auto& r : model.refs) removePart(r);
            model.id = b.id;
        }
        for (size_t c = 0; c < b.cows.size(); ++c) {
            auto& token = save.herd[i*2+c];
            if (token.id && token.id != b.cows[c].id) retire(token, true);
        }
        if (!b.id || locked) continue;
        Transform t(b.placement);
        if (!loadedCell(t.center)) continue;
        structure(b, model, i);
        for (size_t c=0;c<b.cows.size();++c) {
            const auto& cow = b.cows[c];
            if (!cow.id) continue;
            spawn(save.herd[i*2+c],cow.id,form<RE::TESNPC>(0x23A90,"Skyrim.esm"),
                t.point(c?215.f:-215.f,0,12),"Dairy cow");
        }
    }
    for (const auto& worker : town.workers) {
        if (!worker.id || !worker.present) continue;
        auto candidate = GetCandidate(town,worker.candidate);
        auto home = std::ranges::find(town.buildings,worker.home,&Building::id);
        if (home == town.buildings.end()) continue;
        auto slot = std::ranges::find(save.residents,worker.id,&Person::id);
        if (slot!=save.residents.end()) continue;
        auto empty = std::ranges::find(save.residents,Id{},&Person::id);
        if (empty == save.residents.end()) continue;
        auto pos = Transform(home->placement).point(worker.bed ? 120.f : -120.f,-355,12);
        if (auto tile = SiteRoute(town.parcel, home->placement))
            if (auto marker = form<Ref>(RouteMarker(*tile))) {
                pos = marker->GetPosition();
                pos.x += worker.bed ? 90.f : -90.f;
            }
        spawn(*empty,worker.id,form<RE::TESNPC>(0x850+candidate.appearance%8),pos,candidate.name);
    }
}

namespace {
Form previewApplicant{};
}

Id constructionSiteForRef(Form refId)
{
    if (!refId) return 0;
    for (size_t i = 0; i < town.buildings.size(); ++i) {
        const auto& b = town.buildings[i];
        if (!b.id || b.stage == Stage::Complete) continue;
        const auto& model = save.visuals[i];
        if (model.id != b.id) continue;
        for (Form r : model.refs) {
            if (r == refId) return b.id;
        }
    }
    return 0;
}

void clearApplicantPreview()
{
    if (!previewApplicant) return;
    if (auto* ref = RE::TESForm::LookupByID<Ref>(previewApplicant)) {
        if (ref->IsDynamicForm() && !ref->IsMarkedForDeletion()) {
            ref->Disable();
            ref->SetDelete(true);
        }
    }
    REX::INFO("[recruit] event=applicant_preview_cleared ref={:#x}", previewApplicant);
    previewApplicant = 0;
}

void showApplicantPreview(const Candidate& candidate)
{
    clearApplicantPreview();
    auto* p = player();
    if (!p || !atVale() || locked) return;
    auto* cell = p->GetParentCell();
    auto* base = form<RE::TESNPC>(0x850 + candidate.appearance % 8);
    if (!cell || !cell->IsAttached() || !base) {
        REX::WARN("[recruit] event=applicant_preview_skipped reason=missing_cell_or_template appearance={}", candidate.appearance);
        return;
    }
    const float yaw = p->GetAngleZ();
    const RE::NiPoint3 pos{
        p->GetPositionX() + std::sin(yaw) * 150.f,
        p->GetPositionY() + std::cos(yaw) * 150.f,
        p->GetPositionZ()
    };
    const float facePlayer = yaw + std::numbers::pi_v<float>;
    auto ref = spawnInCell(base, cell, pos, facePlayer);
    if (!ref) {
        REX::WARN("[recruit] event=applicant_preview_failed name={}", candidate.name);
        return;
    }
    previewApplicant = ref->GetFormID();
    if (auto* actor = ref->As<RE::Actor>()) {
        actor->SetPosition(pos, true);
        actor->SetAngle({0.f, 0.f, facePlayer});
        actor->SetDisplayName(RE::BSFixedString(candidate.name.c_str()), true);
        if (auto* proc = actor->GetActorRuntimeData().currentProcess) {
            if (auto* topic = form<RE::TESTopic>(0x142B5, "Skyrim.esm")) {
                proc->QueueDialogue(p, 0, 0, topic);
            }
        }
    }
    REX::INFO("[recruit] event=applicant_preview_shown ref={:#x} name={} portrait={} specialty={}",
        previewApplicant, candidate.name, candidate.portraitLabel, Name(candidate.role));
}
}
