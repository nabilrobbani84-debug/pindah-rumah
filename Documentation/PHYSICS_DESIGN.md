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
| Bahaya mulai | 10° |
| Torsi pengaman lunak | mulai 14° |
| Batas keras | 22° |
| Kecepatan linear maksimum | 4 m/dtk |
| Kecepatan putar maksimum | 1,6 rad/dtk |
| Benturan yang tidak merusak | di bawah 0,45 m/dtk |
| Benturan rintangan | hanya memutar arah hadap, tidak menggulingkan |
| Redaman dan gesekan tiang | paling besar 8% massa per sublangkah |
| Keluar dari ujung peta | dianggap tersesat, kembali ke titik aman |

### Pemulihan

1. Torsi penegak kecil selalu aktif, jadi rumah kembali rata bila beban seimbang.
2. Tim boleh menurunkan rumah kapan saja untuk memulihkan tenaga.
3. Integritas habis: rumah ambruk, tim menahan E bersama untuk memperbaikinya, dan perjalanan berlanjut.
4. Rumah terlalu jauh dari jalur selama 6 detik, atau didorong 40 detik tanpa kemajuan: kembali ke titik aman terakhir.
5. Tiang yang tersangkut lepas bila diangkat cukup tinggi, atau sendiri setelah kejadian berakhir. Akar beringin melepas tiang paling lama setelah 12 detik, jadi tidak pernah buntu.

### Medan Jalan Berlumpur

| Bagian | Pengaruh |
|---|---|
| Kubangan | Memperlambat langkah; bisa dihindari dengan menggeser rumah ke sisi kering |
| Lereng licin | Badan jalan miring ke samping dan menyeret kaki ke sisi rendah. Kuda-kuda memangkas tarikannya menjadi 30%. Arah miring berganti di tengah |
| Akar beringin | Tiga akar melintang. Tiang yang rendah tersangkut, tiang yang diangkat tinggi lewat |
| Padang kerbau | Tiga kerbau rebah di jalan. Aba-aba membuat yang di depan bangun dan minggir; kerbau yang tersenggol juga bangun |

Cuacanya selalu basah dan mendung.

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
