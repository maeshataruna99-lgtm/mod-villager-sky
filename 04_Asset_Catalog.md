# 04 — Vanilla-only asset plan
No custom assets = use existing official game art/audio and animation. New data records (quest, recipe, NPCBase with vanilla appearance, activator, named item using official model, object placement, LAND/navmesh authored in CK) are implementation records, not new visual/audio assets. No new mesh/textures/animations/voices/UI graphics. Names below are categories/examples, NOT verified EditorIDs or FormIDs; developer must inventory local game masters in CK/xEdit.

| Catalog group | Vanilla candidate references | Usage / restrictions |
|---|---|---|
| Building shell | farmhouses, Nord/Whiterun/Riften/Solitude architecture kits, Hearthfire build parts | Include only official modular pieces matching seams/collision. Presets reliable first. |
| Foundation/paths | stone walls, stone floor, dirt/road statics, wooden platforms, steps | May simulate terrain elevation; not LAND editing. Check NPC path and walk collision. |
| Roofs/walls | vanilla architecture pieces, beams/timber, stone walls, wooden wall sections | Snap offsets measured from local geometry. Avoid unsupported scale. |
| Doors and interiors | vanilla doors, farmhouse/cottage interior kits, bed, chairs/tables, shelves, fireplace | CK-authored linked navmesh and marker; furniture collision/animation validation. |
| Construction visual | log piles, lumber stacks, crates, sacks, scaffold/wooden frame if available, smithing tools | Stage representations; do not make new animation or mesh. If no partial part, use clutter and enabled prefab. |
| Farm | plant objects wheat, cabbage, potato, leek, gourd, harvestable plants; fences, dirt planting surface | Verify harvest/reset behavior, art available by growth state; virtual growth if unavailable. |
| Livestock | cows/chickens/goats, pen fence, trough, hay, stable, existing buckets | Vanilla animal race/base/outfit; spawn capped; milk/egg availability audited. |
| Dairy | tables, cooking pot, buckets/barrels, shelves, cheese wheels/wedges | Workshop assembled from vanilla objects; no bespoke cheese animation or machine. |
| Grain/bread | grain mill where supported, sacks, cooking/baking oven from official content, tables | If oven idle not suitable, use cooking pot/work table. |
| Mead/ale | barrels, bottles, tankards, tavern furniture, cooking area | Fermentation virtual timed batch, no liquid physics. |
| Lumber | vanilla sawmill furniture and log pile, chopping block, wood axe, stacks | Saw animation may require actual furniture/link setup; use only if verified. |
| Smithing/mining | forge, anvil, smelter, workbench, grindstone, ore vein, mining pickaxe | Native interaction for player where appropriate; curated recipes, not modify vanilla globally. |
| Textile/leather | tanning rack, bench/table, sacks, clothing/hide, existing fabric-style meshes if any | No bespoke loom/spinning model. Workbench/tanning idle representative; fiber/wool virtual if needed. |
| Alchemy/jewelry | alchemy lab, jewelry forge, ingots, gems, potions | Use vanilla forms/recipes approved in catalog; no potion duplication. |
| Fish/paper/food | fishing props/official fish where installed, barrels/crates, paper/book objects; cooking area | Fishing CC not required; optional if present; papermaking virtual intermediate/work table. |
| Market/logistics | market stalls, chests, barrels, sacks, carts, horse, baskets, counters | Carts static decor unless actual movement proven; use stock ledger. |
| Water/landscape | terrain textures in CK, flora/rocks/trees, pond/river/stream/ waterfall forms as available, bridges/retaining walls | Fixed authored river/water terrain and natural flora; no runtime edit or new water mesh/physics. Protect natural riparian areas. |
| Security/public | watch towers, palisades, gate, guard gear, beds, shrine/tavern assets | Separate guard packages, keep access and collision valid. |
| UI and audio | vanilla message/dialog, book, container, existing work sounds, optional already-installed MCM | No custom SWF/audio/voice/music. Silent/text dialogue if appropriate; allow read time. |
| Workers & visitors | vanilla head parts, races, outfits, body, voice type, idle/furniture | Seeded original resident identity with curated complete non-unique vanilla appearance/template/leveled record candidates; no custom per-NPC scripts or custom FaceGen. Audit actual actor behavior and matching face geometry; reject unsuitable hostile/quest templates. No arbitrary runtime face generation promise. If strict official appearance prevents acceptable new actor, stop and ask rather than distribute new FaceGen. No clone of unique NPC. |

## Initial grid blueprint manifest (proposed, measure CK bounds before fixing tile size)
| Blueprint | Pattern | Purpose | Candidate capacity |
|---|---:|---|---|
| Warehouse access shed | 2×2 | global pool access/haul point | unlimited global pool; not private chest |
| Small villager home | 2×2 | residence, beds and safe door route | max 2 villagers |
| Medium house | 3×3 | residence (optional) | 4 tested beds, proposal |
| Chapel / temple | 4×4 | faith/leisure, vanilla architecture | no residential slots |
| Player cottage | 2×2 | player private home | player bed; guest 0 until upgrade |
| Estate upgrade | 4×4 | larger player home | proposed 4 follower beds if validated |
| Mansion | 6×6 | top-tier player residence | proposed 8 follower beds if validated |
| Dairy workshop | 3×3 | food work station | measured worker slots |
| Stall | 1×2 | market | one vendor slot |
| Cow pen | 3×3 | livestock | measured animal pen capacity |

Grid footprint includes blueprint envelope, not exact art size. Validate clearance from doors, adjacent grid and path; no rotating/scaling visual asset beyond safe transforms. Material choices wood/stone/nordic styles map to actual different vanilla assets if available; do not promise recolor/material swap not supported by existing resources. Overlay/input logic can be native; do not author new UI art.

## Animation matrix (candidate, test required)
| Action | Preferred vanilla behavior | Fallback / effect |
|---|---|---|
| Hammering/building | smithing/workbench/anvil idle or suitable hammer idle | work marker + timed progress; no exact bespoke assembly |
| Carry materials | vanilla work/carry idle only if prop attachment compatible | walk with visual representation/nearby material pile, abstract delivery |
| Cut trees/lumber | wood chopping block / sawmill furniture | timed chopping at safe node |
| Place garden/path décor | suitable vanilla work idle | timed effort at marker; no terraforming |
| Farming | harvest/plant/work idle or activate plant | timed interaction with growth stage |
| Animal care/milking | suitable vanilla crouch/work idle if available | interact at pen marker, timed collection; disclose approximation |
| Cheese/bread/food | cooking furniture/idle, table work | activate station, timed recipe |
| Smith/tan/alchemy | native station animation | authorized timed work |
| Commerce | counter lean, greet/sandbox idle/dialog | interaction on stall; transaction in UI |
| Rest/leisure | bed, chair, tavern/sweep/sandbox | idle marker |
| Interrupted action | combat/input takeover, explicit cancel, timeout | release controls, reset only mod-owned state; no infinite wait for animation event |

The function PlayIdle has interruption caveats (S12); actual set of playable IDs must be inspected. No scripted forcing of all NPC idles every frame.

## Catalog manifest fields
ID, category, vanilla plugin, local FormID, EditorID, model path (reference only), DLC required, width/depth/height, grid footprint, rotation/clearance, material variants/cost, bed/resident/follower guest slots, snap anchors, collision verified, nav class, compatible idle/furniture, material recipe, stage group, ownership, placement limits, tested runtime, status, notes.
- Start with at least 3 placeable prefab buildings, 5 decor items, 1 bed, 1 warehouse, 1 fence/pen, 1 cooking station, 1 stall, 1 crop/animal.
- In CK inventory search official form lists; check object preview, furniture entry/exit, assigned package, LOD/collision, ownership, reset behavior. Record exact IDs after inspecting actual local masters; no guessed hex IDs.
- Use installed masters as dependencies, never extract/repack game files for distribution.
- Asset acceptance: no missing textures/purple surfaces, no invisible collision blocking route, no animation/control lock, no unaudited external master. Audit all mod-added file extensions and references.
