# 02 — Mod requirements

## 1. Target platform and dependencies
| Type | Required or optional | Requirement / verification |
|---|---|---|
| Game | Required | Legal PC Steam Skyrim SE/AE Windows x64, SkyrimSE.exe 1.7.104.0 (reported user runtime). Record executable version, platform, data masters and test profile. No console/Epic/Game Pass support in initial native plan. |
| SKSE | Required for native architecture | SKSE64 2.3.1 supports 1.7.104 (S1–S2). Match loader and runtime DLL, launch through SKSE, inspect logs. |
| Address Library | Required only if chosen native library uses it | Candidate All in One 1.7.104.0 v13 (S3). Confirm versionlib file and resolved IDs; no renamed database/symlink workaround. |
| CommonLibSSE-NG | Build dependency candidate | Use updated fork supporting 1.7.x and Address Library format 5; evaluate alandtse ng branch; pin commit after actual smoke test. Original CharmedBaryon 3.7.0 has reported incompatibility (S4–S5). Check license and compiler requirement; no guarantee fork works until tested. |
| Official masters | Required after inspection | Skyrim.esm, Update.esm; Dawnguard.esm, HearthFires.esm, Dragonborn.esm candidate base dependency set (Hearthfire materials/building system particularly useful). Do not depend on CC items unless optional module. |
| SkyUI/MCM | Optional | Version-specific compatibility verification; baseline uses vanilla dialogs/books/messages/workstations. No third-party UI assets bundled. |
| Mod frameworks | Optional adapters | Follower framework, adoption/player home, animation replacer, survival & economy mods individually tested; do not require all. No runtime animation framework by default; use vanilla. |
| Unofficial patches | Test variant optional | Avoid making unofficial patches master for core. Separate compatibility plugin if needed and authorized. |

No downloader of Bethesda assets is needed. CK references installed official records/meshes. Never distribute extracted NIF, DDS, HKX, WAV, BSA or game masters. Only user-installed custom NPCs can bring their own visual assets; core mod neither creates nor redistributes them.

### Compile and author tools
- Windows 10/11 x64 development/test system and legal game, separate disposable MO2 (or Vortex) profile; restoration saves.
- Creation Kit for Skyrim SE from Steam (S6); verify version can read/save actual local masters; CK worldspace, cells, LAND, navmesh, packages, quests, dialogues, recipes, base forms, ownership, idle furniture. Editor is not an in-game sculpting API.
- xEdit/SSEEdit (S7): plugin inspection, conflict audit, record references, manual review; no automatic deletion of navmesh, no unreviewed aggressive cleaning.
- Optional central bridge only if needed: Papyrus compiler + CK/SKSE script source matching runtime; compiler flags and import paths pinned; compile .psc→.pex; test logs.
- Visual Studio C++ x64 toolchain, current supported standard per fork (candidate VS 2022 C++20/23/MSVC); CMake or project-approved build system, vcpkg/Conan as CommonLib fork requires. Git and dependency lock/pinned commit. C++ smoke build and export/load test must pass.
- Archive packer only for packaging our own scripts/data, optional crash log/profiling tool compatible with 1.7.104. No mandatory Blender/NifSkope/animation creation tool; asset inspection only via CK preview or installed asset viewers, not author new meshes.
- Test inventory: game save backups, baseline profile, modded test profiles, logs (SKSE, plugin, Papyrus), xEdit conflict reports, capture FPS/frame times; maintain reproducible build setup.
- CPU/RAM/GPU: game-capable PC required, development recommendation 16–32 GB RAM and SSD with substantial free space (30 GB+ for tools/test copies separate from game; planning target, measure actual footprint). No custom art pipeline.

## 2. Functional requirement traceability
All IDs link to GDD chapters and task backlog. MUST = target feature requirement; staged according to roadmap. P0/MVP acceptance narrower than long-term feature.

| ID | Requirement | First gate |
|---|---|---|
| FR-01 / G01 | Own dedicated natural valley with flat buildable parcels, rivers/forest/flora and protected natural area; expansion later | P1; P6 expansion |
| FR-02 / G02 | Paused top/bird-view build, hide NPC render-only, grid footprints, material variants, validated commit, residence templates, safe edit/demolish | P1/P2; P6 modular |
| FR-03 / G03 | Material-backed construction stages, vanilla idle/manual + worker delegated, cancel/recovery | P2 |
| FR-04 / G04 | Recruit original seeded vanilla-template generics, no per-NPC scripts; bed/role assignment and capacity | P3; P6 roster extension |
| FR-05 / G05 | Private residence upgrades, safe storage, follower capacity by upgrade and tested return-home adapter | P2; P6 |
| FR-06 / G06 | Farm/livestock→workstation→item, manual/auto equivalent, recipe chain | P3/P4 |
| FR-07 / G07 | Authored river/forest/flora/terrain and fixed protected grid; vanilla decor/path landscaping only | P1/P6 |
| FR-08 / G08 | Weekly visitors and manual/automated trade, finite demand & funds | P4/P5 |
| FR-09 / G09 | Unlimited logical global storage per settlement, all access points share pool; reserve/transfer/consume; no player inventory scan in build mode | P2/P4 |
| FR-10 / G10 | Separate treasury & gold reconciliation, wages/prices, reports | P4 |
| FR-11 / G11 | Bed/food/water/rest/safety/work state, productivity, exit warnings | P3/P5 |
| FR-12 / G12 | Guards, bounded incidents, configurable damage, safe cleanup | P5 |
| FR-13 / G13 | Tier & reputation, unlocks and communication, expansion policies | P5/P6 |
| FR-14 / G14 | Management via board/dialog, queue, policies and optional automation | P2/P5 |
| FR-15 / G15 | Contextual seeded events and resolved outcomes, anti-repeat | P5 |
| FR-16 / G16 | Save/reload/offline simulation, capped processing and idempotent events | P0→all |
| FR-A | Vanilla assets only; original NPCs use verified vanilla appearance templates, without custom actor scripts. External follower assets remain user-installed | Every phase |
| FR-B | Explain camera/pause/hide fallback and other simulated vs functional features | Every phase |

Additional build requirements:
- FR-02A: enter only safe state, top/bird view pan/zoom, grid preview and rotate 90°; 2×2 small residence (max 2), 4×4 chapel, 6×6 mansion, measured tile size TBD.
- FR-02B: true pause/time freeze and render-only hide visible NPCs; preserve quest/AI actor state, camera and visibility; no destructive Disable/Delete, no save mid-draft. Stage confirm, exit pause, revalidate then reserve/commit; cancel leaves state untouched.
- FR-09A: no gameplay cap on global resource storage (integer overflow/storage safety only); explicitly transfer player resources outside build mode. All construction catalog costs read global available/reserved quantities only.
- FR-05A: follower residence slots based on upgrades and real bed markers; candidate 0/2/4/8, no takeover of active follower, capacity check/downgrade safety.
- FR-04A: no random existing named NPC recruitment. Generate original identity/name/skills with random choice among verified official templates; no personal Papyrus script, random reroll or new art. Native central logic + minimal bridge if required (confirm interpretation of no scripting).

## 3. Non-functional requirements (acceptance targets, unbenchmarked)
| ID | Requirement / test |
|---|---|
| NFR-01 | Runtime mismatch refuses initialization before native hooks/writes; log actionable dependency error; no unsupported executable pretends to work. |
| NFR-02 | Data invariants: integer nonnegative available/reserved stock, no gameplay storage cap, bounded safe numeric values, one owner/reservation per unit, one assignment per actor per time, treasury debits/credits reconcile, one effect per event/order. |
| NFR-03 | Save resilience: clean start and existing save (outside quest scenes), repeat load 20 times, 30-day and 365-day jump tests no duplicate actors, goods or payout; schema migration test. |
| NFR-04 | Performance: compare same camera/load order/lighting vs empty plot; target P4 12 workers max active near player, 250 active objects, ≤10% median frame-time regression and ≤20% p95 against baseline. Measure actual hardware, reduce caps if not met. Far simulation bounded; schedule catch-up in chunks, budget initial ≤2 ms main-thread work per frame when processing; no blocking Papyrus loop. |
| NFR-05 | Compatibility: no blanket vanilla actor packages, no deleted navmesh from base masters, no edits to global vanilla vendor lists/timescale, no quest reset. Audit xEdit and CK. |
| NFR-06 | Safety/context: interruption returns player control on all paths; no actors stuck in disabled AI; no private user loot consumed; no silent unbounded reference creation. |
| NFR-07 | UX: top/bird-view planning, grid and material/style catalog accessible via tested keyboard/controller; show reason, available/reserved cost, destructive confirm; no new UI art. |
| NFR-11 | Build mode pause/hide restoration: after enter/cancel/exit/error and save/reload, prior perspective/controls/visibility restored; unchanged game time/ledger/AI, no hidden actor stranded, preview refs not serialized. |
| NFR-08 | Config: reversible automation/needs/threat difficulty; safe pause & maintenance; localization centralized strings (English-first, Indonesian documentation; optional translations). |
| NFR-09 | Packaging: no asset redistribution, dependency licenses/attribution checked; archive contains only our ESP/ESM, PEX/PSC per release policy, DLL/config/data/docs; no duplicates or dev secrets/savegames. |
| NFR-10 | Upgrade: preserve plugin filename/FormIDs after public release; versioned state and migration; backup/migration instructions. No guarantee safe uninstall mid-save; recommend pre-install save. |

## 4. Team requirements & responsibilities
- Lead designer: gameplay rules, scope gates, balancing & acceptance.
- Skyrim CK world designer: terrain, worldspace, prefab layout, navmesh, linked references, furniture, package, quest.
- Papyrus/CK integration developer: dialogue, aliases, vanilla package, event bridge only if needed; no script attached to individual generated NPC.
- C++/SKSE developer: runtime gate, simulation core, serialization, native transforms/placement tests, performance, boundaries.
- QA/release: build reproducibility, test matrix, mod compatibility, profiling, packaging/license review.
- Solo developer may cover all roles; CK+native reverse engineering are distinct skills. No custom asset artist requirement. Use actual game locally for validation; cloud code alone cannot prove visuals/AI.
