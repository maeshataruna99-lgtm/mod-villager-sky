# Known issues / blockers
Initial risks (not yet tested on owner's machine):
- Runtime 1.7.104.0/SKSE64 2.3.1 and native fork compatibility must be verified.
- Actual Windows game, CK/xEdit, compiler version, test profile, official masters and permissions unknown.
- Paused camera and reversible render-only NPC hiding not proven.
- Verified neutral vanilla templates and no-custom-FaceGen constraints need validation.
- Grid/navigation, global resource pool persistence and exact actor behavior require actual in-game tests.
- Codex custom agents and selected model availability depend on installed client/account.
- Confirm whether no scripting means no per-NPC custom scripts (current baseline) or no Papyrus anywhere.

Record blocking task, severity, evidence, next action and owner decision. Do not claim resolved until evidence is available.

## VF001 | 2026-12-30T05:25:59.9096226+07:00 | Blocks P0

[Runtime files and existing logs](evidence/phase0/VF001/runtime.md) match. Need an identified disposable profile A, backup reference and T01 start/load evidence. Keep VF002 on hold. D-006 covers the guard test.

2026-12-30T05:28:34.0985534+07:00 | The specified manager can deploy into live Data on launch. No isolated save/config folders or manager backup directory found. Use the existing backup only, per owner.

2026-12-30T05:38:08.3460844+07:00 | VF001-A has independent settings and storage. No second SkyrimSE.exe or verified recovery save located. The test game directory is empty. Do not route it to the active game.

2026-12-30T05:47:02.8080475+07:00 | D-008 resolves the VF001 backup and separate game directory gaps. Launch remains blocked. No isolated Windows session with verified user directories and independent Steam synchronization was identified. Do not use live Smart Launch.

2026-12-30T05:50:48.4961727+07:00 | VF001 needs Windows restart after enabling Sandbox. Guest Steam authentication, Cloud isolation, read-only Data compatibility and graphics remain untested. No live launch.
