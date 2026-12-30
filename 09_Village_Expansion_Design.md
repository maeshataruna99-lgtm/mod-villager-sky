# 09 — Village Expansion Design (Level 1 to Level 5 MAX)

Dokumen ini mendefinisikan sistem progresi dan ekspansi desa **Birchwater Vale** dari **Level 1 (Homestead)** sampai **Level 5 (Grand Vale / MAX)** di atas grid `24×24` (`TileSize = 640`, tanpa perubahan terrain/LAND runtime).

## 1. Ringkasan Level 1 → Level 5

| Level | Nama | Ring Buildable (`x,y`) | Max Bangunan | Max Worker | Buyer Budget Cap | Bonus Harga | Blueprint Baru Terbuka |
|---:|---|---|---:|---:|---:|---:|---|
| 1 | Homestead | `7..16` (`10×10`) | 10 | 2 | 150g | +0% | `Villager house`, `Player cottage`, `Warehouse`, `Wheat field`, `Path`, `Fence`, `Garden` |
| 2 | Hamlet | `5..18` (`14×14`) | 24 | 4 | 350g | +0% | `Cow pen`, `Dairy workshop`, `Market` |
| 3 | Village | `3..20` (`18×18`) | 48 | 6 | 750g | +5% | `Guest cottage` (2 follower), `Chapel` |
| 4 | Town | `2..21` (`20×20`) | 84 | 9 | 1,500g | +10% | `Estate` (4 follower) |
| 5 | Grand Vale (MAX) | `1..22` (`22×22`*) | 128 | 12 | 3,000g | +15% | `Mansion` (6×6, 8 follower) |

*\*Ring terluar (`x=0`, `x=23`, `y=0`, `y=23`) dan koridor jalan utama (`y=12`) tetap `Protected` / `Route` di semua level.*

## 2. Syarat Naik Level

| Transisi | Syarat Bangunan Selesai | Syarat Worker | Syarat Penjualan Kumulatif | Biaya Treasury |
|---|---|---:|---:|---:|
| Lv 1 → Lv 2 | ≥ 1 `Warehouse`, ≥ 1 `Villager house`, ≥ 1 `Wheat field` | ≥ 1 | 0g | 300g |
| Lv 2 → Lv 3 | ≥ 1 `Cow pen`, ≥ 1 `Dairy workshop`, ≥ 1 `Market` | ≥ 3 | 300g | 800g |
| Lv 3 → Lv 4 | ≥ 1 `Chapel`, ≥ 3 `Villager house` | ≥ 5 | 1,500g | 2,000g |
| Lv 4 → Lv 5 | ≥ 1 `Estate`, ≥ 5 `Villager house`, ≥ 2 `Market` | ≥ 8 | 4,000g | 5,000g |

Mode Sandbox menyediakan opsi `UpgradeVillage(state, /*freeSandbox=*/true)` untuk membuka level berikutnya secara gratis saat pengujian.

## 3. Kontrak API (`native/src/Simulation.h`)
- `MaxVillageLevel = 5`
- `State::level` (`1..5`), `State::lifetimeSales`
- `GetLevel(uint8_t level)` -> `const LevelDef&`
- `RequiredLevel(Blueprint)` -> `uint8_t`
- `CheckUpgrade(const State&)` -> `UpgradeCheck`
- `UpgradeVillage(State&, bool freeSandbox = false)` -> `Result`
- Error baru: `Error::LevelLocked`, `Error::MaxLevel`; Ledger reason baru: `Reason::Expansion`.
