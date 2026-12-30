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
- **Build mode / Planner**: Non-persistent draft state, no material debit while drafting, safe restore on cancel/exit/load, revalidate and commit on confirm.
- **Global storage & save safety**: One unlimited settlement resource pool; explicit player transfers outside Build Mode only; checksummed co-save serialization with read-only lock on corruption.
- **Staging output**: Place ready-to-test deliverables in `out/VillageFactory-v1/` (`VillageFactory.esp` and `SKSE/Plugins/VillageFactory.dll`). Never write directly to live Skyrim `Data` or live saves unless explicitly asked.
