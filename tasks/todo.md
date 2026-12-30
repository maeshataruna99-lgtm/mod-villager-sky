# Implementation task checklist v1.1

109 planned tasks; old IDs preserved while new tasks were inserted based on dependencies. S/M scope, areas proposed, no code completed. Removed dynamic terraforming and dynamic water research; all P7 tasks now focus on stable experience. Native camera/pause/hide/appearance gate failure requires documented owner-approved fallback, not silent feature claims.

## P0 — Feasibility & proof (17 tasks)

### VF001 — Lock target runtime profile
- [ ] Acceptance: Record exe, SKSE, masters, store, baseline version and backup save.
- [ ] Verify: Inspect file versions and SKSE log; T01 (compile/build and focused tests where applicable).
- Features: G16 | Depends on: — | Area: docs/runtime | Scope: S

### VF002 — Inventory authoring tools and dependency licenses
- [ ] Acceptance: CK, xEdit, Papyrus and MSVC build dependencies listed with versions; candidate fork license reviewed.
- [ ] Verify: Open CK/xEdit on disposable profile; S1–S7 (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF001 | Area: docs/toolchain | Scope: S

### VF003 — Native bootstrap smoke E01
- [ ] Acceptance: Pin a 1.7-compatible fork commit only when DLL builds/loads and unsupported runtime refuses.
- [ ] Verify: E01 / T01; startup log and build output (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF002 | Area: native/load | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF004 — Compare authored natural valley and worldspace E05
- [ ] Acceptance: Choose CK plot with fixed river/forest/flora, flat grid parcels, protected nature, safe travel and no major quest overlap.
- [ ] Verify: E05 / T02; xEdit diff (compile/build and focused tests where applicable).
- Features: G01,G07 | Depends on: VF002 | Area: CK/world | Scope: M

### VF005 — Catalog starter assets
- [ ] Acceptance: Verified form keys, bounds, categories and allowed transforms for initial prefabs/stations.
- [ ] Verify: T30; CK local asset checklist (compile/build and focused tests where applicable).
- Features: G02 | Depends on: VF002,VF004 | Area: content/catalog | Scope: M

### VF006 — Place/ref persistence spike E02
- [ ] Acceptance: 20 placements/cancels and reloads preserve transforms without orphan preview.
- [ ] Verify: E02 / T03,T19; fallback fixed pads if fail (compile/build and focused tests where applicable).
- Features: G02,G16 | Depends on: VF003,VF005 | Area: native/placement | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF007 — NPC access spike E03
- [ ] Acceptance: 30 trips to bed/station with placed object; safe blocked route or authored pad fallback.
- [ ] Verify: E03 / T21; CK nav audit (compile/build and focused tests where applicable).
- Features: G02,G04 | Depends on: VF004,VF006 | Area: CK/nav | Scope: M

### VF008 — Vanilla animation spike E04
- [ ] Acceptance: Select safe hammer/chop/cook idles, cancel or combat restores controls.
- [ ] Verify: E04 / T22 (compile/build and focused tests where applicable).
- Features: G03 | Depends on: VF005 | Area: scripts/animation | Scope: M

### VF009 — Fixed natural river and protected landscape E06
- [ ] Acceptance: River/forest/shoreline authored and uneditable, walk/swim if valid, protected route/parcel clearance.
- [ ] Verify: E06 / T20 (compile/build and focused tests where applicable).
- Features: G07 | Depends on: VF004,VF005 | Area: CK/land | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF010 — Transaction persistence spike E07
- [ ] Acceptance: One mocked reserve/consume/payout across reload, immutable tx ID and recovery results.
- [ ] Verify: E07 / T12,T19 (compile/build and focused tests where applicable).
- Features: G09,G10,G16 | Depends on: VF003 | Area: native/core/save | Scope: M

### VF011 — Original vanilla template roster spike E08
- [ ] Acceptance: Verified neutral template pool produces persistent original NPC identity with no custom art/actor script; clean release, fail closed if face invalid.
- [ ] Verify: E08 / T05,T30 (compile/build and focused tests where applicable).
- Features: G04,G16 | Depends on: VF002,VF007 | Area: CK/actors | Scope: M

### VF012 — Clock catch-up spike E09
- [ ] Acceptance: Wait/travel and reload produce same elapsed batch results with budget.
- [ ] Verify: E09 / T18 (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF003,VF010 | Area: native/clock | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF101 — Paused top/bird camera spike E16
- [ ] Acceptance: Camera pan/zoom/input in pause; game clock/AI/production unchanged; exact restore after 20 cycles.
- [ ] Verify: E16 / T31; record fallback requiring approval (compile/build and focused tests where applicable).
- Features: G02,G16 | Depends on: VF003,VF006 | Area: native/planning | Scope: M

### VF102 — Render-only NPC hiding spike E17
- [ ] Acceptance: All visible NPC types hide without disable/delete, restore previous visibility after cancel/menu/error.
- [ ] Verify: E17 / T32; test follower/hidden actor (compile/build and focused tests where applicable).
- Features: G02,G04,G16 | Depends on: VF101,VF011 | Area: native/presentation | Scope: M

### VF103 — Grid footprint and nav access spike E18
- [ ] Acceptance: Measure tile size and footprint variants 2×2/4×4/6×6, valid rotation/clearance, protected nature unchanged.
- [ ] Verify: E18 / T33,T21; CK bounds (compile/build and focused tests where applicable).
- Features: G02,G07 | Depends on: VF005,VF007,VF009 | Area: native/grid | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF104 — Unlimited pool proof E19
- [ ] Acceptance: Two access markers share resource ledger; no gameplay cap; build quote/cancel uses pool without reading player inventory.
- [ ] Verify: E19 / T34,T19; conservation (compile/build and focused tests where applicable).
- Features: G09,G02 | Depends on: VF010,VF101 | Area: native/inventory | Scope: M

### VF013 — Record P0 gate decisions
- [ ] Acceptance: E01–09/E16–19 evidence captured; pause/hide fail requires user-approved fallback; no dynamic terrain/water research.
- [ ] Verify: Gate review, T01,T19; user review (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF006,VF007,VF008,VF009,VF010,VF011,VF012,VF101,VF102,VF103,VF104 | Area: docs/ADR | Scope: S

**P0 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.

## P1 — Natural land & grid Build Mode (12 tasks)

### VF014 — Author scenic natural valley and protected plot
- [ ] Acceptance: Fixed river, lush vanilla foliage/forest, scenery and flat grid parcel; access routes and protected natural areas, no unwanted overrides.
- [ ] Verify: T02,T23; walk all access routes (compile/build and focused tests where applicable).
- Features: G01 | Depends on: VF013 | Area: CK/world | Scope: M

### VF015 — Create acquisition quest and deed
- [ ] Acceptance: Purchase/sandbox grant once, name and map arrival marker persist.
- [ ] Verify: T02; new and existing save (compile/build and focused tests where applicable).
- Features: G01 | Depends on: VF014 | Area: CK/quest | Scope: M

### VF016 — Create tile grid and protected-zone validator
- [ ] Acceptance: Integer grid, rotated occupancy masks, clearance and keep-out river/forest; invalid rejected.
- [ ] Verify: T33,T03; pure grid/mask cases (compile/build and focused tests where applicable).
- Features: G01,G02 | Depends on: VF014 | Area: native/territory | Scope: S

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF017 — Define catalog schema
- [ ] Acceptance: Validated official form keys, footprint, material variants/cost, bed slots, snap/nav/access; missing form rejected.
- [ ] Verify: T30; catalog validator tests (compile/build and focused tests where applicable).
- Features: G02 | Depends on: VF005,VF016 | Area: content/catalog | Scope: S

### VF018 — Build selection and grid preview
- [ ] Acceptance: Choose prefab footprints/variant; show draft footprint and resource quote; cancel leaves no refs/cost.
- [ ] Verify: T03; 20 preview loops (compile/build and focused tests where applicable).
- Features: G02 | Depends on: VF017 | Area: scripts/UI | Scope: M

### VF105 — Top/bird camera planning session
- [ ] Acceptance: Safe enter, pause token, pan/zoom and reversible render-only NPC suppression; exact restored prior state.
- [ ] Verify: T31,T32; 20 cycles (compile/build and focused tests where applicable).
- Features: G02,G16 | Depends on: VF101,VF102,VF018 | Area: native/planning | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF106 — Pattern and material selection
- [ ] Acceptance: 2×2 house, 4×4 chapel, 6×6 mansion; rotate, variant and validated costs/keep-clear; undo in draft.
- [ ] Verify: T33,T30; variant fixtures (compile/build and focused tests where applicable).
- Features: G02,G07 | Depends on: VF103,VF105 | Area: content/catalog | Scope: M

### VF107 — Global pool draft quote and confirm boundary
- [ ] Acceptance: Plan reads global snapshot only, no changes while paused; cancel clears, confirm queues validated post-resume command (no spend until ledger P2).
- [ ] Verify: T31,T34; clock and no inventory read instrumentation (compile/build and focused tests where applicable).
- Features: G02,G09 | Depends on: VF104,VF106 | Area: native/planning | Scope: M

### VF019 — Implement validated placement commit
- [ ] Acceptance: Post-resume validated placement/pad, persisted logical ID/transform; P1 sandbox/test placement only, P2 material debit gate.
- [ ] Verify: T03,T19,T33; repeated reload (compile/build and focused tests where applicable).
- Features: G02 | Depends on: VF107,VF006 | Area: native/placement | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF020 — Natural environment decor/path kit
- [ ] Acceptance: Place/remove only mod-owned approved vegetation/path/fence; preserve authored river/forest/terrain.
- [ ] Verify: T20,T21,T33 (compile/build and focused tests where applicable).
- Features: G07 | Depends on: VF019,VF009 | Area: CK/catalog | Scope: M

### VF021 — Persist plot/placement state
- [ ] Acceptance: New game and reload restore records, no duplicate owned refs.
- [ ] Verify: T19; migration skeleton and state checks (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF019,VF015 | Area: native/save | Scope: M

### VF022 — Land slice checkpoint
- [ ] Acceptance: Claim→paused bird-view/select grid→cancel/confirm→save/load→travel; no terrain edit.
- [ ] Verify: T02,T03,T20,T21,T31–33 (compile/build and focused tests where applicable).
- Features: G01,G02,G07 | Depends on: VF020,VF021 | Area: QA/P1 | Scope: S

**P1 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.

## P2 — Unlimited storage & home (11 tasks)

### VF023 — Unlimited global resource pool
- [ ] Acceptance: One logical stock pool per settlement, no slot/weight gameplay cap; safe numeric ranges and unique reservations/tx IDs.
- [ ] Verify: T34,T09,T12; pure pool invariants (compile/build and focused tests where applicable).
- Features: G09,G16 | Depends on: VF021,VF010 | Area: native/inventory | Scope: M

### VF024 — Shared storage access + explicit deposit/withdraw
- [ ] Acceptance: All access markers share pool; explicit player transfer outside Build Mode once; private inventory excluded.
- [ ] Verify: T34,T12,T19; interrupt inject (compile/build and focused tests where applicable).
- Features: G09 | Depends on: VF023 | Area: scripts/stock | Scope: M

### VF025 — Build blueprint stage data
- [ ] Acceptance: Global pool materials resolve; quote/reserve after unpause; stage costs and stock insufficient blocked without inventory read.
- [ ] Verify: T04,T30; recipe/stage validation (compile/build and focused tests where applicable).
- Features: G02,G03 | Depends on: VF019,VF023 | Area: content/construction | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF026 — Manual stage work
- [ ] Acceptance: Timed player work consumes reserved materials once; cancel/interrupt releases controls.
- [ ] Verify: T04,T22 (compile/build and focused tests where applicable).
- Features: G03 | Depends on: VF025,VF008 | Area: scripts/work | Scope: M

### VF027 — Construction order queue
- [ ] Acceptance: Pending/active/paused/complete work and progress persisted; no duplicate order.
- [ ] Verify: T04,T16,T19 (compile/build and focused tests where applicable).
- Features: G03,G14 | Depends on: VF026 | Area: native/jobs | Scope: M

### VF028 — Safe move/demolish flow
- [ ] Acceptance: Block occupied/working building until safely reassigned; global access marker demolition never deletes pool; approved salvage once.
- [ ] Verify: T27; repeated dismantle (compile/build and focused tests where applicable).
- Features: G02,G09 | Depends on: VF027,VF024 | Area: native/build | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF029 — Author cottage interior template
- [ ] Acceptance: Linked exterior door, clear route, bed/chest/furniture; CK navmesh verified.
- [ ] Verify: T07,T21 (compile/build and focused tests where applicable).
- Features: G05 | Depends on: VF025,VF007 | Area: CK/home | Scope: M

### VF030 — Assign private player residence
- [ ] Acceptance: Private chest doesn't reset or participate in economy; sleep and door access valid.
- [ ] Verify: T07,T27; reload (compile/build and focused tests where applicable).
- Features: G05 | Depends on: VF029,VF028 | Area: scripts/home | Scope: M

### VF108 — Player home upgrade and guest-slot data
- [ ] Acceptance: Cottage→guest cottage→estate→6×6 mansion blueprint/bed slot definitions, proposed 0/2/4/8 capacities actual beds; privacy.
- [ ] Verify: T07,T33,T36; CK layout audit (compile/build and focused tests where applicable).
- Features: G02,G05 | Depends on: VF030,VF106 | Area: CK/home | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF031 — Manual management board
- [ ] Acceptance: Show build queue, cost, stock, block reason; cancel and priority commands.
- [ ] Verify: T16; KB/controller use (compile/build and focused tests where applicable).
- Features: G14 | Depends on: VF027,VF023 | Area: scripts/UI | Scope: M

### VF032 — Homestead slice checkpoint
- [ ] Acceptance: Deposit resources; build from global pool with empty player inventory; sleep/private store/cancel/edit/reload safely.
- [ ] Verify: T04,T07,T19,T27,T34 (compile/build and focused tests where applicable).
- Features: G03,G05,G09,G16 | Depends on: VF108,VF031 | Area: QA/P2 | Scope: S

**P2 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.

## P3 — Original villagers & farming (12 tasks)

### VF033 — Seeded original villager applicant roster
- [ ] Acceptance: Capped original candidates from verified vanilla-compatible non-unique appearance templates; seed identity persisted; no custom actor script, no named NPC moved.
- [ ] Verify: T05,T30 (compile/build and focused tests where applicable).
- Features: G04 | Depends on: VF011,VF032 | Area: CK/recruitment | Scope: M

### VF034 — Recruit contract and actor identity
- [ ] Acceptance: Consent, unique persistent actor/name/template mapping; no reroll, one active contract, wage terms.
- [ ] Verify: T05,T19 (compile/build and focused tests where applicable).
- Features: G04 | Depends on: VF033 | Area: native/workers | Scope: M

### VF035 — Assign home/bed and work shift
- [ ] Acceptance: Assign distinct valid bed and non-overlapping shift; small 2×2 home supports max 2; no script on NPC.
- [ ] Verify: T05,T13,T21,T35 (compile/build and focused tests where applicable).
- Features: G04,G11 | Depends on: VF034,VF029 | Area: scripts/packages | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF109 — Housing roster capacity and reassignment
- [ ] Acceptance: Small home 2 residents maximum, reject third; assign free bed, move/dismiss/demolish frees slot atomically.
- [ ] Verify: T35; housing invariant tests (compile/build and focused tests where applicable).
- Features: G04,G05 | Depends on: VF035 | Area: native/housing | Scope: M

### VF036 — Job scheduler and route handling
- [ ] Acceptance: One active job per worker, bounded retries; unloaded work represented logically.
- [ ] Verify: T05,T18,T21; scheduler tests (compile/build and focused tests where applicable).
- Features: G04,G16 | Depends on: VF109,VF007 | Area: native/jobs | Scope: M

### VF037 — Dismissal/absence cleanup
- [ ] Acceptance: Release only VF alias/package/faction and bed/reservation; no deleted external actor.
- [ ] Verify: T05; death/leave/dismiss (compile/build and focused tests where applicable).
- Features: G04 | Depends on: VF036 | Area: scripts/actors | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF038 — Delegated building work
- [ ] Acceptance: NPC advances same stage order as manual; no simultaneous double work.
- [ ] Verify: T04,T05,T22 (compile/build and focused tests where applicable).
- Features: G03,G04 | Depends on: VF036,VF027 | Area: scripts/work | Scope: M

### VF039 — Basic needs and food allocation
- [ ] Acceptance: Bed, food/water/rest score impacts availability; restore supply recovers.
- [ ] Verify: T13; daily tick tests (compile/build and focused tests where applicable).
- Features: G11 | Depends on: VF035,VF023 | Area: native/needs | Scope: M

### VF040 — Field planting and harvest
- [ ] Acceptance: One vanilla crop type, finite seed/fertility/time, harvest once per cycle.
- [ ] Verify: T08,T19 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF032,VF023 | Area: CK/farm | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF041 — Cow pen and daily care
- [ ] Acceptance: Capped cow spawn, pen/feed/water capacity; unhealthy state blocks yield.
- [ ] Verify: T08,T30 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF040,VF035 | Area: CK/animals | Scope: M

### VF042 — Manual and worker milk collection
- [ ] Acceptance: One eligible collection/cow/day, correct stock and time, safe work marker.
- [ ] Verify: T08,T22 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF041,VF036 | Area: native/recipes | Scope: M

### VF043 — Worker/farm slice checkpoint
- [ ] Acceptance: Hire, assign, build, plant/collect, feed, dismiss/reload safe.
- [ ] Verify: T05,T08,T13,T18,T19,T35 (compile/build and focused tests where applicable).
- Features: G04,G06,G11 | Depends on: VF037,VF038,VF039,VF042 | Area: QA/P3 | Scope: S

**P3 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.

## P4 — MVP dairy factory (14 tasks)

### VF044 — Recipe batch state machine
- [ ] Acceptance: Validate tags, global input reservation and station/delivery throughput, distinct batch effect; no global capacity check.
- [ ] Verify: Pure recipe tests; T09 (compile/build and focused tests where applicable).
- Features: G06,G09 | Depends on: VF043,VF023 | Area: native/recipes | Scope: M

### VF045 — Create dairy workshop
- [ ] Acceptance: Vanilla work area, safe access/idle and recipe activation manual/NPC.
- [ ] Verify: T09,T21,T22,T30 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF044,VF005 | Area: CK/dairy | Scope: M

### VF046 — Aging shelf/cellar timer
- [ ] Acceptance: Fresh batch becomes one cheese output after elapsed time, immutable order ID to global pool.
- [ ] Verify: T09,T18; repeated load (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF045 | Area: native/recipes | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF047 — Warehouse route and in-transit stock
- [ ] Acceptance: Pickup/deliver/cancel preserves global stock available/reserved/in-transit ownership and ETA; no artificial pool capacity.
- [ ] Verify: T10,T19; ledger invariants (compile/build and focused tests where applicable).
- Features: G09 | Depends on: VF044,VF036 | Area: native/logistics | Scope: M

### VF048 — Hauler visual assignment
- [ ] Acceptance: Valid route visual; stuck retries bounded, no additional stock credit.
- [ ] Verify: T10,T21 (compile/build and focused tests where applicable).
- Features: G09 | Depends on: VF047 | Area: scripts/hauler | Scope: M

### VF049 — Treasury player exchange
- [ ] Acceptance: Deposit/withdraw explicit verified gold, tx history and pending recovery.
- [ ] Verify: T12,T19; integrity tests (compile/build and focused tests where applicable).
- Features: G10 | Depends on: VF023,VF010 | Area: native/economy | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF050 — Daily wage policy
- [ ] Acceptance: Wage charged once per worker/day, arrears visible, no purse auto-debit.
- [ ] Verify: T12,T13; day boundary tests (compile/build and focused tests where applicable).
- Features: G10,G11 | Depends on: VF049,VF034 | Area: native/economy | Scope: S

### VF051 — Seed weekly visitor window
- [ ] Acceptance: Stable week/buyer ID with finite gold/demand and expiry, no reroll reload.
- [ ] Verify: T11,T18,T19 (compile/build and focused tests where applicable).
- Features: G08 | Depends on: VF012,VF049 | Area: native/visitor | Scope: M

### VF052 — Visitor presentation stall
- [ ] Acceptance: Onsite limited visitors route/cleanup, offsite logical identity/no spawn leaks.
- [ ] Verify: T11,T21,T24 (compile/build and focused tests where applicable).
- Features: G08 | Depends on: VF051,VF047 | Area: CK/market | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF053 — Manual trade quote/payout
- [ ] Acceptance: Accept/decline and quantity limit, one gold credit and stock debit per sale.
- [ ] Verify: T11,T12,T19 (compile/build and focused tests where applicable).
- Features: G08,G10 | Depends on: VF052,VF049 | Area: native/trade | Scope: M

### VF054 — Automated market policy
- [ ] Acceptance: Min price, sale limits and local stock reserves enforced even away.
- [ ] Verify: T11,T16,T18 (compile/build and focused tests where applicable).
- Features: G08,G14 | Depends on: VF053,VF050 | Area: native/policy | Scope: M

### VF055 — Bounded clock and catch-up integration
- [ ] Acceptance: 7/30/365 day wait yields same logical output; chunk pause/resume state.
- [ ] Verify: T18,T19,T24; determinism tests (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF046,VF048,VF050,VF054 | Area: native/clock | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF056 — Weekly financial and production report
- [ ] Acceptance: Report sold, wages, input/output, queue issues and last sim time.
- [ ] Verify: T12,T16; ledger reconciliation (compile/build and focused tests where applicable).
- Features: G10,G14 | Depends on: VF055,VF031 | Area: scripts/UI | Scope: S

### VF057 — Complete MVP dairy slice checkpoint
- [ ] Acceptance: Authored land→paused grid→material pool→house→original NPC and bed→milk→cheese→sale→away/reload, conservation holds.
- [ ] Verify: T01–13,T18–24,T31–35 applicable; 30min run (compile/build and focused tests where applicable).
- Features: G06,G08,G09,G10,G16 | Depends on: VF056 | Area: QA/MVP | Scope: M

**P4 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.

## P5 — Core village (15 tasks)

### VF058 — Catalog grain and bread chain
- [ ] Acceptance: Validated mill/cooking tags, timed flour/bread output.
- [ ] Verify: T09,T30; chain ledger test (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF057 | Area: content/recipes | Scope: M

### VF059 — Catalog ale and mead chain
- [ ] Acceptance: Virtual fermentation, finite honey/grain input, approved vanilla outputs.
- [ ] Verify: T09,T30 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF058 | Area: content/recipes | Scope: M

### VF060 — Catalog lumber and materials chain
- [ ] Acceptance: Tree node quota/mod-owned sources and sawn logs/material stock.
- [ ] Verify: T09,T20,T30 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF057 | Area: content/recipes | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF061 — Catalog mining and smithing chain
- [ ] Acceptance: Curated ore/ingot/equipment recipes, no global COBJ override.
- [ ] Verify: T09,T23,T30 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF060 | Area: content/recipes | Scope: M

### VF062 — Catalog alchemy and jewelry chain
- [ ] Acceptance: Audited approved herbs/gems/ingots and item forms.
- [ ] Verify: T09,T30 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF057 | Area: content/recipes | Scope: M

### VF063 — Expand happiness and skill scoring
- [ ] Acceptance: Safety, wages, shelter, rest and work skill affect productivity; warning before resignation.
- [ ] Verify: T13; bounded-score tests (compile/build and focused tests where applicable).
- Features: G11 | Depends on: VF039,VF050 | Area: native/needs | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF064 — Guard assignment and patrol
- [ ] Acceptance: Mod guards use safe watch markers, explicit equipment ownership.
- [ ] Verify: T14,T21 (compile/build and focused tests where applicable).
- Features: G12 | Depends on: VF057,VF036 | Area: CK/guard | Scope: M

### VF065 — Bounded security incident
- [ ] Acceptance: Seed raid/theft logic onsite/offsite, configurable damage and cleanup.
- [ ] Verify: T14,T17; threat off (compile/build and focused tests where applicable).
- Features: G12 | Depends on: VF064,VF055 | Area: native/security | Scope: M

### VF066 — Repair orders and durability
- [ ] Acceptance: Damage only VF buildings; repair reserves materials & restores once.
- [ ] Verify: T04,T14,T27 (compile/build and focused tests where applicable).
- Features: G03,G12 | Depends on: VF065,VF027 | Area: native/build | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF067 — Tier thresholds and reputation
- [ ] Acceptance: Explain current tier/unlocks, bounded reputation change on successful trade.
- [ ] Verify: T15; tier fixtures (compile/build and focused tests where applicable).
- Features: G13 | Depends on: VF057,VF063 | Area: native/progression | Scope: S

### VF068 — Contract buyer variations
- [ ] Acceptance: Bulk/custom orders reserve quantity and expire, price caps and reputation result.
- [ ] Verify: T11,T15,T17 (compile/build and focused tests where applicable).
- Features: G08,G13 | Depends on: VF067,VF053 | Area: native/trade | Scope: M

### VF069 — Context event registry
- [ ] Acceptance: Seed and cooldown shortage/visitor/illness events; bounded choices, expiry.
- [ ] Verify: T17; deterministic flags (compile/build and focused tests where applicable).
- Features: G15 | Depends on: VF055,VF063 | Area: native/events | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF070 — Steward priority and pause policies
- [ ] Acceptance: Assign manager, queue priorities, difficulty and pause toggles don't bypass resources.
- [ ] Verify: T16,T18 (compile/build and focused tests where applicable).
- Features: G14 | Depends on: VF054,VF069 | Area: scripts/UI | Scope: M

### VF071 — Reports and economy safeguards
- [ ] Acceptance: Treasury, arrears, reserve, contracts, alerts; exploit price/salvage checks.
- [ ] Verify: T12,T16; loop tests (compile/build and focused tests where applicable).
- Features: G10,G14 | Depends on: VF068,VF070 | Area: native/economy | Scope: M

### VF072 — Core settlement checkpoint
- [ ] Acceptance: Multiple chains with manager, needs, guards, incident, trade and event reports.
- [ ] Verify: T09–T18,T24; QA review (compile/build and focused tests where applicable).
- Features: G06,G11,G12,G13,G14,G15 | Depends on: VF059,VF061,VF062,VF066,VF071 | Area: QA/P5 | Scope: M

**P5 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.

## P6 — Expansion & follower residence (15 tasks)

### VF073 — Additional validated pattern catalog and snap anchors
- [ ] Acceptance: More vanilla blueprint styles/material choices; whitelisted modular decor only away from path; footprint/clearance checked.
- [ ] Verify: T03,T21,T30,T33 (compile/build and focused tests where applicable).
- Features: G02 | Depends on: VF072,VF007 | Area: content/catalog | Scope: M

### VF074 — Edit plan undo/redo and protection
- [ ] Acceptance: Undo uncommitted edits; destructive committed edit requires clearance.
- [ ] Verify: T03,T27 (compile/build and focused tests where applicable).
- Features: G02 | Depends on: VF073,VF028 | Area: native/placement | Scope: M

### VF075 — Natural landscaping catalog
- [ ] Acceptance: CK-authored river/forest unchanged; vanilla garden/path/bridge decor on approved areas only.
- [ ] Verify: T20,T21,T30,T33 (compile/build and focused tests where applicable).
- Features: G07 | Depends on: VF072,VF009 | Area: CK/land | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF076 — Landscaping work orders
- [ ] Acceptance: Manual/delegated approved decor/plant placement, stored global resource costs, no terrain or water edit.
- [ ] Verify: T04,T20,T22 (compile/build and focused tests where applicable).
- Features: G07 | Depends on: VF075,VF026 | Area: scripts/work | Scope: M

### VF077 — Parcel expansion unlocks
- [ ] Acceptance: Additional authored plot owned once, boundaries updated, sandbox override.
- [ ] Verify: T02,T15,T19 (compile/build and focused tests where applicable).
- Features: G01,G13 | Depends on: VF067,VF074 | Area: native/territory | Scope: M

### VF078 — Second settlement with isolated inventory
- [ ] Acceptance: Own two sites, transfer shipment once, no cross-owner stock or event mix.
- [ ] Verify: T26,T18,T19 (compile/build and focused tests where applicable).
- Features: G01,G09,G16 | Depends on: VF077,VF047 | Area: native/settlement | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF079 — Follower guest residence adapter contract
- [ ] Acceptance: Default deny, upgrade/bed slot, active follower not worker; mod-scoped suspend/return/release token tested.
- [ ] Verify: T06,T28,T36; mock adapter (compile/build and focused tests where applicable).
- Features: G04 | Depends on: VF037,VF072 | Area: native/compat | Scope: M

### VF080 — Test follower return-home adapter E14
- [ ] Acceptance: Compatible follower opt-in resides in player home based on available upgraded beds, follows on adventure and returns when safe, no altered framework quest.
- [ ] Verify: E14 / T06,T28,T36; exact supported version (compile/build and focused tests where applicable).
- Features: G04 | Depends on: VF079 | Area: patches/follower | Scope: M

### VF081 — Home upgrade personalization and bed slots
- [ ] Acceptance: Private player home upgrade, tested vanilla interiors, bed and guest slot UI, overcapacity and downgrade blocked.
- [ ] Verify: T07,T21,T27,T36 (compile/build and focused tests where applicable).
- Features: G05 | Depends on: VF030,VF074 | Area: CK/home | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF082 — Family integration and residence layout E15
- [ ] Acceptance: Optional family integration only if proven; private upgraded home guest capacity remains valid without family patch.
- [ ] Verify: E15 / T29,T36 (compile/build and focused tests where applicable).
- Features: G05 | Depends on: VF081 | Area: patches/home | Scope: M

### VF083 — Catalog leather/textile chain
- [ ] Acceptance: Audited tanning/bench, virtual fiber, approved output forms.
- [ ] Verify: T09,T30 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF072 | Area: content/recipes | Scope: M

### VF084 — Catalog fishing/paper and animal products
- [ ] Acceptance: Water node/quota/virtual pulp, approved fish/book/animal output and provenance.
- [ ] Verify: T08,T09,T30 (compile/build and focused tests where applicable).
- Features: G06 | Depends on: VF072 | Area: content/recipes | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF085 — Optional MCM settings check
- [ ] Acceptance: Only if verified compatible; no custom UI art, vanilla baseline remains.
- [ ] Verify: T16,T23; profile G (compile/build and focused tests where applicable).
- Features: G14 | Depends on: VF070 | Area: patches/UI | Scope: S

### VF086 — Scale and reference cap tuning
- [ ] Acceptance: Measure 12 workers/250 objects, compare baseline, cap/degrade gracefully.
- [ ] Verify: T24,T26 (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF078,VF084 | Area: native/diagnostics | Scope: M

### VF087 — Expansion checkpoint
- [ ] Acceptance: Expanded patterns, protected environment and guest housing audited; supported followers only; benchmark/limits documented.
- [ ] Verify: T06,T20,T21,T26,T29,T30,T33,T35,T36 (compile/build and focused tests where applicable).
- Features: G01,G02,G04,G05,G06,G07,G16 | Depends on: VF076,VF078,VF080,VF082,VF083,VF085,VF086 | Area: QA/P6 | Scope: M

**P6 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.

## P7 — Build/housing polish (6 tasks)

### VF088 — Polish top-view and bird-view controls
- [ ] Acceptance: Bounded pan/zoom, selection focus and previous camera state reliable across supported perspectives.
- [ ] Verify: T31; KB/controller usability (compile/build and focused tests where applicable).
- Features: G02,G16 | Depends on: VF087 | Area: native/planning | Scope: M

### VF089 — Stress pause and NPC visibility restoration
- [ ] Acceptance: Cancel/confirm/menu interrupt repeated across loaded actors, follower and visitor; no permanently hidden state or sim advancement.
- [ ] Verify: T31,T32,T19; 50 cycles (compile/build and focused tests where applicable).
- Features: G02,G04,G16 | Depends on: VF088 | Area: native/presentation | Scope: M

### VF090 — Pattern/material and protected nature review
- [ ] Acceptance: All variants match grid/collision/access; invalid/protected placement denied, natural terrain/water intact.
- [ ] Verify: T20,T21,T33,T30 (compile/build and focused tests where applicable).
- Features: G02,G07 | Depends on: VF089,VF075 | Area: content/catalog | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF091 — Global pool high-count and access audit
- [ ] Acceptance: Large safe amounts remain available across access points, no gameplay cap, no overflow or duplicate transfer, no build inventory scan.
- [ ] Verify: T34,T26,T19; invariant/overflow fixtures (compile/build and focused tests where applicable).
- Features: G09,G16 | Depends on: VF090,VF078 | Area: native/inventory | Scope: M

### VF092 — Housing, guest upgrade and downgrade polish
- [ ] Acceptance: 2 max small house, larger slots matched to beds; follower upgrade changes capacity safely, active follow unchanged.
- [ ] Verify: T35,T36,T06 (compile/build and focused tests where applicable).
- Features: G04,G05 | Depends on: VF090,VF080,VF081 | Area: native/housing | Scope: M

### VF093 — Build mode and housing polish gate
- [ ] Acceptance: All applicable camera/pause/hide, grid, global stock and housing gates passed or explicit limitation approved.
- [ ] Verify: T31–36; user review (compile/build and focused tests where applicable).
- Features: G02,G04,G05,G07,G09,G16 | Depends on: VF091,VF092 | Area: QA/P7 | Scope: S

**P7 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.

## P8 — Release (7 tasks)

### VF094 — Finalize schema and upgrade tests
- [ ] Acceptance: Known migrations and corrupt/new schema safe mode, no ID duplicates.
- [ ] Verify: T19; old save fixture (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF093 | Area: native/save | Scope: M

### VF095 — Compatibility baseline matrix
- [ ] Acceptance: Audited actual versions, xEdit diff and no unintended overrides.
- [ ] Verify: T23,T28; profiles A–H applicable (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF094 | Area: QA/compat | Scope: M

### VF096 — Balance economy and workloads
- [ ] Acceptance: Cheese/bread/other throughput, wage and demand avoid exploits/grind; difficulty variants.
- [ ] Verify: T08–T16; playtest reports (compile/build and focused tests where applicable).
- Features: G06,G10,G11,G13 | Depends on: VF094 | Area: QA/balance | Scope: M

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF097 — Regression and long save soak
- [ ] Acceptance: T01–30 applicable executed, no blockers; cap results & known limits recorded.
- [ ] Verify: T01–36 applicable, T18,T19,T24; 30min+ runs and repeat loops (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF095,VF096 | Area: QA/release | Scope: M

### VF098 — Packaging and vanilla-only audit
- [ ] Acceptance: Archive installs in clean profile; no Bethesda/custom art files; exact dependencies/licenses.
- [ ] Verify: T25,T30; manifest audit (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF097 | Area: release | Scope: M

### VF099 — Write compatibility and recovery guide
- [ ] Acceptance: Runtime support, limitations, migration, backup/uninstall, troubleshooting documented.
- [ ] Verify: Fresh reviewer follows installation/update docs (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF098 | Area: docs/release | Scope: S

**Checkpoint:** build/compile applicable changes, run focused tests and current in-game smoke, review evidence before next batch.

### VF100 — Release decision
- [ ] Acceptance: No blocker open; user reviews actual build and scope; release only passed features.
- [ ] Verify: Definition of done, applicable gates, changelog (compile/build and focused tests where applicable).
- Features: G16 | Depends on: VF099 | Area: QA/release | Scope: S

**P8 exit review:** pass applicable criteria in ../08_Roadmap.md or explicitly document approved fallback; update evidence and risks.
