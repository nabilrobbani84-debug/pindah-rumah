# Audit Proyek

Diperiksa 25 Desember 2026 di lingkungan kerja Claude Code (kontainer cloud), bukan di komputer Windows pengembang. Bagian yang bergantung pada komputer itu ditandai **perlu diperiksa di Windows**.

## Kesimpulan

Unreal Engine, Visual Studio, dan Blender tidak ada di lingkungan ini, dan tidak ada komputer pengguna yang tersambung. Karena itu proyek dibagi dua: aturan permainan dan fisika ditulis sebagai C++ murni yang bisa diuji penuh di sini, sedangkan modul Unreal ditulis lengkap tetapi masih harus dikompilasi di Windows.

## Dua belas pemeriksaan

| # | Yang diperiksa | Hasil |
|---|---|---|
| 1 | Sistem operasi | Ubuntu 24.04.5, 4 inti, RAM 15 GB, tanpa GPU |
| 2 | Unreal Engine | Tidak ada. Proyek menargetkan 5.8, versi yang dipakai kedua repositori skill C++; 5.9 seharusnya kompatibel tetapi belum diuji |
| 3 | Visual Studio | Tidak ada. Perlu diperiksa di Windows |
| 4 | Compiler C++ | gcc 13.3 dan clang 18.1 tersedia dan dipakai menguji simulasi inti. MSVC tidak ada |
| 5 | Blender | Aplikasinya tidak ada. `bpy` 5.3.1 dipasang dari PyPI setelah disetujui pengguna, di lingkungan virtual terpisah di luar proyek |
| 6 | MCP Unreal | Tidak tersambung: tidak ada konfigurasi, dan port 8000, 30010, serta 55557 tertutup |
| 7 | MCP Blender | Tidak tersambung: tidak ada konfigurasi, dan port 9876 tertutup |
| 8 | Claude Code | 2.1.358 |
| 9 | Agent Skills | Skill bawaan bertema pemasaran dan dokumen, tidak ada yang tentang Unreal. Dua puluh skill Unreal kini ada di `.claude/skills` |
| 10 | Direktori proyek | Kosong saat mulai, jadi fondasi dibuat dari awal dan tidak ada berkas pengguna yang tersentuh |
| 11 | Penyimpanan | 60 GB kosong |
| 12 | Git | 2.43 dengan Git LFS 3.8.1. Akun GitHub tidak tertaut, jadi repositori ini hanya lokal |

## Ketersediaan komponen

**Tersedia:** gcc, clang, CMake, Ninja, Python 3.13, Node 22, Git LFS, dan Chromium untuk pratinjau geometri.

**Belum tersedia:** Unreal Engine, Visual Studio dengan MSVC dan Windows SDK, Blender, PowerShell, GPU, serta komputer Windows untuk membuat dan menjalankan paket.

**Tidak kompatibel atau perlu perhatian:**

- Skill Schepetkov ditulis untuk UE 5.9, sedangkan proyek memakai 5.8. API yang hanya ada di 5.9 tidak dipakai.
- `mcp-for-blender` berlisensi GPL-3.0 sejak versi 2.4.0. Ia aman sebagai alat terpisah, tetapi kodenya tidak boleh masuk ke gim.

**Butuh konfigurasi:**

- Plugin `ModelContextProtocol` dan `AllToolsets` sudah dicantumkan sebagai opsional khusus editor. Server MCP perlu dijalankan dan klien didaftarkan di komputer pengembang.
- Plugin Claude Code dari Epic dan Superpowers dipasang oleh pengguna; perintahnya ada di `REPOSITORY_MANIFEST.md`.

## Potensi konflik

| Konflik | Penanganan |
|---|---|
| Skill jaringan, UI, dan MCP muncul di lebih dari satu repositori | Satu skill per topik; lihat `REPOSITORY_MANIFEST.md` |
| Hook Schepetkov menjalankan `git pull` di setiap sesi | Hook tidak disalin, versi skill dikunci |
| Superpowers dan mcp-for-blender mengirim telemetri | Variabel untuk mematikannya dicatat di manifest |

## Risiko

| Risiko | Dampak | Penanganan |
|---|---|---|
| Modul Unreal belum pernah dikompilasi | Tinggi | Diperiksa dengan tiruan API buatan sendiri untuk salah ketik dan aturan UHT yang umum. Itu tidak menggantikan kompilasi; perkirakan ada perbaikan pada build pertama |
| Build Windows, FPS, dan VRAM belum terukur | Tinggi | `Tools/*.ps1` disiapkan; target 60 FPS belum terbukti |
| Server MCP Unreal menerima perintah Python tanpa autentikasi, dan UE 5.9 menyalakannya otomatis di 127.0.0.1:8000 | Sedang | Jangan buka port ke jaringan; matikan saat tidak dipakai |
| Tidak ada relay atau NAT traversal | Sedang | Bermain lewat internet butuh penerusan port atau VPN. Steam atau EOS masuk roadmap |
| Nama dan unsur budaya Bugis belum ditinjau penutur | Sedang | Ditandai di tabel teks; perlu peninjau sebelum rilis |
