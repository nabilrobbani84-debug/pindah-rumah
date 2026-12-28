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

`pr_playtest` pada 28 Desember 2026, tonggak 2: keterampilan bot 0,8, tantangan Biasa, 12 seed untuk tiap ukuran tim 4 sampai 8. Rentang di tabel adalah rata-rata tim terendah dan tertinggi.

**Mode Cerita.** 360 dari 360 perjalanan sampai tujuan.

| Level | Gaya | Bintang | Skor | Waktu | Terpeleset |
|---|---|---|---|---|---|
| Kampung Halaman | Semua bot | 4,5 sampai 4,8 | 9.060 sampai 9.390 | 195 sampai 221 dtk | 0,0 |
| Kampung Halaman | Pemimpin teliti | 4,2 sampai 4,7 | 8.893 sampai 9.216 | 194 sampai 226 dtk | 0,0 |
| Kampung Halaman | Pemimpin ngebut | 2,2 sampai 3,7 | 5.811 sampai 8.072 | 193 sampai 242 dtk | 9,9 sampai 11,9 |
| Jalan Berlumpur | Semua bot | 4,1 sampai 5,0 | 8.564 sampai 9.583 | 172 sampai 187 dtk | 0,0 sampai 0,2 |
| Jalan Berlumpur | Pemimpin teliti | 4,1 sampai 5,0 | 8.675 sampai 9.661 | 169 sampai 200 dtk | 0,0 |
| Jalan Berlumpur | Pemimpin ngebut | 1,3 sampai 3,2 | 4.332 sampai 7.498 | 196 sampai 239 dtk | 15,5 sampai 18,2 |

**Balap Waktu.** 360 dari 360 perjalanan sampai tujuan. Waktu akhir sudah termasuk hukuman.

| Level | Gaya | Waktu akhir, tim 4 sampai 8 | Emas, perak, perunggu |
|---|---|---|---|
| Kampung Halaman | Semua bot | 178 sampai 208 dtk | 3:25, 4:00, 5:00 |
| Kampung Halaman | Pemimpin teliti | 182 sampai 205 dtk | 3:25, 4:00, 5:00 |
| Kampung Halaman | Pemimpin ngebut | 200 sampai 240 dtk | 3:25, 4:00, 5:00 |
| Jalan Berlumpur | Semua bot | 163 sampai 204 dtk | 3:00, 3:35, 4:35 |
| Jalan Berlumpur | Pemimpin teliti | 161 sampai 201 dtk | 3:00, 3:35, 4:35 |
| Jalan Berlumpur | Pemimpin ngebut | 227 sampai 272 dtk | 3:00, 3:35, 4:35 |

Pemimpin adalah pemain tiruan yang diikuti bot. Ngebut hampir tidak menghemat waktu dan banyak menjatuhkan barang, sesuai rancangan. Tim empat orang yang ngebut paling rugi, terutama di Jalan Berlumpur: rumah tersisa 20%.

**Keterampilan 0,25 dan 0,95.** 240 dari 240 perjalanan (24 seed) dan 60 dari 60 (6 seed) sampai tujuan. Sebelum perbaikan bot pada tanggal yang sama, tim empat berketerampilan 0,25 bisa macet selamanya di jembatan atau sungai.

Penyetelan `CarryTuning`:

- Tonggak 1: `TurnRate` 0,45 rad/dtk dan `ReadyLift` -0,9 ditambahkan. Redaman dan gesekan tiang dibatasi 8% massa per sublangkah supaya rumah ringan tidak bergetar; pada massa pertandingan batas ini tidak tercapai.
- Tonggak 2: `HighLiftDrain` 0,8 ditambahkan. Tanpa itu, mengangkat tinggi terus-menerus tidak ada ruginya dan akar beringin tidak berarti.

## Beban gambar versi web

Jendela 480 x 270, pilot otomatis dari awal sampai tujuan. Ini jumlah kerja untuk kartu grafis, **bukan laju frame**; laju frame di kartu grafis asli belum diukur.

| Level | Mutu | Segitiga | Panggilan gambar |
|---|---|---|---|
| Kampung Halaman | Tinggi | 613 sampai 882 ribu | 208 sampai 238 |
| Jalan Berlumpur | Tinggi | 530 sampai 786 ribu | 194 sampai 290 |
| Jalan Berlumpur | Sedang | 510 sampai 724 ribu | 193 sampai 288 |
| Jalan Berlumpur | Rendah | 308 sampai 478 ribu | 100 sampai 195 |

Tajuk pohon kini digambar sekali per pohon; sebelumnya Jalan Berlumpur mencapai 543 panggilan. Berganti level delapan kali tidak menambah geometri atau tekstur di memori.

Tabel ini diukur ulang setelah tonggak 3. Tokoh baru dan pakaian menambah sekitar sepuluh ribu segitiga. Mengganti pakaian 108 kali di Lemari juga tidak menambah geometri atau tekstur. Gambar kecil di menu dibuat satu per frame.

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
