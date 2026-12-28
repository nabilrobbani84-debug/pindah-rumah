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

`pr_playtest` pada 28 Desember 2026, keterampilan bot 0,8, tantangan Biasa. Semua perjalanan sampai tujuan.

| Gaya | Seed per tim | Bintang rata-rata, tim 4 sampai 8 | Skor | Waktu | Terpeleset |
|---|---|---|---|---|---|
| Semua bot | 12 | 3,9 sampai 4,8 | 8.727 sampai 9.360 | 193 sampai 216 dtk | 0 sampai 0,1 |
| Pemimpin teliti | 8 | 4,3 sampai 4,9 | 8.772 sampai 9.455 | 193 sampai 225 dtk | 0 |
| Pemimpin ngebut | 8 | 2,4 sampai 3,6 | 5.934 sampai 8.134 | 192 sampai 215 dtk | 10 sampai 12 |

Pemimpin adalah pemain tiruan yang diikuti bot. Ngebut hampir tidak menghemat waktu dan banyak menjatuhkan barang, sesuai rancangan. Tim empat orang yang ngebut paling rugi: rumah tersisa 39%.

Penyetelan `CarryTuning` pada tanggal itu: `TurnRate` 0,45 rad/dtk dan `ReadyLift` -0,9 ditambahkan. Redaman dan gesekan tiang dibatasi 8% massa per sublangkah supaya rumah ringan tidak bergetar; pada massa pertandingan batas ini tidak tercapai.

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
