// Pilihan dan rekor yang disimpan di peramban. Isinya bisa berasal dari versi lama atau rusak, jadi setiap nilai diperiksa.
import { Levels, Modes, RACE, Rules, ROUTES, Weathers, CHARACTERS, WearKinds, WEAR_PER_KIND, progress } from './core.js';
import { recommend, readGraphics, automatic } from './quality.js';

const NUMBERS = { volume: [0, 1], music: [0, 1], look: [0.3, 2.5], hud: [0.85, 1.4], character: [0, CHARACTERS - 1, true], team: [4, 8, true], tier: [1, 3, true], unlocked: [1, 3, true], level: [0, Levels.length - 1, true], mode: [0, Modes.length - 1, true], rule: [1, Rules.length - 1, true], route: [-1, ROUTES - 1, true], sky: [-1, Weathers.length - 1, true] };
const SWITCHES = ['shake', 'follow', 'flash', 'colorSafe', 'captions', 'tutorial', 'stats'];
export const HOURS = ['auto', 'day', 'dusk', 'night'];
const within = (v, low, high) => Number.isFinite(v) && v >= low && v <= high;

// sky -1: cuaca berganti sendiri. route -1: jalur Tanpa Akhir hari ini.
export const defaults = ({ coarse = false, calm = false } = {}) => ({ lang: 'id', gfx: recommend(coarse ? 'weak' : 'strong'), picked: false, tuned: null, hour: 'auto', stats: false, volume: 0.8, music: 0.5, look: 1, hud: 1, shake: !calm, follow: true, flash: !calm, colorSafe: false, captions: false, tutorial: true, role: 'carrier', character: 0, name: '', team: 5, tier: 1, unlocked: 1, level: 0, mode: 0, rule: 1, route: -1, sky: -1, records: {}, progress: {}, wear: WearKinds.map(() => 0) });
// Nomor hari kalender menurut jam perangkat. Semua orang yang melihat tanggal yang sama mendapat tantangan yang sama.
export const today = (now = new Date()) => Math.round(Date.UTC(now.getFullYear(), now.getMonth(), now.getDate()) / 864e5);

// Rekor satu level: nilai Cerita per tantangan, bintang terbanyak, dan waktu Balap Waktu terbaik beserta besar timnya.
export const emptyRecord = () => ({ story: {}, stars: 0, race: 0, raceTeam: 0 });
function readRecord(saved) {
  const out = emptyRecord();
  if (!saved || typeof saved !== 'object') return out;
  for (const tier of [1, 2, 3]) { const v = saved.story?.[tier]; if (within(v, 1, 1e9)) out.story[tier] = Math.min(10000, Math.round(v)); }
  if (within(saved.stars, 1, 5)) out.stars = Math.trunc(saved.stars);
  if (within(saved.race, 1, 1e5)) out.race = saved.race;
  if (within(saved.raceTeam, 4, 8)) out.raceTeam = Math.trunc(saved.raceTeam);
  return out;
}
// Level pertama selalu terbuka; berikutnya butuh dua bintang di level sebelumnya.
export const levelOpen = (records, level) => level === 0 || (records[Levels[level - 1]]?.stars ?? 0) >= 2;

// Tokoh yang belum terbuka dan barang yang belum dimiliki tidak bisa dipakai lewat simpanan.
export const canPlay = (mine, character) => progress.levelFor(mine.xp) >= progress.unlockLevel(character);
const readWear = (saved, mine) => WearKinds.map((_, kind) => { const i = saved?.[kind]; return Number.isInteger(i) && i > 0 && i < WEAR_PER_KIND && progress.owns(mine, kind * WEAR_PER_KIND + i) ? i : 0; });

export function readPrefs(saved, base, day = today()) {
  const out = { ...base, records: Object.fromEntries(Levels.map((name) => [name, emptyRecord()])), wear: WearKinds.map(() => 0), progress: progress.repair(saved?.progress, day) };
  if (!saved || typeof saved !== 'object') return out;
  out.gfx = readGraphics(saved.gfx, base.gfx, saved.quality);
  // picked: mutu dipilih pemain sendiri. Simpanan lama tidak mencatatnya; yang sama dengan salah satu pilihan otomatis dianggap otomatis dan diukur sekali.
  out.picked = typeof saved.picked === 'boolean' ? saved.picked : saved.gfx ? !automatic(out.gfx) : saved.quality === 0 || saved.quality === 1;
  if (typeof saved.tuned?.gpu === 'string' && within(saved.tuned.pixels, 1, 1e9)) out.tuned = { gpu: saved.tuned.gpu.slice(0, 200), pixels: saved.tuned.pixels };
  if (HOURS.includes(saved.hour)) out.hour = saved.hour;
  for (const [key, [low, high, whole]] of Object.entries(NUMBERS)) { const v = saved[key]; if (within(v, low, high) && (!whole || Number.isInteger(v))) out[key] = v; }
  for (const key of SWITCHES) if (typeof saved[key] === 'boolean') out[key] = saved[key];
  if (saved.lang === 'id' || saved.lang === 'en') out.lang = saved.lang;
  if (saved.role === 'carrier' || saved.role === 'guard') out.role = saved.role;
  if (typeof saved.name === 'string') out.name = saved.name.slice(0, 16);
  for (const name of Levels) out.records[name] = readRecord(saved.records?.[name]);
  // Versi sebelum ada pilihan level hanya menyimpan nilai terbaik Kampung Halaman. 4500 ke atas berarti dua bintang.
  if (!saved.records && saved.best) { const old = readRecord({ story: saved.best }), top = Math.max(0, ...Object.values(old.story)); out.records.Kampung = { ...old, stars: top >= 4500 ? 2 : top > 0 ? 1 : 0 }; }
  out.tier = Math.min(out.tier, out.unlocked);
  if (!levelOpen(out.records, out.level)) out.level = 0;
  if (!canPlay(out.progress, out.character)) out.character = 0;
  out.wear = readWear(saved.wear, out.progress);
  return out;
}

// Catat hasil satu perjalanan. Mengembalikan rekor sebelumnya dan apakah hasil ini memecahkannya.
export function keepRecord(records, { level, mode, tier, team, score }) {
  const mine = (records[Levels[level]] ??= emptyRecord());
  if (mode === RACE) {
    const before = mine.race, fresh = score.race.total > 0 && (!before || score.race.total < before);
    if (fresh) { mine.race = score.race.total; mine.raceTeam = team; }
    return { before, fresh };
  }
  const before = mine.story[tier] ?? 0, fresh = score.total > before;
  if (fresh) mine.story[tier] = score.total;
  mine.stars = Math.max(mine.stars, score.stars);
  return { before, fresh };
}
