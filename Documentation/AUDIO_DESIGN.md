# Desain Audio

## Status

Semua suara disintesis kode (`PRSynth` dan `PRMusic`) sebagai **placeholder**. Belum ada orang yang menilai bunyinya; pemeriksaannya baru lewat angka. Gelombangnya teruji: tidak pernah melewati batas, selalu berakhir hening, dan parameter latar dihaluskan supaya tidak ada bunyi klik. Pemutarannya di Unreal **belum pernah dijalankan**.

## Suara

| Kelompok | Suara | Bereaksi terhadap |
|---|---|---|
| Langkah | Tanah, lumpur, kayu, air | Permukaan dan kecepatan |
| Rumah | Derit kayu, gesekan bambu, benturan | Tegangan, kemiringan, kecepatan benturan |
| Perabot | Bunyi berat dan berkelontang | Massa barang dan intensitas |
| Makhluk | Ayam, bebek, teriakan pemain, sorak, dan keluhan | Kejadian, aba-aba, sampai, dan gagal |
| Membangun kembali | Palu kayu | Tiap pukulan pemain |
| Nenek | Terkesiap, menjerit, dan memuji | Suasana hati, jatuh, dan pertolongan |
| Cuaca | Guntur | Jarak sambaran: makin jauh makin terlambat dan makin pelan |
| Bahaya | Rumah roboh, batu bergulir, ombak | Kejadian dan jarak |
| Latar | Angin, hujan, sungai, burung | Cuaca dan jarak ke sungai |
| Musik | Lima lagu asli, satu untuk tiap dunia | Keadaan rumah, bagian jalan, malam, dan hujan |
| Antarmuka | Klik, peringatan, dan bunyi kemenangan | |

## Musik

`MusicComposer` di `PRMusic.cpp` menyusun nada demi nada; `Web/js/music.js` membunyikannya lewat Web Audio. Tiap bunyi alat dihitung sekali lalu disimpan, jadi campurannya dikerjakan utas suara peramban, bukan utas permainan.

| Keadaan | Yang terdengar |
|---|---|
| Rumah diam | Melodi pelan tanpa gendang |
| Rumah berjalan | Gendang ringan, lalu penuh menjelang tujuan |
| Rumah goyah | Lebih cepat dan rapat, melodi hilang; berubah dalam satu ketukan |
| Rumah roboh | Melodi berhenti, tinggal irama orang bekerja |
| Malam atau hujan | Lebih pelan dan lembut |
| Mode yang memburu waktu | Lebih cepat |
| Sampai atau gagal | Penutup yang meriah, atau yang turun perlahan |

| Dunia | Sifat lagu |
|---|---|
| Kampung Halaman | Riang, seperti berjalan pagi |
| Jalan Berlumpur | Jenaka, ketukannya tersandung-sandung |
| Penyeberangan Sungai | Mengalir, suling di depan |
| Kampung Gunung | Khidmat, langkahnya berat |
| Kampung Pesisir | Cerah dan melompat seperti ombak kecil |

Melodinya ditulis untuk gim ini. Warna bunyinya terinspirasi *kacaping*, suling, gendang, gong, dan bilah bambu; bukan salinan lagu daerah, bukan rekaman, dan **belum ditinjau pemusik setempat**.

## Ruang

Suara berada di posisi sumbernya: penuh sampai 3,5 m, lalu melemah sampai hening pada jarak 38,5 m. Dua puluh suara bisa berbunyi bersamaan; bila penuh, yang paling dekat selesai diganti.

## Prinsip

1. **Suara adalah informasi.** Derit mengeras sebelum rumah masuk zona bahaya.
2. **Yang penting tidak tertutup.** Peringatan dan suara nenek lebih keras daripada latar.
3. **Tidak hanya bunyi.** Kejadian penting juga punya keterangan teks.

## Menuju audio final

1. Rekam atau beli suara berlisensi: kayu, bambu, lumpur, ayam, bebek, hujan tropis, sungai.
2. Suara nenek dan teriakan pemain direkam pengisi suara, sebaiknya dengan logat setempat.
3. Musik direkam ulang bersama pemusik setempat dengan kecapi dan suling Bugis; susunan yang sekarang bisa menjadi bahan awal pembicaraannya.
4. Buat MetaSound per kelompok dengan parameter yang sama seperti tabel di atas, lalu ganti isi `UPRSoundPlayer`.
5. Atur submix untuk efek, latar, musik, dan suara manusia.
