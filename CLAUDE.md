# PINDAH RUMAH: panduan untuk Claude Code

Gim kooperatif fisika 4 sampai 8 pemain, Unreal Engine 5.8, C++. Balas pengguna dalam bahasa Indonesia. Komentar kode dan teks gim juga berbahasa Indonesia; nama simbol berbahasa Inggris.

## Peta

- `Source/PRSimCore`: seluruh aturan permainan. C++20 murni, tanpa header Unreal, satuan SI (meter, kg, detik), Z ke atas. Perubahan aturan dilakukan di sini, bersama ujinya.
- `Source/PindahRumah`: pembungkus Unreal. Membaca hasil lewat `APRGameState::GetView()`, tidak menghitung aturan sendiri.
- Konversi satuan hanya lewat `PR::ToCm` dan kawan-kawan di `Private/PRCommon.h`.
- `Web`: versi browser, sendiri bersama bot atau bersama teman. `src/bridge.cpp` meneruskan input ke `PRSimCore`; aturan tidak ditulis ulang di JavaScript. `js/party.js` membawa sesi lewat kemampuan `room` claude.ai, atau lewat ruang di `Server` (`js/relay.js` penyambungnya, `js/rooms.js` kode dan tautan undangannya), `js/land.js` membangun daratan per level, `js/legs.js` menyusun pemandangan etape Tanpa Akhir, `js/storm.js` menggambar petir, angin, dan bahaya jatuh.
- Gambar versi web: `quality.js` (preset, kebijakan resolusi, saran), `monitor.js` (pemantau kinerja), `graphics.js` (rantai HDR), `bake.js` (tekstur PBR), `air.js` (kabut dan cahaya semua material), `ground.js`, `sky.js`, `water.js`, `plants.js`. Material dengan `onBeforeCompile` sendiri harus memanggil `share(shader)` dari `air.js`. Setiap perubahan dilihat di semua preset, siang dan malam.
- Musik: lagu dan penyusunnya di `PRMusic`, pemutarnya `Web/js/music.js`. Raut dan gerak tubuh: `PRFace` dan `PRBody` di inti, digambar `Web/js/figures.js`; hanya tampilan, tidak boleh mengubah aturan.
- Menu versi web: satu formulir `#menu` dengan halaman `home`, `trip`, dan `crew` (`openPage` di `main.js`). Gambar kecil dunia di `Web/img` dibuat `Tools/level_pictures.js`; jalankan lagi bila tampilan dunia berubah.
- Kinerja versi web: resolusi pilihan pemain tidak pernah diturunkan diam-diam. Level dibangun bertahap (generator di `land.js`, `world.prepare`), benda diam lewat `settle`, `weld`, dan `freeze` di `kit.js`, dan hindari membuat objek baru di setiap frame. Setelah mengubahnya, ukur sebelum dan sesudah, lalu catat di `Documentation/PERFORMANCE_REPORT.md`.
- Kemajuan (XP, koin, harga, pencapaian, tantangan harian): `PRProgress` di inti; `Web/js/career.js` menampilkannya, `Web/js/studio.js` menggambar peraga dan gambar kecil. Pencapaian baru ditambahkan di akhir daftar, karena simpanan pemain memakai urutannya.
- Cuaca: `PRWeather` di inti. Jenis baru ditambahkan di akhir daftar dan butuh tampilan di `Web/js/world.js`, ikon menu, serta teks.
- Level: data di `Source/PRSimCore/Private/PRLevel.cpp`. Level baru juga butuh tema di `Web/js/land.js`, lagu di `PRMusic.cpp`, gambar kecil di `Web/img`, nama di `Levels` pada `Web/js/core.js`, teks, dan uji sampai tujuan. Rancangan dan peta jalan versi browser ada di `docs/`.
- Mode Tantangan: `PRRules` di inti. Aturan baru ditambahkan di akhir daftar, karena simpanan pemain memakai urutannya.
- Mode Tanpa Akhir: `PRRoute` di inti merakit etape dari kode jalur. Kode yang sama harus selalu memberi jalur yang sama, jadi perubahan di sana mengubah semua jalur yang sudah dibagikan pemain. Nomor tempat di JavaScript: di bawah 5 berarti level, selebihnya etape (`legCode` di `core.js`).
- `Server`: main bersama lintas situs dan papan peringkat di Cloudflare. `room.js` dan `board.js` tidak bergantung pada Cloudflare; `Tools/room_server.mjs` menirunya untuk uji. Pemasangan dan batasnya di `Server/README.md`. Alamatnya diisi lewat `PR_SERVER` saat membangun; kosong berarti fiturnya tidak tampil.
- Papan peringkat: `PRReplay` di inti merekam input Balap Waktu, dan server memutarnya ulang dengan modul yang sama. Hasilnya harus sama sampai angka terakhir, jadi fungsi matematika berasal dari `Web/src/math.cpp`, bukan dari browser. Input atau permintaan baru yang memengaruhi simulasi harus ikut direkam.
- `Content/Strings/PR_id.csv` dan `PR_en.csv`: semua teks yang dilihat pemain. Tidak ada teks langsung di kode.

## Perintah

- Uji inti: `Tools/test_core.sh`, atau `Tools\TestCore.ps1` di Windows. Jalankan setiap kali `PRSimCore` atau teks berubah.
- Keseimbangan: `out/core/pr_playtest 12 0.8 700 bot 1 0` (seed, keterampilan bot 0 sampai 1, batas detik, gaya `bot|teliti|ngebut|jangkung`, level, mode 0 Cerita, 1 Balap Waktu, 2 Tantangan, atau 3 Tanpa Akhir, lalu aturan 1 sampai 8 untuk Tantangan). Perjalanan yang tertulis BELUM SELESAI berarti macet, kecuali aturan 8.
- Unreal: `Tools\Build.ps1`, `Tools\RunTests.ps1`, `Tools\RunLocalMultiplayer.ps1`, `Tools\Package.ps1`.
- Versi web: `Web/build.sh`, lalu `node Web/test.mjs`, `node Web/test_party.mjs`, `node Web/test_room.mjs`, dan `node Web/test_board.mjs`. Jalankan bila `PRSimCore`, `Web`, `Server`, aset, atau teks berubah. `node Tools/four_browsers.js [alamat]` menjalankan empat browser sampai tujuan, sekitar empat menit.
- Lint: `Tools/lint.sh`, sebelum setiap commit.
- Geometri aset: `python3 Tools/Blender/test_assets.py`. Setelah mengubah bentuk, jalankan juga `build_assets.py` dan `check_fbx.py` di Blender.

## Aturan

- Server memegang simulasi. Klien hanya mengirim input dan permintaan; validasi terjadi di server.
- Keadaan yang harus bertahan masuk `PRSim::Snapshot`. Kejadian sesaat menjadi `Cue`, dan boleh hilang.
- Parameter fisika ada di `CarryTuning`. Setelah mengubahnya, jalankan playtest untuk tim 4 sampai 8 dan catat hasilnya di `Documentation/PERFORMANCE_REPORT.md`.
- UHT menolak nama parameter yang sama dengan anggota warisan (`Role`, `Player`, `Pawn`, `Controller`, `Character`).
- Placeholder harus ditandai sebagai placeholder. Fitur baru disebut selesai setelah dikompilasi dan dijalankan di Unreal.
- Jangan membuka server MCP Unreal ke jaringan; ia menerima perintah Python tanpa autentikasi.

Skill Unreal ada di `.claude/skills`; sumber dan versinya di `Documentation/REPOSITORY_MANIFEST.md`.
