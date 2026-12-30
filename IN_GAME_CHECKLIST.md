# Checklist uji in-game Village Factory v1.0.0

Gunakan [installer FOMOD terbaru](out/VillageFactory-v1.0.0-FOMOD.zip) pada profil uji terpisah dengan save sekali pakai. Simpan cadangan pasangan `.ess` dan co-save `.skse` sebelum memasang versi baru. Catat tiap butir sebagai **LULUS**, **GAGAL**, atau **BELUM DIUJI**.

## 1. Impor dan boot

- [ ] Impor ZIP sebagai arsip lokal. Setelah FOMOD selesai, pastikan ada `VillageFactory.esp` dan `SKSE/Plugins/VillageFactory.dll` dengan struktur relatif terhadap folder Data. Aktifkan ESP.
- [ ] Pastikan `Skyrim.esm` dan `HearthFires.esm` aktif serta dimuat sebelum `VillageFactory.esp`. Biarkan mod manager menyortir plugin lain. SKSE dan Address Library tidak membutuhkan slot ESP.
- [ ] Pakai Skyrim SE Steam Windows x64 `1.7.104.0`, SKSE64 `2.3.1`, Visual C++ x64 Redistributable, dan basis data Address Library format 5 `Data/SKSE/Plugins/versionlib-1-7-104-0.bin`.
- [ ] Masuk lewat SKSE menggunakan save uji. Cek `[boot] event=loaded`, pendaftaran tombol, dan pesan load. Tekan **F7** untuk membuka papan Village Factory.

## 2. Perjalanan langsung

- [ ] Sebelum membeli deed atau mengambil `Sandbox grant`, tekan **F6**. Pemain tiba di Birchwater Vale tanpa biaya. Tekan **F6** lagi dan pastikan kembali ke titik keberangkatan.
- [ ] Ulangi dari jalan, interior, dan worldspace lain yang sudah dimuat. Coba juga saat combat pada save uji. Klaim, penemuan peta, jam, pekerjaan, transaksi, dan progres desa tidak boleh menghalangi F6.
- [ ] Tekan F6 saat menu terbuka, lalu tutup menu. Perjalanan yang tertunda berjalan sekali. Coba juga dari draft kosong, lalu cek kamera pulih dan draft batal tanpa pengeluaran.
- [ ] Simpan di Vale, muat ulang pasangan save dan co-save, lalu tekan F6. Pastikan titik pulang masih cocok. Bila log menunjukkan `return_fallback`, cek pemain tiba di penanda fast travel Riverwood. Jangan hapus co-save utama untuk memaksa skenario ini.
- [ ] Uji opsi `Travel` atau `Return` dari F7 sebagai jalur tambahan. F6 adalah perintah langsung mod. Ikon peta tetap memakai aturan Skyrim.

## 3. Build Mode dan kamera

- [ ] Klaim lahan dengan deed atau `Sandbox grant`. Catat jam permainan, stok desa, serta kamera dan tampilan NPC sebelum masuk **F7 → Plan**.
- [ ] Pastikan kamera melihat bidang dari atas, mengikuti perpindahan tile, dan berubah pada tiga tingkat zoom melalui `Options`. NPC tersembunyi selama draft. Jam dan stok tetap sama.
- [ ] Coba rotasi, material, undo, redo, tile terlindung dan tile terisi. Posisi tidak valid ditolak. Batalkan dan pastikan perspektif, kontrol, serta tampilan NPC pulih.
- [ ] Konfirmasi bangunan valid. Cek reservasi terjadi sekali setelah menu tutup. Keluar paksa dari menu dan muat ulang save uji dari sebelum draft. Pastikan tidak ada kamera atau NPC yang tertinggal dalam keadaan draft.

## 4. Rute NPC dan animasi kerja

- [ ] Bangun rumah warga dan satu tempat kerja dengan seluruh muka bangunan menghadap baris rute `=`. Pastikan planner menampilkan `NPC route connected`. Uji satu lokasi yang terhubung lewat portal antarsel.
- [ ] Setelah konstruksi selesai, rekrut dua warga dan pastikan mereka mendapat ranjang berbeda. Coba warga ketiga pada rumah yang sama dan pastikan ditolak. Tetapkan shift, peran, dan lokasi kerja.
- [ ] Amati satu pergantian shift. Warga berjalan menuju alat kerja dan kembali ke ranjang yang ditetapkan. Catat apakah mereka berhenti di tepi rute, berputar, menembus objek, atau mencapai furnitur.
- [ ] Amati pekerja konstruksi, petani, dan pekerja dairy ketika masing-masing sampai di alatnya. Uji animasi memalu, menyapu, dan memasak. Cek kontrol tetap responsif dan animasi berhenti setelah siklus atau perubahan konteks. Cocokkan dengan log animasi.
- [ ] Coba lokasi dengan muka tidak terhubung. Planner menampilkan peringatan rute dan log mencatat furnitur atau rute yang belum tersedia. Simulasi produksi tidak boleh menggandakan hasil karena animasi.

## 5. Hunian follower

- [ ] Lewat **F7 → Sites → Use site**, pilih rumah pribadi selesai dengan muka yang terhubung. Cek kapasitas 0 ranjang tamu untuk cottage, lalu 2, 4, dan 8 untuk Guest Cottage, Estate, dan Mansion.
- [ ] Saat follower vanilla aktif berada dekat dan sudah di Vale, arahkan crosshair padanya sebelum membuka F7. Pilih rumah dan `Reserve bed`. Coba reservasi ganda dan kapasitas penuh. Cek follower tetap mengikuti perintah aslinya dan tidak masuk roster pekerja.
- [ ] Berhentikan follower saat masih di Vale, lalu pilih `Invite to bed`. Amati jalur sampai ranjang. Ulangi saat follower aktif atau tidak berada di Vale dan pastikan undangan ditolak. Fitur ini tidak menarik NPC dari worldspace lain.
- [ ] Uji `Release`, perpindahan ke rumah dengan cukup ranjang, dan penolakan perpindahan bila kapasitas kurang.

## 6. Save dan load

- [ ] Catat stok tersedia dan dipesan, tahap bangunan, warga, ranjang tamu, dan lokasi pulang. Simpan, tutup sesi uji, lalu muat ulang. Bandingkan catatan dan cek referensi bangunan serta warga tidak bertambah.
- [ ] Uji simpan sesudah transfer, pesanan kerja, dan reservasi tamu. Muat ulang dua kali. Pastikan stok, hasil kerja, dan reservasi tetap konsisten.
- [ ] Tinggalkan Vale, lewatkan satu shift, lalu kembali. Catat apakah simulasi mengejar waktu yang lewat dan warga kembali ke jadwal.

## Bagian log yang dikirim

Lokasi log adalah `Documents/My Games/Skyrim Special Edition/SKSE/VillageFactory.log`. Sertakan waktu percobaan, nomor butir, lokasi sebelum dan sesudah aksi, serta hasil yang Anda lihat. Ambil sekitar 20–40 baris di sekitar tiap kegagalan dan sertakan semua baris `WARN` yang berkaitan.

| Uji | Bagian log |
|---|---|
| Impor atau boot | Pesan mod manager bila impor gagal, lalu awal `[boot]` dan `[plugin]`. Jika `VillageFactory.log` tidak terbentuk, kirim bagian `skse64.log` yang memuat pemuatan atau penolakan DLL. |
| Perjalanan | `[travel]` dari `requested` sampai `arrived`, `return_fallback`, `unavailable`, atau `arrival_unconfirmed`. |
| Kamera dan draft | `[planner]` dari `opened` sampai `bird_view_applied`, `presentation_restored`, `submit`, `closed` atau peringatan. Sertakan `[board]` bila tombol atau menu gagal. |
| Rute dan kerja | `[route]`, `[animation]`, `[construction]`, dan `[work]`. Cantumkan ID worker dan site yang sama bila terlihat. |
| Follower | `[guest]` dari `home_selected` atau `reserved` sampai hasil undangan, penolakan, atau pelepasan ranjang. |
| Save/load | `[save]`, pesan `kPreLoadGame` dan `kPostLoadGame`, serta `[exchange]` dan `[clock]` jika jumlah stok atau waktu berbeda. |

Hapus nama akun, nama karakter pribadi, dan jalur pribadi dari potongan log bila perlu. Pertahankan versi, waktu, nama event, dan FormID untuk diagnosis.
