# 05 — Farming, factory, logistics and market design
Numerical values are proposed balance knobs, not vanilla game recipes or measured engine capabilities. Quantities integer. Game-hours (gh); each staff shift default 8 gh/day, schedule configurable. Batch progress may span days. Use official item forms only where verified; otherwise virtual item SKU (not a distributed new asset). A new item record reusing official art is optional after CK/audit.

## 1. Example cheese chain (MVP vertical slice)
| Stage | Facility | Staff/tools | Input | Output / work | Constraints |
|---|---|---|---|---|---|
| Animal care | cattle pen, trough, sheltered stable | herder; bucket/food prop | 2 feed + 1 water credit per cow/day | care status; healthy cow milk eligibility | water credit abstract, no liquid simulation |
| Milk collection | pen collection marker | herder or player | 1 eligible cow cycle/day | 3 milk units / 1 gh | cap per cow/day, no spam; milk virtual if missing official form |
| Transport | pen→raw warehouse | hauler or player | 3 milk reserved | stock delivered / 0.5 gh | global pool identity, ETA |
| Processing | dairy room (table + cooking work marker) | dairy artisan/player, cookware | 3 milk + 1 salt (if official ingredient) | 1 fresh cheese batch / 2 gh | if salt not used in approved catalog, virtual culture credit; no fake official recipe |
| Aging | shelf/cellar | no permanent worker; inspection optional | 1 fresh batch | 1 aged cheese wheel / 24 gh | virtual temperature/aging, global stock/order record |
| Distribution | finished warehouse→market | hauler/merchant | 1 wheel | sale only if contract | finite demand, actual item transfer vs virtual stock conversion |
| Manual purchase/sale | stall/board | player | quote + stock/merchant cash | gold transaction | accept/decline; same ledger |
    
Work hours reflect work and elapsed-time distinction. A dairy artisan can process 4 batches per 8gh shift when resources/station throughput allow; aging timer is elapsed game time and does not occupy worker. No doubling due to multiple visitors. Quality (standard/premium virtual grade) optional; initially one vanilla cheese form to avoid custom visual items. Use milk that is imported instead of owned cow as alternate supply.

## 2. Broader industries (Core/Later, not all MVP)
Each facility assembled with vanilla asset catalog; staff and outputs require station/stock/route. Units and recipes sample.
| ID | Industry | Facilities | Input → output (logical batch) | Staff/work | Asset-safe approximation |
|---|---|---|---|---|---|
| R01 | Crop farming | field/planting marker, food storage | 1 seed + moisture credit → 3 wheat (growth ~72gh) | farmer plant 1gh/harvest 1gh | vanilla mature plants; virtual stages |
| R02 | Dairy | pen, raw store, dairy area, aging cellar | 3 milk + culture/salt → cheese; alt butter virtual if no item | herder/artisan 1+2gh, age24gh | cheese art from game |
| R03 | Bakery | field, mill, flour store, cooking oven area | 2 wheat → 2 flour (2gh) → 1 bread batch (1gh + water credit) | miller, baker | mill/cooking furniture if verified |
| R04 | Brewery | grain store, brewery table, barrels | 3 grain + water → ale batch (2gh + 24gh fermentation) | brewer | virtual fermentation |
| R05 | Meadery | honey supply, barrel store, station | 2 honey + water → mead batch (2gh + 48gh) | brewer | apiary only if official art available; import honey |
| R06 | Lumber | designated tree/log source, sawmill, drying/storage | 1 log → 2 sawn logs/planks logical (2gh) | lumberjack/carpenter | use Hearthfire verified sawn log/materials or virtual; no new tree mesh |
| R07 | Mining | authorized vein node or import, ore store | timed vein cycle → 2 ore (2gh) | miner/pickaxe | resource replenishment via mod nodes, not alter vanilla mines |
| R08 | Smelting/smithing | smelter, forge, workbench, store | approved ore → ingot → tools/weapons/armor (2gh each) | smith | verify official recipes & materials, not rebalance global COBJ |
| R09 | Textile | storage, work table, tailoring area | fiber/wool virtual or imported → cloth logical → clothing (2+2gh) | tailor | no sheep/loom custom; furniture/representative idle |
| R10 | Leather | hunting/herding source, tanning rack | hide → leather/strips → equipment (2gh phases) | tanner/smith | approved vanilla ingredients/gear |
| R11 | Alchemy | cultivated/imported herbs, lab | approved ingredients → curated potion (1gh) | alchemist | recipe catalog, no duplicate perk outputs |
| R12 | Fishing | eligible water node, processing station | fishing quota → fish → preserved fish logical / food (2+1gh) | fisher/cook | no mandatory CC fishing; node interaction |
| R13 | Jewelry | forge, ore/gem storage | ingot + gem → ring/necklace (2gh) | jeweler | vanilla form output |
| R14 | Paper/books | wood import, prep/work table | wood → pulp/paper virtual → generic custom record reusing vanilla paper/book model or stock (2+2gh) | scribe | no reproduction of book content; label virtual if art unsuitable |
| R15 | Construction | material yard, sawmill, forge | 2 wood + fittings → building components; stone/iron from approved forms | builders/carpenter | use vanilla materials where available |
| R16 | Animal products | chicken/goat/cattle pens, processing/storage | feed/water → egg/milk (daily), hide/meat on authorized harvest | herder | no visual aging/new species; animal care gate |

Recipes not blindly mapping arbitrary CK objects. Audit all input forms, output form, skill tag, station, hours, stack & capacity, required DLC. New virtual products must display as ledger entries, not misleading player-inventory icons. Each batch consumes input once when committed, tool requirement not consumed unless chosen; failure releases remaining input and may apply explicit loss from started work. Expanding output to physical items checks asset & inventory capacity.

## 3. Farming and livestock rules
- Soil fertility 0–100, moisture 0–100, season/weather multiplier bounded; initial simplified fixed fertility with logical watering. No hard dependency on calendar mod. Seed credit purchased/imported; real vanilla seed forms only when known. Show harvest ETA. Fertilizer/pests optional after core.
- Animal daily care: feed, water, pen capacity, health; no product if care missing, cap output/day. Animal reproduction time and age optional; no spam spawning. Do not treat animal cruelty as required gameplay; default allow retire/sell and occasional low-risk illness, no automatic mass death.
- Resource nodes owned by mod replenish by cooldown; never reset vanilla containers/veins or remove external tree/land.

## 4. Unlimited global resource pool and throughput
All warehouse storage access markers point to the same settlement resource pool, no gameplay stack/slot/weight cap. Player deposits/withdraws explicitly outside Build Mode; the blueprint reads only pool available/reserved stock, not the player's inventory. Separate private storage. Logical amounts use bounded safe integers and batched serialization (engine limits, not gameplay storage cap). No duplicate physical inventory. Station throughput, staff shift, animal pen, aging slots and transport travel time may still be limited; output assigned to pool when complete. Transporters have trip CarryLimit e.g. 10 units/trip; a market route takes 1–2 gh; adjacent same building can handoff. In-transit reserved quantity not available twice; station usage can pause for logistical/material shortages but not global pool full. Route blockers report reason. On loaded cell, carrying visual is representation, never extra stock credit. Shared pool per settlement; later inter-settlement transfer explicit to avoid duplicating ownership.

## 5. Economy sample
Initial example balance (not final): 2000 gold treasury, 1 worker wage 20 gold/day, 1 cow upkeep 5 gold/day, cheese base price 35 gold/unit, weekly demand 10, material/transport charges from explicit inputs. At maximum 7 cheese wheels/week per healthy cow before storage/aging/loss, gross 245 gold, wage 140 + cow upkeep 35 leaves 70 before taxes/inputs/transport/construction. This intentionally requires investment and scaling; tune margin after playtest. Price bracket 0.7–1.4× base; reputation/cash/budget/demand constrain sale. Avoid price arbitrage: total output sale can be lower than imported input cost, never salvage creates net material.
- Daily wage paid if worker contract active (whether idle based on contract terms), track missed payment; reserve food before commercial sales by policy.
- Player may deposit or withdraw explicitly; private inventory/gold never used automatically.
- Bulk contract reserves stock; partial fulfillment and expiry clear in UI, penalty bounded. Seed visitor/cash/order per week, one result per contract.
- Quality optional stat multiplier 0.8–1.2; no dynamic base form global mutation. Keep vanilla item value distinct from settlement quotes.
