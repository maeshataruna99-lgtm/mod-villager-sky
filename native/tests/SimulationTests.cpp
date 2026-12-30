#include "Simulation.h"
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

void testClaimAndTransfers()
{
    auto s = vf::NewState(10, 42);
    CHECK(vf::Validate(s));
    CHECK(!s.claimed);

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

    vf::Placement house{vf::Blueprint::House, 4, 4, 0, vf::Material::Wood};
    auto quote = vf::QuotePlacement(s, house);
    CHECK(quote);

    auto placed = vf::CommitPlacement(s, house);
    CHECK(placed);
    CHECK(placed.id != 0);

    // Overlap rejected
    CHECK(vf::QuotePlacement(s, house).error == vf::Error::Occupied);
    CHECK(vf::CommitPlacement(s, house).error == vf::Error::Occupied);

    // Out-of-bounds rejected
    vf::Placement oob{vf::Blueprint::House, vf::GridSize, vf::GridSize, 0, vf::Material::Wood};
    CHECK(vf::QuotePlacement(s, oob).error == vf::Error::OutOfBounds);

    // Manual construction until complete
    CHECK(vf::StartManualWork(s, vf::Task::Construct, placed.id));
    auto adv = vf::Advance(s, s.lastHour + 24, 48);
    CHECK(adv.error == vf::Error::None);
    CHECK(vf::Validate(s));

    // Advance enough hours to finish construction if still incomplete
    for (int step = 0; step < 10; ++step) {
        bool complete = false;
        for (const auto& b : s.buildings) {
            if (b.id == placed.id && b.stage == vf::Stage::Complete) complete = true;
        }
        if (complete) break;
        (void)vf::StartManualWork(s, vf::Task::Construct, placed.id);
        (void)vf::Advance(s, s.lastHour + 8, 16);
    }

    bool houseComplete = false;
    for (const auto& b : s.buildings) {
        if (b.id == placed.id && b.stage == vf::Stage::Complete) houseComplete = true;
    }
    CHECK(houseComplete);

    // Small 2x2 house allows max 2 workers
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

void testClockRegressionAndSummary()
{
    auto s = vf::NewState(100, 7);
    CHECK(vf::ClaimStarter(s, "Birchwater"));
    auto reg = vf::Advance(s, 50, 8);
    CHECK(reg.error == vf::Error::ClockRegressed);

    auto summary = vf::GetSummary(s);
    CHECK(!summary.empty());
    CHECK(!vf::Name(vf::Item::Timber).empty());
    CHECK(!vf::Name(vf::Role::Builder).empty());
    CHECK(!vf::Name(vf::Stage::Complete).empty());
    CHECK(!vf::ErrorText(vf::Error::Occupied).empty());
}

void testMovePreviewAndConstruction()
{
    auto state = vf::NewState(10, 17);
    CHECK(vf::ClaimStarter(state, "Birchwater"));
    const vf::Placement original{vf::Blueprint::House, 4, 4, 0, vf::Material::Wood};
    const auto order = vf::CommitPlacement(state, original);
    CHECK(order);
    const auto stock = vf::Stock(state, vf::Item::Timber);
    CHECK(vf::QuotePlacement(state, original).error == vf::Error::Occupied);
    CHECK(vf::QuoteMove(state, order.id, original));
    CHECK(vf::PreviewGrid(state, original).find('!') != std::string::npos);
    CHECK(vf::PreviewGrid(state, original, order.id).find('!') == std::string::npos);

    auto moved = original;
    moved.x = 5;
    moved.rotation = 90;
    CHECK(vf::QuoteMove(state, order.id, moved));
    CHECK(state.buildings[0].placement.x == 4);
    CHECK(vf::MoveBuilding(state, order.id, moved));
    CHECK(vf::Stock(state, vf::Item::Timber).available == stock.available);
    CHECK(vf::Stock(state, vf::Item::Timber).reserved == stock.reserved);
    moved.material = vf::Material::Stone;
    CHECK(vf::QuoteMove(state, order.id, moved).error == vf::Error::InvalidArgument);
    CHECK(vf::StartManualWork(state, vf::Task::Construct, order.id));
    CHECK(vf::Advance(state, 11, 1).error == vf::Error::None);
    CHECK(state.manual.target == order.id);
    CHECK(vf::QuoteMove(state, order.id, original).error == vf::Error::Busy);
    CHECK(vf::Advance(state, 30, 24).error == vf::Error::None);
    CHECK(state.manual.target == 0);
    CHECK(state.buildings[0].stage == vf::Stage::Complete);
    CHECK(vf::Stock(state, vf::Item::Timber).reserved == 0);
    CHECK(vf::Validate(state));
}

void testDairyMarketWithHauling()
{
    auto state = vf::NewState(0, 42);
    CHECK(vf::ClaimStarter(state, "Birchwater"));
    auto advance = [&](vf::Hour elapsed) {
        const auto result = vf::Advance(state, state.lastHour + elapsed, 168);
        CHECK(result.error == vf::Error::None);
        CHECK(result.remaining == 0);
        CHECK(vf::Validate(state));
    };
    for (auto item : {vf::Item::Timber, vf::Item::Stone}) {
        const auto deposit = vf::BeginTransfer(state, vf::Direction::Deposit, item, 50, 50);
        CHECK(deposit);
        CHECK(vf::FinishExchange(state, deposit.id, 0));
    }
    auto build = [&](vf::Blueprint blueprint, int x, int y) {
        const auto order = vf::CommitPlacement(state, {blueprint, x, y, 0, vf::Material::Wood});
        CHECK(order);
        CHECK(vf::StartManualWork(state, vf::Task::Construct, order.id));
        advance(12);
        return order.id;
    };
    const auto pen = build(vf::Blueprint::CowPen, 3, 3);
    const auto dairy = build(vf::Blueprint::Dairy, 7, 3);
    const auto warehouse = build(vf::Blueprint::Warehouse, 11, 3);
    const auto market = build(vf::Blueprint::Market, 15, 3);
    auto policy = state.policy;
    policy.logistics = 1;
    CHECK(vf::SetPolicy(state, policy));
    CHECK(vf::StartHauling(state, vf::Task::Plant).error == vf::Error::InvalidArgument);
    CHECK(vf::AcquireCow(state, pen));
    CHECK(vf::StartManualWork(state, vf::Task::Care, pen));
    advance(1);
    CHECK(vf::StartManualWork(state, vf::Task::Milk, pen));
    advance(1);
    CHECK(vf::Stock(state, vf::Item::Milk).reserved == 3);
    CHECK(vf::StartHauling(state, vf::Task::HaulMilk).id == warehouse);
    advance(1);
    CHECK(vf::Stock(state, vf::Item::Milk).inTransit == 3);
    advance(1);
    CHECK(vf::Stock(state, vf::Item::Milk).available == 3);
    CHECK(vf::StartManualWork(state, vf::Task::ProcessDairy, dairy));
    advance(1);
    CHECK(state.manual.target == dairy);
    advance(1);
    CHECK(state.manual.target == 0);
    CHECK(vf::Stock(state, vf::Item::Milk).available == 0);
    advance(24);
    CHECK(vf::Stock(state, vf::Item::Cheese).available == 1);
    CHECK(vf::StartHauling(state, vf::Task::HaulCheese).id == market);
    advance(3);
    CHECK(vf::Stock(state, vf::Item::Cheese).available == 0);
    CHECK(state.readyCheese == 1);
    CHECK(state.lastHour < state.visitor.openHour);
    advance(state.visitor.openHour - state.lastHour);
    const auto quote = vf::QuoteSale(state, 1);
    CHECK(quote.error == vf::Error::None);
    CHECK(quote.offer == state.visitor.offerId);
    auto declined = state;
    CHECK(vf::DeclineTrade(declined, declined.visitor.id).error == vf::Error::StaleOffer);
    CHECK(vf::DeclineTrade(declined, quote.offer));
    CHECK(vf::QuoteSale(declined, 1).error == vf::Error::NoVisitor);
    const auto balance = state.treasury;
    CHECK(vf::SellCheese(state, quote.offer, 1));
    CHECK(state.treasury == balance + quote.gold);
    CHECK(!vf::SellCheese(state, quote.offer, 1));
    CHECK(state.visitor.sold == 1);
    CHECK(vf::Validate(state));
}
} // namespace

int main()
{
    testClaimAndTransfers();
    testPlacementAndHousing();
    testClockRegressionAndSummary();
    testMovePreviewAndConstruction();
    testDairyMarketWithHauling();
    if (failures == 0) {
        std::cout << "ALL SIMULATION TESTS PASSED\n";
        return 0;
    }
    std::cerr << failures << " test assertion(s) failed\n";
    return 1;
}
