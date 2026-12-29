# Panduan Seni Lingkungan

## Status

Level pertama sudah bisa dibangun utuh dari kode, dengan **placeholder** dari bentuk dasar Unreal. Material PBR bertekstur, air, dan vegetasi final **BELUM ADA**.

![Pratinjau pematang sawah](Images/Pratinjau_Sawah.jpg)

*Pratinjau geometri. Bentuk dan posisinya berasal dari kode actor proyek, tetapi digambar dengan three.js. Ini bukan render Unreal; cahaya dan materialnya akan berbeda.*

| Interior | Sungai | Tujuan |
|---|---|---|
| ![Interior](Images/Pratinjau_Interior.jpg) | ![Sungai](Images/Pratinjau_Sungai.jpg) | ![Tujuan](Images/Pratinjau_Tujuan.jpg) |

## Arah

Pedesaan Sulawesi Selatan pada siang tropis: kayu tua, bambu, atap rumbia, sawah berair, dan kelapa. Rumah Bugis dikenali dari tiang tinggi, atap pelana curam, dan *timpalaja*, yaitu papan bersusun di segitiga atap. Jumlah susunannya bermakna dalam adat, jadi perlu ditinjau ahli budaya.

## Level 01: Kampung Halaman

| Bagian | Jarak | Isi | Fungsi |
|---|---|---|---|
| Halaman awal | 0 sampai 20 m | Tanah lapang, kelapa | Belajar mengangkat |
| Pematang sawah | 20 sampai 60 m | Petak padi berair, bebek | Jalur sempit |
| Jalan berlumpur | 60 sampai 92 m | Lumpur, batu, bambu | Licin |
| Jembatan kayu | 92 sampai 128 m | Papan yang ikut berayun, tiang pembatas | Mengatur kecepatan |
| Tepian sungai | 128 sampai 156 m | Dasar sungai, batu, arus | Kerja serempak |
| Jalan kampung | 156 sampai 196 m | Rumah warga, pagar, pohon, sumur | Bermanuver |
| Halaman baru | 196 sampai 206 m | Halaman batu, umbul-umbul | Tujuan |

Setiap batu, pagar, dan pohon di jalur adalah rintangan sungguhan di simulasi. Benda di luar jalur hanya hiasan dan tidak menghalangi.

## Material yang dibutuhkan

Kayu lapuk, bambu, tanah basah, lumpur, rumput, padi, air sungai, batu, dan atap. Tiap material memakai Base Color, Normal, dan satu tekstur gabungan (AO, Roughness, Metallic). Kebasahan sebaiknya satu parameter global yang dibaca semua material tanah, diisi dari `Snapshot::Wetness`.

## Pencahayaan

Lumen dan Virtual Shadow Maps aktif, tanpa cahaya panggang. Matahari, langit, kabut volumetrik, dan warna awan mengikuti cuaca. Tanah saat ini berupa Procedural Mesh yang tidak punya distance field, sehingga Lumen perangkat lunak tidak memantulkan cahaya darinya. Menggantinya dengan Static Mesh atau Landscape akan memperbaiki pantulan warna tanah.

## Mutu gambar

Rendah, Sedang, dan Tinggi memakai tingkat skalabilitas Unreal 0, 1, dan 2. Kerapatan padi dan rumput ikut turun menjadi 30%, 60%, dan 100% saat level dibangun.

## Versi web

Lingkungan versi web sudah bertekstur PBR, berair, dan bertumbuhan rinci. Semuanya dibuat dari rumus di `Web/js`, tanpa berkas gambar dari luar.

| Sebelum | Sesudah |
|---|---|
| ![Sawah sebelum tonggak 5](Images/Web_Sebelum.jpg) | ![Sawah sesudah tonggak 5](Images/Web_Sesudah.jpg) |

![Penyeberangan Sungai](Images/Web_Sungai.jpg)

*Tangkapan layar versi web pada preset Ultra.*

| Bagian | Berkas |
|---|---|
| Rantai gambar dan efek kamera | `graphics.js` |
| Preset, kebijakan resolusi, ukuran kanvas, saran | `quality.js` |
| Pemantau kinerja | `monitor.js` |
| Penggabungan dan pembekuan benda diam | `kit.js` |
| Tekstur PBR | `bake.js` |
| Lapisan tanah | `ground.js` |
| Kabut, cahaya tembus, dan basah | `air.js` |
| Langit, awan, bayangan bertingkat | `sky.js` |
| Air | `water.js` |
| Tumbuhan | `plants.js` |

Ukiran dan bentuk *timpalaja* masih perlu ditinjau ahli budaya Bugis.

## Mengganti placeholder

1. Impor aset dari [BLENDER_PIPELINE.md](BLENDER_PIPELINE.md).
2. Ganti bentuk dasar di `APRHouseActor` dan `APRLevelActor`. Ukuran aset sudah disamakan dengan simulasi.
3. Bandingkan dengan `pr.Debug 1`: yang terlihat harus sama dengan yang disimulasikan.
