# Rencana dan Hasil Pengujian

Terakhir dijalankan 25 Desember 2026.

## Ringkasan

| Jenis | Alat | Hasil |
|---|---|---|
| Unit dan fungsional | `Tools/test_core.sh` | 66 dari 66 tes lulus |
| Sanitizer memori dan perilaku tak terdefinisi | `-DPR_SANITIZE=ON` | Lulus, tanpa temuan |
| Simulasi jaringan 4 dan 8 klien | Bagian dari uji inti | Lulus |
| Main bersama versi web | `Web/test_party.mjs` | 4, 5, dan 8 orang selesai pada jaringan tiruan; claude.ai sungguhan **BELUM DIUJI** |
| Playtest bot | `pr_playtest 24` | 360 dari 360 perjalanan selesai |
| Teks | `Tools/check_strings.py` | 208 kunci lengkap dalam 2 bahasa |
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

Bot tidak curang: mereka memakai input dan permintaan yang sama dengan pemain. Keterampilan rendah berarti lambat bereaksi dan kurang kompak. Tiap baris merangkum 24 perjalanan.

| Keterampilan | Tim | Selesai | Waktu (dtk) | Integritas | Miring maks | Barang jatuh | Skor | Bintang |
|---|---|---|---|---|---|---|---|---|
| 0,95 | 4 | 24 | 218 | 99,1 | 6,5° | 8,4 | 9.207 | 4,54 |
| 0,95 | 5 | 24 | 211 | 98,8 | 5,1° | 6,7 | 9.354 | 4,75 |
| 0,95 | 8 | 24 | 210 | 99,8 | 4,6° | 5,2 | 9.514 | 4,92 |
| 0,80 | 4 | 24 | 219 | 98,4 | 7,6° | 8,6 | 8.870 | 4,25 |
| 0,80 | 5 | 24 | 212 | 98,9 | 5,1° | 7,8 | 9.294 | 4,67 |
| 0,80 | 8 | 24 | 213 | 99,7 | 5,2° | 6,2 | 9.394 | 4,83 |
| 0,25 | 4 | 24 | 234 | 88,7 | 10,2° | 11,0 | 8.113 | 3,62 |
| 0,25 | 5 | 24 | 220 | 90,9 | 6,1° | 13,0 | 8.579 | 3,92 |
| 0,25 | 8 | 24 | 222 | 98,4 | 5,7° | 11,2 | 9.069 | 4,33 |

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
