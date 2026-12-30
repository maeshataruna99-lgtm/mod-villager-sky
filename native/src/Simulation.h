#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

namespace vf {
using Hour = std::uint64_t;
using Id = std::uint64_t;
using Quantity = std::uint64_t;

inline constexpr std::uint32_t StateVersion = 1;
inline constexpr int GridSize = 24;
inline constexpr unsigned CandidateCount = 16;
inline constexpr Quantity DeedPrice = 250;
inline constexpr Quantity CowPrice = 75;
inline constexpr Quantity DailyWage = 20;
inline constexpr std::size_t MaxBuildings = 128;
inline constexpr std::size_t MaxWorkers = 12;
inline constexpr std::uint8_t MaxVillageLevel = 5;
inline constexpr std::uint8_t MaxBuildingTier = 5;

enum class Error : std::uint8_t {
    None, InvalidArgument, NotClaimed, AlreadyClaimed, PendingExchange,
    InsufficientStock, InsufficientGold, InsufficientPlayerItems, NumericLimit,
    OutOfBounds, ProtectedTile, Occupied, NoSlot, NotFound, Busy, WrongBuilding,
    NoBed, AlreadyRecruited, NotReady, NoVisitor, StaleOffer, OfferLimit,
    UnexpectedInventory, PartialExchange, ClockRegressed, LevelLocked, MaxLevel
};
enum class Item : std::uint8_t { Gold, Timber, Stone, Wheat, Salt, Cheese, Milk, Count };
enum class Direction : std::uint8_t { Deposit, Withdraw };
enum class Blueprint : std::uint8_t {
    House, Chapel, Mansion, Cottage, GuestCottage, Estate, Warehouse, Field,
    CowPen, Dairy, Market, Path, Fence, Garden, Blacksmith, Count
};
enum class Material : std::uint8_t { Wood, Stone, Count };
enum class Tile : std::uint8_t { Buildable, Protected, Route, Count };
enum class Stage : std::uint8_t { Survey, Foundation, Frame, Walls, Roof, Interior, Complete };
enum class Role : std::uint8_t { Builder, Farmer, Herder, DairyWorker, Hauler, Merchant, Blacksmith, Guard, Count };
enum class Task : std::uint8_t { Construct, Plant, Harvest, Care, Milk, ProcessDairy, HaulMilk, HaulCheese, Count };
enum class Exchange : std::uint8_t { None, Deposit, Withdraw, Claim };
enum class Reason : std::uint8_t {
    Deed, Deposit, Withdraw, Construction, Salvage, CowPurchase, Planting,
    Harvest, Feed, Milk, DairyInput, Aging, Food, Wage, Sale, StarterGrant,
    Expansion
};

inline constexpr std::size_t ItemCount = static_cast<std::size_t>(Item::Count);
using ItemCounts = std::array<Quantity, ItemCount>;
using SettlementName = std::array<char, 49>;

struct Result {
    Error error{};
    Id id{};
    Quantity amount{};
    [[nodiscard]] explicit operator bool() const { return error == Error::None; }
};
struct Parcel {
    std::uint8_t width{};
    std::uint8_t height{};
    std::array<Tile, GridSize * GridSize> tiles{}; // y * GridSize + x
};
struct Placement {
    Blueprint blueprint{};
    int x{};
    int y{};
    int rotation{}; // 0/90/180/270 for grid-snap; 0..359 for freePlace
    Material material{};
    std::uint8_t freePlace{}; // 0 = Grid-Snap pattern, 1 = Free Building
    float worldX{};
    float worldY{};
};
struct Cost { Quantity timber{}, stone{}; };
struct BlueprintDef {
    std::string_view name;
    std::uint8_t width{};
    std::uint8_t depth{};
    std::uint8_t beds{};
    std::uint8_t proposedGuestBeds{};
    std::uint8_t access{};
    Cost wood{};
    Cost stone{};
};
struct PlacementQuote {
    Error error{};
    Cost cost{};
    Cost missing{};
    [[nodiscard]] explicit operator bool() const { return error == Error::None; }
};
struct StockCount { Quantity available{}, reserved{}, inTransit{}; };

struct Cow {
    Id id{};
    Hour fedDay{};
    Hour milkedDay{};
    std::uint8_t health{};
};
struct AgingBatch { Id id{}; Hour dueHour{}; };
struct DairyBatch { Id id{}; std::uint8_t remaining{}; };
struct BuildingTierDef {
    std::uint8_t tier{};
    std::string_view title;
    std::string_view wares;
    Quantity dailyIncome{};
    Cost upgradeCost{};
    Quantity upgradeGold{};
};
struct Building {
    Id id{};
    Placement placement{};
    Stage stage{};
    std::uint8_t progress{};
    std::uint8_t priority{};
    std::uint8_t tier{1};
    Id ownerWorkerId{};
    Quantity lifetimeRevenue{};
    Hour harvestHour{};
    std::array<Cow, 2> cows{};
    DairyBatch dairy{};
    std::array<AgingBatch, 4> aging{};
};
struct Candidate {
    std::string name;
    unsigned appearance{}; // Index 0..7 in VF_Resident00..07 audited template pool.
    unsigned skill{};
    Role role{};
    unsigned craftStat{};
    unsigned combatStat{};
    unsigned farmStat{};
    std::string_view portraitLabel{};
    std::string_view pitch{};
};
struct Worker {
    Id id{};
    Id home{};
    Id worksite{};
    Quantity arrears{};
    std::uint8_t candidate{};
    std::uint8_t bed{};
    Role role{};
    std::uint8_t shiftStart{};
    std::uint8_t needs{};
    std::uint8_t present{};
};
struct Policy {
    std::uint8_t autoWork{1};
    std::uint8_t autoTrade{};
    std::uint8_t logistics{};
    Quantity minimumPrice{30};
    Quantity weeklySaleLimit{10};
    Quantity cheeseReserve{};
    Quantity wheatReserve{2};
};
struct PendingExchange {
    Id id{};
    Exchange kind{};
    Item item{};
    Quantity amount{};
    Quantity beforeCount{};
    SettlementName claimName{};
};
struct ManualWork { Task task{Task::Count}; Id target{}; Error lastError{}; };
struct Shipment {
    Id id{};
    Id destination{};
    Hour dueHour{};
    Quantity amount{};
    Item item{};
};
struct Visitor {
    Id id{};
    Id offerId{};
    Hour week{};
    Hour openHour{};
    Hour closeHour{};
    Quantity demand{};
    Quantity budget{};
    Quantity price{};
    Quantity sold{};
    std::uint8_t declined{};
};
struct SaleQuote { Error error{}; Id offer{}; Quantity quantity{}, unitPrice{}, gold{}; };
struct WeeklyReport {
    Hour week{};
    ItemCounts produced{}, consumed{}, imported{}, exported{};
    Quantity salesGold{}, wagesGold{}, wagesMissed{}, cheeseSold{};
    std::uint8_t capped{};
};
struct LedgerEntry { Id id{}; Hour hour{}; Quantity amount{}; Item item{}; Reason reason{}; };

struct LevelDef {
    std::uint8_t level{};
    std::string_view name;
    int minCoord{};
    int maxCoord{};
    std::uint8_t maxBuildings{};
    std::uint8_t maxWorkers{};
    Quantity buyerBudgetCap{};
    unsigned priceBonusPct{};
    Quantity upgradeGold{};
    std::uint8_t reqWorkers{};
    Quantity reqSales{};
};
struct UpgradeCheck {
    Error error{};
    std::uint8_t nextLevel{};
    Quantity goldNeeded{};
    std::uint8_t workersNeeded{};
    Quantity salesNeeded{};
    bool buildingsMet{};
    [[nodiscard]] explicit operator bool() const { return error == Error::None; }
};

struct State {
    std::uint32_t version{StateVersion};
    std::uint8_t claimed{};
    std::uint8_t level{1};
    Hour lastHour{};
    std::uint64_t seed{1};
    Id nextId{1};
    SettlementName name{};
    Parcel parcel{};
    ItemCounts available{}; // Gold is tracked in treasury.
    Quantity treasury{};
    Quantity lifetimeSales{};
    Quantity formerWorkerArrears{};
    Id playerHome{};
    Policy policy{};
    PendingExchange pending{};
    ManualWork manual{};
    Quantity stagedMilk{};
    Quantity readyCheese{};
    std::array<Shipment, 2> shipments{};
    Visitor visitor{};
    std::array<Building, MaxBuildings> buildings{};
    std::array<Worker, MaxWorkers> workers{};
    WeeklyReport currentWeek{}, previousWeek{};
    std::array<LedgerEntry, 64> ledger{};
    std::uint8_t ledgerCursor{};
};
static_assert(std::is_trivially_copyable_v<State>);
static_assert(std::is_standard_layout_v<State>);

struct AdvanceResult { Error error{}; unsigned processed{}; Hour remaining{}; };

[[nodiscard]] State NewState(Hour hour, std::uint64_t seed = 1);
[[nodiscard]] bool Validate(const State& state);
[[nodiscard]] Result ConfigureParcel(State& state, const Parcel& parcel);
[[nodiscard]] Result ClaimStarter(State& state, std::string_view name);
[[nodiscard]] Result BeginPaidClaim(State& state, std::string_view name, Quantity observedGold);
[[nodiscard]] Result BeginTransfer(State& state, Direction direction, Item item, Quantity amount, Quantity observedCount);
// Reconcile only the item count observed after applying the explicit player exchange.
[[nodiscard]] Result FinishExchange(State& state, Id transaction, Quantity observedCount);
[[nodiscard]] Result CancelExchange(State& state, Id transaction, Quantity observedCount);

[[nodiscard]] StockCount Stock(const State& state, Item item);
[[nodiscard]] const BlueprintDef& GetBlueprint(Blueprint blueprint);
[[nodiscard]] std::string_view BlueprintPurpose(Blueprint blueprint);
[[nodiscard]] const BuildingTierDef& GetBuildingTier(Blueprint blueprint, std::uint8_t tier);
[[nodiscard]] Result UpgradeBuilding(State& state, Id buildingId);
[[nodiscard]] Result HelpBuild(State& state, Id buildingId);
[[nodiscard]] const LevelDef& GetLevel(std::uint8_t level);
[[nodiscard]] std::uint8_t RequiredLevel(Blueprint blueprint);
[[nodiscard]] UpgradeCheck CheckUpgrade(const State& state);
[[nodiscard]] Result UpgradeVillage(State& state, bool freeSandbox = false);
[[nodiscard]] PlacementQuote QuotePlacement(const State& state, const Placement& placement);
[[nodiscard]] Result QuoteMove(const State& state, Id building, const Placement& placement);
[[nodiscard]] std::string PreviewGrid(const State& state, const Placement& placement, Id moving = 0);
[[nodiscard]] Result CommitPlacement(State& state, const Placement& placement, bool instant = false);
[[nodiscard]] Result MoveBuilding(State& state, Id building, const Placement& placement);
[[nodiscard]] Result CancelConstruction(State& state, Id building);
[[nodiscard]] Result DemolishBuilding(State& state, Id building);
[[nodiscard]] Result SetPriority(State& state, Id building, unsigned priority);
[[nodiscard]] Result SetPlayerHome(State& state, Id building);

[[nodiscard]] Candidate GetCandidate(const State& state, unsigned candidateIndex);
[[nodiscard]] Result Recruit(State& state, unsigned candidateIndex, Id home, Role role);
[[nodiscard]] Result AssignWorker(State& state, Id worker, Id home, Role role, Id worksite = 0, unsigned shiftStart = 8);
[[nodiscard]] bool CanAssignWorksite(const Building& site, Role role);
[[nodiscard]] Result DismissWorker(State& state, Id worker);
[[nodiscard]] Result SetWorkerPresent(State& state, Id worker, bool present);

[[nodiscard]] Result AcquireCow(State& state, Id pen);
[[nodiscard]] Result RetireCow(State& state, Id pen);
// A manual action claims one station work-hour when the clock advances.
[[nodiscard]] Result StartManualWork(State& state, Task task, Id target);
[[nodiscard]] Result StartHauling(State& state, Task task);
[[nodiscard]] Result CancelManualWork(State& state);
[[nodiscard]] Result CancelDairyBatch(State& state, Id dairy);
[[nodiscard]] Result CancelShipment(State& state, Task task);
[[nodiscard]] Result SetPolicy(State& state, const Policy& policy);
[[nodiscard]] SaleQuote QuoteSale(const State& state, Quantity wanted);
[[nodiscard]] Result SellCheese(State& state, Id offer, Quantity quantity);
[[nodiscard]] Result DeclineTrade(State& state, Id offer);
[[nodiscard]] AdvanceResult Advance(State& state, Hour target, unsigned budget);
[[nodiscard]] std::string GetSummary(const State& state);

[[nodiscard]] std::string_view Name(Item item);
[[nodiscard]] std::string_view Name(Role role);
[[nodiscard]] std::string_view Name(Task task);
[[nodiscard]] std::string_view Name(Stage stage);
[[nodiscard]] std::string_view Name(Material material);
[[nodiscard]] std::string_view ErrorText(Error error);
} // namespace vf
