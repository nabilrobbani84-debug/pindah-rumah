// Uji versi web tanpa browser: jalankan setelah Web/build.sh dengan `node Web/test.mjs`.
// Bot memegang slot manusia, jadi seluruh jalur jembatan (input, pegang, jalan bebas, keadaan) ikut teruji.
import assert from 'node:assert/strict';
import { core, K, STEP, Phase, Mode, BODIES, Sound, Levels, Modes, RACE, DAILY, CHALLENGE, ENDLESS, Rules, ROUTES, legCode, legOf, routeOf, coreMode, Medals, Badges, Goals, Weathers, Struck, Cue, WearNames, WearKinds, WEAR_PER_KIND, CHARACTERS, progress } from '../out/web/js/core.js';
import texts from '../out/web/js/strings.js';
import { CHOICES, PRESETS, preset, named, lightest, recommend, gpuClass, outputSize, sceneSize, fourK, makeGovernor, lighter, risk, native4K, fitting, automatic, untuned } from '../out/web/js/quality.js';
import { makeMonitor } from '../out/web/js/monitor.js';
import { defaults, readPrefs, keepRecord, levelOpen, emptyRecord, canPlay, today } from '../out/web/js/prefs.js';
import { makeRecorder, readGhost } from '../out/web/js/ghost.js';
import { makePad } from '../out/web/js/gamepad.js';

let matches = 0;
// Dua dunia pertama diuji penuh; dunia berikutnya lebih sulit, jadi bot cukup sampai dengan rumah yang boleh roboh.
const worlds = Array.from(Levels.keys()); assert.deepEqual(Levels, ['Kampung', 'Lumpur', 'Sungai', 'Gunung', 'Pesisir']);
for (const level of worlds) for (const guard of [false, true]) for (const team of [4, 5, 6, 7, 8]) for (const seed of level < 2 ? [1, 2] : [1]) {
  core.start({ seed, level, team, human: true, guard, difficulty: 0.6 });
  core.autopilot(true);
  let S, everCarried = false;
  for (let i = 0; i < 60 * 500; i++) {
    core.step();
    if (i % 6) continue;
    S = core.view(0, STEP * 6);
    assert(S.every(Number.isFinite), `angka tidak sah pada langkah ${i}`);
    everCarried ||= S[K.MyMode] === Mode.Carrying;
    const key = core.tutorial(); if (key) assert(texts.id[key] && texts.en[key], `teks petunjuk ${key} tidak ada`);
    core.takeCues();
    if (S[K.Phase] === Phase.Finished) break;
  }
  assert.equal(S[K.Phase], Phase.Finished, `level ${level} tim ${team} seed ${seed} tidak sampai`);
  assert.equal(everCarried, !guard);
  assert(core.score().stars >= (level < 2 ? 2 : 1), `bot terampil hanya meraih ${core.score().stars} bintang di level ${level}`);
  assert(S[BODIES] === 1 && S[BODIES + 8 + 3 * 3 + 2] > S[BODIES + 8 + 2], 'kepala harus di atas panggul');
  matches++;
}

// Pemain memimpin lewat input yang sama dengan papan ketik. Bot menunggu, mengikuti, memutar, dan menurunkan.
const yawOf = (S) => { const [w, x, y, z] = S.slice(K.Rot, K.Rot + 4); return Math.atan2(2 * (w * z + x * y), 1 - 2 * (y * y + z * z)); };
for (const team of [4, 5, 8]) {
  core.start({ seed: 3, team, human: true, guard: false, difficulty: 0.35 });
  const run = (seconds, x, y, lift, turn = 0) => { for (let i = 0; i < seconds * 60; i++) { core.input(x, y, lift, false, false, false, turn); core.step(); } const S = core.view(0, STEP); core.takeCues(); return { x: S[K.Pos], y: S[K.Pos + 1], yaw: yawOf(S), state: S[K.Balance], mode: S[K.MyMode], near: S[K.NearGrip], event: S[K.Event] }; };
  let now = run(15, 0, 0, -1), from = now; assert(Math.abs(now.x - 6) < 0.3, `tim ${team} harus menunggu pemainnya`);
  for (let i = 0; i < 40 && now.near < 0; i++) now = run(0.2, 1, 0, -1);
  assert(now.near >= 0 && core.grab(now.near), 'pegangan terdekat bisa dipegang');
  now = run(9, 0, 0, 1); assert(now.state !== 0, `tim ${team} ikut mengangkat`); assert(Math.abs(now.x - from.x) < 0.6, 'diam di tempat sebelum diarahkan');
  from = now; now = run(5, 1, 0, 0); assert(now.x > from.x + 4, `tim ${team} maju`);
  from = now; now = run(5, -1, 0, 0); assert(now.x < from.x - 3.5, `tim ${team} mundur`);
  run(1.5, 0, 0, 0); from = run(0.1, 0, 0, 0); now = run(2.5, 0, 0, 0, 1); assert(now.yaw - from.yaw > 0.5, `tim ${team} memutar ke kanan`);
  from = now; now = run(2.5, 0, 0, 0, -1); assert(now.yaw - from.yaw < -0.5, `tim ${team} memutar ke kiri`);
  now = run(4, 0, 0, -1); assert.equal(now.state, 0, `tim ${team} menurunkan rumah`);
}

// Simpanan peramban dari versi lama atau yang rusak tidak boleh mematikan permainan.
const base = defaults(), none = Object.fromEntries(Levels.map((name) => [name, emptyRecord()])), fresh = { xp: 0, coins: 0, trips: 0, badges: 0, owned: 0, levels: 0, dailies: 0, lastDaily: 0, lastGoal: 0, dailyBest: 0, passed0: 0, passed1: 0, passed2: 0, passed3: 0, passed4: 0, lastRule: 0, bestMeters: 0, bestLegs: 0 }, clean = { ...base, records: none, progress: fresh };
for (const saved of [null, 3, 'x', [], {}, { tier: 9, team: 99, character: 42, unlocked: 7, quality: 5, best: null }, { team: 'x', tier: null, volume: 'keras', look: NaN, lang: 'xx', best: [], records: 4 }, { records: { Kampung: { story: 'x', stars: 9, race: -4, raceTeam: 99 }, Lumpur: [], Asing: {} }, level: 1, mode: 7, sky: 8, flash: 'x' }, { progress: 'x', wear: 4 }, { progress: { xp: -5, coins: 'banyak', badges: null, owned: NaN, lastDaily: -9 }, wear: [9, -1, 'x'] }, { progress: [], wear: [1, 1, 1], character: 9 }]) assert.deepEqual(readPrefs(saved, base), clean);
assert.deepEqual(readPrefs({ lang: 'en', team: 7, tier: 3, unlocked: 2, best: { 1: 9100.4, 2: 1e9, 9: 5 }, name: 'x'.repeat(50), asing: 1 }, base), { ...clean, lang: 'en', team: 7, tier: 2, unlocked: 2, records: { ...none, Kampung: { story: { 1: 9100, 2: 10000 }, stars: 2, race: 0, raceTeam: 0 } }, name: 'x'.repeat(16) }, 'rekor versi lama pindah ke Kampung Halaman');

// Pilihan mutu gambar: simpanan lama dipetakan, isi rusak diabaikan, dan pilihan utuh setelah disimpan dan dibaca.
{
  const ultra = preset('ultra'), read = (gfx) => readPrefs({ gfx }, base).gfx;
  assert.deepEqual(base.gfx, ultra); assert.equal(defaults({ coarse: true }).gfx.preset, 'performance');
  assert.deepEqual(readPrefs({ quality: 0 }, base).gfx, lightest()); assert.deepEqual(readPrefs({ quality: 1 }, base).gfx, preset('performance')); assert.deepEqual(readPrefs({ quality: 2 }, base).gfx, ultra);
  for (const wrong of [null, 4, 'x', [], {}, { scale: 9, texture: 'x', dynamic: 1, preset: 'asing' }, { scale: NaN }]) assert.deepEqual(read(wrong), ultra);
  for (const name of PRESETS) assert.deepEqual(read(JSON.parse(JSON.stringify(preset(name)))), preset(name));
  for (const [key, list] of Object.entries(CHOICES)) for (const value of list) { const gfx = named({ ...ultra, [key]: value }); assert.deepEqual(read(JSON.parse(JSON.stringify(gfx))), gfx); assert.equal(gfx.preset === 'custom', value !== ultra[key] && key !== 'policy', `${key} ${value}`); }
  // Kebijakan: Resolusi Penuh tidak pernah memakai resolusi dinamis, dan simpanan lama yang menyalakannya diam-diam dipadamkan.
  for (const name of PRESETS) assert.equal(preset(name).dynamic, false, name); assert.equal(named({ ...preset('full'), dynamic: true }).dynamic, false); assert.equal(read({ ...ultra, dynamic: true }).dynamic, true);
  { const old = { ...ultra, dynamic: true, preset: 'ultra' }; delete old.policy; assert.deepEqual(read(old), ultra); const old4K = { ...preset('cinematic'), dynamic: true }; delete old4K.policy; const now = read(old4K); assert.equal(now.resolution, '2160'); assert.equal(now.dynamic, false); }
  // Saran: selalu lebih ringan, tidak menyentuh resolusi selama efek masih bisa diringankan, dan akhirnya habis.
  for (const name of PRESETS) { let gfx = preset(name), steps = 0; const kinds = []; for (let step; (step = lighter(gfx, { width: 3840, height: gfx.resolution === '2160' || gfx.resolution === 'auto' ? 2160 : Number(gfx.resolution) })); gfx = step.gfx) { kinds.push(step.kind); if (step.kind === 'effects') for (const key of ['resolution', 'scale', 'policy', 'dynamic']) assert.equal(step.gfx[key], gfx[key], `${name} ${key}`); assert(++steps < 10, name); } assert(kinds.length >= 2 && kinds.at(-1) === 'resolution' && kinds.lastIndexOf('effects') < kinds.indexOf('resolution'), `${name} ${kinds}`); }
  { const inner = { width: 3840, height: 2160 }, small = { width: 1920, height: 1080 }; assert.equal(risk(preset('cinematic'), { gpu: 'weak', bytes: 1.4e9, inner }), 'gpu'); assert.equal(risk(preset('cinematic'), { gpu: 'strong', bytes: 1.5e9, inner }), ''); assert.equal(risk(preset('cinematic'), { gpu: 'strong', bytes: 3e9, inner }), 'memory'); assert.equal(risk(preset('performance'), { gpu: 'weak', bytes: 1.1e8, inner: small }), ''); assert.equal(risk(ultra, { gpu: 'none', bytes: 4e8, inner: small }), 'gpu'); assert.equal(risk(lightest(), { gpu: 'none', bytes: 1e8, inner }), 'gpu'); assert.equal(risk(lightest(), { gpu: 'none', bytes: 1e7, inner: { width: 960, height: 540 } }), ''); assert(native4K(inner, inner) && native4K({ width: 2160, height: 3840 }, inner) && !native4K(small, inner) && !native4K(inner, small)); }
  assert.equal(readPrefs({ hour: 'dusk' }, base).hour, 'dusk'); assert.equal(readPrefs({ hour: 'pagi buta' }, base).hour, 'auto');
  for (const [name, kind] of [['ANGLE (Google, Vulkan 1.3.0 (SwiftShader Device), SwiftShader driver)', 'none'], ['ANGLE (Intel, Intel(R) UHD Graphics 620 Direct3D11)', 'weak'], ['ANGLE (Intel, Intel(R) Iris(R) Xe Graphics Direct3D11)', 'weak'], ['ANGLE (Intel, Intel(R) Arc(TM) A770 Graphics Direct3D11)', 'strong'], ['ANGLE (AMD, AMD Radeon(TM) Graphics Direct3D11)', 'weak'], ['ANGLE (AMD, AMD Radeon RX 7800 XT Direct3D11)', 'strong'], ['ANGLE (NVIDIA, NVIDIA GeForce RTX 4070 Direct3D11)', 'strong'], ['ANGLE (Apple, ANGLE Metal Renderer: Apple M2)', 'strong'], ['Adreno (TM) 730', 'weak'], ['Mali-G78', 'weak'], ['', 'strong']]) assert.equal(gpuClass(name), kind, name);
  assert.equal(gpuClass('Apple GPU', true), 'weak'); assert.equal(recommend('none').shadow, 'off'); assert.equal(recommend('weak').preset, 'performance'); assert.equal(recommend('strong').preset, 'ultra');
  // Mutu otomatis: turun sampai muat, tidak pernah naik, tidak menyentuh resolusi, dan tidak mengubah pilihan pemain sendiri.
  { const speed = (power) => (gfx) => power * ({ ultra: 1, balanced: 0.8, performance: 0.45, custom: 0.15 }[gfx.preset]), settle = (gfx, cost) => { for (let i = 0; i < 6; i++) { const next = fitting(gfx, cost(gfx)); if (next === gfx) return gfx; assert.equal(next.resolution, gfx.resolution); assert.equal(next.scale, gfx.scale); assert.equal(next.policy, gfx.policy); gfx = next; } assert.fail('tidak berhenti'); };
    for (const [power, name] of [[4, 'ultra'], [11, 'ultra'], [13, 'balanced'], [24, 'performance'], [39, 'performance'], [90, 'custom'], [2000, 'custom']]) assert.equal(settle(preset('ultra'), speed(power)).preset, name, `${power} ms`);
    assert.deepEqual(settle(preset('ultra'), speed(2000)), lightest()); assert.equal(settle(preset('performance'), speed(4)).preset, 'performance');
    for (const mine of [preset('cinematic'), preset('full'), named({ ...ultra, texture: 'low' })]) { assert.equal(fitting(mine, 500), mine); assert(!automatic(mine)); }
    assert(untuned(null, 'A', 1) && untuned({ gpu: 'A', pixels: 100 }, 'B', 100) && untuned({ gpu: 'A', pixels: 100 }, 'A', 200) && !untuned({ gpu: 'A', pixels: 100 }, 'A', 120)); }
  // Simpanan lama: pilihan otomatis diukur ulang, pilihan pemain dibiarkan.
  for (const [saved, picked] of [[{}, false], [{ gfx: ultra }, false], [{ gfx: preset('performance') }, false], [{ gfx: preset('cinematic') }, true], [{ gfx: preset('full') }, true], [{ quality: 0 }, true], [{ gfx: ultra, picked: true }, true], [{ gfx: preset('balanced'), picked: false }, false]]) assert.equal(readPrefs(saved, base).picked, picked, JSON.stringify(saved));
  assert.deepEqual(readPrefs({ tuned: { gpu: 'A', pixels: 5 } }, base).tuned, { gpu: 'A', pixels: 5 }); for (const bad of [5, { gpu: 5, pixels: 5 }, { gpu: 'A', pixels: -1 }, { gpu: 'A' }]) assert.equal(readPrefs({ tuned: bad }, base).tuned, null);
  assert(fourK({ coarse: false, limit: 16384 }) && !fourK({ coarse: true, limit: 16384 }) && !fourK({ coarse: false, limit: 2048 }));
}
// Ukuran gambar: 4K berarti tepat 3840 x 2160 di layar 16:9, dan tidak pernah melewati batas kartu grafis.
{
  const wide = { width: 1920, height: 1080, ratio: 1 }, size = (w, h) => ({ width: w, height: h });
  assert.deepEqual(outputSize(wide, '2160'), size(3840, 2160)); assert.deepEqual(outputSize(wide, '1440'), size(2560, 1440)); assert.deepEqual(outputSize(wide, '1080'), size(1920, 1080)); assert.deepEqual(outputSize(wide, 'auto'), size(1920, 1080));
  assert.deepEqual(outputSize({ ...wide, ratio: 2 }, 'auto', { strong: false }), size(1920, 1080)); assert.deepEqual(outputSize({ ...wide, ratio: 2 }, 'auto', { strong: false, full: true }), size(3840, 2160), 'Resolusi Penuh memakai semua piksel layar');
  assert.deepEqual(outputSize({ ...wide, ratio: 2 }, 'auto'), size(3840, 2160)); assert.deepEqual(outputSize({ width: 1080, height: 1920 }, '2160'), size(2160, 3840)); assert.deepEqual(outputSize({ width: 3440, height: 1440 }, '2160').width, 3840);
  for (const strong of [true, false]) for (const resolution of CHOICES.resolution) for (const [w, h, ratio] of [[1920, 1080, 1], [412, 915, 2.6], [3840, 2160, 1.5], [1024, 1366, 2], [320, 200, 3]]) {
    const out = outputSize({ width: w, height: h, ratio }, resolution, { strong, limit: 4096 }); assert(Math.max(out.width, out.height) <= 4096 && out.width % 2 === 0 && out.height % 2 === 0, `${resolution} ${w}x${h}`); assert(Math.abs(out.width / out.height / (w / h) - 1) < 0.02, 'perbandingan sisi tetap'); if (resolution === 'auto') assert(out.width * out.height <= 3840 * 2160 * (strong ? 1 : 0.25) * 1.01);
    for (const scale of [0.5, 1, 2]) { const inner = sceneSize(out, scale, 0.5, 4096); assert(Math.max(inner.width, inner.height) <= 4096); }
  }
  assert.deepEqual(sceneSize(size(1920, 1080), 2, 1, 16384), size(3840, 2160)); assert.deepEqual(sceneSize(size(3840, 2160), 0.5, 1), size(1920, 1080));
}
// Pemantau kinerja: lonjakan, penghambat, perangkat kewalahan, dan kebocoran.
{
  const run = (monitor, seconds, ms, cpu, gpu = 0) => { for (let t = 0; t < seconds * 1000; t += ms) monitor.frame(ms, cpu, gpu, 50, false); };
  let m = makeMonitor(); run(m, 20, 16.7, 5); assert(!m.struggling && m.easy && m.bottleneck === '' && m.spikes === 0); assert.equal(Math.round(m.read().fps), 60);
  assert.equal(m.frame(120, 4, 0, 51, false), 'shader'); run(m, 2, 16.7, 5); assert.equal(m.frame(90, 70, 0, 50, false), 'script'); run(m, 2, 16.7, 5); assert.equal(m.frame(90, 4, 0, 50, true), 'loading'); run(m, 2, 16.7, 5); assert.equal(m.frame(90, 4, 0, 50, false), 'graphics'); assert.equal(m.spikes, 4); assert(!m.struggling, 'lonjakan sesaat bukan alasan memberi saran'); assert(m.read().worst >= 89);
  m = makeMonitor(); run(m, 5, 33, 6); assert(m.strained && !m.struggling); run(m, 5, 33, 6); assert(m.struggling); assert.equal(m.bottleneck, 'gpu'); run(m, 12, 16.7, 6); assert(!m.struggling && m.easy);
  m = makeMonitor(); run(m, 12, 40, 34); assert.equal(m.bottleneck, 'cpu'); m = makeMonitor(); run(m, 12, 33.3, 4, 6); assert.equal(m.bottleneck, 'limit', 'layar 30 Hz bukan salah kartu grafis'); m.settle(); assert(!m.struggling);
  m = makeMonitor(); for (const ms of [NaN, -4, 0, 5000, Infinity]) assert.equal(m.frame(ms, 1, 0, 1, false), ''); m = makeMonitor(); for (let i = 0; i < 30; i++) { m.frame(200, 3, 0, 9, true); } assert(!m.struggling, 'menyiapkan level tidak dinilai');
  m = makeMonitor(); for (let i = 0; i < 60; i++) m.heap(1e8 + (i % 6) * 2e7, 5000); assert.equal(m.leak, ''); for (let i = 0; i < 60; i++) m.heap(1e8 + i * 4e6, 5000); assert.equal(m.leak, 'ram');
  m = makeMonitor(); for (const n of [500, 520, 505, 510]) m.level(2, n); assert.equal(m.leak, ''); m.level(2, 600); assert.equal(m.leak, ''); m.level(2, 700); assert.equal(m.leak, 'vram');
}
// Resolusi dinamis: turun secukupnya di kartu lambat, tetap di tempat sesudahnya, dan tidak mengaburkan gambar bila penghambatnya prosesor.
{
  const drive = (cost, seconds) => { const governor = makeGovernor(), path = []; let moves = 0; for (let ms = 0; ms < seconds * 1000;) { const frame = Math.max(16.7, cost(governor.factor, ms)); ms += frame; if (governor.sample(frame)) moves++; path.push(governor.factor); } return { last: path.at(-1), low: Math.min(...path), moves, mean: path.slice(-600).reduce((a, b) => a + b, 0) / Math.min(600, path.length) }; };
  assert.equal(drive(() => 9, 60).moves, 0, 'perangkat kuat tidak pernah turun');
  const slow = drive((f) => 4 + 28 * f * f, 180); assert(slow.last >= 0.5 && slow.last <= 0.75, `kartu lambat berhenti di ${slow.last}`); assert(slow.moves <= 16, `tidak naik turun terus, ${slow.moves} kali`);
  assert.equal(drive(() => 34, 40).last, 1, 'terhambat prosesor: ketajaman dikembalikan');
  const brief = drive((f, ms) => (ms < 20000 ? 4 + 26 * f * f : 5), 90); assert(brief.low < 0.85 && brief.last === 1, 'naik lagi setelah beban hilang');
  const odd = makeGovernor(); for (const ms of [NaN, -4, 0, 5000, Infinity]) assert.equal(odd.sample(ms), false);
}

// Level terkunci tidak bisa dipilih lewat simpanan, dan dua bintang membuka level berikutnya.
assert.equal(readPrefs({ level: 1 }, base).level, 0); assert.equal(readPrefs({ level: 1, records: { Kampung: { stars: 2 } } }, base).level, 1);
{
  const records = readPrefs(null, base).records, race = (total) => ({ race: { total } }), story = (total, stars) => ({ total, stars });
  assert(!levelOpen(records, 1)); assert.deepEqual(keepRecord(records, { level: 0, mode: 0, tier: 1, team: 5, score: story(3000, 1) }), { before: 0, fresh: true }); assert(!levelOpen(records, 1));
  keepRecord(records, { level: 0, mode: 0, tier: 1, team: 5, score: story(5000, 2) }); assert(levelOpen(records, 1)); assert.deepEqual(keepRecord(records, { level: 0, mode: 0, tier: 1, team: 5, score: story(4000, 1) }), { before: 5000, fresh: false }); assert.equal(records.Kampung.stars, 2);
  assert.deepEqual(keepRecord(records, { level: 1, mode: 1, tier: 3, team: 6, score: race(200) }), { before: 0, fresh: true }); assert.deepEqual(keepRecord(records, { level: 1, mode: 1, tier: 1, team: 4, score: race(210) }), { before: 200, fresh: false }); assert.deepEqual(records.Lumpur, { story: {}, stars: 0, race: 200, raceTeam: 6 }); assert(!levelOpen(records, 2)); keepRecord(records, { level: 1, mode: 0, tier: 1, team: 5, score: story(5000, 2) }); assert(levelOpen(records, 2) && !levelOpen(records, 3)); records.Lumpur = { story: {}, stars: 0, race: 200, raceTeam: 6 };
  assert.deepEqual(readPrefs(JSON.parse(JSON.stringify({ records })), base).records, records, 'rekor utuh setelah disimpan dan dibaca');
}
assert.equal(readPrefs({ sky: 4 }, base).sky, 4); assert.equal(readPrefs({ sky: 2.5 }, base).sky, -1);
for (const key of [...Modes.flat(), ...Rules.slice(1).flat(), ...Weathers.flat(), ...Struck, ...Medals.slice(1), ...Badges.flat(), ...Goals, ...WearNames.flat(), ...Array.from({ length: CHARACTERS }, (_, i) => `Character.${i}`), ...Levels.map((name) => `Level.${name}`)]) assert(texts.id[key] && texts.en[key], key);

// Kemajuan: hadiah dari pertandingan sungguhan, belanja, tokoh terkunci, dan simpanan yang selamat setelah dibaca ulang.
{
  const day = 20815, daily = progress.daily(day); assert.deepEqual(progress.daily(day), daily); assert.equal(daily.day, day); assert(daily.level < Levels.length && daily.goal < Goals.length && daily.seed > 0 && daily.tier === 2);
  assert.notDeepEqual({ ...progress.daily(day + 1), day }, daily, 'besok berbeda'); assert.equal(today(new Date(2026, 11, 28, 23, 59)), today(new Date(2026, 11, 28, 0, 1)), 'satu tanggal, satu tantangan'); assert.equal(today(new Date(2026, 11, 29)), today(new Date(2026, 11, 28)) + 1);
  core.start({ seed: daily.seed, level: daily.level, team: 5, human: true, guard: false, difficulty: 0.6 }); core.autopilot(true); let S; do { core.step(); S = core.view(0, STEP); core.takeCues(); } while (S[K.Phase] !== Phase.Finished);
  const trip = core.trip(S[K.Human], { tier: 2, people: 1, day }), score = core.score(); assert.equal(trip.stars, score.stars); assert.equal(trip.level, daily.level); assert.equal(trip.day, day);
  const first = progress.collect({}, trip, day), again = progress.collect(first.after, trip, day);
  assert(first.gain.dailyFirst === 1 && again.gain.dailyFirst === 0 && again.gain.goalFirst === 0, 'hadiah harian sekali saja'); assert(first.gain.xp > again.gain.xp && again.gain.xp >= 100); assert(first.after.badges & 1, 'pindahan pertama'); assert.equal(again.gain.badges, 0);
  assert.equal(first.after.coins, first.gain.coins); assert.equal(first.after.xp, first.gain.xp); assert.equal(first.after.lastDaily, day);

  // Yang dikenakan hanya bisa dibeli dengan koin yang dimiliki, dan tidak bisa dipakai lewat simpanan bila belum dibeli.
  const rich = progress.repair({ xp: 400, coins: 100 }, day); assert.equal(progress.buy(rich, 5, day), null, 'koin kurang'); const bought = progress.buy(rich, 1, day); assert.equal(bought.coins, 100 - progress.price(1)); assert(progress.owns(bought, 1) && !progress.owns(rich, 1)); assert.equal(progress.buy(bought, 1, day), null, 'tidak dibeli dua kali'); assert.equal(progress.buy(rich, 99, day), null);
  for (let kind = 0; kind < WearKinds.length; kind++) for (let i = 0; i < WEAR_PER_KIND; i++) assert.equal(progress.price(kind * WEAR_PER_KIND + i) === 0, i === 0, 'hanya bawaan yang gratis');
  const back = readPrefs(JSON.parse(JSON.stringify({ progress: bought, wear: [1, 1, 5], character: 8 })), base, day); assert.deepEqual(back.progress, bought); assert.deepEqual(back.wear, [1, 0, 0]); assert.equal(back.character, 8, 'tingkat 3 membuka tokoh kesembilan');
  assert.equal(readPrefs({ progress: bought, character: 9 }, base, day).character, 0); assert(canPlay(fresh, 7) && !canPlay(fresh, 8));
  assert.equal(progress.repair({ lastDaily: 1e12 }, day).lastDaily, day + 1, 'jam yang sempat maju tidak mengunci tantangan harian selamanya');
  let level = 1; for (let i = 0; i < CHARACTERS; i++) { assert(progress.unlockLevel(i) >= level, 'tokoh terbuka berurutan'); level = progress.unlockLevel(i); } for (let n = 1; n < 30; n++) { assert.equal(progress.levelFor(progress.levelXp(n)), n); assert.equal(progress.levelFor(progress.levelXp(n + 1) - 1), n); }
}

// Cuaca pilihan pemain dipakai sepanjang jalan; tanpa pilihan cuacanya berganti dan selalu diumumkan dulu.
for (let sky = -1; sky < Weathers.length; sky++) {
  const level = (sky + 1) % Levels.length, look = core.weather(Math.max(0, sky)); assert(look.cloud >= 0 && look.rain <= 1 && look.lightning === (sky === 4)); core.start({ seed: 11, level, sky, team: 6, human: true, guard: false, difficulty: 0.6 }); core.autopilot(true);
  const seen = new Set(), told = [], aimed = []; let bolts = 0;
  for (let i = 0; i < 60 * 150; i++) { core.step(); if (i % 6) continue; const S = core.view(0, STEP * 6); seen.add(S[K.Sky]); if (S[K.Fall] >= 0) assert(S[K.FallLeft] > 0 && Math.hypot(S[K.FallPos] - S[K.Pos], S[K.FallPos + 1] - S[K.Pos + 1]) < 30);
    for (const cue of core.takeCues()) { if (cue.type === Cue.WeatherComing) told.push(cue.a); if (cue.type === Cue.WeatherTurned) assert.equal(cue.a, told.at(-1), 'cuaca berganti tanpa pemberitahuan'); if (cue.type === Cue.HazardAimed) aimed.push(cue.a); if (cue.type === Cue.HazardLanded) { assert.equal(aimed.shift(), cue.a, 'bahaya jatuh tanpa tanda'); if (cue.a === 0) bolts++; } } if (S[K.Phase] === Phase.Finished) break; }
  if (sky >= 0) assert.deepEqual([...seen], [sky]); else assert(seen.size > 1, 'cuaca berganti'); if (sky === 4) assert(bolts > 2, `hanya ${bolts} petir`); else if (sky >= 0) assert.equal(bolts, 0);
}

// Kehalusan: gambar tertinggal paling lama satu langkah, dan pada laju layar apa pun rumah maju merata tanpa sentakan antarframe.
for (const hz of [30, 60, 75, 90, 120, 144]) {
  core.start({ seed: 3, level: 0, sky: 0, team: 6, human: false, guard: false, difficulty: 0.6 }); for (let i = 0; i < 60 * 25; i++) core.step();
  let spare = 0, was = null, worst = 0, sum = 0, n = 0; const steps = [];
  for (let i = 0; i < hz * 4; i++) { spare += 1 / hz + (i % 2 ? 0.0004 : -0.0004); while (spare >= STEP) { spare -= STEP; core.step(); } const x = core.view(spare, 1 / hz)[K.Pos]; if (was !== null) steps.push(x - was); was = x; }
  for (let i = 1; i < steps.length; i++) { worst = Math.max(worst, Math.abs(steps[i] - steps[i - 1])); sum += Math.abs(steps[i]); n++; }
  assert(sum / n > 0 && worst < 0.02, `${hz} Hz: sentakan ${worst.toFixed(4)} m, rata-rata ${(sum / n).toFixed(4)} m`);
}

// Berlari tanpa henti merobohkan rumah; tim membangunnya lagi dan perjalanan berlanjut.
{
  core.start({ seed: 6, level: 4, sky: 0, team: 6, human: true, guard: false, difficulty: 0.6 }); core.autopilot(true); let S = core.view(0, STEP), warned = 0, fell = 0, ruin = 0; const heard = new Set();
  for (let i = 0; i < 60 * 300 && !fell; i++) { const x = S[K.Pos], dy = core.path(x + 4) - S[K.Pos + 1], l = Math.hypot(4, dy); core.autopilot(S[K.MyMode] !== Mode.Carrying || x < 8); core.input(4 / l, dy / l, 0); core.step(); S = core.view(0, STEP); if (S[K.Topple] > 0.3 && !warned) warned = i; if (S[K.Phase] === Phase.Broken) fell = i; else if (S[K.Topple] === 0) warned = 0; for (const cue of core.takeCues()) heard.add(cue.type); }
  assert(fell && warned && fell - warned > 45, `peringatan ${fell - warned} langkah sebelum roboh`); assert(heard.has(Cue.HouseCollapsed)); core.autopilot(true);
  for (let i = 0; i < 60 * 40 && S[K.Phase] === Phase.Broken; i++) { core.step(); S = core.view(0, STEP); ruin = Math.max(ruin, S[K.Ruin]); } assert.equal(S[K.Phase], Phase.Carrying); assert(ruin > 0.99 && S[K.Ruin] === 0); const at = S[K.Pos];
  for (let i = 0; i < 60 * 30; i++) core.step(); assert(core.view(0, STEP)[K.Pos] > at + 5, 'perjalanan berlanjut setelah dibangun');
}

// Mode Tantangan: satu aturan per perjalanan, lulus dengan dua bintang, dan aturan hari ini berhadiah sekali.
{
  const day = 20815, today_ = progress.ruleOf(day), known = new Set(); for (let d = day; d < day + Rules.length - 1; d++) { const rule = progress.ruleOf(d); assert(rule >= 1 && rule < Rules.length); known.add(rule); }
  assert.equal(coreMode(CHALLENGE), 2); assert.equal(coreMode(ENDLESS), 3); assert.equal(coreMode(DAILY), 0); assert.equal(coreMode(RACE), 1); assert(known.size > 4, 'aturan harian berganti');
  const go = (rule, level) => { core.start({ seed: 5, level, mode: CHALLENGE, rule, team: 5, human: true, guard: false, difficulty: 0.6 }); core.autopilot(true); let S, wet = 0, n = 0; do { core.step(); if (++n % 6 === 0) core.takeCues(); S = core.view(0, STEP); if (S[K.Sky] === 3) wet++; const key = n % 30 ? null : core.tutorial(); if (key) assert(texts.id[key] && texts.en[key], key); } while (S[K.Phase] !== Phase.Finished && n < 60 * 500); assert.equal(S[K.Phase], Phase.Finished, `aturan ${rule}`); return { S, n, wet, trip: core.trip(S[K.Human], { tier: 2, people: 1, day }) }; };
  let saved = {};
  for (let rule = 1; rule < Rules.length; rule++) {
    const level = rule % Levels.length, { S, n, wet, trip } = go(rule, level); assert.equal(trip.mode, 2); assert.equal(trip.rule, rule); assert.equal(trip.level, level); assert.equal(S[K.Failed], 0); if (rule === 1) assert.equal(wet, n, 'hujan deras sepanjang jalan');
    const { after, gain } = progress.collect(saved, trip, day); assert.equal(gain.rulePassed, trip.stars >= 2 ? 1 : 0); assert.equal(gain.ruleFirst, gain.rulePassed); assert.equal(gain.ruleToday, rule === today_ ? gain.rulePassed : 0); assert.equal(progress.passed(after, level, rule), !!gain.rulePassed); assert.equal(progress.passed(after, (level + 1) % 5, rule), false); saved = after;
    const again = progress.collect(after, trip, day); assert.equal(again.gain.ruleFirst + again.gain.ruleToday, 0, 'hadiah aturan sekali saja');
  }
  assert.equal(readPrefs({ rule: 0 }, base).rule, 1); assert.equal(readPrefs({ rule: 99 }, base).rule, 1); assert.equal(readPrefs({ rule: 8 }, base).rule, 8);
}

// Mode Tanpa Akhir: kode yang sama memberi jalan yang sama, etape berganti tanpa mengubah kode, dan kegagalan tercatat jaraknya.
{
  assert.equal(legOf(legCode(137, 4)), 4); assert.equal(routeOf(legCode(137, 4)), 137); assert.equal(legOf(3), -1); assert.equal(routeOf(3), -1); assert.equal(legOf(legCode(ROUTES - 1, 500)), 127); assert.equal(routeOf(legCode(ROUTES - 1, 500)), ROUTES - 1);
  const route = progress.routeOf(20815); assert(route >= 0 && route < ROUTES); assert.notEqual(route, progress.routeOf(20816)); for (const [saved, right] of [[-1, -1], [9999, 9999], [10000, -1], ['x', -1], [2.5, -1]]) assert.equal(readPrefs({ route: saved }, base).route, right);
  const seenLooks = new Set(), map = (place) => { core.draft(place); const text = JSON.stringify([core.look(place), core.shape(), core.obstacles(), core.features()]); return text; };
  for (let leg = 0; leg < 5; leg++) { const one = map(legCode(42, leg)), other = map(legCode(43, leg)); assert.equal(map(legCode(42, leg)), one, 'jalan yang sama'); assert.notEqual(one, other); seenLooks.add(core.look(legCode(42, leg))); } assert.equal(seenLooks.size, 5, 'lima etape pertama memakai lima alam');
  const travel = (seed) => {
    core.start({ seed, level: legCode(42, 0), mode: ENDLESS, team: 6, human: true, guard: false, difficulty: 0.3 }); core.autopilot(true); let S = core.view(0, STEP), far = 0, began = 0, shown = S[K.Place]; const legs = [];
    assert.equal(S[K.Place], legCode(42, 0)); let failed = 0, rests = 0;
    for (let i = 0; i < 60 * 1800 && S[K.Phase] !== Phase.Finished; i++) {
      core.step(); S = core.view(0, STEP); assert(S[K.Meters] >= far - 1e-9, 'jarak tidak pernah berkurang'); far = S[K.Meters]; if (S[K.Phase] === Phase.Rest) { rests++; assert(S[K.Rest] >= 0 && S[K.Rest] <= 5); }
      for (const cue of core.takeCues()) { if (cue.type === Cue.LegBegan) began = cue.a; if (cue.type === Cue.PhaseChanged && cue.a === Phase.Finished) failed = cue.b; }
      if (S[K.Place] !== shown) { shown = S[K.Place]; core.showLevel(shown); assert.equal(legOf(shown), began, 'etape diumumkan lebih dulu'); assert(Math.abs(S[K.Pos] - 6) < 1, 'rumah mulai di awal etape'); legs.push(JSON.stringify([core.look(shown), core.shape()])); }
      if (legs.length === 3) { const x = S[K.Pos], dy = core.path(x + 4) - S[K.Pos + 1], l = Math.hypot(4, dy); core.autopilot(S[K.MyMode] !== Mode.Carrying); core.input(4 / l, dy / l, 0); } // lalu tergesa sampai habis
    }
    assert.equal(S[K.Phase], Phase.Finished, 'perjalanan berakhir'); assert.equal(S[K.Failed], 1); assert.equal(failed, 1); assert(rests > 60); const trip = core.trip(S[K.Human], { tier: 1, people: 1, day: 0 }); assert.equal(trip.mode, 3); assert.equal(trip.legs, legOf(S[K.Place])); assert.equal(trip.meters, Math.floor(far)); assert.equal(core.score().stars, 0); return { legs, trip };
  };
  const one = travel(1), two = travel(2), same = Math.min(one.legs.length, two.legs.length); assert(same >= 3); assert.deepEqual(one.legs.slice(0, same), two.legs.slice(0, same), 'kode yang sama, jalan yang sama');
  const first = progress.collect({}, one.trip, 20815); assert.equal(first.gain.newBest, 1); assert.equal(first.after.bestMeters, one.trip.meters); assert.equal(first.after.bestLegs, one.trip.legs); assert.equal(progress.collect(first.after, one.trip, 20815).gain.newBest, 0);
}

// Balap Waktu: hasil dan jejak rumahnya sama setiap kali diulang, dan bayangan mengikuti jejak itu.
const kept = new Map(); globalThis.localStorage = { getItem: (k) => kept.get(k) ?? null, setItem: (k, v) => kept.set(k, v) };
for (const level of worlds) {
  const go = () => { core.start({ seed: 7, level, mode: 1, team: 5, human: true, guard: false, difficulty: 0.6 }); core.autopilot(true); const recorder = makeRecorder(), trail = []; let S; do { core.step(); S = core.view(0, STEP); assert.equal(S[K.Event], 0, 'tanpa kejadian acak'); if (S[K.Phase] !== Phase.Finished) { recorder.add(S); trail.push([S[K.Time], S[K.Pos], S[K.Pos + 1], yawOf(S)]); } if (core.clock % 1 < STEP) core.takeCues(); } while (S[K.Phase] !== Phase.Finished && S[K.Time] < 500); recorder.save(`uji${level}`); return { trail, race: core.score().race, text: kept.get(`pindah-rumah-bayangan-uji${level}`) }; };
  const one = go(), two = go(), ghost = readGhost(one.text); assert.deepEqual(one.race, two.race); assert.equal(one.text, two.text); assert(one.text.length < 14000, `ukuran bayangan ${one.text.length}`);
  const sum = one.race.items + one.race.grandma + one.race.house, total = one.trail.at(-1)[0]; assert(one.race.total >= total - 0.1 && Math.abs(one.race.total - total - sum) < 0.1, `waktu akhir ${one.race.total} = ${total} + ${sum}`);
  let far = 0, late = 0; for (const [time, x, y, yaw] of one.trail) { const p = ghost.pose(time); far = Math.max(far, Math.hypot(p.x - x, p.y - y)); assert(Math.abs(Math.atan2(Math.sin(p.yaw - yaw), Math.cos(p.yaw - yaw))) < 0.1); if (time > 20) late = Math.max(late, ghost.timeAt(x) - time); }
  assert(far < 0.4, `bayangan meleset ${far} m`); assert(late < 0.6, `selisih waktu ${late} dtk`);
}
for (const text of [null, '', '%%%', 'AAAA', btoa('x'.repeat(15)), btoa('x'.repeat(8 * 2401))]) assert.equal(readGhost(text), null);

// Gamepad tiruan: tombol menjadi kode papan ketik, dan yang ditekan di menu tidak terbawa ke permainan.
{
  let source = null; Object.defineProperty(globalThis, 'navigator', { value: { getGamepads: () => [null, source] }, configurable: true });
  const pad = makePad(), device = (down = [], axes = [0, 0, 0, 0], id = 'Xbox Wireless Controller') => ({ id, connected: true, axes, buttons: Array.from({ length: 17 }, (_, i) => ({ pressed: down.includes(i), value: down.includes(i) ? 1 : 0 })) });
  assert.equal(pad.poll(false, 0.016).lost, false); assert(!pad.connected);
  source = device([], [0.1, -0.1, 0, 0]); pad.poll(false, 0.016); assert(pad.connected && !pad.active && pad.x === 0, 'gerak kecil tongkat diabaikan');
  source = device([0, 7], [0, -1, 0.6, 0]); let now = pad.poll(false, 0.016); assert.deepEqual(now.pressed, ['Space', 'ShiftLeft']); assert(pad.held.has('Space') && pad.held.has('ShiftLeft') && pad.y === -1 && pad.lookX > 0.4);
  now = pad.poll(false, 0.016); assert.deepEqual(now.pressed, [], 'ditahan bukan ditekan ulang'); assert(pad.held.has('Space'));
  source = device([0]); now = pad.poll(true, 0.016); source = device(); pad.poll(true, 0.016); source = device([0]); now = pad.poll(true, 0.016); assert(now.confirm); now = pad.poll(false, 0.016); assert(!pad.held.has('Space') && now.pressed.length === 0, 'tombol dari menu tidak terbawa'); source = device(); pad.poll(false, 0.016); source = device([0]); pad.poll(false, 0.016); assert(pad.held.has('Space'));
  source = device([], [0, 1, 0, 0]); assert.deepEqual(pad.poll(true, 0.016).way, [0, 1]); assert.equal(pad.poll(true, 0.016).way, null); assert.deepEqual(pad.poll(true, 0.4).way, [0, 1], 'berulang bila ditahan');
  assert.equal(pad.label('Spasi'), 'A'); assert.equal(pad.label('Shift'), 'RT'); source = device([], [0, 0, 0, 0], 'DualSense (Vendor: 054c)'); pad.poll(true, 0.016); assert.equal(pad.label('E'), '□');
  source = device([], [NaN, undefined]); pad.poll(false, 0.016); assert(pad.x === 0 && pad.y === 0 && pad.lookX === 0); source = null; assert(pad.poll(false, 0.016).lost);
  Object.defineProperty(globalThis, 'navigator', { value: { getGamepads: () => { throw new Error('dilarang'); } }, configurable: true }); assert(!pad.poll(false, 0.016).lost);
}

const state = core.view(0, STEP), before = state[K.Pos];
for (const id of Object.values(Sound)) for (let variant = 0; variant < 3; variant++) {
  const data = core.sound(id, variant);
  assert(data.length > 200 && data.every((v) => Math.abs(v) <= 1) && data.some((v) => Math.abs(v) > 0.01), `suara ${id}`);
}
const bed = core.ambient(16384, { wind: 0.4, rain: 0.5, river: 0.5, birds: 1 });
assert(bed.some((v) => v !== 0) && bed.every((v) => Math.abs(v) <= 1), 'latar suara');
// Pemutar musik dengan jam tiruan: tiap nada dijadwalkan tepat sekali, tidak pernah di masa lalu, dan lagu berlanjut setelah jeda atau penutup.
{
  const { makeMusic } = await import('../out/web/js/music.js'), starts = []; let stopped = 0;
  const param = () => ({ value: 0, setTargetAtTime() {}, cancelScheduledValues() {} }), node = (more = {}) => ({ connect: (to) => to, disconnect() {}, gain: param(), ...more });
  globalThis.StereoPannerNode = class { connect(to) { return to; } };
  const context = { currentTime: 0, createGain: () => node(), createBiquadFilter: () => node({ frequency: param() }), createDelay: () => node({ delayTime: param() }), createBuffer: (_, length) => ({ length, copyToChannel(data) { assert(data.length === length && data.every((v) => Math.abs(v) <= 0.86)); } }),
    createBufferSource: () => node({ start(at) { assert(at >= context.currentTime && at < context.currentTime + 6); starts.push(at); }, stop() { stopped++; } }) };
  const music = makeMusic(context, node()), run = (seconds, step = 1 / 60) => { const from = starts.length; for (let t = 0; t < seconds; t += step) { context.currentTime += step; music.update(); } return starts.length - from; };
  assert.equal(run(3), 0, 'volume musik nol berarti tidak ada nada'); music.setVolume(0.5); Object.assign(music.mood, { theme: 2, energy: 0.7 });
  const smooth = run(20); assert(smooth > 80 && smooth < 400, `nada dalam 20 detik: ${smooth}`); assert(music.bank.size >= core.music.palette(2).length, 'semua bunyi lagu disiapkan');
  const choppy = run(20, 0.3); assert(Math.abs(choppy - smooth) < smooth * 0.25, 'frame lambat tidak membuat lagu bolong'); assert.equal(new Set(starts).size, starts.length, 'tidak ada nada kembar');
  context.currentTime += 60; const after = run(1); assert(after > 0 && after < 40, 'setelah tab disembunyikan lagu berlanjut, tidak diborong'); music.ending(true); assert(stopped > 0 || after < 5); assert.equal(run(4), 0, 'tenang selama penutup'); assert(run(6) > 20, 'lagu mulai lagi');
  music.mood.theme = 4; run(3); assert(music.bank.size <= core.music.palette(4).length + 12, 'bunyi lagu lama dilepas');
}
assert.equal(state[K.Pos], before, 'keadaan harus tetap utuh saat memori wasm tumbuh');
assert.deepEqual(Object.keys(texts.id).sort(), Object.keys(texts.en).sort());
console.log(`Versi web lolos: ${matches} pertandingan, ${Object.keys(Sound).length} suara, ${Object.keys(texts.id).length} teks.`);
