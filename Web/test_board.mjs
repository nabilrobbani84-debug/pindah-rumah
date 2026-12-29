// Uji papan peringkat: jalankan setelah Web/build.sh dengan `node Web/test_board.mjs`.
// Perjalanan sungguhan direkam di simulasi halaman, lalu dinilai server dengan modulnya sendiri.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { Board, LEVELS, weekOf, replay } from '../Server/board.js';
import { BUILD } from '../out/server/build.js';
import { modules, Player, cleanUp } from './test_players.mjs';
import { startServer, memorySql } from '../Tools/room_server.mjs';

const { core, RACE, K, Phase } = modules[0], code = (tape) => Buffer.from(tape).toString('base64'), key = (n) => String(n).padStart(32, 'a');
assert.equal(core.build, BUILD); const module = new WebAssembly.Module(readFileSync(new URL('../out/server/core.wasm', import.meta.url)));
assert.deepEqual(WebAssembly.Module.imports(module), [], 'simulasinya tidak boleh bergantung pada Math milik browser');

function race(level, { team = 5, tier = 1, guard = false, grip = 0, bot = false } = {}) {
  core.start({ seed: core.raceSeed, level, mode: RACE, team, human: true, guard, difficulty: core.tiers[tier - 1], skill: core.crewSkill }); if (bot) core.autopilot(true);
  const human = { m: modules[0], S: null, hands: true, press: 0, wantGrip: grip, party: { state: 'host' }, play: Player.prototype.play };
  for (let i = 0; i < 60 * 600; i++) { if (i % 2 === 0) { human.S = core.view((i % 7) / 420, 1 / 30); if (human.S[K.Phase] === Phase.Finished) break; } if (!bot) human.play(); core.step(); }
  assert.equal(human.S[K.Phase], Phase.Finished, `level ${level} selesai`); return { tape: core.tape(), result: core.race() };
}
const runs = [race(0), race(0, { grip: 4 }), race(1, { grip: 4, tier: 3 }), race(3, { team: 6, tier: 2, guard: true })];
for (const { tape, result } of runs) { const again = replay(module, tape); assert.equal(again.seconds, result.total, 'waktu server sama sampai angka terakhir'); assert.equal(again.medal, result.medal); }
assert.deepEqual([replay(module, runs[2].tape), replay(module, runs[3].tape)].map(({ level, team, tier, guard }) => [level, team, tier, guard]), [[1, 5, 3, 0], [3, 6, 2, 1]]);
assert.equal(race(0, { bot: true }).tape, null, 'perjalanan yang dijalankan bot tidak bisa dikirim'); core.start({ seed: 7, level: 0, mode: 0, team: 5, human: true, guard: false, difficulty: 0.35 }); assert.equal(core.tape(), null);

let now = 1_798_500_000; const board = () => { const { sql } = memorySql(); return new Board({ sql: (command, ...values) => sql.exec(command, ...values).toArray(), core: module, build: BUILD, clock: () => now }); };
{
  assert.equal(new Date((weekOf(now) * 604800 - (8 * 3600 - 4 * 86400)) * 1000).toISOString().slice(0, 16), '2026-12-27T16:00', 'pekan mulai Senin tengah malam WITA'); assert.equal(new Date('2026-12-28').getUTCDay(), 1);
  const b = board(), send = (n, run, more = {}) => b.submit({ key: key(n), character: n % 8, build: BUILD, tape: code(run.tape), ...more }, `alamat${n}`), [slow, fast] = [...runs.slice(0, 2)].sort((x, y) => y.result.total - x.result.total);
  assert.deepEqual((await b.list({ level: 0 })).rows, []); let answer = await send(1, slow); assert.equal(answer.better, true); assert.equal(answer.me.rank, 1); assert.equal(answer.seconds, slow.result.total);
  answer = await send(2, fast); assert.equal(answer.me.rank, 1); const list = await b.list({ level: 0, key: key(1) }); assert.equal(list.me.rank, 2); assert.equal(list.total, 2); assert.deepEqual(list.rows.map((row) => [row.character, row.me]), [[2, false], [1, true]]); assert.match(list.rows[0].tag, /^\d{4}$/); assert(!JSON.stringify(list).includes('aaaa'));
  assert.deepEqual(await send(3, fast), { error: 'bad' }, 'perjalanan orang lain'); assert.equal((await send(2, slow)).error, 'bad'); assert.equal((await send(2, fast)).better, false); assert.equal((await b.list({ level: 0 })).total, 2);
  assert.equal((await send(4, runs[3])).level, 3); assert.equal((await b.list({ level: 3 })).rows[0].guard, true);
  // Yang tidak masuk akal
  const bad = async (more, want = 'bad') => assert.deepEqual(await send(5 + Math.floor(now++) % 500, fast, more), { error: want });
  await bad({ build: 'lama' }, 'old'); await bad({ key: 'x' }); await bad({ character: 8 }); await bad({ tape: 5 }); await bad({ tape: '!!!' }); await bad({ tape: '' }); await bad({ tape: 'A'.repeat(400000) }); await bad({ tape: code(fast.tape.slice(0, -200)) });
  const changed = fast.tape.slice(); changed[4] = 1; await bad({ tape: code(changed) }); const longer = new Uint8Array([...fast.tape.slice(0, -1), 0, 255]); await bad({ tape: code(longer) }); // peran lain, dan langkah tambahan sesudah tiba
  for (const ask of [{ level: 9 }, { level: '0' }, { level: 0, key: 'x' }, {}]) assert.deepEqual(await b.list(ask), { error: 'bad' });
  // Jatah per pemain, lalu pekan baru menghapus yang lama
  now += 120; for (let i = 0; i < 8; i++) assert.notEqual((await send(1, slow, { tape: 'AAAA' })).error, 'busy'); assert.equal((await send(1, slow)).error, 'busy'); now += 61; assert.equal((await send(1, slow)).better, false);
  now += 604800; assert.equal((await b.list({ level: 0 })).total, 0); answer = await send(1, slow); assert.equal(answer.me.rank, 1); assert.equal(answer.better, true); assert.equal(b.sql('SELECT COUNT(*) AS n FROM runs')[0].n, 1);
  // Daftar di ingatan harus sama dengan yang dibaca ulang dari penyimpanan
  await send(7, runs[1]); await send(8, runs[2]); for (const level of [0, 1]) { const kept = b.table(weekOf(now), level); b.week = -1; assert.deepEqual(b.table(weekOf(now), level), kept.map((row) => ({ ...row }))); }
  now += 61; let seen = 0; while (!(await b.list({ level: 0 }, 'x')).error) seen++; assert.equal(seen, 60, 'jatah melihat papan');
  b.sql('UPDATE days SET count = 1000'); assert.equal((await send(6, fast)).error, 'busy');
}
{ // Lewat alamat sungguhan di peniru Cloudflare
  const server = await startServer({ origins: 'https://gim.contoh' }), ask = (body, headers = { origin: server.url }) => fetch(`${server.url}/board`, { method: 'POST', headers, body: JSON.stringify(body) });
  assert.equal((await ask({ level: 0 }, {})).status, 403); assert.equal((await ask({ level: 0 }, { origin: 'https://situs.lain' })).status, 403); assert.equal((await fetch(`${server.url}/board`)).status, 405);
  const sent = await ask({ key: key(1), character: 3, build: BUILD, tape: code(runs[0].tape) }, { origin: 'https://gim.contoh' }); assert.equal(sent.headers.get('access-control-allow-origin'), 'https://gim.contoh'); assert.equal((await sent.json()).seconds, runs[0].result.total);
  server.env.BOARD.sleep(); assert.equal((await (await ask({ level: 0 })).json()).total, 1, 'papan bertahan setelah server tertidur'); assert.equal((await (await fetch(`${server.url}/board`, { method: 'POST', headers: { origin: server.url }, body: '{' })).json()).error, 'bad'); assert.equal((await ask({ level: 0, x: 'x'.repeat(400000) })).status, 413);
  await server.stop();
}
cleanUp(); console.log(`Papan peringkat lolos: ${LEVELS} level, waktu server sama dengan waktu pemain untuk ${runs.length} perjalanan (${runs.map(({ result, tape }) => `${result.total.toFixed(2)} dtk, ${(tape.length / 1000).toFixed(1)} KB`).join('; ')}).`); process.exit(0);
