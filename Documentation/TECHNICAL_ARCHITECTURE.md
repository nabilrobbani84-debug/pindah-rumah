# Arsitektur Teknis

Sasaran: Unreal Engine 5.8, C++20, Windows. Kode ditulis agar tetap cocok dengan 5.9, tetapi itu belum diuji.

## Dua modul

| | PRSimCore | PindahRumah |
|---|---|---|
| Isi | Aturan, fisika, level, bot, sesi, snapshot, pose tubuh, sintesis suara | Jaringan, actor, input, kamera, UI, audio |
| Bergantung pada | Pustaka standar C++ | Unreal dan PRSimCore |
| Satuan | Meter, kilogram, detik | Sentimeter |
| Diuji dengan | CMake, tanpa editor | Uji otomasi Unreal |

Arah ketergantungan hanya satu: `PindahRumah` memakai `PRSimCore`, tidak pernah sebaliknya. Karena itu aturan gim bisa diuji ribuan kali dalam hitungan detik, dan hasilnya sama di server mana pun.

## Alur data

```
Pemain -> APRPlayerController -> RPC input -> UPRMatchComponent (server)
                                                    |
                                          PRSim::MatchSim, 60 Hz
                                                    |
                                          Snapshot, 20 Hz (replikasi)
                                                    |
                APRGameState -> InterpolationBuffer -> GetView()
                                                    |
              Rumah, level, karakter, HUD, kamera, audio (setiap mesin)
```

Semua tampilan membaca `APRGameState::GetView()`. Tidak ada tampilan yang menghitung aturan sendiri.

## Kelas utama

| Kelas | Tanggung jawab |
|---|---|
| `APRGameMode` | Masuk dan keluar pemain, lobi, memulai, bot pengganti |
| `UPRMatchComponent` | Memiliki `MatchSim`, meneruskan input, menerbitkan snapshot |
| `APRGameState` | Replikasi, interpolasi, menyebarkan kejadian |
| `APRPlayerState` | Nama, tokoh, siap, peran |
| `APRPlayerController` | Input, permintaan ke server, HUD, menu |
| `APRCharacter` | Gerak bebas dan mengikuti simulasi |
| `UPRBodyComponent` | Tubuh dari bentuk dasar yang digerakkan `BodySolver` |
| `APRHouseActor`, `APRLevelActor`, `APRAmbience` | Tampilan rumah, dunia, cuaca, dan suara |
| `APRCameraManager` | Kamera orang ketiga dan kamera interior |
| `SPRHud`, `SPRMenu` | Antarmuka Slate |
| `UPRGameInstance`, `UPRGameUserSettings` | Sesi, setelan, kemajuan |

Di sisi inti: `HouseCarryingSystem`, `HouseInteriorSystem`, `EventDirector`, `LevelMap`, `Session`, `Bot`, dan `MatchSim` yang merangkai semuanya.

## Keputusan

| Keputusan | Alasan | Harga yang dibayar |
|---|---|---|
| Simulasi rumah ditulis sendiri | Stabil, bisa diuji, mudah direplikasi | Rumah tidak berinteraksi dengan benda Chaos |
| Satu snapshot terkuantisasi | Semua keadaan selalu konsisten dalam satu tick | Dikirim utuh, tanpa delta |
| Level dibangun dari kode | Bisa dibuat dan diperiksa tanpa editor; semua mesin identik | Perancang level belum bisa mengedit di viewport |
| Slate, bukan UMG | Tidak butuh aset biner | Perubahan tampilan lewat kode |
| Suara disintesis | Tidak ada masalah lisensi | Placeholder; suara rekaman tetap dibutuhkan |
| Tubuh dari bentuk dasar | Langkah kaki dan IK bisa diuji sekarang | Bukan karakter realistis |

## Yang diminta tetapi belum dipakai

| Permintaan | Status |
|---|---|
| Blueprint | Belum ada aset Blueprint. Kelas C++ siap diturunkan bila dibutuhkan |
| Behavior Tree dan State Tree | Nenek, hewan, dan warga memakai mesin keadaan sederhana di C++. State Tree masuk akal ketika NPC mulai bernavigasi sendiri |
| Motion Matching dan Control Rig | Menunggu mesh dengan rangka |
| Niagara | Hujan, debu, dan percikan memakai instanced mesh. Aset Niagara harus dibuat di editor |
| Landscape, World Partition | Level hanya 210 m, jadi belum dibutuhkan |
| Nanite | Berguna setelah mesh final diimpor |

## Struktur folder

```
Source/PRSimCore/{Public/PRSim,Private}
Source/PindahRumah/Private/{Framework,Actors,UI,Tests}
Config/                Konfigurasi proyek
Content/Strings/       Teks
Tests/{Standalone,Playtest}
Tools/                 Skrip dan pipeline Blender
Documentation/
```

Aset impor nanti masuk `Content/PindahRumah/{Meshes,Materials,Textures,Audio,Effects}`.

## Konvensi

- Awalan `PR` untuk kelas Unreal, namespace `PRSim` untuk inti.
- Aset: `SM_` mesh, `M_` material, `T_` tekstur, `NS_` Niagara, `UCX_` tabrakan.
- `TObjectPtr` untuk referensi UPROPERTY, `const` sebisa mungkin, tanpa `using namespace` di header.
- Komentar menjelaskan alasan, dalam bahasa Indonesia.
- Satu kelas satu tanggung jawab. Berkas terpanjang saat ini di bawah 400 baris.
