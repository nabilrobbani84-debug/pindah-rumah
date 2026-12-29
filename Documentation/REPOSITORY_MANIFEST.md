# Manifest Repositori

Kelima repositori diperiksa dari salinan baca saja: README, lisensi, struktur, SKILL.md, hook, dan skrip. Tidak ada kode dari repositori ini yang dijalankan.

| Repositori | Commit yang diperiksa | Lisensi | Keputusan |
|---|---|---|---|
| [EpicGames/unreal-engine-skills-for-claude-code-plugin](https://github.com/EpicGames/unreal-engine-skills-for-claude-code-plugin) | `0e27bde2b55c5d3f6948532f4296aaa3654d8f4b` (v3.1.2) | MIT | Pasang di komputer Windows; butuh editor yang berjalan |
| [quodsoler/unreal-engine-skills](https://github.com/quodsoler/unreal-engine-skills) | `f3742d7b688690810df369802b90430324e380b9` | MIT | **Dipakai**: 17 dari 31 skill disalin |
| [Schepetkov/claude-skills-game-UE](https://github.com/Schepetkov/claude-skills-game-UE) | `8e740de5e44e156788d8817eb27cba2e21f023a8` | MIT | **Dipakai**: 3 dari 10 skill disalin |
| [obra/superpowers](https://github.com/obra/superpowers) | `522986dabe61efd8bee711a6ffe30df679cf6195` (v7.1.0) | MIT | Metodenya diikuti; plugin dipasang bila pengguna mau |
| [ahujasid/mcp-for-blender](https://github.com/ahujasid/mcp-for-blender) | `ed60f22a78d1a30e57178622092dcb6bda0fa9e6` | GPL-3.0-or-later sejak v2.4.0 | Alat terpisah; butuh Blender yang berjalan |

## Yang terpasang di proyek

`.claude/skills` berisi markdown saja, dengan lisensi asal di tiap folder:

- **quodsoler (UE 5.8):** actor-component-architecture, animation-system, audio-system, character-movement, cpp-foundations, gameplay-framework, input-system, materials-rendering, module-build-system, networking-replication, niagara-effects, physics-collision, project-context, sequencer-cinematics, state-trees, testing-debugging, ui-umg-slate.
- **Schepetkov (UE 5.9):** ue-assets, ue-lighting, ue-performance.

Verifikasi: 20 `SKILL.md` ada di tempatnya, tanpa skrip dan tanpa hook. Pemuatannya di Claude Code belum diuji, karena skill proyek dibaca saat sesi baru dibuka di folder ini.

## Yang tidak dipakai, dan alasannya

| Skill | Alasan |
|---|---|
| Schepetkov `ue-networking`, `ue-ui`, `ue-cinematics` | Topiknya sudah dicakup quodsoler untuk versi engine proyek ini |
| Schepetkov `ue-mcp` | Untuk MCP dipakai skill resmi Epic |
| Schepetkov `meshy-3d-generation` | Butuh layanan berbayar dan kunci API |
| Schepetkov `retro`, `agent-workflow` | Mengirim perubahan ke repositori lain; hook-nya menjalankan `git pull` tiap sesi |
| quodsoler GAS, Mover, Mass, Game Features, World Partition, dan lainnya | Sistemnya tidak dipakai proyek |

## Pustaka versi web

Dimuat halaman dari alamat ini saat dibuka; tidak disalin ke repositori.

| Pustaka | Versi | Lisensi | Sumber |
|---|---|---|---|
| three.js | 0.187.0 | MIT | cdn.jsdelivr.net |
| Bowlby One, Plus Jakarta Sans | Google Fonts | OFL 1.1 | fonts.googleapis.com |

Koefisien fungsi matematika di `Web/src/math.cpp` berasal dari FDLIBM (Sun Microsystems, 1993), yang boleh disalin dan diubah selama pemberitahuannya dipertahankan; pemberitahuan itu ada di berkasnya. Server main bersama tidak memakai pustaka tambahan. Alat pemasangnya, Wrangler, tidak disertakan dan tidak dipasang oleh proyek ini.

## Memasang sisanya

Keempat langkah ini mengubah komputer pengguna, jadi belum dilakukan.

**Epic.** Di Claude Code pada komputer yang memiliki Unreal:

```
/plugin install unreal-engine-skills-for-claude-code@claude-plugins-official
```

Lalu di konsol editor Unreal, dengan plugin ModelContextProtocol dan AllToolsets aktif:

```
ModelContextProtocol.StartServer
ModelContextProtocol.GenerateClientConfig ClaudeCode
```

**Superpowers.** Atur `SUPERPOWERS_DISABLE_TELEMETRY=1` bila tidak ingin mengirim telemetri.

```
/plugin install superpowers@claude-plugins-official
```

**MCP Blender.** Butuh Blender 3.0 ke atas, `uv`, dan add-on dari repositorinya. Atur `DISABLE_TELEMETRY=true` bila perlu.

```bash
claude mcp add blender -- uvx mcp-for-blender
```

## Catatan keamanan

- `execute_tool_script` (Epic) dan `execute_blender_code` (Blender) menjalankan Python apa pun. Pakai hanya pada editor dan proyek ini, dan simpan pekerjaan lebih dulu.
- Aset dari Poly Haven, Sketchfab, atau generator AI lewat MCP Blender punya lisensi masing-masing. Catat sumbernya sebelum masuk proyek.
- Untuk memperbarui skill, periksa selisih dengan commit di atas, salin manual, lalu ubah tabel ini.
