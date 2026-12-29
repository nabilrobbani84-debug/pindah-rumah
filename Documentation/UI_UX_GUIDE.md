# Panduan UI dan UX

## Status

Semua halaman ditulis dengan Slate. Tampilannya **belum pernah dilihat di Unreal**, jadi jarak dan ukuran perlu disesuaikan setelah kompilasi pertama.

## Halaman

| Halaman | Isi |
|---|---|
| Menu utama | Main bersama, latihan dengan bot, setelan, keluar |
| Main bersama | Nama, buka sesi, alamat host, gabung, masuk lagi |
| Lobi dan pilih tokoh | Delapan tempat, delapan tokoh, minta jadi penjaga, siap, tantangan, bot |
| Memuat | Judul dan satu kiat |
| Jeda | Lanjut, setelan, tinggalkan sesi |
| Setelan | Mutu gambar, suara, musik, kamera, ukuran HUD, aksesibilitas, bahasa |
| Hasil | Bintang, lima nilai, jumlah, dan status tantangan berikutnya |

Layar awal versi web:

| Halaman | Isi |
|---|---|
| Awal | Papan nama berbentuk rumah, **Mulai main**, Pilih perjalanan, Main Bersama, Tokoh dan peran, Pencapaian, Cara main, Setelan, dan kartu pemain (nama, tingkat, koin) |
| Pilih perjalanan | Mode, dunia dengan gambar kecil, aturan atau kode jalur, tantangan, cuaca, ukuran tim, dan tombol main |
| Tokoh dan peran | Peran, dua belas tokoh, dan Lemari; kamera mendekat ke tim |

Dialog yang hanya muncul bila server main bersama sudah diisi:

| Dialog | Isi |
|---|---|
| Main Bersama dengan kode ruang | Nama, **Buat ruang**, kolom kode, lalu kode besar dengan tombol Bagikan dan Salin tautan |
| Peringkat pekan ini | Pilihan level, dua puluh waktu teratas, letak sendiri, dan sisa waktu pekan ini |
| Hasil Balap Waktu | Tombol **Kirim ke papan peringkat** dengan penjelasan apa yang dicatat |

Tiap tombol di halaman awal menuliskan pilihan yang sedang berlaku, jadi pemain baru cukup menekan **Mulai main**. Escape atau tombol B kembali ke halaman awal, dan tombol panah berpindah antartombol. Papan nama ikut miring bersama rumah di belakangnya, kecuali bila perangkat meminta gerak dikurangi. Halaman awal tidak perlu digulir di layar 360 × 640 sampai 1920 × 1080.

Mode di versi web:

| Mode | Pilihan di menu | Yang khusus saat bermain |
|---|---|---|
| Cerita | Level, cuaca, tantangan | |
| Balap Waktu | Level | Selisih dengan rekor dan bayangan |
| Tantangan Harian | Tidak ada; semuanya dari tanggal | Sasaran hari ini |
| Tantangan | Level dan satu dari delapan aturan; yang sudah lulus bertanda centang, dan aturan hari ini diberi tanda | Nama aturan di bawah cuaca |
| Tanpa Akhir | Kode jalur empat angka, tombol Acak dan Jalur Hari Ini | Nomor etape dan jarak total; layar tertutup sebentar dengan nama etape berikutnya |

Tamu melihat pilihan host, tetapi tidak bisa mengubahnya.

Setelan grafis versi web:

| Pilihan | Isi |
|---|---|
| Preset | Resolusi Penuh, Performa Optimal, Seimbang, Kualitas Ultra, 4K Sinematik, masing-masing dengan satu kalimat penjelasan; mengubah satu pilihan membuatnya "Atur sendiri" |
| Kebijakan gambar | Resolusi Penuh: ukuran gambar tidak pernah turun, dan resolusi dinamis terkunci. Adaptif: ukuran tetap, dan pemain diberi saran bila perangkat kewalahan |
| Resolusi | Otomatis, 1080p, 1440p, 4K |
| Tekstur dan bayangan | Rendah, Sedang, Tinggi, Ultra; bayangan juga bisa dimatikan |
| Antialias | Mati, FXAA, SMAA |
| Oklusi ambien | Mati, Sedang, Tinggi |
| Efek kamera | Mati, Sedang, Ultra |
| Skala gambar | 50% sampai 200%. Resolusi dinamis ada, tetapi mati sampai pemain menyalakannya |
| Ukuran sebenarnya | Ukuran gambar dan layar selalu tertulis; kata "4K asli" hanya muncul bila gambar benar-benar 3840 × 2160 |
| Peringatan | Muncul bila pilihan terlalu berat untuk kartu grafis atau memorinya |
| Saran | Kotak di layar Jeda dan Setelan dengan tombol Terapkan dan Biarkan. Yang disarankan hanya efek; resolusi pilihan pemain tidak disentuh |
| Pemantau kinerja | Bisa dinyalakan dan dimatikan: FPS, waktu frame, 5% dan 1% terlama, puncak, waktu kartu grafis, panggilan, segitiga, memori, penyebab tersendat, dan penghambat |
| V-Sync | Tidak ada tombolnya, karena halaman web tidak bisa mengaturnya; layar menjelaskannya |

## HUD

| Bagian | Letak | Isi |
|---|---|---|
| Keseimbangan | Kiri bawah | Gelembung waterpas dua arah dengan kata keadaan |
| Tujuan | Tengah atas | Bagian jalur, jarak, waktu |
| Peringatan | Bawah tujuan | Kejadian yang akan datang dan jawaban yang benar |
| Tim | Kiri atas | Peran dan keadaan tiap pemain |
| Meter | Di samping keseimbangan | Rumah, nenek, tenaga sendiri |
| Petunjuk | Tengah bawah | Tindakan yang bisa dilakukan sekarang |
| Bahaya miring (versi web) | Tepi layar dan sudut rumah | Cahaya di sisi yang rendah dan panah di sudut yang harus dinaikkan, sewarna dengan kata keadaan |
| Benturan (versi web) | Tengah atas | Nama rintangan yang tertabrak; meter rumah berkedip |

Bagian tengah layar dibiarkan kosong, karena di sanalah rumah dan jalur berada.

## Gaya

- Panel kayu gelap transparan, teks krem, sudut membulat.
- Fonta bawaan Unreal, ukuran 75% sampai 160%.
- Kalimat pendek dan langsung: apa yang terjadi, lalu apa yang harus dilakukan.
- Warna selalu ditemani kata atau bentuk.

## Tutorial

Tidak ada layar tutorial terpisah. Satu petunjuk paling relevan muncul saat dibutuhkan: memegang, mengangkat, menyeimbangkan, memberi aba-aba, menjaga perabot, menolong nenek, menyeberangi jembatan dan sungai, sampai menurunkan rumah. Pemain bisa mematikannya di setelan.

## Aksesibilitas

| Tersedia | Belum ada |
|---|---|
| Palet aman buta warna | Pemetaan ulang tombol |
| Keterangan bunyi | Pembaca layar |
| Ukuran HUD | Mode tahan atau tekan sekali |
| Guncangan kamera 0 sampai 100% | |
| Gamepad untuk permainan | Navigasi menu dengan gamepad belum diuji |
