# Implementation plan v1.1
Sources: ../01_GDD.md, ../02_Requirements.md, ../03_Architecture.md. Existing v1.0 plan revised; all tasks remain planned (no implementation).

## Order
1. P0: test exact runtime and vanilla templates, scenic natural plot, camera + true pause and render-only NPC hiding, grid + global pool. Record E01–09/E16–19. No physical actor disable or terrain editing.
2. P1: author fixed natural valley, protected tiles, top-view planning session, pattern/material catalog, draft/commit after unpause, safe plot persistence.
3. P2: shared unlimited global resource ledger + explicit deposit/withdraw outside build, staged construction, safe player home.
4. P3: original random vanilla-template NPC/bed/job (small home 2 max); vanilla packages, central scheduler, farm/cow. No scripts on individual NPC.
5. P4: dairy and warehouse logistics, weekly sales/gold, unattended simulation and reports.
6. P5: expand production and steward/security/events/reputation.
7. P6: curated parcel expansions, additional pattern variants, home upgrade slots and tested follower return-home adapter. Follower guest independent from workforce.
8. P7: refine camera/hide/footprint/material/house occupancy and protected natural terrain, performance—not terrain/water experiments.
9. P8: release matrix, repeat save/load, packaging, license/compatibility.

## Architecture decisions
- Official assets only; record/data and centralized native logic required. No per-NPC custom scripts. If 'no scripting' is intended for whole mod, confirm native-only logic before implementation; zero procedural logic cannot provide runtime features.
- Pre-authored land/water/navmesh, fixed protected environment. No dynamic terraforming, dynamic water, arbitrary claim.
- Grid patterns with measured tile size, verified doors/route, rotation and variant. Paused draft no debit, no real placement; exit restores camera/controls/visibility and revalidates reservation/commit.
- Render-only hide, no disable/delete actor. Exact pause and camera gate E16/E17 early, user approval if fallback differs.
- One unlimited resource pool per settlement; storage access points are proxies, private player/follower inventory excluded, only explicit deposit/withdraw outside Build Mode.
- Seeded original template roster and max 2 small-home villagers; actual bed slots. Follower stays follower; upgraded home guest cap proposal 0/2/4/8, adapter only if safe.

## Task checkpoints
See todo.md/backlog.csv, 109 planned tasks (original ID numbering preserved, new tasks inserted where dependencies require). Every 2–3 tasks: focused tests, build/compile, actual game smoke when applicable, review findings. Milestone review before starting next phase.

## Pending questions
Exact site, tile size/style variants, upgrade guest capacity and safe vanilla appearance template pool are not yet verified. Confirm whether no scripting applies only to individual NPC or to whole plugin (native central logic required either way). No Skyrim installation/CK/run was inspected. See ../06_Feasibility.md for gates and fallbacks.
