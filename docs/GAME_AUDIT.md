# Audit Gim Pindah Rumah (versi browser)

Tanggal: 28 Desember 2026. Kode yang diaudit: cabang `develop`, commit `7c0bd55`.

Cara audit: seluruh berkas sumber gim dibaca, gim dijalankan di Chromium, dan pengaruh pemain diukur dengan program kecil yang memakai simulasi yang sama. Kolom "Status" di bagian 9 diperbarui setelah tiap tonggak.

**Kesimpulan:** fondasinya kuat dan tidak perlu ditulis ulang. Masalah terbesarnya ada pada permainan: bot membawa rumah sendiri ke tujuan, jadi pemain tunggal hanya menumpang.

## 1. Isi repositori

| Tempat | Isi | Bagian dari gim? |
|---|---|---|
| `develop`: `Source/PRSimCore` | Seluruh aturan permainan, C++20 murni, 2.000 baris | Ya |
| `develop`: `Web` | Versi browser: WebAssembly dan three.js | Ya |
| `develop`: `Source/PindahRumah` | Pembungkus Unreal, belum pernah dikompilasi | Ya, jalur terpisah |
| `main`: `docs/` | Hasil build versi browser untuk GitHub Pages | Ya, hasil jadi |
| `main`: skill drama AI dan `CLAUDE.md` | Alat produksi drama | **Tidak.** Dibiarkan di luar gim |

`main` dan `develop` tidak punya riwayat bersama.

## 2. Putaran permainan yang ada

Menu, pilih peran dan tokoh, pegang rumah, angkat, lewati tujuh bagian sejauh 200 m, turunkan di umpak, lihat skor bintang. Dua bintang membuka tantangan berikutnya. Satu level, tiga tingkat kesulitan, sekitar 3 sampai 4 menit.

## 3. Gerakan dan fisika rumah

`PRHouseCarrying.cpp`. Rumah adalah benda tegar enam derajat kebebasan, 120 langkah kecil per detik.

- Sepuluh pegangan. Tiap pengangkat adalah pegas peredam vertikal dan pendorong horizontal, dibatasi tenaga dan cengkeraman kaki.
- Kemiringan muncul dari posisi orang, medan, muatan, dan ayunan langkah. Pagar pengaman mulai 14 derajat, batas keras 22 derajat.
- Benturan dihitung antara denah rumah dan lingkaran rintangan, lalu mengurangi keutuhan rumah.
- Aman dari input rusak: angka tak hingga ditolak dan besarnya dibatasi.

Yang kurang: **tidak ada kendali memutar rumah**. Rumah hanya berputar bila pemegang depan dan belakang bergerak berlawanan, yang mustahil dilakukan satu orang.

## 4. Perilaku bot

`PRBots.cpp`. Bot memilih pegangan, mengikuti jalur, menghindari rintangan, beristirahat, dan menjaga perabot. Mereka andal: 30 dari 30 perjalanan selesai.

Masalahnya, bot tidak pernah membaca keinginan pemain. Pengukuran selama 20 detik setelah pemain memegang rumah, mulai dari x = 4 m, rata-rata 4 seed:

| Yang dilakukan pemain | Tim 4 | Tim 5 (bawaan) | Tim 7 |
|---|---|---|---|
| Memegang lalu diam | maju ke 20,5 m | maju ke 22,7 m | maju ke 25,5 m |
| Mendorong maju | 30,4 m | 30,2 m | 29,8 m |
| **Menarik mundur sekuat tenaga** | tetap maju, rumah berputar 96 derajat | **tetap maju ke 15,2 m** | **tetap maju ke 22,2 m** |
| Menurunkan rumah (C) | tetap maju ke 8,9 m | tetap maju ke 10,3 m | tetap maju ke 25,8 m |
| Tidak memegang sama sekali | tidak pernah berangkat | terseret, 80 m dalam 375 dtk, tidak selesai | selesai sendiri |

Akibat lain: bot mengangkat tanpa menunggu irama pemain, sehingga tim 4 menjatuhkan rata-rata 3 dari 8 barang sebelum sempat berjalan.

## 5. Kendali

| Perangkat | Status |
|---|---|
| Papan ketik dan tetikus | Lengkap, kecuali memutar rumah |
| Sentuh | Tongkat gerak dan tombol, diuji hanya pada ukuran layar ponsel |
| Gamepad | Belum ada di browser |
| Kepekaan kamera, volume, mutu gambar | Ada |

Kamera tidak pernah menoleh sendiri, jadi pemain papan ketik tanpa tetikus akan melenceng saat jalur berbelok.

## 6. Tampilan dan gambar

- Menu satu panel, HUD, jeda, setelan, cara main, main bersama, dan hasil. Belum ada pilihan mode atau level.
- Tekstur dan suara dibuat dari rumus, jadi tidak ada aset berlisensi dan unduhan kecil.
- Bahaya miring hanya terlihat dari satu lingkaran kecil di bawah layar. Benturan mengguncang kamera sedikit, tetapi tidak menyebut apa yang tertabrak.
- Tokoh pemain sendiri sering tertutup rumah; hanya ada panah kecil di atas kepalanya.

## 7. Kinerja

*Keadaan saat audit awal. Angka terbaru ada di [PERFORMANCE_REPORT.md](../Documentation/PERFORMANCE_REPORT.md).*

Diukur di Chromium dengan pengolah grafis perangkat lunak. **Kartu grafis dan ponsel sungguhan belum pernah diukur**, jadi 60 FPS belum terbukti.

| Hal | Rendah | Sedang | Tinggi |
|---|---|---|---|
| Segitiga per frame | 328 sampai 488 ribu | 553 sampai 789 ribu | 578 sampai 878 ribu |
| Panggilan gambar | 117 sampai 232 | 247 sampai 329 | 245 sampai 329 |

| Hal | Hasil |
|---|---|
| Satu langkah simulasi | sekitar 0,01 ms |
| Pose, tokoh, dan dunia per frame (JavaScript) | sekitar 0,15 ms |
| Unduhan | 1,25 MB, atau 460 KB terkompresi, ditambah three.js |
| Waktu muat lokal | 1,4 dtk |
| Memori setelah masuk dan keluar level enam kali | tidak bertambah |

Penghambatnya ada di GPU: padi dan rumput digambar penuh berapa pun jaraknya, dan pohon kelapa ikut digambar ulang untuk bayangan.

## 8. Kelengkapan terhadap sasaran

Kolom kedua adalah keadaan saat audit, kolom ketiga keadaan setelah tonggak 7.

| Sasaran | Saat audit | Sekarang |
|---|---|---|
| Pegang, angkat, turunkan, gerakkan | Ada | Ada |
| Putar rumah | **Belum ada** | Ada |
| Keseimbangan dari posisi pemain, medan tidak rata, inersia, benturan | Ada | Ada |
| Umpan balik sudut berbahaya | Lemah | Ada |
| Bot yang membantu pemain tunggal | **Tidak memadai** | Ada |
| Mode Cerita, Balap Waktu, Tantangan, Tanpa Akhir | **Belum ada** | Ada, ditambah Tantangan Harian |
| Mode Main Bersama | Ada, hanya bila dibuka di claude.ai | Sama |
| Lima dunia | Satu | Lima |
| XP, koin, tokoh terkunci, kosmetik, pencapaian, tantangan harian, papan peringkat | **Belum ada**; baru ada skor terbaik per tantangan | Ada; papan peringkat menunggu servernya dipasang |
| Cuaca dinamis, partikel, bayangan lembut | Ada, empat jenis yang terutama mengubah licinnya tanah | Delapan jenis dengan pengaruh sendiri, termasuk petir |
| Oklusi ambien | **Belum ada** | Ada, bisa dimatikan |
| Audio adaptif | Dasar: musik petik, latar, 18 efek | Ada: lima lagu yang mengikuti keadaan rumah, latar, 26 efek; semuanya masih sementara |
| Kode ruang dan undangan | **Belum ada** | **Belum ada** |
| Gamepad | **Belum ada** | Ada, diuji dengan gamepad tiruan |
| Lint dan pemeriksaan tipe | **Belum ada** | Lint ada; pemeriksaan tipe **belum ada** |

## 9. Bug yang bisa diulang

Tabel ini mencatat keadaan sebelum tonggak 1. Bagian lain dokumen ini juga menggambarkan versi itu. A1 sampai A6 dan A10 dijaga uji inti dan `Web/test.mjs`, A7 dijaga `Web/test.mjs`, A8 dan A9 diperiksa di browser.

| # | Langkah | Yang terjadi | Status |
|---|---|---|---|
| A1 | Tim 5, pegang rumah, angkat, tahan S | Rumah tetap maju | Diperbaiki |
| A2 | Tim 4, jangan memegang rumah | Rumah tidak pernah berangkat dan tidak ada penjelasan | Diperbaiki |
| A3 | Tim 5, jangan memegang rumah | Bot menyeret rumah 6 menit tanpa selesai | Diperbaiki |
| A4 | Tim 4, pegang dan angkat | Tiga barang jatuh sebelum berjalan | Diperbaiki |
| A5 | Angkat, lalu tekan C di tengah jalan | Bot tetap mengangkat dan menyeret sisi pemain | Diperbaiki |
| A6 | Coba memutar rumah | Tidak ada caranya | Diperbaiki |
| A7 | Simpanan peramban berisi mutu gambar atau bahasa yang tidak dikenal | Gim berhenti di layar memuat, selamanya | Diperbaiki |
| A8 | Tabrak batu atau pagar | Bunyi, debu, dan guncangan kecil; tidak jelas apa yang tertabrak | Diperbaiki |
| A9 | Main hanya dengan papan ketik, tahan W | Kamera tidak mengikuti belokan, rumah keluar jalur | Diperbaiki |
| A10 | Pindah pegangan ke tempat yang tidak biasa | Bot tidak menyesuaikan; satu sudut kosong dan terseret | Diperbaiki |

## 10. Yang harus dijaga

Simulasi di satu tempat dengan ujinya, main bersama yang sudah teruji, dua bahasa, pilihan aksesibilitas, dan unduhan kecil. Semua perubahan ditambahkan di atasnya.
