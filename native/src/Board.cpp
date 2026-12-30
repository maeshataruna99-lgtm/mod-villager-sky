#include "Runtime.h"
#include <chrono>
#include <format>
#include <ranges>

namespace vf {
namespace {
using Callback = std::function<void(unsigned)>;
Callback choice;
unsigned buttonCount{};
std::chrono::steady_clock::time_point shownAt{};

void onButton(std::uint8_t button)
{
    auto callback = std::exchange(choice, {});
    dialog = false;
    if (!callback) return;
    auto epoch = generation;
    auto request = requestNo;
    unsigned index = button < buttonCount ? button : buttonCount-1;
    afterClose = [callback=std::move(callback),epoch,request,index]() {
        if (epoch == generation && request == requestNo && !locked) callback(index);
    };
}

template<size_t... I>
bool box(const char* title, const std::vector<std::string>& options, std::index_sequence<I...>)
{
    return RE::MessageBoxMenu::Create(title, onButton, 0, RE::WARNING_TYPES::kScripts,
                                      RE::UI_DEPTH_PRIORITY::kMessage, options[I].c_str()...);
}

void showStock(Item item=Item::Timber, unsigned amount=1)
{
    auto stock = Stock(town,item);
    auto title = std::format("SHARED STORE   |   {}\nAvailable {}     Reserved {}     Transit {}\nQuantity {}\nOnly explicit transfers use your inventory.",
                             Name(item),stock.available,stock.reserved,stock.inTransit,amount);
    prompt(title,{"Deposit","Withdraw","Next item","Amount","Back"},[=](unsigned i) {
        if (i<=1) exchange(i==0?Direction::Deposit:Direction::Withdraw,item,amount);
        if (i==2) showStock(Item((unsigned(item)+1)%unsigned(Item::Milk)),amount);
        if (i==3) showStock(item,amount==1?5:amount==5?10:amount==10?50:amount==50?100:1);
        if (i==4) manage();
    });
}

void policies()
{
    auto p=town.policy;
    prompt(std::format("STEWARD\nWorkers {}   Auto-sale {}   Hauling {}\nPrice floor {}   Keep {} wheels   Weekly limit {}",
        p.autoWork?"on":"off",p.autoTrade?"on":"off",p.logistics?"on":"off",
        p.minimumPrice,p.cheeseReserve,p.weeklySaleLimit),
        {"Workers","Auto-sale","Hauling","Price +5","Keep +1","Limit +5","Back"},[p](unsigned i) mutable {
            if (i==6) return manage();
            if (i==0) p.autoWork=!p.autoWork;
            if (i==1) p.autoTrade=!p.autoTrade;
            if (i==2) p.logistics=!p.logistics;
            if (i==3) p.minimumPrice=p.minimumPrice>=60?10:p.minimumPrice+5;
            if (i==4) p.cheeseReserve=(p.cheeseReserve+1)%11;
            if (i==5) p.weeklySaleLimit=p.weeklySaleLimit>=30?5:p.weeklySaleLimit+5;
            const auto result = SetPolicy(town, p);
            if (!result) return status(result);
            REX::INFO("[policy] event=updated workers={} sales={} hauling={} min_price={} reserve={} limit={}",
                p.autoWork, p.autoTrade, p.logistics, p.minimumPrice, p.cheeseReserve, p.weeklySaleLimit);
            policies();
        });
}

void market(Quantity amount=1)
{
    const auto q=QuoteSale(town,amount);
    const auto offer = town.visitor.offerId;
    auto title=std::format("WEEKLY MARKET\nStock {} wheels   |   Buyer funds {} gold\n",
        Stock(town,Item::Cheese).available,town.visitor.budget);
    title+=q.error==Error::None?std::format("{} wheels at {} gold   =   {} gold",q.quantity,q.unitPrice,q.gold):
        std::string(ErrorText(q.error));
    prompt(title,{"Accept","Quantity","Decline","Haul cheese","Back"},[=](unsigned i) {
        if (i==0) {
            if (q.error!=Error::None) return notify(std::string(ErrorText(q.error)));
            status(SellCheese(town,q.offer,q.quantity),"Sale recorded.");
        } else if (i==1) market(amount==1?2:amount==2?5:amount==5?10:1);
        else if (i==2) status(DeclineTrade(town,offer),"Offer declined.");
        else if (i==3) status(StartHauling(town,Task::HaulCheese),"Delivery ordered.");
        else manage();
    });
}

void expand()
{
    const auto& cur = GetLevel(town.level);
    if (town.level >= MaxVillageLevel) {
        auto body = std::format("VILLAGE EXPANSION\nLevel {}/{} ({}) — MAX LEVEL\nGrid {}..{}   Max buildings {}   Max workers {}\nLifetime sales {} gold",
            town.level, MaxVillageLevel, cur.name, cur.minCoord, cur.maxCoord, cur.maxBuildings, cur.maxWorkers, town.lifetimeSales);
        prompt(body, {"Back"}, [](unsigned) { manage(); });
        return;
    }
    const auto check = CheckUpgrade(town);
    const auto& next = GetLevel(check.nextLevel);
    auto body = std::format(
        "VILLAGE EXPANSION   |   Lv {}/{} {}\nNext: Lv {} {}   (Grid {}..{}, Max {} bldg, {} workers)\nCost: {} gold (need {})   Workers need: {}   Sales need: {}g\nRequired buildings: {}   |   Status: {}",
        town.level, MaxVillageLevel, cur.name,
        next.level, next.name, next.minCoord, next.maxCoord, next.maxBuildings, next.maxWorkers,
        next.upgradeGold, check.goldNeeded, check.workersNeeded, check.salesNeeded,
        check.buildingsMet ? "OK" : "Incomplete",
        check ? "Ready to expand" : ErrorText(check.error));
    prompt(body, {"Expand", "Sandbox +1", "Back"}, [](unsigned i) {
        if (i == 0) {
            auto r = UpgradeVillage(town, false);
            if (r) REX::INFO("[board] expanded village to level {}", town.level);
            status(r, "Village expanded!");
        } else if (i == 1) {
            auto r = UpgradeVillage(town, true);
            if (r) REX::INFO("[board] sandbox-expanded village to level {}", town.level);
            status(r, "Sandbox level unlocked.");
        } else {
            manage();
        }
    });
}

void reports(bool previous=false)
{
    auto& r=previous?town.previousWeek:town.currentWeek;
    auto body=std::format("{} WEEK   |   {}\nTreasury {}   Sales {}   Wages {}   Missed {}\nMilk {}   Cheese {}   Wheels sold {}\n",
        previous?"PREVIOUS":"THIS",r.week,town.treasury,r.salesGold,r.wagesGold,r.wagesMissed,
        r.produced[size_t(Item::Milk)],r.produced[size_t(Item::Cheese)],r.cheeseSold);
    for (auto item : {Item::Timber,Item::Stone,Item::Wheat,Item::Salt,Item::Milk,Item::Cheese}) {
        auto st=Stock(town,item);
        body+=std::format("{} {} (+{} reserved)   ",Name(item),st.available,st.reserved);
    }
    prompt(body,{previous?"Current":"Previous","Policies","Expand","Back"},[=](unsigned i) {
        if (!i) reports(!previous); else if (i==1) policies(); else if (i==2) expand(); else manage();
    });
}

void assignWorksite(Worker worker, unsigned index = 0)
{
    std::vector<Id> sites{0};
    for (const auto& site : town.buildings)
        if (CanAssignWorksite(site, worker.role)) sites.push_back(site.id);
    const Id selected = sites[index % sites.size()];
    const auto site = std::ranges::find(town.buildings, selected, &Building::id);
    auto description = selected && site != town.buildings.end()
        ? std::format("{} #{}", GetBlueprint(site->placement.blueprint).name, selected)
        : std::string("Any eligible site");
    prompt(std::format("ASSIGN WORKSITE\n{} | {}", Name(worker.role), description),
        {"Assign", "Next", "Cancel"}, [=](unsigned button) {
            if (button == 1) return assignWorksite(worker, index + 1);
            if (button == 0)
                status(AssignWorker(town, worker.id, worker.home, worker.role, selected, worker.shiftStart),
                       "Worksite assigned.");
        });
}

void recruitCutscene(unsigned candidate = 0, unsigned houseIndex = 0, std::optional<Role> roleOverride = std::nullopt)
{
    std::vector<Id> houses;
    for (const auto& b : town.buildings) {
        if (b.id && b.stage == Stage::Complete && b.placement.blueprint == Blueprint::House) {
            houses.push_back(b.id);
        }
    }
    const auto c = GetCandidate(town, candidate);
    const Role chosenRole = roleOverride.value_or(c.role);
    const Id selectedHome = houses.empty() ? 0 : houses[houseIndex % houses.size()];
    showApplicantPreview(c);

    std::string homeText = selectedHome
        ? std::format("House #{}", selectedHome)
        : std::string("None (build a Villager house first)");
    auto body = std::format(
        "SETTLER SEEKING HOME  ({}/{})\n{}   |   {}\n{}\n\nSpecialty: {} (Skill {})   |   Craft {}   Combat {}   Farm {}\nAssigned Job: {}   |   Home: {}   |   Wage: {}g/day",
        candidate + 1, CandidateCount, c.name, c.portraitLabel, c.pitch,
        Name(c.role), c.skill, c.craftStat, c.combatStat, c.farmStat,
        Name(chosenRole), homeText, DailyWage);

    prompt(body, {"Recruit", "Next settler", "Change job", "Change house", "Back"}, [=](unsigned i) {
        if (i == 0) {
            clearApplicantPreview();
            if (!selectedHome) {
                return notify("Build and finish a Villager house first to house this settler.");
            }
            status(Recruit(town, candidate, selectedHome, chosenRole), "New resident welcomed to Birchwater!");
        } else if (i == 1) {
            recruitCutscene((candidate + 1) % CandidateCount, houseIndex, std::nullopt);
        } else if (i == 2) {
            recruitCutscene(candidate, houseIndex, Role((unsigned(chosenRole) + 1) % unsigned(Role::Count)));
        } else if (i == 3) {
            recruitCutscene(candidate, houses.empty() ? 0 : (houseIndex + 1) % static_cast<unsigned>(houses.size()), chosenRole);
        } else {
            clearApplicantPreview();
            manage();
        }
    });
}

void roster(Id home=0, unsigned candidate=0, Role role=Role::Builder, unsigned index=0)
{
    if (home) {
        unsigned houseIdx = 0;
        unsigned seen = 0;
        for (const auto& b : town.buildings) {
            if (b.id && b.stage == Stage::Complete && b.placement.blueprint == Blueprint::House) {
                if (b.id == home) houseIdx = seen;
                ++seen;
            }
        }
        return recruitCutscene(candidate, houseIdx, std::nullopt);
    }
    std::vector<Worker> workers;
    for (auto w:town.workers) if (w.id) workers.push_back(w);
    if (workers.empty()) {
        return recruitCutscene(0, 0, std::nullopt);
    }
    auto w=workers[index%workers.size()];
    auto c=GetCandidate(town,w.candidate);
    prompt(std::format("RESIDENTS  {}/{}\n{} ({})   |   {}   Needs {}\nHome #{}   Bed {}   Shift {:02}:00   Owed {}\nWorksite {}",
        index%workers.size()+1,workers.size(),c.name,c.portraitLabel,Name(w.role),w.needs,w.home,w.bed+1,w.shiftStart,w.arrears,
        w.worksite ? std::format("#{}", w.worksite) : "Any eligible site"),
        {"Recruit new","Next","Change job","Shift +4","Rehouse","Dismiss","Worksite","Back"},[=](unsigned i) {
            if (i==0) return recruitCutscene(0, 0, std::nullopt);
            if (i==1) return roster(0,0,role,index+1);
            if (i==2) status(AssignWorker(town,w.id,w.home,Role((unsigned(w.role)+1)%unsigned(Role::Count)),0,w.shiftStart));
            if (i==3) status(AssignWorker(town,w.id,w.home,w.role,w.worksite,(w.shiftStart+4)%24));
            if (i==4) {
                for (auto& b:town.buildings) if (b.id && b.id!=w.home && b.placement.blueprint==Blueprint::House &&
                    AssignWorker(town,w.id,b.id,w.role,w.worksite,w.shiftStart)) {
                    REX::INFO("[resident] event=rehoused worker={} from={} to={}", w.id, w.home, b.id);
                    return notify("Resident moved.");
                }
                notify("No free bed in another house.");
            }
            if (i==5) prompt("Release this worker from the roster?",{"Dismiss","Cancel"},[=](unsigned j) {
                if (!j) status(DismissWorker(town,w.id),"Employment ended.");
            });
            if (i==6) assignWorksite(w);
            if (i==7) manage();
        });
}

void manageBlacksmith(Id id)
{
    auto it = std::ranges::find(town.buildings, id, &Building::id);
    if (it == town.buildings.end()) return manage();
    const auto& b = *it;
    const auto& cur = GetBuildingTier(Blueprint::Blacksmith, b.tier);
    std::string ownerName = "Unassigned (assign a Blacksmith worker)";
    if (b.ownerWorkerId) {
        auto wit = std::ranges::find(town.workers, b.ownerWorkerId, &Worker::id);
        if (wit != town.workers.end()) ownerName = GetCandidate(town, wit->candidate).name;
    }
    std::string nextInfo = "MAX TIER REACHED";
    if (b.tier < MaxBuildingTier) {
        const auto& nxt = GetBuildingTier(Blueprint::Blacksmith, static_cast<std::uint8_t>(b.tier + 1));
        nextInfo = std::format("Next Lv {}: {} ({}g, {}T, {}S -> {}g/day)",
            nxt.tier, nxt.title, nxt.upgradeGold, nxt.upgradeCost.timber, nxt.upgradeCost.stone, nxt.dailyIncome);
    }
    auto body = std::format(
        "BLACKSMITH #{}  |  Lv {}/{} {}\nOwner: {}\nWares: {}\nIncome: {}g/day   |   Lifetime earned: {}g\n{}",
        b.id, b.tier, MaxBuildingTier, cur.title, ownerName, cur.wares, cur.dailyIncome, b.lifetimeRevenue, nextInfo);
    prompt(body, {"Upgrade Lv +1", "Assign owner", "Back"}, [id](unsigned i) {
        if (i == 0) {
            auto r = UpgradeBuilding(town, id);
            if (r) {
                REX::INFO("[build] event=building_upgraded id={} tier={}", id, r.amount);
                syncWorld();
            }
            status(r, "Blacksmith upgraded!");
        } else if (i == 1) {
            for (const auto& w : town.workers) {
                if (w.id && w.role == Role::Blacksmith) {
                    auto r = AssignWorker(town, w.id, w.home, Role::Blacksmith, id, w.shiftStart);
                    if (r) REX::INFO("[build] event=owner_assigned id={} worker={}", id, w.id);
                    return status(r, "Blacksmith owner assigned!");
                }
            }
            notify("Recruit a worker with role Blacksmith first (Workers -> Recruit).");
        } else {
            manage();
        }
    });
}

void work(Building b)
{
    auto task=[id=b.id](Task t){status(StartManualWork(town,t,id),"Work started. Return to the board to cancel.");};
    if (b.stage!=Stage::Complete) {
        prompt(std::format("UNDER CONSTRUCTION #{}\n{}  |  Stage: {}\nWorkers hammer automatically, or help build right now.",
            b.id, GetBlueprint(b.placement.blueprint).name, Name(b.stage)),
            {"Help build (+1)", "Queue work-hour", "Back"}, [id=b.id, task](unsigned i) {
                if (i == 0) {
                    auto r = HelpBuild(town, id);
                    if (r) syncWorld();
                    status(r, "Construction advanced!");
                } else if (i == 1) {
                    task(Task::Construct);
                } else {
                    manage();
                }
            });
        return;
    }
    switch (b.placement.blueprint) {
    case Blueprint::Blacksmith: manageBlacksmith(b.id); break;
    case Blueprint::House: roster(b.id); break;
    case Blueprint::Field: task(b.harvestHour?Task::Harvest:Task::Plant); break;
    case Blueprint::CowPen:
        prompt(std::format("CATTLE   |   {} gold per cow",CowPrice),{"Buy cow","Feed","Milk","Retire","Close"},[=](unsigned i){
            if (!i) status(AcquireCow(town,b.id));
            if (i==1) task(Task::Care);
            if (i==2) task(Task::Milk);
            if (i==3) prompt("Retire one cow from this pen?",{"Retire","Keep"},[=](unsigned j) {
                if (!j) status(RetireCow(town,b.id),"Cow retired.");
            });
        }); break;
    case Blueprint::Dairy:
        prompt("DAIRY   |   Three milk and one salt per batch",{"Make cheese","Bring milk","Dispatch cheese","Cancel batch","Back"},[=](unsigned i) {
            if (!i) task(Task::ProcessDairy);
            if (i==1) status(StartHauling(town,Task::HaulMilk),"Milk delivery ordered.");
            if (i==2) status(StartHauling(town,Task::HaulCheese),"Cheese delivery ordered.");
            if (i==3) status(CancelDairyBatch(town,b.id));
            if (i==4) manage();
        }); break;
    case Blueprint::Market: market(); break;
    case Blueprint::Warehouse: showStock(); break;
    case Blueprint::Mansion: case Blueprint::Cottage: case Blueprint::GuestCottage: case Blueprint::Estate:
        privateResidence(b.id); break;
    default: notify("No work at this site.");
    }
}

void sites(unsigned index=0)
{
    std::vector<Building> list;
    for (const auto& b:town.buildings) if (b.id) list.push_back(b);
    if (list.empty()) return notify("Choose Plan to place your first building.");
    auto b=list[index%list.size()];
    auto p=b.placement;
    bool complete=b.stage==Stage::Complete;
    prompt(std::format("SITE {}/{}   |   {} #{}\n{}   Tile {},{}   Priority {}\n{}",
        index%list.size()+1,list.size(),GetBlueprint(p.blueprint).name,b.id,Name(b.stage),p.x,p.y,b.priority,
        b.harvestHour?std::format("Harvest due at hour {}",b.harvestHour):""),
        {complete?"Use site":"Build","Next","Priority","Move",complete?"Demolish":"Cancel order","Back"},[=](unsigned i){
            if (!i) work(b);
            if (i==1) sites(index+1);
            if (i==2) status(SetPriority(town,b.id,(b.priority+1)%4));
            if (i==3) startDraft(b.id);
            if (i==4) prompt("Remove this site? Only eligible material is returned.",{"Remove","Keep"},[=](unsigned j) {
                if (j || !canEditSite(b.id)) return;
                status(complete?DemolishBuilding(town,b.id):CancelConstruction(town,b.id));
            });
            if (i==5) manage();
        });
}
}

void prompt(std::string body, std::vector<std::string> options, Callback action)
{
    if (dialog || options.empty() || options.size()>9) return;
    buttonCount=static_cast<unsigned>(options.size());
    ++requestNo;
    choice=std::move(action);
    dialog=true;
    shownAt = std::chrono::steady_clock::now();
    bool shown=false;
    auto select=[&]<size_t N>(std::integral_constant<size_t,N>) {
        if (N == buttonCount) shown=box(body.c_str(),options,std::make_index_sequence<N>{});
    };
    [&]<size_t... I>(std::index_sequence<I...>){(select(std::integral_constant<size_t,I+1>{}),...);}
        (std::make_index_sequence<9>{});
    if (!shown) {
        REX::WARN("[board] MessageBoxMenu::Create failed ({} options)", options.size());
        choice={};
        dialog=false;
        stopDraft();
        notify("Village menu unavailable.");
    }
}

void resetBoard()
{
    choice = {};
    dialog = false;
    clearApplicantPreview();
}

void pollBoard()
{
    if (!dialog || std::chrono::steady_clock::now() - shownAt < std::chrono::seconds(2)) return;
    auto ui = RE::UI::GetSingleton();
    if (ui && ui->IsMenuOpen(RE::MessageBoxMenu::MENU_NAME)) return;
    REX::WARN("[board] event=dialog_closed_without_callback request={}", requestNo);
    ++requestNo;
    resetBoard();
    afterClose = {};
    stopDraft();
}

void openStorage()
{
    if (!safe() || !atVale()) return;
    if (!town.claimed) return manage();
    showStock();
}

void manage()
{
    if (!safe()) return;
    if (!atVale()) {
        prompt("BIRCHWATER VALE\n"+(town.claimed?GetSummary(town):std::string("Visit the valley to claim a homestead.")),
            {"Travel","Report","Close"},[](unsigned i){ if (!i) travel(); if (i==1) reports(); });
        return;
    }
    if (!town.claimed) {
        prompt(std::format("BIRCHWATER VALE\nPurchase a deed for {} gold or start with sandbox supplies.",DeedPrice),
            {"Buy deed","Sandbox grant","Return","Close"},[](unsigned i) {
                if (!i) exchange(Direction::Deposit,Item::Gold,DeedPrice,true);
                if (i==1) status(ClaimStarter(town,"Birchwater"),"Settlement established.");
                if (i==2) travel();
            });
        return;
    }
    const bool working = town.manual.target != 0;
    prompt("BIRCHWATER   |   "+std::to_string(town.treasury)+" gold\n"+GetSummary(town),
        {"Workshop Build","Sites","Store","Workers","Market","Report",working?"Stop work":"Expand","Return","Close"},[working](unsigned i) {
            if (!atVale()) return;
            switch(i) {
            case 0: startDraft(); break;
            case 1: sites(); break;
            case 2: showStock(); break;
            case 3: roster(); break;
            case 4: market(); break;
            case 5: reports(); break;
            case 6: if (working) status(CancelManualWork(town)); else expand(); break;
            case 7: travel(); break;
            }
        });
}
}
