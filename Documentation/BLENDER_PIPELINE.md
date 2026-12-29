# Pipeline Blender

## Status

| Bagian | Status |
|---|---|
| Geometri 20 aset | Selesai, teruji tanpa Blender |
| `build_assets.py` (mesh, UV, material, LOD, FBX) | Dijalankan di Blender 5.3.1 (`bpy`) |
| `check_fbx.py` (membaca ulang FBX) | 20 dari 20 lolos |
| `import_to_unreal.py` | Ditulis, **belum pernah dijalankan** |
| Dipakai di dalam gim | Belum; actor masih menggambar bentuk dasar engine |
| Tekstur PBR | Belum ada; material hanya warna, kekasaran, dan logam |

## Menjalankan

Perlu Blender 4.2 ke atas, atau modul `bpy` dengan versi Python yang sesuai.

```bash
python3 Tools/Blender/test_assets.py
```

```bash
blender --background --factory-startup --python Tools/Blender/build_assets.py
```

```bash
blender --background --factory-startup --python Tools/Blender/check_fbx.py
```

Hasilnya ada di `Saved/Blender`: satu FBX per aset, `manifest.json`, dan `PindahRumah_Aset.blend`. Untuk sebagian aset saja, tambahkan namanya setelah `--`, misalnya `-- SM_Lemari SM_Kursi`.

Di Unreal, aktifkan Python Editor Script Plugin, lalu buka Tools > Execute Python Script dan pilih `Tools/Blender/import_to_unreal.py`. Skrip itu memeriksa ukuran, LOD, dan tabrakan tiap aset terhadap manifest.

## Aset

![Render Blender dari 20 aset dasar](Images/Aset_Blender.jpg)

*Render Blender dari berkas FBX hasil ekspor, bukan tangkapan layar gim. Bentuk dan warnanya masih dasar, belum aset final.*

| Aset | LOD0 | LOD1 | LOD2 |
|---|---|---|---|
| SM_Rumah_Tiang | 1.144 | 744 | 440 |
| SM_Rumah_Badan | 7.788 | 2.124 | 204 |
| SM_Rumah_Atap | 292 | 180 | 116 |
| SM_Rumah_Ukiran | 16.872 | 7.856 | 464 |
| SM_Tangga | 352 | 96 | |
| SM_Pintu | 308 | 84 | 36 |
| SM_Jendela | 992 | 336 | 48 |
| SM_Lemari | 380 | 148 | 60 |
| SM_Kompor | 192 | 120 | 80 |
| SM_Meja | 464 | 144 | 84 |
| SM_Kursi | 352 | 96 | 72 |
| SM_AlatDapur | 372 | 248 | 120 |
| SM_Tempayan | 220 | 164 | 60 |
| SM_FotoKeluarga | 68 | 36 | |
| SM_Kelapa | 1.316 | 622 | 176 |
| SM_RumpunBambu | 3.640 | 1.080 | 72 |
| SM_JembatanModul | 776 | 280 | 112 |
| SM_BatuSungai | 248 | 164 | 96 |
| SM_Ayam | 816 | 528 | 304 |
| SM_Bebek | 824 | 504 | 280 |
| SM_Kerbau | 776 | 512 | 280 |

`SM_Rumah_Ukiran` ditambahkan 29 Desember 2026 dan belum ada di gambar di atas. Pembungkus Unreal belum memasangnya di rumah.

Angka dalam segitiga. Versi detail tinggi tersimpan di berkas `.blend` untuk dipahat lebih lanjut.

## Aturan

| Hal | Ketentuan |
|---|---|
| Skala | 1 satuan Blender sama dengan 1 meter, ekspor pada skala 1 |
| Sumbu | Data aset memakai sumbu Unreal; skrip membalik Y untuk Blender |
| Pivot | Dasar tengah. Bagian rumah memakai titik acuan simulasi rumah |
| UV | Proyeksi kotak, 1 satuan UV sama dengan 1 meter |
| Tabrakan | Cembung, `UCX_<nama>_LOD0_NN`, maksimal 32 titik |
| Nama | `SM_`, `M_`, `T_`, bahasa Indonesia tanpa spasi |
| Normal | Halus dengan tepi tajam di atas 38°, diimpor dari berkas |

Ukuran perabot diperiksa terhadap `PRInterior.cpp`, dan ukuran rumah terhadap `CarryTuning`, supaya yang terlihat tidak pernah berbeda dari yang disimulasikan.

## Memakai MCP Blender

Setelah MCP Blender tersambung, pakai untuk memahat dan memberi tekstur pada `PindahRumah_Aset.blend`. Simpan perubahan bentuk dasar di `assets.py`, bukan hanya di `.blend`, supaya aset bisa dibangun ulang.
