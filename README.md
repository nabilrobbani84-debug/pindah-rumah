# PINDAH RUMAH

*Satu rumah. Satu tim. Satu perjalanan yang sangat sulit.*

Gim kooperatif berbasis fisika untuk 4 sampai 8 pemain, terinspirasi tradisi Bugis *Mappalette Bola*. Tim mengangkat satu rumah panggung utuh dan membawanya melewati sawah, lumpur, jembatan, sungai, dan kampung, sementara satu pemain di dalam menjaga nenek beserta perabotannya. Unreal Engine 5.8, C++, PC Windows.

## Status

| Bagian | Status |
|---|---|
| Simulasi inti (rumah, interior, level, kejadian, skor, sesi, snapshot) | Selesai dan teruji tanpa Unreal |
| Modul Unreal (jaringan, karakter, rumah, level, HUD, audio) | **BELUM SELESAI**: kode lengkap, belum pernah dikompilasi dengan Unreal |
| Aset 3D | Gim masih memakai bentuk dasar. 20 aset dasar sudah diekspor ke FBX, belum diimpor ke Unreal |
| Build Windows | **BELUM SELESAI** |
| Versi web (sendiri bersama bot, atau sampai 8 orang) | Lima dunia; lima preset grafis dari Performa Optimal sampai 4K Sinematik, dengan resolusi yang tidak turun sendiri; delapan cuaca, termasuk badai petir; rumah bisa roboh dan dibangun lagi; mode Cerita, Balap Waktu, Tantangan Harian, Tantangan dengan delapan aturan khusus, dan Tanpa Akhir; tingkat, koin, lemari, dan pencapaian; musik yang mengikuti keadaan rumah, raut wajah, dan menu utama baru; papan ketik, sentuh, dan gamepad. Bisa dimainkan sebagai artefak claude.ai. Kode ruang, tautan undangan, dan papan peringkat mingguan untuk situs lain sudah dibuat, **tetapi servernya belum dipasang**. Main bersama baru diuji di jaringan tiruan; gambar dan suara masih sementara |

Rincian ada di [DEVELOPMENT_ROADMAP.md](Documentation/DEVELOPMENT_ROADMAP.md).

## Mulai

Di Windows dengan Unreal Engine 5.8 dan Visual Studio 2022, dari folder proyek:

```powershell
.\Tools\Build.ps1
.\Tools\RunTests.ps1
.\Tools\RunLocalMultiplayer.ps1 -Clients 3
.\Tools\Package.ps1
```

Menguji simulasi inti saja, tanpa Unreal: `Tools/test_core.sh` (Linux, macOS, WSL) atau `.\Tools\TestCore.ps1` (Windows).

Panduan lengkap: [BUILD_GUIDE.md](Documentation/BUILD_GUIDE.md).

## Versi web

Di Linux atau WSL, `Web/build.sh` membangun halamannya ke `out/web`. Ujinya `node Web/test.mjs`, `node Web/test_party.mjs`, dan `Tools/lint.sh`. Main bersama aktif bila halaman dibuka sebagai artefak di claude.ai, atau bila server di [Server/](Server/README.md) sudah dipasang dan alamatnya diisi saat membangun. Rincian di [BUILD_GUIDE.md](Documentation/BUILD_GUIDE.md#versi-web); rancangan dan peta jalannya di [docs/](docs/TECHNICAL_ROADMAP.md).

## Isi folder

| Folder | Isi |
|---|---|
| `Source/PRSimCore` | Aturan permainan dan fisika dalam C++20 murni |
| `Source/PindahRumah` | Pembungkus Unreal: jaringan, tampilan, input, UI, audio |
| `Web` | Versi browser: jembatan WebAssembly, tampilan three.js, dan main bersama |
| `Tests` | Uji mandiri, simulasi jaringan, dan playtest bot |
| `Tools` | Skrip build, uji, paket, pemeriksa teks, dan pipeline Blender |
| `Content/Strings` | Teks bahasa Indonesia dan Inggris |
| `Documentation` | Enam belas dokumen desain dan laporan |
