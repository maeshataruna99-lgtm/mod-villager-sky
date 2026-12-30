#include "Simulation.h"

#include <algorithm>
#include <limits>
#include <sstream>
#include <utility>

namespace vf {
namespace {
constexpr Hour HoursPerDay = 24;
constexpr Hour HoursPerWeek = 7 * HoursPerDay;
constexpr Hour NoDay = std::numeric_limits<Hour>::max();
constexpr Hour LatestHour = NoDay - 2 * HoursPerWeek;
constexpr Quantity MaxQuantity = std::numeric_limits<Quantity>::max();
constexpr Quantity MilkPerCow = 3;
constexpr Quantity WheatPerPlanting = 2;
constexpr Quantity WheatPerHarvest = 8;
constexpr Quantity FeedPerCow = 2;
constexpr Quantity CarryLimit = 10;
constexpr Hour GrowthHours = 72;
constexpr Hour AgingHours = 24;
constexpr unsigned ShiftHours = 8;
constexpr unsigned MaximumPriority = 3;
constexpr unsigned DairyWorkHours = 2;
constexpr unsigned HealthyCow = 40;
constexpr unsigned MinimumNeeds = 25;

constexpr std::array catalog{
    BlueprintDef{"Villager house", 2, 2, 2, 0, 1, {12, 6}, {7, 14}},
    BlueprintDef{"Chapel", 4, 4, 0, 0, 1, {28, 24}, {17, 40}},
    BlueprintDef{"Mansion", 6, 6, 0, 8, 1, {64, 44}, {36, 80}},
    BlueprintDef{"Player cottage", 2, 2, 0, 0, 1, {12, 8}, {8, 15}},
    BlueprintDef{"Guest cottage", 3, 2, 0, 2, 1, {19, 11}, {12, 24}},
    BlueprintDef{"Estate", 4, 3, 0, 4, 1, {34, 21}, {20, 44}},
    BlueprintDef{"Warehouse", 3, 2, 0, 0, 1, {12, 6}, {6, 14}},
    BlueprintDef{"Wheat field", 2, 3, 0, 0, 1, {4, 0}, {2, 5}},
    BlueprintDef{"Cow pen", 3, 3, 0, 0, 1, {10, 3}, {6, 12}},
    BlueprintDef{"Dairy workshop", 3, 2, 0, 0, 1, {12, 8}, {7, 17}},
    BlueprintDef{"Market", 3, 2, 0, 0, 1, {8, 4}, {6, 10}},
    BlueprintDef{"Path", 1, 1, 0, 0, 0, {1, 0}, {0, 1}},
    BlueprintDef{"Fence", 1, 2, 0, 0, 0, {2, 0}, {0, 3}},
    BlueprintDef{"Garden", 1, 1, 0, 0, 0, {1, 0}, {0, 2}}
};
static_assert(catalog.size() == static_cast<std::size_t>(Blueprint::Count));
constexpr BlueprintDef unknownBlueprint{"Unknown blueprint"};
constexpr std::array stageShares{0U, 25U, 50U, 75U, 90U, 100U};
constexpr std::array stageHours{1U, 2U, 2U, 2U, 1U, 1U};

template <class Enum>
constexpr std::size_t Index(Enum value)
{
    return static_cast<std::size_t>(value);
}

bool CanAdd(Quantity first, Quantity second)
{
    return second <= MaxQuantity - first;
}

Quantity SaturatingSum(Quantity a, Quantity b)
{
    return CanAdd(a, b) ? a + b : MaxQuantity;
}

bool CanIssue(const State& state, unsigned count = 1)
{
    return count <= MaxQuantity - state.nextId;
}

Id Issue(State& state)
{
    return state.nextId++;
}

bool ValidItem(Item item)
{
    return item < Item::Count;
}

bool PhysicalItem(Item item)
{
    return item < Item::Milk;
}

bool ValidPolicy(const Policy& policy)
{
    return policy.autoWork <= 1 && policy.autoTrade <= 1 && policy.logistics <= 1;
}

bool ValidParcel(const Parcel& parcel)
{
    if (parcel.width == 0 || parcel.height == 0 || parcel.width > GridSize || parcel.height > GridSize) {
        return false;
    }
    bool foundBuildable = false;
    for (int y = 0; y < GridSize; ++y) {
        for (int x = 0; x < GridSize; ++x) {
            const Tile tile = parcel.tiles[static_cast<std::size_t>(y * GridSize + x)];
            if (tile >= Tile::Count) {
                return false;
            }
            if (x < parcel.width && y < parcel.height && tile == Tile::Buildable) {
                foundBuildable = true;
            }
        }
    }
    return foundBuildable;
}

bool MakeName(SettlementName& output, std::string_view name)
{
    if (name.empty()) {
        name = "Riverstead";
    }
    if (name.size() >= output.size() || name.find_first_not_of(' ') == std::string_view::npos) {
        return false;
    }
    for (const unsigned char character : name) {
        if (character < 32 || character == 127) {
            return false;
        }
    }
    output = {};
    std::copy(name.begin(), name.end(), output.begin());
    return true;
}

bool ValidStoredName(const SettlementName& name, bool required)
{
    const auto end = std::find(name.begin(), name.end(), '\0');
    if (end == name.end() || std::any_of(end, name.end(), [](char c) { return c != '\0'; })) {
        return false;
    }
    if (end == name.begin()) {
        return !required;
    }
    SettlementName checked{};
    return required && MakeName(checked, {name.data(), static_cast<std::size_t>(end - name.begin())});
}

Error Unlocked(const State& state, bool requireClaim = true)
{
    if (state.pending.id != 0) {
        return Error::PendingExchange;
    }
    if (requireClaim && state.claimed == 0) {
        return Error::NotClaimed;
    }
    return Error::None;
}

void AddReported(WeeklyReport& report, Quantity& total, Quantity amount)
{
    if (!CanAdd(total, amount)) {
        report.capped = 1;
    }
    total = SaturatingSum(total, amount);
}

void Record(State& state, Item item, Quantity amount, Reason reason, Id transaction = 0)
{
    if (amount == 0) {
        return;
    }
    if (transaction == 0) {
        transaction = Issue(state);
    }
    state.ledger[state.ledgerCursor] = {transaction, state.lastHour, amount, item, reason};
    state.ledgerCursor = static_cast<std::uint8_t>((state.ledgerCursor + 1U) % state.ledger.size());
    auto& report = state.currentWeek;
    switch (reason) {
    case Reason::Harvest:
    case Reason::Milk:
    case Reason::Aging:
    case Reason::Salvage:
        AddReported(report, report.produced[Index(item)], amount);
        break;
    case Reason::Construction:
    case Reason::CowPurchase:
    case Reason::Planting:
    case Reason::Feed:
    case Reason::DairyInput:
    case Reason::Food:
        AddReported(report, report.consumed[Index(item)], amount);
        break;
    case Reason::Deposit:
    case Reason::StarterGrant:
        AddReported(report, report.imported[Index(item)], amount);
        break;
    case Reason::Withdraw:
        AddReported(report, report.exported[Index(item)], amount);
        break;
    case Reason::Wage:
        AddReported(report, report.wagesGold, amount);
        break;
    case Reason::Sale:
        if (item == Item::Gold) {
            AddReported(report, report.salesGold, amount);
        } else {
            AddReported(report, report.cheeseSold, amount);
            AddReported(report, report.exported[Index(item)], amount);
        }
        break;
    case Reason::Deed:
        break;
    }
}

template <class Records>
auto Find(Records& records, Id id)
{
    return std::find_if(records.begin(), records.end(), [id](const auto& record) { return record.id == id; });
}

template <class Settlement>
auto BuildingById(Settlement& state, Id id)
{
    const auto found = Find(state.buildings, id);
    return id && found != state.buildings.end() ? &*found : nullptr;
}

Worker* WorkerById(State& state, Id id)
{
    const auto found = Find(state.workers, id);
    return id && found != state.workers.end() ? &*found : nullptr;
}

bool Completed(const Building& building, Blueprint blueprint)
{
    return building.id != 0 && building.stage == Stage::Complete && building.placement.blueprint == blueprint;
}

bool HasBuilding(const State& state, Blueprint blueprint)
{
    return std::any_of(state.buildings.begin(), state.buildings.end(), [blueprint](const Building& building) {
        return Completed(building, blueprint);
    });
}

bool UsesLogistics(const State& state)
{
    return state.policy.logistics != 0 && HasBuilding(state, Blueprint::Warehouse);
}

bool PrivateHome(Blueprint blueprint)
{
    return blueprint == Blueprint::Cottage || blueprint == Blueprint::GuestCottage ||
           blueprint == Blueprint::Estate || blueprint == Blueprint::Mansion;
}

bool CompatibleWorksite(const Building& building, Role role)
{
    switch (role) {
    case Role::Builder: return true;
    case Role::Farmer: return Completed(building, Blueprint::Field);
    case Role::Herder: return Completed(building, Blueprint::CowPen);
    case Role::DairyWorker: return Completed(building, Blueprint::Dairy);
    case Role::Hauler: return Completed(building, Blueprint::Warehouse) || Completed(building, Blueprint::Market);
    case Role::Merchant: return Completed(building, Blueprint::Market);
    case Role::Count: return false;
    }
    return false;
}

bool ValidPlacement(const Placement& placement)
{
    return placement.blueprint < Blueprint::Count && placement.material < Material::Count &&
           (placement.rotation == 0 || placement.rotation == 90 || placement.rotation == 180 || placement.rotation == 270);
}

struct Rectangle { int x{}, y{}, width{}, depth{}; };

Rectangle Footprint(const Placement& placement)
{
    const auto& def = catalog[Index(placement.blueprint)];
    const bool turned = placement.rotation == 90 || placement.rotation == 270;
    return {placement.x, placement.y, turned ? def.depth : def.width, turned ? def.width : def.depth};
}

Rectangle Access(const Placement& placement, const Rectangle& footprint)
{
    if (!catalog[Index(placement.blueprint)].access) {
        return {};
    }
    switch (placement.rotation) {
    case 0: return {footprint.x, footprint.y - 1, footprint.width, 1};
    case 90: return {footprint.x + footprint.width, footprint.y, 1, footprint.depth};
    case 180: return {footprint.x, footprint.y + footprint.depth, footprint.width, 1};
    case 270: return {footprint.x - 1, footprint.y, 1, footprint.depth};
    default: return {};
    }
}

bool Overlaps(const Rectangle& a, const Rectangle& b)
{
    return a.width && b.width && a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.depth && b.y < a.y + a.depth;
}

Error CheckRect(const Parcel& parcel, const Rectangle& rect, bool frontage)
{
    if (rect.x < 0 || rect.y < 0 || rect.x > parcel.width - rect.width || rect.y > parcel.height - rect.depth) {
        return Error::OutOfBounds;
    }
    for (int y = rect.y; y < rect.y + rect.depth; ++y) {
        for (int x = rect.x; x < rect.x + rect.width; ++x) {
            const Tile tile = parcel.tiles[static_cast<std::size_t>(y * GridSize + x)];
            if (tile != Tile::Buildable && (!frontage || tile != Tile::Route)) {
                return Error::ProtectedTile;
            }
        }
    }
    return Error::None;
}

Error CheckTerrain(const Parcel& parcel, const Placement& placement)
{
    if (!ValidPlacement(placement)) {
        return Error::InvalidArgument;
    }
    const auto footprint = Footprint(placement);
    if (const auto error = CheckRect(parcel, footprint, false); error != Error::None) {
        return error;
    }
    return CheckRect(parcel, Access(placement, footprint), true);
}

bool Conflicts(const Placement& placement, const Placement& other)
{
    const auto a = Footprint(placement);
    const auto b = Footprint(other);
    const bool otherPath = other.blueprint == Blueprint::Path;
    const bool thisPath = placement.blueprint == Blueprint::Path;
    return Overlaps(a, b) || (!otherPath && Overlaps(Access(placement, a), b)) ||
           (!thisPath && Overlaps(a, Access(other, b)));
}

Error CheckPlacement(const State& state, const Placement& placement, Id ignored = 0)
{
    if (const auto error = CheckTerrain(state.parcel, placement); error != Error::None) {
        return error;
    }
    for (const auto& building : state.buildings) {
        if (building.id && building.id != ignored && Conflicts(placement, building.placement)) {
            return Error::Occupied;
        }
    }
    return Error::None;
}

Cost TotalCost(const Placement& placement)
{
    const auto& def = catalog[Index(placement.blueprint)];
    return placement.material == Material::Wood ? def.wood : def.stone;
}

Cost SpentCost(const Placement& placement, Stage stage)
{
    const auto cost = TotalCost(placement);
    const auto share = stage == Stage::Survey ? 0U : stageShares[Index(stage) - 1];
    return {cost.timber * share / 100, cost.stone * share / 100};
}

Cost RemainingCost(const Building& building)
{
    const auto full = TotalCost(building.placement);
    const auto spent = SpentCost(building.placement, building.stage);
    return {full.timber - spent.timber, full.stone - spent.stone};
}

unsigned WorkHours(const Building& building)
{
    const auto& def = catalog[Index(building.placement.blueprint)];
    return stageHours[Index(building.stage)] + (static_cast<unsigned>(def.width) * def.depth) / 12;
}

Quantity& Available(State& state, Item item)
{
    return item == Item::Gold ? state.treasury : state.available[Index(item)];
}

Quantity Available(const State& state, Item item)
{
    return item == Item::Gold ? state.treasury : state.available[Index(item)];
}

bool CreditFits(const State& state, Item item, Quantity quantity)
{
    const auto balance = Stock(state, item);
    return CanAdd(SaturatingSum(SaturatingSum(balance.available, balance.reserved), balance.inTransit), quantity);
}

std::uint64_t Mix(std::uint64_t value)
{
    value = (value ^ (value >> 30U)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27U)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31U);
}

void FinishClaim(State& state, const SettlementName& name)
{
    state.name = name;
    state.claimed = 1;
}

template <class Records>
bool HasRecords(const Records& records)
{
    return std::any_of(records.begin(), records.end(), [](const auto& record) { return record.id != 0; });
}
} // namespace

State NewState(Hour hour, std::uint64_t seed)
{
    State state{};
    state.lastHour = hour;
    state.seed = seed;
    state.currentWeek.week = hour / HoursPerWeek;
    const auto previous = state.currentWeek.week;
    state.previousWeek.week = previous ? previous - 1 : 0;
    state.parcel.width = GridSize;
    state.parcel.height = GridSize;
    for (int y = 0; y < GridSize; ++y) {
        for (int x = 0; x < GridSize; ++x) {
            const bool boundary = x == 0 || y == 0 || x == GridSize - 1 || y == GridSize - 1;
            state.parcel.tiles[static_cast<std::size_t>(y * GridSize + x)] =
                boundary ? Tile::Protected : (y == GridSize / 2 ? Tile::Route : Tile::Buildable);
        }
    }
    return state;
}

const BlueprintDef& GetBlueprint(Blueprint blueprint)
{
    return blueprint < Blueprint::Count ? catalog[Index(blueprint)] : unknownBlueprint;
}

StockCount Stock(const State& state, Item item)
{
    if (!ValidItem(item)) {
        return {};
    }
    StockCount count{Available(state, item)};
    if (item == Item::Milk) {
        count.reserved = state.stagedMilk;
    } else if (item == Item::Cheese) {
        count.reserved = state.readyCheese;
    }
    if (item == Item::Timber || item == Item::Stone || item == Item::Milk || item == Item::Salt) {
        for (const auto& building : state.buildings) {
            if (!building.id) {
                continue;
            }
            if (item == Item::Timber || item == Item::Stone) {
                const auto remaining = RemainingCost(building);
                count.reserved = SaturatingSum(count.reserved, item == Item::Timber ? remaining.timber : remaining.stone);
            } else if (building.dairy.id) {
                count.reserved = SaturatingSum(count.reserved, item == Item::Milk ? MilkPerCow : 1);
            }
        }
    }
    for (const auto& shipment : state.shipments) {
        if (shipment.id && shipment.item == item) {
            count.inTransit = SaturatingSum(count.inTransit, shipment.amount);
        }
    }
    return count;
}

Result ConfigureParcel(State& state, const Parcel& parcel)
{
    if (const auto error = Unlocked(state, false); error != Error::None) {
        return {error};
    }
    if (state.claimed) {
        return {Error::AlreadyClaimed};
    }
    if (!ValidParcel(parcel)) {
        return {Error::InvalidArgument};
    }
    state.parcel = parcel;
    return {};
}

Result ClaimStarter(State& state, std::string_view name)
{
    if (const auto error = Unlocked(state, false); error != Error::None) {
        return {error};
    }
    if (state.claimed) {
        return {Error::AlreadyClaimed};
    }
    SettlementName checked{};
    if (!MakeName(checked, name)) {
        return {Error::InvalidArgument};
    }
    constexpr ItemCounts supplies{140, 32, 24, 18, 8, 0, 0};
    if (!CanIssue(state, 5)) {
        return {Error::NumericLimit};
    }
    FinishClaim(state, checked);
    for (std::size_t i = 0; i < supplies.size(); ++i) {
        const auto item = static_cast<Item>(i);
        Available(state, item) = supplies[i];
        Record(state, item, supplies[i], Reason::StarterGrant);
    }
    return {};
}

Result BeginPaidClaim(State& state, std::string_view name, Quantity observedGold)
{
    if (const auto error = Unlocked(state, false); error != Error::None) {
        return {error};
    }
    if (state.claimed) {
        return {Error::AlreadyClaimed};
    }
    SettlementName checked{};
    if (!MakeName(checked, name)) {
        return {Error::InvalidArgument};
    }
    if (observedGold < DeedPrice) {
        return {Error::InsufficientPlayerItems};
    }
    if (!CanIssue(state)) {
        return {Error::NumericLimit};
    }
    const auto id = Issue(state);
    state.pending = {id, Exchange::Claim, Item::Gold, DeedPrice, observedGold, checked};
    return {Error::None, id, DeedPrice};
}

Result BeginTransfer(State& state, Direction direction, Item item, Quantity amount, Quantity observedCount)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (!PhysicalItem(item) || amount == 0 || (direction != Direction::Deposit && direction != Direction::Withdraw)) {
        return {Error::InvalidArgument};
    }
    if (direction == Direction::Deposit) {
        if (observedCount < amount) {
            return {Error::InsufficientPlayerItems};
        }
        if (!CreditFits(state, item, amount)) {
            return {Error::NumericLimit};
        }
    } else {
        if (Available(state, item) < amount) {
            return {item == Item::Gold ? Error::InsufficientGold : Error::InsufficientStock};
        }
        if (!CanAdd(observedCount, amount)) {
            return {Error::NumericLimit};
        }
    }
    if (!CanIssue(state)) {
        return {Error::NumericLimit};
    }
    const auto id = Issue(state);
    const auto kind = direction == Direction::Deposit ? Exchange::Deposit : Exchange::Withdraw;
    state.pending = {id, kind, item, amount, observedCount, {}};
    return {Error::None, id, amount};
}

Result CancelExchange(State& state, Id transaction, Quantity observedCount)
{
    if (!transaction || transaction != state.pending.id) {
        return {Error::NotFound};
    }
    if (observedCount != state.pending.beforeCount) {
        return {Error::UnexpectedInventory, transaction};
    }
    state.pending = {};
    return {Error::None, transaction};
}

Result FinishExchange(State& state, Id transaction, Quantity observedCount)
{
    const auto pending = state.pending;
    if (!transaction || transaction != pending.id) {
        return {Error::NotFound};
    }
    const bool withdraw = pending.kind == Exchange::Withdraw;
    if (observedCount == pending.beforeCount) {
        return CancelExchange(state, transaction, observedCount);
    }
    if ((withdraw && observedCount < pending.beforeCount) || (!withdraw && observedCount > pending.beforeCount)) {
        return {Error::UnexpectedInventory, transaction};
    }
    const auto applied = withdraw ? observedCount - pending.beforeCount : pending.beforeCount - observedCount;
    if (applied > pending.amount || (pending.kind == Exchange::Claim && applied != pending.amount)) {
        return {Error::UnexpectedInventory, transaction};
    }
    if (pending.kind == Exchange::Claim) {
        FinishClaim(state, pending.claimName);
        Record(state, Item::Gold, applied, Reason::Deed, transaction);
    } else if (withdraw) {
        Available(state, pending.item) -= applied;
        Record(state, pending.item, applied, Reason::Withdraw, transaction);
    } else {
        Available(state, pending.item) += applied;
        Record(state, pending.item, applied, Reason::Deposit, transaction);
    }
    state.pending = {};
    return {applied == pending.amount ? Error::None : Error::PartialExchange, transaction, applied};
}

PlacementQuote QuotePlacement(const State& state, const Placement& placement)
{
    const auto unlocked = Unlocked(state);
    if (unlocked != Error::None) {
        return {unlocked};
    }
    if (!ValidPlacement(placement)) {
        return {Error::InvalidArgument};
    }
    const auto cost = TotalCost(placement);
    const auto timber = Available(state, Item::Timber);
    const auto stone = Available(state, Item::Stone);
    const Cost missing{cost.timber > timber ? cost.timber - timber : 0,
                       cost.stone > stone ? cost.stone - stone : 0};
    auto error = CheckPlacement(state, placement);
    if (error == Error::None && Find(state.buildings, 0) == state.buildings.end()) {
        error = Error::NoSlot;
    }
    if (error == Error::None && (missing.timber || missing.stone)) {
        error = Error::InsufficientStock;
    }
    return {error, cost, missing};
}

Result CommitPlacement(State& state, const Placement& placement)
{
    const auto quote = QuotePlacement(state, placement);
    if (!quote) {
        return {quote.error};
    }
    if (!CanIssue(state)) {
        return {Error::NumericLimit};
    }
    const auto building = Find(state.buildings, 0);
    const auto id = Issue(state);
    Available(state, Item::Timber) -= quote.cost.timber;
    Available(state, Item::Stone) -= quote.cost.stone;
    *building = {};
    building->id = id;
    building->placement = placement;
    building->priority = 1;
    return {Error::None, id};
}

namespace {
bool ActiveBuildingUse(const State& state, const Building& building)
{
    if (state.playerHome == building.id || state.manual.target == building.id || building.harvestHour ||
        building.dairy.id || HasRecords(building.aging) || HasRecords(building.cows)) {
        return true;
    }
    return std::any_of(state.workers.begin(), state.workers.end(), [&building](const Worker& worker) {
        return worker.id && (worker.home == building.id || worker.worksite == building.id);
    }) || std::any_of(state.shipments.begin(), state.shipments.end(), [&building](const Shipment& shipment) {
        return shipment.id && shipment.destination == building.id;
    });
}

void ReleaseLogistics(State& state)
{
    Available(state, Item::Milk) += state.stagedMilk;
    Available(state, Item::Cheese) += state.readyCheese;
    state.stagedMilk = 0;
    state.readyCheese = 0;
    for (auto& shipment : state.shipments) {
        if (shipment.id) {
            Available(state, shipment.item) += shipment.amount;
            shipment = {};
        }
    }
}

void ClearConstructionAssignments(State& state, Id building)
{
    if (state.manual.target == building) {
        state.manual = {};
    }
    for (auto& worker : state.workers) {
        if (worker.worksite == building) {
            worker.worksite = 0;
        }
    }
}

int FreeBed(const State& state, Id home, Id worker)
{
    const auto* building = BuildingById(state, home);
    if (!building || !Completed(*building, Blueprint::House)) {
        return -1;
    }
    if (worker) {
        const auto current = Find(state.workers, worker);
        if (current != state.workers.end() && current->home == home) {
            return current->bed;
        }
    }
    const auto count = GetBlueprint(building->placement.blueprint).beds;
    for (int bed = 0; bed < count; ++bed) {
        const bool occupied = std::any_of(state.workers.begin(), state.workers.end(), [=](const Worker& resident) {
            return resident.id && resident.id != worker && resident.home == home && resident.bed == bed;
        });
        if (!occupied) {
            return bed;
        }
    }
    return -1;
}
} // namespace

Result QuoteMove(const State& state, Id buildingId, const Placement& placement)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    const auto* building = BuildingById(state, buildingId);
    if (!building) {
        return {Error::NotFound};
    }
    if (building->placement.blueprint != placement.blueprint || building->placement.material != placement.material) {
        return {Error::InvalidArgument};
    }
    const bool untouched = building->stage == Stage::Survey && building->progress == 0;
    if ((building->stage != Stage::Complete && !untouched) || ActiveBuildingUse(state, *building)) {
        return {Error::Busy};
    }
    if (const auto error = CheckPlacement(state, placement, buildingId); error != Error::None) {
        return {error};
    }
    return {Error::None, buildingId};
}

std::string PreviewGrid(const State& state, const Placement& placement, Id moving)
{
    if (!ValidPlacement(placement) || !ValidParcel(state.parcel)) {
        return {};
    }
    const auto footprint = Footprint(placement);
    const auto frontage = Access(placement, footprint);
    const auto width = std::min<int>(state.parcel.width, 11);
    const auto height = std::min<int>(state.parcel.height, 9);
    const auto x0 = std::clamp(placement.x + footprint.width / 2 - width / 2, 0, state.parcel.width - width);
    const auto y0 = std::clamp(placement.y + footprint.depth / 2 - height / 2, 0, state.parcel.height - height);
    std::string map;
    for (int y = y0 + height - 1; y >= y0; --y) {
        for (int x = x0; x < x0 + width; ++x) {
            const Rectangle tile{x, y, 1, 1};
            const auto terrain = state.parcel.tiles[static_cast<size_t>(y * GridSize + x)];
            char symbol = terrain == Tile::Protected ? '#' : terrain == Tile::Route ? '=' : '.';
            for (const auto& site : state.buildings) {
                if (!site.id || site.id == moving) continue;
                const auto built = Footprint(site.placement);
                if (Overlaps(tile, built)) {
                    symbol = 'O';
                    break;
                }
                if (Overlaps(tile, Access(site.placement, built))) symbol = '+';
            }
            if (Overlaps(tile, footprint)) {
                symbol = symbol == '.' || (symbol == '+' && placement.blueprint == Blueprint::Path) ? 'X' : '!';
            } else if (Overlaps(tile, frontage)) {
                symbol = symbol == '#' || symbol == 'O' ? '!' : '+';
            }
            map += symbol;
            map += ' ';
        }
        map += '\n';
    }
    return map;
}

Result MoveBuilding(State& state, Id buildingId, const Placement& placement)
{
    const auto quote = QuoteMove(state, buildingId, placement);
    if (quote) {
        BuildingById(state, buildingId)->placement = placement;
    }
    return quote;
}

Result CancelConstruction(State& state, Id buildingId)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* building = BuildingById(state, buildingId);
    if (!building) {
        return {Error::NotFound};
    }
    if (building->stage == Stage::Complete) {
        return {Error::WrongBuilding};
    }
    const auto cost = RemainingCost(*building);
    Available(state, Item::Timber) += cost.timber;
    Available(state, Item::Stone) += cost.stone;
    ClearConstructionAssignments(state, buildingId);
    *building = {};
    return {Error::None, buildingId};
}

Result DemolishBuilding(State& state, Id buildingId)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* building = BuildingById(state, buildingId);
    if (!building) {
        return {Error::NotFound};
    }
    if (building->stage != Stage::Complete) {
        return {Error::WrongBuilding};
    }
    if (ActiveBuildingUse(state, *building)) {
        return {Error::Busy};
    }
    const auto cost = TotalCost(building->placement);
    const Cost salvage{cost.timber / 4, cost.stone / 4};
    if (!CanIssue(state, static_cast<unsigned>(salvage.timber > 0) + static_cast<unsigned>(salvage.stone > 0)) ||
        !CreditFits(state, Item::Timber, salvage.timber) || !CreditFits(state, Item::Stone, salvage.stone)) {
        return {Error::NumericLimit};
    }
    *building = {};
    Available(state, Item::Timber) += salvage.timber;
    Available(state, Item::Stone) += salvage.stone;
    Record(state, Item::Timber, salvage.timber, Reason::Salvage);
    Record(state, Item::Stone, salvage.stone, Reason::Salvage);
    if (!UsesLogistics(state)) {
        ReleaseLogistics(state);
    } else if (!HasBuilding(state, Blueprint::Market)) {
        Available(state, Item::Cheese) += state.readyCheese;
        state.readyCheese = 0;
    }
    return {Error::None, buildingId};
}

Result SetPriority(State& state, Id buildingId, unsigned priority)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* building = BuildingById(state, buildingId);
    if (!building) {
        return {Error::NotFound};
    }
    if (priority > MaximumPriority) {
        return {Error::InvalidArgument};
    }
    building->priority = static_cast<std::uint8_t>(priority);
    return {Error::None, buildingId};
}

Result SetPlayerHome(State& state, Id buildingId)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (buildingId) {
        const auto* building = BuildingById(state, buildingId);
        if (!building) {
            return {Error::NotFound};
        }
        if (building->stage != Stage::Complete || !PrivateHome(building->placement.blueprint)) {
            return {Error::WrongBuilding};
        }
    }
    state.playerHome = buildingId;
    return {Error::None, buildingId};
}

Candidate GetCandidate(const State& state, unsigned candidateIndex)
{
    constexpr std::array<std::string_view, CandidateCount> given{
        "Alva", "Bered", "Elna", "Falki", "Gesta", "Hadrek", "Inga", "Jorlen",
        "Kelda", "Lodren", "Maera", "Nedrik", "Orla", "Ragna", "Svaldi", "Torvi"
    };
    constexpr std::array<std::string_view, CandidateCount> family{
        "Ashford", "Birchvale", "Coldstream", "Dawnbrook", "Eastmere", "Foxglade", "Grayford", "Hillgrove",
        "Ironbeck", "Juniper", "Keenbrook", "Longbarrow", "Mossfield", "Northfen", "Oakrest", "Pineward"
    };
    if (candidateIndex >= CandidateCount) {
        return {};
    }
    const auto seed = Mix(state.seed + 0x9E3779B97F4A7C15ULL);
    const auto key = Mix(seed + candidateIndex);
    std::string name(given[(seed + candidateIndex) % given.size()]);
    name += ' ';
    name += family[key % family.size()];
    return {std::move(name), static_cast<unsigned>((key >> 16U) % 4), 1U + static_cast<unsigned>((key >> 24U) % 3),
            static_cast<Role>((key >> 32U) % Index(Role::Count))};
}

Result Recruit(State& state, unsigned candidateIndex, Id home, Role role)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (candidateIndex >= CandidateCount || role >= Role::Count) {
        return {Error::InvalidArgument};
    }
    if (std::any_of(state.workers.begin(), state.workers.end(), [candidateIndex](const Worker& worker) {
            return worker.id && worker.candidate == candidateIndex;
        })) {
        return {Error::AlreadyRecruited};
    }
    const auto bed = FreeBed(state, home, 0);
    if (bed < 0) {
        return {Error::NoBed};
    }
    const auto worker = Find(state.workers, 0);
    if (worker == state.workers.end()) {
        return {Error::NoSlot};
    }
    if (state.treasury < DailyWage) {
        return {Error::InsufficientGold};
    }
    if (!CanIssue(state)) {
        return {Error::NumericLimit};
    }
    const auto id = Issue(state);
    *worker = {id, home, 0, 0, static_cast<std::uint8_t>(candidateIndex), static_cast<std::uint8_t>(bed), role, 8, 100, 1};
    return {Error::None, id};
}

Result AssignWorker(State& state, Id workerId, Id home, Role role, Id worksite, unsigned shiftStart)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* worker = WorkerById(state, workerId);
    if (!worker) {
        return {Error::NotFound};
    }
    if (role >= Role::Count || shiftStart >= HoursPerDay) {
        return {Error::InvalidArgument};
    }
    if (!home) {
        home = worker->home;
    }
    const auto bed = FreeBed(state, home, workerId);
    if (bed < 0) {
        return {Error::NoBed};
    }
    if (worksite) {
        const auto* building = BuildingById(state, worksite);
        if (!building || !CompatibleWorksite(*building, role)) {
            return {Error::WrongBuilding};
        }
    }
    worker->home = home;
    worker->bed = static_cast<std::uint8_t>(bed);
    worker->role = role;
    worker->worksite = worksite;
    worker->shiftStart = static_cast<std::uint8_t>(shiftStart);
    return {Error::None, workerId};
}

Result DismissWorker(State& state, Id workerId)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* worker = WorkerById(state, workerId);
    if (!worker) {
        return {Error::NotFound};
    }
    if (!CanAdd(state.formerWorkerArrears, worker->arrears)) {
        return {Error::NumericLimit};
    }
    state.formerWorkerArrears += worker->arrears;
    *worker = {};
    return {Error::None, workerId};
}

Result SetWorkerPresent(State& state, Id workerId, bool present)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* worker = WorkerById(state, workerId);
    if (!worker) {
        return {Error::NotFound};
    }
    worker->present = static_cast<std::uint8_t>(present);
    return {Error::None, workerId};
}

Result AcquireCow(State& state, Id pen)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* building = BuildingById(state, pen);
    if (!building || !Completed(*building, Blueprint::CowPen)) {
        return {Error::WrongBuilding};
    }
    const auto available = Find(building->cows, 0);
    if (available == building->cows.end()) {
        return {Error::NoSlot};
    }
    if (state.treasury < CowPrice) {
        return {Error::InsufficientGold};
    }
    if (!CanIssue(state, 2)) {
        return {Error::NumericLimit};
    }
    const auto id = Issue(state);
    *available = {id, NoDay, NoDay, 80};
    state.treasury -= CowPrice;
    Record(state, Item::Gold, CowPrice, Reason::CowPurchase);
    return {Error::None, id};
}

Result RetireCow(State& state, Id pen)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* building = BuildingById(state, pen);
    if (!building || !Completed(*building, Blueprint::CowPen)) {
        return {Error::WrongBuilding};
    }
    if (state.manual.target == pen) {
        return {Error::Busy};
    }
    const auto cow = std::find_if(building->cows.rbegin(), building->cows.rend(), [](const Cow& entry) { return entry.id != 0; });
    if (cow == building->cows.rend()) {
        return {Error::NotFound};
    }
    const auto id = cow->id;
    *cow = {};
    return {Error::None, id};
}

namespace {
template <class Pen>
auto EligibleCow(Pen& pen, Task task, Hour day)
{
    using CowPointer = decltype(&pen.cows[0]);
    CowPointer selected = nullptr;
    for (auto& cow : pen.cows) {
        if (!cow.id) {
            continue;
        }
        const bool eligible = task == Task::Care ? cow.fedDay != day :
                              cow.fedDay == day && cow.milkedDay != day && cow.health >= HealthyCow;
        if (eligible && (!selected || cow.id < selected->id)) {
            selected = &cow;
        }
    }
    return selected;
}

bool HasUnreservedWheat(const State& state, Quantity amount, bool automatic)
{
    const auto wheat = Available(state, Item::Wheat);
    return wheat >= amount && (!automatic || wheat - amount >= state.policy.wheatReserve);
}

std::size_t ShippingIndex(Task task)
{
    return task == Task::HaulMilk ? 0U : 1U;
}

Quantity Cargo(const State& state, Task task, bool automatic)
{
    if (task == Task::HaulMilk) {
        return std::min(CarryLimit, state.stagedMilk);
    }
    const auto cheese = Available(state, Item::Cheese);
    if (automatic) {
        const auto total = cheese + state.readyCheese;
        const auto surplus = total > state.policy.cheeseReserve ? total - state.policy.cheeseReserve : 0;
        return std::min({CarryLimit, cheese, surplus});
    }
    return std::min(CarryLimit, cheese);
}

Error CheckTask(const State& state, Task task, const Building& building, bool automatic)
{
    if (task == Task::Construct) {
        return building.stage == Stage::Complete ? Error::NotReady : Error::None;
    }
    if (building.stage != Stage::Complete) {
        return Error::WrongBuilding;
    }
    const auto blueprint = building.placement.blueprint;
    const auto day = state.lastHour / HoursPerDay;
    switch (task) {
    case Task::Plant:
        if (blueprint != Blueprint::Field) return Error::WrongBuilding;
        if (building.harvestHour) return Error::NotReady;
        return HasUnreservedWheat(state, WheatPerPlanting, automatic) ? Error::None : Error::InsufficientStock;
    case Task::Harvest:
        if (blueprint != Blueprint::Field) return Error::WrongBuilding;
        if (!building.harvestHour || state.lastHour < building.harvestHour) return Error::NotReady;
        return CreditFits(state, Item::Wheat, WheatPerHarvest) ? Error::None : Error::NumericLimit;
    case Task::Care:
        if (blueprint != Blueprint::CowPen) return Error::WrongBuilding;
        if (!EligibleCow(building, task, day)) return Error::NotReady;
        return HasUnreservedWheat(state, FeedPerCow, automatic) ? Error::None : Error::InsufficientStock;
    case Task::Milk:
        if (blueprint != Blueprint::CowPen) return Error::WrongBuilding;
        if (!EligibleCow(building, task, day)) return Error::NotReady;
        return CreditFits(state, Item::Milk, MilkPerCow) ? Error::None : Error::NumericLimit;
    case Task::ProcessDairy:
        if (blueprint != Blueprint::Dairy) return Error::WrongBuilding;
        if (Find(building.aging, 0) == building.aging.end()) return Error::Busy;
        return building.dairy.id || (Available(state, Item::Milk) >= MilkPerCow && Available(state, Item::Salt)) ?
               Error::None : Error::InsufficientStock;
    case Task::HaulMilk:
    case Task::HaulCheese: {
        const auto destination = task == Task::HaulMilk ? Blueprint::Warehouse : Blueprint::Market;
        if (blueprint != destination) return Error::WrongBuilding;
        if (!UsesLogistics(state)) return Error::NotReady;
        if (state.shipments[ShippingIndex(task)].id) return Error::Busy;
        return Cargo(state, task, automatic) ? Error::None : Error::InsufficientStock;
    }
    case Task::Construct:
    case Task::Count:
        return Error::InvalidArgument;
    }
    return Error::InvalidArgument;
}

Error Work(State& state, Task task, Building& building, bool automatic)
{
    if (const auto error = CheckTask(state, task, building, automatic); error != Error::None) {
        return error;
    }
    if (!CanIssue(state, 2)) {
        return Error::NumericLimit;
    }
    const auto day = state.lastHour / HoursPerDay;
    switch (task) {
    case Task::Construct:
        ++building.progress;
        if (building.progress == WorkHours(building)) {
            const auto prior = SpentCost(building.placement, building.stage);
            building.stage = static_cast<Stage>(Index(building.stage) + 1U);
            building.progress = 0;
            const auto spent = SpentCost(building.placement, building.stage);
            Record(state, Item::Timber, spent.timber - prior.timber, Reason::Construction);
            Record(state, Item::Stone, spent.stone - prior.stone, Reason::Construction);
            if (building.stage == Stage::Complete) {
                for (auto& worker : state.workers) {
                    if (worker.role == Role::Builder && worker.worksite == building.id) {
                        worker.worksite = 0;
                    }
                }
            }
        }
        return Error::None;
    case Task::Plant:
        Available(state, Item::Wheat) -= WheatPerPlanting;
        building.harvestHour = state.lastHour + GrowthHours;
        Record(state, Item::Wheat, WheatPerPlanting, Reason::Planting);
        return Error::None;
    case Task::Harvest:
        Available(state, Item::Wheat) += WheatPerHarvest;
        building.harvestHour = 0;
        Record(state, Item::Wheat, WheatPerHarvest, Reason::Harvest);
        return Error::None;
    case Task::Care: {
        auto* cow = EligibleCow(building, task, day);
        cow->fedDay = day;
        cow->health = static_cast<std::uint8_t>(std::min(100U, cow->health + 12U));
        Available(state, Item::Wheat) -= FeedPerCow;
        Record(state, Item::Wheat, FeedPerCow, Reason::Feed);
        return Error::None;
    }
    case Task::Milk:
        EligibleCow(building, task, day)->milkedDay = day;
        if (UsesLogistics(state)) {
            state.stagedMilk += MilkPerCow;
        } else {
            Available(state, Item::Milk) += MilkPerCow;
        }
        Record(state, Item::Milk, MilkPerCow, Reason::Milk);
        return Error::None;
    case Task::ProcessDairy:
        if (!building.dairy.id) {
            Available(state, Item::Milk) -= MilkPerCow;
            --Available(state, Item::Salt);
            building.dairy = {Issue(state), DairyWorkHours};
        }
        if (--building.dairy.remaining == 0) {
            *Find(building.aging, 0) = {building.dairy.id, state.lastHour + AgingHours};
            building.dairy = {};
            Record(state, Item::Milk, MilkPerCow, Reason::DairyInput);
            Record(state, Item::Salt, 1, Reason::DairyInput);
        }
        return Error::None;
    case Task::HaulMilk:
    case Task::HaulCheese: {
        const bool milk = task == Task::HaulMilk;
        const auto amount = Cargo(state, task, automatic);
        const auto item = milk ? Item::Milk : Item::Cheese;
        auto& source = milk ? state.stagedMilk : Available(state, item);
        source -= amount;
        state.shipments[ShippingIndex(task)] = {Issue(state), building.id, state.lastHour + (milk ? 1 : 2), amount, item};
        return Error::None;
    }
    case Task::Count:
        return Error::InvalidArgument;
    }
    return Error::InvalidArgument;
}

bool BuyerActive(const State& state)
{
    const auto& buyer = state.visitor;
    return buyer.id && !buyer.declined && state.lastHour >= buyer.openHour && state.lastHour < buyer.closeHour &&
           HasBuilding(state, Blueprint::Market);
}

Quantity Sellable(const State& state)
{
    return UsesLogistics(state) ? state.readyCheese : Available(state, Item::Cheese);
}

void UpdateBuyer(State& state)
{
    const auto week = state.currentWeek.week;
    if (state.visitor.id && state.visitor.week == week) {
        return;
    }
    const auto roll = Mix(state.seed ^ Mix(week + 0x9E3779B97F4A7C15ULL));
    const Hour open = week * HoursPerWeek + 5 * HoursPerDay + roll % 18;
    const Quantity price = 30 + ((roll >> 8U) % 20);
    const Quantity demand = 6 + ((roll >> 16U) % 7);
    const Quantity budget = price * (demand - ((roll >> 24U) % 3));
    state.visitor = {Issue(state), Issue(state), week, open, open + 24, demand, budget, price, 0, 0};
}

void CompleteTimedWork(State& state)
{
    for (auto& shipment : state.shipments) {
        if (shipment.id && shipment.dueHour <= state.lastHour) {
            auto& destination = shipment.item == Item::Milk ? Available(state, Item::Milk) : state.readyCheese;
            destination += shipment.amount;
            shipment = {};
        }
    }
    for (auto& building : state.buildings) {
        if (!Completed(building, Blueprint::Dairy)) {
            continue;
        }
        for (auto& batch : building.aging) {
            if (batch.id && batch.dueHour <= state.lastHour && CreditFits(state, Item::Cheese, 1)) {
                ++Available(state, Item::Cheese);
                Record(state, Item::Cheese, 1, Reason::Aging, batch.id);
                batch = {};
            }
        }
    }
}

void DailyWork(State& state)
{
    const auto day = state.lastHour / HoursPerDay;
    for (auto& building : state.buildings) {
        if (!Completed(building, Blueprint::CowPen)) {
            continue;
        }
        for (auto& cow : building.cows) {
            if (cow.id && cow.fedDay != day - 1) {
                cow.health = static_cast<std::uint8_t>(cow.health > 18 ? cow.health - 18 : 0);
            }
        }
    }
    const auto formerPay = std::min(state.formerWorkerArrears, state.treasury);
    state.formerWorkerArrears -= formerPay;
    state.treasury -= formerPay;
    Record(state, Item::Gold, formerPay, Reason::Wage);
    for (auto& worker : state.workers) {
        if (!worker.id) {
            continue;
        }
        const auto pay = std::min(state.treasury, SaturatingSum(worker.arrears, DailyWage));
        worker.arrears = SaturatingSum(worker.arrears, DailyWage) - pay;
        state.treasury -= pay;
        Record(state, Item::Gold, pay, Reason::Wage);
        AddReported(state.currentWeek, state.currentWeek.wagesMissed, std::min(worker.arrears, DailyWage));
        if (worker.present) {
            const bool fed = Available(state, Item::Wheat) != 0;
            if (fed) {
                --Available(state, Item::Wheat);
                Record(state, Item::Wheat, 1, Reason::Food);
            }
            const int change = (fed ? 25 : -20) - (worker.arrears ? 10 : 0);
            worker.needs = static_cast<std::uint8_t>(std::clamp(static_cast<int>(worker.needs) + change, 0, 100));
        }
    }
}

bool WorkingShift(const Worker& worker, Hour hour)
{
    const auto start = worker.shiftStart;
    const Hour hourInShift = (hour % HoursPerDay + HoursPerDay - start) % HoursPerDay;
    return worker.id && worker.present && worker.needs >= MinimumNeeds && hourInShift < ShiftHours;
}

std::array<Task, 2> TasksFor(Role role)
{
    switch (role) {
    case Role::Builder: return {Task::Construct, Task::Count};
    case Role::Farmer: return {Task::Harvest, Task::Plant};
    case Role::Herder: return {Task::Care, Task::Milk};
    case Role::DairyWorker: return {Task::ProcessDairy, Task::Count};
    case Role::Hauler: return {Task::HaulMilk, Task::HaulCheese};
    case Role::Merchant:
    case Role::Count: return {Task::Count, Task::Count};
    }
    return {Task::Count, Task::Count};
}

void WorkHour(State& state)
{
    std::array<bool, MaxBuildings> used{};
    if (state.manual.target) {
        auto* building = BuildingById(state, state.manual.target);
        auto error = Error::NotFound;
        if (building) {
            error = Work(state, state.manual.task, *building, false);
            if (error == Error::None) {
                used[static_cast<std::size_t>(building - state.buildings.data())] = true;
            }
        }
        const auto task = state.manual.task;
        const bool continuing = error == Error::None &&
            ((task == Task::Construct && building->stage != Stage::Complete) ||
             (task == Task::ProcessDairy && building->dairy.id));
        if (!continuing) {
            state.manual = {};
            state.manual.lastError = error;
        }
    }
    if (!state.policy.autoWork) {
        return;
    }
    std::array<const Worker*, MaxWorkers> ready{};
    std::size_t count = 0;
    for (const auto& worker : state.workers) {
        if (WorkingShift(worker, state.lastHour)) {
            ready[count++] = &worker;
        }
    }
    std::sort(ready.begin(), ready.begin() + static_cast<std::ptrdiff_t>(count), [](const Worker* a, const Worker* b) {
        return a->id < b->id;
    });
    for (std::size_t i = 0; i < count; ++i) {
        const auto& worker = *ready[i];
        for (const auto task : TasksFor(worker.role)) {
            if (task == Task::Count) {
                continue;
            }
            std::size_t selected = state.buildings.size();
            for (std::size_t j = 0; j < state.buildings.size(); ++j) {
                const auto& candidate = state.buildings[j];
                if (used[j] || !candidate.id || !candidate.priority || (worker.worksite && worker.worksite != candidate.id)) {
                    continue;
                }
                if (selected != state.buildings.size()) {
                    const auto& best = state.buildings[selected];
                    if (candidate.priority < best.priority || (candidate.priority == best.priority && candidate.id > best.id)) {
                        continue;
                    }
                }
                if (CheckTask(state, task, candidate, true) == Error::None) {
                    selected = j;
                }
            }
            if (selected != state.buildings.size() && Work(state, task, state.buildings[selected], true) == Error::None) {
                used[selected] = true;
                break;
            }
        }
    }
}

void AutomaticTrade(State& state)
{
    const auto& buyer = state.visitor;
    if (!state.policy.autoTrade || buyer.price < state.policy.minimumPrice || buyer.sold >= state.policy.weeklySaleLimit ||
        !BuyerActive(state)) {
        return;
    }
    const bool staffed = std::any_of(state.workers.begin(), state.workers.end(), [&state](const Worker& worker) {
        return worker.role == Role::Merchant && WorkingShift(worker, state.lastHour);
    });
    const auto total = Available(state, Item::Cheese) + state.readyCheese;
    if (!staffed || total <= state.policy.cheeseReserve) {
        return;
    }
    const auto wanted = std::min(state.policy.weeklySaleLimit - buyer.sold, total - state.policy.cheeseReserve);
    const auto sale = QuoteSale(state, wanted);
    if (sale.error == Error::None) {
        (void)SellCheese(state, sale.offer, sale.quantity);
    }
}

void Tick(State& state)
{
    ++state.lastHour;
    const auto week = state.lastHour / HoursPerWeek;
    if (week != state.currentWeek.week) {
        state.previousWeek = state.currentWeek;
        state.currentWeek = {};
        state.currentWeek.week = week;
    }
    if (!state.claimed) {
        return;
    }
    CompleteTimedWork(state);
    if (state.lastHour % HoursPerDay == 0) {
        DailyWork(state);
    }
    UpdateBuyer(state);
    WorkHour(state);
    AutomaticTrade(state);
}
} // namespace

Result StartManualWork(State& state, Task task, Id target)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (task >= Task::Count) {
        return {Error::InvalidArgument};
    }
    if (state.manual.target) {
        return {Error::Busy};
    }
    const auto* building = BuildingById(state, target);
    if (!building) {
        return {Error::NotFound};
    }
    if (const auto error = CheckTask(state, task, *building, false); error != Error::None) {
        return {error};
    }
    state.manual = {task, target, Error::None};
    return {Error::None, target};
}

Result CancelManualWork(State& state)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (!state.manual.target) {
        return {Error::NotFound};
    }
    const auto target = state.manual.target;
    state.manual = {};
    return {Error::None, target};
}

Result StartHauling(State& state, Task task)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (task != Task::HaulMilk && task != Task::HaulCheese) {
        return {Error::InvalidArgument};
    }
    const auto destination = task == Task::HaulMilk ? Blueprint::Warehouse : Blueprint::Market;
    const Building* selected = nullptr;
    for (const auto& site : state.buildings) {
        if (Completed(site, destination) && (!selected || site.id < selected->id)) {
            selected = &site;
        }
    }
    return selected ? StartManualWork(state, task, selected->id) : Result{Error::NotFound};
}

Result CancelDairyBatch(State& state, Id dairy)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    auto* building = BuildingById(state, dairy);
    if (!building || !Completed(*building, Blueprint::Dairy)) {
        return {Error::WrongBuilding};
    }
    if (state.manual.target == dairy) {
        return {Error::Busy};
    }
    if (!building->dairy.id) {
        return {Error::NotFound};
    }
    const auto id = building->dairy.id;
    Available(state, Item::Milk) += MilkPerCow;
    ++Available(state, Item::Salt);
    building->dairy = {};
    return {Error::None, id};
}

Result CancelShipment(State& state, Task task)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (task != Task::HaulMilk && task != Task::HaulCheese) {
        return {Error::InvalidArgument};
    }
    auto& shipment = state.shipments[ShippingIndex(task)];
    if (!shipment.id) {
        return {Error::NotFound};
    }
    auto& source = shipment.item == Item::Milk ? state.stagedMilk : Available(state, Item::Cheese);
    source += shipment.amount;
    const auto id = shipment.id;
    shipment = {};
    return {Error::None, id};
}

Result SetPolicy(State& state, const Policy& policy)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (!ValidPolicy(policy)) {
        return {Error::InvalidArgument};
    }
    state.policy = policy;
    if (!UsesLogistics(state)) {
        ReleaseLogistics(state);
    }
    return {};
}

SaleQuote QuoteSale(const State& state, Quantity wanted)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (!wanted) {
        return {Error::InvalidArgument};
    }
    if (!BuyerActive(state)) {
        return {Error::NoVisitor};
    }
    const auto& buyer = state.visitor;
    const auto quantity = std::min({wanted, Sellable(state), buyer.demand - buyer.sold, buyer.budget / buyer.price});
    if (!quantity) {
        return {Sellable(state) ? Error::OfferLimit : Error::InsufficientStock, buyer.offerId, 0, buyer.price};
    }
    if (!CanAdd(state.treasury, quantity * buyer.price)) {
        return {Error::NumericLimit, buyer.offerId, 0, buyer.price};
    }
    return {Error::None, buyer.offerId, quantity, buyer.price, quantity * buyer.price};
}

Result SellCheese(State& state, Id offer, Quantity quantity)
{
    const auto quote = QuoteSale(state, quantity);
    if (quote.error != Error::None) {
        return {quote.error};
    }
    if (offer != quote.offer) {
        return {Error::StaleOffer};
    }
    if (quantity != quote.quantity) {
        return {Error::OfferLimit};
    }
    if (!CanIssue(state, 3)) {
        return {Error::NumericLimit};
    }
    auto& stock = UsesLogistics(state) ? state.readyCheese : Available(state, Item::Cheese);
    stock -= quantity;
    state.treasury += quote.gold;
    state.visitor.sold += quantity;
    state.visitor.budget -= quote.gold;
    state.visitor.offerId = Issue(state);
    Record(state, Item::Cheese, quantity, Reason::Sale);
    Record(state, Item::Gold, quote.gold, Reason::Sale);
    return {Error::None, offer, quote.gold};
}

Result DeclineTrade(State& state, Id offer)
{
    if (const auto error = Unlocked(state); error != Error::None) {
        return {error};
    }
    if (!BuyerActive(state)) {
        return {Error::NoVisitor};
    }
    if (offer != state.visitor.offerId) {
        return {Error::StaleOffer};
    }
    state.visitor.declined = 1;
    return {Error::None, offer};
}

AdvanceResult Advance(State& state, Hour target, unsigned budget)
{
    if (target < state.lastHour) {
        return {Error::ClockRegressed};
    }
    if (target > LatestHour) {
        return {Error::NumericLimit, 0, target - state.lastHour};
    }
    if (target == state.lastHour) {
        return {};
    }
    if (const auto error = Unlocked(state, false); error != Error::None) {
        return {error, 0, target - state.lastHour};
    }
    constexpr unsigned maxHoursPerCall = 168;
    const auto limit = std::min(budget, maxHoursPerCall);
    unsigned processed = 0;
    while (state.lastHour != target && processed < limit) {
        // Two entries per worker, two per work action, two buyer IDs, three sale IDs and former wages cover one hour.
        // Aging completions reuse their batch IDs.
        if (state.claimed && !CanIssue(state, static_cast<unsigned>(4 * MaxWorkers + 8))) {
            return {Error::NumericLimit, processed, target - state.lastHour};
        }
        Tick(state);
        ++processed;
    }
    return {Error::None, processed, target - state.lastHour};
}

namespace {
struct SavedIds {
    std::array<Id, MaxBuildings * 8 + MaxWorkers + 72> values{};
    std::size_t size{};

    bool Add(Id id, Id next)
    {
        if (!id) {
            return true;
        }
        if (id >= next || size == values.size()) {
            return false;
        }
        values[size++] = id;
        return true;
    }

    bool Unique()
    {
        const auto end = values.begin() + static_cast<std::ptrdiff_t>(size);
        std::sort(values.begin(), end);
        return std::adjacent_find(values.begin(), end) == end;
    }
};

bool ValidPending(const State& state)
{
    const auto& pending = state.pending;
    if (!pending.id) {
        return pending.kind == Exchange::None && pending.amount == 0 && pending.beforeCount == 0 &&
               pending.item == Item::Gold && ValidStoredName(pending.claimName, false);
    }
    if (!pending.amount || !PhysicalItem(pending.item)) {
        return false;
    }
    if (pending.kind == Exchange::Claim) {
        return !state.claimed && pending.item == Item::Gold && pending.amount == DeedPrice &&
               pending.beforeCount >= DeedPrice && ValidStoredName(pending.claimName, true);
    }
    if (!state.claimed || !ValidStoredName(pending.claimName, false)) {
        return false;
    }
    if (pending.kind == Exchange::Deposit) {
        return pending.beforeCount >= pending.amount && CreditFits(state, pending.item, pending.amount);
    }
    return pending.kind == Exchange::Withdraw && CanAdd(pending.beforeCount, pending.amount) &&
           Available(state, pending.item) >= pending.amount;
}

bool ValidVisitor(const State& state)
{
    const auto& buyer = state.visitor;
    if (!buyer.id) {
        return !buyer.offerId && !buyer.week && !buyer.openHour && !buyer.closeHour && !buyer.demand &&
               !buyer.budget && !buyer.price && !buyer.sold && !buyer.declined;
    }
    if (buyer.week != state.currentWeek.week || !buyer.offerId || buyer.declined > 1) {
        return false;
    }
    const auto roll = Mix(state.seed ^ Mix(buyer.week + 0x9E3779B97F4A7C15ULL));
    const auto open = buyer.week * HoursPerWeek + 5 * HoursPerDay + roll % 18;
    const Quantity price = 30 + ((roll >> 8U) % 20);
    const Quantity demand = 6 + ((roll >> 16U) % 7);
    const Quantity funded = demand - ((roll >> 24U) % 3);
    return buyer.openHour == open && buyer.closeHour == open + 24 && buyer.price == price &&
           buyer.demand == demand && buyer.sold <= funded && buyer.budget == (funded - buyer.sold) * price;
}

bool ValidBuilding(const State& state, const Building& building, SavedIds& ids)
{
    if (const auto error = CheckTerrain(state.parcel, building.placement); error != Error::None) {
        return false;
    }
    if (building.stage > Stage::Complete || building.priority > MaximumPriority ||
        (building.stage == Stage::Complete ? building.progress != 0 : building.progress >= WorkHours(building))) {
        return false;
    }
    if (building.harvestHour && (!Completed(building, Blueprint::Field) || building.harvestHour > state.lastHour + GrowthHours)) {
        return false;
    }
    const auto day = state.lastHour / HoursPerDay;
    for (const auto& cow : building.cows) {
        if (!cow.id) {
            if (cow.health || cow.fedDay || cow.milkedDay) {
                return false;
            }
            continue;
        }
        if (!Completed(building, Blueprint::CowPen) || !ids.Add(cow.id, state.nextId) || cow.health > 100 ||
            (cow.fedDay != NoDay && cow.fedDay > day) ||
            (cow.milkedDay != NoDay && (cow.fedDay == NoDay || cow.milkedDay > cow.fedDay))) {
            return false;
        }
    }
    if (building.dairy.id) {
        if (!Completed(building, Blueprint::Dairy) || !ids.Add(building.dairy.id, state.nextId) ||
            !building.dairy.remaining || building.dairy.remaining >= DairyWorkHours ||
            Find(building.aging, 0) == building.aging.end()) {
            return false;
        }
    } else if (building.dairy.remaining) {
        return false;
    }
    for (const auto& batch : building.aging) {
        if (!batch.id) {
            if (batch.dueHour) {
                return false;
            }
        } else if (!Completed(building, Blueprint::Dairy) || !ids.Add(batch.id, state.nextId) ||
                   batch.dueHour < AgingHours || batch.dueHour > state.lastHour + AgingHours) {
            return false;
        }
    }
    return true;
}

bool ValidBalances(const State& state)
{
    ItemCounts reserved{};
    reserved[Index(Item::Milk)] = state.stagedMilk;
    reserved[Index(Item::Cheese)] = state.readyCheese;
    for (const auto& building : state.buildings) {
        if (!building.id) {
            continue;
        }
        const auto cost = RemainingCost(building);
        reserved[Index(Item::Timber)] += cost.timber;
        reserved[Index(Item::Stone)] += cost.stone;
        if (building.dairy.id) {
            if (!CanAdd(reserved[Index(Item::Milk)], MilkPerCow)) {
                return false;
            }
            reserved[Index(Item::Milk)] += MilkPerCow;
            ++reserved[Index(Item::Salt)];
        }
    }
    for (const auto& shipment : state.shipments) {
        if (shipment.id) {
            auto& total = reserved[Index(shipment.item)];
            if (!CanAdd(total, shipment.amount)) {
                return false;
            }
            total += shipment.amount;
        }
    }
    for (std::size_t i = 0; i < ItemCount; ++i) {
        if (!CanAdd(state.available[i], reserved[i])) {
            return false;
        }
    }
    return true;
}

bool ValidManual(const State& state)
{
    const auto& manual = state.manual;
    if (manual.lastError > Error::ClockRegressed) {
        return false;
    }
    if (!manual.target) {
        return manual.task == Task::Count;
    }
    const auto* building = BuildingById(state, manual.target);
    if (!building || manual.lastError != Error::None) {
        return false;
    }
    switch (manual.task) {
    case Task::Construct: return building->stage != Stage::Complete;
    case Task::Plant:
    case Task::Harvest: return Completed(*building, Blueprint::Field);
    case Task::Care:
    case Task::Milk: return Completed(*building, Blueprint::CowPen);
    case Task::ProcessDairy: return Completed(*building, Blueprint::Dairy);
    case Task::HaulMilk: return Completed(*building, Blueprint::Warehouse);
    case Task::HaulCheese: return Completed(*building, Blueprint::Market);
    case Task::Count: return false;
    }
    return false;
}
} // namespace

bool Validate(const State& state)
{
    if (state.version != StateVersion || state.claimed > 1 || state.lastHour > LatestHour || !state.nextId ||
        !ValidStoredName(state.name, state.claimed != 0) || !ValidParcel(state.parcel) || !ValidPolicy(state.policy) ||
        state.available[Index(Item::Gold)] || state.ledgerCursor >= state.ledger.size()) {
        return false;
    }
    const auto week = state.lastHour / HoursPerWeek;
    if (state.currentWeek.week != week || state.previousWeek.week != (week ? week - 1 : 0) ||
        state.currentWeek.capped > 1 || state.previousWeek.capped > 1 || !ValidVisitor(state)) {
        return false;
    }
    if (!state.claimed && (state.treasury || state.formerWorkerArrears || state.playerHome || state.manual.target ||
                          state.visitor.id || state.stagedMilk || state.readyCheese || HasRecords(state.buildings) ||
                          HasRecords(state.workers) || HasRecords(state.shipments) || HasRecords(state.ledger) ||
                          std::any_of(state.available.begin(), state.available.end(), [](Quantity amount) { return amount != 0; }))) {
        return false;
    }
    SavedIds ids{};
    if (!ids.Add(state.pending.id, state.nextId) || !ids.Add(state.visitor.id, state.nextId) ||
        !ids.Add(state.visitor.offerId, state.nextId)) {
        return false;
    }
    for (const auto& building : state.buildings) {
        if (building.id && (!ids.Add(building.id, state.nextId) || !ValidBuilding(state, building, ids))) {
            return false;
        }
    }
    for (std::size_t i = 0; i < state.buildings.size(); ++i) {
        if (!state.buildings[i].id) {
            continue;
        }
        for (std::size_t j = i + 1; j < state.buildings.size(); ++j) {
            if (state.buildings[j].id && Conflicts(state.buildings[i].placement, state.buildings[j].placement)) {
                return false;
            }
        }
    }
    if (state.playerHome) {
        const auto* home = BuildingById(state, state.playerHome);
        if (!home || home->stage != Stage::Complete || !PrivateHome(home->placement.blueprint)) {
            return false;
        }
    }
    std::array<bool, CandidateCount> recruited{};
    for (const auto& worker : state.workers) {
        if (!worker.id) {
            continue;
        }
        if (!ids.Add(worker.id, state.nextId) || worker.role >= Role::Count || worker.candidate >= recruited.size() ||
            recruited[worker.candidate] || worker.present > 1 || worker.shiftStart >= HoursPerDay || worker.needs > 100) {
            return false;
        }
        recruited[worker.candidate] = true;
        const auto* home = BuildingById(state, worker.home);
        if (!home || !Completed(*home, Blueprint::House) || worker.bed >= GetBlueprint(home->placement.blueprint).beds) {
            return false;
        }
        for (const auto& other : state.workers) {
            if (other.id && other.id != worker.id && other.home == worker.home && other.bed == worker.bed) {
                return false;
            }
        }
        if (worker.worksite) {
            const auto* site = BuildingById(state, worker.worksite);
            if (!site || !CompatibleWorksite(*site, worker.role)) {
                return false;
            }
        }
    }
    if ((state.stagedMilk || state.readyCheese || HasRecords(state.shipments)) && !UsesLogistics(state)) {
        return false;
    }
    if (state.readyCheese && !HasBuilding(state, Blueprint::Market)) {
        return false;
    }
    for (std::size_t i = 0; i < state.shipments.size(); ++i) {
        const auto& shipment = state.shipments[i];
        if (!shipment.id) {
            if (shipment.destination || shipment.dueHour || shipment.amount || shipment.item != Item::Gold) {
                return false;
            }
            continue;
        }
        const bool milk = i == 0;
        const auto* destination = BuildingById(state, shipment.destination);
        if (!ids.Add(shipment.id, state.nextId) || !destination ||
            !Completed(*destination, milk ? Blueprint::Warehouse : Blueprint::Market) ||
            shipment.item != (milk ? Item::Milk : Item::Cheese) || !shipment.amount || shipment.amount > CarryLimit ||
            shipment.dueHour <= state.lastHour || shipment.dueHour > state.lastHour + (milk ? 1 : 2)) {
            return false;
        }
    }
    for (const auto& entry : state.ledger) {
        if (entry.id && (!ids.Add(entry.id, state.nextId) || !ValidItem(entry.item) || !entry.amount ||
                         entry.reason > Reason::StarterGrant || entry.hour > state.lastHour)) {
            return false;
        }
    }
    return ids.Unique() && ValidBalances(state) && ValidPending(state) && ValidManual(state);
}

std::string GetSummary(const State& state)
{
    std::ostringstream out;
    if (state.claimed) {
        out << state.name.data();
    } else {
        out << "Unclaimed settlement";
    }
    out << " | Game hour " << state.lastHour << '\n';
    if (state.pending.id) {
        out << "Exchange " << state.pending.id << " awaiting inventory reconciliation\n";
    }
    if (!state.claimed) {
        return out.str();
    }
    out << "Treasury " << state.treasury << " gold\n";
    for (std::size_t i = Index(Item::Timber); i < ItemCount; ++i) {
        const auto item = static_cast<Item>(i);
        const auto count = Stock(state, item);
        out << Name(item) << ' ' << count.available;
        if (count.reserved) {
            out << " available, " << count.reserved << " reserved";
        }
        if (count.inTransit) {
            out << ", " << count.inTransit << " in transit";
        }
        out << '\n';
    }
    unsigned buildingCount = 0;
    unsigned constructionCount = 0;
    unsigned agingCount = 0;
    unsigned cows = 0;
    for (const auto& building : state.buildings) {
        if (!building.id) {
            continue;
        }
        if (building.stage == Stage::Complete) {
            ++buildingCount;
        } else {
            ++constructionCount;
        }
        agingCount += static_cast<unsigned>(std::count_if(building.aging.begin(), building.aging.end(),
                                                         [](const AgingBatch& batch) { return batch.id != 0; }));
        cows += static_cast<unsigned>(std::count_if(building.cows.begin(), building.cows.end(),
                                                    [](const Cow& cow) { return cow.id != 0; }));
    }
    const auto workers = std::count_if(state.workers.begin(), state.workers.end(), [](const Worker& worker) {
        return worker.id != 0;
    });
    Quantity arrears = state.formerWorkerArrears;
    for (const auto& worker : state.workers) {
        if (worker.id) {
            arrears = SaturatingSum(arrears, worker.arrears);
        }
    }
    out << buildingCount << " built, " << constructionCount << " queued, " << workers << " workers, " << cows
        << " cattle, " << agingCount << " cheese batches aging\n";
    if (arrears) {
        out << "Wage arrears " << arrears << " gold\n";
    }
    if (state.manual.target) {
        out << "Next work-hour " << Name(state.manual.task) << " at #" << state.manual.target << '\n';
    } else if (state.manual.lastError != Error::None) {
        out << "Manual work stopped. " << ErrorText(state.manual.lastError) << '\n';
    }
    if (BuyerActive(state)) {
        const auto& buyer = state.visitor;
        out << "Cheese buyer offers " << buyer.price << " gold per wheel. "
            << std::min(buyer.demand - buyer.sold, buyer.budget / buyer.price) << " wheels remaining\n";
    } else if (state.visitor.openHour > state.lastHour) {
        out << "Next buyer arrives at game hour " << state.visitor.openHour << '\n';
    }
    const auto printWeek = [&out](const WeeklyReport& report) {
        out << "Week " << report.week + 1 << " | " << report.cheeseSold << " cheese sold for " << report.salesGold
            << " gold, " << report.wagesGold << " wages paid, " << report.wagesMissed << " wages missed\n"
            << "Produced " << report.produced[Index(Item::Wheat)] << " wheat, " << report.produced[Index(Item::Milk)]
            << " milk, " << report.produced[Index(Item::Cheese)] << " cheese. Used "
            << report.consumed[Index(Item::Wheat)] << " wheat, " << report.consumed[Index(Item::Milk)] << " milk, "
            << report.consumed[Index(Item::Salt)] << " salt" << (report.capped ? " (report at numeric limit)" : "");
    };
    printWeek(state.currentWeek);
    if (state.currentWeek.week) {
        out << '\n';
        printWeek(state.previousWeek);
    }
    return out.str();
}

std::string_view Name(Item item)
{
    constexpr std::array names{"Gold", "Timber", "Stone", "Wheat", "Salt", "Cheese", "Milk"};
    return Index(item) < names.size() ? names[Index(item)] : "Unknown item";
}

std::string_view Name(Role role)
{
    constexpr std::array names{"Builder", "Farmer", "Herder", "Dairy artisan", "Hauler", "Merchant"};
    return Index(role) < names.size() ? names[Index(role)] : "Unknown role";
}

std::string_view Name(Task task)
{
    constexpr std::array names{"Construction", "Plant wheat", "Harvest wheat", "Care for cow", "Milk cow",
                               "Process dairy", "Haul milk", "Haul cheese"};
    return Index(task) < names.size() ? names[Index(task)] : "Unknown work";
}

std::string_view Name(Stage stage)
{
    constexpr std::array names{"Survey", "Foundation", "Frame", "Walls", "Roof", "Interior", "Complete"};
    return Index(stage) < names.size() ? names[Index(stage)] : "Unknown stage";
}

std::string_view Name(Material material)
{
    constexpr std::array names{"Wood", "Stone"};
    return Index(material) < names.size() ? names[Index(material)] : "Unknown material";
}

std::string_view ErrorText(Error error)
{
    switch (error) {
    case Error::None: return "Completed.";
    case Error::InvalidArgument: return "The selected value is invalid.";
    case Error::NotClaimed: return "Claim the settlement first.";
    case Error::AlreadyClaimed: return "This settlement is already claimed.";
    case Error::PendingExchange: return "Finish the pending player exchange first.";
    case Error::InsufficientStock: return "The global pool lacks available materials.";
    case Error::InsufficientGold: return "The treasury lacks gold.";
    case Error::InsufficientPlayerItems: return "The player carries too few of the selected item.";
    case Error::NumericLimit: return "The requested change exceeds the supported numeric range.";
    case Error::OutOfBounds: return "The footprint or frontage extends outside the parcel.";
    case Error::ProtectedTile: return "A protected tile or route blocks the selected placement.";
    case Error::Occupied: return "A building or its frontage occupies these tiles.";
    case Error::NoSlot: return "There are no free slots for this selection.";
    case Error::NotFound: return "The selection is no longer present.";
    case Error::Busy: return "The selection is occupied or has unfinished work.";
    case Error::WrongBuilding: return "This action requires a compatible building.";
    case Error::NoBed: return "A finished villager house needs a free bed.";
    case Error::AlreadyRecruited: return "This applicant already has a contract.";
    case Error::NotReady: return "This work is currently unavailable or complete.";
    case Error::NoVisitor: return "There is no active buyer at the market.";
    case Error::StaleOffer: return "The offer has changed. Request a fresh quote.";
    case Error::OfferLimit: return "The buyer cannot purchase that quantity.";
    case Error::UnexpectedInventory: return "The player inventory change requires reconciliation.";
    case Error::PartialExchange: return "Only the observed portion of the exchange was applied.";
    case Error::ClockRegressed: return "The game clock is behind the simulation cursor.";
    }
    return "Unknown error.";
}
} // namespace vf
