# 08 — Development roadmap v1.1
This document preserves the v1.1 design milestones. Current implementation and test status are in [PROJECT_STATUS.md](PROJECT_STATUS.md). Use the direct development workflow in [AGENTS.md](AGENTS.md) and the [owner's in-game checklist](IN_GAME_CHECKLIST.md).

## Milestones
| Phase | Deliverable | Exit criteria | Indicative engineering effort* |
|---|---|---|---|
| P0 — Feasibility | Runtime E01; E02–09 and E16–19 spikes (camera/pause/hide/grid/pool) | Version proof, attractive terrain candidate, documented PASS/FAIL; pause/hide fallback requires owner approval | 3–7 person-weeks |
| P1 — Natural land + Build Mode | Authored river/forest/flora and flat parcels; claim; paused bird-view draft/grid/catalog, material variants, safe commit | T02–03,T20–21,T31–33; exact restore; no land/water edit | 4–7 |
| P2 — Global storage + home + construction | Unlimited pool, shared access points, post-resume reservation, home template and stages | T04,T07,T27,T34; no inventory scan in Build Mode | 4–7 |
| P3 — Original villagers + farm | Seeded vanilla-template candidates, housing max 2 for small home, bed/role/schedule, cow/farm | T05,T08,T13,T35,E08; no per-NPC scripts | 4–7 |
| P4 — MVP dairy village | Dairy/aging, transfer, weekly visitor/manual-auto sale, treasury, catch-up | Complete cheese slice, T09–12,T18–19,T24,T34 | 5–9 |
| P5 — Core settlement | More industries, steward, needs, defense, tiers and events | T13–17; tested policies and guards | 6–12 |
| P6 — Expansion & compatibility | Additional validated grid blueprint variants, parcels/multi-site, home upgrades and follower residence adapters | T06,T20–21,T26,T29,T33,T35,T36; only tested integrations | 6–12 |
| P7 — Build/Housing polish | Improve bird-view controls, material/grid catalog, natural decor/protected region validation, housing UI and scale | T31–36 and perf; no dynamic terrain/water/navmesh research | 2–5 |
| P8 — Release hardening | Beta, migration, balancing, compatibility, archive, guides | T01–36 applicable, xEdit, no critical bugs, verified limits | 4–8 |

*Rough unbenchmarked planning estimates. P0–P4 ~20–37 person-weeks for first playable slice; P0–P8 ~38–74 person-weeks for proposed full content. Actual scope depends on native pause/camera, UI, NPC appearance and AI, load order and performance; solo part-time may take much longer. Re-estimate after early prototypes. Eliminating engine terrain/water R&D removes unbounded research, not all technical complexity.

## Individual feature roadmap (all 16 requirements)
| Feature | P0–P4 minimum | P5/P6 expansion | P7 polish |
|---|---|---|---|
| G01 Land | E05, P1 authored attractive natural valley + claim/grid | P6 curated parcels/multi-site | protect routes/natural tiles |
| G02 Building | E02/E03/E16–E18, P1 paused bird-view draft, grid patterns/material, P2 home | validated variants and modular decor only safe | camera controls, grid catalog/access |
| G03 Construction | E04, P2 stages/manual, P3 worker | P5 repairs | UI clarity |
| G04 Recruitment | E08, P3 seeded original vanilla templates, max 2 small house | more audited templates/roles | housing roster checks |
| G05 Player home | P2 private home and guest beds data | tested upgrade and compatible follower guest residence | downgrade/guest recovery |
| G06 Farm/factory | P3 farm/cow, P4 dairy | R01–R16 chains | balance |
| G07 Natural environment | E05–06, P1 fixed river/forest/flora and paths | decor/gardens/approved crossings | keep-out audit |
| G08 Visitors | P4 deterministic weekly offer/sale | contracts/reputation | test |
| G09 Logistics/storage | E19, P2 global pool, P4 haul/delivery | multi-site explicit transfers | large-count/transaction tests |
| G10 Economy | P4 treasury/wages/prices | policy/quality/demand | balance |
| G11 Needs | P3 bed/food/rest | P5 richer need scores | housing support |
| G12 Security | no destructive MVP incidents | P5 guards/configurable raids | test |
| G13 Progression | report in MVP | tier/rep/expansion | caps |
| G14 Automation | P2 board/P4 auto | P5 manager/policies | UI clarity |
| G15 Events | weekly visitor seeded | P5 contextual events | test |
| G16 Simulation | P0 runtime/save/clock; every phase | profiling scale | pause/hide/stress |

## Critical path
Runtime + pause/camera/grid/hide/pool spikes → scenic authored plot and pre-authored paths → top-view preview → global materials and staged construction → NPC template recruitment/bed assignment → farm → dairy → sale/treasury → away simulation → core → follower home upgrades → polish & release. Fallbacks E16–E17 require user review if true pause/hide design cannot be met. Do not add dynamic land/water generation.

## MVP release checklist
- [ ] Claim beautiful natural parcel, fixed river/forest/flora and flat plot; no dynamic LAND/water edit.
- [ ] Enter bird/top build mode safely; paused game, no active NPC rendering (reversible), responsive grid, select pattern and material/style; exit restores state. Confirm applies after resuming; cancel no debits or refs.
- [ ] 2×2 small home/warehouse and valid other pattern buildings, costs sourced from global storage with empty player inventory; all access markers same unlimited pool.
- [ ] Staged vanilla animation/manual and worker-assisted construction; no actor/player lock.
- [ ] Recruit original generic NPC with verified vanilla template; assign home (max 2 small house) and job; no custom individual script.
- [ ] Cow→milk→cheese→storage→weekly sale, both manual and auto; report/away/save without duplicates.
- [ ] All required gates and performance/asset/compatibility tests passed or accepted explicit fallback.

## Tracking
Use `tasks/todo.md` and `tasks/backlog.csv` as design references. The owner runs in-game checks and reports failures with the checklist and logs. Agents fix confirmed regressions, run the offline tests, and update the FOMOD. Keep substantive status and design decisions in `PROJECT_STATUS.md` or `DECISIONS.md`.
