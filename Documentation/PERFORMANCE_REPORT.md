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

`pr_playtest` pada 29 Desember 2026, tonggak 7: keterampilan bot 0,8, tantangan Biasa, 12 seed untuk tiap ukuran tim 4 sampai 8. Rentang di tabel adalah rata-rata tim terendah dan tertinggi. Cerita dan Balap Waktu: 2.400 dari 2.400 perjalanan sampai tujuan, termasuk keterampilan 0,25 dan 0,95.

**Mode Cerita.** 900 dari 900 perjalanan sampai tujuan. Kolom terakhir adalah rata-rata rumah roboh per perjalanan.

| Level | Gaya | Bintang | Skor | Waktu | Terpeleset | Roboh |
|---|---|---|---|---|---|---|
| Kampung Halaman | Semua bot | 3,8 sampai 4,8 | 8.635 sampai 9.384 | 208 sampai 234 dtk | 0,0 sampai 0,1 | 0,0 |
| Kampung Halaman | Pemimpin teliti | 4,0 sampai 4,8 | 8.616 sampai 9.410 | 203 sampai 254 dtk | 0,0 sampai 0,1 | 0,0 |
| Kampung Halaman | Pemimpin ngebut | 1,5 sampai 2,0 | 4.619 sampai 5.246 | 203 sampai 278 dtk | 8,6 sampai 9,1 | 0,3 sampai 2,6 |
| Jalan Berlumpur | Semua bot | 3,8 sampai 4,4 | 8.503 sampai 9.145 | 177 sampai 189 dtk | 0,0 sampai 0,2 | 0,0 |
| Jalan Berlumpur | Pemimpin teliti | 3,6 sampai 4,9 | 8.106 sampai 9.497 | 174 sampai 201 dtk | 0,0 | 0,0 |
| Jalan Berlumpur | Pemimpin ngebut | 1,6 sampai 2,8 | 4.235 sampai 7.206 | 202 sampai 258 dtk | 17,4 sampai 20,8 | 0,0 sampai 0,8 |
| Penyeberangan Sungai | Semua bot | 4,2 sampai 4,7 | 8.550 sampai 9.201 | 198 sampai 221 dtk | 0,0 sampai 0,2 | 0,0 sampai 0,2 |
| Penyeberangan Sungai | Pemimpin teliti | 3,9 sampai 4,8 | 8.416 sampai 9.384 | 178 sampai 200 dtk | 0,0 sampai 0,1 | 0,0 sampai 0,2 |
| Penyeberangan Sungai | Pemimpin ngebut | 2,1 sampai 3,1 | 5.782 sampai 7.285 | 167 sampai 211 dtk | 5,5 sampai 5,9 | 0,2 sampai 0,8 |
| Kampung Gunung | Semua bot | 2,2 sampai 4,2 | 5.731 sampai 8.862 | 199 sampai 243 dtk | 0,0 sampai 0,2 | 0,0 sampai 1,0 |
| Kampung Gunung | Pemimpin teliti | 2,5 sampai 3,2 | 6.688 sampai 7.483 | 184 sampai 203 dtk | 0,0 | 0,0 sampai 0,3 |
| Kampung Gunung | Pemimpin ngebut | 1,2 sampai 1,7 | 4.298 sampai 4.721 | 177 sampai 193 dtk | 5,2 sampai 6,6 | 1,7 sampai 2,5 |
| Kampung Pesisir | Semua bot | 3,8 sampai 4,3 | 8.228 sampai 9.055 | 170 sampai 188 dtk | 0,0 | 0,0 |
| Kampung Pesisir | Pemimpin teliti | 3,2 sampai 3,8 | 7.543 sampai 8.261 | 170 sampai 192 dtk | 0,0 | 0,0 sampai 0,1 |
| Kampung Pesisir | Pemimpin ngebut | 1,1 sampai 1,5 | 4.167 sampai 4.823 | 167 sampai 186 dtk | 0,0 sampai 0,2 | 2,0 sampai 4,2 |

**Balap Waktu.** 900 dari 900 perjalanan sampai tujuan. Waktu akhir sudah termasuk hukuman.

| Level | Gaya | Waktu akhir, tim 4 sampai 8 | Emas, perak, perunggu |
|---|---|---|---|
| Kampung Halaman | Semua bot | 187 sampai 213 dtk | 3:25, 4:00, 5:00 |
| Kampung Halaman | Pemimpin teliti | 182 sampai 207 dtk | 3:25, 4:00, 5:00 |
| Kampung Halaman | Pemimpin ngebut | 266 sampai 404 dtk | 3:25, 4:00, 5:00 |
| Jalan Berlumpur | Semua bot | 163 sampai 207 dtk | 3:00, 3:35, 4:35 |
| Jalan Berlumpur | Pemimpin teliti | 161 sampai 192 dtk | 3:00, 3:35, 4:35 |
| Jalan Berlumpur | Pemimpin ngebut | 226 sampai 283 dtk | 3:00, 3:35, 4:35 |
| Penyeberangan Sungai | Semua bot | 174 sampai 190 dtk | 2:52, 3:25, 4:20 |
| Penyeberangan Sungai | Pemimpin teliti | 155 sampai 180 dtk | 2:52, 3:25, 4:20 |
| Penyeberangan Sungai | Pemimpin ngebut | 216 sampai 236 dtk | 2:52, 3:25, 4:20 |
| Kampung Gunung | Semua bot | 187 sampai 268 dtk | 3:15, 3:50, 4:55 |
| Kampung Gunung | Pemimpin teliti | 172 sampai 217 dtk | 3:15, 3:50, 4:55 |
| Kampung Gunung | Pemimpin ngebut | 244 sampai 268 dtk | 3:15, 3:50, 4:55 |
| Kampung Pesisir | Semua bot | 171 sampai 212 dtk | 3:15, 3:50, 4:55 |
| Kampung Pesisir | Pemimpin teliti | 162 sampai 203 dtk | 3:15, 3:50, 4:55 |
| Kampung Pesisir | Pemimpin ngebut | 252 sampai 273 dtk | 3:15, 3:50, 4:55 |

Pemimpin adalah pemain tiruan yang diikuti bot. Ngebut hampir tidak menghemat waktu, lebih sering merobohkan rumah, dan banyak menjatuhkan barang, sesuai rancangan.

**Yang perlu diperhatikan:** Kampung Gunung dengan tim empat orang paling berat. Bot berketerampilan 0,8 rata-rata meraih 2,25 bintang dan roboh sekali per perjalanan; pada keterampilan 0,25 hanya sekitar 1,4 bintang. Perlu dicoba orang sungguhan sebelum diubah.

**Mode Tantangan.** Tingkat kesulitan 0,6. Bintang rata-rata dengan pemimpin teliti di tiap level, lalu rentang pemimpin ngebut. Lulus butuh dua bintang.

| Aturan | Kampung Halaman | Jalan Berlumpur | Penyeberangan Sungai | Kampung Gunung | Kampung Pesisir | Pemimpin ngebut, semua level |
|---|---|---|---|---|---|---|
| Hujan Seharian | 4,2 sampai 4,8 | 3,8 sampai 4,9 | 4,2 sampai 4,7 | 2,9 sampai 3,2 | 3,4 sampai 3,8 | 1,0 sampai 3,8 |
| Tanpa Kuda-kuda | 1,8 sampai 2,3 | 1,0 sampai 1,2 | 2,0 sampai 2,8 | 1,8 sampai 2,3 | 2,8 sampai 3,4 | 1,0 sampai 1,8 |
| Belum Sarapan | 3,8 sampai 4,7 | 3,6 sampai 4,6 | 3,8 sampai 4,7 | 2,2 sampai 3,2 | 3,2 sampai 3,8 | 1,0 sampai 2,8 |
| Lumbung Penuh | 3,9 sampai 4,5 | 3,8 sampai 4,7 | 4,1 sampai 4,7 | 2,7 sampai 3,1 | 3,2 sampai 3,5 | 1,1 sampai 2,9 |
| Kayu Tua | 4,0 sampai 4,9 | 3,6 sampai 4,8 | 3,6 sampai 4,8 | 2,5 sampai 3,2 | 2,8 sampai 3,6 | 1,0 sampai 3,0 |
| Lantai Licin | 3,3 sampai 4,5 | 3,7 sampai 4,5 | 3,6 sampai 4,2 | 2,3 sampai 2,9 | 2,9 sampai 3,6 | 1,0 sampai 2,8 |
| Hari Pasar | 3,7 sampai 4,3 | 3,8 sampai 4,7 | 3,5 sampai 4,0 | 2,3 sampai 3,0 | 2,7 sampai 3,4 | 1,0 sampai 2,9 |
| Satu Kesempatan | 4,1 sampai 4,9 | 3,7 sampai 4,8 | 3,2 sampai 4,8 | 2,2 sampai 3,0 | 2,3 sampai 3,8 | 0,0 sampai 2,9 |

Dari 7.200 perjalanan, 6.978 sampai tujuan. Sisanya 222, semuanya di Satu Kesempatan karena rumahnya roboh: 11 dari 300 untuk semua bot, 18 dari 300 untuk pemimpin teliti, dan 193 dari 300 untuk pemimpin ngebut.

Tanpa Kuda-kuda di Jalan Berlumpur paling sulit. Pemimpin teliti di tabel berjalan dengan laju 90% dan hampir tidak pernah lulus. Dengan laju 70%, tim 4, 5, 6, dan 8 lulus di 9 sampai 12 dari 12 percobaan, sesuai petunjuk di layarnya.

**Mode Tanpa Akhir.** 20 kode jalur untuk tiap ukuran tim. Nilai tengah etape dan jarak, dengan jarak terpendek dan terjauh. Semua 300 jalur berakhir sendiri.

| Tim | Semua bot | Pemimpin teliti | Pemimpin ngebut |
|---|---|---|---|
| 4 | 4 etape, 481 m (148 sampai 892) | 8 etape, 1.037 m (690 sampai 1.289) | 2 etape, 243 m (136 sampai 369) |
| 5 | 8 etape, 1.001 m (764 sampai 1.216) | 8 etape, 1.003 m (525 sampai 1.218) | 2 etape, 255 m (122 sampai 343) |
| 6 | 9 etape, 1.100 m (580 sampai 1.209) | 9 etape, 1.069 m (566 sampai 1.257) | 3 etape, 324 m (132 sampai 383) |
| 7 | 10 etape, 1.260 m (853 sampai 1.343) | 9 etape, 1.127 m (891 sampai 1.354) | 2 etape, 303 m (158 sampai 507) |
| 8 | 10 etape, 1.248 m (752 sampai 1.294) | 9 etape, 1.117 m (803 sampai 1.420) | 3 etape, 349 m (136 sampai 600) |

Pemimpin yang hati-hati bertahan sekitar 18 sampai 19 menit, yang ngebut 4 sampai 6 menit. Tim empat orang yang seluruhnya bot paling mudah tumbang.

**Bot macet yang ditemukan dan diperbaiki.** Pengukuran pertama Mode Tantangan menemukan delapan perjalanan tim empat orang yang tidak pernah selesai: bot yang lama tersesat memegang lalu melepas pegangan terdekat tanpa henti. Percobaan perbaikan pertama memindahkan masalahnya ke 19 perjalanan lain, karena bot juga kembali ke tempat bawaannya setiap kali pemimpin terpeleset. Setelah keduanya diperbaiki, seluruh pengukuran di atas diulang dan tidak ada lagi yang macet.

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

## Laporan "masih terasa lag", sebelum dan sesudah

Diukur 29 Desember 2026 pada 640 x 360 tanpa kartu grafis (SwiftShader), satu peramban setiap kali, meter ke-60, waktu tersingkat dari empat gambar. Hanya untuk perbandingan. FPS di perangkat sungguhan **BELUM DIUKUR**.

| Preset, level, jam | Sebelum | Sesudah |
|---|---|---|
| Paling ringan, Kampung Halaman, siang | 474 ms | 329 ms (-31%) |
| Performa Optimal, Jalan Berlumpur, siang | 684 ms | 565 ms (-17%) |
| Performa Optimal, Kampung Gunung, malam | 628 ms | 522 ms (-17%) |
| Seimbang, Penyeberangan Sungai, siang, hujan | 929 ms | 742 ms (-20%) |
| Seimbang, Kampung Halaman, malam | 820 ms | 636 ms (-22%) |
| Kualitas Ultra, Kampung Halaman, siang | 869 ms | 721 ms (-17%) |
| Kualitas Ultra, Kampung Pesisir, malam | 830 ms | 650 ms (-22%) |
| Resolusi Penuh, Kampung Gunung, siang | 761 ms | 636 ms (-16%) |
| 4K Sinematik (efeknya saja, pada 640 x 360), Jalan Berlumpur, siang | 1.477 ms | 1.307 ms (-12%) |
| 4K Sinematik (efeknya saja), Penyeberangan Sungai, malam | 1.175 ms | 1.091 ms (-7%) |

| Penyebab | Bukti | Perbaikan |
|---|---|---|
| Bahan tanah memakan 46 sampai 60% waktu gambar | Tanpa tanah, 1.050 ms menjadi 415 ms | Penyaringan miring 16x menjadi 8x; corak lebar cukup satu cuplikan biasa |
| Kartu kelas bawah dan kartu yang namanya tidak dikenal selalu mendapat Kualitas Ultra | `gpuClass` hanya membaca nama | Di balik layar muat pertama, satu gambar diukur dan mutu dicocokkan; pemain diberi tahu; resolusi tidak disentuh |
| Pilihan otomatis tersimpan seolah pilihan pemain | `prefs.gfx` tanpa penanda | `picked` dan `tuned`; simpanan lama yang sama dengan pilihan otomatis diukur ulang sekali |
| Gambar tertinggal 35 ms dari simulasi | `NewGame(..., 0.035)` | Tepat satu langkah, 16,7 ms, jadi tanggapan tombol 18 ms lebih cepat |
| Saran keringanan tersembunyi di menu Jeda, dan satu tingkatnya hampir tidak terasa | `suggest` | Tombol G atau sentuhan di layar permainan; turun dua tingkat bila frame di atas 30 ms |
| Peramban tanpa akselerasi grafis tidak diberi tahu | `gpuClass` 'none' | Pesan di layar awal, Jeda, dan Setelan |

Kerja prosesor (4,7 ms per frame di Ultra) bukan penghambat, jadi tidak diubah. Shader tanah lama dan baru ditukar di pemandangan yang dibekukan, 960 x 540, tujuh gabungan preset, level, dan jam: selisih rata-rata paling besar 0,18 dari 255, dan paling banyak 0,06% nilai warna berubah lebih dari 8 tingkat. Uji baru di `Web/test.mjs` memeriksa gerak rumah pada 30 sampai 144 Hz: beda laju antarframe di bawah 2 cm. Pengukuran pertama menambah waktu muat satu kali.

## Beban etape Tanpa Akhir di versi web

Alat uji yang sama seperti di atas, tanpa kartu grafis. Etape berikutnya disusun sedikit demi sedikit sambil bermain, lalu ditukar di balik layar yang tertutup sebentar.

| Ukuran | Paling ringan, 7 etape | Kualitas Ultra, 8 etape | 4K Sinematik, 5 etape |
|---|---|---|---|
| Kerja penyusunan per frame, median | 2,1 sampai 2,2 ms | 2,1 ms | 2,1 sampai 2,2 ms |
| Kerja penyusunan per frame, 5% terlama | 2,6 sampai 3,5 ms | 2,4 sampai 3,5 ms | 2,6 sampai 3,2 ms |
| Frame terlama saat menukar etape | 9 sampai 42 ms | 12 sampai 37 ms | 18 sampai 43 ms |
| Siap setelah | sekitar 2 dtk | sekitar 2 dtk | sekitar 5 dtk |
| Memori JavaScript | 36 sampai 39 MB, tidak naik | 37 sampai 46 MB, tidak naik | 37 sampai 40 MB, tidak naik |

Kelima level tetap tidak berubah gambarnya: dibandingkan dengan build tonggak 6 di preset Ultra, kurang dari 0,08% piksel berbeda lebih dari 2 tingkat dari 255.

## Beban musik, raut, dan menu utama di versi web

Dibandingkan dengan build tonggak 7 di mesin tanpa kartu grafis, berselang-seling, satu pengukuran setiap kali. Preset Kualitas Ultra, Kampung Halaman, benih perjalanan yang sama.

| Ukuran | Tonggak 7 | Tonggak 8 |
|---|---|---|
| Kerja JavaScript per frame, suara menyala, rata-rata | 2,78 dan 2,83 ms | 2,52 dan 2,51 ms |
| Yang sama, 5% terlama | 4,4 dan 4,4 ms | 3,5 dan 3,4 ms |
| Kerja JavaScript per frame, suara mati, rata-rata | 3,62 dan 3,70 ms | 3,63 dan 3,46 ms |
| Yang sama, 5% terlama | 5,3 dan 5,3 ms | 4,9 dan 4,7 ms |
| Panggilan gambar di tiga tempat yang sama | 345, 327, 310 | 345, 327, 310 |
| Segitiga di tempat yang sama | 1.676.544; 1.266.304; 1.501.834 | 1.678.112; 1.268.068; 1.503.990 |
| Menggambar satu frame sampai selesai, meter 30 dan 120 | 929 dan 1.191 ms | 970 dan 1.179 ms |
| Jeda terpanjang saat ganti level | 57 sampai 362 ms | 56 sampai 398 ms |
| Satu perjalanan penuh di Kampung Gunung saat badai, preset Seimbang: frame terlama dan program gambar baru | 23 ms, tidak ada | 23 ms, tidak ada |
| Membuat satu potong suara latar dan musik | 1,21 ms, 5% terlama 1,57 ms | 0,40 ms, 5% terlama 0,73 ms |
| Unduhan pertama tanpa three.js, terkompresi | 1.053 KB | 1.187 KB |

- Kerja prosesor tidak naik. Dengan suara menyala justru turun, karena musik sekarang dicampur utas suara peramban dan bukan dihitung nada demi nada di utas permainan.
- Pengukuran bergoyang sekitar 0,3 ms antarulangan, jadi selisih yang lebih kecil dari itu tidak berarti. Dua pengukuran lain dengan benih yang tidak dikunci memberi 2,19 dan 2,45 ms untuk build lama serta 2,84 dan 2,89 ms untuk yang baru; perjalanannya tidak dijamin sama, jadi tidak dipakai untuk menyimpulkan.
- Menyiapkan bunyi satu lagu dilakukan satu nada setiap kali: rata-rata 1,34 ms, terlama 4,83 ms. Satu lagu memakai 3,6 sampai 3,9 MB memori.
- Enam perjalanan penuh berturut-turut: memori JavaScript 13,4 sampai 15,4 MB, dan geometri, tekstur, serta simpul halaman tidak menumpuk.
- Tambahan unduhan terutama lima gambar kecil dunia, sekitar 110 KB.
- Kelima preset diperiksa ulang; 4K Sinematik tetap menggambar 3840 × 2160.

Waktu menggambar di atas berasal dari perender perangkat lunak. FPS di kartu grafis dan ponsel sungguhan tetap **BELUM DIUKUR**.

## Beban matematika sendiri dan perekam di versi web

Tonggak 9 mengganti fungsi matematika browser dengan `Web/src/math.cpp` dan merekam input Balap Waktu. Diukur di mesin yang sama, bergantian, sembilan ribu frame per putaran:

| Hal | Sebelum | Sesudah |
|---|---|---|
| Langkah simulasi dan gerak tubuh per frame | 0,015 ms | 0,016 ms |
| Seluruh halaman, terkompresi | 1.194 KB | 1.204 KB |
| Memutar ulang satu perjalanan di server | - | sekitar 0,1 detik prosesor |

Selisihnya satu per seribu milidetik per frame, jauh di bawah yang bisa dirasakan. Gambar tidak berubah.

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
