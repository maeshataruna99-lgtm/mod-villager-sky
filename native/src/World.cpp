#include "Runtime.h"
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
        auto def = GetBlueprint(p.blueprint);
        int w = def.width, h = def.depth;
        if (p.rotation % 180) std::swap(w,h);
        center = {Origin+(p.x+w/2.f)*TileSize, Origin+(p.y+h/2.f)*TileSize, 256.f};
        angle = quarter * (p.rotation/90);
    }
    RE::NiPoint3 point(float x, float y, float z=0) const
    {
        return center+RE::NiPoint3{x*std::cos(angle)-y*std::sin(angle),
            x*std::sin(angle)+y*std::cos(angle),z};
    }
};

Ref* anchor(RE::NiPoint3 p)
{
    int x = int(std::floor(p.x/4096)), y = int(std::floor(p.y/4096));
    if (std::abs(x)>2 || std::abs(y)>2) return nullptr;
    auto r = form<Ref>(0x820+(y+2)*5+x+2);
    auto engine = RE::TES::GetSingleton();
    auto cell = r && engine ? engine->GetCell(p) : nullptr;
    return cell && cell->IsAttached() ? r : nullptr;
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

void place(Form& id, RE::TESBoundObject* base, RE::NiPoint3 point, float yaw)
{
    if (!base || locked) return;
    auto origin = anchor(point);
    if (!origin) return;
    if (auto ref = owned(id)) {
        if (ref->GetBaseObject() == base) {
            if (ref->GetPosition().GetDistance(point)>1.f || std::abs(ref->GetAngleZ()-yaw)>0.005f) {
                ref->SetPosition(point);
                ref->SetAngle({0,0,yaw});
            }
            return;
        }
        removePart(id);
    }
    if (locked) return;
    auto r = origin->PlaceObjectAtMe(base,true);
    if (!r) return;
    id = r->GetFormID();
    r->SetAngle({0,0,yaw});
    r->SetPosition(point);
}

void structure(const Building& b, Structure& model)
{
    Transform t(b.placement);
    const auto bp = b.placement.blueprint;
    const bool stone = b.placement.material == Material::Stone;
    unsigned n = 0;
    auto add = [&](Form obj,float x=0,float y=0,float z=0,float a=0) {
        if (n >= Parts) return;
        auto base = form<RE::TESBoundObject>(obj,obj==0x811 ? File : "Skyrim.esm");
        place(model.refs[n++],base,t.point(x,y,z),a-t.angle);
    };
    if (b.stage != Stage::Complete) {
        add(0xC2C1A,-80,0,24);
        if (b.stage>=Stage::Foundation) add(0x18195,80,0);
        if (b.stage>=Stage::Frame) add(0xF3E2F,0,80,48);
        if (b.stage>=Stage::Walls) add(0x8A6,0,140);
        if (b.stage>=Stage::Roof) add(0x627E1,0,0);
        if (b.stage>=Stage::Interior) add(0xC234D,0,-150);
    } else {
        switch (bp) {
        case Blueprint::House:
        case Blueprint::Cottage:
        case Blueprint::GuestCottage:
        case Blueprint::Estate:
        case Blueprint::Mansion: {
            bool privateHome = bp != Blueprint::House;
            unsigned beds = privateHome ? 1 + GetBlueprint(bp).proposedGuestBeds : 2;
            // Open-front shelter leaves a clear route to every bed.
            int bays = int((beds+1)/2);
            for (int i=0; i<bays; ++i) {
                float x = (i-(bays-1)*0.5f)*740;
                add(0xB11C0,x,60);
                add(0x30091,x-160,55);
                if (unsigned(i*2+1)<beds) add(0x30091,x+160,55);
            }
            if (privateHome) add(0xF8478,0,-320);
            add(stone ? 0x18195 : 0x2F590,320,-320);
            break;
        }
        case Blueprint::Chapel: add(0x51925,0,100); add(0x100780,0,-700); break;
        case Blueprint::Warehouse: add(0xB11C0); add(0xC2C1A,0,-120,24); add(0xC234D,0,-390); break;
        case Blueprint::Field:
            for (int x=-1;x<=1;++x) for(int y=-2;y<=2;++y)
                if (b.harvestHour) add(0x811,x*260.f,y*240.f);
            add(0x8A6,0,760);
            break;
        case Blueprint::CowPen:
            for(int i=-2;i<=2;++i) {
                add(0x8A6,i*278.f,696);
                for (float side : {-696.f,696.f}) add(0x8A6,side,i*278.f,0,quarter);
            }
            add(0x8A6,-550,-696); add(0x8A6,550,-696); break;
        case Blueprint::Dairy: add(0xB11C0); add(0xC234D,0,-90); add(0x1010B3,0,-365,35); break;
        case Blueprint::Market: add(0x5B2E2); add(0xC234D,0,-185); break;
        case Blueprint::Path: add(0x7BA2C,0,0,2); break;
        case Blueprint::Fence:
            for (int i=-1;i<=1;++i) add(stone?0x6EAAB:0x6EAAD,0,i*256.f);
            break;
        case Blueprint::Garden:
            add(0xBCF3C,-65,-30); add(0xBCF3D,70,40); add(0xB91F0,-30,100); break;
        default: break;
        }
    }
    for (;n<Parts;++n) removePart(model.refs[n]);
}

void spawn(Person& token, Id id, RE::TESNPC* base, RE::NiPoint3 pos, const std::string& name)
{
    if (!base || !id || token.ref || locked) return;
    auto origin = anchor(pos);
    if (!origin) return;
    auto ref = origin->PlaceObjectAtMe(base,true);
    if (!ref) return;
    token = {id,ref->GetFormID()};
    if (auto actor = ref->As<RE::Actor>()) {
        actor->SetPosition(pos,true);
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

void travel()
{
    if (!safe() || drafting()) return;
    if (atVale()) {
        auto target = owned(save.returnMarker);
        if (target && target->GetBaseObject() == form<RE::TESBoundObject>(0x34,"Skyrim.esm")) {
            REX::INFO("[world] returning player from Birchwater Vale to marker {:#x}", save.returnMarker);
            player()->MoveTo(target);
        } else {
            REX::WARN("[world] return marker {:#x} unavailable", save.returnMarker);
            notify("Return marker unavailable. Restore your last safe save.");
        }
        return;
    }
    auto entry = form<Ref>(0x802);
    auto marker = form<RE::TESBoundObject>(0x34,"Skyrim.esm");
    if (!entry || !marker || player()->GetWorldspace()!=form<RE::TESWorldSpace>(0x3C,"Skyrim.esm") ||
        !player()->GetParentCell()->IsExteriorCell()) {
        REX::WARN("[world] travel blocked: player not in Tamriel exterior or entry marker missing");
        return notify("Depart from an outdoor location in Skyrim.");
    }
    if (auto r = owned(save.returnMarker)) {
        if (r->GetBaseObject()!=marker) return;
        r->MoveTo(player());
    } else if (!locked) {
        auto r = player()->PlaceObjectAtMe(marker,true);
        if (!r) {
            REX::WARN("[world] failed to place return marker");
            return notify("Unable to anchor the return route.");
        }
        save.returnMarker = r->GetFormID();
    }
    if (!locked && save.returnMarker) {
        REX::INFO("[world] traveling to Birchwater Vale (entry 0x802, returnMarker={:#x})", save.returnMarker);
        player()->MoveTo(entry);
    }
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
        if (!anchor(t.center)) continue;
        structure(b,model);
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
        spawn(*empty,worker.id,form<RE::TESNPC>(0x850+candidate.appearance%8),
              Transform(home->placement).point(worker.bed ? 120.f : -120.f,-355,12),candidate.name);
    }
}
}
