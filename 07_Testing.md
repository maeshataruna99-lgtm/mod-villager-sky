# 07 — Test, compatibility, QA and release plan

## 1. Test layers
- Pure native tests (planned): deterministic clock, transactions, scheduler, capacity, recipes, events, migrations with fake engine adapter. CTest or chosen unit runner pinned; test without actual game.
- Integration in Skyrim: CK content, Papyrus compile, DLL boot, game-time, actor AI, collision, outfit/face, animation, container/gold, save/load and console diagnostic. No artificial claim of game test from cloud.
- Smoke: after each build, load clean dedicated world, claim plot, perform current vertical slice, save/reload, exit.
- Regression: use clean/new and pre-existing save outside major scene; compare SKSE/Papyrus/plugin logs. Test private save backups and repeatable instructions.

## 2. Named acceptance test cases
| ID | Setup/procedure | Expected |
|---|---|---|
| T01 boot | launch clean profile correct runtime; start/load; test unsupported version via guard fixture/controlled setup | clear log/version, no invalid hook/init; safe warning |
| T02 land | obtain deed twice, travel from/to road and map marker, attempt outside bounds | one ownership, accessible, invalid rejected |
| T03 preview | create/cancel 20 previews, invalid overlap, place and reload | no preview leftovers, no material spend until commit, valid transform |
| T04 construction | reserve inputs, cancel early, complete staged work manual then NPC, interrupt combat/load | conservation; progress once; control restored; no double salvage |
| T05 NPC | generate seeded vanilla-template applicants, hire, assign/dismiss, move role/bed, worker absent/ill/dead | persist original identity/appearance, correct contract and bed max; no custom actor scripts or duplicate refs |
| T06 followers | guest slot allow/deny, active follow/suspend/return upon dismiss, run relevant framework quest | only tested follower residence adapters supported; no staff assignment; restores mod-owned changes, no quest interference |
| T07 home | sleep in assigned bed, store items, edit furnishings, reload, private container scan | private goods untouched; doors/bed reachable; no reset |
| T08 crops/animal | seed/harvest, no water/feed, attempt repeated milking in day, wait | growth/health rules, daily cap, no free output |
| T09 dairy recipe | reserve 3 milk, process, age, cancel, station paused | batch once, no input loss unless rule, global output once; station can pause but storage never full |
| T10 haul | raw to finished store route, stuck actor, retry/cancel, reorder priority | stock conserved; reserved/in-transit/delivered mutually consistent |
| T11 market | customer quote, low cash, reserve local food, decline/auto trade, revisit same week | one event/week, sale only affordable, correct gold and demand |
| T12 finances | wage, deposit/withdraw, bankrupt, reload during transaction | ledger reconciled, no unauthorized purse withdrawal |
| T13 needs | no bed/food/wage then restore; sandbox toggle | happiness/work impact and warning, recovery, no forced punishment when disabled |
| T14 security | enable/disable raid, onsite/offsite, repair | limited damage/records, cleanup, no permanent global hostility |
| T15 tier | reach threshold, lose service/reputation, unlock parcel | explained requirements, no double rewards |
| T16 automation | pause/resume, prioritize jobs, steward absent, change stock policy | no job bypass, report states/blocked reasons |
| T17 events | seed scenario, respond/ignore, reload/expired | deterministic unique event, effect once |
| T18 time | 1/7/30/365 days wait/fast travel; same seed with and without loaded cell | identical logical result where same actions; bounded catch-up/resume |
| T19 save | 20 load loops; save during build/pending transfer/trade; missing/old/new schema test | no duplicates, correct migration or read-only error |
| T20 authored environment | walk/inspect natural river/forest/flora & grid, place decor, unload/load, protected tiles | terrain/water unchanged, no blocked routes or edits; decor remains |
| T21 nav | 30 worker trips to bed, station, market/door; reposition/demolish | reach route or safe blocked state, no teleport workaround of arbitrary NPC |
| T22 animation | all allowed idles, cancel / load / combat / interaction, repeated actions | restore controls, no stuck actors or props, credit once |
| T23 compatibility | xEdit diff + test matrix, no unsupported masters, no quest baseline edits | no unintended overrides; documented patches |
| T24 perf | 0/4/12 active workers, 50/250 objects, offsite long jump, 30 min scripted session | compare NFR-04 targets, record hardware & logs, lower caps if fails |
| T25 release | unpack test installation in clean profile; plugin/DLL/config load; file audit | no official assets redistributed, instructions accurate; no dev data |
| T26 scale | add second settlement with transfer, save/load/time jump | isolated stocks/owners/IDs, one shipment, bounded active actors |
| T27 demolition | remove occupied building, shared storage access point or active station | block until safe, reassign residents/jobs; global pool persists after access marker removal; salvage once |
| T28 integration failure | remove optional framework in disposable profile (not normal uninstall), missing optional form | safe fallback disabled adapter; no silent reset or arbitrary replacement |
| T29 family | tested spouse/children home route and sleep, original home quest behavior | no quest break, private storage safe, no job assignments to children |
| T30 asset | inspect plugin manifest and every accepted object/idle; include generic worker face | only official asset references, no missing texture/dark face; license check |
| T31 paused build mode | 20 entry/exit/cancel/confirm, rotate/pan/zoom; wait in draft, menu interrupt, combat/scene denied; capture before/after clock/AI/perspective | pause works, no game/production progress, controls and camera restored; actual build commit resumes only after revalidation |
| T32 NPC visibility | generic workers, visitor, active follower, actor already hidden, cancel/error/menu/load | render-only hide all in view, prior visibility restored; no disable/deletes/quest interference, no hidden actors stranded |
| T33 grid blueprint | 2×2 house, 4×4 chapel, 6×6 mansion; rotate rectangular, prohibited tile, occupied tile, road/door clearance, material choice | grid occupancy and cost accurate, path clearance works, protected nature unchanged |
| T34 global pool | deposit once from player, use two storage access markers, empty player's inventory, plan/undo/cancel then commit, very large safe qty | same ledger both markers, no gameplay capacity, no build-time player inventory read, no debit while paused, commit once, safe overflow checks |
| T35 villager housing | assign two workers to 2×2 small house, try third, move/dismiss/upgrade/demolish | cap 2, distinct validated beds, slot release, no occupancy loss or duplicate actor |
| T36 follower upgrade | 0/2/4/8 proposed slots with actual templates; assign extra guest, adventure, dismiss/return, downgrade, release | cap & actual bed enforced, active follower remains active, unassign safe, unsupported adapter denied |

## 3. Compatibility matrix (planned)
| Profile | Contents | Checks |
|---|---|---|
| A | official masters + SKSE + native prerequisites only | baseline all MVP tests |
| B | A + official Survival/CC if installed | time/food/needs optional, dependency not forced |
| C | A + common flora/landscape/town overhauls chosen by user | location/navmesh conflict; dedicated worldspace fallback |
| D | A + active follower framework/custom follower | adapter E14/T06; unsupported actors denied |
| E | A + animation replacer/behavior mods | interrupt, furniture entry/exit, no new animation dependency; disable unsupported idle |
| F | A + economic/merchant mod and inventory mod chosen by user | local treasury/quotes do not modify global vendor state |
| G | A + SkyUI/MCM if version-compatible | optional settings, baseline menu still works |
| H | A + family/home mod | optional integration; allow user home independent of family |

Record exact mod versions, load order, game/runtime, CK/SKSE/library version, save ID, FPS metrics and outcome. Don't claim blanket compatibility with every NPC or mod collection. Native dependency minimum and supported runtime explicitly documented.

## 4. Performance experiment
- Compare dedicated empty world and equivalent populated plots using same hardware/settings/weather, 3 captures each ~60s, record median/p95 frametime, stutters, Papyrus latency, plugin tick time and save size.
- Project initial soft caps 12 visible workers, ~250 active placed refs, 32 logical residents per settlement; test 4/12 actors and 50/250 refs. Size/city/multiple settlements scale by test only. Count owned refs correctly and avoid per-NPC polling. More background logical residents not necessarily materialized simultaneously.
- Offsite daily/week processing use budgeted chunk, yield; measure max main-thread duration, catch-up total elapsed and error counts. User can see catch-up pending. Save growth expected for more distinct buildings, but repeated same layout should not monotonically leak; compare 20 build+demolish and save/load cycles after warm baseline. Set thresholds from actual baseline; require no unbounded growth.
- Fail if reproducible crashes, inventory/gold loss, player control lock, permanently trapped actors, broken quests, corruption or unbounded reference growth even if FPS acceptable.

## 5. Definition of done
For each completed task: source/records reviewed, compile/pure tests as applicable, CK/xEdit references validated, manual regression in actual runtime, evidence/logs recorded, no unexpected overrides, docs/backlog updated. For milestone: all dependent tasks passed or explicitly deferred, end-to-end vertical slice works on new/existing save, no blocker severity bugs. P0 blockers stop native feature rollout. E16/E17 pause/hide must be tested or user-approved fallback explicitly documented. For release: packaging audit, license notice, installation/update/recovery instructions, supported version & known limitations, save backup/uninstall warning, tested compatibility list, changelog. Archive should include only own ESP/ESM/PEX/DLL/config/docs and approved source, no vanilla assets/settings/savegame. No release until E01 and applicable mandatory gates pass; limited prototype labeled accordingly.
