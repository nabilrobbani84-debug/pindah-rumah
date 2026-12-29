# Rencana dan Hasil Pengujian

Terakhir dijalankan 29 Desember 2026. Baris Unreal berasal dari 25 dan 27 Desember.

## Ringkasan

| Jenis | Alat | Hasil |
|---|---|---|
| Unit dan fungsional | `Tools/test_core.sh` | 163 dari 163 tes lulus |
| Sanitizer memori dan perilaku tak terdefinisi | `-DPR_SANITIZE=ON` | Lulus, tanpa temuan |
| Simulasi jaringan 4 dan 8 klien | Bagian dari uji inti | Lulus |
| Main bersama versi web | `Web/test_party.mjs` | Sembilan perjalanan penuh (4, 5, dan 8 orang, lima level, empat mode, cuaca pilihan) dan satu jalur Tanpa Akhir pada jaringan tiruan, termasuk pakaian, hadiah tiap tamu, dan tamu yang terputus di tengah jalur; dua jendela browser untuk kedua mode baru; claude.ai sungguhan **BELUM DIUJI** |
| Ruang lintas situs | `Web/test_room.mjs` | Tiga perjalanan penuh lewat peniru Cloudflare: sambungan berkedip, server dihidupkan ulang, dan halaman dimuat ulang di tengah jalan; kode salah, ruang penuh, tab ganda, kiriman terlalu besar, dan asal halaman yang tidak diizinkan |
| Papan peringkat | `Web/test_board.mjs` | Waktu server sama sampai angka terakhir untuk empat perjalanan; rekaman palsu, rusak, dan milik orang lain ditolak; jatah kiriman, pergantian pekan, dan server yang tertidur |
| Empat browser | `Tools/four_browsers.js` | Penyeberangan Sungai selesai dalam 204 detik lewat peniru Cloudflare, dengan jeda jaringan 15 sampai 230 ms yang berbeda untuk tiap orang. Orang dengan jaringan terburuk memuat ulang halaman di tengah jalan dan kembali dalam 3 detik. Hasil sama di keempat layar, tanpa lompatan mundur |
| Server di Cloudflare sungguhan | `npx wrangler deploy` | **BELUM DIJALANKAN** |
| Versi web | `Web/test.mjs` | 70 pertandingan penuh di lima level, 26 suara, delapan cuaca, rumah roboh dan dibangun lagi, simpanan, rekor, kemajuan, aturan Mode Tantangan, kode jalur dan pergantian etape, bayangan, pemetaan gamepad, pilihan grafis, kebijakan resolusi, ukuran kanvas, saran, peringatan, dan pemantau kinerja |
| Gambar versi web | Playwright, dilihat satu per satu | Lima level; cerah, hujan deras, badai, kabut; siang, sore, senja, malam; semua preset dan setelan paling ringan; etape Tanpa Akhir di kelima alam; ponsel tiruan. Tanpa galat di konsol |
| Setelan grafis | Playwright | Pilihan utama dan preset diterapkan dan tersimpan; 4K menghasilkan kanvas 3840 x 2160 dan tidak turun walau perangkat lambat; saran muncul dan bisa diterapkan |
| Kinerja versi web | Playwright, versi lama dan baru berselang-seling | Prosesor, waktu gambar, memori, pergantian level, shader baru, dan sesi panjang; lihat [PERFORMANCE_REPORT.md](PERFORMANCE_REPORT.md) |
| Gambar tidak berubah | Perbandingan piksel lama dan baru | Lima level, siang, senja, malam, hujan, kabut, dan badai |
| Layar awal versi web | Playwright | Tujuh ukuran layar dari 360 × 640 sampai 1920 × 1080, dua bahasa: tidak ada yang terpotong atau bergeser, tombol minimal 44 piksel; papan ketik, gamepad tiruan, dan dua jendela main bersama sampai layar hasil |
| Raut dan gerak tubuh | Playwright, dilihat satu per satu | Sepuluh raut dan empat gerak dari dekat; sorak di tujuan pada tiga preset, siang, senja, dan malam |
| Musik | Uji inti dan pencampuran luring | Lima lagu tanpa bunyi pecah, puncak di bawah 0,57. **Belum didengar orang** |
| Dua belas tokoh | Playwright | Semuanya bisa dipilih dan masuk permainan tanpa galat |
| Laju frame dan VRAM versi web | Kartu grafis sungguhan | **BELUM DIUJI** |
| Lint | `Tools/lint.sh` | Lolos: ESLint, sintaks Python dan bash |
| Playtest bot | `pr_playtest` | 2.400 dari 2.400 perjalanan Cerita dan Balap Waktu selesai; 7.200 perjalanan Tantangan dan 300 jalur Tanpa Akhir tanpa ada yang macet |
| Teks | `Tools/check_strings.py` | 576 kunci lengkap dalam 2 bahasa |
| Geometri aset | `Tools/Blender/test_assets.py` | 8 dari 8 lulus untuk 21 aset |
| Berkas FBX | `Tools/Blender/check_fbx.py` | 21 dari 21 lolos: ukuran, LOD, tabrakan, material, UV, normal, tangent |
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

| Level | Keterampilan | Tim | Selesai | Waktu (dtk) | Integritas | Miring maks | Barang jatuh | Roboh | Skor | Bintang |
|---|---|---|---|---|---|---|---|---|---|---|
| Kampung Halaman | 0,95 | 4 | 6 dari 6 | 237 | 97,8 | 6,2° | 11,5 | 0,0 | 8.331 | 3,83 |
| Kampung Halaman | 0,95 | 5 | 6 dari 6 | 223 | 97,2 | 6,1° | 8,7 | 0,0 | 9.039 | 4,50 |
| Kampung Halaman | 0,95 | 8 | 6 dari 6 | 222 | 99,4 | 5,2° | 8,2 | 0,0 | 9.332 | 5,00 |
| Kampung Halaman | 0,80 | 4 | 12 dari 12 | 234 | 96,5 | 6,1° | 12,0 | 0,0 | 8.635 | 3,83 |
| Kampung Halaman | 0,80 | 5 | 12 dari 12 | 224 | 96,1 | 6,1° | 10,4 | 0,0 | 9.009 | 4,25 |
| Kampung Halaman | 0,80 | 8 | 12 dari 12 | 223 | 98,3 | 5,8° | 8,9 | 0,0 | 9.015 | 4,33 |
| Kampung Halaman | 0,25 | 4 | 24 dari 24 | 253 | 89,9 | 14,2° | 12,8 | 0,1 | 7.967 | 3,46 |
| Kampung Halaman | 0,25 | 5 | 24 dari 24 | 234 | 92,2 | 11,9° | 11,2 | 0,0 | 8.516 | 3,79 |
| Kampung Halaman | 0,25 | 8 | 24 dari 24 | 231 | 97,8 | 5,8° | 9,3 | 0,0 | 9.000 | 4,29 |
| Jalan Berlumpur | 0,95 | 4 | 6 dari 6 | 198 | 90,2 | 6,0° | 11,7 | 0,0 | 8.195 | 3,67 |
| Jalan Berlumpur | 0,95 | 5 | 6 dari 6 | 189 | 97,7 | 6,9° | 7,8 | 0,0 | 8.426 | 3,50 |
| Jalan Berlumpur | 0,95 | 8 | 6 dari 6 | 182 | 100,0 | 6,8° | 7,7 | 0,0 | 9.362 | 4,83 |
| Jalan Berlumpur | 0,80 | 4 | 12 dari 12 | 187 | 94,9 | 8,4° | 11,5 | 0,0 | 8.617 | 3,92 |
| Jalan Berlumpur | 0,80 | 5 | 12 dari 12 | 187 | 96,2 | 6,6° | 7,4 | 0,0 | 8.503 | 3,83 |
| Jalan Berlumpur | 0,80 | 8 | 12 dari 12 | 180 | 100,0 | 5,9° | 8,2 | 0,0 | 9.145 | 4,42 |
| Jalan Berlumpur | 0,25 | 4 | 24 dari 24 | 209 | 82,2 | 8,8° | 18,1 | 0,0 | 7.331 | 3,08 |
| Jalan Berlumpur | 0,25 | 5 | 24 dari 24 | 199 | 83,7 | 6,8° | 17,1 | 0,0 | 7.516 | 3,21 |
| Jalan Berlumpur | 0,25 | 8 | 24 dari 24 | 194 | 98,5 | 7,0° | 12,4 | 0,0 | 8.754 | 4,12 |
| Penyeberangan Sungai | 0,95 | 4 | 6 dari 6 | 204 | 96,5 | 4,6° | 5,7 | 0,0 | 9.002 | 4,50 |
| Penyeberangan Sungai | 0,95 | 5 | 6 dari 6 | 202 | 97,8 | 4,3° | 8,7 | 0,0 | 9.191 | 4,67 |
| Penyeberangan Sungai | 0,95 | 8 | 6 dari 6 | 204 | 100,0 | 4,6° | 5,5 | 0,0 | 9.193 | 4,67 |
| Penyeberangan Sungai | 0,80 | 4 | 12 dari 12 | 214 | 92,9 | 12,8° | 6,5 | 0,2 | 8.550 | 4,17 |
| Penyeberangan Sungai | 0,80 | 5 | 12 dari 12 | 207 | 97,7 | 7,4° | 7,1 | 0,0 | 9.074 | 4,50 |
| Penyeberangan Sungai | 0,80 | 8 | 12 dari 12 | 208 | 99,6 | 4,9° | 6,1 | 0,0 | 9.067 | 4,42 |
| Penyeberangan Sungai | 0,25 | 4 | 24 dari 24 | 267 | 67,9 | 22,0° | 14,5 | 1,2 | 6.133 | 2,42 |
| Penyeberangan Sungai | 0,25 | 5 | 24 dari 24 | 227 | 87,4 | 11,1° | 10,5 | 0,1 | 7.895 | 3,46 |
| Penyeberangan Sungai | 0,25 | 8 | 24 dari 24 | 227 | 96,6 | 9,6° | 6,8 | 0,1 | 8.538 | 4,00 |
| Kampung Gunung | 0,95 | 4 | 6 dari 6 | 245 | 54,2 | 12,3° | 11,2 | 0,8 | 5.644 | 2,00 |
| Kampung Gunung | 0,95 | 5 | 6 dari 6 | 204 | 85,3 | 7,3° | 8,3 | 0,0 | 8.107 | 3,33 |
| Kampung Gunung | 0,95 | 8 | 6 dari 6 | 205 | 95,1 | 6,5° | 11,2 | 0,0 | 8.743 | 4,17 |
| Kampung Gunung | 0,80 | 4 | 12 dari 12 | 243 | 49,1 | 14,2° | 11,0 | 1,0 | 5.731 | 2,25 |
| Kampung Gunung | 0,80 | 5 | 12 dari 12 | 208 | 87,2 | 8,0° | 8,0 | 0,0 | 8.201 | 3,75 |
| Kampung Gunung | 0,80 | 8 | 12 dari 12 | 207 | 95,6 | 7,8° | 8,1 | 0,0 | 8.850 | 4,25 |
| Kampung Gunung | 0,25 | 4 | 24 dari 24 | 283 | 49,3 | 15,6° | 11,4 | 2,2 | 4.411 | 1,42 |
| Kampung Gunung | 0,25 | 5 | 24 dari 24 | 236 | 94,9 | 9,5° | 11,5 | 0,0 | 7.448 | 3,08 |
| Kampung Gunung | 0,25 | 8 | 24 dari 24 | 245 | 96,3 | 9,8° | 9,5 | 0,0 | 7.592 | 3,29 |
| Kampung Pesisir | 0,95 | 4 | 6 dari 6 | 195 | 89,4 | 9,7° | 18,2 | 0,0 | 8.473 | 3,83 |
| Kampung Pesisir | 0,95 | 5 | 6 dari 6 | 183 | 88,8 | 7,5° | 13,2 | 0,0 | 8.571 | 4,00 |
| Kampung Pesisir | 0,95 | 8 | 6 dari 6 | 183 | 97,6 | 7,4° | 11,5 | 0,0 | 9.058 | 4,50 |
| Kampung Pesisir | 0,80 | 4 | 12 dari 12 | 188 | 91,0 | 9,3° | 15,0 | 0,0 | 8.228 | 3,75 |
| Kampung Pesisir | 0,80 | 5 | 12 dari 12 | 183 | 89,0 | 8,3° | 14,2 | 0,0 | 8.362 | 4,00 |
| Kampung Pesisir | 0,80 | 8 | 12 dari 12 | 181 | 97,8 | 6,6° | 11,8 | 0,0 | 8.883 | 4,25 |
| Kampung Pesisir | 0,25 | 4 | 24 dari 24 | 202 | 83,3 | 15,1° | 14,4 | 0,3 | 7.676 | 3,29 |
| Kampung Pesisir | 0,25 | 5 | 24 dari 24 | 186 | 88,8 | 8,5° | 13,6 | 0,0 | 8.304 | 3,67 |
| Kampung Pesisir | 0,25 | 8 | 24 dari 24 | 186 | 98,4 | 7,7° | 12,2 | 0,0 | 8.759 | 4,08 |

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
