# Phase 0 status

**0/17 verified.** P0 authorized. Runtime files and historical logs inspected 2026-12-30T05:25:59.9096226+07:00. No game launch.

| Task | Objective | Dependencies | Status | Gate evidence |
|---|---|---|---|---|
| VF001 | Lock target runtime profile | — | IN_PROGRESS | [NOT_RUN](evidence/phase0/VF001/runtime.md) |
| VF002 | Inventory authoring tools and dependency licenses | VF001 | NOT_STARTED | NOT_RUN |
| VF003 | Native bootstrap smoke E01 | VF002 | NOT_STARTED | NOT_RUN |
| VF004 | Compare authored natural valley and worldspace E05 | VF002 | NOT_STARTED | NOT_RUN |
| VF005 | Catalog starter assets | VF002,VF004 | NOT_STARTED | NOT_RUN |
| VF006 | Place/ref persistence spike E02 | VF003,VF005 | NOT_STARTED | NOT_RUN |
| VF007 | NPC access spike E03 | VF004,VF006 | NOT_STARTED | NOT_RUN |
| VF008 | Vanilla animation spike E04 | VF005 | NOT_STARTED | NOT_RUN |
| VF009 | Fixed natural river and protected landscape E06 | VF004,VF005 | NOT_STARTED | NOT_RUN |
| VF010 | Transaction persistence spike E07 | VF003 | NOT_STARTED | NOT_RUN |
| VF011 | Original vanilla template roster spike E08 | VF002,VF007 | NOT_STARTED | NOT_RUN |
| VF012 | Clock catch-up spike E09 | VF003,VF010 | NOT_STARTED | NOT_RUN |
| VF101 | Paused top/bird camera spike E16 | VF003,VF006 | NOT_STARTED | NOT_RUN |
| VF102 | Render-only NPC hiding spike E17 | VF101,VF011 | NOT_STARTED | NOT_RUN |
| VF103 | Grid footprint and nav access spike E18 | VF005,VF007,VF009 | NOT_STARTED | NOT_RUN |
| VF104 | Unlimited pool proof E19 | VF010,VF101 | NOT_STARTED | NOT_RUN |
| VF013 | Record P0 gate decisions | VF006,VF007,VF008,VF009,VF010,VF011,VF012,VF101,VF102,VF103,VF104 | NOT_STARTED | NOT_RUN |

Resume **VF001** after Windows restarts. Start VF001-A.wsb, verify guest-only Steam and user data isolation, then run T01 clean start/load. Backup, VF001-A storage and runtime file checks passed. See D-006 for the guard check. VF002 is on hold.

## Phase gate
- P0 review: NOT_REVIEWED
- Owner approval to start P1: not given
- Record E01–E09/E16–E19 results and evidence; stop at VF013 for owner review.
