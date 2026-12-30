#include "Runtime.h"
#include <algorithm>
#include <format>
#include <ranges>

namespace vf {
namespace {
bool active{};
Id editingId{};
Placement draft{};
std::optional<Placement> previous;
Hour openedAt{};

void showDraft();

void commitDraft()
{
    const Id target = editingId;
    const Placement plan = draft;
    const Hour plannedAt = openedAt;
    stopDraft();

    if (!atVale() || !safe() || !town.claimed || now() != plannedAt) {
        REX::WARN("[planner] event=commit_rejected reason=context_changed id={}", target);
        notify("Planning context changed. Open a new draft.");
        return;
    }
    if (target && !canEditSite(target)) return;
    const auto result = target ? MoveBuilding(town, target, plan) : CommitPlacement(town, plan);
    REX::INFO("[planner] event=submit action={} id={} blueprint={} x={} y={} rotation={} material={}",
        target ? "move" : "build", target, GetBlueprint(plan.blueprint).name,
        plan.x, plan.y, plan.rotation, Name(plan.material));
    status(result, target ? "Site moved." : "Construction ordered.");
}

void choose(unsigned action)
{
    if (!active) return;
    if (action == 7) return commitDraft();
    if (action > 7) {
        stopDraft();
        return notify("Draft cancelled.");
    }
    if (action == 6 || (action == 5 && editingId)) {
        if (previous) std::swap(draft, *previous);
    } else {
        previous = draft;
        switch (action) {
        case 0:
            if (editingId) draft.x = std::clamp(draft.x + 5, 0, GridSize - 1);
            else draft.blueprint = Blueprint((unsigned(draft.blueprint) + 1) % unsigned(Blueprint::Count));
            break;
        case 1: draft.x = std::max(0, draft.x - 1); break;
        case 2: draft.x = std::min(GridSize - 1, draft.x + 1); break;
        case 3: draft.y = std::max(0, draft.y - 1); break;
        case 4: draft.y = std::min(GridSize - 1, draft.y + 1); break;
        case 5: draft.rotation = (draft.rotation + 90) % 360; break;
        }
    }
    showDraft();
}

void showDraft()
{
    if (!active) return;
    const auto& def = GetBlueprint(draft.blueprint);
    const auto quote = editingId ? PlacementQuote{QuoteMove(town, editingId, draft).error, {}, {}}
                                : QuotePlacement(town, draft);
    auto body = std::format("{} | {} | {} | ({},{}) {} deg\n{}\n{}",
        editingId ? std::format("MOVE #{}", editingId) : "PLAN SITE", def.name,
        Name(draft.material), draft.x, draft.y, draft.rotation,
        PreviewGrid(town, draft, editingId), quote ? "Ready" : ErrorText(quote.error));
    if (!editingId) body += std::format(" | Timber {} | Stone {}", quote.cost.timber, quote.cost.stone);
    std::vector<std::string> actions{"Type","West","East","South","North","Rotate","Options","Confirm","Cancel"};
    if (editingId) actions[0] = "East +5";
    prompt(std::move(body), std::move(actions), [](unsigned i) {
        if (!active) return;
        if (i != 6) return choose(i);
        prompt("Draft options", {editingId ? "Undo" : "Material", "Undo / redo", "Back", "Cancel draft"}, [](unsigned option) {
            if (!active) return;
            if (option == 0 && !editingId) {
                previous = draft;
                draft.material = draft.material == Material::Wood ? Material::Stone : Material::Wood;
            } else if (option <= 1 && previous) {
                std::swap(draft, *previous);
            }
            if (option == 3) return choose(8);
            showDraft();
        });
    });
}
} // namespace

bool drafting() { return active; }

void startDraft(Id existing)
{
    if (active || !atVale() || !safe() || !town.claimed) {
        REX::WARN("[planner] event=entry_rejected id={} active={}", existing, active);
        return notify("Planning unavailable here.");
    }
    if (existing && !canEditSite(existing)) return;
    editingId = existing;
    draft = {Blueprint::House, GridSize / 2, GridSize / 2 + 1, 0, Material::Wood};
    if (existing) {
        auto it = std::ranges::find(town.buildings, existing, &Building::id);
        if (it == town.buildings.end()) {
            editingId = 0;
            return notify("Site not found.");
        }
        draft = it->placement;
    }
    openedAt = now();
    previous.reset();
    active = true;
    REX::INFO("[planner] event=opened id={} hour={} x={} y={}", editingId, openedAt, draft.x, draft.y);
    showDraft();
}

void stopDraft()
{
    if (active) REX::INFO("[planner] event=closed id={}", editingId);
    active = false;
    editingId = 0;
    previous.reset();
}

void updatePlanner()
{
    if (!active) return;
    if (!atVale() || locked || now() != openedAt) {
        REX::WARN("[planner] event=aborted id={} reason=context_changed", editingId);
        afterClose = {};
        ++requestNo;
        stopDraft();
        return;
    }
    auto ui = RE::UI::GetSingleton();
    if (ui && !ui->GameIsPaused() && !dialog && afterClose) {
        auto action = std::exchange(afterClose, {});
        action();
    }
}
}
