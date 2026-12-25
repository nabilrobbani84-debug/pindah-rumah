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

## Pengujian dengan klien sungguhan

```powershell
.\Tools\RunLocalMultiplayer.ps1 -Clients 3 -Lag 80 -Loss 5
```

Skrip membuka satu host dan tiga klien sebagai proses terpisah, menjalankan satu perjalanan sampai layar hasil, lalu memeriksa apakah semua melihat skor yang sama. Uji ini **belum pernah dijalankan** karena membutuhkan Windows dan Unreal.

## Belum ada

Undangan Steam atau EOS, pencarian sesi, NAT traversal, migrasi host, obrolan suara, pembatas laju permintaan lobi, dan proteksi kecurangan selain otoritas server.
