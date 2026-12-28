# Desain Audio

## Status

Semua suara disintesis kode (`PRSynth`) sebagai **placeholder**. Gelombangnya teruji: tidak pernah melewati batas, selalu berakhir hening, dan parameter latar dihaluskan supaya tidak ada bunyi klik. Pemutarannya di Unreal **belum pernah dijalankan**.

## Suara

| Kelompok | Suara | Bereaksi terhadap |
|---|---|---|
| Langkah | Tanah, lumpur, kayu, air | Permukaan dan kecepatan |
| Rumah | Derit kayu, gesekan bambu, benturan | Tegangan, kemiringan, kecepatan benturan |
| Perabot | Bunyi berat dan berkelontang | Massa barang dan intensitas |
| Makhluk | Ayam, bebek, teriakan pemain | Kejadian dan aba-aba |
| Nenek | Terkesiap, menjerit, dan memuji | Suasana hati, jatuh, dan pertolongan |
| Cuaca | Guntur | Jarak sambaran: makin jauh makin terlambat dan makin pelan |
| Bahaya | Rumah roboh, batu bergulir, ombak | Kejadian dan jarak |
| Latar | Angin, hujan, sungai, burung | Cuaca dan jarak ke sungai |
| Musik | Petikan sederhana | Ketegangan |
| Antarmuka | Klik, peringatan, dan bunyi kemenangan | |

## Ruang

Suara berada di posisi sumbernya: penuh sampai 3,5 m, lalu melemah sampai hening pada jarak 38,5 m. Dua puluh suara bisa berbunyi bersamaan; bila penuh, yang paling dekat selesai diganti.

## Prinsip

1. **Suara adalah informasi.** Derit mengeras sebelum rumah masuk zona bahaya.
2. **Yang penting tidak tertutup.** Peringatan dan suara nenek lebih keras daripada latar.
3. **Tidak hanya bunyi.** Kejadian penting juga punya keterangan teks.

## Menuju audio final

1. Rekam atau beli suara berlisensi: kayu, bambu, lumpur, ayam, bebek, hujan tropis, sungai.
2. Suara nenek dan teriakan pemain direkam pengisi suara, sebaiknya dengan logat setempat.
3. Musik memakai kecapi atau suling Bugis bersama pemusik setempat.
4. Buat MetaSound per kelompok dengan parameter yang sama seperti tabel di atas, lalu ganti isi `UPRSoundPlayer`.
5. Atur submix untuk efek, latar, musik, dan suara manusia.
