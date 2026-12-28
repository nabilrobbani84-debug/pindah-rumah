# Desain Fisika

Kode: `PRHouseCarrying`, `PRInterior`, `PRTerrain`, dan `PRLevel` di `Source/PRSimCore`.

## Mengapa tidak memakai Chaos untuk rumah

Rumah adalah objek yang menentukan menang atau kalah, jadi hasilnya harus stabil, murah dikirim lewat jaringan, dan bisa diuji ribuan kali tanpa editor. Simulasi rumah karena itu ditulis sebagai benda tegar enam derajat kebebasan milik sendiri. Chaos tetap dipakai untuk tabrakan karakter dengan tanah, jembatan, dan rintangan.

Simulasi berjalan di server pada 60 Hz dengan dua sublangkah (120 Hz), memakai integrasi Euler semi-implisit.

## HouseCarryingSystem

| Fitur yang diminta | Penerapan |
|---|---|
| Titik pegangan | Sepuluh: empat di tiap sisi, satu di depan, satu di belakang |
| Gaya pemain | Pegas-peredam vertikal dan dorongan horizontal per pegangan |
| Pembagian beban | Muncul sendiri dari posisi pegangan, medan, dan muatan |
| Titik berat | Struktur ditambah delapan barang, nenek, dan penjaga |
| Kemiringan | Torsi dari semua gaya terhadap titik berat struktur |
| Stabilitas putar | Redaman, torsi penegak, dan batas kecepatan putar |
| Gerak vertikal | Tinggi pegangan 1,25 m, ditambah 0,28 m saat diangkat tinggi |
| Tabrakan | Enam tiang ke tanah, badan rumah ke rintangan silinder |
| Medan | Tinggi, cengkeraman, kecepatan, kedalaman air, dan arus per titik |
| Tegangan | Gabungan kemiringan, beban tidak rata, dan goyangan |
| Kerusakan | Integritas 0 sampai 100 dari benturan, tegangan, dan api |

### Gaya angkat

Untuk tiap pengangkat:

```
F = jepit(17000 * (tinggi_target - tinggi_pegangan) - 2200 * v_z, 0, kapasitas)
```

Kapasitas 2.700 N dikali aba-aba (1,3) dan dikurangi kelelahan (sampai 0,55). Massa gameplay struktur adalah 70 kg ditambah 110 kg per pengangkat, jadi tiga pengangkat memikul kira-kira 75% kapasitas dan tujuh pengangkat 55%.

Mengangkat tinggi menambah kelelahan sampai 80% (`HighLiftDrain`), jadi dipakai seperlunya, misalnya untuk melewati akar.

Tinggi target ikut berayun mengikuti langkah kaki dengan kuadrat kecepatan. Itulah sumber goyangan utama: berjalan lebih cepat selalu berarti lebih goyah.

### Memutar dan mengangkat bersama

- **Putar:** input putar menambah kecepatan menyinggung di pegangan, sebesar 0,45 rad/dtk dikali jaraknya dari titik berat. Rumah berputar di tempat, dan berhenti saat input dilepas.
- **Angkat bersama:** selama rumah masih di tanah, pegangan baru naik bila paling sedikit tiga orang mengangkat. Satu orang tidak bisa lagi mencungkil satu sudut dan menjatuhkan perabot.
- **Rumah dianggap di tanah** bila lima tiang menapak, atau tiga tiang menapak dan para pengangkat memikul kurang dari 35% beratnya.

### Batas dan pengaman

| Pengaman | Nilai |
|---|---|
| Goyah mulai | 5° |
| Bahaya mulai | 7,5° |
| Torsi pengaman lunak | mulai 14° |
| Batas keras | 22° |
| Kecepatan linear maksimum | 4 m/dtk |
| Kecepatan putar maksimum | 1,6 rad/dtk |
| Benturan yang tidak merusak | di bawah 0,45 m/dtk |
| Roboh pada miring bahaya | setelah 2,8 dtk; 1,2 dtk pada 14° ke atas |
| Benturan rintangan | hanya memutar arah hadap, tidak menggulingkan |
| Redaman dan gesekan tiang | paling besar 8% massa per sublangkah |
| Keluar dari ujung peta | dianggap tersesat, kembali ke titik aman |

### Pemulihan

1. Torsi penegak kecil selalu aktif, jadi rumah kembali rata bila beban seimbang.
2. Tim boleh menurunkan rumah kapan saja untuk memulihkan tenaga.
3. Rumah roboh atau integritas habis: tim menahan E bersama untuk membangunnya lagi, dan perjalanan berlanjut.
4. Rumah terlalu jauh dari jalur selama 6 detik, atau didorong 40 detik tanpa kemajuan: kembali ke titik aman terakhir.
5. Tiang yang tersangkut lepas bila diangkat cukup tinggi, atau sendiri setelah kejadian berakhir. Akar beringin melepas tiang paling lama setelah 12 detik, jadi tidak pernah buntu.

### Medan Jalan Berlumpur

| Bagian | Pengaruh |
|---|---|
| Kubangan | Memperlambat langkah; bisa dihindari dengan menggeser rumah ke sisi kering |
| Lereng licin | Badan jalan miring ke samping dan menyeret kaki ke sisi rendah. Kuda-kuda memangkas tarikannya menjadi 30%. Arah miring berganti di tengah |
| Akar beringin | Tiga akar melintang. Tiang yang rendah tersangkut, tiang yang diangkat tinggi lewat |
| Padang kerbau | Tiga kerbau rebah di jalan. Aba-aba membuat yang di depan bangun dan minggir; kerbau yang tersenggol juga bangun |

Cuacanya sering hujan; lihat [Cuaca](#cuaca).

### Keseimbangan gagal dan roboh

- **Olengan (`Sway`):** laju di atas 86% kecepatan penuh menambah ayunan sampai penuh dalam 12 detik. Di bawah itu ayunan mereda dalam 5 detik, lebih cepat dengan kuda-kuda. Ayunan menaikturunkan pegangan di tiap sisi sampai 0,28 m.
- **Hitungan roboh (`Topple`):** berjalan selama rumah di miring bahaya atau ayunan hampir penuh, dan pulih setelah rata. Pada 1, rumah roboh ke sisi yang sedang rendah.
- **Setelah roboh (`Ruin`):** tiang amblas, lantai turun, semua pengangkat jatuh, integritas berkurang 20. `SetRuin` menegakkannya kembali mengikuti kemajuan perbaikan.
- **Batas 7,5°** dipilih dari pengukuran: tim hati-hati paling miring sekitar 6°, tim ceroboh 8° sampai 11°.

### Cuaca

`WeatherSystem` memilih cuaca menurut iklim tiap level dan meramalkannya enam detik sebelumnya. Pengaruhnya masuk ke simulasi lewat empat jalan: kebasahan tanah, gaya angin pada dinding, pengali lelah dan pulih, serta petir.

| Cuaca | Kebasahan paling tinggi | Angin | Lelah | Pulih |
|---|---|---|---|---|
| Cerah | 0 | 0 N | 1,00 | 1,00 |
| Mendung | 0 | 0 N | 0,95 | 1,20 |
| Gerimis | 0,65 | 0 N | 1,00 | 1,10 |
| Hujan deras | 1,00 | 90 N | 1,05 | 1,00 |
| Badai petir | 1,00 | 230 N | 1,05 | 1,00 |
| Kabut | 0,30 | 0 N | 1,00 | 1,05 |
| Angin kencang | 0 | 460 N | 1,00 | 1,00 |
| Terik | 0 | 0 N | 1,45 | 0,75 |

### Medan dunia 3 sampai 5

| Bagian | Pengaruh |
|---|---|
| Titian sempit | Setengah lebar 2,95 m dan menyerong; di luarnya air dalam |
| Arus deras | Menyeret ke samping, makin kuat saat hujan. Mendorong melawan arus selalu cukup untuk kembali ke tengah |
| Rakit | Bergeser dan naik turun menurut `Tick`, jadi host dan tamu menghitung hal yang sama |
| Tanjakan dan turunan | Menarik rumah ke bawah; kuda-kuda menahannya |
| Punggungan dan tanjung | Angin mendorong rumah ke tepi |
| Jembatan gantung | Bergoyang di atas jurang 9 m; yang jatuh kembali ke belakang rumah |
| Pasir | Memperlambat langkah |
| Tepi ombak | Air naik berkala dan mendorong ke samping |

`LevelMap::HasFooting` menolak pegangan yang pijakannya di air dalam atau di bibir titian. Bot, pemain, dan server memakai pemeriksaan yang sama.

### Bot dan formasi

- **Jalan ke pegangan:** bot berjalan lurus bila garisnya tidak menembus rumah. Bila menembus, ia memutari sudut rumah lewat jalur terpendek. Di jembatan sudut itu ditarik ke lantai jembatan.
- **Formasi berat sebelah:** tanpa pemimpin, tim menurunkan rumah dan satu bot pindah bila kepindahannya memangkas beban terberat sampai di bawah 60%.

## HouseInteriorSystem

Barang disimulasikan di ruang lokal rumah: posisi dua dimensi dan satu sudut guling per barang. Pendekatan ini jauh lebih stabil daripada benda tegar bebas di atas lantai yang bergerak, dan cukup beberapa byte per barang di jaringan.

- **Geser:** gravitasi semu (kemiringan ditambah percepatan rumah) melawan gesekan Coulomb.
- **Guling:** pendulum terbalik pada rusuk alas. Barang tinggi dan ramping, seperti lemari dan kursi, lebih mudah tumbang.
- **Tabrakan:** antarbarang sebagai kotak dengan impuls kekekalan momentum, dan dengan dinding. Barang ringan yang membentur dinding terlalu kencang akan tumpah.
- **Rebah:** barang yang jatuh tetap utuh di dalam ruangan; dinding menahan ujungnya.
- **Umpan balik:** massa semua barang dikirim ke simulasi rumah sebagai muatan, jadi lemari yang bergeser ikut memiringkan rumah.

| Barang | Massa (kg) | Gesekan | Bobot nilai |
|---|---|---|---|
| Lemari | 48 | 0,15 | 25 |
| Meja | 20 | 0,13 | 10 |
| Kompor | 14 | 0,10 | 20 |
| Tempayan | 9 | 0,08 | 12 |
| Kursi (dua) | 6 | 0,09 | 8 |
| Alat dapur | 5 | 0,055 | 9 |
| Foto keluarga | 3 | 0,07 | 8 |

Permintaan awal menyebut *physics constraints* untuk interaksi. Pegangan penjaga dimodelkan sebagai tambahan gesekan dan torsi penahan, bukan constraint Chaos, karena constraint pada lantai yang bergerak mudah bergetar.

## Tampilan debug

Ketik `pr.Debug 1` di konsol pada build non-Shipping. Yang tergambar: titik berat, titik pegangan, gaya tiap pemain, status keseimbangan, kontak tiang, dan kecepatan putar.

## Pengujian

Uji otomatis mencakup pembagian beban, titik berat, batas miring, pemulihan, tabrakan, tersangkut, kelelahan, terpeleset, input tidak sah, guling, dinding, dan guncangan ekstrem. Hasilnya di [TESTING_PLAN.md](TESTING_PLAN.md).

## Mengubah angka

Semua parameter rumah ada di `CarryTuning`, dan barang di `kDefs` dalam `PRInterior.cpp`. Setelah mengubahnya, jalankan uji lalu playtest untuk tim 4 sampai 8 dengan keterampilan 0,25 dan 0,95.
