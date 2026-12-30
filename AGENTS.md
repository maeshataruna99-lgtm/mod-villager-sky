# Village Factory Simulator — repository operating instructions

## Workflow (Direct Development)
Focus directly on implementing the mod to completion without multi-phase stop gates, Windows Sandbox staging, or multi-file bureaucratic tracking.

1. **Build & implement continuously**: Use `01_GDD.md`, `02_Requirements.md`, `03_Architecture.md`, and `tasks/backlog.csv` as design/feature references. Implement features end-to-end without stopping at Phase 0 or waiting for per-phase approvals.
2. **Offline verification only**: Verify code changes locally using:
   - Pure C++ unit tests (`ctest` / `VillageFactoryTests`) for `native/src/Simulation.cpp`.
   - Python tests (`python -m unittest discover -s tests`) for `tools/valley.py` and binary `VillageFactory.esp` structure.
   - Native Release build (`tools/build-v1.ps1`) producing a clean `VillageFactory.dll` with zero linker/compiler errors.
3. **Owner handles in-game testing**: Do **not** set up Windows Sandbox, stage Steam copies, launch Skyrim, or modify the user's active Skyrim installation/saves. Instead, emit clear structured SKSE logs (`REX::INFO` / `REX::WARN`) for plugin boot, save/load, state transitions, planner/draft actions, and errors so the owner can test in-game and diagnose from `VillageFactory.log`.
4. **Minimal tracking**: Only update `PROJECT_STATUS.md` or `DECISIONS.md` when a major milestone or architectural decision changes. Do not update 8 status files every 2–3 tasks.

## Core Technical Rules
- **Runtime target**: Skyrim SE/AE Steam Windows x64 `1.7.104.0` + SKSE64 `2.3.1` + Address Library v5. Keep runtime version/database guards in `Plugin.cpp`.
- **Vanilla assets only**: Author new ESP records and native C++ logic only. No custom meshes, textures, animations, voices, or per-NPC Papyrus scripts.
- **Pre-authored valley**: `tools/valley.py` generates `VillageFactory.esp` (Birchwater Vale) with fixed natural terrain, river, and cell anchors. No runtime terrain sculpting or dynamic navmesh rebuilds.
- **No-collision / OBND clearance rule**: Never place furniture, props, or structures with overlapping 3D `OBND` bounding boxes (prevents furniture glitching, clipping, and stuck NPCs). Every non-floor prop/furniture placement in `tools/valley.py` and `native/src/World.cpp` must maintain explicit clearance beyond each object's `OBND` footprint (except explicitly composed multi-part fixtures like a fountain basin + centerpiece + water FX or flower inside a planter) and be verified by automated collision checks in `tests/test_valley_esp.py`. Never place flat floor slabs on sloped terrain.
- **Build mode / Planner**: Non-persistent draft state, no material debit while drafting, safe restore on cancel/exit/load, revalidate and commit on confirm.
- **Global storage & save safety**: One unlimited settlement resource pool; explicit player transfers outside Build Mode only; checksummed co-save serialization with read-only lock on corruption.
- **Staging output**: Place ready-to-test deliverables in `out/VillageFactory-v1/` (`VillageFactory.esp` and `SKSE/Plugins/VillageFactory.dll`). Never write directly to live Skyrim `Data` or live saves unless explicitly asked.

## Current handoff

- Start with [PROJECT_STATUS.md](PROJECT_STATUS.md) and the owner’s [in-game checklist](IN_GAME_CHECKLIST.md). Treat build and offline checks separately from in-game results. Use the owner’s structured logs to reproduce and prioritize regressions.
- F6 requests direct two-way travel independently of settlement state. Keep it free of gameplay conditions, including location, claim, discovery, combat and simulation state. Defer only until the game has a loaded player and the blocking menu or transition has cleared. Preserve the return reference and Riverwood fallback. Keep vanilla map rules and Tamriel records intact.
- For runtime regressions, start with `Plugin.cpp` and `World.cpp` for travel, `Planner.cpp` and `BuildPresentation.cpp` for camera/visibility, `ResidentRoutes.cpp` and `tools/valley_nav.py` for paths, `GuestHousing.cpp` for follower beds, and `Storage.cpp` for co-saves.
- Prioritize owner-reported travel and save regressions, then camera restoration, NPC furniture entry/exit, animations, and guest routing. Report verified behaviors and remaining limits in `PROJECT_STATUS.md`. Guest invites apply to dismissed vanilla followers already in the Vale. Preserve follower packages and save ownership.
- Keep the ESP master order and local FormIDs stable. Run `tools/build-v1.ps1` and `tools/run-tests.ps1`, regenerate the ESP when its generator changes, and rebuild the FOMOD with `python -B tools/build_installer.py`. Leave Skyrim and deployment to the owner.
