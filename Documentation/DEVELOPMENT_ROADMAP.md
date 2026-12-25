# Roadmap Pengembangan

Sebuah fase disebut **selesai** hanya bila hasilnya sudah dikompilasi, dijalankan, dan diuji. Selain itu statusnya **BELUM SELESAI**, walaupun kodenya sudah ada.

| Fase | Status | Yang ada | Yang kurang |
|---|---|---|---|
| 01 Audit | Selesai | Audit dan manifest | Pemeriksaan komputer Windows |
| 02 Desain teknis | Selesai | 16 dokumen | |
| 03 Fondasi | **BELUM SELESAI** | Proyek, modul, konfigurasi, kerangka uji | Kompilasi Unreal |
| 04 Gameplay inti | **BELUM SELESAI** | Inti teruji; pembungkus Unreal ditulis | Kompilasi dan uji main |
| 05 Fisika | Selesai di inti | Seluruh fitur dan uji | Pemeriksaan visual di Unreal |
| 06 Multiplayer | **BELUM SELESAI** | Sesi dan snapshot teruji; replikasi ditulis | Uji 4 sampai 8 klien sungguhan |
| 07 Karakter dan NPC | **BELUM SELESAI** | Gerak prosedural, nenek, hewan, warga | Karakter dengan rangka |
| 08 Lingkungan | **BELUM SELESAI** | Level utuh dari bentuk dasar | Aset, material, air |
| 09 Polesan visual dan audio | **BELUM SELESAI** | Cuaca, partikel sederhana, suara sintesis, UI | Niagara, audio final, sinematik |
| 10 Produksi level | **BELUM SELESAI** | Tujuh bagian, tutorial, tujuan, skor | Uji dengan pemain |
| 11 QA dan optimasi | **BELUM SELESAI** | Uji inti dan playtest bot | Profiling Unreal |
| 12 Build Windows | **BELUM SELESAI** | Skrip paket | Paket yang berjalan |

## Urutan berikutnya

Tiap tonggak bergantung pada yang sebelumnya.

### Tonggak 1: Bisa dimainkan
1. Kompilasi di Windows dan perbaiki error.
2. Uji otomasi lulus, lalu satu perjalanan bersama bot.
3. Empat klien di satu komputer sampai layar hasil.
4. Paket Windows berjalan di komputer lain.

### Tonggak 2: Terasa benar
1. Uji dengan empat orang sungguhan; catat di mana mereka bingung.
2. Setel ulang tenaga, kecepatan, ambang bintang, dan kejadian.
3. Profiling dan perbaikan yang terbukti perlu.

### Tonggak 3: Terlihat seperti gimnya
1. Impor 20 aset FBX ke Unreal, lalu ganti bentuk dasar di actor. FBX-nya sudah dibangun dan diperiksa.
2. Material PBR, air, dan Niagara.
3. Karakter dengan rangka, animasi, dan IK.
4. Audio rekaman dan musik.
5. Tinjauan unsur budaya oleh penutur dan ahli Bugis.

### Tonggak 4: Siap dibagikan
1. Undangan dan sesi lewat Steam atau EOS.
2. Pemetaan ulang tombol dan navigasi gamepad di semua menu.
3. Level kedua dan ketiga.
4. Sinematik pembuka dan penutup.

## Keputusan yang menunggu pemilik proyek

- Spesifikasi PC sasaran.
- Steam atau EOS untuk sesi online.
- Sumber karakter dan audio: dibuat, dibeli, atau dipesan.
- Siapa peninjau budaya Bugis.
