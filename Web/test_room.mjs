// Uji ruang lintas situs tanpa browser: jalankan setelah Web/build.sh dengan `node Web/test_room.mjs`.
// Bagian 1 aturan ruang, bagian 2 satu perjalanan penuh lewat ruang pada jaringan tiruan, bagian 3 worker.js di peniru Cloudflare.
import assert from 'node:assert/strict';
import { Room, PROTOCOL, LETTERS, CODE, Close } from '../Server/room.js';
import * as relay from './js/relay.js';
import { modules, Player, run, got, housePos, cleanUp } from './test_players.mjs';
import { startServer } from '../Tools/room_server.mjs';

const settle = () => new Promise((done) => setTimeout(done, 0)), key = (name) => `kunci-rahasia-${name}`.padEnd(24, '.');
assert.deepEqual([relay.PROTOCOL, relay.LETTERS, relay.Close], [PROTOCOL, LETTERS, Close], 'browser dan server memakai angka yang sama');
for (let i = 0; i < 200; i++) assert(CODE.test(relay.newCode())); assert.equal(relay.readCode(' bcd-fg '), 'BCDFG'); assert.equal(relay.readCode('ABCDE'), ''); assert.equal(relay.readCode(null), '');
assert.equal(relay.roomUrl('https://contoh.test/x', 'BCDFG'), 'wss://contoh.test/room/BCDFG');

// ---- 1. Aturan ruang
let clock = 100; const room = () => new Room('BCDFG', () => clock);
class Line { constructor(name) { this.name = name; this.got = []; this.code = 0; this.note = null; } send(text) { this.got.push(JSON.parse(text)); } close(code) { this.code ||= code; } keep(note) { this.note = note; } get last() { return this.got.at(-1); } }
async function enter(place, name, { make = false, p = {}, k = key(name), v = PROTOCOL } = {}) { const line = new Line(name); place.open(line); await place.message(line, JSON.stringify({ t: 'hi', v, k, make, p })); return line; }
const say = (place, line, message) => place.message(line, JSON.stringify(message));
const known = (line) => { let all = new Map(); for (const m of line.got) if (m.me) all = new Map(m.all.map(([peer, state]) => [peer, { ...state }])); else if (m.f) { const s = { ...all.get(m.f) }; for (const [k, v] of Object.entries(m.p)) if (v === null) delete s[k]; else s[k] = v; all.set(m.f, s); } else if (m.o) all.delete(m.o); return all; };
{
  const r = room(); assert.equal((await enter(r, 'tamu')).code, Close.NoRoom, 'kode salah tidak membuat ruang');
  const host = await enter(r, 'host', { make: true, p: { v: 6, host: { p: 0 } } }), me = host.got[0].me; assert.match(me, /^[0-9a-f]{16}$/);
  assert.equal((await enter(r, 'lain', { make: true })).code, Close.Taken); assert.equal((await enter(r, 'lama', { v: 0 })).code, Close.Old); assert.equal((await enter(r, 'pendek', { k: 'x' })).code, Close.Bad);
  const a = await enter(r, 'a'), b = await enter(r, 'b'), A = a.got[0].me; assert.deepEqual(known(a).get(me), { v: 6, host: { p: 0 } });
  // Nama, input, dan permintaan hanya sampai ke halaman yang dituju; kunci tidak pernah keluar.
  await say(r, a, { p: { v: 6, to: me, me: { n: 'Ayu', k: 'kunci-slot' }, in: [1, 0, 0, 0, 0] } }); assert.deepEqual(known(host).get(A).in, [1, 0, 0, 0, 0]); assert.deepEqual(known(b).get(A), { v: 6, to: me });
  const c = await enter(r, 'c'); assert.deepEqual(known(c).get(A), { v: 6, to: me }); for (const line of [host, b, c]) assert(!JSON.stringify(line.got).includes('kunci-rahasia')); assert(!JSON.stringify([b.got, c.got]).includes('kunci-slot'));
  await say(r, a, { p: { to: null } }); assert.deepEqual(known(host).get(A), { v: 6 }, 'yang tidak lagi dituju kehilangan bagian pribadinya');
  await say(r, a, { p: { __proto__: null, hantu: 1, v: 6 } }); assert.deepEqual(known(host).get(A), { v: 6 }, 'bagian yang tidak dikenal dibuang');
  // Sambung ulang dengan kunci yang sama: nama tetap, sambungan lama dilepas.
  const again = await enter(r, 'a', { p: { v: 6, to: me } }); assert.equal(again.got[0].me, A); assert.equal(a.code, Close.Replaced); r.closed(a); assert.equal(known(host).size, 3); assert.equal(r.people.size, 4);
  await say(r, again, { q: 1 }); assert.deepEqual(again.last, { q: 1 });
  // Pembuat boleh kembali walau ruangnya berisi orang, dan ruang kosong masih dikenal sebentar.
  r.closed(host); assert(!known(b).has(me)); const back = await enter(r, 'host', { make: true }); assert.equal(back.code, 0); assert.equal(back.got[0].me, me);
  for (const line of [again, b, c, back]) r.closed(line); clock += 20; assert.equal((await enter(r, 'b')).code, 0); for (const p of [...r.people.values()]) r.closed(p.conn); clock += 40; assert.equal((await enter(r, 'b')).code, Close.NoRoom);
}
{ // Penuh, banjir, terlalu besar, dan data rusak
  const r = room(), lines = [await enter(r, 'host', { make: true })]; for (let i = 0; i < 7; i++) lines.push(await enter(r, `p${i}`)); assert.equal((await enter(r, 'p9')).code, Close.Full); assert.equal(r.people.size, 8);
  for (let i = 0; i < 200 && !lines[1].code; i++) await say(r, lines[1], { a: 0 }); assert.equal(lines[1].code, Close.Flood); assert.equal(r.people.size, 7);
  await say(r, lines[2], { p: { host: 'x'.repeat(4200) } }); assert.equal(lines[2].code, Close.Bad); await r.message(lines[3], 'x'.repeat(7000)); assert.equal(lines[3].code, Close.Bad);
  for (const [i, junk] of ['', '{', '[]', 'null', '1', '{"p":[]}'].entries()) { const line = await enter(r, `rusak${i}`); await r.message(line, junk); assert.equal(line.code, Close.Bad, junk); } await r.message(await enter(r, 'biner'), new ArrayBuffer(4));
  for (let i = 0; i < 20; i++) r.open(new Line(`diam${i}`)); assert(r.waiting.size <= 16); clock += 11; r.open(new Line('baru')); assert.equal(r.waiting.size, 1, 'yang tidak pernah memberi salam dilepas');
  const before = r.people.size, quick = new Line('kabur'); r.open(quick); const hello = r.message(quick, JSON.stringify({ t: 'hi', v: PROTOCOL, k: key('kabur'), p: {} })); r.closed(quick); await hello; assert.equal(r.people.size, before, 'yang terputus saat masuk tidak menjadi hantu');
}
{ // Yang lambat tidak menerima antrean lama, tetapi akhirnya tahu keadaan terakhir
  const r = room(), host = await enter(r, 'host', { make: true }), slow = await enter(r, 'lambat'), me = host.got[0].me;
  for (let i = 1; i <= 200; i++) { clock += 0.05; await say(r, host, { p: { game: i, host: { c: i % 3 } } }); } assert(slow.got.length < 35, `antrean ${slow.got.length}`);
  await say(r, slow, { a: slow.got.length }); assert.deepEqual(known(slow).get(me), { game: 200, host: { c: 2 } });
  // Bangun dari tidur: sambungan tetap, ingatan hilang, semuanya diminta lagi.
  const woken = room(); woken.wake([[host, host.note], [slow, slow.note]]); assert.deepEqual(slow.last, { again: 1 }); await say(woken, host, { p: { game: 201 }, a: 0 }); assert.equal(slow.last.p.game, 201); assert.equal(woken.maker, me);
  assert.equal((await enter(woken, 'lain', { make: true })).code, Close.Taken);
}

// ---- 2. Perjalanan penuh lewat ruang, pada jaringan tiruan yang urut seperti TCP: kiriman yang hilang menahan semua di belakangnya
let seed = 11; const random = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; };
class RoomNet {
  constructor({ latency = 0.06, jitter = 0.02, loss = 0.02 } = {}) { Object.assign(this, { latency, jitter, loss, time: 0, timers: [], lines: new Set(), up: 0, down: 0, bytesDown: 0, server: new Room('BCDFG', () => this.time) }); }
  after = (seconds, run) => { const timer = { at: this.time + seconds, run }; this.timers.push(timer); return () => { this.timers = this.timers.filter((t) => t !== timer); }; };
  socket = (page) => {
    const net = this, front = { bufferedAmount: 0, dead: false }, lanes = [0, 0];
    const travel = (lane, run) => { lanes[lane] = Math.max(lanes[lane], net.time + net.latency + random() * net.jitter + (random() < net.loss ? 0.25 : 0)); net.timers.push({ at: lanes[lane], run: () => { if (!front.dead) run(); } }); };
    const back = { send: (text) => { net.down++; net.bytesDown += text.length; travel(1, () => front.onmessage?.({ data: text })); }, close: (code) => travel(1, () => { front.dead = true; net.lines.delete(front); front.onclose?.({ code }); }), keep: (note) => { back.note = note; } };
    front.send = (text) => { net.up++; travel(0, () => net.server.message(back, text)); }; front.close = () => { if (front.dead) return; front.dead = true; net.lines.delete(front); net.server.closed(back); front.onclose?.({ code: 1000 }); };
    front.cut = () => { front.dead = true; net.lines.delete(front); net.server.closed(back); front.onclose?.({ code: 1006 }); }; front.freeze = () => { front.dead = true; net.lines.delete(front); }; // freeze: jaringan mati tanpa kabar
    if (page.offline) { net.timers.push({ at: net.time + 0.1, run: () => front.onclose?.({ code: 1006 }) }); return front; }
    page.line = front; net.lines.add(front); travel(1, () => { net.server.open(back); front.onopen?.(); }); return front;
  };
  connect(name, by, { make = false } = {}) { const page = { offline: false, trouble: '' }; page.room = relay.makeRelay('http://ruang.test', { code: 'BCDFG', make, key: key(name), trouble: (why) => { page.trouble = why; } }, { now: () => this.time, after: this.after, socket: () => this.socket(page) }); return page; }
  step(dt) { this.time += dt; for (let due; (due = this.timers.filter((t) => t.at <= this.time)).length;) { this.timers = this.timers.filter((t) => t.at > this.time); for (const t of due.sort((a, b) => a.at - b.at)) t.run(); } }
}
// Nama halaman dihitung peramban secara asinkron, jadi waktu nyata diberi kesempatan selama ada yang sedang masuk.
async function play(net, players, seconds, each = () => {}) { for (let t = 0; t < seconds; t += 1 / 60) { if (run(net, players, 1 / 60, () => each(t) === true) < 1 / 60) return t; if (net.server.entering.size) await settle(); } return seconds; }
const report = [];
for (const [count, options] of [[4, { latency: 0.06, jitter: 0.02, loss: 0.02 }], [8, { latency: 0.04, jitter: 0.02, loss: 0.01 }], [4, { latency: 0.15, jitter: 0.08, loss: 0.05 }]]) {
  const net = new RoomNet(options), connect = net.connect.bind(net); net.connect = (name) => connect(name, null, { make: name === 'peer0' });
  const players = []; for (let i = 0; i < count; i++) { players.push(new Player(net, i, `Pemain ${i}`, { guard: i === 1 })); await play(net, players, 1); } assert(players.every((p) => p.page.room.connected()), 'semua tersambung');
  const [host, ...guests] = players; assert.equal(host.party.open(host.profile, { tier: 1, team: 4, level: 0, mode: 0, rule: 0, sky: -1, day: 20815, roof: 4 }), ''); await play(net, players, 1);
  for (const p of guests) { const found = p.party.sessions(); assert.equal(found.length, 1); p.party.join(found[0].peer, p.profile); } await play(net, players, 2); for (const p of players) { assert(p.party.joined, p.name); assert.equal(p.party.roster().length, count); }
  host.party.go(); await play(net, players, 7, () => players.every((p) => p.stage === 'match')); assert(players.every((p) => p.stage === 'match'));
  const from = net.time, up = net.up, down = net.down, bytes = net.bytesDown, history = [], last = new Map(); let worst = 0, jump = 0, blinked = false, frozen = false;
  const { K } = host.m, took = await play(net, players, 600, (t) => {
    if (t > 40 && !blinked) { blinked = true; guests[0].page.line.cut(); guests[1].page.line.cut(); } // sambungan berkedip di tengah jalan
    if (t > 60 && !frozen) { frozen = true; host.page.line.cut(); guests[2].page.line.freeze(); }      // host berkedip, satu tamu kehilangan jaringan tanpa kabar
    history.push(housePos(host)); if (history.length > 120) history.shift();
    for (const p of guests) { if (!p.S[K.Tick]) continue; const at = housePos(p), calm = t < 40 || t > 80; if (calm) worst = Math.max(worst, Math.min(...history.map((h) => Math.hypot(h[0] - at[0], h[1] - at[1], h[2] - at[2])))); const was = last.get(p); if (was && calm) jump = Math.max(jump, Math.hypot(at[0] - was[0], at[1] - was[1], at[2] - was[2])); last.set(p, at); }
    return players.every((p) => p.party.phase === 3) && guests.every((p) => got(p, 'results'));
  });
  assert(guests.every((p) => got(p, 'results') === 1), 'semua sampai'); const score = host.m.core.score(); for (const p of guests) assert.equal(p.log.find((e) => e.type === 'results').score.total, score.total);
  assert.equal(got(host, 'closed'), 0); assert(players.every((p) => !p.page.trouble)); assert(worst < 0.1, `galat ${worst}`); assert(jump < 0.1, `lompatan ${jump}`); const time = net.time - from;
  report.push(`${count} orang lewat ruang, latensi ${options.latency * 1000} ms, hilang ${options.loss * 100}%: selesai ${took.toFixed(0)} dtk, galat rumah ${worst.toFixed(3)} m, lompatan ${jump.toFixed(3)} m, pesan masuk server ${((net.up - up) / time).toFixed(0)}/dtk, keluar ${((net.down - down) / time).toFixed(0)}/dtk, unduhan per orang ${((net.bytesDown - bytes) / time / count / 1000).toFixed(1)} KB/dtk`);
  if (count === 8) continue;
  { // Server menyala ulang, lalu satu tamu memuat ulang halamannya, semuanya di tengah perjalanan
    host.party.reopen(); await play(net, players, 2); host.party.go(); await play(net, players, 7, () => players.every((p) => p.stage === 'match')); await play(net, players, 6); for (const p of players) p.log.length = 0;
    const alone = [...net.lines]; net.server = new Room('BCDFG', () => net.time); for (const line of alone) { net.lines.delete(line); line.dead = true; line.onclose?.({ code: 1006 }); } await play(net, players, 6);
    assert(players.every((p) => p.page.room.connected()), 'semua kembali setelah server menyala ulang'); assert.equal(got(host, 'left'), 0, 'tidak ada yang dianggap pergi'); for (const p of guests) assert(Math.abs(housePos(p)[0] - housePos(host)[0]) < 1.5);
    const gone = guests[1], slot = gone.slot; gone.page.offline = true; gone.page.line.cut(); const back = new Player(net, 8, gone.name, { peer: 'peer2', key: 'kunci2' }); await play(net, [host, ...guests.filter((p) => p !== gone)], 1.5); // memuat halaman butuh waktu
    const crew = [host, ...guests.filter((p) => p !== gone), back]; await play(net, crew, 3, () => back.party.sessions().length === 1); back.party.join(back.party.sessions()[0].peer, back.profile); await play(net, crew, 4, () => back.stage === 'match');
    assert.equal(back.party.error, ''); assert.equal(back.slot, slot, 'kembali ke tempat semula'); assert.equal(got(host, 'back'), got(host, 'left')); await play(net, crew, 2); assert(Math.abs(housePos(back)[0] - housePos(host)[0]) < 1.5);
  }
  // Kode yang tidak ada, jaringan mati lama, dan ruang yang tidak bisa dijangkau
  const stray = net.connect('peer9'); net.server.people.clear(); net.server.emptyAt = -Infinity; await play(net, [], 1); assert.equal(stray.trouble, 'missing');
}
{
  const net = new RoomNet(), page = { offline: true }; let why = ''; relay.makeRelay('http://ruang.test', { code: 'BCDFG', make: true, key: key('x'), trouble: (reason) => { why = reason; } }, { now: () => net.time, after: net.after, socket: () => net.socket(page) }); await play(net, [], 9); assert.equal(why, ''); await play(net, [], 8); assert.equal(why, 'unreachable');
}

// ---- 3. worker.js di peniru Cloudflare, dengan WebSocket sungguhan
{
  const server = await startServer({ origins: 'https://gim.contoh', delay: 15 }), ws = (origin = server.url) => (url) => new WebSocket(url, { headers: origin ? { origin } : {} }), until = async (test, what) => { for (let i = 0; i < 300; i++) { if (test()) return; await new Promise((done) => setTimeout(done, 10)); } assert.fail(what); };
  const status = async (path, headers) => (await fetch(server.url + path, { headers })).status; assert.equal(await status('/room/abc'), 404); assert.equal(await status('/room/BCDFG'), 426); assert.equal(await status('/lain'), 404); assert.equal(await status('/../Server/room.js'), 404);
  const join = (name, options = {}) => { const page = { why: '' }; page.room = relay.makeRelay(server.url, { code: 'BCDFG', key: key(name), trouble: (reason) => { page.why = reason; }, ...options }, { socket: ws(options.origin) }); return page; };
  const seen = (page, test) => page.room.peers().some((p) => !p.sameTab && test(p.presence)), host = join('host', { make: true }); await until(() => host.room.connected(), 'host tersambung'); host.room.presence({ v: 6, host: { p: 0 } });
  const friend = join('teman', { origin: 'https://gim.contoh' }); await until(() => friend.room.connected() && seen(friend, (p) => p.host), 'teman dari situs yang diizinkan melihat host');
  const thief = join('maling', { origin: 'https://situs.lain' }); await new Promise((done) => setTimeout(done, 200)); assert(!thief.room.connected(), 'situs lain ditolak'); thief.room.leave();
  assert.equal((await fetch(`${server.url}/room/BCDFG`, { headers: { origin: 'https://situs.lain' } })).status, 426);
  server.env.ROOMS.sleep(); host.room.presence({ host: { p: 1 } }); await until(() => seen(friend, (p) => p.host?.p === 1), 'ruang yang ditidurkan bangun dan melanjutkan'); assert(host.room.connected() && friend.room.connected());
  friend.room.presence({ v: 6, to: host.room.peers()[0].peer, in: [5, 0, 0, 0, 0] }); await until(() => seen(host, (p) => p.in?.[0] === 5), 'input sampai ke host sesudah bangun');
  const names = [host, friend].map((page) => page.room.peers()[0].peer); host.room.presence({ host: { p: 1, x: 1 } }); await new Promise((done) => setTimeout(done, 5)); server.env.ROOMS.cut(); await until(() => !friend.room.connected(), 'server dimatikan'); await until(() => friend.room.connected() && host.room.connected() && seen(friend, (p) => p.host?.p === 1), 'server menyala lagi dan semua kembali sendiri'); assert.deepEqual([host, friend].map((page) => page.room.peers()[0].peer), names, 'nama halaman tidak berubah');
  const twin = join('teman'); await until(() => friend.why === 'replaced', 'tab kembar menggantikan yang lama'); assert(twin.room.connected());
  for (const page of [host, twin]) page.room.leave(); await until(() => server.env.ROOMS.get('BCDFG').room().sockets.size === 0, 'semua sambungan dilepas'); await server.stop();
}
void modules; cleanUp(); console.log(report.join('\n')); console.log('Ruang lintas situs lolos: aturan ruang, tiga perjalanan penuh dengan sambungan yang berkedip, dan worker.js di peniru Cloudflare.');
