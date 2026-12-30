# Project status

Workflow D-011. The owner handles all in-game verification.

## Village Factory v1.0.0

The updated [FOMOD archive](out/VillageFactory-v1.0.0-FOMOD.zip) contains the
Release x64 DLL, regenerated Birchwater Vale ESP and installation instructions.
Release build, CTest SimulationTests and ten Python tests passed. The packaged
DLL and ESP match the output files byte for byte.

The Build Mode planner identifies a connected frontage. Fixed navmesh aprons
extend from the corridor to bed and work fixture positions. Residents request
paths to actual placed references. Near arrival, residents can request bed
activation or a vanilla hammering, sweeping or cooking idle. Work presentation
has a bounded duration and leaves the simulation authoritative.

Use F7 and Sites to select a completed private residence. Then use its site menu
to manage guest beds. The cottage, guest cottage, estate and mansion support 0,
2, 4 and 8 guest beds. Aim at a nearby active vanilla follower when opening F7
to reserve a bed. An explicit invitation can route a dismissed guest already in
the Vale. Invitations leave active follower orders and quest packages untouched.
Guest reservations use a separate co-save record. Existing co-saves without
that record start with an empty guest roster.

## Manual verification pending

Skyrim was not launched. Validate actual path completion, furniture entry and
exit, work animations, guest invitations and save recovery in a disposable
save. The guest adapter does not bring followers back from other worldspaces.
Inspect the route, animation, guest and save events in VillageFactory.log.

## Offline mod manager import and dependency audit

Ran the local manager core's ZIP/FOMOD installer against the final archive
using a temporary database in memory and an isolated extraction directory
under build/manager-import. Both installed payloads matched the original
package bytes. No deployment, profile sync or game process was started.

The plugin declares Skyrim.esm and HearthFires.esm. Quarried stone uses a
HearthFires record. Local FormIDs were preserved after adding the master.
Removed the empty Tamriel worldspace and cell overrides and their trailhead
marker. Travel through F7 and the Birchwater Vale marker remain available.

The manager sorter put VillageFactory.esp after the five official masters
in the tested load order. A second sort with HearthFires removed flagged
the missing master. The manager accepted the x64 DLL on 1.7.104.0 and
rejected 1.6.1170. Read-only checks confirmed SKSE 2.3.1, database format 5
for 1.7.104.0 and all required Visual C++ DLLs. CTest and ten Python tests passed.

## Direct travel and owner test checklist

F6 queues travel to Birchwater Vale or to the saved point of departure.
It bypasses the management board and settlement simulation. A blocking
menu or transition defers the request. A missing return reference uses
the verified Riverwood fast travel marker. The vanilla map keeps its
own travel rules.

The Release build, CTest, ten Python tests, and fresh offline FOMOD import
passed. The ESP was unchanged. [IN_GAME_CHECKLIST.md](IN_GAME_CHECKLIST.md)
covers owner verification and incident log collection. Agent handoff is in
[AGENTS.md](AGENTS.md). No game session was started.
