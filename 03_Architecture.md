# 03 — Technical architecture
Design proposal, not C++ implementation or verified engine API.

## 1. Architecture: hybrid
Use CK-authored records and vanilla AI packages; C++ SKSE for authoritative simulation/persistence & specialized engine experiments where necessary. If native smoke fails, continue limited CK/Papyrus-only prototype (plot, prebuilt templates, simple scripted batch) and halt native-dependent claims.

```mermaid
flowchart TD
  CK[CK: land, records, navmesh, stations, aliases] --> Bridge[Papyrus event / command bridge]
  UI[Vanilla dialogue / board / activator] --> Bridge
  Bridge --> Cmd[Validated commands and transaction boundary]
  Cmd --> Core[Authoritative settlement simulation]
  Core --> Stock[Stock / treasury / work orders]
  Core --> Jobs[Actor / schedule / trade / events]
  Core --> Save[Versioned persistence]
  Core --> Queue[Bounded presentation queue]
  Queue --> Engine[Game main-thread adapter]
  Engine --> CK
  Clock[Game time / load / wait / travel] --> Core
```

**Separation:** simulation has no direct engine pointer in pure business logic; engine adapter resolves form/reference handles on game thread, checks attached cell and safety; presentation cannot mint stock. No custom script per NPC. Central native service uses CK records/vanilla packages; minimal controller Papyrus bridge only if necessary and user approves interpretation. UI sends commands, receives bounded status/events. Do not call game objects from background thread. Optional off-thread pure calculations use immutable data and apply validated results on main thread. No long-lived raw engine pointers. Hook signatures/offsets validated for selected runtime only.

### Planned modules
| Module | Responsibilities |
|---|---|
| Bootstrap + version guard | Initialize after load/new game, version/dependency check, log, register messaging/serialization; safe mode for incompatible state |
| CatalogService | Parse official form keys, grid footprint/material variant, housing bed/guest slots, access tags/snaps/cost/stations/idle compatibility; reject missing official forms |
| TerritoryService | Plot bounds, district tags, ownership and marker references |
| PlanningSession | Snapshot camera/input/time/presentation; top/bird camera, pause-compatible menu, render-only NPC hide, draft/undo, guaranteed restore; no state changes while paused |
| PlacementService | Grid footprint/rotation, protected tiles and corridor clearance, draft→commit after unpause; persist transforms, tested fixed pad fallback |
| ConstructionService | Blueprint→stages→complete, reservation, manual/worker work, interruption, repair |
| PopulationService | Seeded original identity and verified vanilla template, contract, role, assigned bed/house capacity, no per-actor scripts, retirement |
| TaskScheduler | Prioritized timed orders and shift capacity; visual jobs on loaded cells; one active job per worker |
| HousingService | Residence occupancy/bed slots, player upgrade and separate follower guest roster; no external actor takeover |
| Inventory/Economy | One unlimited global pool per settlement, accessed by all storage markers; reserve, explicit physical exchange, treasury; no build-time player inventory reads |
| Recipe/Production | Batch recipe/inputs/output, station capacity (station throughput only), input/output reservation, quality modifier, timer |
| Visitor/Event | Seeded weekly windows, finite visitors, contracts, reputation, incidents, cleanup |
| Clock/Simulation | Game-hour/daily/week ticks, deterministic ordering and catch-up budget, offline parity |
| Persistence | Schema, form resolution, migrations, deduplication, load/reconcile, diagnostics |
| Presentation | CK references, enable parent groups/transform, animations, packages, dialogue & books/report; never authoritative |
| Compatibility | Deny/allow recruitment, adapter opt-in, optional integration/patches, conflict detection |
| Diagnostics | Read-only reports, invariant checks, stuck actor/task/orphan ref recovery; no generic destructive cleanup |

## 2. CK records and planned project tree
Production plugin name candidate VillageFactory.esp; determine master/light flag once record count and worldspace constraints audited; do not ESL compact after release. Use prefix VF_ for EDIDs. Do not edit a base form where new record or new reference suffices. Worldspace: authored attractive natural valley with rivers/forest/flora, flat grid parcels, navmesh corridors and protected natural areas, authored entry/exit; Tamriel edits limited and separated if needed. Use new custom records referencing vanilla assets: WRLD/CELL/LAND/NAVM, Location/MapMarker, QUST + aliases, PACK, FACT, FLST/KYWD/GLOB, ACTI/FURN/CONT/STAT/DOOR, COBJ/BOOK/MISC/INGR, NPC_/LVLN if appropriate, DIAL/INFO, idle/furniture ref. Use only records actually required; do not create duplicate base assets unless needed.

Planned repo (not included as executable files):
```
VillageFactory/
  content/VillageFactory.esp       # CK binary, change log / xEdit audit
  content/catalog/                 # vanilla form keys + data definitions
  scripts/Source/VF_*.psc         # thin bridge
  native/src/{core,engine,serialization,papyrus,diagnostics}/
  native/tests/                    # pure simulation tests + golden state
  patches/                         # opt-in compatibility plugins
  config/                          # defaults + schema + migration metadata
  docs/                            # GDD/ADR/QA
  tools/                           # build, asset audit and packaging scripts
  dist/                            # release only, generated
```
Distribute data records, PEX, DLL and config; no custom asset BSA. Development source and license notices as appropriate. External dependency pin, compiler, hashes and tests tracked in Git; game assets stay on local machine.

## 3. Logical data model
All custom objects use stable IDs (settlement UUID/internal monotonic ID, never raw index alone). External forms keyed by plugin name + local FormID (resolve through engine/serialization, light plugin caveats); internal instance references carry engine handle/form ID and generation/reconciliation state. Missing form handled as unavailable, not replaced arbitrarily.

| Entity | Fields (logical; versioned) |
|---|---|
| Settlement | id, name, plotId, owner, tier, treasuryMinorUnits, policyVersion, lastSimGameHour, seed, state |
| Parcel | id, bounds, gridOrigin, tileSize, buildableMask, occupiedTiles, keepClearMask, protectedRegions, zone, owner, unlockState |
| BuildableDef | id, vanilla formKey, category, boundingBox, tileWidth, tileDepth, rotationSteps, materialStyleVariants, cost, keepClearMask, navClass, bedSlots, guestSlots, stageForms, tags |
| BuildingInstance | id, defId, settlement, gridXY, rotation, variant, stage, progress, reservedMaterials, refKeys, stations, residentSlots, followerSlots, durability |
| Worker | id, seededCandidateId, vanillaTemplateKey, persistedName, actorRef, contract, skill, role, houseId, bedId, shift, needs, health, currentTask, status |
| Station | id, building, tags, workerSlots, recipes, validAccess, state |
| GlobalResourcePool | id (settlement-scoped), stockBatchRefs, available/reserved quantities, transit refs; no gameplay cap |
| StorageAccess | id, building, poolId, visibleMarkerRef; no duplicate inventory |
| HomeResidence | playerHomeId, upgradeTier, verifiedBeds, followerGuestAssignments; private chests external to pool |
| StockBatch | id, sku/formKey or virtualKey, count, quality, createdHour, locationId, reservationId, provenance |
| Recipe | id, input [{sku,qty}], output [{sku,qty}], workHours, requiredTags, skill, tools, gate, shelfLife optional |
| WorkOrder | id, kind, priority, state, target, workers, remainingWork, reservations, startedHour, timeout, effectId |
| Transport | orderId, source,destination, stockRefs, carrier, eta, state, returnReason |
| Contract | id, buyerType, weekKey, SKU, qty, offerGold, expiry, state, reservedStock, settlement |
| Visitor | id, scheduledWeek, actorRef?, category, cash, demand, locationState, cleanupTime |
| LedgerEntry | id, txId, time, source, destination, sku, quantity/gold, reason, idempotencyKey |
| Event | id, kind, triggerHour, seedKey, options, expires, applied, result |
| SaveHeader | magic, schema, modVersion, runtime, saveGeneration, lastCommittedTx, nextId |

Quantities and gold are integer (bounded checked arithmetic). Time represented integer game minutes/hours or well-defined conversion, never frame elapsed. Skills & quality fixed precision for reproducibility. Keep no external JSON as canonical game state; separate config from per-save state. Ensure serializing data only, not process pointer.

## 4. Work flows and invariants
### Transaction protocol
1. Validate settlement, authority, state, current version, form availability, global available stock, station capacity and policy. Reserve input and output order in one logical transaction; no global storage-capacity check.
2. For engine exchange (player inventory or gold), record a pending operation, re-check inventory/handle and perform on main thread; reconcile observed results and log commit. If unable, rollback/release or mark repair-required rather than retry blindly. SKSE co-save and Skyrim save are not assumed atomically writable across files.
3. On work progress, use unique order/batch ID. At completion debit reserved inputs and credit output exactly once; publish event ID after commit; presentation update retryable independently.
4. On cancel: release unused reservation, salvage only configured already-used materials, never refund finished output. On station jam, pause safely; global pool has no gameplay capacity cap.
5. Global stock strategy: one settlement pool, unlimited in gameplay, checked numeric ranges and serialized batches. Every storage access proxy displays same total/available/reserved stock. Explicit deposit removes from player inventory then credits pool; explicit withdrawal reverses. Build mode reads pool only, never player inventory. Decorative display refs never count stock; private vanilla containers excluded. If direct physical warehouse containers desired, prototype reconciler separately.

Conservation test: ending qty = starting + external imports + produced − consumed − sold/exported − authorized losses; reserved = subset of existing available stock (except incoming space); total stock not negative; reserved and in-transit parts not double-spendable. No artificial global weight/stack limit. Separate virtual intermediates from real item forms. Integer gold: start + sales + deposit − wage − costs − withdraw = end.

### Time and scheduling
- Game clock read after full controls initialized; use one scheduler/single game-time wakeup as trigger, not time per worker. RegisterForSingleUpdateGameTime is documented (S8); catch actual elapsed time on load, wait/fast travel/cell events. OnCellAttach may not occur first loaded cells (S9), so explicit load reconciliation required.
- Clock regression (load earlier save): that save's state is authoritative, no cross-save ledger sharing; negative delta clamp and log; time edits require diagnostic handling.
- Fixed ordering e.g. complete matured tasks → transfers → needs/wages → start next tasks → visitor/events → materialize visible changes. Stable sorting by priority then order ID. Seed random by settlement/week/event; persist outcome and ID.
- Process in 1-game-hour logical steps for normal path; aggregate chunks only if same semantics (shift/day/week boundaries, recipes, caps); catch-up budget, resumable cursor & progress indicator, no discard elapsed time silently. Limit simulation actions per frame. Paused policies do not advance designated work, but accounting rules explicit.
- Loaded visual actor/job: real task animations signal cosmetic work, or manual command accrues verified work credit. Manual work and auto cannot accrue same actor/station simultaneously; combat interrupts visual actor task. Timeout and cancellation must unlock controls.
- Away: no physical combat/path processing needed; count logical availability/shifts & storage. Return: resolve real refs, activate authored visuals, re-evaluate package at safe time (S10 caveats); bounded materialization. Avoid teleporting unrelated actor or invisible duplication.

## 5. Original NPC generation and follower guest contract
- Native central roster generates applicant id/name/profession/skills/appearance template selection by seeded random, using curated neutral non-unique official-compatible actor templates or leveled records audited in CK. Persist selection and identity on offer/recruit; no re-roll on reload. Use new mod-owned ref, not existing named NPC. Template must match official face geometry, head parts, outfit/voice; no new art or custom scripts on NPC. Roster fails closed when templates invalid. Vanilla AI packages and centrally managed scoped assignments; no per-NPC polling.
- Assign villager to housing bed and job atomically; reserve actual bed slot and prevent duplicates. Small house 2×2 = max 2. Larger house capacity per tested template. Release on departure. NPCs don't use player home by default.
- Follower is a guest resident, separate from staff and contract pool. Adapter contract (conceptual): CanAssignHome(actor,home), AcquireResidence(actor,slot)→token, Suspend(token,activeFollow), ResumeOnDismissal(token), Release(token), Validate(token). Capacity based on player upgrade and real beds (candidate 0/2/4/8). Check framework ownership and current context. No clone, actor-base changes, force dismiss, overwrite quest package. Deny unsupported; only mod-owned state released. Existing follower may reside without staff role; parent framework controls expedition behavior.

## 6. Grid, pause and placement session state machine
1. Safe entry checks (owned parcel, no combat/dialogue/scene/loading), snapshot exact prior camera/input/menu/visibility states and time; acquire pause and modal input token. Reject if already active.
2. In BuildDraft, top/bird camera pans/zooms within bounds, grid preview/footprint selection (2×2 house, 4×4 chapel, 6×6 mansion examples), blueprint material/style choices, existing global stock displayed as immutable snapshot. No NPC progression or logical game time; suppress visible NPC render state reversibly (not Disable/Delete or external package/AI changes). Preview cannot be persistent world refs and no saved draft. If true pause blocks menu/camera, experiment E16; safe separate preview mode and explicit user approval before changing target.
3. Draft coordinates integer grid x/y, rotation 0/90/180/270, footprint occupancy mask + keep-clear mask, protected natural cells/roads/river excluded. Clearance includes door access; test actual vanilla object bounds; tile size authored after audit. Catalog variant controls material cost and model refs. Undo only draft and no debit. Existing buildings selected for safe edit after validation.
4. Confirm stores desired operations, then close draft: remove preview, restore only visibility states changed by VF, original camera/perspective/input, release own pause token, not other menus. No scene/gameplay modifications while paused. Exit/cancel/error/menu interruption/cell transition all converge to idempotent restore. Block saves during draft/transition or close safely before save; load recovery rejects stale temporary state.
5. On resumed game revalidate parcel version, occupancy, clearance, stock and station/bed consumers. Atomic reserve global materials and create work order; if invalid, no charge, report; asynchronously materialize staged assets. Never scan player inventory during build mode/commit; explicit transfer outside draft only.
6. Decorative objects restricted to safe zones. Functional shell/bed/workstation and doors utilize authored navmesh templates and path corridors or eligible pads; grid does not imply runtime navmesh changes. Terrain/water fixed authored CK. No LAND editing or dynamic water or arbitrary navmesh rebuilding roadmap.
7. Maintain camera/hide/pause snapshot only in session memory; committed building refs and pool in persisted save. Avoid disabling actor references or reactivating ones not originally visible; ensure correct restore after death/menu/load/CTD recovery. Use main-thread verified engine calls only.

## 7. Proposed Papyrus-facing commands (conceptual API names)
GetSettlementStatus, EnterBuildMode, DraftPlacement, SelectMaterialVariant, ConfirmDraft, CancelDraft, GetGlobalPool, SetResidentBed, UpgradePlayerHome, AssignFollowerGuest, SetAssignment, QueueRecipe, RequestTransfer, DepositStock, WithdrawStock, SetPolicy, RespondVisitor, RespondEvent, GetAlerts, OpenReport. Explicit Result{status,errorCode,jobId,summary}; no blocking synchronous simulation. Fail reasons: OutOfBounds, Occupied, NavigationUnsafe, MissingAssets, MissingMaterial, InsufficientCapacity, ActorUnavailable, UnsupportedRuntime, TransactionPending, NoAccess.

## 8. Persistence and recovery
Use SKSE serialization interface (S11) with record versions and resolution for form IDs; check load/revert/new game callbacks. Need physical save/co-save checkpoints, pending ops and reconciliation with in-game inventory/refs. On load: freeze input → validate schema → resolve forms → rebuild derived indices → reconcile pending ops/visible refs → schedule catch-up → resume. Unknown newer schema or corrupt state: read-only/error with backup recovery instructions; no silent reset. No cross-save state in loose config. Debug repair tools only for mod-owned generated references and ledger reservations; logs before/after action.
