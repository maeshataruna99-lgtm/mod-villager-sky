#include "Simulation.h"
#include "DirectTravel.h"
#include "BirdView.h"
#include "ValeRoutes.h"
#include "ServiceBay.h"
#include "GuestRoster.h"
#include "WorkshopMath.h"
#include <cmath>
#include <iostream>
#include <string>

namespace {
int failures = 0;

void check(bool cond, const char* expr, int line)
{
    if (!cond) {
        std::cerr << "FAIL line " << line << ": " << expr << '\n';
        ++failures;
    }
}

#define CHECK(expr) check(static_cast<bool>(expr), #expr, __LINE__)

void finishBuilding(vf::State& s, vf::Id id)
{
    for (int step = 0; step < 12; ++step) {
        for (const auto& b : s.buildings) {
            if (b.id == id && b.stage == vf::Stage::Complete) return;
        }
        (void)vf::StartManualWork(s, vf::Task::Construct, id);
        (void)vf::Advance(s, s.lastHour + 8, 16);
    }
}

void testClaimAndTransfers()
{
    auto s = vf::NewState(10, 42);
    CHECK(vf::Validate(s));
    CHECK(!s.claimed);
    CHECK(s.level == 1);

    // Paid claim flow
    auto claim = vf::BeginPaidClaim(s, "Birchwater", 500);
    CHECK(claim);
    CHECK(s.pending.id != 0);
    auto done = vf::FinishExchange(s, s.pending.id, 500 - vf::DeedPrice);
    CHECK(done);
    CHECK(s.claimed);
    CHECK(vf::Validate(s));

    // Double claim rejected
    CHECK(vf::ClaimStarter(s, "Again").error == vf::Error::AlreadyClaimed);

    // Deposit and withdraw timber
    auto dep = vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Timber, 25, 100);
    CHECK(dep);
    CHECK(vf::FinishExchange(s, s.pending.id, 75));
    CHECK(vf::Stock(s, vf::Item::Timber).available == 25);

    auto cancelW = vf::BeginTransfer(s, vf::Direction::Withdraw, vf::Item::Timber, 10, 75);
    CHECK(cancelW);
    CHECK(vf::CancelExchange(s, s.pending.id, 75));
    CHECK(vf::Stock(s, vf::Item::Timber).available == 25);

    auto wit = vf::BeginTransfer(s, vf::Direction::Withdraw, vf::Item::Timber, 10, 75);
    CHECK(wit);
    CHECK(vf::FinishExchange(s, s.pending.id, 85));
    CHECK(vf::Stock(s, vf::Item::Timber).available == 15);
    CHECK(vf::Validate(s));
}

void testPlacementAndHousing()
{
    auto s = vf::NewState(24, 99);
    CHECK(vf::ClaimStarter(s, "Birchwater"));
    CHECK(vf::Validate(s));

    // Inside Level 1 core ring [8..15], away from route y == 12
    vf::Placement house{vf::Blueprint::House, 9, 9, 0, vf::Material::Wood};
    auto quote = vf::QuotePlacement(s, house);
    CHECK(quote);

    auto placed = vf::CommitPlacement(s, house);
    CHECK(placed);
    CHECK(placed.id != 0);

    // Overlap rejected
    CHECK(vf::QuotePlacement(s, house).error == vf::Error::Occupied);
    CHECK(vf::CommitPlacement(s, house).error == vf::Error::Occupied);

    // Outer ring (4,4) is protected at Level 1
    vf::Placement outer{vf::Blueprint::House, 4, 4, 0, vf::Material::Wood};
    CHECK(vf::QuotePlacement(s, outer).error == vf::Error::ProtectedTile);

    // Out-of-bounds rejected
    vf::Placement oob{vf::Blueprint::House, vf::GridSize, vf::GridSize, 0, vf::Material::Wood};
    CHECK(vf::QuotePlacement(s, oob).error == vf::Error::OutOfBounds);

    finishBuilding(s, placed.id);
    bool houseComplete = false;
    for (const auto& b : s.buildings) {
        if (b.id == placed.id && b.stage == vf::Stage::Complete) houseComplete = true;
    }
    CHECK(houseComplete);

    // Small 2x2 house allows max 2 workers (also Level 1 worker cap is 2)
    auto w1 = vf::Recruit(s, 0, placed.id, vf::Role::Builder);
    CHECK(w1);
    auto w2 = vf::Recruit(s, 1, placed.id, vf::Role::Farmer);
    CHECK(w2);
    auto w3 = vf::Recruit(s, 2, placed.id, vf::Role::Hauler);
    CHECK(w3.error == vf::Error::NoBed);

    // Dismissing frees a bed
    CHECK(vf::DismissWorker(s, w2.id));
    auto w4 = vf::Recruit(s, 2, placed.id, vf::Role::Hauler);
    CHECK(w4);
    CHECK(vf::Validate(s));
}

void testVillageExpansionLv1ToMax()
{
    auto s = vf::NewState(24, 123);
    CHECK(vf::ClaimStarter(s, "Birchwater"));
    CHECK(s.level == 1);
    CHECK(vf::GetLevel(1).name == "Homestead");

    // Level-locked blueprints rejected at Level 1
    vf::Placement market{vf::Blueprint::Market, 9, 9, 0, vf::Material::Wood};
    CHECK(vf::QuotePlacement(s, market).error == vf::Error::LevelLocked);
    vf::Placement mansion{vf::Blueprint::Mansion, 1, 14, 0, vf::Material::Wood};
    CHECK(vf::QuotePlacement(s, mansion).error == vf::Error::LevelLocked);

    // Upgrade Lv 1 -> Lv 2 blocked before requirements met
    auto check1 = vf::CheckUpgrade(s);
    CHECK(!check1);
    CHECK(check1.error == vf::Error::NotReady);
    CHECK(!check1.buildingsMet);

    // Deposit supplies and gold for Lv 1 -> Lv 2
    CHECK(vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Timber, 200, 200));
    CHECK(vf::FinishExchange(s, s.pending.id, 0));
    CHECK(vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Stone, 200, 200));
    CHECK(vf::FinishExchange(s, s.pending.id, 0));
    CHECK(vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Gold, 1000, 1000));
    CHECK(vf::FinishExchange(s, s.pending.id, 0));

    // Build Lv 2 required buildings inside Lv 1 core [7..16] (avoiding y == 12 route)
    auto house = vf::CommitPlacement(s, {vf::Blueprint::House, 8, 8, 0, vf::Material::Wood});
    auto wh = vf::CommitPlacement(s, {vf::Blueprint::Warehouse, 11, 8, 0, vf::Material::Wood});
    auto field = vf::CommitPlacement(s, {vf::Blueprint::Field, 14, 8, 0, vf::Material::Wood});
    CHECK(house && wh && field);
    finishBuilding(s, house.id);
    finishBuilding(s, wh.id);
    finishBuilding(s, field.id);

    // Still needs 1 worker
    CHECK(vf::CheckUpgrade(s).workersNeeded == 1);
    CHECK(vf::Recruit(s, 0, house.id, vf::Role::Builder));

    // Now ready for paid upgrade Lv 1 -> Lv 2
    auto ready2 = vf::CheckUpgrade(s);
    CHECK(ready2);
    CHECK(ready2.nextLevel == 2);
    const auto treasuryBefore = s.treasury;
    auto up2 = vf::UpgradeVillage(s, false);
    CHECK(up2);
    CHECK(s.level == 2);
    CHECK(s.treasury == treasuryBefore - vf::GetLevel(2).upgradeGold);
    CHECK(vf::Validate(s));

    // Level 2 unlocks Market & ring [5..18]
    vf::Placement marketLv2{vf::Blueprint::Market, 5, 14, 0, vf::Material::Wood};
    CHECK(vf::QuotePlacement(s, marketLv2));
    // Chapel still locked at Level 2 (requires Level 3)
    vf::Placement chapel{vf::Blueprint::Chapel, 5, 14, 0, vf::Material::Wood};
    CHECK(vf::QuotePlacement(s, chapel).error == vf::Error::LevelLocked);

    // Sandbox expand all the way to Level 5 (MAX)
    CHECK(vf::UpgradeVillage(s, true)); // Lv 3
    CHECK(s.level == 3);
    CHECK(vf::QuotePlacement(s, {vf::Blueprint::Chapel, 3, 14, 0, vf::Material::Wood}));

    CHECK(vf::UpgradeVillage(s, true)); // Lv 4
    CHECK(s.level == 4);
    CHECK(vf::QuotePlacement(s, {vf::Blueprint::Estate, 2, 14, 0, vf::Material::Wood}));

    CHECK(vf::UpgradeVillage(s, true)); // Lv 5 MAX
    CHECK(s.level == vf::MaxVillageLevel);
    CHECK(vf::GetLevel(5).name == "Grand Vale");
    auto mq = vf::QuotePlacement(s, {vf::Blueprint::Mansion, 2, 13, 0, vf::Material::Wood});
    if (!mq) std::cerr << "Mansion quote error: " << vf::ErrorText(mq.error) << '\n';
    CHECK(mq);

    // Beyond max level rejected
    CHECK(vf::CheckUpgrade(s).error == vf::Error::MaxLevel);
    CHECK(vf::UpgradeVillage(s, true).error == vf::Error::MaxLevel);
    CHECK(vf::Validate(s));
}

void testClockRegressionAndSummary()
{
    auto s = vf::NewState(100, 7);
    CHECK(vf::ClaimStarter(s, "Birchwater"));
    auto reg = vf::Advance(s, 50, 8);
    CHECK(reg.error == vf::Error::ClockRegressed);

    auto summary = vf::GetSummary(s);
    CHECK(!summary.empty());
    CHECK(summary.find("Lv 1/5 Homestead") != std::string::npos);
    CHECK(!vf::Name(vf::Item::Timber).empty());
    CHECK(!vf::Name(vf::Role::Builder).empty());
    CHECK(vf::Name(vf::Role::Blacksmith) == "Blacksmith");
    CHECK(vf::Name(vf::Role::Guard) == "Guard");
    bool sawPortrait = false;
    for (unsigned idx = 0; idx < vf::CandidateCount; ++idx) {
        auto cand = vf::GetCandidate(s, idx);
        CHECK(!cand.name.empty());
        CHECK(cand.appearance < 8);
        CHECK(!cand.portraitLabel.empty());
        CHECK(!cand.pitch.empty());
        CHECK(cand.craftStat > 0 && cand.combatStat > 0 && cand.farmStat > 0);
        if (cand.appearance >= 4) sawPortrait = true;
    }
    CHECK(sawPortrait);
    CHECK(!vf::Name(vf::Stage::Complete).empty());
    CHECK(!vf::ErrorText(vf::Error::LevelLocked).empty());
    CHECK(!vf::ErrorText(vf::Error::MaxLevel).empty());
}

void testWorkshopMathAndFreeBuild()
{
    // 1. Ray-plane projection onto z = 256
    const auto hit = vf::ProjectCameraToGround(2048.f, 2000.f, 456.f, 0.f, 1.f, -0.5f, vf::WorkshopGroundZ);
    CHECK(hit.hit);
    CHECK(std::abs(hit.x - 2048.f) < 1.f);
    CHECK(std::abs(hit.y - 2400.f) < 1.f);

    // Horizon / sky look falls back safely forward without NaN/infinity
    const auto sky = vf::ProjectCameraToGround(2048.f, 2000.f, 456.f, 0.f, 1.f, 0.25f, vf::WorkshopGroundZ);
    CHECK(sky.hit);
    CHECK(std::isfinite(sky.x) && std::isfinite(sky.y));
    CHECK(sky.y > 2000.f);

    // 2. Footprint box corners & rotation symmetry (0, 45, 90, 180, 270 deg)
    for (int rot : {0, 45, 90, 180, 270}) {
        vf::Placement fp{vf::Blueprint::House, 0, 0, rot, vf::Material::Wood, 1, 2048.f, 1000.f};
        const auto box = vf::ComputeFootprintBox(fp);
        for (const auto& c : box.corners) {
            const float dist = std::hypot(c.x - box.center.x, c.y - box.center.y);
            const float expected = std::hypot(box.halfW, box.halfD);
            CHECK(std::abs(dist - expected) < 1.f);
        }
    }

    // 3. Free-Build OBB collision + instant Fallout 4 placement + Validate()
    auto s = vf::NewState(24, 555);
    CHECK(vf::ClaimStarter(s, "Birchwater"));
    CHECK(vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Timber, 200, 200));
    CHECK(vf::FinishExchange(s, s.pending.id, 0));
    CHECK(vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Stone, 200, 200));
    CHECK(vf::FinishExchange(s, s.pending.id, 0));

    // Place a 30-degree free-rotated house inside Lv 1 buildable north zone
    const vf::Vec2 safeA = vf::PlacementWorldCenter({vf::Blueprint::House, 8, 8, 0, vf::Material::Wood});
    vf::Placement freeHouse1{vf::Blueprint::House, 0, 0, 30, vf::Material::Wood, 1, safeA.x + 220.f, safeA.y + 220.f};
    const auto q1 = vf::QuotePlacement(s, freeHouse1);
    CHECK(q1);
    const auto c1 = vf::CommitPlacement(s, freeHouse1, /*instant=*/true);
    CHECK(c1);
    bool builtInstant = false;
    for (const auto& b : s.buildings) {
        if (b.id == c1.id && b.stage == vf::Stage::Complete && b.placement.freePlace == 1 && b.placement.rotation == 30) {
            builtInstant = true;
        }
    }
    CHECK(builtInstant);

    // Overlapping free-rotated house at 45 deg must be rejected (Error::Occupied)
    vf::Placement overlapHouse{vf::Blueprint::House, 0, 0, 45, vf::Material::Wood, 1, safeA.x + 500.f, safeA.y + 220.f};
    CHECK(vf::QuotePlacement(s, overlapHouse).error == vf::Error::Occupied);

    // Separate free-placed garden cleanly away from house1 must pass
    const vf::Vec2 safeB = vf::PlacementWorldCenter({vf::Blueprint::Garden, 14, 9, 0, vf::Material::Wood});
    vf::Placement clearGarden{vf::Blueprint::Garden, 0, 0, 15, vf::Material::Wood, 1, safeB.x, safeB.y};
    CHECK(vf::QuotePlacement(s, clearGarden));
    CHECK(vf::CommitPlacement(s, clearGarden, true));
    CHECK(vf::Validate(s));

    // 4. All 15 blueprints covered exactly once across 5 Workshop categories
    std::array<unsigned, static_cast<std::size_t>(vf::Blueprint::Count)> seen{};
    for (const auto& cat : vf::kWorkshopCategories) {
        for (std::size_t i = 0; i < cat.count; ++i) {
            ++seen[static_cast<std::size_t>(cat.items[i])];
            CHECK(!vf::BlueprintPurpose(cat.items[i]).empty());
        }
    }
    for (auto count : seen) {
        CHECK(count == 1);
    }
}

void testBlacksmithGhostBuildOwnershipAndTiers()
{
    auto s = vf::NewState(24, 777);
    CHECK(vf::ClaimStarter(s, "Birchwater"));
    CHECK(vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Timber, 300, 300));
    CHECK(vf::FinishExchange(s, s.pending.id, 0));
    CHECK(vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Stone, 300, 300));
    CHECK(vf::FinishExchange(s, s.pending.id, 0));
    CHECK(vf::BeginTransfer(s, vf::Direction::Deposit, vf::Item::Gold, 5000, 5000));
    CHECK(vf::FinishExchange(s, s.pending.id, 0));

    // Place a villager house + a Blacksmith (starts as Stage::Survey construction ghost)
    auto house = vf::CommitPlacement(s, {vf::Blueprint::House, 8, 8, 0, vf::Material::Wood}, true);
    auto smith = vf::CommitPlacement(s, {vf::Blueprint::Blacksmith, 11, 8, 0, vf::Material::Wood}, false);
    CHECK(house && smith);

    auto findSmith = [&]() -> const vf::Building* {
        for (const auto& b : s.buildings) if (b.id == smith.id) return &b;
        return nullptr;
    };
    CHECK(findSmith() && findSmith()->stage == vf::Stage::Survey && findSmith()->tier == 1);

    // Player helps build via HelpBuild until Stage::Complete
    for (int i = 0; i < 20 && findSmith()->stage != vf::Stage::Complete; ++i) {
        CHECK(vf::HelpBuild(s, smith.id));
    }
    CHECK(findSmith()->stage == vf::Stage::Complete);
    CHECK(vf::HelpBuild(s, smith.id).error == vf::Error::NotReady);

    // Recruit a Blacksmith worker and assign as owner of the Blacksmith shop
    auto worker = vf::Recruit(s, 0, house.id, vf::Role::Blacksmith);
    CHECK(worker);
    CHECK(vf::AssignWorker(s, worker.id, house.id, vf::Role::Blacksmith, smith.id, 8));
    CHECK(findSmith()->ownerWorkerId == worker.id);

    // Advance 24h -> Lv 1 Apprentice Forge generates daily revenue
    const auto revBefore1 = findSmith()->lifetimeRevenue;
    CHECK(vf::Advance(s, s.lastHour + 24, 48).error == vf::Error::None);
    const auto lv1Delta = findSmith()->lifetimeRevenue - revBefore1;
    CHECK(lv1Delta >= vf::GetBuildingTier(vf::Blueprint::Blacksmith, 1).dailyIncome);

    // Upgrade Blacksmith Lv 1 -> Lv 5 (MAX)
    for (std::uint8_t next = 2; next <= vf::MaxBuildingTier; ++next) {
        auto up = vf::UpgradeBuilding(s, smith.id);
        CHECK(up && findSmith()->tier == next);
        const auto& td = vf::GetBuildingTier(vf::Blueprint::Blacksmith, next);
        CHECK(!td.title.empty() && !td.wares.empty());
    }
    CHECK(vf::UpgradeBuilding(s, smith.id).error == vf::Error::MaxLevel);

    // Advance 24h at Lv 5 -> earns much higher daily revenue than Lv 1
    const auto revBefore5 = findSmith()->lifetimeRevenue;
    CHECK(vf::Advance(s, s.lastHour + 24, 48).error == vf::Error::None);
    const auto lv5Delta = findSmith()->lifetimeRevenue - revBefore5;
    CHECK(lv5Delta > lv1Delta * 4);
    CHECK(vf::Validate(s));
}
} // namespace

int main()
{
    vf::DirectTravel trip;
    CHECK(trip.request());
    CHECK(!trip.request());
    CHECK(!trip.begin(false, false, false));
    CHECK(!trip.begin(true, true, false));
    CHECK(trip.begin(true, false, false) == vf::TravelDirection::EnterVale);
    CHECK(!trip.arrived(true, false));
    CHECK(!trip.arrived(false, true));
    CHECK(trip.arrived(true, true));
    CHECK(!trip.request());
    trip = {};
    CHECK(trip.request());
    CHECK(trip.begin(true, false, true) == vf::TravelDirection::LeaveVale);
    CHECK(trip.arrived(true, false));
    auto housing = vf::NewState(0);
    CHECK(vf::ClaimStarter(housing, "Birchwater"));
    housing.buildings[0] = {1, {vf::Blueprint::Cottage, 11, 13, 0, vf::Material::Wood}, vf::Stage::Complete};
    housing.buildings[1] = {2, {vf::Blueprint::GuestCottage, 8, 13, 0, vf::Material::Wood}, vf::Stage::Complete};
    housing.buildings[2] = {3, {vf::Blueprint::Estate, 12, 13, 0, vf::Material::Wood}, vf::Stage::Complete};
    housing.buildings[3] = {4, {vf::Blueprint::Mansion, 8, 6, 0, vf::Material::Wood}, vf::Stage::Complete};
    vf::GuestRoster roster{};
    CHECK(vf::SetPlayerHome(housing, 1));
    CHECK(vf::ReserveGuest(housing, roster, 0x100).error == vf::Error::NoBed);
    CHECK(vf::SetPlayerHome(housing, 2));
    CHECK(vf::ReserveGuest(housing, roster, 0x100).amount == 1);
    CHECK(vf::ReserveGuest(housing, roster, 0x100).error == vf::Error::AlreadyRecruited);
    CHECK(vf::ReserveGuest(housing, roster, 0x101).amount == 2);
    CHECK(vf::ReserveGuest(housing, roster, 0x102).error == vf::Error::NoBed);
    CHECK(!vf::ValidGuests(housing, roster, 1));
    CHECK(vf::ValidGuests(housing, roster, 3) && vf::ValidGuests(housing, roster, 4));
    CHECK(vf::SetPlayerHome(housing, 4));
    for (unsigned slot = 3; slot <= 8; ++slot) CHECK(vf::ReserveGuest(housing, roster, 0x102 + slot).amount == slot);
    CHECK(!vf::ValidGuests(housing, roster, 3));
    CHECK(vf::ReserveGuest(housing, roster, 0xFF000001).error == vf::Error::InvalidArgument);
    roster[0] = 0;
    CHECK(vf::ReserveGuest(housing, roster, 0x120).amount == 1);
    CHECK(vf::ValidGuests(housing, roster, 4));
    roster[1] = roster[0];
    CHECK(!vf::ValidGuests(housing, roster, 4));

    const auto bed0 = vf::BedPosition(vf::Blueprint::House, 0, 2);
    const auto bed1 = vf::BedPosition(vf::Blueprint::House, 1, 2);
    CHECK(bed0.x < bed1.x && bed0.y == bed1.y);
    CHECK(bed0.y + vf::TileSize > 0 && bed0.y + vf::TileSize < vf::ServiceApron);
    const auto oven = vf::StationPosition(vf::Blueprint::Dairy);
    CHECK(oven.y + vf::TileSize > 0 && oven.y + vf::TileSize < vf::ServiceApron);
    auto state = vf::NewState(0);
    CHECK(vf::ClaimStarter(state, "Birchwater"));
    const vf::Placement roadHouse{vf::Blueprint::House, 12, 13, 0, vf::Material::Wood};
    const auto frontage = vf::SiteRoute(state.parcel, roadHouse);
    CHECK(frontage && frontage->x == 13 && frontage->y == 12);
    if (frontage) CHECK(vf::RouteMarker(*frontage) == 0xC2D);
    CHECK(!vf::SiteRoute(state.parcel, {vf::Blueprint::House, 12, 13, 180, vf::Material::Wood}));
    CHECK(vf::QuotePlacement(state, {vf::Blueprint::Path, 12, 12, 0, vf::Material::Wood}).error == vf::Error::ProtectedTile);
    CHECK(vf::ReserveValeRoutes(state));
    auto legacy = state;
    legacy.parcel.tiles[12 * vf::GridSize + 12] = vf::Tile::Buildable;
    CHECK(vf::CommitPlacement(legacy, {vf::Blueprint::Path, 12, 12, 0, vf::Material::Wood}));
    CHECK(!vf::ReserveValeRoutes(legacy));
    CHECK(legacy.parcel.tiles[12 * vf::GridSize + 12] == vf::Tile::Buildable);
    CHECK(vf::UpgradeVillage(legacy, true).error == vf::Error::ProtectedTile);
    CHECK(legacy.level == 1);

    vf::BirdView camera{};
    const auto medium = camera.pose(roadHouse);
    CHECK(medium.x == medium.targetX && medium.y < medium.targetY);
    camera.zoomIn();
    CHECK(camera.pose(roadHouse).z > medium.z);
    camera.zoomIn();
    CHECK(camera.pose(roadHouse).z < medium.z);
    CHECK(camera.pose({vf::Blueprint::House, -10, 30}).targetX == vf::Origin + 0.5f * vf::TileSize);
    testClaimAndTransfers();
    testPlacementAndHousing();
    testVillageExpansionLv1ToMax();
    testClockRegressionAndSummary();
    testWorkshopMathAndFreeBuild();
    testBlacksmithGhostBuildOwnershipAndTiers();
    if (failures == 0) {
        std::cout << "ALL SIMULATION TESTS PASSED\n";
        return 0;
    }
    std::cerr << failures << " test assertion(s) failed\n";
    return 1;
}
