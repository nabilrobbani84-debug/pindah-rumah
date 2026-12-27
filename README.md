# Pindah Rumah

Gim kooperatif 3D tentang memindahkan rumah panggung Bugis secara gotong royong, dimainkan langsung di browser.

**Main di sini: https://nabilrobbani84-debug.github.io/pindah-rumah/**

Kode gim ada di `docs/`. Untuk mencobanya di komputer sendiri:

```bash
python3 -m http.server 8000 -d docs
```

Lalu buka http://localhost:8000. Versi ini dimainkan bersama bot. Mode main bersama teman hanya bekerja di claude.ai.

Gim memakai [three.js](https://github.com/mrdoob/three.js) 0.187.0 (MIT), disertakan di `docs/vendor/`.

---

# Studio Produksi Drama Sinematik AI

Kumpulan 29 skill Claude untuk membuat drama AI, dari naskah, karakter, storyboard, prompt video, suara, musik, sampai editing.

## Isi repo

| Lokasi | Isi |
|---|---|
| `CLAUDE.md` | Master Instruction dan aturan pemakaian skill |
| `.claude/skills/` | 29 skill beserta skripnya |
| `LICENSES/` | Lisensi tiap sumber skill |

## Cara pakai

```bash
git clone https://github.com/nabilrobbani84-debug/pindah-rumah.git
cd pindah-rumah
claude
```

Lalu tulis, misalnya:

> Gunakan skill short-drama untuk membuat proyek drama baru berjudul "Pindah Rumah", format 16:9, dialog bahasa Indonesia.

Kebutuhan: Claude Code, Python 3.9+, Node.js, dan ffmpeg.

Skill menulis naskah, storyboard, dan prompt. Untuk menghasilkan gambar, video, suara, atau musik, Anda perlu API key dari penyedia layanan, dan biasanya berbayar. Simpan key di environment, jangan di repo.

## Sumber skill

Skill disalin tanpa perubahan pada 28 Desember 2026.

| Skill | Sumber | Commit | Lisensi |
|---|---|---|---|
| `short-drama` dan `short-drama-*` (12) | [zenstory-ai/drama-skills](https://github.com/zenstory-ai/drama-skills) | `5907550` | MIT |
| `novel-*` dan `character-refs` (7) | [eternityspring/shuohao-skills](https://github.com/eternityspring/shuohao-skills) | `3a95d5f` | Apache-2.0 |
| `camera-*`, `direct-*`, `script-*` (7) | [DenisHumen/cinema-skills](https://github.com/DenisHumen/cinema-skills) | `9058a3a` | MIT |
| `text-to-speech`, `sound-effects`, `music` (3) | [elevenlabs/skills](https://github.com/elevenlabs/skills) | `0b96c47` | MIT |

Sintaks skrip sudah dicek, tetapi skripnya belum dijalankan. Skill `short-drama*` ditulis dalam bahasa Mandarin.

# Daftar repo terkait

Keberadaan repo dan lisensinya dicek pada 26 Desember 2026. Kode di repo-repo ini belum dijalankan atau diaudit.

## Pipeline utama

| Repo | Isi | Lisensi |
|---|---|---|
| https://github.com/zenstory-ai/drama-skills | 12 skill, dari naskah sampai editing dan review | MIT |
| https://github.com/machina-exm/film-studio-skills | 7 skill untuk konsistensi karakter dan aset | Tidak ada file lisensi |
| https://github.com/calesthio/OpenMontage | Sistem produksi video untuk AI agent, 141 file SKILL.md | AGPL-3.0 |

```bash
npx skills add zenstory-ai/drama-skills -y -g
npx skills add machina-exm/film-studio-skills
git clone https://github.com/calesthio/OpenMontage.git
```

`drama-skills` butuh Node.js, Python 3.9+, dan ffmpeg.

## Skill per tahap

| Tahap | Repo | Isi | Lisensi |
|---|---|---|---|
| Penulisan naskah | https://github.com/jtydhr88/screenwriting-skills | 27 skill, berbahasa Mandarin | MIT |
| Karakter, dunia, storyboard | https://github.com/eternityspring/shuohao-skills | 7 skill | Apache-2.0 |
| Penyutradaraan dan prompt sinematik | https://github.com/0xhughs/director-skills | 10 skill | MIT |
| Kamera, lighting, akting | https://github.com/DenisHumen/cinema-skills | 7 skill, masih dikembangkan | MIT |
| Storyboard | https://github.com/AISH-film/ai-film-skills | 1 skill dalam format SKILL.md | MIT |
| Alur Higgsfield | https://github.com/Gregory-Esman/ai-film-pipeline | 4 skill | MIT |
| Prompt gambar dan video | https://github.com/smixs/visual-skills | 2 skill | CC BY 4.0 |
| Suara, SFX, musik | https://github.com/elevenlabs/skills | 14 skill, layanan ElevenLabs | MIT |
| Toolkit video | https://github.com/digitalsamba/claude-code-video-toolkit | 17 skill, termasuk Blender dan FFmpeg | MIT |
| Editing FFmpeg | https://github.com/kajisho5/ffmpeg-skill | 1 skill | MIT |
| Editing Remotion | https://github.com/remotion-dev/skills | 14 skill | Tidak ada file lisensi |
| Skill resmi Anthropic | https://github.com/anthropics/skills | 20 skill umum | Cek per skill |

## Aplikasi lengkap, dari ide sampai video

| Repo | Lisensi |
|---|---|
| https://github.com/nexu-io/opentv | Apache-2.0 |
| https://github.com/Forget-C/Jellyfish | Apache-2.0 |
| https://github.com/HKUDS/ViMax | MIT |
| https://github.com/ArcReel/ArcReel | AGPL-3.0 |
| https://github.com/seme-org/open-director | LGPL-3.0 |
| https://github.com/dramaclaw/dramaclaw | Elastic-2.0 dan Apache-2.0 |
| https://github.com/chatfire-AI/huobao-drama | CC BY-NC-SA 4.0, nonkomersial |
| https://github.com/Anil-matcha/Open-AI-Micro-Drama-Generator | MIT menurut README |

## Mesin produksi

| Fungsi | Repo | Lisensi |
|---|---|---|
| 3D Blender | https://github.com/ahujasid/blender-mcp | GPL-3.0 |
| Workflow gambar dan video | https://github.com/Comfy-Org/ComfyUI | GPL-3.0 |
| Generator video | https://github.com/Wan-Video/Wan2.2 | Apache-2.0 |
| Generator video | https://github.com/Lightricks/LTX-2 | Apache-2.0 |
| Generator video | https://github.com/Tencent-Hunyuan/HunyuanVideo-1.5 | Lisensi khusus Tencent |
| Lip-sync | https://github.com/bytedance/LatentSync | Apache-2.0 |
| Voice acting | https://github.com/index-tts/index-tts | Lisensi khusus bilibili |
| Voice acting | https://github.com/FunAudioLLM/CosyVoice | Apache-2.0 |
| Voice acting | https://github.com/QwenLM/Qwen3-TTS | Apache-2.0 |
| Foley dari video | https://github.com/hkchengrex/MMAudio | MIT |
| Foley dari video | https://github.com/Tencent-Hunyuan/HunyuanVideo-Foley | Lisensi khusus Tencent |
| Musik | https://github.com/ace-step/ACE-Step-1.5 | MIT |
| Editing dan render | https://github.com/remotion-dev/remotion | Gratis untuk individu dan perusahaan hingga 3 karyawan |
| Subtitle | https://github.com/m-bain/whisperX | BSD-2-Clause |
| Manajemen warna | https://github.com/AcademySoftwareFoundation/OpenColorIO | Cek file LICENSE |
| Evaluasi kualitas video | https://github.com/Vchitect/VBench | Apache-2.0 |

## Daftar kurasi

- https://github.com/UnderleveledBuilder/awesome-short-drama-skills
- https://github.com/acedatacloud-dev/awesome-ai-short-drama

## Catatan

- Belum ada skill khusus color grading di daftar ini. Gunakan FFmpeg, OpenColorIO, atau DaVinci Resolve.
- Pilih satu pipeline utama, lalu tambah skill untuk bagian yang kurang, supaya tidak bentrok.
- Lisensi kode bisa berbeda dari lisensi bobot model. Cek keduanya sebelum pemakaian komersial.
- Kualitas suara bahasa Indonesia pada model suara di atas belum diuji.
