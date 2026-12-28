// Uji versi web tanpa browser: jalankan setelah Web/build.sh dengan `node Web/test.mjs`.
// Bot memegang slot manusia, jadi seluruh jalur jembatan (input, pegang, jalan bebas, keadaan) ikut teruji.
import assert from 'node:assert/strict';
import { core, K, STEP, Phase, Mode, BODIES, BODY_SIZE, Sound } from '../out/web/js/core.js';
import texts from '../out/web/js/strings.js';
import { defaults, readPrefs } from '../out/web/js/prefs.js';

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
const base = defaults();
for (const saved of [null, 3, 'x', [], {}, { tier: 9, team: 99, character: 42, unlocked: 7, quality: 5, best: null }, { team: 'x', tier: null, volume: 'keras', look: NaN, lang: 'xx', best: [] }]) assert.deepEqual(readPrefs(saved, base), base);
assert.deepEqual(readPrefs({ lang: 'en', team: 7, tier: 3, unlocked: 2, best: { 1: 9100.4, 2: 1e9, 9: 5 }, name: 'x'.repeat(50), asing: 1 }, base), { ...base, lang: 'en', team: 7, tier: 2, unlocked: 2, best: { 1: 9100, 2: 10000 }, name: 'x'.repeat(16) });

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
