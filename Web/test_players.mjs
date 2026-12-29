// Pemain tiruan dan jaringan tiruan untuk uji main bersama. Dipakai test_party.mjs dan test_room.mjs.
import assert from 'node:assert/strict';
import { mkdirSync, copyFileSync, rmSync } from 'node:fs';

const ROOT = new URL('../out/', import.meta.url), FRAME = 1 / 60;
const DIR = `web-test-${process.pid}/`; // dua uji boleh berjalan bersamaan
async function load(id) {
  const at = new URL(`${DIR}${id}/`, ROOT); mkdirSync(at, { recursive: true });
  for (const file of ['core.js', 'party.js', 'wasm.js']) copyFileSync(new URL(`web/js/${file}`, ROOT), new URL(file, at));
  return { ...(await import(new URL('core.js', at))), ...(await import(new URL('party.js', at))) };
}
export const modules = await Promise.all(Array.from({ length: 9 }, (_, i) => load(`p${i}`)));
export const { VERSION } = modules[0];
export const cleanUp = () => rmSync(new URL(DIR, ROOT), { recursive: true, force: true });

let seed = 1; export const random = () => { seed = (seed * 16807) % 2147483647; return seed / 2147483647; };

export class Net {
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
export const kinds = (seenBy) => new Set(seenBy.values());
export class Player {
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
export function run(net, players, seconds, each = () => {}) { for (let t = 0; t < seconds; t += FRAME) { net.step(FRAME); for (const p of players) p.frame(FRAME); if (each(t) === true) return t; } return seconds; }
export const got = (player, type) => player.log.filter((event) => event.type === type).length;
export function gather(net, count, options = {}) {
  const players = Array.from({ length: count }, (_, i) => new Player(net, i, `Pemain ${i}`, { guard: i === 1, ...options }));
  assert.equal(players[0].party.open(players[0].profile, { tier: 1, team: options.team ?? 5, level: options.level ?? 0, mode: options.mode ?? 0, rule: options.rule ?? 0, sky: options.sky ?? -1, day: 20815, roof: 4 }), '');
  run(net, players, 5, () => players.slice(1).every((p) => p.party.sessions().length === 1));
  for (const p of players.slice(1)) { const found = p.party.sessions(); assert.equal(found.length, 1); assert.equal(found[0].name, 'Pemain 0'); p.party.join(found[0].peer, p.profile); }
  const wait = run(net, players, 5, () => players.every((p) => p.party.joined && p.party.roster().length === count)); assert(wait < 4, `lobi baru lengkap setelah ${wait} dtk`);
  for (const p of players) { assert(p.party.joined, `${p.name} masuk`); assert.equal(p.party.roster().length, count); }
  return players;
}
export const housePos = (p) => { const { K } = p.m; return [p.S[K.Pos], p.S[K.Pos + 1], p.S[K.Pos + 2]]; };
