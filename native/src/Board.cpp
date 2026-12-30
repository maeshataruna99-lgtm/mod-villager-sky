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
    prompt(body,{previous?"Current":"Previous","Policies","Back"},[=](unsigned i) {
        if (!i) reports(!previous); else if (i==1) policies(); else manage();
    });
}

void roster(Id home=0, unsigned candidate=0, Role role=Role::Builder, unsigned index=0)
{
    if (home) {
        auto c=GetCandidate(town,candidate);
        prompt(std::format("APPLICANT {} of {}\n{}    Skill {}\nHouse #{}   Job {}   Wage {} / day",
            candidate+1,CandidateCount,c.name,c.skill,home,Name(role),DailyWage),
            {"Recruit","Next person","Change job","Back"},[=](unsigned i) {
                if (i==0) status(Recruit(town,candidate,home,role),"New resident hired.");
                if (i==1) roster(home,(candidate+1)%CandidateCount,role);
                if (i==2) roster(home,candidate,Role((unsigned(role)+1)%unsigned(Role::Count)));
                if (i==3) manage();
            });
        return;
    }
    std::vector<Worker> workers;
    for (auto w:town.workers) if (w.id) workers.push_back(w);
    if (workers.empty()) return notify("Recruit through a completed villager house.");
    auto w=workers[index%workers.size()];
    auto c=GetCandidate(town,w.candidate);
    prompt(std::format("RESIDENTS  {}/{}\n{}   {}    Needs {}\nHome #{}   Bed {}   Shift {:02}:00   Owed {}",
        index%workers.size()+1,workers.size(),c.name,Name(w.role),w.needs,w.home,w.bed+1,w.shiftStart,w.arrears),
        {"Next","Change job","Shift +4","Rehouse","Dismiss","Back"},[=](unsigned i) {
            if (!i) return roster(0,0,role,index+1);
            if (i==1) status(AssignWorker(town,w.id,w.home,Role((unsigned(w.role)+1)%unsigned(Role::Count)),0,w.shiftStart));
            if (i==2) status(AssignWorker(town,w.id,w.home,w.role,w.worksite,(w.shiftStart+4)%24));
            if (i==3) {
                for (auto& b:town.buildings) if (b.id && b.id!=w.home && b.placement.blueprint==Blueprint::House &&
                    AssignWorker(town,w.id,b.id,w.role,w.worksite,w.shiftStart)) {
                    REX::INFO("[resident] event=rehoused worker={} from={} to={}", w.id, w.home, b.id);
                    return notify("Resident moved.");
                }
                notify("No free bed in another house.");
            }
            if (i==4) prompt("Release this worker from the roster?",{"Dismiss","Cancel"},[=](unsigned j) {
                if (!j) status(DismissWorker(town,w.id),"Employment ended.");
            });
            if (i==5) manage();
        });
}

void work(Building b)
{
    auto task=[id=b.id](Task t){status(StartManualWork(town,t,id),"Work started. Return to the board to cancel.");};
    if (b.stage!=Stage::Complete) return task(Task::Construct);
    switch (b.placement.blueprint) {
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
        status(SetPlayerHome(town,b.id),"Private home selected."); break;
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
    prompt("BIRCHWATER   |   "+std::to_string(town.treasury)+" gold\n"+GetSummary(town),
        {"Plan","Sites","Store","Workers","Market","Report","Stop work","Return","Close"},[](unsigned i) {
            if (!atVale()) return;
            switch(i) {
            case 0: startDraft(); break;
            case 1: sites(); break;
            case 2: showStock(); break;
            case 3: roster(); break;
            case 4: market(); break;
            case 5: reports(); break;
            case 6: status(CancelManualWork(town)); break;
            case 7: travel(); break;
            }
        });
}
}
