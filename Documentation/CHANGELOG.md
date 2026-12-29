# Catatan Perubahan

## Belum dirilis

### 29 Desember 2026: lebih ringan dan lebih tanggap

- Tanah, bahan termahal di setiap gambar, kini jauh lebih murah. Waktu gambar turun 7 sampai 31% di alat uji tanpa perbedaan yang terlihat.
- Mutu gambar awal diukur di perangkat pemain, bukan ditebak dari nama kartu grafisnya. Resolusi tidak pernah diturunkan otomatis.
- Gambar mengikuti tombol 18 ms lebih cepat.
- Saat permainan terasa berat, efek bisa diringankan langsung dengan tombol G atau sentuhan.
- Peringatan bila akselerasi grafis browser mati.

### 29 Desember 2026, tonggak 9: main bersama lintas situs dan papan peringkat

Kode dan ujinya selesai di peniru Cloudflare. **Server belum dipasang**, jadi kode ruang dan papan peringkat belum tampil di halaman mana pun, dan empat jaringan sungguhan belum dicoba. Aturan permainan tidak berubah.

**Ditambahkan**
- Main bersama dari situs mana pun: kode ruang lima huruf, tautan undangan, dan sambung ulang setelah jaringan putus, halaman dimuat ulang, atau server dihidupkan ulang.
- Papan peringkat mingguan untuk Balap Waktu. Server memutar ulang perjalanan pemain untuk menghitung waktunya. Pengiriman selalu pilihan pemain, tanpa nama.
- Panduan pemasangan di `Server/README.md`, peniru Cloudflare di `Tools/room_server.mjs`, dan uji empat browser di `Tools/four_browsers.js`.

**Diubah**
- Rumah di layar tamu tidak lagi melompat saat jaringan tersendat, juga di claude.ai: lompatan terbesar pada kehilangan 15% turun dari 0,144 m menjadi 0,041 m.
- Fungsi matematika simulasi ikut dikompilasi, jadi hasilnya sama di semua browser.

### 29 Desember 2026, tonggak 8: musik, raut wajah, dan menu utama

Diuji di browser tanpa kartu grafis dan dengan bot. **Belum dinilai orang sungguhan**, dan musiknya belum didengar telinga manusia. Unreal belum menampilkan raut, gerak, dan menu ini. Aturan permainan tidak berubah.

**Ditambahkan**
- Lima lagu asli, satu untuk tiap dunia, dengan bunyi yang terinspirasi kacapi, suling, gendang, gong, dan bilah bambu Bugis. Gendang masuk saat rumah berjalan, irama merapat saat goyah, melodi berhenti saat roboh, dan penutupnya berbeda untuk sampai dan gagal.
- Suara sorak, keluhan, dan palu kayu.
- Raut wajah pemain, nenek, dan warga: takut, mengejan, gembira, sedih, kesal, sakit, dan berbicara.
- Gerak tubuh: bersorak saat sampai, memalu saat membangun kembali rumah, dan lesu saat gagal.
- Kamera mendekat saat mulai dan mengitari rumah saat sampai.
- Menu utama baru dengan papan nama yang ikut miring bersama rumah, halaman perjalanan dengan gambar tiap dunia, serta halaman tokoh dan peran.

**Diubah**
- Tangan berpindah halus ke pegangan rumah dan kembali, tidak lagi melompat.
- Musik dicampur utas suara peramban, jadi kerjanya di utas permainan turun.
- Catatan tentang prototipe pindah ke bagian bawah Setelan.

### 29 Desember 2026, tonggak 7: Mode Tantangan dan Mode Tanpa Akhir

Diuji di browser tanpa kartu grafis dan dengan bot, belum oleh orang sungguhan. Unreal belum menampilkan kedua mode ini.

**Ditambahkan**
- Mode Tantangan: delapan aturan khusus (Hujan Seharian, Tanpa Kuda-kuda, Belum Sarapan, Lumbung Penuh, Kayu Tua, Lantai Licin, Hari Pasar, Satu Kesempatan) di kelima level. Dua bintang berarti lulus; tiap hari satu aturan memberi hadiah tambahan.
- Mode Tanpa Akhir: jalur yang dirakit dari kode empat angka, makin berat di setiap etape, dengan istirahat di antaranya. Kode yang sama memberi jalur yang sama. Etape berikutnya disiapkan sambil bermain, jadi pergantiannya tidak membekukan halaman.
- Kode jalur bisa diketik, diacak, atau memakai Jalur Hari Ini. Jarak terjauh dan jumlah etape disimpan.
- Pencapaian Tahan Uji dan Merantau.
- Kedua mode bisa dimainkan bersama teman. Versi protokol naik ke 6, jadi teman yang masih membuka halaman lama perlu memuat ulang.

**Diperbaiki**
- Bot yang lama tersesat memegang lalu melepas pegangan tanpa henti, sehingga tim empat orang bisa macet selamanya. Berlaku untuk semua mode.
- Atap, batang pohon, dan umpak tampak hitam di mutu tekstur Rendah.

### 29 Desember 2026, tonggak 6: kinerja versi web

Gambar, resolusi, dan aturan permainan tidak berubah. Diukur di browser tanpa kartu grafis; FPS di kartu grafis dan ponsel sungguhan **BELUM DIUKUR**. Angka lengkapnya di [PERFORMANCE_REPORT.md](PERFORMANCE_REPORT.md).

**Ditambahkan**
- Kebijakan gambar: Resolusi Penuh (tidak pernah turun) dan Adaptif (tetap, dengan saran bila perangkat kewalahan).
- Lima preset: Resolusi Penuh, Performa Optimal, Seimbang, Kualitas Ultra, dan 4K Sinematik.
- Pemantau kinerja yang bisa dinyalakan dan dimatikan: laju dan waktu frame, frame terlama, waktu kartu grafis, panggilan gambar, segitiga, memori, penyebab tersendat, dan penghambat.
- Saran di layar Jeda dan Setelan, serta peringatan bila pilihan terlalu berat untuk kartu grafis atau memori.

**Diubah**
- Level dibangun bertahap dan level berikutnya disiapkan di layar hasil, jadi berganti level tidak lagi membekukan halaman.
- Semua program gambar disiapkan saat memuat. Pemuatan pertama sedikit lebih lama, dan tidak ada shader baru di tengah permainan.
- Benda diam digabung dan dibekukan, bahan bersama tidak lagi berganti program, dan bayangan jauh digambar bergantian saat kamera hampir diam.
- Hujan dan bendera digerakkan di kartu grafis; debu dan riak memakai kolam objek; HUD hanya ditulis bila isinya berubah.
- Selama dijeda dan di layar hasil, gambar tidak digambar ulang.
- Resolusi dinamis mati sampai pemain menyalakannya, dan terkunci di Resolusi Penuh.

**Diperbaiki**
- Resolusi turun sendiri tanpa pemberitahuan ketika frame melambat.
- Panel angka menutupi meter rumah, nenek, dan tenaga.

### 29 Desember 2026, tonggak 5: gambar versi web

Diuji di browser tanpa kartu grafis. Laju frame dan VRAM di kartu grafis sungguhan **BELUM DIUKUR**. Unreal belum memakai perubahan ini.

**Ditambahkan**
- Tiga preset (Performa, Ultra, Sinematik 4K) dan pilihan satu per satu: resolusi, tekstur, bayangan, antialias, oklusi ambien, efek kamera, air, tumbuhan, skala gambar 50% sampai 200%, dan resolusi dinamis. Semuanya tersimpan. Sinematik 4K terkunci di ponsel dan di perangkat yang tidak sanggup.
- Gambar 3840 × 2160 sungguhan, dan panel angka berisi ukuran gambar, laju frame, panggilan gambar, segitiga, serta perkiraan memori grafis.
- Rantai gambar HDR dengan EffectComposer: GTAO, bloom, ACES, koreksi warna, SMAA atau FXAA, vinyet, butir film halus, kedalaman bidang, dan buram gerak terbatas.
- Tekstur PBR yang dibakar di kartu grafis saat memuat (kayu, bambu, tanah, lumpur, pasir, batu, rumbia, kain), lengkap dengan normal, kekasaran, dan oklusi.
- Bayangan bertingkat, langit dengan awan volumetrik, dan cahaya lingkungan HDR yang mengikuti waktu serta cuaca.
- Air dengan pantulan, pembiasan, ombak, buih di tepian, dan riak dari orang serta tiang rumah.
- Daun, pakis, pisang, semak, dan rumput baru yang bergoyang mengikuti angin.
- Ukiran rumah Bugis (`SM_Rumah_Ukiran`), jendela dan pelita yang menyala saat gelap.
- Tokoh dengan wajah, tangan, kaki, dan kain yang lebih rinci, serta kedipan, arah pandang, dan napas.

**Diubah**
- Setelan mutu Rendah, Sedang, Tinggi diganti preset baru. Simpanan lama dipetakan otomatis.

**Diperbaiki**
- Bentuk rumput bocor di memori setiap kali berganti level.

**Tidak dibuat**
- Tombol V-Sync: halaman web tidak bisa mengaturnya, jadi layar Setelan menjelaskannya.
- KTX2: tidak ada berkas gambar yang diunduh, karena semua tekstur dibuat di perangkat.

### 28 Desember 2026, tonggak 4

Diuji di simulasi inti dan browser. Unreal belum menggambar dunia, cuaca, dan rumah roboh, dan penyesuaiannya belum dikompilasi.

**Ditambahkan**
- Tiga dunia baru: Penyeberangan Sungai (bambu, titian sempit, arus, rakit), Kampung Gunung (tanjakan, batu menggelinding, undakan, jembatan gantung), dan Kampung Pesisir (pasir, kelapa jatuh, ombak, angin).
- Delapan cuaca dengan pengaruh sendiri: cerah, mendung, gerimis, hujan deras, badai petir, kabut, angin kencang, dan terik. Pergantiannya diramalkan enam detik sebelumnya. Di mode Cerita cuaca bisa dipilih.
- Petir menyambar tempat yang ditandai lebih dulu, disertai kilat dan guntur. Kilatannya bisa dimatikan di Setelan.
- Rumah bisa roboh bila terlalu miring atau terlalu lama dibawa berlari. Peringatannya muncul lebih dulu, dan tim bisa membangunnya lagi.
- Empat suara baru dan dua pencapaian baru.
- Petunjuk melawan arus saat rumah terseret ke tepi sungai.

**Diubah**
- Batas miring bahaya turun dari 10° ke 7,5°.
- Hujan mendadak bukan lagi kejadian tersendiri; cuaca yang mengaturnya.
- Protokol main bersama versi web naik ke versi 5. Teman harus memuat ulang halamannya.

**Diperbaiki**
- Pegangan yang menggantung di atas air dalam tidak lagi ditawarkan. Sebelumnya pemain bisa memegangnya, hanyut, lalu mengulanginya terus.

### 28 Desember 2026, tonggak 3

Diuji di simulasi inti dan browser. Unreal belum menampilkan kemajuan, dan penyesuaiannya belum dikompilasi.

**Ditambahkan**
- XP, tingkat, dan koin dari setiap perjalanan yang selesai, dihitung `PRProgress` di simulasi inti dan disimpan di peramban.
- Lemari: lima sarung, lima tutup kepala, dan lima warna atap. Semuanya hanya penampilan dan bisa dicoba sebelum dibeli dengan koin.
- Empat tokoh baru yang terbuka di tingkat 2, 4, 6, dan 8. Delapan tokoh lama tetap terbuka untuk semua.
- Enam belas pencapaian.
- Tantangan Harian: level, rintangan, dan sasaran yang sama untuk semua orang pada tanggal yang sama.
- Hadiah di layar hasil: XP, koin, naik tingkat, tokoh baru, pencapaian, dan sasaran harian.

**Diubah**
- Protokol main bersama versi web naik ke versi 4. Pakaian, atap pilihan host, dan hadiah tiap orang ikut terkirim. Teman harus memuat ulang halamannya.
- Pilihan tokoh di menu memakai gambar tokohnya, bukan dua warna.
- Tombol di layar hasil tetap terlihat walau isinya panjang.
- Bila peramban menolak menyimpan, menu memberi tahu bahwa kemajuan akan hilang.
- Dua tab dari peramban yang sama saling memperbarui rekor dan koin.

### 28 Desember 2026, tonggak 2

Diuji di simulasi inti dan browser. Pembungkus Unreal menyesuaikan nama yang berubah, tetapi belum memuat level dan mode baru, dan belum dikompilasi.

**Ditambahkan**
- Level kedua, Jalan Berlumpur: kubangan, lereng licin, akar beringin, dan kerbau yang rebah di jalan. Terbuka setelah dua bintang di Kampung Halaman.
- Mode Balap Waktu: tanpa kejadian acak, hukuman detik untuk barang dan nenek yang jatuh, tiga medali, dan selisih terhadap bayangan waktu terbaik.
- Pilihan mode dan level di menu, tombol lanjut ke level berikutnya, dan tombol ulang di menu jeda.
- Rekor pribadi per level, disimpan di peramban. Skor terbaik dari versi lama ikut dipindahkan.
- Gamepad untuk permainan dan menu. Diuji dengan gamepad tiruan.
- `Tools/lint.sh`: ESLint, sintaks Python dan bash, serta kelengkapan teks.

**Diubah**
- Level menjadi data (`LevelDef`), menggantikan kelas `Level01`. Kampung Halaman tetap identik.
- Mengangkat tinggi lebih cepat melelahkan.
- Protokol main bersama versi web naik ke versi 3, dan host memilih level serta mode. Teman harus memuat ulang halamannya.
- Tajuk pohon digambar sekali per pohon. Panggilan gambar di Jalan Berlumpur turun dari 543 menjadi 289.

**Diperbaiki**
- Bot yang terpeleset di jembatan atau sungai tidak lagi bolak-balik selamanya di samping rumah.
- Tim tanpa pemimpin menata ulang formasi yang berat sebelah, bukan menyeret rumah miring sampai tujuan.

### 28 Desember 2026, tonggak 1

Tonggak 1 dari `docs/TECHNICAL_ROADMAP.md`. Diuji di simulasi inti dan browser; bagian Unreal belum dikompilasi.

**Ditambahkan**
- Bot mengikuti pemain yang mengangkat: arah, laju, putaran, dan saat menurunkan. Mereka memilih pegangan yang membagi beban paling rata.
- Memutar rumah di tempat: Z dan X, dua tombol sentuh, atau D-pad di Unreal.
- Tanda bahaya miring di versi web: cahaya di tepi layar pada sisi yang rendah, panah di sudut yang harus dinaikkan, dan bunyi peringatan.
- Benturan menyebut apa yang tertabrak, mengguncang kamera, dan membuat alat ukur rumah berkedip.
- Kamera menoleh pelan ke arah jalur bila tidak disentuh. Bisa dimatikan di Setelan.
- Petunjuk baru: menunggu semua rekan memegang, tenaga hampir habis, dan beristirahat.
- `docs/`: audit, peta jalan, dan desain untuk versi Gotong Royong Challenge.

**Diubah**
- Rumah baru naik bila paling sedikit tiga orang mengangkat. Sebelumnya satu orang bisa mencungkil satu sudut dan menjatuhkan perabot.
- Tim menunggu pemainnya di titik awal. Sebelumnya tim lima ke atas berangkat sendiri.
- Memegang rumah yang sedang terangkat langsung ikut menahannya.
- Protokol main bersama versi web naik ke versi 2. Halaman lama dan baru tidak saling melihat.

**Diperbaiki**
- Simpanan peramban yang rusak atau dari versi lama tidak lagi menghentikan gim di layar memuat.
- Rumah tidak bisa lagi ditarik jauh ke belakang titik awal.
- Rumah ringan tidak lagi bergetar satu milimeter saat diletakkan.

### 27 Desember 2026

**Ditambahkan**
- Versi web di `Web/`: simulasi inti lewat WebAssembly, level Kampung Halaman lengkap, peran pengangkat dan penjaga, tim 4 sampai 8 dengan bot, tiga tantangan, HUD, setelan, hasil, serta kendali papan ketik, tetikus, dan sentuh.
- `Web/test.mjs` menguji jembatan WebAssembly dengan 20 pertandingan penuh, semua suara, dan teks.
- `check_strings.py` ikut memeriksa teks yang dipakai halaman web.
- Main bersama di versi web, sampai 8 orang lewat saluran `room` claude.ai: buka dan gabung sesi, nama, tokoh unik, peran, hitung mundur, papan nama, bot pengganti, kembali ke slot sendiri setelah muat ulang, hasil, dan main lagi. Diuji dengan saluran tiruan, belum dengan sambungan claude.ai sungguhan.
- `Web/test_party.mjs` menguji main bersama untuk 4, 5, dan 8 orang dengan latensi, kiriman hilang, kedipan sambungan, dan data rusak.
- Dua petunjuk baru: ujung rumah yang tidak dipegang terseret, dan rumah belum lurus di tujuan.

**Diperbaiki**
- Bot tidak lagi merebut pegangan yang sedang didekati pemain sungguhan. Berlaku di versi web dan Unreal; bagian Unreal belum dikompilasi.
- Bot yang menggantikan pemain terputus tidak lagi berdiri diam bila pemain itu sedang berjalan.
- Orang yang memilih pengangkat tidak lagi ditunjuk menjadi penjaga selama ada bot yang bisa menjaga. Aturannya kini di `PRSim::Session`, dipakai versi web dan Unreal.

**Belum ada di versi web**
- Pindah host. Bila host keluar, sesi berakhir untuk semua.
- Bergabung di tengah perjalanan. Orang baru menunggu sampai kembali ke lobi.

### 25 Desember 2026

**Ditambahkan**
- Simulasi inti: rumah, interior, tujuh bagian level, empat cuaca, tujuh kejadian, skor, tutorial, bot, sesi, snapshot, dan interpolasi.
- Modul Unreal: jaringan, karakter, rumah, level, cuaca, audio, HUD, dan menu. Belum dikompilasi.
- Teks bahasa Indonesia dan Inggris.
- Skrip build, uji, multiplayer lokal, dan paket untuk Windows. Belum dijalankan.
- Geometri 20 aset, diekspor ke FBX dengan Blender 5.3.1 dan dibaca ulang oleh `check_fbx.py`. Impor ke Unreal belum dijalankan.
- Dua puluh skill Unreal, `CLAUDE.md`, dan 16 dokumen.

**Diperbaiki**
- Barang yang rebah tidak lagi menembus dinding.
- Tim berlima yang kurang terampil tidak lagi buntu di jembatan.
- Tiang yang tersangkut di sungai lepas sendiri setelah kejadian berakhir.
- Halaman tujuan hanya diperkeras di sekitar rumah, bukan sampai ke bukit.
- Tajuk pohon disembunyikan saat menghalangi kamera.

**Diperbaiki setelah aset pertama kali dibangun di Blender**
- Tangent kini ikut diekspor; sebelumnya hilang pada mesh bertutup silinder.
- Celah tembus cahaya di timpalaja dan di pertemuan lantai dengan dinding ditutup.
- Bidang yang berimpit di kusen jendela dan sudut dinding dipisahkan supaya tidak berkedip.
- Bebek punya warna, leher, dan paruh sendiri, jadi mudah dibedakan dari ayam.

**Diperbaiki setelah tinjauan independen modul Unreal**
- Inti simulasi kini mengenal makro ekspor Unreal; sebelumnya build editor pasti gagal. Uji inti sekarang ikut memeriksa hal ini.
- Rumah tampil di menu dan lobi; sebelumnya snapshot awal terhapus sebelum sempat ditampilkan.
- Karakter rekan tim selalu relevan di jaringan, sepanjang level.
- Sintesis suara latar aman saat level ditutup.
- Host tidak lagi melihat pesan jaringan putus ketika yang terputus hanya satu pemain.
- Pemain tunggal yang meminta peran penjaga selalu mendapatkannya, di slot mana pun.
- Teks `pr.Debug` bisa tampil, dan shader SM6 ikut dipaketkan.
