# Desain Karakter

## Status

Gerak prosedural **teruji** di simulasi inti. Mesh karakter masih **placeholder** dari bentuk dasar. Karakter manusia realistis dengan rangka **BELUM ADA**.

Di versi web, tokoh digambar `Web/js/figures.js`: wajah dengan mata, kelopak, bibir, dan alis; tangan yang menggenggam; kaki berjari yang menapak bergulir; baju berkerah dan sarung berlipit. Mereka berkedip, melirik, dan bernapas, dan rautnya mengikuti kejadian. Gayanya tetap disederhanakan, bukan realistis.

## Tokoh

Delapan tokoh dengan proporsi dewasa sekitar 1,7 m. Pembedanya warna baju, sarung, warna kulit, dan penutup kepala (songkok atau caping). Nama dan busana perlu ditinjau oleh orang yang memahami budaya Bugis sebelum rilis.

## Gerak

| Fitur | Cara kerja sekarang |
|---|---|
| Berjalan dan berlari | Langkah kaki prosedural; kaki yang menapak terkunci ke tanah |
| Mengangkat | Tangan ke titik pegangan dengan IK dua tulang, lutut dan badan menahan beban |
| Berputar | Arah hadap dihaluskan, kaki melangkah mengikuti |
| Terpeleset dan jatuh | Peralihan ke pose jatuh 1,8 detik; hanyut 2,6 detik |
| Pulih | Bangun bertahap, lalu bebas bergerak |
| Kaki di medan | Tinggi tiap kaki dibaca dari tanah |
| Mengikuti rumah miring | Penjaga dan nenek condong mengikuti lantai |
| Ekspresi | `PRFace` menghitung tujuh raut dari keadaan permainan: takut, mengejan, gembira, sedih, kesal, sakit, dan berbicara. Di versi web mata, kelopak, alis, mulut, dan gigi mengikutinya |
| Gerak tubuh | Melambai, bersorak, lesu, dan memalu, dengan peralihan halus dari dan ke pegangan rumah |

Hasil uji: pada satu perjalanan 59 langkah, lompatan terbesar 0,225 m per frame dan kaki tidak pernah menembus tanah. Karakter tidak pernah berpindah seketika, kecuali saat kembali ke titik aman.

Raut dihitung dari `Snapshot`, jadi host dan tamu melihat wajah yang sama tanpa kiriman tambahan. `APRCharacter::AnimateBody` di Unreal **belum memakai** `PRFace` dan gerak tubuh yang baru.

## Nenek

| Suasana | Tampilan | Suara |
|---|---|---|
| Tenang | Duduk santai | Kadang memuji tim |
| Waspada | Mata sedikit melebar | Terkesiap |
| Takut | Mata membelalak, mulut terbuka, kedua tangan terangkat | Terkesiap |
| Panik | Sama, dengan ketakutan penuh | Terkesiap |
| Merosot | Bergeser dari tempat duduk | |
| Jatuh | Terbaring di lantai | Menjerit |

## Hewan dan warga

Ayam dan bebek berkeliaran di sekitar tempatnya, lalu menyeberang saat kejadian dimulai. Warga berdiri di pinggir jalan, menghadap rumah, dan melambai saat ada peringatan. Semuanya hanya tampilan lokal: pengaruhnya terhadap langkah pemain dihitung oleh server.

## Menuju karakter final

1. Buat atau beli delapan karakter dengan rangka standar UE5 (Manny atau Quinn), minimal tiga LOD, di bawah 40 ribu segitiga pada LOD0.
2. Impor sebagai Skeletal Mesh, lalu pasang di `UPRBodyComponent` sebagai pengganti bentuk dasar.
3. Animation Blueprint memakai Motion Matching atau blend space untuk berjalan, dan Control Rig untuk tangan serta kaki. Sasaran IK sudah tersedia di `BodyPose`.
4. Physical Animation untuk reaksi saat terpeleset.
5. Ekspresi lewat morph target yang digerakkan nilai takut dan beban yang sudah ada.
