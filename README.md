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

## Isi folder

| Folder | Isi |
|---|---|
| `Source/PRSimCore` | Aturan permainan dan fisika dalam C++20 murni |
| `Source/PindahRumah` | Pembungkus Unreal: jaringan, tampilan, input, UI, audio |
| `Tests` | Uji mandiri, simulasi jaringan, dan playtest bot |
| `Tools` | Skrip build, uji, paket, pemeriksa teks, dan pipeline Blender |
| `Content/Strings` | Teks bahasa Indonesia dan Inggris |
| `Documentation` | Enam belas dokumen desain dan laporan |
