# Dokumen Desain: Pindah Rumah, Gotong Royong Challenge

Dokumen ini memuat arah gim versi browser. Angka aturan yang sudah berjalan ada di [Documentation/GAME_DESIGN_DOCUMENT.md](../Documentation/GAME_DESIGN_DOCUMENT.md). Tanda **(ada)** berarti sudah bisa dimainkan; selain itu masih rancangan.

## Visi

Sekelompok orang mengangkat satu rumah panggung Bugis dan membawanya melewati kampung, lumpur, sungai, gunung, dan pantai. Nenek tetap duduk di dalam.

Prinsip yang dipinjam dari gim sejenis, tanpa meniru aset atau tokohnya:

| Dari | Prinsip | Wujudnya di sini |
|---|---|---|
| Human: Fall Flat | Fisika sebagai lelucon | Rumah miring, orang terpeleset, lemari tumbang |
| Overcooked | Peran dan waktu yang menekan | Pengangkat di luar, penjaga di dalam, aba-aba bersama |
| Moving Out | Barang besar, jalan sempit | Memutar rumah agar muat di jembatan dan gang |
| Gang Beasts | Tokoh yang lucu | Mata membelalak, sarung berkibar, teriakan |

## Pegangan desain

1. **Paham dalam sepuluh detik.** Pegang, angkat, jalan. Sisanya dipelajari sambil lalu.
2. **Pemain memimpin.** Rumah pergi ke mana pemain mau. Bot membantu, tidak mengambil alih.
3. **Selalu ada pilihan cepat atau aman.** Berjalan cepat membuat rumah bergoyang.
4. **Salah itu lucu dan bisa dipulihkan.** Tidak ada layar kalah.
5. **Rasa Nusantara nyata.** Rumah panggung, *songkok*, sarung, kelapa, dan kata aba-aba, bukan hiasan umum.

## Menit pertama

| Detik | Yang terjadi |
|---|---|
| 0 sampai 5 | Tekan Mulai main. Kamera di belakang rumah, bot sudah menuju pegangannya |
| 5 sampai 12 | Petunjuk menunjuk pegangan terdekat: pegang |
| 12 sampai 18 | Tahan Spasi. Seluruh tim mengangkat bersama pemain |
| 18 sampai 60 | Tahan W. Tim mengikuti; rumah mulai bergoyang bila terlalu cepat |

## Gotong royong dengan bot

- Bila ada pengangkat manusia, bot mengikuti arah, laju, putaran, angkat, dan kuda-kudanya. Beberapa manusia dirata-rata, jadi harus sepakat.
- Bot menempati pegangan yang membuat beban paling rata terhadap posisi pemain, dan mengangkat sisi yang rendah.
- Bila pemain melepas rumah, tim menurunkannya dan menunggu. Bila pemain terjatuh, tim menahan rumah di tempat.
- Bot hanya menentukan jalan sendiri bila tidak ada pengangkat manusia, misalnya saat pemain menjadi penjaga.

## Kendali

| Tindakan | Papan ketik | Sentuh | Gamepad **(ada)** |
|---|---|---|---|
| Bergerak | WASD | Tongkat kiri | Stik kiri |
| Pegang, tahan | E | Pegang | X |
| Angkat, turunkan | Spasi, C | Angkat, Turun | A, B |
| **Putar rumah** | Z, X | Dua tombol putar | LB, RB |
| Kuda-kuda | Shift | Kuda-kuda | RT |
| Aba-aba | Q | Aba-aba | Y |
| Dorong barang (penjaga) | F | Dorong | LT |
| Kamera | Tetikus | Geser layar | Stik kanan |
| Jeda | Esc | Tombol jeda | Start |

Petunjuk di layar mengikuti alat yang terakhir dipakai, dengan nama tombol Xbox atau PlayStation.

Kamera menoleh pelan mengikuti jalur saat pemain berjalan dan tidak sedang memutar kamera. Bisa dimatikan.

## Membaca bahaya

Kemiringan punya tiga tahap: stabil, goyah (5 derajat), dan bahaya (7,5 derajat). Tiap tahap terlihat di tiga tempat sekaligus: penanda di sudut yang rendah, warna di tepi layar pada arah yang sama, dan bunyi kayu. Benturan mengguncang kamera sesuai kerasnya dan menyebut apa yang tertabrak.

## Mode

| Mode | Isi | Tonggak |
|---|---|---|
| Cerita **(ada)** | Dunia berurutan, dua bintang membuka yang berikutnya. Kelima dunia sudah ada | 2 |
| Balap Waktu **(ada)** | Level yang sudah terbuka, tanpa kejadian acak, bayangan waktu terbaik | 2 |
| Tantangan Harian **(ada)** | Level, rintangan, dan satu sasaran dari tanggal; sama untuk semua orang | 3 |
| Tantangan **(ada)** | Satu aturan khusus di level mana pun; dua bintang berarti lulus. Tiap hari satu aturan memberi hadiah tambahan | 7 |
| Tanpa Akhir **(ada)** | Etape demi etape yang makin berat, sampai rumah tidak bisa dibangun lagi. Kode jalur yang sama memberi jalur yang sama | 7 |
| Main Bersama | 2 sampai 4 orang, bot mengisi sisanya **(ada, di claude.ai)**. Berlaku untuk semua mode. Kode ruang dan tautan undangan untuk situs lain sudah dibuat, **menunggu servernya dipasang** | 9 |

Di Balap Waktu, barang jatuh menambah 5 detik, nenek jatuh 5 detik, nenek pingsan 10 detik, dan rumah rusak sampai 20 detik. Medalinya:

| Level | Emas | Perak | Perunggu |
|---|---|---|---|
| Kampung Halaman | 3:25 | 4:00 | 5:00 |
| Jalan Berlumpur | 3:00 | 3:35 | 4:35 |
| Penyeberangan Sungai | 2:52 | 3:25 | 4:20 |
| Kampung Gunung | 3:15 | 3:50 | 4:55 |
| Kampung Pesisir | 3:15 | 3:50 | 4:55 |

### Mode Tantangan

| Aturan | Yang berubah |
|---|---|
| Hujan Seharian | Hujan deras dari awal sampai tujuan |
| Tanpa Kuda-kuda | Kuda-kuda tidak berlaku |
| Belum Sarapan | Tenaga habis 1,8 kali lebih cepat dan pulih lebih lambat |
| Lumbung Penuh | Rumah 35% lebih berat, terutama terasa di tim besar |
| Kayu Tua | Kerusakan rumah dua kali lipat |
| Lantai Licin | Gesekan perabot dengan lantai tinggal separuh |
| Hari Pasar | Kejutan di jalan datang sampai empat kali lebih sering |
| Satu Kesempatan | Rumah roboh sekali, perjalanan gagal |

Kelulusan dicatat per aturan dan per level. Lulus pertama kali memberi 25 koin, dan aturan hari ini memberi 40 koin lagi sekali sehari. Lulus kedelapan aturan membuka pencapaian Tahan Uji.

### Mode Tanpa Akhir

- **Jalur** dirakit dari kode empat angka. Kode yang sama selalu memberi jalan, rintangan, cuaca, dan kejadian yang sama di semua perangkat, jadi teman bisa saling menantang. Jalur Hari Ini memakai kode dari tanggal.
- **Etape** sepanjang 80 sampai 135 meter meminjam alam salah satu dari lima dunia, dan tidak pernah dua kali berturut-turut.
- **Makin berat:** setiap etape menambah kesulitan, kerusakan, dan rasa lelah. Kayu juga melapuk pelan, jadi berlama-lama ada harganya.
- **Istirahat** di ujung etape memperbaiki rumah sedikit, makin lama makin sedikit.
- **Berakhir** ketika rumah roboh dengan keutuhan habis. Yang dicatat adalah jarak terjauh dan jumlah etape. Hadiahnya mengikuti jarak, dengan batas.

## Dunia

| # | Dunia | Mekanik khas | Rintangan | Suasana |
|---|---|---|---|---|
| 1 | Kampung Bugis **(ada)** | Belajar memegang dan berjalan serempak | Ayam, gerobak, pagar | Pagi cerah, sawah hijau |
| 2 | Jalan Berlumpur **(ada)** | Licin; laju dan kuda-kuda menentukan | Kubangan, akar, kerbau yang rebah di jalan | Mendung, tanah merah |
| 3 | Penyeberangan Sungai **(ada)** | Titian sempit; rumah harus diputar agar muat | Rumpun bambu, titian miring, arus deras, rakit yang bergeser | Kabut pagi, bambu |
| 4 | Kampung Gunung **(ada)** | Tanjakan menarik mundur, turunan menarik maju | Batu menggelinding, undakan sawah, punggungan berangin, jembatan gantung di atas jurang | Pinus, sawah bertingkat, air terjun |
| 5 | Kampung Pesisir **(ada)** | Pasir memperlambat, angin mendorong dinding rumah | Kelapa jatuh, ombak berkala, tanjung berangin, perahu di pantai | Terik, laut, pinisi dan bagang |

Kampung Halaman memuat contoh lumpur, jembatan, dan sungai. Dunia 1 akan dipersingkat menjadi tutorial setelah diuji orang sungguhan.

Kampung Gunung dengan tim empat orang adalah tantangan terberat saat ini: bot rata-rata hanya meraih dua bintang.

## Cuaca

Cuaca berganti sepanjang jalan dan selalu diramalkan enam detik sebelumnya di layar. Di mode Cerita pemain juga bisa memilih satu cuaca tetap. Balap Waktu selalu memakai cuaca khas dunianya supaya adil.

| Cuaca | Pengaruh pada permainan |
|---|---|
| Cerah | Tidak ada |
| Mendung | Tenaga pulih lebih cepat |
| Gerimis | Tanah pelan-pelan licin |
| Hujan deras | Tanah sangat licin, sungai naik, angin ringan |
| Badai petir | Seperti hujan deras, ditambah angin dan sambaran petir |
| Kabut | Jarak pandang pendek; lampu minyak menyala di sepanjang jalan |
| Angin kencang | Mendorong dinding rumah; kuda-kuda menahannya |
| Terik | Lebih cepat lelah dan lebih lambat pulih; tanah cepat kering |

**Petir adil.** Tempat sambarannya ditandai lingkaran di tanah sebelum jatuh. Menjauh atau memasang kuda-kuda menyelamatkan pemain. Kelapa jatuh memakai aturan yang sama.

**Kilatan aman.** Paling cepat satu kilatan per 1,2 detik, dan bisa dimatikan di Setelan.

## Rumah roboh

Rumah roboh karena dua sebab, dan keduanya memberi waktu untuk bereaksi:

1. **Terlalu miring.** Melewati batas bahaya memulai hitungan mundur 1,2 sampai 2,8 detik, makin miring makin singkat.
2. **Terlalu terburu-buru.** Berlari terus membuat rumah mengayun makin besar. Berjalan santai atau kuda-kuda meredakannya.

Peringatan "Hampir roboh!" muncul bersama cincin merah di penunjuk keseimbangan. Bila tetap roboh, tiang patah, puing terlempar, semua pengangkat jatuh, dan rumah kehilangan 20 poin keutuhan. Perjalanan tidak berakhir: tim menahan E bersama untuk membangunnya lagi.

## Kemajuan

Semua di bagian ini sudah ada di versi browser. Aturannya di `PRProgress`.

- **XP** dari setiap perjalanan yang selesai: 100, ditambah skor atau medali. Tingkat 2, 4, 6, dan 8 membuka satu tokoh. Delapan tokoh pertama selalu terbuka.
- **Koin** dari bintang atau medali, barang yang masih tegak, naik tingkat, dan tantangan harian. Dipakai untuk sarung, tutup kepala, dan warna atap, 60 sampai 400 koin.
- **Pencapaian**, delapan belas, untuk hal yang lucu maupun yang sulit. Misalnya Jatuh Bangun (ambruk tiga kali tetapi tetap sampai), Senam Lumpur (terpeleset tiga kali), dan Numpang Lewat (kerbau memberi jalan).
- **Tantangan Harian** mengambil level, rintangan, dan sasaran dari tanggal, jadi semua orang mendapat yang sama. Hadiahnya sekali sehari; mengulang tetap memberi XP dan koin biasa.
- **Rekor pribadi** per level: skor tiap tantangan, bintang, dan waktu balap.
- Barang yang belum dimiliki bisa dicoba dulu di Lemari.
- Kosmetik tidak pernah memengaruhi tenaga atau laju. Tidak ada pembelian dengan uang.

| Sasaran harian | Tercapai bila |
|---|---|
| Bintang | Lima bintang |
| Nenek | Nenek tidak pernah jatuh |
| Barang | Paling banyak empat barang jatuh |
| Aba-aba | Empat aba-aba yang kompak |
| Waktu | Tiba sebelum batas medali emas |
| Rumah | Tiba 99% utuh |

Nama tokoh baru (Indo Rannu, La Tinro, I Rennu, Ambo Tuwo) dan istilah pakaiannya **perlu ditinjau penutur Bugis**.

## Gambar

Tiga dimensi bergaya, bukan realistis: bentuk bersih, warna hangat, bayangan lembut. Rumah adalah bintangnya, dengan papan kayu, atap rumbia, *timpalaja* bersusun, dan ukiran. Setiap efek harus lolos ukuran kinerja lebih dulu. Sejak tonggak 5 materialnya PBR dan ada preset sampai 4K; cirinya tetap hangat dan mudah dibaca.

## Suara

Lima lagu asli, satu untuk tiap dunia, dengan bunyi yang terinspirasi *kacaping*, suling, gendang, gong, dan bilah bambu **(ada, sementara)**. Lagunya mengikuti rumah: gendang masuk saat rumah berjalan, irama makin rapat saat goyah, melodi berhenti saat roboh, dan penutupnya berbeda untuk sampai dan gagal. Malam dan hujan membuatnya lebih lembut. Kayu berderit mengikuti tegangan rumah, nenek menegur sebelum jatuh.

Semuanya dibuat dari rumus, bukan salinan lagu daerah, dan belum ditinjau pemusik setempat.

## Raut dan gerak

Wajah menceritakan keadaan tanpa HUD: takut saat rumah miring, mengejan saat beban berat, meringis saat terjatuh, dan tertawa saat sampai. Tim bersorak dengan tangan terangkat, memalu saat membangun kembali rumah, dan lesu saat gagal. Nenek dan warga ikut bereaksi. Semuanya hanya tampilan dan tidak mengubah aturan.

## Papan peringkat

Hanya untuk Balap Waktu yang dimainkan sendiri, karena di sana semua orang mendapat rintangan yang sama. Satu papan per level, dan semuanya mulai lagi setiap Senin pukul 00.00 WITA, jadi pemain baru selalu punya kesempatan.

- Mengirim hasil selalu pilihan pemain, lewat tombol di layar hasil. Tidak pernah otomatis.
- Pemain tercatat sebagai tokoh dan empat angka, misalnya *I Tenri 4821*. Tidak ada nama atau teks bebas, jadi tidak ada yang perlu dimoderasi.
- Hanya waktu terbaik pekan ini yang dihitung. Ukuran tim dan peran ditampilkan, tidak dipisah.
- Peringkat tidak memberi koin atau barang.

## Menu

Layar awal hanya menanyakan satu hal: main atau tidak. Tombol **Mulai main** langsung memulai pilihan terakhir. Yang lain ada di halamannya sendiri: perjalanan (mode, dunia, aturan, cuaca, tim), tokoh dan peran, serta main bersama. Papan nama gimnya berbentuk rumah panggung dan ikut miring bersama rumah di belakangnya.

## Aksesibilitas

Ada sekarang: dua bahasa, ukuran HUD, warna aman buta warna, keterangan bunyi, guncangan bisa dimatikan, kepekaan kamera. Main bersama dan kendali lanjutan tidak pernah wajib.

## Ukuran keberhasilan

1. Pemain baru mengangkat rumah kurang dari 20 detik setelah menekan Mulai main.
2. Pemain yang mundur, berhenti, atau berputar melihat rumah menurut dalam setengah detik.
3. Pemain yang selalu berlari mendapat bintang lebih sedikit daripada yang mengatur laju.
4. Ada minimal satu kejadian lucu per menit.
