# Test report
No Skyrim, Creation Kit, native build or in-game test conducted yet. All game acceptance criteria NOT_RUN.

For each test record:
| Task | Test/gate | Layer (mock/build/in-game/manual) | Setup/tool versions | Actual observed result | PASS/FAIL/NOT_RUN | Evidence | Notes |
|---|---|---|---|---|---|---|---|
| VF001 | File and historical log inspection | Manual | Windows x64, PowerShell 7.6.9 | 1.7.104.0, SKSE 2.3.1 and five masters on disk | PASS | [Inventory](evidence/phase0/VF001/runtime.md) | 2026-12-30T05:25:59.9096226+07:00 |
| VF001 | T01 supported runtime | In-game | VF001-A runtime staged | No launch or start/load test | NOT_RUN | [Gaps](evidence/phase0/VF001/runtime.md) | User data and Steam isolation pending |
| VF003 | T01 unsupported runtime | Controlled fixture | Guard pending | No execution | NOT_RUN | D-006 | Revisit at E01 |

Never turn a mock/pure test into an in-game PASS. Failed experiments remain FAIL even if an alternative is later accepted. Keep actual logs sanitized. Only VERIFIED task if all applicable row acceptance and required evidence are met or explicitly accepted alternative recorded.

2026-12-30T05:38:08.3460844+07:00 | VF001 profile storage PASS. Database integrity, six independent paths, empty mod and save sets, private INIs and absence of links checked. Nine runtime hashes unchanged. T01 NOT_RUN. See [evidence](evidence/phase0/VF001/runtime.md).

2026-12-30T05:47:02.8080475+07:00 | VF001 backup PASS (129 files, 435,860,157 bytes). Runtime inventory and hash check PASS (100 files, 14,493,281,662 bytes). T01 NOT_RUN. [Post-staging verification](evidence/phase0/VF001/runtime.md#post-staging-integrity-check).

2026-12-30T05:50:48.4961727+07:00 | VF001 Sandbox XML and guest command parse PASS. Two read-only folders, 100 staged files plus signed installer. DISM 3010, restart pending. Guest, Steam sync and T01 NOT_RUN.
