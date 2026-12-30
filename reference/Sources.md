# Technical sources and evidence boundaries
Research date: 30 December 2026. Sources document tool/API availability and version reports. They do not certify that this mod's design works. Local install, specific assets, exact native offsets, world cells, compatibility and actual performance remain untested. Links are for developer reference; do not redistribute game assets.

- **S1 — SKSE official:** https://skse.silverlock.org/ — official runtime builds. Select matching store/runtime.
- **S2 — SKSE project:** https://github.com/ianpatt/skse64/blob/master/skse64_readme.txt and version post https://www.nexusmods.com/skyrimspecialedition/mods/30379?tab=posts — Steam runtime 1.7.104, maintainer post reporting SKSE64 2.3.1 support; confirm on local install.
- **S3 — Address Library file listing:** https://www.nexusmods.com/skyrimspecialedition/mods/32444?tab=files — lists All in One (1.7.104.0) v13; use correct binary only with library-dependent native plugin.
- **S4 — CommonLibSSE-NG original project and compatibility issue:** https://github.com/CharmedBaryon/CommonLibSSE-NG and https://github.com/CharmedBaryon/CommonLibSSE-NG/issues/106 — community issue reports old stable format incompatibility under 1.7. Validate rather than assume.
- **S5 — candidate continuation:** https://github.com/alandtse/CommonLibSSE-NG — evaluate ng branch, pin inspected compatible commit and license after E01. Related community report about format 5 and unresolved offsets: https://github.com/maglarnet/Dynamic_Terrain_Deformation_Skse/issues/4 — not proof of safe terrain editing.
- **S6 — Skyrim SE Creation Kit:** https://store.steampowered.com/app/1946180/Creation_Kit/ — PC editor, Windows; author game content. Skyrim CK wiki mirror index https://skyrimck.uesp.net/wiki/Landing_page (individual landscape/navmesh pages could not be retrieved during research; inspect CK locally).
- **S7 — xEdit:** https://github.com/TES5Edit/TES5Edit — inspection/record conflict tool. MO2: https://github.com/ModOrganizer2/modorganizer — disposable profiles. Versions must be verified against install.
- **S8 — Papyrus game-clock callback:** https://papyrus.bellcube.dev/skyrimse/script/form/function/registerforsingleupdategametime/ — single game-time update, full player controls precondition.
- **S9 — Cell attachment caveats:** https://papyrus.bellcube.dev/skyrimse/script/objectreference/event/oncellattach/ — documented event and caveat for initially loaded cells; supplement load reconciliation.
- **S10 — AI package evaluation:** https://papyrus.bellcube.dev/skyrimse/script/actor/function/evaluatepackage/ — API with travel/transition caveats.
- **S11 — SKSE serialization/compatibility declarations:** https://github.com/CharmedBaryon/CommonLibSSE-NG/blob/main/include/SKSE/Interfaces.h — reference of interface architecture; old source not recommended as 1.7-compatible build dependency.
- **S12 — PlayIdle:** https://papyrus.bellcube.dev/skyrimse/script/actor/function/playidle/ — important interruption/furniture limitations; don't wait indefinitely for animation.
- **S13 — PlaceAtMe:** https://papyrus.bellcube.dev/skyrimse/script/objectreference/function/placeatme/ — documented spawning primitive; does not establish pathfinding, collision or dynamic terrain editing.

Not sourced as facts: all recipe quantities, worker caps, performance targets, costs, roadmap estimates, specific gameplay taxonomy and proposed data model are design suggestions. Existing engine wiki/primitive docs are evidence of limited mechanisms, not a claim that fully free runtime modifications are supported.

- **S14 — Leveled actor placement:** https://skyrimck.uesp.net/wiki/PlaceLeveledActorAtMe and https://papyrus.bellcube.dev/skyrimse/script/objectreference/function/placeactoratme/ — existing leveled/actor base spawn mechanism, not proof of arbitrary procedural faces. Use audited vanilla-compatible templates with central roster.
- Build mode native menu-pause, camera and render-only hiding remain E16/E17 experiments; no verified in-game support claimed. Dynamic LAND and water creation have been removed from design.
