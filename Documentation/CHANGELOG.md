# Catatan Perubahan

## Belum dirilis

### 25 Desember 2026

**Ditambahkan**
- Simulasi inti: rumah, interior, tujuh bagian level, empat cuaca, tujuh kejadian, skor, tutorial, bot, sesi, snapshot, dan interpolasi.
- Modul Unreal: jaringan, karakter, rumah, level, cuaca, audio, HUD, dan menu. Belum dikompilasi.
- Teks bahasa Indonesia dan Inggris.
- Skrip build, uji, multiplayer lokal, dan paket untuk Windows. Belum dijalankan.
- Geometri 20 aset beserta skrip Blender dan impor Unreal. Dua skrip terakhir belum dijalankan.
- Dua puluh skill Unreal, `CLAUDE.md`, dan 16 dokumen.

**Diperbaiki**
- Barang yang rebah tidak lagi menembus dinding.
- Tim berlima yang kurang terampil tidak lagi buntu di jembatan.
- Tiang yang tersangkut di sungai lepas sendiri setelah kejadian berakhir.
- Halaman tujuan hanya diperkeras di sekitar rumah, bukan sampai ke bukit.
- Tajuk pohon disembunyikan saat menghalangi kamera.

**Diperbaiki setelah tinjauan independen modul Unreal**
- Inti simulasi kini mengenal makro ekspor Unreal; sebelumnya build editor pasti gagal. Uji inti sekarang ikut memeriksa hal ini.
- Rumah tampil di menu dan lobi; sebelumnya snapshot awal terhapus sebelum sempat ditampilkan.
- Karakter rekan tim selalu relevan di jaringan, sepanjang level.
- Sintesis suara latar aman saat level ditutup.
- Host tidak lagi melihat pesan jaringan putus ketika yang terputus hanya satu pemain.
- Pemain tunggal yang meminta peran penjaga selalu mendapatkannya, di slot mana pun.
- Teks `pr.Debug` bisa tampil, dan shader SM6 ikut dipaketkan.
