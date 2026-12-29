// Pilihan mutu gambar, ukuran gambar, dan pengatur resolusi dinamis. Hanya hitungan, tanpa three.js dan DOM, jadi bisa diuji di Node.
export const CHOICES = {
  resolution: ['auto', '1080', '1440', '2160'], texture: ['low', 'medium', 'high', 'ultra'], shadow: ['off', 'low', 'medium', 'high', 'ultra'],
  aa: ['off', 'fxaa', 'smaa'], ao: ['off', 'medium', 'high'], post: ['off', 'medium', 'ultra'], water: ['low', 'high'], plants: ['low', 'medium', 'high'],
  // full: ukuran gambar tidak pernah berubah sendiri dan 'auto' berarti piksel asli layar. adaptive: ukurannya juga tetap, tetapi pekerjaan yang
  // tidak tampak boleh dijarangkan, pemain diberi saran, dan resolusi dinamis boleh dinyalakan pemain.
  policy: ['full', 'adaptive'],
};
export const PRESETS = ['full', 'performance', 'balanced', 'ultra', 'cinematic'];
const TABLE = {
  full: { policy: 'full', resolution: 'auto', texture: 'high', shadow: 'high', aa: 'smaa', ao: 'medium', post: 'medium', water: 'high', plants: 'high', scale: 1, dynamic: false },
  performance: { policy: 'adaptive', resolution: 'auto', texture: 'medium', shadow: 'medium', aa: 'fxaa', ao: 'off', post: 'off', water: 'low', plants: 'medium', scale: 1, dynamic: false },
  balanced: { policy: 'adaptive', resolution: 'auto', texture: 'high', shadow: 'high', aa: 'fxaa', ao: 'medium', post: 'medium', water: 'low', plants: 'medium', scale: 1, dynamic: false },
  ultra: { policy: 'adaptive', resolution: 'auto', texture: 'high', shadow: 'high', aa: 'smaa', ao: 'medium', post: 'medium', water: 'high', plants: 'high', scale: 1, dynamic: false },
  cinematic: { policy: 'full', resolution: '2160', texture: 'ultra', shadow: 'ultra', aa: 'smaa', ao: 'high', post: 'ultra', water: 'high', plants: 'high', scale: 1, dynamic: false },
};
export const SCALE = [0.5, 2];
export const preset = (name) => ({ preset: name, ...TABLE[name] });
// Untuk perangkat tanpa kartu grafis: gambar langsung ke layar, tanpa bayangan. Sama ringannya dengan mutu Rendah yang lama.
export const lightest = () => ({ ...preset('performance'), preset: 'custom', texture: 'low', shadow: 'off', aa: 'off', plants: 'low' });

// Kekuatan kartu grafis menurut namanya: 'none' (dihitung prosesor), 'weak' (ponsel atau tertanam), 'strong'.
export function gpuClass(name, coarse = false) {
  if (/swiftshader|llvmpipe|softpipe|software|basic render/i.test(name)) return 'none';
  if (coarse || /mali|adreno|powervr|videocore|tegra|\bintel\b(?!.*\barc\b)|\bhd graphics|\buhd\b|\biris\b|radeon(\(tm\))? (r\d |vega \d+ )?graphics|vega \d+\b/i.test(name)) return 'weak';
  return 'strong';
}
export const recommend = (gpu) => (gpu === 'none' ? lightest() : preset(gpu === 'weak' ? 'performance' : 'ultra'));

// Baca pilihan tersimpan. Simpanan lama hanya punya mutu 0 sampai 2; itu dipetakan ke pilihan yang paling mirip.
export function readGraphics(saved, base, old) {
  if (!saved || typeof saved !== 'object') return old === 0 ? lightest() : old === 1 ? preset('performance') : { ...base };
  const out = { ...base, preset: 'custom' };
  for (const [key, list] of Object.entries(CHOICES)) if (list.includes(saved[key])) out[key] = saved[key];
  if (Number.isFinite(saved.scale) && saved.scale >= SCALE[0] && saved.scale <= SCALE[1]) out.scale = saved.scale;
  // Simpanan sebelum ada kebijakan menyalakan resolusi dinamis tanpa ditanya, jadi hanya pilihan yang dibuat sesudahnya yang dipakai.
  out.dynamic = CHOICES.policy.includes(saved.policy) && saved.dynamic === true;
  return named(out);
}
// Nama preset dihitung dari isinya, jadi mengubah satu pilihan otomatis menjadi "Atur sendiri".
export function named(gfx) {
  const out = { ...gfx, dynamic: gfx.dynamic && gfx.policy !== 'full' }; // Resolusi Penuh tidak pernah menurunkan ukuran sendiri
  return { ...out, preset: PRESETS.find((name) => Object.entries(TABLE[name]).every(([key, value]) => out[key] === value)) ?? 'custom' };
}

// Saran satu tingkat lebih ringan. Resolusi, skala, dan kebijakan pilihan pemain tidak disentuh selama masih ada efek yang bisa diringankan;
// baru setelah itu disarankan resolusi yang lebih kecil. null berarti sudah paling ringan. Pemain yang memutuskan, tidak pernah dipasang sendiri.
const EFFECTS = ['texture', 'shadow', 'aa', 'ao', 'post', 'water', 'plants'], RUNGS = [TABLE.cinematic, TABLE.ultra, TABLE.balanced, TABLE.performance, lightest()], RANK = Object.fromEntries(EFFECTS.map((key) => [key, CHOICES[key]]));
export function lighter(gfx, output) {
  for (const rung of RUNGS) {
    const next = { ...gfx }; for (const key of EFFECTS) if (RANK[key].indexOf(rung[key]) < RANK[key].indexOf(gfx[key])) next[key] = rung[key];
    if (EFFECTS.some((key) => next[key] !== gfx[key])) return { kind: 'effects', gfx: named(next) };
  }
  if (gfx.scale > 1) return { kind: 'scale', gfx: named({ ...gfx, scale: 1 }) };
  const short = Math.min(output.width, output.height), smaller = ['1440', '1080'].find((r) => Number(r) < short * 0.95);
  return smaller ? { kind: 'resolution', gfx: named({ ...gfx, resolution: smaller }) } : null;
}
// Mutu otomatis: nama kartu hanya tebakan awal. Di balik layar muat pertama satu gambar diukur, lalu dipilih anak tangga yang benar-benar muat.
// Anggarannya 11 ms dari 16,7 ms, sebab saat bermain masih ada simulasi, hujan, dan pemandangan yang lebih ramai. Resolusi tidak pernah ikut diturunkan.
const LADDER = [preset('ultra'), preset('balanced'), preset('performance'), lightest()], BUDGET = 11, LAST = 18; // anak tangga terakhir tanpa bayangan, jadi baru dipakai bila memang perlu
const rungOf = (gfx) => LADDER.findIndex((rung) => Object.keys(TABLE.ultra).every((key) => rung[key] === gfx[key]));
export const automatic = (gfx) => rungOf(gfx) >= 0;
export function fitting(gfx, ms) {
  const at = rungOf(gfx), end = LADDER.length - 1; if (at < 0 || at === end || ms <= (at === end - 1 ? LAST : BUDGET)) return gfx;
  return { ...LADDER[Math.min(at + (ms > BUDGET * 2.5 && at < end - 1 ? 2 : 1), end)] };
}
// Ukur lagi bila kartunya berganti atau gambarnya jauh lebih besar daripada saat terakhir diukur.
export const untuned = (tuned, gpu, pixels) => !tuned || tuned.gpu !== gpu || pixels > tuned.pixels * 1.5;

// Peringatan sebelum perangkat kewalahan: 'gpu' bila kartunya terlalu lemah untuk pilihan ini, 'memory' bila perkiraan memorinya terlalu besar, atau ''.
export function risk(gfx, { gpu, bytes, inner, memory = 8 }) {
  const heavy = inner.width * inner.height > ({ none: 1e6, weak: 2.6e6, strong: 9e6 }[gpu]), rich = gfx.ao === 'high' || gfx.post === 'ultra' || gfx.shadow === 'ultra';
  if (gpu === 'none' ? heavy || gfx.shadow !== 'off' || gfx.post !== 'off' : heavy || (gpu === 'weak' && rich)) return 'gpu';
  return bytes > (gpu === 'strong' ? (memory <= 4 ? 1.2 : 2.2) : 0.7) * 2 ** 30 ? 'memory' : '';
}
// 4K asli hanya bila gambar di dalam dan kanvasnya sama-sama memuat 3840 x 2160.
export const native4K = (inner, output) => [inner, output].every(({ width, height }) => Math.max(width, height) >= 3840 && Math.min(width, height) >= 2160);

const UHD = 3840 * 2160, even = (v) => Math.max(2, Math.round(v / 2) * 2);
// Ukuran kanvas. Pilihan tetap mengisi kotak 16:9 setinggi pilihannya, jadi 4K berarti tepat 3840 x 2160 pada layar 16:9.
export function outputSize({ width, height, ratio = 1 }, resolution, { strong = true, limit = 8192, full = false } = {}) {
  const long = Math.max(width, height, 1), short = Math.max(1, Math.min(width, height));
  let k;
  if (resolution === 'auto') { k = full ? ratio : Math.min(ratio, strong ? 2 : 1.5); k *= Math.min(1, Math.sqrt((strong || full ? UHD : UHD / 4) / (long * short * k * k))); }
  else k = Math.min((Number(resolution) * 16) / 9 / long, Number(resolution) / short);
  k = Math.min(k, limit / long);
  return { width: even(width * k), height: even(height * k) };
}
// Ukuran gambar di dalam, sebelum diskalakan ke kanvas: skala pilihan pemain dikali pengatur dinamis.
export function sceneSize(output, scale, factor, limit = 8192) {
  const k = Math.min(scale * factor, limit / Math.max(output.width, output.height), Math.sqrt((UHD * 4) / (output.width * output.height)));
  return { width: even(output.width * k), height: even(output.height * k) };
}
export const fourK = ({ coarse, limit }) => !coarse && limit >= 3840;

// Resolusi dinamis, hanya bila dinyalakan pemain: turun saat frame terlalu lama, naik lagi saat longgar. Setiap kali kenaikan ternyata gagal, jeda sebelum
// mencoba lagi digandakan supaya gambar tidak naik turun. Bila penurunan tidak menolong, penyebabnya prosesor, dan ketajaman dikembalikan.
export function makeGovernor({ target = 1000 / 60, floor = 0.5 } = {}) {
  const WINDOW = 1000, STEP = 0.1;
  let factor, sum, count, clock, raisedAt, easySince, patience, tries, restUntil;
  const set = (value) => { const next = Math.round(Math.min(1, Math.max(floor, value)) * 20) / 20, moved = next !== factor; factor = next; return moved; };
  const api = {
    reset() { factor = 1; sum = count = clock = 0; raisedAt = -1e9; easySince = 0; patience = 6000; tries = []; restUntil = 2500; }, // detik pertama masih memuat, jangan dinilai
    get factor() { return factor; },
    // ms: jarak antarframe. Mengembalikan true bila ukuran gambar harus diganti.
    sample(ms) {
      if (!(ms > 0) || ms > 400) return false; // tab baru dibuka lagi
      clock += ms; if (clock < restUntil) return false;
      sum += ms; count++; if (sum < WINDOW) return false;
      const mean = sum / count; sum = count = 0;
      if (mean > target * 1.16) {
        easySince = clock;
        tries.push({ factor, mean }); if (tries.length > 3) tries.shift();
        const first = tries[0];
        // Dua penurunan berturut-turut tanpa perbaikan berarti kartu grafis bukan penghambatnya.
        if (tries.length === 3 && first.factor - factor >= 0.15 && mean > first.mean * 0.96) { tries = []; restUntil = clock + 45000; return set(first.factor); }
        if (clock - raisedAt < 9000) patience = Math.min(120000, patience * 2);
        return set(Math.min(factor - 0.05, factor * Math.sqrt(target / mean) * 0.98));
      }
      tries = [];
      if (factor < 1 && clock - easySince > patience) { raisedAt = easySince = clock; return set(factor + STEP); }
      return false;
    },
  };
  api.reset();
  return api;
}
