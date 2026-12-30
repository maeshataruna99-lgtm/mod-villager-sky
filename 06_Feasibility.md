# 06 — Feasibility, prototype gates & risk register
**No in-game tests have been performed as part of this planning package.** Status labels: documented primitive (API exists, not end-to-end proven), plausible with prototype, unknown/R&D. Success requires on user's Windows Skyrim installation; not inferred solely from source docs. References in reference/Sources.md.

## 1. High-risk experiments (P0 spike suite)
Each spike starts on clean disposable save, captures version/build/steps/log/results/video if relevant. PASS means exact criteria met. FAIL means fallback chosen; no claim to original feature. Before product code, timebox each spike (1–5 engineer days suggested, except engine research which can extend indefinitely). No unsupported hooks enabled in release.

| Gate | Objective and test | Pass criteria | Fallback if not |
|---|---|---|---|
| E01 | Runtime chain: validate exe 1.7.104, SKSE 2.3.1, Address Library v13, candidate fork has 1.7/format 5; build minimal x64 DLL to log startup & call safe native. | Reproducible build; log gives correct runtime; launch, new game, load save; no missing IDs/CTD; incorrect runtime rejects safely. Pin tested commit/toolchain and license. | CK/Papyrus-only prototype; postpone native engine features. No downgrade requirement without user decision. |
| E02 | Place existing static/activator prefab in dedicated plot, translation/rotation/collision; repeated preview/cancel, save/load. Documented PlaceAtMe primitive (S13), not free-build proof. | 20 placements, 20 save/load/cancel cycles, no duplicate refs, collision solid, no player trapped; exact transforms persist. | fixed pads and enable-parent templates in CK; preview marker with fixed transforms. |
| E03 | NPC path around placed building and door; author initial navmesh corridors; collision and access from multiple directions. | worker reaches stations/bed after placement, never crosses obstructed navmesh, door links valid, path failures safely reported (30 job trips). | predefined plots and interior navmesh; decoration-only free placement in protected zones. |
| E04 | Vanilla construction/production idles/furniture: player and NPC hammering/chopping/cooking/station; cancel, combat, save/load, unload. | All selected animation actions end/timeout and restore controls, props look reasonable, task credit once. | timed interact and closest safe vanilla idle; document unavailable exact animation; no custom animations. |
| E05 | Author beautiful natural valley in candidate dedicated worldspace/Tamriel: flat buildable parcels, existing fixed river, forest and flora, protected tiles, navmesh entrance/exits; xEdit audit. | safe travel/save/load, natural vistas and intact protected environment, no vanilla quest edits; grid and routes valid. | dedicated worldspace through one minimal connection; no arbitrary claim. |
| E06 | Fixed authored river/shoreline and protected nature corridor; validate CK water, walk/swim if accessible, routes. | Verified fixed river behaves properly, cannot be changed/covered by placement; path and protected natural areas safe. | choose alternate authored river/plot; virtual irrigation only if actual collection unsuitable. No dynamic water or terraforming. |
| E07 | Economy/persistence: reserve/consume/credit + mock trade; reload during transitions and wait. | conservation, one tx/order/week, no gold duplication, pending recovery. | limited serialized Papyrus proof; disable automation until authoritative ledger passes. |
| E08 | Recruitment: seeded candidate selection from audited non-unique official-compatible templates/leveled records; mod-owned actor, vanilla appearance, no custom script attached; package & release. | persistent original identity/name/selection, no face mismatch/new art/custom actor scripts, no duplicated actor, bed/job works, dismiss clean. | use smaller verified compatible template pool (without hijacking named actors); if strict vanilla art cannot work, halt and ask rather than distribute generated FaceGen. |
| E09 | Time simulation: wait/sleep/fast travel/return; compare onsite/offsite run. | exact logical inventories/events, bounded catch-up, same initial seed + actions produce same output. | daily simplified batch with safe state; report performance cap. |

## 2. Additional mandatory early spikes (v1.1)
**Removed scope:** dynamic terrain/LAND deformation and dynamic river/lake/water creation are cancelled, not deferred. No dynamic navmesh rebuild or arbitrary land claim. CK authored landscape and corridor/grid are baseline.

| Gate | Experiment | PASS | Fail handling |
|---|---|---|---|
| E16 | Paused Build Mode + camera: verify native menu pause acquisition, top/bird camera, pan, zoom, selection input; compare game clock and visible actor tasks. | 20 enter/cancel/confirm cycles, camera/input responsive in pause, no clock/AI/production progress; restore prior perspective/input/pause without affecting other menus. Commit only after resumed. | Separate safe blueprint-only planning view with explicit logical freeze; report inability to fully pause live world or control camera, obtain user acceptance before substituting. |
| E17 | Render-only NPC hide while planning; test generic, visitor, follower, actor already hidden and menu interrupt. | All visible NPCs in build area hidden; no actor Disable/Delete/MoveTo or AI/quest state mutation; exact prior visibility restored on exit/error, no hidden or duplicate actors after load. | Preview-only view that renders built environment without actor models if safe; if unproven, don't change actor state—retain NPCs and clearly mark target unmet, seek approval. |
| E18 | Grid and nav access: measure vanilla prefab bounds, grid tile size, 90° rotation, test 2×2/4×4/6×6 examples + access clearance/door route. | No overlap/protected tile violation, 30 path trips, grid matches actual art and interior templates; cost variants validated. | pattern and predefined pad only; no arbitrary placement affecting routes. |
| E19 | Global unlimited resource pool: two storage access points same stock; deposit from player once, empty player inventory build; draft reads pool only; reserve on resumed confirm. | Unchanged ledger in draft/cancel, stock debited once after confirm work, no artificial slot/weight cap, reload/withdraw and huge checked counts safe; no inventory scan in build. | menu-proxy stock access and explicit transactions only; stop construction until ledger proven. |

## 3A. Optional follower and family integration gates
- **E14 Follower residence adapter:** test one installed follower/framework: separate guest slot, upgrade and real bed, opt-in assignment, adventure/suspend, dismiss/return, unassign/restore, unload, quest, capacity reject. No recruitment into generic workforce, no quest takeover or clone. Only supported exact version recorded. Fail: keep existing follower behavior and player private home; explicitly mark custom home return unsupported.
- **E15 Family/home upgrade:** verify upgrade layout, bed/door links and capacity, optional Hearthfire partner/children home via tested patch; no global marriage/adoption quest override. Fail: player residence works, family stays at prior home.

## 3. Risk register
| Risk | Probability / impact | Owner | Mitigation and exit |
|---|---|---|---|
| 1.7.104 DLL/library incompatibility | High/critical | Native | E01, version allowlist, pinned tested commit, logs, CK-only limited prototype |
| Paused top/bird camera + reversible render hide | High/critical | Native | E16–E17; restore tokens/camera/visibility; independent preview fallback only with approval |
| Pattern grid navigation and protected natural landscape | High/high | CK + Native | E05/E06/E18, pre-authored corridors/pads/interior, no dynamic navmesh |
| Dynamic reference save bloat | High/high | Native | pool, cap, explicit ownership, compare 20 loops; no orphan force-delete |
| Actor path/quest conflict | High/high | CK/Papyrus | authored path, alias scope, default deny unknown, adapter test; cleanup |
| Template/face compatibility and strict vanilla art | Medium/high | CK | E08; audited intact template/appearance only, no generated art or per-NPC script |
| Animation interruption | High/high | Papyrus | timeout, finally-equivalent stop state machine, no waiting solely event |
| Inventory/gold duplication & missing co-save | Medium/critical | Native | unlimited global ledger, tx IDs/pending reconciliation, save-aware tests, safe mode |
| Long elapsed-time catch-up | High/high | Native | bounded scheduler, deterministic ordering, resume; no per-NPC update |
| Large town exceeds engine budgets | High/high | QA | active actor/objects caps, sim-only distant districts, measured thresholds; city not promised |
| Mod conflict | High/high | CK/QA | minimal masters edits, isolated plot, xEdit audit and optional patches |
| Asset and dependency license | Medium/high | Release | only official asset refs, do not redistribute asset archive/DLL third-party without permission, review fork terms |
| Sandbox exploits | Medium/medium | Designer | explicit mode, no salvage profit, separate rules, test trade loops |
| Feature creep (all industries at once) | High/high | Lead | one complete cheese slice first; add industries via recipe catalog |
| Player uninstall/migration | Medium/critical | Native/QA | no guarantee safe uninstall mid-save, named plugin/FormID stability, versions + backup |

## 4. Decision record
ADR-01 Hybrid vs Papyrus-only: hybrid planned to avoid excessive polling and support persistent core, but P0 can produce limited Papyrus fallback. ADR-02 Authored natural valley and controlled grid: preserve environment and isolate conflicts. ADR-03 strict asset policy: use only installed vanilla resources; virtual intermediates allowed. ADR-04 one settlement first: reduce reference and actor complexity. ADR-05 authoritative ledger: explicit transfers and reconciliation; not physical+virtual double stock. ADR-06 Build Mode top/bird paused, reversible hide, grid drafts, post-resume commit; native gate. ADR-07 no per-actor scripts, seeded vanilla templates; follower guest housing only. ADR-08 no terrain/water deformation or arbitrary claims (removed, not deferred). All are proposals pending user review.
