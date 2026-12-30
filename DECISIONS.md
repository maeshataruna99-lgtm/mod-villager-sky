# Decision log

| ID | Decision | Scope / status |
|---|---|---|
| D-001 | Planning v1.1 is approved design baseline; runtime terrain/water creation removed | Confirmed by owner's project direction |
| D-002 | Only Phase 0 is authorized; later phase requires owner approval | Confirmed task scope |
| D-003 | Original NPCs with vanilla template art and no per-NPC custom scripts | Confirmed baseline; centralized native logic, any central Papyrus bridge requires clarification/approval |
| D-004 | Main phase model route and bounded specialist subagents, no credential/provider changes | Proposed configuration; account availability must be checked |
| D-005 | No exact site, grid tile size, generator templates, engine offsets or follower cap proof yet | Open; derive from tests and owner review |

Append each consequential decision (ID, timestamp, source/owner approval, alternatives, impact, evidence). Phase transition approval must be explicitly recorded here by owner instruction, not inferred from a test pass.

## D-006 | 2026-12-30T05:25:59.9096226+07:00 | VF001 and VF003

The owner delegated the T01 sequencing choice. Verify the supported clean boot, new game and load at VF001. Test rejection of an unsupported runtime with a controlled fixture at VF003/E01, including safe warning and no invalid initialization or hooks. Requiring this guard at VF001 would depend on VF003 through VF002. T01 remains open until both parts pass. All backlog dependencies stand. See [VF001](evidence/phase0/VF001/runtime.md).

## D-007 | 2026-12-30T05:38:08.3460844+07:00 | VF001-A

Owner requested local isolation without modifying live Skyrim. Use a standalone manager database in the workspace, outside the planning tree. Retain the existing-backup-only choice. No live manager registration or launch. See [checks](evidence/phase0/VF001/runtime.md).

## D-008 | 2026-12-30T05:43:22.5715998+07:00 | VF001 backup and test runtime

The owner approved a fresh save backup and separate clean runtime inside VF001-Test. This supersedes the existing-backup-only choice in D-007. Preserve live Skyrim and the mod manager. Keep the private backup outside the game and outside the planning tree. Use the English Steam baseline and SKSE only. Exclude deployed third-party files and optional Creation Club packages. Require isolated user data and Steam sync before launch.

## D-009 | 2026-12-30T05:50:48.4961727+07:00 | Disposable Windows guest

Owner authorized a dedicated Windows environment and delegated the guest Steam installation choice. Use built-in Windows Sandbox with guest-only Steam installation and updates. No host Steam changes, credential transfers, automatic restart or automatic game launch. Require owner sign-in in the guest, Cloud disabled there and offline operation before T01. The in-game checks still require actual observations.

## D-010 | 2026-12-30T06:11:43.6352318+07:00 | P0 through P4 implementation

Owner explicitly approved implementing version 1 through MVP P4 before testing. Use pending deliverables as development inputs in dependency order. P0 through P4 tests, reviews, release and compatibility claims remain pending. This is an implementation exception to D-002, not an approval of completed phases. Keep the verification cursor on P0 and record implementation scope separately. Do not start P5. Do not deploy into the live game.

## D-011 | 2026-12-30T14:52:00+07:00 | Simplified direct development workflow

Owner replaced the multi-phase gate and Windows Sandbox workflow (D-002, D-009) with a direct development workflow. Development proceeds straight to implementation completion, verified offline via pure C++ unit tests (`Simulation.cpp`), Python ESP/script tests (`tools/valley.py` + `VillageFactory.esp`), and clean MSVC Release DLL builds (`tools/build-v1.ps1`). In-game testing is handled directly by the owner using structured SKSE runtime logs (`VillageFactory.log`). No Windows Sandbox setup, Steam staging, or automated game launches.
