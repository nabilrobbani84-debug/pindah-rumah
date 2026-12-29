# Panduan Build

## Yang dibutuhkan

| Alat | Versi |
|---|---|
| Windows | 10 atau 11, 64-bit |
| Unreal Engine | 5.8 dari Epic Games Launcher |
| Visual Studio | 2022 dengan workload *Desktop development with C++* dan *Game development with C++* |
| CMake | 3.20 ke atas, hanya untuk uji inti |
| Penyimpanan | Sekitar 150 GB untuk engine dan hasil build |

Kalau folder engine tidak ditemukan otomatis, isi variabel `UE_ROOT` atau tambahkan `-EngineRoot "D:\UE_5.8"` pada perintah mana pun.

## Langkah

Jalankan dari folder proyek di PowerShell. Bila skrip ditolak oleh kebijakan eksekusi, izinkan hanya untuk jendela ini:

```powershell
Set-ExecutionPolicy -Scope Process RemoteSigned
```

Uji simulasi inti:

```powershell
.\Tools\TestCore.ps1
```

Kompilasi editor:

```powershell
.\Tools\Build.ps1
```

Uji otomasi:

```powershell
.\Tools\RunTests.ps1
```

Empat pemain di satu komputer:

```powershell
.\Tools\RunLocalMultiplayer.ps1 -Clients 3
```

Paket Windows:

```powershell
.\Tools\Package.ps1 -Configuration Shipping
```

Hasil paket: `Saved\Packages\Windows\PindahRumah.exe`. Pada pemakaian pertama, skrip ini juga membuat satu material dasar di `Content\PindahRumah\Materials`; simpan berkas itu di Git.

Skrip-skrip ini ditulis tanpa akses ke Windows dan **belum pernah dijalankan**.

## Versi web

Purwarupa yang bisa dimainkan di browser, sendiri bersama bot atau bersama teman. Simulasinya `PRSimCore` yang sama, dikompilasi ke WebAssembly; gambarnya three.js dengan aset dari `Tools/Blender/assets.py`. Ini bukan pengganti build Unreal.

Butuh Linux atau WSL dengan `clang`, `lld`, `g++`, `python3`, dan Node 22 untuk uji:

```bash
Web/build.sh
```

```bash
node Web/test.mjs
```

```bash
node Web/test_party.mjs
```

```bash
node Web/test_room.mjs
```

```bash
node Web/test_board.mjs
```

Empat browser yang menyelesaikan satu level bersama, sekitar empat menit, butuh Playwright:

```bash
node Tools/four_browsers.js
```

Lint membutuhkan ESLint 9 ke atas:

```bash
Tools/lint.sh
```

Hasilnya di `out/web`. Buka lewat server web, bukan dengan klik ganda, karena browser menolak modul dari berkas lokal:

```bash
python3 -m http.server 8080 --directory out/web
```

Main bersama punya dua jalan:

- **Artefak claude.ai** dengan kemampuan `room` dideklarasikan.
- **Situs mana pun**, setelah server di `Server/` dipasang dan alamatnya diisi lewat `PR_SERVER` saat membangun. Caranya di `Server/README.md`. Untuk mencobanya di komputer sendiri, jalankan `node Tools/room_server.mjs` lalu buka alamat yang ditampilkan.

Tanpa keduanya tombol main bersama ada, tetapi sesi tidak bisa dibuka. Rancangannya di `MULTIPLAYER_DESIGN.md`.

## Bermain bersama

1. Host memilih Main Bersama, lalu Buka Sesi. Port yang dipakai UDP 7777.
2. Teman mengisi alamat IP host, misalnya `192.168.1.10:7777`.
3. Lewat internet, host perlu meneruskan UDP 7777 di router atau memakai VPN.
4. Windows Firewall akan bertanya saat pertama kali. Izinkan untuk jaringan privat.

## Bila gagal

| Gejala | Yang diperiksa |
|---|---|
| Error kompilasi | Perbaiki error pertama dulu; sisanya sering hanya akibat |
| `Unreal Engine 5.8 atau 5.9 tidak ditemukan` | Isi `UE_ROOT` |
| Diminta mengganti versi engine | Pilih 5.8; 5.9 belum diuji |
| Teks tampil sebagai kunci, misalnya `Menu.Host` | Folder `Content/Strings` tidak ikut terbawa |
| Padi, papan, atau bambu tampil abu-abu | Material `M_Dasar` belum dibuat; jalankan `Tools\Unreal\create_materials.py` di editor |
| Target `PindahRumahServer` gagal | Butuh engine yang dibangun dari kode sumber, bukan dari launcher |
| Klien tidak bisa tersambung | Alamat, firewall, dan versi build harus sama |
| Layar kosong setelah mulai | Kirim `Saved/Logs/PindahRumah.log` |

## Melanjutkan dengan Claude Code di Windows

Buka folder proyek ini di Claude Code pada komputer yang memiliki Unreal, lalu minta: *"Jalankan Tools\Build.ps1, perbaiki error pertama, dan ulangi sampai berhasil."* `CLAUDE.md` sudah berisi konteks yang dibutuhkan.
