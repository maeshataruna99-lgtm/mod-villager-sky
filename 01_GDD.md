# 01 — Game Design Document
Versi 1.1 — Draft design baseline

## A. Visi dan loop gameplay
Village Factory mengubah sebuah bidang tanah kosong menjadi homestead, perkebunan, pusat produksi, pasar, desa atau kota kecil. Pemain tetap menjadi karakter Skyrim, bukan cursor city builder. Ia bisa memegang palu, bekerja dengan NPC, memasak, merawat hewan, berdagang, bertualang, atau mendelegasikan pengelolaan.

Pilar: kebebasan desain, immersion berbasis interaksi nyata, produksi nyata, penduduk hidup, automation opsional, integrasi dengan Skyrim tanpa mengambil alih quest vanilla. Tidak ada target wajib menjadi kota; sebuah dairy farm kecil bisa menjadi akhir permainan yang sah.

Core loop: survei → top-view plan grid → deposit resource ke global storage → beli/ambil bahan → kerja konstruksi → rekrut → tempat tinggal & tugas → produksi → penyimpanan → penjualan → investasi kembali. Loop tambahan: kontrak, keamanan, perawatan, sosial, dan eksplorasi.

### Mode
- Immersive (default): bahan, durasi, kerja dan animasi aktif; semua aktivitas bisa dibatalkan.
- Assisted: pemain dan pekerja bersama mempercepat pekerjaan.
- Managed: steward menerima kebijakan; NPC mengerjakan pekerjaan; laporan ketika pulang.
- Sandbox: opsi kepemilikan gratis, instant build, no-cost / simplified survival, serangan off. Opsi terpisah; tidak diam-diam mengubah mode lainnya.

### Onboarding
Surat/notice board atau dialog steward memperkenalkan lahan; survei plot, klaim tanah, pilih nama, gunakan storage awal dan build marker. Tutorial sukarela melalui buku, tidak memaksa memulai quest utama. Tidak menambah dependensi DLC Creation Club atau voiced dialogue custom.

## B. 16 sistem inti
Legenda: **MVP** = fungsional pertama; **Core** = perluasan stabil; **R&D** = feature gate berdasarkan uji engine; **Later** = setelah baseline. Semua sistem dipertahankan sebagai target, bukan jaminan implementasi.

### G01 — Authored natural land, territory & ownership
- MVP: satu lembah/dataran alami indah yang didesain CK dengan area bangun datar, sungai alami permanen, hutan, pepohonan, bunga, detail batu, latar gunung, jalan masuk, area sumber daya, padang rumput dan pertanian. Area buildable terpisah dari riparian strip, hutan yang dilindungi, jalan umum, cliff, kolam/sungai, quest vanilla dan batas parcel. Siapkan cadastral grid dan navmesh/corridor sejak editor.
- Worldspace khusus dengan akses dari Skyrim dianjurkan jika Tamriel plot berkonflik; tepat lokasi/ukuran grid ditentukan melalui CK audit; beli deed/sandbox, nama, map marker, return route.
- Core: parcel ekspansi yang sudah disiapkan, district tags residential/commercial/industrial/agriculture/defence, ownership/reward/inheritance alternatif. Later multi-settlement sesuai kapasitas; tidak arbitrary claim-anywhere, tidak runtime LAND/water editing.
- Acceptance: lahan awal cantik dan kosong dari bangunan player, flora alami tetap; perjalanan/navmesh/save aman, satu ownership, grid tidak menutupi area natural protected.

### G02 — Bird-view planning, grid and pattern construction
- Enter build mode dari hotkey/board ketika berada di area sendiri dan aman (bukan combat, dialogue, scripted scene, furniture/killmove/load). Simpan state kamera/input, termasuk perspektif sebelumnya. Kamera top view atau bird view angled, pan, zoom, rotasi 90° tampilan, bounded to parcel. Grid overlay/marker visual, katalog category/variant, preview footprint/cost, global resource available/reserved, role, size dan access. Grid origin dan ukuran tile authored/tested, bukan angka meter fixed sebelum asset audit.
- **Pause & hide:** selama Build Mode gameplay clock, physics/combat/AI/task scheduling/production tidak maju. NPC di area render disembunyikan visual (termasuk follower/dynamic visitors; goal semua NPC yang terlihat), jangan Disable/Delete/MoveTo atau ubah essential/quest AI. Animals optional render hiding. Gunakan render-only suppression yang reversible dan pause-compatible input/camera/menu. Cache prior visibility, restore only changed values on exit/error; no save in draft/transition; test true pause. Jika native pause+camera+hide tidak bekerja, fallback preview di planning view aman dengan simulation freeze, UI/plot-only preview; jelas bahwa full game pause/hidden belum didukung, tidak diam-diam menjanjikan. User review required if fallback changes experience.
- Pattern: definisi rectangle footprint dan clearance/access markers terpisah; 2×2 small house = 2 max warga + 2 beds; 4×4 temple/church (lore Skyrim), no housing; 6×6 mansion (player upgrade). Grid snapping 90° and rotated footprints, coordinates, no overlap, outside/road/water/forest protected tile invalid. Optional decorative free placement only safe whitelist after core.
- Katalog memilih bangunan (residence, warehouse, barn, dairy, market, chapel, mansion) dan style/material wood, stone, nordic/other official prefab variants yang benar-benar tersedia. Style memengaruhi bill of materials/durability only data rules; tidak mengganti mesh textures secara bebas. Tampilkan icon/model jika safe; fallback text + marker without new art.
- Saat paused, draft placement/edit, undo/redo, confirm/cancel; tidak spawn real NPC/building atau debit ledger. Confirm capture plan and exit pause, validate stock/footprint again atomically, reserve global materials and queue stages, publish visual refs only after validated commit during resumed gameplay. Cancel clears preview and restores exact camera/UI/time/visibility. Save completed plan only; no ghost references serialized.
- Build from **global resource storage** only. Build mode shows available/reserved/missing; no scan of player personal inventory. Player imports explicitly outside mode (or before entering from storage interaction). No auto-withdraw gold or materials from player.
- Functional presets use measured vanilla art and template access route/navmesh, predefined pads where necessary; grid can be layout planning only until safe NPC path is proven. No arbitrary height/sculpting or dynamically rebuilt navmesh. Interior templates authored; single-level and bed/workstation path verified.
- NPC house assign resident(s) via housing roster; reject beyond 2 beds small home, no overlapping assignment; upgrade/relocate/demolish requires free beds and cleanup, keep access routes. Move/rotate/dismantle only if safe; salvage once to global storage after validation.
- Acceptance: grid/tile cost and access verified, enter/exit 20 times, NPC hide restore, game clock/stock unchanged during editing, duplicate prevention, invalid placement clear reason, manual controller/keyboard support and no control lock.

### G03 — Immersive construction
- Blueprint → survey/layout → material reservation → foundation → frame → walls → roof → interior → finished. Gunakan vanilla objects sebagai representasi tahap, bukan mesh baru. Tidak semua model memiliki bentuk setengah jadi; gunakan frame/scaffolding/pile yang tersedia.
- Manual: interaksi construction marker mengarahkan player ke lokasi kerja valid; progress lewat siklus idle/furniture yang cocok. Assisted: beberapa NPC mengerjakan task berbeda. Delegated: material dan waktu dikonsumsi selama pekerja tersedia. Sandbox instant opsional.
- Gunakan smithing hammering, wood chopping, mining/pickaxe, sweeping, carrying jika animasi vanilla cocok. Jangan menjanjikan animasi pemasangan papan atau angkat balok spesifik bila tidak tersedia; fallback hammering atau kerja visual terdekat.
- Tools (hammer/saw/axe/pickaxe) ditentukan katalog; model properti vanilla atau equipment. Skills smithing/work skill memengaruhi kecepatan, bukan hasil random tanpa batas. Interrupt combat/dialog/cancel; timeout selalu melepas kontrol.
- Kerja berhenti/blok bila bahan tidak ada, pekerja cedera atau workstation invalid. Restore checkpoint setelah load; progres tidak ganda. Repair/durability konfigurabel. Tidak perlu konsumsi alat permanen kecuali opsi maintenance.
- Acceptance: tahap/biaya berubah sekali, interrupt aman, player tidak terkunci, manual & NPC sama hasilnya.

### G04 — Original procedurally selected villagers, using vanilla NPC appearance
- MVP: original generated villagers belonging to Village Factory only (not recruit named quest NPC or clone unique follower). Candidate roster sampled from curated, verified non-unique vanilla appearance/templates, leveled actor records if applicable. New NPC records may reference compatible race, head parts, outfit/voice and AI packages with no custom animation/head mesh/texture/voice; choose whole verified head/appearance combinations, not arbitrary face parts that cause mismatch. No script attached to individual NPC. Seeded name, skill, profession, appearance selection stored when applicant generated; never reroll resident on reload.
- Engine can select existing leveled actors/templates; no claim that CK offers a generic arbitrary runtime character generator. Do not spawn vanilla hostile or quest-linked template without audited neutral package/faction. If new NPC faces require new FaceGen art, use pre-existing fully matching official appearances and test; otherwise keep roster smaller and ask before any generated asset exception. No custom FaceGen distributed.
- Role and residence use central settlement service, CK AI packages / aliases/factions with no per-actor custom scripts. One active contract/role/bed slot at a time. Recruits join only if housing/bed available (commuter/temp option later).
- Housing roster: small 2×2 home max 2 villagers with beds and safe route, no auto-overcrowd. Larger houses defined via catalog; moving worker releases prior slot atomically. Default 8gh shift; rest/eat/work/leisure using vanilla idles. Central scheduler controls simulated work, not per-NPC polling.
- Roles builder, farmer, herder, miller, dairy artisan, cook, brewer, carpenter, miner, smith, tailor, tanner, fisher, alchemist, merchant, hauler, guard, healer, steward. NPC name/stats/skills are data, no personal quest scripts.
- Player followers/custom followers are separate guest/resident system (G05), never automatically converted into workers. Existing unique vanilla NPC recruitment removed from baseline. Optional adapter only for follower home residence and only tested versions; no taking over an active follower's quest package.
- Acceptance: original citizen persistent identity/appearance, neutral state, one bed/role; dismiss clean, create many candidates without duplicates/facegen issues, package schedule works, no affected vanilla quests.

### G05 — Player home progression and follower residence
- Player can build and upgrade separate private home: cottage → estate → mansion 6×6. Bedroom, player-only storage (excluded from global resource), kitchen, crafting, furnishings, trophy, assigned follower rooms; fixed authored interior templates and vanilla furniture. Private home can be used without running village.
- Proposed upgrade slot limits (tune against asset/bed count): starter cottage 0 follower residence slots (player bed separate); cottage with guest room 2; estate 4; mansion 8. Each follower needs an actual bed, valid door/route and capacity. Small villager house max 2 is separate.
- Assign/dismiss an existing follower to optional residence after slot/eligibility, never clone, change skills, force recruit or convert to staff. Active follower remains follower on adventure; when dismissed/on leave, compatible adapter may guide return to assigned home. If follower framework cannot safely set home, leave their behavior unchanged and clearly mark supported vs unsupported. Keep only mod-owned assignment state; no edits to external scripts or quests.
- Downgrade/demolish blocked while occupied; player must rehouse/remove assigned guests. Family integration only post-MVP proven adapter, children never workers.
- Acceptance: each upgrade unlocks verified beds/slot, overcapacity rejected, follower can follow/adventure and return home with original framework, player items unaffected, removal does not strand followers.

### G06 — Farming, animals & factory
- MVP: farm plot, seed/feed, water supply logis dari lingkungan authored, harvest; sapi, milk, cheese workshop/vanilla cooking work area, recipe dan output. Semua produksi mengikuti G06/G09 dan aturan inventori tunggal.
- Manual: player bekerja di station/plot; hasil sesuai waktu dan bahan, bukan spam activate. Staff otomatis menggunakan task/idle sesuai skill. Offsite progress sama secara logis seperti onsite.
- Core: crops (wheat, cabbage, potato, leek/gourd dan bahan vanilla yang tersedia), soil fertility, moisture, growth stages, weather/season modifier sederhana, fertilizer opsional. Disease/pest berupa event configurable; visual tahap hanya jika vanilla plant models cocok.
- Livestock: pen capacity, feed, water, rest, health, sex/reproduction secara simulasi bila perlu, age/lifespan optional, animal welfare/retirement. Sapi/chicken/goat; produk susu, telur, daging/leather; wool hanya jika ikon/model vanilla yang dapat dipakai secara logis, bukan sheep mesh baru.
- Workstations dan chains rinci di 05_Production. Produk vanilla nyata (cheese wheel, bread, ale, mead, ingot, hide, potion, gear). Intermediate yang tidak ada (milk curd/paper pulp, dll.) sebagai virtual stock atau new MISC/INGR record dengan model vanilla setelah verifikasi, tanpa custom item art. Baseline guna base game art.
- Acceptance: input berkurang, batch selesai sekali, output masuk storage, halt bila input/staff/storage kurang, manual & automated seimbang.

### G07 — Protected natural environment & landscaping
- **Removed permanently from target v1.1:** runtime terrain deformation (raise/lower/flatten/smooth), artificial river/lake creation, dynamic water terrain/collision edits. No feature roadmap/spike to implement them.
- CK creates the beautiful environment once: correct terrain, fixed river/water, trees, flora, cliffs, ambient nature, shoreline route, paths and authored flat parcel. Keep natural rivers/forests/cliffs outside grid; don't place buildings on protected tiles.
- Player can add vanilla paths, fences, bridges only on approved crossings, garden decor and plant trees/bushes on approved decorative tiles; remove only mod-owned placed objects. No deletion of pre-existing natural forest/river/terrain. Natural water supplies logical irrigation/watering, perhaps fishing/verified watermill on authored sites.
- Manual/delegated optional landscaping of placable décor with stored costs and existing vanilla work animation; no digging/land-edit workflow.
- Acceptance: visually attractive, accessible from Skyrim, genuine authored water stays unchanged, keep-out rules enforced; save/load restores only player-owned decor. No dynamic terrain/navmesh claim.

### G08 — Weekly visitors & trading
- Satu window kunjungan tiap 7 hari game; seeded per settlement/week, 0..N tergantung reputasi/stok/akses. Pedagang umum, customer, bulk buyer, innkeeper, adventurer, caravan, noble, recruiter. Spawn visible bila player nearby; bila offsite, tampilkan laporan simulasi. NPC unik vanilla tidak diambil sebagai merchant random.
- Manual: tawaran stok/price quote/negosiasi terbatas, accept/reject, pesan khusus, local shop counter. Harga dasar dari value/recipe economy, supply-demand dan reputasi; price/budget caps. Merchant memiliki cash, quota, order expiry; tidak ada unlimited buyer.
- Automation: merchant/steward diberi allowed SKUs, min price, reserved stock warga, daily budget, kontrak caps. Gaji dan upkeep tetap jalan; cancel kontrak sesuai konsekuensi.
- Acceptance: satu event/week ID, trade atomic dan buyer cap. Menunggu/fast travel/saveload tidak menggandakan transaksi. Visitor pulang/cleanup, fallback jika rute gagal.

### G09 — Global Resource Storage & logistics
- One logical **unlimited global resource pool per settlement**: no slot count, no carry weight, no gameplay capacity cap. All placed warehouse/storage access points connect to same ledger. Separate personal player chests and private follower inventory. Explicit player deposit removes real items then credits pool, withdrawal reverses; resource is not copied into multiple physical containers. No scanning player inventory during build mode.
- Build queue/material reservations, production, residents and merchant all read/write global available/reserved stock. Materials in transit are not spendable twice. Station/work order stores only current batch input buffers/finished output reservations logically. Numerical bounds, data-size limits, validation and batching exist for engine safety, not inventory gameplay limit.
- Optional logistics still meaningful: workers carry raw materials from source to station/progress stage, and produced goods to storage/market; ETA, workload and priority affect throughput; actual represented cargo not duplicated in engine inventory. Shared pool prevents requirement of separate capacity logistics. Manual pickup/deposit, automation uses same ledger. Warehouse placement gives access point and haul role; no arbitrary quantity cap.
- Acceptance: build can use deposited global timber/stone with empty/different player inventory, all access points show same count, insufficient available stock blocked, global balance conserved including transit, no capacity-full rejection within safe numeric bounds; reload/withdraw no duplication.

### G10 — Economy & finances
- Treasury settlement terpisah dari purse player. Deposit/withdraw explicit. Ledger setiap transaksi: wages, supplies, taxes/fees (opsional policy), sale, maintenance, construction. Daily wages, weekly report. Gold menggunakan vanilla gold record saat exchange dengan player; virtual treasury tersimpan.
- Price bands, demand dampening, stock surplus, quality tiers logis jika diperlukan; tidak mengubah harga semua merchant vanilla. Modal awal dan biaya produksi mencegah exploit. Kebangkrutan → pause hiring/production, tunggakan, NPC protest/dismissal; no forced loss of player inventory.
- Acceptance: ledger balance, no negative treasury kecuali debt eksplisit, tidak mencetak gold lewat reload atau salvage.

### G11 — Villager needs & happiness
- Hunger, hydration, rest, health, safety, wage satisfaction, shelter, loyalty/happiness; simplified daily score. Player tidak dipaksa ikut survival; dukungan Survival Mode sebagai integration test, bukan dependency.
- Kebutuhan dipenuhi melalui assigned bed, accessible food/water, work schedule, safety. Worker stop jika absent/sick. Skill/efficiency dipengaruhi state. Chores, tavern, leisure, healer. Warning sebelum resign; death handling aman.
- Acceptance: missing supply causes visible report and measurable lower productivity. Simplified/sandbox mode dapat menonaktifkan penalty tanpa merusak ledger.

### G12 — Security & defense
- Recruit guard, assign watch marker/patrol, provide equipment (item ownership explicit), wall/gates/tower/barracks dengan path valid. Bandit/wolf/thief incident, optionally vampire/dragon danger jika suitable. Tidak memaksa spawn dragon sebelum quest dunia aman.
- Onsite event: bounded encounter di dedicated site. Offsite: abstract outcome berdasar guard/supplies/defense score, configurable damage/theft, never damage vanilla world. No forced permanent fatality in default casual mode; injuries/repairs optional.
- Acceptance: event idempotent, casualties/injuries valid, cleanup encounters, no permanent hostility after event, toggle off truly prevents new threats.

### G13 — Progression & reputation
- Homestead → hamlet → village → town → city (long-term); progression by services/population/stability/production/reputation, not build count only. Unlock plot expansion and roles as optional goals, not hard grind.
- Reputation per region/buyer category improves visitors/contracts; bad fulfillment, low safety reduce trust; slow recovery.
- Player can cap settlement size; city is capacity target only after performance test, not promise.
- Acceptance: tier calculation deterministic and reversible where applicable; UI explains criteria and failure.

### G14 — Management & automation
- Steward board with overview, assignment, priorities, build queue, stock report, wages, policies, alerts and pause toggles. Vanilla messages/dialog/container activation & books initially; MCM settings optional if compatible, no custom UI art/SWF baseline.
- Every primary job has manual/assisted/delegated equivalent as suitable. Automation cannot bypass requirements (budget, staff, material, station, inventory, safety). Policy presets casual/realistic/sandbox.
- While player questing: simulated progress, no mandatory return every week. Clear shortage/debt/visitor logs, summary since last seen.
- Acceptance: change priority and pause/resume safe, actions reflected after load; automation doesn't silently withdraw player gold.

### G15 — Dynamic events
- Contextual seeded events: shortage, pest, sick animal, weather, traveler job request, urgent contract, Jarl order, festival, worker complaint, mineral discovery, theft. Budget & cooldown; nonrepeat on load.
- Accept, decline, ignore/timeout, negotiate; outcomes affect stock, happiness and reputation. Events generated from state with clear conditions, no surprise destruction on default.
- Acceptance: event effects once; cooldown, ignore, timers, quest not stranded, debug history.

### G16 — Background simulation & performance
- When loaded: NPC AI & work visuals reflect schedules; simulation authority remains central. When unloaded: no animation/pathfinding required for throughput. Catch-up relative to in-game time, including wait/sleep/fast travel; bounded, resumable batches.
- Save/load persisted ledger, jobs, progress, week/event IDs, actor mappings and references. No duplicate actor/No double payout. Avoid per-object polling, cap active actors/refs, defer cell spawn and cleanup.
- Safety: unexpected dependency/runtime → block new operations/read-only warning, not half transactions. No unsafe uninstall mid-save guarantee; release instructions require backup.
- Acceptance: parity of onsite/offsite, long jump, repeated save/load and frame-time budget targets per 07.

## C. Example progression
Day 1: own flat plot; build basic residence & shed using timber, nails, fittings and stone. Day 2: recruit one generic worker; assign bed and pen; obtain cow/feed/water. Day 3: manual milk collection; worker moves to dairy station; global resource pool stocks cheese. Day 7: visitor buys within demand, player handles negotiation or steward automatic. Player departs on quests for 2 weeks, then returns to report with sales, remaining food and repairs; no duplicated stock. Later: add mill/bakery, meadery, forge, market, gates and expansion.

## D. Limits and decisions requiring approval
1. Choose exact plot by CK inspection, do not hard-code a coordinate before inspection.
2. Landscape/water runtime editing explicitly removed. Grid tile size, camera/pause method, catalog material variants, follower capacities and actual location must be validated.
3. MVP single settlement, original vanilla-template workers without per-NPC scripts; follower residence adapter only after safe gates. Confirm if 'tanpa scripting' means entire mod (would require native alternative; zero program logic cannot deliver these systems).
4. Balancing numbers and maximum NPCs adjustable after test; never conflate gameplay design with actual tested engine capacity.
5. Full custom placement means functional whitelist; unsupported arbitrary object shapes can be decorative only.
