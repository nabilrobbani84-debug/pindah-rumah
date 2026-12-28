# Rencana dan Hasil Pengujian

Terakhir dijalankan 28 Desember 2026. Baris Blender dan Unreal berasal dari 25 dan 27 Desember.

## Ringkasan

| Jenis | Alat | Hasil |
|---|---|---|
| Unit dan fungsional | `Tools/test_core.sh` | 90 dari 90 tes lulus |
| Sanitizer memori dan perilaku tak terdefinisi | `-DPR_SANITIZE=ON` | Lulus, tanpa temuan |
| Simulasi jaringan 4 dan 8 klien | Bagian dari uji inti | Lulus |
| Main bersama versi web | `Web/test_party.mjs` | Lima perjalanan penuh (4, 5, dan 8 orang, dua level, tiga mode) pada jaringan tiruan, termasuk pakaian dan hadiah tiap tamu; claude.ai sungguhan **BELUM DIUJI** |
| Versi web | `Web/test.mjs` | 40 pertandingan penuh, 19 suara, simpanan, rekor, kemajuan, bayangan, dan pemetaan gamepad |
| Lint | `Tools/lint.sh` | Lolos: ESLint, sintaks Python dan bash |
| Playtest bot | `pr_playtest` | 1.020 dari 1.020 perjalanan selesai di dua level dan dua mode |
| Teks | `Tools/check_strings.py` | 262 kunci lengkap dalam 2 bahasa |
| Geometri aset | `Tools/Blender/test_assets.py` | 8 dari 8 lulus untuk 20 aset |
| Berkas FBX | `Tools/Blender/check_fbx.py` | 20 dari 20 lolos: ukuran, LOD, tabrakan, material, UV, normal, tangent |
| Pemeriksaan sintaks modul Unreal | Tiruan API buatan sendiri | 23 berkas lolos di g++ dan clang |
| Kompilasi Unreal | `Tools\Build.ps1` | **BELUM DIJALANKAN** |
| Uji otomasi Unreal | `Tools\RunTests.ps1` | **BELUM DIJALANKAN** |
| Multiplayer dengan klien sungguhan | `Tools\RunLocalMultiplayer.ps1` | **BELUM DIJALANKAN** |
| FPS, memori, GPU | Unreal Insights | **BELUM DIJALANKAN** |
| Paket Windows | `Tools\Package.ps1` | **BELUM DIJALANKAN** |

Modul Unreal juga ditinjau oleh agen kedua yang tidak menulis kodenya. Dua belas temuannya sudah ditangani, kecuali pembatas laju permintaan lobi yang dicatat sebagai pekerjaan lanjutan.

Pemeriksaan sintaks memakai tiruan API yang ditulis untuk proyek ini. Ia menangkap salah ketik, tipe yang keliru, dan aturan UHT yang umum, tetapi tidak membuktikan bahwa kode cocok dengan header Unreal yang asli.

## Playtest bot

Bot tidak curang: mereka memakai input dan permintaan yang sama dengan pemain. Keterampilan rendah berarti lambat bereaksi dan kurang kompak. Mode Cerita, semua bot.

| Level | Keterampilan | Tim | Selesai | Waktu (dtk) | Integritas | Miring maks | Barang jatuh | Skor | Bintang |
|---|---|---|---|---|---|---|---|---|---|
| Kampung Halaman | 0,95 | 4 | 6 dari 6 | 225 | 99,4 | 5,5° | 13,2 | 8.870 | 4,17 |
| Kampung Halaman | 0,95 | 5 | 6 dari 6 | 214 | 98,8 | 6,0° | 8,0 | 9.433 | 5,00 |
| Kampung Halaman | 0,95 | 8 | 6 dari 6 | 213 | 100,0 | 4,6° | 5,5 | 9.449 | 4,83 |
| Kampung Halaman | 0,80 | 4 | 12 dari 12 | 221 | 98,8 | 5,6° | 10,2 | 9.060 | 4,50 |
| Kampung Halaman | 0,80 | 5 | 12 dari 12 | 214 | 98,0 | 6,3° | 8,3 | 9.280 | 4,75 |
| Kampung Halaman | 0,80 | 8 | 12 dari 12 | 213 | 100,0 | 4,8° | 7,6 | 9.379 | 4,83 |
| Kampung Halaman | 0,25 | 4 | 24 dari 24 | 241 | 88,3 | 11,7° | 12,5 | 8.003 | 3,54 |
| Kampung Halaman | 0,25 | 5 | 24 dari 24 | 222 | 92,7 | 6,1° | 13,5 | 8.583 | 3,88 |
| Kampung Halaman | 0,25 | 8 | 24 dari 24 | 222 | 97,7 | 5,8° | 9,6 | 8.988 | 4,42 |
| Jalan Berlumpur | 0,95 | 4 | 6 dari 6 | 186 | 99,8 | 8,0° | 10,3 | 8.642 | 4,00 |
| Jalan Berlumpur | 0,95 | 5 | 6 dari 6 | 183 | 98,2 | 5,2° | 7,2 | 9.202 | 4,67 |
| Jalan Berlumpur | 0,95 | 8 | 6 dari 6 | 171 | 100,0 | 4,4° | 6,2 | 9.569 | 5,00 |
| Jalan Berlumpur | 0,80 | 4 | 12 dari 12 | 187 | 94,5 | 7,3° | 10,2 | 8.564 | 4,08 |
| Jalan Berlumpur | 0,80 | 5 | 12 dari 12 | 184 | 97,3 | 5,7° | 7,5 | 8.992 | 4,33 |
| Jalan Berlumpur | 0,80 | 8 | 12 dari 12 | 173 | 100,0 | 4,7° | 5,8 | 9.583 | 5,00 |
| Jalan Berlumpur | 0,25 | 4 | 24 dari 24 | 208 | 72,9 | 9,0° | 15,8 | 7.129 | 3,04 |
| Jalan Berlumpur | 0,25 | 5 | 24 dari 24 | 196 | 85,0 | 6,8° | 16,8 | 7.997 | 3,46 |
| Jalan Berlumpur | 0,25 | 8 | 24 dari 24 | 189 | 98,9 | 6,8° | 12,0 | 8.979 | 4,25 |

**Yang bisa disimpulkan:** level selalu bisa diselesaikan, tim kecil lebih sulit, dan bot kikuk mendapat nilai lebih rendah.

**Yang belum bisa disimpulkan:** apakah gim ini menyenangkan dan cukup menantang bagi manusia. Skor bot tinggi, jadi ambang bintang kemungkinan perlu dinaikkan setelah uji dengan pemain sungguhan.

## Syarat prototipe yang bisa dimainkan

| Syarat | Status |
|---|---|
| Minimal empat pemain dalam satu sesi pengujian | **BELUM SELESAI**: lulus di simulasi jaringan, belum dengan klien Unreal |
| Rumah bisa diangkat dan dipindahkan | Lulus di simulasi inti |
| Setiap pemain memengaruhi rumah | Lulus di simulasi inti |
| Rumah punya sistem keseimbangan | Lulus di simulasi inti |
| Penjaga berinteraksi dengan perabot | Lulus di simulasi inti |
| Nenek merespons | Lulus di simulasi inti |
| Level pertama bisa diselesaikan | Lulus oleh bot, belum oleh manusia |
| Hasil ditampilkan | **BELUM SELESAI**: layar ditulis, belum pernah dilihat |
| Build berjalan di Windows | **BELUM SELESAI** |

Secara keseluruhan: **BELUM SELESAI**.

## Uji pertama di Windows

Kerjakan berurutan, dan berhenti di kegagalan pertama.

1. `Tools\TestCore.ps1`: inti juga lulus dengan MSVC.
2. `Tools\Build.ps1`: perbaiki error kompilasi dari yang paling atas.
3. `Tools\RunTests.ps1`: empat uji otomasi.
4. Buka editor, tekan Play, pilih Latihan dengan Bot. Selesaikan satu perjalanan sebagai pengangkat dan satu sebagai penjaga.
5. `Tools\RunLocalMultiplayer.ps1 -Clients 3`, lalu ulangi dengan `-Clients 7 -Lag 80 -Loss 5`.
6. Cabut satu klien di tengah perjalanan, lalu sambungkan lagi dari menu.
7. `Tools\Package.ps1`, lalu jalankan hasilnya di komputer tanpa Unreal.
8. Isi [PERFORMANCE_REPORT.md](PERFORMANCE_REPORT.md) dengan angka yang terukur.

## Aturan

- Setiap bug di aturan permainan mendapat tes di `Tests/Standalone` sebelum diperbaiki.
- Perubahan `CarryTuning` atau level wajib melewati playtest tim 4 sampai 8 pada keterampilan 0,25 dan 0,95.
