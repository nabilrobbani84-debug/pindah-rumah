# Server main bersama dan papan peringkat

Folder ini membuat Pindah Rumah bisa dimainkan bersama dari situs mana pun, tidak hanya di claude.ai. Satu alamat Cloudflare menyajikan tiga hal: halaman gimnya, ruang main bersama, dan papan peringkat mingguan.

**Status: belum pernah dipasang di Cloudflare.** Kodenya sudah diuji dengan peniru Cloudflare di `Tools/room_server.mjs`, termasuk empat browser yang menyelesaikan satu level. Yang belum terbukti: pemasangan sungguhan, dan empat orang di empat jaringan berbeda.

## Yang dibutuhkan

- Akun Cloudflare. Paket gratis cukup untuk mencoba bersama teman.
- Hasil `Web/build.sh`. Alat bangunnya (clang, lld, g++) tidak tersedia di layanan build Cloudflare, jadi bangun dulu di komputer Linux, WSL, atau sesi Claude Code.

## Memasang

1. Bangun halaman yang disajikan server itu sendiri. Titik berarti "alamat yang sama dengan halaman ini".

   ```bash
   PR_SERVER=. Web/build.sh
   ```

2. Pasang. Perintah ini mengunduh Wrangler, alat resmi Cloudflare, lalu membuka halaman masuk di browser.

   ```bash
   npx wrangler deploy
   ```

3. Wrangler menampilkan alamat berbentuk `https://pindah-rumah.NAMA.workers.dev`. Buka, pilih **Main bersama**, lalu buat ruang.

4. Uji dari komputer mana pun yang punya Playwright:

   ```bash
   node Tools/four_browsers.js https://pindah-rumah.NAMA.workers.dev
   ```

Setelah gimnya berubah, ulangi langkah 1 dan 2. Papan peringkat hanya menerima perjalanan dari simulasi yang sama dengan miliknya, jadi pemain dengan halaman lama diminta memuat ulang.

### Memasang dari sesi Claude Code

Buat token di dasbor Cloudflare dengan templat **Edit Cloudflare Workers**, dibatasi ke satu akun. Jangan tempel tokennya di obrolan; Claude akan menampilkan formulir aman untuk itu. Hapus tokennya setelah selesai bila tidak dipakai lagi.

### Halaman di alamat lain

Halaman di GitHub Pages atau situs lain bisa memakai server yang sama:

1. Bangun halamannya dengan alamat server:

   ```bash
   PR_SERVER=https://pindah-rumah.NAMA.workers.dev Web/build.sh
   ```

2. Tulis alamat halaman itu di `ORIGINS` pada `wrangler.jsonc`, misalnya `https://nama.github.io`, tanpa garis miring di akhir. Lalu pasang ulang servernya.

Tanpa `PR_SERVER`, tombol kode ruang dan papan peringkat tidak ditampilkan sama sekali.

## Batas paket gratis

Dibaca dari dokumentasi Cloudflare pada 28 dan 29 Desember 2026. Batas berganti hari pada pukul 00.00 UTC.

| Batas harian | Artinya untuk gim ini |
| --- | --- |
| 13.000 GB-detik Durable Objects | Sekitar 28 jam ruang aktif |
| 100.000 permintaan; 20 pesan masuk dihitung satu | Sekitar 6 jam permainan empat orang (96 pesan masuk per detik) |
| 5 juta baris dibaca, 100.000 baris ditulis | Papan menyimpan daftarnya di ingatan, jadi hampir tidak terpakai |

Bila batas habis, ruang dan papan berhenti sampai hari berikutnya. Paket gratis tidak menagih. Main sendiri dan main bersama di claude.ai tidak terpengaruh.

## Yang disimpan

- **Ruang:** tidak ada. Nama dan keadaan permainan hanya diteruskan, lalu dilupakan setelah semua orang keluar.
- **Papan peringkat:** sidik dari kunci acak perangkat, tokoh, waktu, ukuran tim, peran, dan sidik rekaman. Tidak ada nama atau alamat jaringan. Pekan yang sudah lewat dihapus.
- Alamat jaringan dipakai di ingatan paling lama satu menit untuk membatasi kiriman beruntun.
- Tidak ada kunci rahasia di halaman, di server, maupun di repositori.

## Berkas

| Berkas | Isi |
| --- | --- |
| `room.js` | Ruang: siapa yang ada, meneruskan pesan, sambung ulang. Tidak bergantung pada Cloudflare |
| `board.js` | Papan peringkat: memutar ulang rekaman dan mencatat hasilnya. Tidak bergantung pada Cloudflare |
| `worker.js` | Pintu masuk Cloudflare: pemeriksaan asal halaman dan kedua Durable Object |
| `main.js` | Berkas yang dipasang; menyerahkan simulasi hasil build ke `worker.js` |

Mencoba di komputer sendiri, tanpa Cloudflare:

```bash
node Tools/room_server.mjs 8787
```

Ujinya: `node Web/test_room.mjs`, `node Web/test_board.mjs`, dan `node Tools/four_browsers.js`.
