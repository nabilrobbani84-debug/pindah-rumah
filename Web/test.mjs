// Uji versi web tanpa browser: jalankan setelah Web/build.sh dengan `node Web/test.mjs`.
// Bot memegang slot manusia, jadi seluruh jalur jembatan (input, pegang, jalan bebas, keadaan) ikut teruji.
import assert from 'node:assert/strict';
import { core, K, STEP, Phase, Mode, BODIES, Sound, Levels, Modes, Medals } from '../out/web/js/core.js';
import texts from '../out/web/js/strings.js';
import { defaults, readPrefs, keepRecord, levelOpen, emptyRecord } from '../out/web/js/prefs.js';
import { makeRecorder, readGhost } from '../out/web/js/ghost.js';
import { makePad } from '../out/web/js/gamepad.js';

let matches = 0;
for (const level of [0, 1]) for (const guard of [false, true]) for (const team of [4, 5, 6, 7, 8]) for (const seed of [1, 2]) {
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
  assert(core.score().stars >= 2, 'bot terampil harus meraih dua bintang');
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
const base = defaults(), none = { Kampung: emptyRecord(), Lumpur: emptyRecord() }, clean = { ...base, records: none };
for (const saved of [null, 3, 'x', [], {}, { tier: 9, team: 99, character: 42, unlocked: 7, quality: 5, best: null }, { team: 'x', tier: null, volume: 'keras', look: NaN, lang: 'xx', best: [], records: 4 }, { records: { Kampung: { story: 'x', stars: 9, race: -4, raceTeam: 99 }, Lumpur: [], Asing: {} }, level: 1, mode: 7 }]) assert.deepEqual(readPrefs(saved, base), clean);
assert.deepEqual(readPrefs({ lang: 'en', team: 7, tier: 3, unlocked: 2, best: { 1: 9100.4, 2: 1e9, 9: 5 }, name: 'x'.repeat(50), asing: 1 }, base), { ...base, lang: 'en', team: 7, tier: 2, unlocked: 2, records: { ...none, Kampung: { story: { 1: 9100, 2: 10000 }, stars: 2, race: 0, raceTeam: 0 } }, name: 'x'.repeat(16) }, 'rekor versi lama pindah ke Kampung Halaman');

// Level terkunci tidak bisa dipilih lewat simpanan, dan dua bintang membuka level berikutnya.
assert.equal(readPrefs({ level: 1 }, base).level, 0); assert.equal(readPrefs({ level: 1, records: { Kampung: { stars: 2 } } }, base).level, 1);
{
  const records = readPrefs(null, base).records, race = (total) => ({ race: { total } }), story = (total, stars) => ({ total, stars });
  assert(!levelOpen(records, 1)); assert.deepEqual(keepRecord(records, { level: 0, mode: 0, tier: 1, team: 5, score: story(3000, 1) }), { before: 0, fresh: true }); assert(!levelOpen(records, 1));
  keepRecord(records, { level: 0, mode: 0, tier: 1, team: 5, score: story(5000, 2) }); assert(levelOpen(records, 1)); assert.deepEqual(keepRecord(records, { level: 0, mode: 0, tier: 1, team: 5, score: story(4000, 1) }), { before: 5000, fresh: false }); assert.equal(records.Kampung.stars, 2);
  assert.deepEqual(keepRecord(records, { level: 1, mode: 1, tier: 3, team: 6, score: race(200) }), { before: 0, fresh: true }); assert.deepEqual(keepRecord(records, { level: 1, mode: 1, tier: 1, team: 4, score: race(210) }), { before: 200, fresh: false }); assert.deepEqual(records.Lumpur, { story: {}, stars: 0, race: 200, raceTeam: 6 });
  assert.deepEqual(readPrefs(JSON.parse(JSON.stringify({ records })), base).records, records, 'rekor utuh setelah disimpan dan dibaca');
}
for (const key of [...Modes.flat(), ...Medals.slice(1), ...Levels.map((name) => `Level.${name}`)]) assert(texts.id[key] && texts.en[key], key);

// Balap Waktu: hasil dan jejak rumahnya sama setiap kali diulang, dan bayangan mengikuti jejak itu.
const kept = new Map(); globalThis.localStorage = { getItem: (k) => kept.get(k) ?? null, setItem: (k, v) => kept.set(k, v) };
for (const level of [0, 1]) {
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
const bed = core.ambient(16384, { wind: 0.4, rain: 0.5, river: 0.5, birds: 1, music: 0.5, tension: 0.2 });
assert(bed.some((v) => v !== 0) && bed.every((v) => Math.abs(v) <= 1), 'latar suara');
assert.equal(state[K.Pos], before, 'keadaan harus tetap utuh saat memori wasm tumbuh');
assert.deepEqual(Object.keys(texts.id).sort(), Object.keys(texts.en).sort());
console.log(`Versi web lolos: ${matches} pertandingan, ${Object.keys(Sound).length} suara, ${Object.keys(texts.id).length} teks.`);
