// Uji main bersama tanpa browser: jalankan setelah Web/build.sh dengan `node Web/test_party.mjs`.
// Tiap pemain memuat PRSimCore sendiri. Saluran `room` milik claude.ai ditiru: presence terakhir menang, paling sering
// 30 kali per detik, paling besar 4 KB, dengan latensi, jitter, dan kiriman yang hilang. Ini bukan uji di claude.ai.
import assert from 'node:assert/strict';
import { mkdirSync, copyFileSync, rmSync } from 'node:fs';

const ROOT = new URL('../out/', import.meta.url), FRAME = 1 / 60;
rmSync(new URL('web-test/', ROOT), { recursive: true, force: true });
async function load(id) {
  const at = new URL(`web-test/${id}/`, ROOT); mkdirSync(at, { recursive: true });
  for (const file of ['core.js', 'party.js', 'wasm.js']) copyFileSync(new URL(`web/js/${file}`, ROOT), new URL(file, at));
  return { ...(await import(new URL('core.js', at))), ...(await import(new URL('party.js', at))) };
}
const modules = await Promise.all(Array.from({ length: 9 }, (_, i) => load(`p${i}`)));
const { VERSION } = modules[0];

let seed = 1; const random = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; };

class Net {
  constructor({ latency = 0.06, jitter = 0.03, loss = 0 } = {}) { Object.assign(this, { latency, jitter, loss, time: 0, pages: [], largest: 0, sent: 0, bytes: 0 }); }
  connect(peer, by = null) {
    const net = this, page = { peer, by, mine: {}, dirty: false, last: -1, version: 0, others: new Map(), inbox: [], up: true };
    const entry = (from, presence, sameTab) => Object.freeze({ peer: from.peer, by: from.by, isMe: sameTab, sameTab, kind: 'viewer', guest: false, presence, updatedAt: 0 });
    page.room = {
      connected: () => page.up,
      peers: () => [entry(page, page.mine, true), ...page.others.values()],
      presence(patch) {
        const merged = { ...page.mine }; for (const [k, v] of Object.entries(JSON.parse(JSON.stringify(patch)))) if (v === null) delete merged[k]; else merged[k] = v;
        const size = new TextEncoder().encode(JSON.stringify(merged)).length; net.largest = Math.max(net.largest, size);
        if (size > 4096) return Promise.reject(Object.assign(new Error('terlalu besar'), { code: 'invalid_argument' }));
        page.mine = merged; page.dirty = true; return Promise.resolve();
      },
      onPeers: () => () => {},
    };
    page.send = () => {
      if (!page.dirty || !page.up || net.time - page.last < 1 / 30 - 1e-9) return;
      page.dirty = false; page.last = net.time; page.version++; const text = JSON.stringify(page.mine); net.sent++; net.bytes += text.length;
      for (const other of net.pages) if (other !== page && other.up && random() >= net.loss) other.inbox.push({ at: net.time + net.latency + random() * net.jitter, from: page, version: page.version, text });
    };
    page.receive = () => {
      page.inbox = page.inbox.filter((m) => { if (m.at > net.time) return true; if (net.pages.includes(m.from) && !(page.others.get(m.from.peer)?.version > m.version)) { const e = entry(m.from, JSON.parse(m.text), false); page.others.set(m.from.peer, Object.assign({ version: m.version }, e)); } return false; });
    };
    // Kabar pertama selalu sampai, seperti keadaan yang diserahkan ke pendatang baru.
    for (const other of this.pages) { page.others.set(other.peer, { version: other.version, ...entry(other, JSON.parse(JSON.stringify(other.mine)), false) }); other.others.set(peer, { version: 0, ...entry(page, {}, false) }); }
    this.pages.push(page); return page;
  }
  drop(page) { this.pages = this.pages.filter((p) => p !== page); page.up = false; for (const other of this.pages) other.others.delete(page.peer); }
  step(dt) { this.time += dt; for (const page of this.pages) page.send(); for (const page of this.pages) page.receive(); }
}

// Satu halaman pemain, dengan "orang" sederhana yang hanya melihat larik keadaan seperti pemain melihat layar.
const kinds = (seenBy) => new Set(seenBy.values());
class Player {
  constructor(net, index, name, options = {}) {
    Object.assign(this, { net, index, name, m: modules[index], page: net.connect(options.peer ?? `peer${index}`, options.by), log: [], stage: 'menu', spare: 0, S: null, hands: true, press: 0, finish: 0 });
    this.party = this.m.makeParty(this.page.room, options.key ?? `kunci${index}`); this.guard = !!options.guard; this.character = options.character ?? index % 8; this.wear = options.wear ?? [index % 6, (index + 2) % 6];
  }
  get profile() { return { name: this.name, character: this.character, guard: this.guard, wear: this.wear }; }
  frame(dt) {
    const { core, STEP, K, Phase } = this.m, { party } = this;
    for (const event of party.tick(dt)) {
      this.log.push(event);
      if (event.type === 'start') {
        this.stage = 'match'; this.slot = event.slot; this.finish = 0;
        // Tim yang wajar menyebar di sekeliling rumah. Bila semua di belakang, bagian depan terseret dan rumah jauh lebih lambat.
        const carriers = event.members.filter((p) => !p.guard && !p.isGuard).map((p) => p.slot); this.wantGrip = (carriers.length === 3 ? [1, 5, 9] : [0, 4, 3, 7, 9, 8, 1, 5])[carriers.indexOf(this.slot)] ?? -1;
        if (party.state === 'host') { core.startParty({ seed: this.seed ?? 5, level: event.level, mode: event.mode, rule: event.rule, sky: event.sky, team: event.team, difficulty: 0.35, slot: event.slot }); this.start = event; }
      }
      if (event.type === 'lobby' || event.type === 'closed') this.stage = 'menu';
    }
    if (this.stage === 'match') {
      this.spare += dt;
      while (this.spare >= STEP) { this.spare -= STEP; this.play(); core.step(); }
      this.S = core.view(this.spare, dt);
      if (party.state === 'host') { for (const cue of core.takeCues()) party.cue(cue); if (this.S[K.Phase] === Phase.Finished && !this.finish) this.finish = core.clock; if (this.finish && core.clock > this.finish + 3 && party.phase === 2) { const { tier, mode, day } = this.start; this.trips = Array.from({ length: 8 }, (_, slot) => core.trip(slot, { tier, people: party.roster().filter((p) => p.connected).length, day: mode === 2 || mode === 3 ? day : 0 })); party.finish(core.score(), this.trips); } }
    }
    party.send(dt);
  }
  play() {
    const { core, K, Mode, Phase, PLAYERS, PLAYER_SIZE, GRIPS, GRIP_SIZE } = this.m, S = this.S; if (!S || !S[K.Tick]) return;
    const host = this.party.state === 'host', o = PLAYERS + S[K.Human] * PLAYER_SIZE, mode = S[K.MyMode], act = (kind, value) => { if (host) kind === 1 ? core.grab(value) : kind === 2 ? core.release() : core.callout(); else this.party.act(kind, value); };
    let input = [0, 0, -1, false, false, false]; this.press -= 1 / 60;
    const steered = this.hands && this.steer?.(S);
    if (steered) input = steered;
    else if (this.hands && mode === Mode.Free) {
      const [w, x, y, z] = S.slice(K.Rot, K.Rot + 4), turn = (v) => { const tx = 2 * (y * v[2] - z * v[1]), ty = 2 * (z * v[0] - x * v[2]), tz = 2 * (x * v[1] - y * v[0]); return [v[0] + w * tx + y * tz - z * ty + S[K.Pos], v[1] + w * ty + z * tx - x * tz + S[K.Pos + 1]]; };
      let best = 1e9, way = [0, 0];
      for (let g = 0; g < 10; g++) { if (S[GRIPS + g * GRIP_SIZE] >= 0 || !S[GRIPS + g * GRIP_SIZE + 5]) continue; const [gx, gy] = turn(core.grip(g)), d = Math.hypot(gx - S[o + 3], gy - S[o + 4]) + (this.wantGrip === g ? -50 : 0); if (d < best) { best = d; way = [gx - S[o + 3], gy - S[o + 4]]; } }
      const l = Math.hypot(...way) || 1; input = [way[0] / Math.max(1, l), way[1] / Math.max(1, l), -1, false, S[K.Phase] === Phase.Broken, false];
      const taken = this.wantGrip >= 0 && (S[GRIPS + this.wantGrip * GRIP_SIZE] >= 0 || !S[GRIPS + this.wantGrip * GRIP_SIZE + 5]);
      if (S[K.NearGrip] >= 0 && (S[K.NearGrip] === this.wantGrip || taken || this.wantGrip < 0) && this.press <= 0) { this.press = 0.4; act(1, S[K.NearGrip]); }
    } else if (this.hands && mode === Mode.Carrying) {
      const x = S[K.Pos], far = S[K.Distance], ahead = Math.min(x + 5, core.shape().goal), dx = ahead - x, aside = core.path(x) - S[K.Pos + 1], dy = core.path(ahead) - S[K.Pos + 1] + (Math.abs(aside) > 0.8 ? 4 * aside : 0), l = Math.hypot(dx, dy) || 1, low = far < 0.6 ? -1 : 0, speed = far < 4 ? Math.max(0.25, far / 4) : 1;
      const brace = (S[K.Event] && S[K.Started]) || S[K.Balance] === 3 || S[K.Slip] > 0.5;
      // Memutar rumah mengikuti jalan, dan meluruskannya di tujuan: ujung depan dan belakang bergeser berlawanan.
      const [w, qx, qy, qz] = S.slice(K.Rot, K.Rot + 4), yaw = Math.atan2(2 * (w * qz + qx * qy), 1 - 2 * (qy * qy + qz * qz)), want = far < 4 ? 0 : Math.atan2(core.path(x + 2) - core.path(x), 2);
      const [gx, gy] = core.grip(S[K.MyGrip]), ax = gx * Math.cos(yaw) - gy * Math.sin(yaw), ay = gx * Math.sin(yaw) + gy * Math.cos(yaw), spin = Math.max(-0.2, Math.min(0.2, (want - yaw) * 0.6)), turning = far < 0.6 && Math.abs(yaw) > 0.1;
      if (turning) input = [-ay * spin * 1.5, ax * spin * 1.5, 0.6, false, false, false];
      else input = [(dx / l) * speed * (low ? 0 : 1) - ay * spin, (dy / l) * speed * (low ? 0 : 1) + ax * spin, S[K.Callout] || S[K.Snag] >= 0 ? 1 : low, !!brace, S[K.Phase] === Phase.Broken, false];
      if (S[K.Where] === 4 && this.press <= 0 && host) { this.press = 6; act(3); }
    } else if (this.hands && mode === Mode.Inside) input = [Math.sin(core.clock * 0.7) * 0.7, Math.cos(core.clock * 0.5) * 0.7, 0, false, S[K.GuardTarget] > 0, false];
    core.input(...input); if (!host) this.party.move(...input);
  }
}
function run(net, players, seconds, each = () => {}) { for (let t = 0; t < seconds; t += FRAME) { net.step(FRAME); for (const p of players) p.frame(FRAME); if (each(t) === true) return t; } return seconds; }
const got = (player, type) => player.log.filter((event) => event.type === type).length;
function gather(net, count, options = {}) {
  const players = Array.from({ length: count }, (_, i) => new Player(net, i, `Pemain ${i}`, { guard: i === 1, ...options }));
  assert.equal(players[0].party.open(players[0].profile, { tier: 1, team: options.team ?? 5, level: options.level ?? 0, mode: options.mode ?? 0, rule: options.rule ?? 0, sky: options.sky ?? -1, day: 20815, roof: 4 }), '');
  run(net, players, 5, () => players.slice(1).every((p) => p.party.sessions().length === 1));
  for (const p of players.slice(1)) { const found = p.party.sessions(); assert.equal(found.length, 1); assert.equal(found[0].name, 'Pemain 0'); p.party.join(found[0].peer, p.profile); }
  const wait = run(net, players, 5, () => players.every((p) => p.party.joined && p.party.roster().length === count)); assert(wait < 4, `lobi baru lengkap setelah ${wait} dtk`);
  for (const p of players) { assert(p.party.joined, `${p.name} masuk`); assert.equal(p.party.roster().length, count); }
  return players;
}
const housePos = (p) => { const { K } = p.m; return [p.S[K.Pos], p.S[K.Pos + 1], p.S[K.Pos + 2]]; };

// ---- Perjalanan penuh, semua orang, pada beberapa keadaan jaringan
const report = [];
for (const [count, net, level = 0, mode = 0, sky = -1, rule = 0] of [[4, new Net({ latency: 0.04, jitter: 0.02 })], [8, new Net({ latency: 0.06, jitter: 0.03, loss: 0.05 })], [5, new Net({ latency: 0.12, jitter: 0.06, loss: 0.15 })], [4, new Net({ latency: 0.08, jitter: 0.03, loss: 0.05 }), 1, 1], [4, new Net({ latency: 0.06, jitter: 0.03, loss: 0.05 }), 1, 2],
  [4, new Net({ latency: 0.08, jitter: 0.03, loss: 0.05 }), 2, 0, 4], [5, new Net({ latency: 0.06, jitter: 0.03, loss: 0.05 }), 3], [4, new Net({ latency: 0.06, jitter: 0.03, loss: 0.05 }), 4, 0, 6], [4, new Net({ latency: 0.06, jitter: 0.03, loss: 0.05 }), 0, 3, -1, 1]]) {
  const players = gather(net, count, { team: 4, level, mode, sky, rule }), [host, ...guests] = players;
  assert(host.party.go()); run(net, players, 6, () => players.every((p) => p.stage === 'match'));
  assert(players.every((p) => p.stage === 'match'));
  const start = net.time, sent = net.sent, bytes = net.bytes, history = [], last = new Map(), own = new Map(); let worst = 0, jump = 0, slide = 0; const carried = new Set();
  const took = run(net, players, 600, () => {
    const { K, Mode, PLAYERS, PLAYER_SIZE } = host.m; history.push([...housePos(host), host.S[K.Phase]]); if (history.length > 90) history.shift();
    for (const p of guests) {
      if (!p.S[K.Tick]) continue; assert(p.S.every(Number.isFinite));
      const at = housePos(p); worst = Math.max(worst, Math.min(...history.map((h) => Math.hypot(h[0] - at[0], h[1] - at[1], h[2] - at[2]))));
      const before = last.get(p); if (before) { const d = Math.hypot(at[0] - before[0], at[1] - before[1], at[2] - before[2]); if (d < 3) jump = Math.max(jump, d); } last.set(p, at);
      if (p.S[K.MyMode] === Mode.Carrying) carried.add(p.index);
      const o = PLAYERS + p.slot * PLAYER_SIZE, me = [p.S[o + 3], p.S[o + 4]], was = own.get(p); if (was && p.S[K.MyMode] === Mode.Free && was[2] === Mode.Free) { const d = Math.hypot(me[0] - was[0], me[1] - was[1]); if (d < 3) slide = Math.max(slide, d); } own.set(p, [...me, p.S[K.MyMode]]);
    }
    return players.every((p) => p.party.phase === 3) && guests.every((p) => got(p, 'results'));
  });
  assert(guests.every((p) => got(p, 'results') === 1), `${count} pemain tidak sampai: x=${host.S[host.m.K.Pos].toFixed(1)}`);
  const score = host.m.core.score(); for (const p of guests) assert.equal(p.log.find((e) => e.type === 'results').score.total, score.total, 'skor harus sama di semua halaman');
  for (const p of guests) { const e = p.log.find((x) => x.type === 'start'); assert.equal(e.level, level); assert.equal(e.mode, mode); assert.equal(e.rule, rule); if (rule === 1) assert.equal(p.S[p.m.K.Sky], 3, 'aturan hujan berlaku di layar tamu'); assert.equal(e.sky, sky); if (sky >= 0) assert.equal(p.S[p.m.K.Sky], sky, 'cuaca tamu sama dengan pilihan host'); assert.equal(p.m.core.shape().goal, host.m.core.shape().goal, 'medan tamu sama dengan host'); const mine = p.log.find((x) => x.type === 'results').score.race; assert.equal(mine.medal, score.race.medal); assert(Math.abs(mine.total - score.race.total) < 0.06); }
  // Penampilan, atap, tanggal, dan fakta perjalanan sampai ke tiap tamu; hadiahnya sama dengan yang dihitung host untuk slot itu.
  for (const p of guests) {
    const begun = p.log.find((x) => x.type === 'start'), won = p.log.find((x) => x.type === 'results').trip; assert.equal(begun.roof, 4); assert.equal(begun.day, 20815);
    for (const other of players) assert.deepEqual(begun.members.find((m) => m.slot === other.slot).wear, other.wear, `sarung dan tutup kepala ${other.name}`);
    const real = host.trips[p.slot]; for (const key of Object.keys(real)) assert(Math.abs(won[key] - real[key]) <= (key === 'score' || key === 'seconds' ? 1 : 0), `fakta ${key}: ${won[key]} seharusnya ${real[key]}`);
    assert.equal(won.day, mode === 2 || mode === 3 ? 20815 : 0); assert.equal(won.rule, rule); assert.equal(won.people, count); assert.equal(won.guard, p.guard ? 1 : 0);
    assert.deepEqual(p.m.progress.collect({}, won, 20815).gain, p.m.progress.collect({}, real, 20815).gain, 'hadiah tamu');
  }
  assert.equal(carried.size, count - 2, 'setiap tamu pengangkat ikut memegang rumah'); assert(guests.every((p) => got(p, 'cue') > 3), 'kejadian harus sampai ke semua tamu');
  assert(worst < 0.15, `galat rumah ${worst}`); assert(jump < 0.2, `lompatan rumah ${jump}`); assert(slide < 0.35, `lompatan langkah sendiri ${slide}`); assert(net.largest < 4096);
  report.push(`${count} orang, level ${level}, mode ${mode}, latensi ${net.latency * 1000} ms, hilang ${net.loss * 100}%: selesai ${took.toFixed(0)} dtk, ${score.stars} bintang, galat rumah ${worst.toFixed(3)} m, lompatan ${jump.toFixed(3)} m, langkah sendiri ${slide.toFixed(3)} m, kiriman terbesar ${net.largest} byte, ${((net.sent - sent) / (net.time - start) / count).toFixed(0)}/dtk per halaman, ${((net.bytes - bytes) / (net.time - start) / 1024).toFixed(1)} KB/dtk seluruh sesi`);
  // Main lagi: kembali ke lobi lalu berangkat bersama.
  host.party.reopen(); host.stage = 'menu'; run(net, players, 4, () => guests.every((p) => p.stage === 'menu')); assert(guests.every((p) => p.stage === 'menu')); assert(host.party.go()); run(net, players, 9, () => players.every((p) => p.stage === 'match')); assert(players.every((p) => p.stage === 'match' && got(p, 'start') === 2), 'main lagi');
}

// ---- Tanpa Akhir: tamu ikut pindah etape, yang terputus kembali di tengah jalur, dan semua menerima jarak yang sama
{
  const net = new Net({ latency: 0.08, jitter: 0.03, loss: 0.05 }), { legCode, legOf, Phase } = modules[0], place = legCode(42, 0), players = gather(net, 4, { team: 5, level: place, mode: 4 }), [host, , , gone] = players; host.party.go(); run(net, players, 7, () => players.every((p) => p.stage === 'match'));
  const { K } = host.m, legs = new Map(), check = (group) => { for (const p of group) { const at = p.S?.[K.Place]; if (!at || p.S[K.Place] === p.shown) continue; p.shown = at; p.m.core.showLevel(at); if (!legs.has(at)) legs.set(at, new Map()); legs.get(at).set(p.name, JSON.stringify([p.m.core.look(at), p.m.core.shape(), p.m.core.obstacles()])); } };
  run(net, players, 400, () => { check(players); return players.every((p) => p.S[K.Place] === place + 1 && p.S[K.Phase] === Phase.Carrying); });
  for (const p of players) { assert.equal(p.S[K.Place], place + 1, `${p.name} ikut ke etape 2`); assert(Math.abs(p.S[K.Pos] - host.S[K.Pos]) < 1); } assert.equal(kinds(legs.get(place + 1)).size, 1, 'jalan etape 2 sama di semua halaman');
  net.drop(gone.page); const rest = players.slice(0, 3); run(net, rest, 6); const back = new Player(net, 3, 'Pemain 3', { peer: 'peer3-lagi', key: 'kunci3' }); back.party.join('peer0', back.profile); const all = [...rest, back]; run(net, all, 4);
  assert.equal(back.slot, gone.slot); assert.equal(back.S[K.Place], place + 1, 'yang kembali langsung berada di etape yang sedang dijalani'); assert(Math.abs(back.S[K.Pos] - host.S[K.Pos]) < 1); assert(back.S[K.Meters] > 60);
  for (const p of all) p.steer = (S) => { if (S[K.MyMode] !== p.m.Mode.Carrying) return null; const x = S[K.Pos], dy = p.m.core.path(x + 4) - S[K.Pos + 1], l = Math.hypot(4, dy); return [4 / l, dy / l, 0, false, false, false]; };
  run(net, all, 900, () => { check(all); return all.slice(1).every((p) => got(p, 'results')); }); assert.equal(host.S[K.Phase], Phase.Finished); assert.equal(host.S[K.Failed], 1);
  for (const [at, seenBy] of legs) assert.equal(kinds(seenBy).size, 1, `etape ${legOf(at) + 1} sama di semua halaman`);
  for (const p of all.slice(1)) { const won = p.log.find((x) => x.type === 'results').trip, real = host.trips[p.slot]; assert.equal(won.mode, 3); assert.equal(won.meters, real.meters); assert.equal(won.legs, real.legs); assert.equal(won.rule, 0); assert.deepEqual(p.m.progress.collect({}, won, 20815).gain, p.m.progress.collect({}, real, 20815).gain); }
  report.push(`Tanpa Akhir, 4 orang: ${legs.size} etape, ${host.trips[0].meters} m, kiriman terbesar ${net.largest} byte`); assert(net.largest < 4096);
}

// ---- Setiap orang berpengaruh, dan langkah sendiri terasa langsung walau latensinya tinggi
{
  const net = new Net({ latency: 0.12, jitter: 0.02 }), players = gather(net, 3, { team: 4 }), [host, , walker] = players; for (const p of players) p.hands = false;
  host.party.go(); run(net, players, 7); const { PLAYERS, PLAYER_SIZE } = walker.m, o = PLAYERS + walker.slot * PLAYER_SIZE, x = walker.S[o + 3];
  walker.hands = true; walker.steer = () => [-1, 0, -1, false, false, false]; run(net, players, 0.2); assert(walker.S[o + 3] < x - 0.25, 'langkah sendiri tidak menunggu host');
  run(net, players, 1.5); walker.steer = () => [0, 0, -1, false, false, false]; run(net, players, 1.5);
  const real = host.S[o + 3]; assert(Math.abs(real - walker.S[o + 3]) < 0.1, `posisi akhir sama dengan host: ${real} ${walker.S[o + 3]}`); assert(real < x - 4, 'host ikut menggerakkan tamu');
}

// ---- Putus, digantikan bot, muat ulang, dan kembali ke slot yang sama
{
  const net = new Net(), players = gather(net, 4, { team: 5, character: undefined }), [host, , , gone] = players; host.party.go(); run(net, players, 25);
  const slot = gone.slot, { K, PLAYERS, PLAYER_SIZE } = host.m; net.drop(gone.page); const rest = players.slice(0, 3); run(net, rest, 20);
  assert.equal(got(host, 'left'), 1); assert.equal(host.S[PLAYERS + slot * PLAYER_SIZE], 1, 'bot menggantikan'); const x = host.S[K.Pos]; assert(x > 10, `rumah tetap berjalan: ${x}`);
  const back = new Player(net, 3, 'Pemain 3', { peer: 'peer3-baru', key: 'kunci3' }); back.party.join('peer0', back.profile); run(net, [...rest, back], 4);
  assert.equal(back.slot, slot, 'kembali ke slot semula'); assert.equal(got(host, 'back'), 1); assert(Math.abs(back.S[K.Pos] - host.S[K.Pos]) < 1);
  const late = new Player(net, 4, 'Terlambat'); late.party.join('peer0', late.profile); run(net, [...rest, back, late], 2); assert.equal(late.party.joined, false); assert.equal(late.party.error, 'Error.MatchRunning');
  // Sambungan host berkedip: orang lain sempat hilang lalu muncul dengan presence kosong. Tidak ada yang kehilangan tempat.
  const kept = host.page.others; run(net, [...rest, back], 1, () => { host.page.others = new Map(); }); run(net, [...rest, back], 1, () => { host.page.others = new Map([...kept].map(([k, e]) => [k, { ...e, presence: {} }])); }); host.page.others = kept;
  run(net, [...rest, back], 1); assert.equal(got(host, 'left'), 1, 'kedipan bukan keluar'); assert.equal(host.party.roster().filter((p) => p.connected).length, 4);
  // Kedipan di sisi tamu tidak menutup sesi, dan tanda terputus baru muncul setelah dua detik.
  rest[1].page.up = false; run(net, [...rest, back], 1); assert.equal(rest[1].party.waiting, ''); run(net, [...rest, back], 1.5); assert.equal(rest[1].party.waiting, 'offline'); rest[1].page.up = true; rest[1].page.dirty = true; run(net, [...rest, back], 1.5); assert.equal(rest[1].party.waiting, ''); assert.equal(rest[1].stage, 'match');
  // Tab tamu disembunyikan: bot menggantikan lalu mengembalikan kendali.
  const others = [...rest, late]; run(net, others, 4.5); assert.equal(got(host, 'left'), 2); run(net, [...others, back], 1); assert.equal(got(host, 'back'), 2);
  // Host menyembunyikan tab, lalu pergi.
  host.party.setHidden(true); run(net, [rest[1]], 0.5); assert.equal(rest[1].party.waiting, 'hidden'); net.drop(host.page); run(net, [rest[1], rest[2]], 9); assert.equal(got(rest[1], 'closed'), 1); assert.equal(rest[1].party.state, 'off');
}

// ---- Pilihan peran dihormati: bot yang menjadi penjaga bila semua orang memilih pengangkat
{
  const net = new Net(), players = gather(net, 3, { team: 5, guard: false }); players[0].party.go(); run(net, players, 7); const { K, Mode, PLAYERS, PLAYER_SIZE } = players[0].m;
  assert(players.every((p) => p.S[K.MyMode] !== Mode.Inside), 'tidak ada orang yang dipaksa menjadi penjaga'); assert.equal(Array.from({ length: 8 }, (_, i) => players[0].S[PLAYERS + i * PLAYER_SIZE + 2] === Mode.Inside && players[0].S[PLAYERS + i * PLAYER_SIZE]).filter(Boolean).length, 1);
}

// ---- Lobi: batas delapan orang, tokoh unik, keluar, dan data jahat
{
  const net = new Net(), players = gather(net, 8, { character: 2 }), looks = players[0].party.roster().map((p) => p.character); assert.equal(new Set(looks).size, 8, 'tokoh unik'); assert.equal(looks[0], 2);
  const ninth = new Player(net, 8, 'Kesembilan'); ninth.party.join('peer0', ninth.profile); run(net, [...players, ninth], 1); assert.equal(ninth.party.error, 'Error.Full');
  players[7].party.leave(); run(net, [...players, ninth], 2.5); assert(ninth.party.joined, 'tempat kosong terisi'); assert.equal(players[0].party.roster().length, 8);
  players[0].party.go(); const all = [...players.slice(0, 7), ninth]; run(net, all, 8); assert(all.every((p) => p.stage === 'match'));
  const evil = net.connect('jahat'), junk = [null, NaN, -1, 1e308, 'x'.repeat(200), [], {}, [[[]]], '<img src=x onerror=1>', true, [1, 2, 3, 4, 5, 6, 7, 8, 9]], any = () => junk[Math.floor(random() * junk.length)];
  const victim = all[3], fake = () => ({ to: any() ?? 'peer0', me: random() < 0.5 ? any() : { n: any(), c: any(), g: any(), k: any() }, in: random() < 0.5 ? any() : [any(), any(), any(), any(), any()], do: random() < 0.5 ? any() : [[any(), any(), any()], any()], host: random() < 0.5 ? any() : { p: any(), s: any(), x: any(), r: any(), m: any() }, game: any(), v: 1 });
  run(net, all, 12, () => { evil.room.presence(fake()); victim.page.mine = { ...victim.page.mine, ...fake(), to: 'peer0' }; victim.page.dirty = true; for (const p of all) p.party.sessions(); });
  const { K } = players[0].m; for (const p of all) assert(p.S.every(Number.isFinite)); assert(players[0].S[K.Pos] > 5); assert.equal(players[0].party.phase, 2);
  // Host palsu mengirim data rusak kepada tamunya.
  const host = net.connect('host-palsu'), guest = new Player(net, 7, 'Tamu', { peer: 'tamu' }); guest.party.leave(); host.room.presence({ v: VERSION, host: { p: 2, m: 7, s: [[1, 'tamu', 'Tamu', 1, 0, 1]] } }); run(net, [guest], 0.5); guest.party.join('host-palsu', guest.profile); run(net, [guest], 0.5); assert.equal(guest.stage, 'match');
  run(net, [guest], 6, () => { host.room.presence({ v: VERSION, host: { p: any(), m: 7, s: random() < 0.5 ? any() : [any(), [1, 'tamu', any(), any(), any(), any()]], r: any(), x: any(), t: any() }, game: { m: 7, s: random() < 0.5 ? any() : btoa(String.fromCharCode(...Array.from({ length: 70 }, () => Math.floor(random() * 256)))), q: [any(), [any(), 1, 2, 3, 4, 5, 6, 7]], a: any(), i: any() } }); if (guest.S) assert(guest.S.every(Number.isFinite)); });
}
rmSync(new URL('web-test/', ROOT), { recursive: true, force: true });
console.log(report.join('\n')); console.log('Main bersama lolos: 9 perjalanan penuh, jalur Tanpa Akhir, main lagi, prediksi, putus dan kembali, batas lobi, data jahat.');
