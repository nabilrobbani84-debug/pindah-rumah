# Game Design Document

*One House. One Team. One Very Difficult Journey.*

Angka di dokumen ini diambil dari kode `Source/PRSimCore`. Bila keduanya berbeda, kode yang benar dan dokumen ini perlu diperbarui.

## 1. Gambaran umum

PINDAH RUMAH adalah gim kooperatif berbasis fisika untuk 4 sampai 8 pemain di PC Windows. Tim memindahkan satu rumah panggung utuh, terinspirasi *Mappalette Bola*, tradisi gotong royong memindahkan rumah di masyarakat Bugis. Pengangkat bekerja di luar. Satu penjaga berada di dalam bersama nenek dan perabotannya.

Tiga pegangan desain:

1. **Rumah adalah pemain utama.** Semua orang memengaruhinya, dan semua masalah terlihat dari kemiringannya.
2. **Kacau, tetapi bisa dibaca.** Setiap gangguan diberi peringatan, dan setiap kesalahan punya sebab yang jelas.
3. **Gagal itu bagian dari cerita.** Jatuh, terbakar, dan ambruk bisa dipulihkan. Tidak ada layar kalah.

## 2. Putaran permainan inti

Lobi, pilih tokoh, angkat rumah, lewati tujuh bagian jalur, turunkan di halaman baru, lihat skor, lalu buka tantangan berikutnya. Satu perjalanan memakan waktu sekitar 3 sampai 4 menit bagi bot; waktu patokan skor 210 detik.

Dari detik ke detik: **baca** kemiringan, **sepakati** arah dan aba-aba, **bergerak**, lalu **pulihkan** yang goyah.

## 3. Peran

| Peran | Jumlah | Tugas |
|---|---|---|
| Pengangkat | 3 sampai 7 | Memegang salah satu dari sepuluh titik, mengangkat, menahan, dan mengarahkan rumah |
| Penjaga | 1 | Menahan perabot, menegakkan yang jatuh, menolong nenek, memadamkan api |

Penjaga dipilih dari pemain yang meminta peran itu di lobi. Bot mengisi tempat kosong sampai tim berisi lima, dan menggantikan pemain yang terputus.

Bot mengikuti pengangkat manusia: arah, laju, putaran, dan saat menurunkan. Bila ada beberapa orang yang memegang, permintaan mereka dirata-rata. Bot menunggu bila tidak ada orang yang memegang, dan hanya menentukan jalan sendiri bila semua pengangkat adalah bot.

## 4. Tokoh dan kemampuan

Ada delapan tokoh: Baso, Besse, La Upe, I Tenri, La Beddu, I Mina, La Nakku, dan I Cinnong. Perbedaannya hanya penampilan, supaya tidak ada pilihan yang salah. Nama-nama ini masih perlu ditinjau penutur Bugis.

| Kemampuan | Papan ketik | Gamepad | Catatan |
|---|---|---|---|
| Bergerak | WASD | Stik kiri | Bebas 4,2 m/dtk; mengangkat paling cepat 1,5 m/dtk |
| Angkat tinggi | Spasi | Tombol bawah | Menambah 0,28 m |
| Turunkan | C atau Ctrl | Tombol kanan | Rumah turun pelan |
| Putar rumah | Z dan X | D-pad kiri dan kanan | Berputar di tempat, sekitar 25 derajat per detik |
| Kuda-kuda | Shift | Pelatuk kanan | Cengkeraman 1,35 kali, ayunan langkah 0,4 kali, kecepatan 0,55 kali |
| Pegang, tahan, tolong | E | Tombol kiri | Tergantung peran dan sasaran |
| Dorong | F atau klik kiri | Bahu kanan | Penjaga menggeser barang |
| Aba-aba | Q | Tombol atas | Semua pemain bisa memberi |

## 5. Mengangkat rumah

- Tiap pegangan berada di posisi berbeda, jadi rumah miring ke sisi yang kekurangan orang.
- Tenaga angkat dibatasi 2.700 N per orang. Beban berat menguras tenaga; saat habis, kekuatan turun ke 55%.
- Berjalan cepat membuat rumah berayun. Kecepatan selalu ditukar dengan kestabilan.
- **Aba-aba:** setelah Q ditekan, jendela 1,2 detik terbuka. Bila minimal 70% pengangkat menahan Angkat, tenaga tim naik 1,3 kali selama 5 detik. Jeda berikutnya 10 detik.
- Kaki hanya terpeleset bila pemain memaksa atau terburu-buru di permukaan licin. Meter peringatan terisi lebih dulu.

## 6. Permainan di dalam rumah

Delapan barang: lemari, kompor, meja, dua kursi, alat dapur, tempayan, dan foto keluarga. Efek miring di dalam dilebihkan 1,8 kali, supaya goyangan kecil pun memberi penjaga pekerjaan.

| Tindakan | Cara | Akibat |
|---|---|---|
| Grab dan Hold | Tahan E di dekat barang | Gesekan 2,2 kali dan daya guling dilawan |
| Push | F | Menggeser barang ke tempat aman |
| Stabilize | Tahan E pada barang yang mulai miring | Barang kembali tegak |
| Recover | Tahan E pada barang yang jatuh | Barang berdiri lagi dan sebagian nilainya kembali |
| Rescue | Tahan E pada nenek | Nenek duduk lagi |
| Padamkan | Tahan E di api | Api mati |

Kompor yang jatuh menyalakan api yang menggerogoti rumah sampai dipadamkan. Lemari yang menimpa penjaga hanya membuatnya oleng 1,5 detik.

**Nenek** punya ketenangan 0 sampai 100 dengan empat suasana: tenang, waspada, takut, panik. Miring dan benturan menurunkannya; rumah yang rata memulihkannya. Ia merosot dari kursi hanya bila kemiringan bertahan, jadi penjaga sempat bereaksi. Ia memuji tim yang membawa rumah dengan tenang.

## 7. Fisika sebagai permainan

Pemain tidak menekan tombol "geser rumah". Mereka memberi gaya di titik pegangan, dan rumah bereaksi. Letak perabot ikut menggeser titik berat, sehingga pekerjaan penjaga dan pengangkat saling memengaruhi. Lihat [PHYSICS_DESIGN.md](PHYSICS_DESIGN.md).

## 8. Interaksi lingkungan

| Permukaan | Pengaruh |
|---|---|
| Tanah kering | Normal |
| Tanah basah | Cengkeraman turun sampai 0,72 |
| Lumpur | Cengkeraman 0,42 sampai 0,55, kecepatan 0,7 kali, ayunan 1,5 kali |
| Petak sawah | Lebih rendah 0,4 m, licin, dan lambat |
| Jembatan | Berayun bila tim melewati 1,15 m/dtk |
| Sungai | Arus mendorong ke samping; air lebih dari 1 m menghanyutkan pemain |

Cuaca terdiri dari cerah, mendung, hujan ringan, dan hujan deras. Hujan membasahi tanah sedikit demi sedikit, dan jalan mengering setelahnya.

## 9. Kejadian dinamis

| Kejadian | Tempat | Peringatan | Jawaban yang benar |
|---|---|---|---|
| Ayam menyeberang | Sawah, kampung | 3 dtk | Kuda-kuda |
| Rombongan bebek | Sawah, sungai | 3 dtk | Kuda-kuda |
| Hujan tiba-tiba | Sawah, lumpur, kampung | 5 dtk | Melambat |
| Jembatan berayun | Jembatan | 3 dtk | Pelan dan di tengah |
| Tiang tersangkut akar | Lumpur, sungai | 2,5 dtk | Angkat tinggi bersama |
| Gerobak di jalan | Kampung | 5 dtk | Ambil sisi kosong |
| Angin kencang | Sawah, jembatan, sungai | 3 dtk | Kuda-kuda |

Perabot jatuh dan jembatan tidak stabil juga muncul langsung dari fisika. Warga di pinggir jalan melambai saat peringatan berbunyi.

Pengatur kejadian mengikuti lima aturan keadilan: selalu memberi peringatan, tidak mengulang kejadian yang sama berturut-turut, menahan diri saat tim kewalahan, diam saat rumah rusak atau pemain jatuh, dan selalu menyisakan jalan keluar.

## 10. Kemajuan

Tiga tantangan: **Santai**, **Menantang**, dan **Nekat**. Dua bintang membuka tantangan berikutnya di komputer host.

## 11. Kenaikan kesulitan

Di dalam level, tiap bagian menambah satu mekanik:

| # | Bagian | Panjang | Yang baru |
|---|---|---|---|
| 1 | Halaman awal | 20 m | Memegang dan mengangkat |
| 2 | Pematang sawah | 40 m | Berjalan serempak di jalur sempit |
| 3 | Jalan berlumpur | 32 m | Licin dan tiang tersangkut |
| 4 | Jembatan kayu | 36 m | Mengatur kecepatan |
| 5 | Tepian sungai | 28 m | Melawan arus dengan aba-aba |
| 6 | Jalan kampung | 40 m | Bermanuver di antara rintangan |
| 7 | Halaman baru | 10 m | Menurunkan dengan tepat |

Antartantangan, nilai kesulitan naik dari 0,35 ke 0,60 lalu 0,85. Jeda minimum antarkejadian memendek dari sekitar 10 ke 6 detik.

## 12. Skor

| Bagian | Maksimum | Dasar |
|---|---|---|
| Waktu | 2.500 | Dibanding 210 detik, dihitung sejak rumah pertama terangkat |
| Keutuhan rumah | 2.500 | Dikurangi 15% per ambruk dan 5% per kembali ke titik aman |
| Perabot | 2.000 | Barang jatuh bernilai 20%; yang ditegakkan minimal 60% |
| Kenyamanan nenek | 2.000 | Rata-rata ketenangan, dikurangi jatuh dan pingsan |
| Kekompakan | 1.000 | Kestabilan dan aba-aba yang berhasil |

Bintang: 9.200, 8.000, 6.500, dan 4.500. Tim yang sampai selalu mendapat minimal satu bintang.

## 13. Alasan bermain lagi

Urutan kejadian berubah setiap perjalanan, cara bermain tim tiga pengangkat berbeda dari tujuh, peran penjaga terasa seperti gim lain, dan bintang kelima menuntut kerja sama yang rapi. Level tambahan ada di roadmap.

## 14. Pengalaman multiplayer

- Host membuka sesi, teman bergabung lewat alamat IP. Belum ada undangan Steam atau pencarian sesi.
- Empat pemain dibutuhkan untuk mulai, atau host menyalakan bot.
- Pemain yang terputus digantikan bot dan bisa kembali ke tempatnya dalam 120 detik.
- Menu jeda tidak menghentikan permainan tim.

## 15. Antarmuka

HUD menaruh alat keseimbangan di kiri bawah, tujuan di tengah atas, dan petunjuk di tengah bawah. Rinciannya di [UI_UX_GUIDE.md](UI_UX_GUIDE.md).

## 16. Arah audio

Kayu yang berderit memberi tahu tegangan sebelum mata melihatnya. Lima lagu asli, satu untuk tiap dunia, mengikuti keadaan rumah. Lihat [AUDIO_DESIGN.md](AUDIO_DESIGN.md).

## 17. Arah visual

Cahaya siang tropis, kayu tua, jerami, dan hijau sawah, dengan kontras jelas antara jalur dan bahaya. Target akhirnya realistis; yang ada sekarang masih bentuk sederhana. Lihat [ENVIRONMENT_ART_GUIDE.md](ENVIRONMENT_ART_GUIDE.md).

## 18. Aksesibilitas

Palet aman buta warna, keterangan bunyi, ukuran HUD, guncangan kamera yang bisa dimatikan, kepekaan kamera, dan petunjuk yang bisa disembunyikan. Informasi keseimbangan selalu tampil sebagai bentuk dan kata, bukan warna saja. Pemetaan ulang tombol **belum ada**.

## 19. Lokalisasi

Semua teks berada di tabel `PR_id.csv` dan `PR_en.csv` dengan 154 kunci. Bahasa baru cukup menambah satu tabel dan satu pilihan setelan. `Tools/check_strings.py` memeriksa kunci yang hilang, tidak terpakai, dan placeholder yang tidak cocok.
