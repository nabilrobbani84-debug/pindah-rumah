# Laporan Performa

Baru simulasi inti yang terukur. Target 60 FPS **belum terbukti**, karena gim belum pernah dijalankan di Unreal.

## Terukur

Diukur di Linux 4 inti dengan gcc 13 dan build rilis. Komputer pemain akan berbeda.

| Hal | Hasil | Anggaran |
|---|---|---|
| Satu tick simulasi, 4 sampai 8 pemain, termasuk bot | 4 sampai 6 mikrodetik | 16.667 mikrodetik per frame pada 60 FPS |
| Tick yang sama saat semua inti sibuk | sampai 106 mikrodetik | |
| Snapshot | 69 byte (4 klien), 84 byte (8 klien) | |
| Data turun per klien | 1,36 sampai 1,63 KB/dtk | 100 KB/dtk |

Biaya simulasi server dengan demikian di bawah 1% waktu frame. Beban utama kemungkinan besar ada pada rendering.

## Keseimbangan

`pr_playtest` pada 28 Desember 2026, tonggak 4: keterampilan bot 0,8, tantangan Biasa, 12 seed untuk tiap ukuran tim 4 sampai 8. Rentang di tabel adalah rata-rata tim terendah dan tertinggi. Seluruhnya 2.550 dari 2.550 perjalanan sampai tujuan, termasuk keterampilan 0,25 dan 0,95.

**Mode Cerita.** 900 dari 900 perjalanan sampai tujuan. Kolom terakhir adalah rata-rata rumah roboh per perjalanan.

| Level | Gaya | Bintang | Skor | Waktu | Terpeleset | Roboh |
|---|---|---|---|---|---|---|
| Kampung Halaman | Semua bot | 3,8 sampai 4,8 | 8.635 sampai 9.384 | 208 sampai 234 dtk | 0,0 sampai 0,1 | 0,0 |
| Kampung Halaman | Pemimpin teliti | 3,8 sampai 4,9 | 8.256 sampai 9.471 | 203 sampai 240 dtk | 0,0 | 0,0 sampai 0,2 |
| Kampung Halaman | Pemimpin ngebut | 1,6 sampai 1,9 | 4.908 sampai 5.136 | 204 sampai 256 dtk | 8,4 sampai 10,1 | 0,7 sampai 2,4 |
| Jalan Berlumpur | Semua bot | 3,8 sampai 4,4 | 8.503 sampai 9.145 | 177 sampai 189 dtk | 0,0 sampai 0,2 | 0,0 |
| Jalan Berlumpur | Pemimpin teliti | 3,4 sampai 4,8 | 8.167 sampai 9.330 | 175 sampai 205 dtk | 0,0 sampai 0,1 | 0,0 |
| Jalan Berlumpur | Pemimpin ngebut | 1,2 sampai 3,1 | 4.230 sampai 7.430 | 202 sampai 241 dtk | 17,3 sampai 24,3 | 0,0 sampai 0,9 |
| Penyeberangan Sungai | Semua bot | 4,2 sampai 4,7 | 8.578 sampai 9.201 | 198 sampai 221 dtk | 0,0 sampai 0,2 | 0,0 sampai 0,2 |
| Penyeberangan Sungai | Pemimpin teliti | 3,8 sampai 5,0 | 8.163 sampai 9.442 | 178 sampai 243 dtk | 0,0 sampai 0,8 | 0,0 sampai 1,4 |
| Penyeberangan Sungai | Pemimpin ngebut | 2,2 sampai 2,9 | 6.025 sampai 6.916 | 170 sampai 231 dtk | 5,6 sampai 7,9 | 0,1 sampai 0,8 |
| Kampung Gunung | Semua bot | 2,2 sampai 4,2 | 5.731 sampai 8.862 | 199 sampai 243 dtk | 0,0 sampai 0,2 | 0,0 sampai 1,0 |
| Kampung Gunung | Pemimpin teliti | 2,8 sampai 3,0 | 6.651 sampai 7.380 | 182 sampai 200 dtk | 0,0 sampai 0,1 | 0,0 sampai 0,2 |
| Kampung Gunung | Pemimpin ngebut | 1,3 sampai 1,7 | 4.338 sampai 5.004 | 177 sampai 208 dtk | 6,0 sampai 6,5 | 1,2 sampai 2,2 |
| Kampung Pesisir | Semua bot | 3,8 sampai 4,3 | 8.228 sampai 9.055 | 170 sampai 188 dtk | 0,0 | 0,0 |
| Kampung Pesisir | Pemimpin teliti | 3,2 sampai 3,7 | 7.521 sampai 8.143 | 170 sampai 192 dtk | 0,0 | 0,1 sampai 0,3 |
| Kampung Pesisir | Pemimpin ngebut | 1,1 sampai 1,8 | 4.191 sampai 4.724 | 169 sampai 178 dtk | 0,1 sampai 0,3 | 1,9 sampai 3,8 |

**Balap Waktu.** 900 dari 900 perjalanan sampai tujuan. Waktu akhir sudah termasuk hukuman.

| Level | Gaya | Waktu akhir, tim 4 sampai 8 | Emas, perak, perunggu |
|---|---|---|---|
| Kampung Halaman | Semua bot | 187 sampai 213 dtk | 3:25, 4:00, 5:00 |
| Kampung Halaman | Pemimpin teliti | 182 sampai 202 dtk | 3:25, 4:00, 5:00 |
| Kampung Halaman | Pemimpin ngebut | 261 sampai 328 dtk | 3:25, 4:00, 5:00 |
| Jalan Berlumpur | Semua bot | 163 sampai 207 dtk | 3:00, 3:35, 4:35 |
| Jalan Berlumpur | Pemimpin teliti | 161 sampai 185 dtk | 3:00, 3:35, 4:35 |
| Jalan Berlumpur | Pemimpin ngebut | 228 sampai 279 dtk | 3:00, 3:35, 4:35 |
| Penyeberangan Sungai | Semua bot | 174 sampai 190 dtk | 2:52, 3:25, 4:20 |
| Penyeberangan Sungai | Pemimpin teliti | 153 sampai 176 dtk | 2:52, 3:25, 4:20 |
| Penyeberangan Sungai | Pemimpin ngebut | 217 sampai 245 dtk | 2:52, 3:25, 4:20 |
| Kampung Gunung | Semua bot | 187 sampai 268 dtk | 3:15, 3:50, 4:55 |
| Kampung Gunung | Pemimpin teliti | 170 sampai 220 dtk | 3:15, 3:50, 4:55 |
| Kampung Gunung | Pemimpin ngebut | 241 sampai 267 dtk | 3:15, 3:50, 4:55 |
| Kampung Pesisir | Semua bot | 171 sampai 212 dtk | 3:15, 3:50, 4:55 |
| Kampung Pesisir | Pemimpin teliti | 173 sampai 217 dtk | 3:15, 3:50, 4:55 |
| Kampung Pesisir | Pemimpin ngebut | 239 sampai 258 dtk | 3:15, 3:50, 4:55 |

Pemimpin adalah pemain tiruan yang diikuti bot. Ngebut hampir tidak menghemat waktu, lebih sering merobohkan rumah, dan banyak menjatuhkan barang, sesuai rancangan.

**Yang perlu diperhatikan:** Kampung Gunung dengan tim empat orang paling berat. Bot berketerampilan 0,8 rata-rata meraih 2,25 bintang dan roboh sekali per perjalanan; pada keterampilan 0,25 hanya 1,4 bintang. Perlu dicoba orang sungguhan sebelum diubah.

Penyetelan `CarryTuning`:

- Tonggak 1: `TurnRate` 0,45 rad/dtk dan `ReadyLift` -0,9 ditambahkan. Redaman dan gesekan tiang dibatasi 8% massa per sublangkah supaya rumah ringan tidak bergetar; pada massa pertandingan batas ini tidak tercapai.
- Tonggak 2: `HighLiftDrain` 0,8 ditambahkan. Tanpa itu, mengangkat tinggi terus-menerus tidak ada ruginya dan akar beringin tidak berarti.
- Tonggak 4: batas bahaya turun dari 10° ke 7,5°, karena tiang yang menapak menahan rumah di bawah sekitar 10° sehingga batas lama hampir tidak pernah tercapai. Olengan (`Sway...`) dan hitungan roboh (`Topple...`) ditambahkan. Tim yang hati-hati tetap hampir tidak pernah roboh.

## Beban gambar versi web

Diukur 29 Desember 2026, jendela 320 x 180, pilot otomatis dari awal sampai tujuan, termasuk bayangan. Ini jumlah kerja untuk kartu grafis, **bukan laju frame**.

| Level | Preset | Segitiga | Panggilan gambar | Sebelum tonggak 6 |
|---|---|---|---|---|
| Kampung Halaman | Performa Optimal | 975 sampai 1.106 ribu | 220 sampai 261 | 270 sampai 299 |
| Jalan Berlumpur | Performa Optimal | 815 sampai 1.140 ribu | 204 sampai 325 | 244 sampai 359 |
| Penyeberangan Sungai | Performa Optimal | 775 sampai 1.056 ribu | 182 sampai 236 | 222 sampai 269 |
| Kampung Gunung | Performa Optimal | 952 sampai 1.102 ribu | 181 sampai 223 | 217 sampai 257 |
| Kampung Pesisir | Performa Optimal | 773 sampai 984 ribu | 174 sampai 214 | 215 sampai 247 |
| Kampung Halaman | Kualitas Ultra | 1.557 sampai 1.874 ribu | 358 sampai 400 | 427 sampai 461 |
| Jalan Berlumpur | Kualitas Ultra | 1.259 sampai 1.911 ribu | 323 sampai 513 | 380 sampai 564 |
| Penyeberangan Sungai | Kualitas Ultra | 1.201 sampai 1.786 ribu | 276 sampai 362 | 333 sampai 414 |
| Kampung Gunung | Kualitas Ultra | 1.458 sampai 1.809 ribu | 272 sampai 340 | 329 sampai 394 |
| Kampung Pesisir | Kualitas Ultra | 941 sampai 1.567 ribu | 194 sampai 317 | 322 sampai 369 |
| Kampung Halaman | Paling ringan | 692 sampai 775 ribu | 126 sampai 185 | 154 sampai 210 |

Jumlah segitiga hampir sama karena tidak ada detail yang dikurangi. Angka terendah di Kualitas Ultra terjadi di frame yang memakai ulang bayangan jauh.

| Preset | Gambar dan kanvas | Perkiraan memori gambar |
|---|---|---|
| Paling ringan | mengikuti layar, sampai 1080p di perangkat lemah | sekitar 15 MB pada 320 x 180 |
| Performa Optimal | mengikuti layar | sekitar 108 MB pada 320 x 180 |
| Seimbang, Kualitas Ultra | mengikuti layar | sekitar 393 MB pada 320 x 180 |
| 4K Sinematik | 3840 x 2160, dibaca dari kanvasnya | sekitar 1,45 GB |

Memori dihitung dari ukuran tekstur dan target gambar, bukan dibaca dari kartu grafis.

## Kinerja versi web, sebelum dan sesudah tonggak 6

Diukur 29 Desember 2026 di Chromium pada Linux 4 inti **tanpa kartu grafis**: gambar dihitung prosesor (SwiftShader) pada 640 x 360. Versi lama dan baru dijalankan berselang-seling, satu peramban setiap kali. FPS di sini hanya berguna sebagai perbandingan. FPS, waktu GPU, dan VRAM di kartu grafis atau ponsel sungguhan **BELUM DIUKUR**.

| Ukuran | Kualitas Ultra, sebelum | sesudah | Performa Optimal, sebelum | sesudah |
|---|---|---|---|---|
| Waktu gambar satu frame, tiga putaran | 1.090 ms | 1.026 ms (-6%) | 877 ms | 846 ms (-3,5%) |
| FPS di alat uji ini | 0,92 | 0,97 | 1,14 | 1,18 |
| Kerja prosesor per frame, rata-rata | 4,66 ms | 3,89 ms (-17%) | 3,77 ms | 3,35 ms (-11%) |
| Kerja prosesor per frame, 1% terlama | 8,0 ms | 7,0 ms | 7,3 ms | 6,4 ms |
| Memori sementara per frame | 303 KB | 147 KB (-52%) | 255 KB | 127 KB (-50%) |
| Panggilan gambar di Kampung Halaman | 436 sampai 461 | 390 sampai 399 | 278 sampai 299 | 233 sampai 261 |
| Waktu muat pertama | 17,5 dtk | 21 dtk | 6,5 dtk | 8,6 dtk |

| Jeda | Sebelum | Sesudah |
|---|---|---|
| Halaman macet saat berganti level, Ultra | 266 sampai 485 ms | tidak terukur (di bawah 50 ms), kecuali yang pertama: 57 ms |
| Shader baru yang disusun di tengah badai, Ultra | 10 | 0 |
| Panggilan gambar selama menu Jeda terbuka | terus berjalan | berhenti setelah 1,5 detik |

Pemuatan pertama lebih lama karena semua program gambar dan bentuk kini disiapkan di balik layar pemuatan, bukan di tengah permainan.

| Pemeriksaan | Hasil |
|---|---|
| Gambar lama dan baru dibandingkan piksel demi piksel, Ultra, lima level, siang sampai malam | Selisih rata-rata paling besar 0,029 dari 255 |
| 4K Sinematik, Kampung Gunung saat senja | Selisih rata-rata 0,048 dari 255 |
| Hujan | Hanya letak tetes yang berbeda, karena acak |
| Ukuran gambar 1080p, 1440p, dan 4K, dibaca dari kanvas | 1920 x 1080, 2560 x 1440, 3840 x 2160 |
| 4K di perangkat yang lambat selama 12 detik | Tetap 3840 x 2160 di kedua kebijakan |
| Sebelas kali ganti level, 108 kali ganti pakaian | Geometri dan tekstur tidak bertambah |
| Sepuluh perjalanan penuh berturut-turut di lima level | Memori JavaScript tetap 13,5 sampai 15,1 MB; geometri, tekstur, dan simpul halaman tidak menumpuk |

**Percobaan yang dibatalkan atau diperbaiki.** Salinan bahan versi pertama membuat tanah digambar sebelum benda yang menutupinya, dan waktu gambar naik 4 sampai 25%. Bentuk keduanya, objek turunan, membuat kerja prosesor di Performa Optimal naik sekitar 10%. Yang dipakai sekarang salinan sungguhan dengan urutan gambar yang sama seperti semula.

## Perlu diukur di Windows

| Hal | Perintah | Sasaran |
|---|---|---|
| Waktu frame | `stat unit` | di bawah 16,6 md |
| GPU | `stat gpu`, `ProfileGPU` | di bawah 14 md pada mutu Tinggi |
| Draw call | `stat scenerendering` | di bawah 2.500 |
| Memori | `stat memory`, `memreport -full` | di bawah 4 GB |
| VRAM | `stat rhi` | di bawah 4 GB pada mutu Sedang |
| Jaringan | `stat net` | di bawah 10 KB/dtk per klien |
| Rekaman lengkap | Unreal Insights, `-trace=default,gpu,net` | |

Spesifikasi sasaran yang diusulkan, belum disepakati: Core i5-12400 atau Ryzen 5 5600, RTX 3060 atau RX 6600, RAM 16 GB, 1080p pada mutu Tinggi.

## Yang patut dicurigai lebih dulu

Ini dugaan dari membaca kode, bukan hasil pengukuran.

1. Banyak komponen mesh kecil: rumah, tubuh karakter, dan hewan masing-masing terdiri atas belasan bagian yang bergerak.
2. Bayangan dari padi dan rumput pada mutu Tinggi.
3. Penggambaran ulang Slate setiap frame.
4. Waktu membangun tanah saat level dimuat.

Jangan mengoptimasi sebelum hasil Insights menunjukkan salah satunya memang mahal.
