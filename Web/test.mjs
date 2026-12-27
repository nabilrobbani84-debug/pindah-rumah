// Uji versi web tanpa browser: jalankan setelah Web/build.sh dengan `node Web/test.mjs`.
// Bot memegang slot manusia, jadi seluruh jalur jembatan (input, pegang, jalan bebas, keadaan) ikut teruji.
import assert from 'node:assert/strict';
import { core, K, STEP, Phase, Mode, BODIES, BODY_SIZE, Sound } from '../out/web/js/core.js';
import texts from '../out/web/js/strings.js';

let matches = 0;
for (const guard of [false, true]) for (const team of [4, 5, 6, 7, 8]) for (const seed of [1, 2]) {
  core.start({ seed, team, human: true, guard, difficulty: 0.6 });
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
  assert.equal(S[K.Phase], Phase.Finished, `tim ${team} seed ${seed} tidak sampai`);
  assert.equal(everCarried, !guard);
  assert(core.score().stars >= 2, 'bot terampil harus meraih dua bintang');
  assert(S[BODIES] === 1 && S[BODIES + 8 + 3 * 3 + 2] > S[BODIES + 8 + 2], 'kepala harus di atas panggul');
  matches++;
}

// Tanpa bot di slot manusia dan tanpa input, tim lima tetap bisa berangkat; tim empat menunggu pemainnya.
for (const [team, leaves] of [[5, true], [4, false]]) {
  core.start({ seed: 3, team, human: true, guard: false, difficulty: 0.35 });
  for (let i = 0; i < 60 * 40; i++) core.step();
  assert.equal(core.view(0, STEP)[K.Pos] > 8, leaves, `tim ${team} tanpa pemain`);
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
