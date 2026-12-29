# Desain Multiplayer

## Status

Logika sesi, snapshot, interpolasi, dan sambung ulang **teruji** dalam simulasi jaringan dengan latensi, jitter, dan kehilangan paket. Jalur Unreal (`APRGameMode`, `APRGameState`, RPC) **BELUM SELESAI**: sudah ditulis, belum pernah dikompilasi atau dijalankan dengan klien sungguhan.

## Arsitektur

Listen server: satu pemain menjadi host, tujuh lainnya klien. Target `PindahRumahServer` tersedia untuk server khusus, tetapi hanya bisa dibangun dengan engine dari kode sumber.

| Siapa | Tugas |
|---|---|
| Server | Menjalankan `PRSim::MatchSim` 60 Hz, memvalidasi input, menentukan skor |
| Klien | Mengirim input, menampilkan hasil interpolasi |
| Setiap mesin | Membangun level dan rumah sendiri dari data yang sama; tidak direplikasi |

Klien tidak pernah menghitung simulasi rumah sendiri.

## Yang dikirim

| Data | Cara | Kapan |
|---|---|---|
| Keadaan rumah, barang, nenek, pemain, cuaca, kejadian | Satu snapshot terkuantisasi di GameState | 20 kali per detik |
| Kejadian penting (jatuh, aba-aba, api, peringatan) | Multicast andal | Saat terjadi |
| Efek kecil (benturan, percikan) | Multicast tidak andal | Saat terjadi |
| Lobi: nama, tokoh, siap, peran | Properti PlayerState | Saat berubah |
| Hasil akhir | Properti andal di GameState | Sekali |
| Input pemain | RPC tidak andal | Terus-menerus |
| Pegang, lepas, aba-aba | RPC andal | Saat ditekan |

Bergerak bebas memakai CharacterMovement dengan prediksi klien. Saat memegang rumah, posisi pemain mengikuti snapshot, karena kakinya terikat pada rumah.

## Interpolasi

Klien menampilkan keadaan 100 ms di belakang server supaya selalu ada dua snapshot di antaranya. Host memakai 35 ms. Bila paket terlambat, posisi rumah diperkirakan sebentar dari kecepatannya.

## Hasil simulasi jaringan

| Skenario | Snapshot | Turun per klien | Galat rumah rata-rata |
|---|---|---|---|
| 4 klien, 80 ms, kehilangan 5% | 69 byte | 1,36 KB/dtk | 0,008 m |
| 8 klien, 80 ms, kehilangan 5% | 84 byte | 1,63 KB/dtk | 0,009 m |
| 240 ms, kehilangan 15% | | | 0,013 m |

Lompatan terbesar pada jaringan buruk 0,052 m per frame. Angka bandwidth belum termasuk header UDP dan replikasi Unreal lainnya, jadi harus diukur ulang dengan `stat net`.

## Sesi

- 4 sampai 8 pemain, hitung mundur 5 detik, hanya host yang memulai.
- Nama dibersihkan di server. Nama kosong dan token tidak sah ditolak sebelum masuk.
- Token acak milik klien menandai slotnya dan tidak pernah dikirim ke pemain lain.
- **Terputus:** bot mengambil alih selama 120 detik. Pemain yang kembali dengan token yang sama mendapat slot, tokoh, dan perannya lagi.
- **Host keluar:** sesi berakhir untuk semua. Migrasi host belum ada.

## Keamanan input

Server menolak NaN dan nilai tak hingga, membatasi arah serta besar input, memeriksa jarak sebelum pemain boleh memegang, dan hanya menerima permintaan sesuai peran. Pembaca snapshot diuji dengan 20.000 paket rusak tanpa crash.

## Relevansi

GameState selalu relevan bagi semua pemain, dan level hanya sepanjang 210 meter, jadi tidak diperlukan pemangkasan jarak.

## Versi web

Aturannya sama, pembawanya berbeda. Halaman host menjalankan `MatchSim` dan `Session`; halaman tamu mengirim input dan menampilkan snapshot. Kodenya di `Web/js/party.js` dan bagian main bersama di `Web/src/bridge.cpp`.

| Arah | Isi | Laju |
|---|---|---|
| Tamu ke host | nama, tokoh, peran, input bernomor, enam permintaan terakhir | 20 per detik, 1 di lobi |
| Host ke semua | isi lobi, snapshot, input terakhir yang dipakai tiap tamu, kejadian 1,2 detik terakhir, skor | 20 per detik, 1 di lobi |

- **Saluran:** hanya `presence` milik `room`, yaitu keadaan terakhir tiap halaman, paling besar 4 KB. Pesan bisa hilang, jadi kejadian dan permintaan diberi nomor dan diulang.
- **Prediksi:** tamu memprediksi langkahnya sendiri dengan aturan yang sama, lalu dikoreksi ke posisi host. Rumah tidak pernah diprediksi; ia diinterpolasi 0,12 detik di belakang, lebih lama bila jaringannya tersendat.
- **Kepercayaan:** host memeriksa semua input dan `MatchSim` memeriksa jarak serta peran. Tamu memeriksa kiriman host. Nama selalu ditampilkan sebagai teks biasa.
- **Terputus:** tanpa input 3 detik, bot menggantikan. Halaman yang dimuat ulang kembali ke slotnya selama 120 detik.
- **Host di tab lain:** browser menghentikan gambar, jadi perjalanan ikut berhenti dan tamu diberi tahu.
- **Kunci slot** terlihat oleh semua orang yang membuka halaman, jadi ini cukup untuk bermain dengan teman, bukan untuk pertandingan terbuka.

Hasil `node Web/test_party.mjs` pada jaringan tiruan, perjalanan penuh:

| Orang | Level dan mode | Latensi | Hilang | Galat rumah terbesar | Lompatan terbesar per frame | Kiriman terbesar |
|---|---|---|---|---|---|---|
| 4 | Kampung Halaman, Cerita | 40 ms | 0% | 0,015 m | 0,026 m | 808 byte |
| 8 | Kampung Halaman, Cerita | 60 ms | 5% | 0,029 m | 0,026 m | 1.029 byte |
| 5 | Kampung Halaman, Cerita | 120 ms | 15% | 0,027 m | 0,041 m | 871 byte |
| 4 | Jalan Berlumpur, Balap Waktu | 80 ms | 5% | 0,021 m | 0,026 m | 813 byte |
| 4 | Jalan Berlumpur, Tantangan Harian | 60 ms | 5% | 0,019 m | 0,026 m | 830 byte |
| 4 | Penyeberangan Sungai, Cerita, badai petir | 80 ms | 5% | 0,023 m | 0,026 m | 837 byte |
| 5 | Kampung Gunung, Cerita | 60 ms | 5% | 0,022 m | 0,028 m | 880 byte |
| 4 | Kampung Pesisir, Cerita, angin kencang | 60 ms | 5% | 0,020 m | 0,051 m | 829 byte |
| 4 | Kampung Halaman, Tantangan, Hujan Seharian | 60 ms | 5% | 0,018 m | 0,026 m | 816 byte |

Mode Tanpa Akhir diuji terpisah: empat orang, tiga etape, 242 meter. Satu tamu terputus lalu kembali di tengah jalur, dan semua halaman selalu berada di etape yang sama. Kiriman terbesarnya 878 byte.

Sejak tonggak 9 jam tayang tamu melebar saat kiriman terlambat, jadi baris ketiga turun dari 0,144 m menjadi 0,041 m.

Host memilih level, mode, cuaca, aturan, dan kode jalur; tamu membangun daratan yang sama. Di Tanpa Akhir, host hanya mengirim nomor etapenya, karena tiap halaman bisa merakit etape itu sendiri dari kode jalur. Versi protokol kini 6, dan halaman dengan versi berbeda tidak saling melihat.

Tamu mengirim sarung dan tutup kepalanya; host meneruskannya bersama warna atap dan nomor hari. Setelah tiba, host mengirim fakta perjalanan (barang jatuh, aba-aba, terpeleset per slot, dan lainnya), lalu tiap halaman menghitung hadiahnya sendiri dengan `PRProgress`. Host yang curang paling jauh hanya memberi temannya koin untuk penampilan.

Sambungan claude.ai sungguhan **belum diuji**.

## Versi web di situs lain

Host tetap memegang simulasi. Yang berganti hanya pembawanya: ruang WebSocket di `Server/`, dengan bentuk yang sama seperti `room` claude.ai, jadi `party.js` tidak membedakannya.

| Hal | Cara |
|---|---|
| Kode ruang | Lima huruf mati, dibuat acak di browser host. Tautan undangannya `#ruang=KODE`, dan bagian itu tidak ikut terkirim ke server halaman |
| Sambung ulang | Jeda yang makin panjang dan segera saat jaringan kembali. Kunci tab membuat orang yang sama kembali ke tempatnya |
| Host memuat ulang halaman | Kode ruangnya tetap; tamu ikut lagi dengan sendirinya selama satu menit |
| Server dihidupkan ulang | Ruang disusun kembali dari sambungan yang masih terbuka |
| Jaringan tersendat | Kiriman lama yang belum sampai diganti yang terbaru, bukan ditumpuk. Jam tayang tamu melebar sebesar keterlambatan dan tidak pernah melompat |
| Penyalahgunaan | Hanya halaman dari alamat yang diizinkan; batas ukuran, laju, dan jumlah sambungan; nama lawan bicara disamarkan per ruang |

Lalu lintas terukur pada peniru Cloudflare: empat orang 96 pesan masuk dan 130 keluar per detik, sekitar 6 KB per detik per orang; delapan orang 188 masuk dan 295 keluar, sekitar 9 KB per detik per orang.

Empat browser sungguhan menyelesaikan Penyeberangan Sungai bersama lewat peniru itu dalam 204 detik (`Tools/four_browsers.js`). Tiap browser diberi jeda satu arah berbeda, dari 15 sampai 230 ms, dan sesekali tersendat 0,3 detik. Letak rumah di layar tamu berbeda paling jauh 0,68 m dari layar host; angka itu sudah termasuk jeda jaringan dan selang waktu pembacaannya. Orang keempat memuat ulang halaman di tengah perjalanan dan kembali memegang rumah dalam 3 detik. Skor akhirnya sama di keempat layar.

**BELUM SELESAI:** server belum dipasang di Cloudflare, dan empat orang di empat jaringan sungguhan belum pernah mencobanya.

## Papan peringkat

Balap Waktu yang dimainkan sendiri merekam input pemain, 60 kali per detik, sebelum dipakai simulasi. Rekamannya 4 sampai 26 KB. Bila pemain memilih mengirimnya, server memutar ulang rekaman itu dengan modul WebAssembly yang sama dan mencatat waktu hitungannya sendiri. Satu perjalanan diputar ulang dalam sekitar 0,1 detik.

- Waktu tidak pernah dikirim browser, jadi tidak ada angka yang bisa dipalsukan.
- Rekaman dari simulasi versi lain, yang rusak, yang berlanjut setelah tiba, atau yang sudah dikirim orang lain ditolak.
- Yang tersisa: orang bisa menyusun input dengan alat bantu. Itu tidak bisa dicegah di gim browser.

## Pengujian dengan klien sungguhan

```powershell
.\Tools\RunLocalMultiplayer.ps1 -Clients 3 -Lag 80 -Loss 5
```

Skrip membuka satu host dan tiga klien sebagai proses terpisah, menjalankan satu perjalanan sampai layar hasil, lalu memeriksa apakah semua melihat skor yang sama. Uji ini **belum pernah dijalankan** karena membutuhkan Windows dan Unreal.

## Belum ada

Undangan Steam atau EOS, pencarian sesi, NAT traversal, migrasi host, obrolan suara, pembatas laju permintaan lobi, dan proteksi kecurangan selain otoritas server.
