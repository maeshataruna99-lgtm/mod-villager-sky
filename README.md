# Village Factory — Skyrim SE/AE
## Paket perencanaan produksi | Draft v1.1 • 30 Desember 2026

**Status:** desain yang diusulkan untuk persetujuan; belum ada mod, plugin, aset, atau DLL yang dibuat.  
**Target awal:** Skyrim Special Edition/Anniversary Edition PC Steam, Windows x64, runtime 1.7.104.0, SKSE64 2.3.1 (sesuai konfigurasi pengguna).  
**Aturan utama:** 100% aset visual dan audio berasal dari instalasi game resmi; tanpa model, tekstur, animasi, suara, musik, UI art atau mesh baru. Tidak mendistribusikan ulang aset Bethesda. New CK records, data, AI packages dan DLL pusat diperbolehkan untuk menjalankan sistem baru. Tidak ada script kustom yang menempel pada masing-masing NPC generik. Interpretasi sementara: logika mod pusat diperlukan; Papyrus bridge minimal hanya jika diperlukan setelah keputusan teknis, bukan script personal NPC.

## Mulai dari sini
1. [01 — Game Design Document](01_GDD.md): revisi 16 sistem, aturan gameplay, scope, contoh perjalanan.
2. [02 — Requirements](02_Requirements.md): tooling, dependency, staffing, asset rules, persyaratan fungsional dan nonfungsional.
3. [03 — Technical Architecture](03_Architecture.md): subsistem, save, transaksi, engine bridge dan simulasi.
4. [04 — Vanilla Asset Catalog](04_Asset_Catalog.md): daftar kategori objek, animasi, validasi CK dan batasan.
5. [05 — Production Design](05_Production.md): rantai produksi, workshop, pekerja, alat, penyimpanan dan balancing awal.
6. [06 — Engine Research & Risk](06_Feasibility.md): eksperimen, gates, fallback (jangan membuat klaim fitur yang belum terbukti).
7. [07 — Testing & Release](07_Testing.md): skenario QA, performa, kompatibilitas dan definisi selesai.
8. [08 — Roadmap](08_Roadmap.md): milestone, deliverable, taksiran, dependensi dan roadmap per 16 fitur.
9. [tasks/plan.md](tasks/plan.md): urutan kerja dan critical path untuk developer/AI.
10. [tasks/todo.md](tasks/todo.md): backlog yang dapat dicentang, dengan kriteria penerimaan dan verifikasi tiap task.
11. [tasks/backlog.csv](tasks/backlog.csv): backlog yang sama dalam format CSV untuk spreadsheet/issue tracker.
12. [reference/Sources.md](reference/Sources.md): rujukan resmi/komunitas dan apa yang belum bisa dipastikan.

## Rekomendasi produk (keputusan v1.1)
- Satu wilayah alam indah yang sudah dirancang CK: lembah/dataran buildable datar, sungai alami, hutan, flora vanilla, jalan masuk; lanskap dan air tetap, tidak ada terraform sculpt atau dynamic river/lake atau free claim-anywhere.
- Build Mode seperti village planning: kamera top/bird view, pan/zoom, grid, katalog blueprint dan material/style vanilla. Waktu gameplay/AI/produksi dibekukan; NPC aktif disembunyikan secara visual tanpa disable/delete actor. Draft hanya merencanakan, lalu commit tervalidasi setelah keluar pause. Uji kemampuan engine sebelum mengklaim true pause/visual hide.
- Bangunan memiliki footprint (rumah kecil 2×2, tempat ibadah 4×4, mansion 6×6; tile size TBD), snap 90°, akses/keep-clear, rotasi dan dekorasi whitelist. NPC housing: rumah kecil max 2 warga, tipe lain sesuai kapasitas yang ditentukan.
- Global Resource Storage tanpa batas kapasitas gameplay, semua gudang/akses storage terhubung ke ledger tunggal per settlement; build hanya baca resource pool, bukan inventory player. Player dapat transfer eksplisit ke/dari pool. Tetap ada batas ukuran data yang aman.
- Rekrut warga original milik mod dengan variasi random dari pool aset/appearance vanilla yang sudah divalidasi; tanpa script kustom per NPC, tanpa mengambil NPC unik vanilla. Follower bisa tinggal di rumah player sesuai bed/slot dari upgrade; bukan staf otomatis, follower framework dipertahankan.
- MVP: miliki tanah → top-view plan → commit rumah/pen/gudang → material global → bangun manual/worker → rekrut NPC → assign rumah/kerja → produksi susu/keju → pedagang → report → save/load tanpa duplikasi.
- No custom asset dan no dynamic terrain/water editing. Penempatan blueprint functional menggunakan grid, route/corridor dan template interior yang sudah diuji; full dynamic navmesh bukan requirement.

## Keputusan sementara
- Pengembangan dimulai single-player, single settlement; multiplayer bukan lingkup.
- Base game + Dawnguard, HearthFires, Dragonborn sebagai master kandidat; Creation Club tidak wajib.
- MCM/SkyUI merupakan integrasi opsional setelah kompatibilitas dipastikan; menu vanilla merupakan baseline; top-view planning dapat membutuhkan native UI logic menggunakan tampilan vanilla-like tanpa art baru.
- Dedicated land di Tamriel dan dedicated worldspace merupakan dua opsi lokasi; milestone P0/P1 memilih satu dengan uji kompatibilitas. Lokasi dipilih lewat inspeksi CK; hanya plot/parcel yang ditentukan mod.
- Angka balancing, ukuran lahan, cap aktor dan estimasi waktu bersifat target awal, bukan hasil benchmark.
- Tidak ada pemaksaan pengguna mengganti runtime; jika native dependency gagal, stop pada PoC/fallback, bukan mengklaim sudah mendukung.

**Bukan paket instalasi MO2/Vortex.** Ekstrak ZIP sebagai dokumen perencanaan, bukan ke Data folder Skyrim.
