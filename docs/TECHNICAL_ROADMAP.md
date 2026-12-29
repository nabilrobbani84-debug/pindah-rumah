# Peta Jalan Teknis

Sasaran: **Pindah Rumah: Gotong Royong Challenge**, gim pesta kooperatif 3D yang langsung jalan di browser. Dasarnya [GAME_AUDIT.md](GAME_AUDIT.md); rancangan permainannya di [GAME_DESIGN_DOCUMENT.md](GAME_DESIGN_DOCUMENT.md).

Satu tonggak dikerjakan sampai teruji sebelum berikutnya dimulai. Yang belum diuji ditulis **BELUM SELESAI**.

## Pegangan teknis

1. **Aturan hanya di `Source/PRSimCore`.** Browser, bot, uji, dan main bersama memakai kode yang sama.
2. **Host memegang simulasi.** Pemain lain mengirim input, bukan posisi rumah.
3. **Tidak ada pustaka baru** kecuali terbukti perlu. Saat ini hanya three.js.
4. **Tidak ada tombol kosong.** Mode atau layar baru muncul setelah berfungsi.
5. **Alat drama AI tetap di luar** kode dan build gim.

## Tonggak

| # | Isi | Dianggap selesai bila | Status |
|---|---|---|---|
| 1 | **Inti kooperatif.** Bot mengikuti pemain, putar rumah, peringatan miring, umpan balik benturan, kamera mengikuti jalur, simpanan yang rusak tidak mematikan gim | Pemain tunggal menentukan arah, laju, putaran, dan berhentinya rumah; satu orang bersama bot menyelesaikan level di semua ukuran tim | Selesai di browser (28 Desember 2026); bagian Unreal belum dikompilasi |
| 2 | **Level dan mode pertama.** Level menjadi data, pilih mode dan level, Cerita dan Balap Waktu, dunia 2 Jalan Berlumpur, rekor pribadi, gamepad | Dua level selesai oleh bot dan pemimpin tiruan; rekor tersimpan | Selesai di browser (28 Desember 2026); Unreal belum memuat level dan mode baru |
| 3 | **Kemajuan.** XP, koin, tokoh dan kosmetik yang terbuka, pencapaian, tantangan harian | Aturan hadiah teruji; tidak ada yang bisa dibeli dengan uang | Selesai di browser (28 Desember 2026); Unreal belum menampilkan kemajuan |
| 4 | **Dunia 3 sampai 5, cuaca, dan rumah roboh.** Penyeberangan Sungai, Kampung Gunung, Kampung Pesisir; delapan cuaca; rumah roboh bila keseimbangan gagal | Tiap dunia punya mekanik dan uji penyelesaian sendiri; cuaca dan roboh selalu didahului peringatan | Selesai di browser (28 Desember 2026); Unreal belum menggambar dunia, cuaca, dan roboh |
| 5 | **Gambar versi web.** Preset sampai 4K, tekstur PBR, cahaya dan bayangan, air, tumbuhan, rumah, dan tokoh | Perbandingan gambar sebelum dan sesudah; setelan tersimpan; aturan permainan tidak berubah | Selesai di browser (29 Desember 2026); laju frame di kartu grafis dan ponsel sungguhan belum diukur |
| 6 | **Kinerja versi web.** Beban prosesor dan kartu grafis, ganti level tanpa macet, kebijakan resolusi, pemantau | Angka sebelum dan sesudah dari alat yang sama; gambar tidak berubah; aturan permainan tidak berubah | Selesai di browser (29 Desember 2026); FPS di kartu grafis dan ponsel sungguhan belum diukur |
| 7 | **Mode Tantangan dan Tanpa Akhir.** Delapan aturan khusus; jalur dari kode yang makin berat | Seed yang sama menghasilkan rintangan yang sama | Selesai di browser (29 Desember 2026); Unreal belum menampilkan kedua mode |
| 8 | **Polesan suara dan layar.** Ekspresi, musik bernuansa Nusantara, menu utama baru | Dinilai orang sungguhan; laju frame tidak turun | Selesai dibuat di browser (29 Desember 2026), dan beban per frame tidak naik; penilaian orang sungguhan **BELUM SELESAI**; Unreal belum menampilkannya |
| 9 | **Main bersama lintas situs.** Kode ruang, tautan undangan, sambung ulang, papan peringkat mingguan | Empat browser di jaringan berbeda menyelesaikan satu level | **BELUM SELESAI**: kode dan ujinya selesai di peniru Cloudflare; server belum dipasang karena butuh akun pemilik, dan empat jaringan sungguhan belum dicoba |
| 10 | **Pembuktian di perangkat nyata.** Mengukur dan menyetel di PC dan ponsel sungguhan | 60 FPS di PC sasaran, 30 FPS atau lebih di ponsel menengah, diukur di perangkatnya | Belum mulai |

Kinerja dijaga di setiap tonggak; tonggak 10 adalah pembuktiannya. Lint (`Tools/lint.sh`) ada sejak tonggak 2.

### Rincian tonggak 1

| Perubahan | Tempat | Uji |
|---|---|---|
| Bot membaca arah, laju, angkat, dan kuda-kuda pengangkat manusia | `PRBots.cpp` | Maju, mundur, samping, diam, dan turun benar-benar diikuti |
| Bot memilih pegangan yang membagi beban paling rata terhadap posisi pemain | `PRBots.cpp` | Beban terbesar per orang dibatasi untuk setiap pegangan pemain |
| Input putar | `PRHouseCarrying`, `PRMatch`, jembatan, main bersama | Rumah berputar 45 derajat tanpa bergeser jauh, dan berhenti saat dilepas |
| Pemimpin tiruan menyelesaikan level bersama bot | `TestMatch.cpp` | Tim 4 sampai 8 |
| Sisi rendah ditandai di dunia dan tepi layar, benturan mengguncang dan menyebut sebabnya | `Web/js` | Uji browser |
| Kamera menoleh ke jalur | `Web/js/main.js` | Tiga perjalanan penuh dengan papan ketik saja di browser |
| Simpanan peramban diperiksa per nilai | `Web/js/prefs.js` | `Web/test.mjs` |

Hasil: pemimpin tiruan menyelesaikan 80 dari 80 perjalanan (tim 4 sampai 8, gaya teliti dan ngebut). Pemain papan ketik otomatis di browser menyelesaikan 3 dari 3 tanpa menyentuh kamera, termasuk satu yang hanya maju dan mengikuti petunjuk layar. **Belum diuji:** orang sungguhan, ponsel sungguhan, dan kartu grafis asli.

### Rincian tonggak 2

| Perubahan | Tempat | Uji |
|---|---|---|
| Level menjadi data: jalur, bagian, kubangan, akar, kerbau, rintangan, dan batas medali | `PRLevel.h`, `PRLevel.cpp` | Kampung Halaman tetap identik dengan sebelumnya |
| Dunia 2, Jalan Berlumpur, 174 meter | `PRLevel.cpp`, `PRMatch.cpp` | `TestLumpur.cpp`: selesai oleh bot dan pemimpin tiruan, tiap rintangan punya uji sendiri |
| Balap Waktu: tanpa kejadian acak, hukuman detik, tiga medali | `PRScore`, `PRDirector` | Hukuman dan batas medali diuji |
| Pilihan mode dan level; dua bintang membuka level berikutnya | `Web/js/main.js` | Main penuh di browser, dari Kampung Halaman sampai lanjut ke Jalan Berlumpur |
| Rekor per level dan bayangan waktu terbaik, tersimpan di peramban | `prefs.js`, `ghost.js` | `Web/test.mjs`, termasuk simpanan rusak dan versi lama |
| Gamepad untuk permainan dan menu | `gamepad.js` | Gamepad tiruan menyelesaikan satu level; gamepad sungguhan belum |
| Daratan dibangun per level dan dibuang saat diganti | `land.js` | Berganti level delapan kali tanpa kebocoran |
| Bot tidak lagi macet setelah terpeleset | `PRBots.cpp` | Tiga uji baru yang gagal di kode lama |

**Belum diuji:** orang sungguhan, gamepad sungguhan, ponsel sungguhan, kartu grafis asli, dan sambungan claude.ai antarpemain. Suara kerbau, akar, dan daratan dibuat dari rumus dan masih sementara. Gamepad mungkin tidak terbaca bila halaman yang membingkai gim melarangnya.

### Rincian tonggak 3

| Perubahan | Tempat | Uji |
|---|---|---|
| XP, tingkat, koin, harga, pencapaian, dan tantangan harian | `PRProgress.h`, `PRProgress.cpp` | `TestProgress.cpp`, delapan uji: hadiah, batas, belanja, pencapaian, sasaran, dan simpanan rusak |
| Kemajuan tersimpan di peramban dan dirapikan setiap kali dibaca | `prefs.js`, `bridge.cpp` | `Web/test.mjs`: tokoh terkunci dan barang yang belum dibeli tidak bisa dipakai lewat simpanan |
| Empat tokoh, lima sarung, lima tutup kepala, dan lima atap yang terbuka atau dibeli | `figures.js`, `house.js` | Dilihat di browser; ganti pakaian 108 kali tanpa kebocoran |
| Lemari dengan peraga di depan rumah, daftar pencapaian, dan hadiah di layar hasil | `career.js`, `studio.js` | Klik, papan ketik, gamepad tiruan, dan ukuran ponsel |
| Tantangan Harian sebagai mode ketiga | `main.js` | Satu perjalanan penuh dengan papan ketik di browser |
| Main bersama membawa pakaian, atap host, tanggal, dan fakta perjalanan tiap orang | `party.js` | `Web/test_party.mjs`, dan dua jendela browser sampai layar hasil |

**Belum diuji:** orang sungguhan, terutama apakah harga dan laju naik tingkatnya terasa pas. Angkanya diukur dari 480 perjalanan bot: sekitar 92 koin dan 324 XP per perjalanan Cerita, serta 75 sampai 79 koin dan 235 XP per Balap Waktu.

**Batasannya.** Kemajuan hanya ada di satu peramban, dan pemain yang paham bisa mengubah simpanannya sendiri. Itu tidak merugikan orang lain karena isinya hanya penampilan. Papan peringkat (tonggak 9) harus menghitung ulang di server.

### Rincian tonggak 4

| Perubahan | Tempat | Uji |
|---|---|---|
| Delapan cuaca yang mengubah cara bermain, diramalkan dulu, dan bisa dipilih di mode Cerita | `PRWeather.h`, `PRWeather.cpp` | `TestCuaca.cpp`, delapan uji, termasuk semua cuaca di semua level |
| Petir dan kelapa yang ditandai sebelum jatuh | `PRMatch.cpp` | Hanya menjatuhkan yang tidak menghindar atau tidak memasang kuda-kuda |
| Rumah roboh karena miring kritis atau olengan, lalu dibangun bersama | `PRHouseCarrying.cpp` | `TestRoboh.cpp`, enam uji: selalu ada peringatan, bisa dicegah, bisa dibangun lagi |
| Dunia Penyeberangan Sungai, Kampung Gunung, dan Kampung Pesisir | `PRLevel.cpp` | `TestDunia.cpp`: bot dan pemimpin tiruan sampai tujuan, tiap mekanik punya uji sendiri |
| Pegangan tanpa pijakan tidak ditawarkan | `PRLevel.cpp`, `PRMatch.cpp` | Uji baru; dulu pemain bisa hanyut berulang-ulang di titian |
| Gambar dunia, hujan, kilat, angin, kabut, puing, dan ombak | `land.js`, `storm.js`, `world.js`, `house.js` | Dilihat di browser untuk setiap dunia dan cuaca |
| Suara guntur, rumah roboh, batu bergulir, dan ombak | `PRSynth.cpp` | Batas gelombang dan akhir hening diuji |
| Main bersama membawa pilihan cuaca | `party.js` versi 5 | `Web/test_party.mjs`, delapan perjalanan penuh di lima dunia; dua jendela browser di Kampung Pesisir saat badai sampai layar hasil |

Pemain papan ketik otomatis di browser menyelesaikan ketiga dunia baru dari awal sampai tujuan dalam 174 sampai 198 detik.

**Belum diuji:** orang sungguhan, terutama apakah dunia baru terasa menantang tetapi adil. Kampung Gunung dengan empat orang perlu diperiksa lebih dulu.

### Rincian tonggak 5

| Perubahan | Tempat | Uji |
|---|---|---|
| Preset, pilihan, ukuran kanvas, resolusi dinamis | `quality.js`, `prefs.js` | `Web/test.mjs`; ukuran kanvas dibaca di browser |
| Rantai gambar HDR | `graphics.js` | Dilihat di semua preset; konteks WebGL hilang lalu pulih |
| Tekstur, tanah, langit, air, tumbuhan | `bake.js`, `ground.js`, `sky.js`, `water.js`, `plants.js`, `air.js` | Dilihat di lima level, siang sampai malam, hujan, badai, dan kabut |
| Ukiran rumah | `Tools/Blender/assets.py` | Uji geometri dan pemeriksaan FBX |
| Tokoh | `figures.js` | Dilihat dari dekat; Lemari dan gambar kecilnya |

Simulasi inti tidak berubah di tonggak ini.

### Rincian tonggak 6

| Perubahan | Tempat | Uji |
|---|---|---|
| Level dibangun bertahap di balik layar pemuatan, lalu ditukar sekaligus | `land.js`, `ground.js`, `sky.js`, `world.js`, `main.js`, `pr_draft` di `bridge.cpp` | Lama macet per pergantian level, sebelum dan sesudah |
| Material bersama tidak lagi berganti program; urutan gambar tetap | `kit.js` | Jumlah pencarian program per frame; perbandingan gambar |
| Benda diam digabung, matriksnya dibekukan | `kit.js`, `house.js`, `land.js` | Jumlah panggilan gambar |
| Hujan dan bendera digerakkan di kartu grafis; debu dan riak memakai kolam objek | `world.js`, `land.js`, `markers.js` | Memori baru per frame |
| Semua program efek disiapkan saat memuat | `graphics.js` | Jumlah program baru selama perjalanan badai |
| Kebijakan Resolusi Penuh dan Adaptif, lima preset, saran, peringatan | `quality.js`, `main.js` | `Web/test.mjs`; ukuran kanvas dibaca di browser |
| Pemantau kinerja | `monitor.js` | `Web/test.mjs`; perangkat lambat tiruan |

Simulasi inti tidak berubah di tonggak ini.

### Rincian tonggak 7

| Perubahan | Tempat | Uji |
|---|---|---|
| Delapan aturan Mode Tantangan, kelulusan per level, aturan hari ini | `PRRules.h`, `PRRules.cpp`, `PRMatch.cpp`, `PRProgress.cpp` | `TestAturan.cpp`: tiap aturan selesai di tiap level, dan tiap aturan benar-benar mengubah permainan |
| Jalur Tanpa Akhir dari kode, makin berat, istirahat, dan akhir | `PRRoute.h`, `PRRoute.cpp`, `PRMatch.cpp` | `TestRute.cpp`: kode yang sama memberi jalan, rintangan, cuaca, dan kejadian yang sama; semua bentuk etape wajar dan dilewati bot |
| Daratan untuk etape yang dirakit, disiapkan saat etape sebelumnya dimainkan | `legs.js`, `land.js`, `ground.js`, `world.js`, `main.js` | Kelima alam dilihat di browser; beban dan memori diukur, lihat PERFORMANCE_REPORT |
| Pilihan aturan dan kode jalur, HUD, layar hasil, dua pencapaian | `main.js`, `career.js`, `index.html` | Menu sampai hasil di layar lebar dan ukuran ponsel, dua bahasa |
| Main bersama membawa aturan, kode jalur, dan pergantian etape | `party.js` versi 6 | `Web/test_party.mjs`: satu perjalanan Tantangan, dan satu jalur dengan tamu yang terputus lalu kembali; dua jendela browser untuk kedua mode sampai layar hasil |
| Bot tidak lagi memegang dan melepas tanpa henti | `PRBots.cpp` | Dua uji baru; yang pertama memeriksa 180 susunan, dan 97 di antaranya macet di kode lama. 9.900 perjalanan bot diulang tanpa ada yang macet |
| Benda tidak lagi hitam di mutu tekstur Rendah | `bake.js` | Semua bahan diperiksa di browser |

**Belum diuji:** orang sungguhan, terutama apakah aturan dan laju bertambah beratnya jalur terasa pas. Kampung Gunung dengan empat orang tetap yang terberat.

### Rincian tonggak 8

| Perubahan | Tempat | Uji |
|---|---|---|
| Lima lagu asli, satu untuk tiap dunia, yang mengikuti keadaan rumah | `PRMusic.h`, `PRMusic.cpp`, `PRSynth.cpp`, `music.js`, `sound.js` | `TestMusik.cpp`, sebelas uji: tangga nada, urutan waktu, perubahan saat genting, penutup, dan campuran yang tidak pecah |
| Raut wajah dan gerak tubuh pemain, nenek, dan warga menurut kejadian | `PRFace.h`, `PRFace.cpp`, `PRBody.cpp`, `figures.js` | `Raut_MengikutiKejadian`, `Tubuh_BersorakMemakuDanLesuTanpaSentakan`; dilihat dari dekat di tiga preset, siang, senja, dan malam |
| Kamera mendekat saat mulai dan mengitari rumah saat sampai | `main.js` | Dilihat di browser; diam bila perangkat meminta gerak dikurangi |
| Layar awal, halaman perjalanan, serta halaman tokoh dan peran | `index.html`, `main.js` | Tujuh ukuran layar, dua bahasa, papan ketik, sentuh, dan gamepad tiruan |
| Gambar kecil tiap dunia, diambil dari permainannya sendiri | `Web/img`, `Tools/level_pictures.js` | Dilihat di halaman perjalanan |

Aturan permainan tidak berubah di tonggak ini.

**Belum diuji:** orang sungguhan. Musiknya diperiksa lewat angka, belum didengar telinga manusia. Bunyinya terinspirasi alat musik Bugis dan belum ditinjau pemusik setempat.

### Rincian tonggak 9

| Perubahan | Tempat | Uji |
|---|---|---|
| Ruang WebSocket: kode lima huruf, sambung ulang, pembuat ruang yang kembali, tab ganda, batas ukuran dan laju | `Server/room.js`, `Server/worker.js` | `Web/test_room.mjs`: tiga perjalanan penuh dengan sambungan yang berkedip, server yang dihidupkan ulang, dan halaman yang dimuat ulang |
| Penyambung di browser, layar kode ruang, dan tautan undangan `#ruang=KODE` | `relay.js`, `rooms.js`, `main.js` | Dua jendela browser, layar lebar dan ponsel tiruan: buat, undang, gabung, kode salah, muat ulang, server terputus |
| Jam tayang yang tidak melompat saat kiriman tersendat | `PRNet.h`, `PRNet.cpp` | `Net_JaringanTersendatTidakMelompat` |
| Fungsi matematika ikut dikompilasi, jadi hasil simulasi sama di setiap browser dan di server | `Web/src/math.cpp` | `WebMath_`: tiga uji; satu juta bentuk jalur sama dengan sebelumnya |
| Rekaman input Balap Waktu dan pemutar ulangnya | `PRReplay.h`, `PRReplay.cpp`, `bridge.cpp` | `Rekaman_`: tiga uji; waktu sama sampai angka terakhir |
| Papan peringkat mingguan yang dihitung ulang server | `Server/board.js`, `board.js` | `Web/test_board.mjs`: rekaman palsu, rusak, dan milik orang lain ditolak; jatah kiriman; pergantian pekan |
| Pemasangan di Cloudflare | `wrangler.jsonc`, `Server/README.md` | **Belum pernah dipasang** |
| Empat browser menyelesaikan satu level | `Tools/four_browsers.js` | Lewat peniru Cloudflare, dengan jeda jaringan berbeda untuk tiap orang |

Aturan permainan tidak berubah di tonggak ini.

**Batasannya.** Pembuat ruang tetap memegang simulasi, jadi perjalanan berhenti bila ia pergi lebih dari satu menit. Papan peringkat menjamin sebuah perjalanan sungguh mungkin, bukan bahwa pemainnya manusia. Halaman artefak claude.ai tetap memakai saluran `room` miliknya dan tidak menampilkan papan peringkat.

## Kinerja

| Hal | Sekarang | Anggaran |
|---|---|---|
| Segitiga, Performa | sampai 1,14 juta | 1 juta |
| Segitiga, Ultra | sampai 1,91 juta | 2 juta |
| Panggilan gambar, Performa dan Ultra | sampai 325 dan 513 | 300 dan 500 |
| Unduhan pertama, terkompresi | sekitar 1190 KB ditambah three.js | 1,5 MB |
| Langkah simulasi | 0,01 ms | 0,2 ms |

Anggaran segitiga dan panggilan gambar dinaikkan di tonggak 5, dan baru sah setelah diukur di perangkat nyata. Kompresi tekstur belum dibutuhkan: semua tekstur dibuat dari rumus saat memuat. Bila nanti memakai berkas gambar, formatnya KTX2.

## Pilihan teknologi main bersama

Kebutuhannya: 2 sampai 4 orang, satu pemegang simulasi, sekitar 85 byte per snapshot, 20 kiriman per detik, sambung ulang, dan berjalan di GitHub Pages.

| Pilihan | Kelebihan | Kekurangan | Penilaian |
|---|---|---|---|
| Saluran `room` claude.ai | Sudah jalan, tanpa server | Hanya di claude.ai, semua harus masuk akun | Dipertahankan |
| WebRTC antarpemain | Latensi rendah, lalu lintas gratis | Tetap butuh server perantara dan TURN; sebagian jaringan seluler menolak | Cadangan |
| **Ruang WebSocket di Cloudflare Durable Objects**, host tetap di browser | Satu ruang satu objek, kode ruang alami, ada paket gratis, tidak ada kunci di browser | Butuh akun Cloudflare; host yang keluar mengakhiri sesi kecuali dibuat pindah host | **Dipakai** |
| Simulasi di server (WebAssembly yang sama) | Paling adil, tidak bergantung pada host | Server aktif sepanjang permainan, biaya lebih besar | Tidak dipakai untuk bermain; server hanya memutar ulang rekaman papan peringkat |

Hitungan kasar paket gratis (halaman harga Cloudflare, dibaca 28 Desember 2026): 13.000 GB-detik per hari dengan objek 128 MB cukup untuk sekitar 28 jam ruang aktif per hari. Pesan masuk dihitung 20 banding 1 dari 100.000 permintaan, jadi sekitar 6 jam permainan empat orang per hari pada 96 pesan per detik yang terukur.

Papan peringkat mingguan memakai server yang sama. Skor yang dikirim browser bisa dipalsukan, jadi server memutar ulang inputnya dan memakai waktunya sendiri. Tidak ada kunci rahasia di kode browser. Cara memasangnya ada di [Server/README.md](../Server/README.md).

## Risiko

| Risiko | Penanganan |
|---|---|
| Pembungkus Unreal belum memuat level, cuaca, dan mode baru, jadi versi browser makin jauh di depan | Dikejar setelah kompilasi pertama di Windows berhasil |
| Skor Balap Waktu mudah meraih emas bagi tim besar | Batas medali ditinjau setelah uji dengan orang sungguhan |
| Kelancaran di ponsel belum diketahui, dan preset Performa kini lebih berat daripada mutu Tinggi yang lama | Resolusi tidak pernah turun diam-diam; pemantau menyarankan pilihan yang lebih ringan; pemilik mencoba di ponselnya |
| Bot yang terlalu pintar membuat gim terasa main sendiri | Bot mengikuti dan menyeimbangkan, tidak menentukan arah |
| Unsur budaya keliru | Ditinjau penutur atau ahli Bugis sebelum rilis |

## Keputusan yang menunggu pemilik

1. Akun dan izin memasang server Cloudflare untuk ruang main bersama dan papan peringkat. Kodenya sudah siap.
2. Kapan situs GitHub Pages di `main` diperbarui dari hasil build `develop`.
3. Siapa yang meninjau unsur budaya Bugis.
