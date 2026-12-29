// Main bersama lewat saluran `room` milik claude.ai: semua orang yang sedang membuka halaman ini.
// Satu halaman menjadi host dan menjalankan PRSimCore; halaman lain hanya mengirim input dan menampilkan snapshot.
// Semua data dikirim sebagai "presence", yaitu keadaan terakhir tiap halaman. Pesan bisa hilang, jadi kejadian sesaat
// diberi nomor urut dan diulang sampai diterima. Isi dari halaman lain tidak dipercaya dan selalu diperiksa.
import { core, lobby, SessionPhase, JoinErrors, K, MAX_PLAYERS, Levels, Modes, RACE, DAILY, CHALLENGE, ENDLESS, Rules, ROUTES, legCode, coreMode, Weathers, CHARACTERS, WEAR_PER_KIND } from './core.js';

export const VERSION = 6;
const SEND_EVERY = 0.05, IDLE_EVERY = 1, AWAY_AFTER = 3, GONE_AFTER = 3, HOST_LOST_AFTER = 8, OFFLINE_AFTER = 2;
const list = (value, max) => (Array.isArray(value) ? value.slice(0, max) : []);
const number = (value, low, high, other = low) => (Number.isFinite(value) ? Math.min(high, Math.max(low, value)) : other);
const whole = (value, low, high, other = low) => Math.trunc(number(value, low, high, other));
const words = (value, max = 24) => (typeof value === 'string' ? [...value].slice(0, max).join('') : '');
const short = (value) => Math.round(value * 100) / 100;
const wearing = (value) => [0, 1].map((i) => whole(list(value, 2)[i], 0, WEAR_PER_KIND - 1)); // sarung dan tutup kepala
const SHARED = ['seconds', 'itemsUp', 'itemFalls', 'grandmaFalls', 'collapses', 'callouts', 'integrity', 'herd', 'people', 'storm', 'legs', 'meters']; // fakta perjalanan yang sama untuk semua orang

export function makeParty(room, key) {
  let state = 'off'; // off, host, guest
  let profile = { name: '', character: 0, guard: false, wear: [0, 0] }, setup = { tier: 1, team: 5, level: 0, mode: 0, rule: 0, sky: -1, day: 0, roof: 0 };
  let now = 0, offline = 0, sinceSend = 0, dirty = true, hidden = false, match = 0, score = null, facts = null, events = [];
  // Host
  const members = new Map(), refused = new Map();
  let cues = [], cueId = 0;
  // Tamu
  let hostPeer = '', seen = false, lost = 0, info = null, joined = -1, playing = false, shownScore = false, lastCode = '', lastCue = -1, heard = 0;
  let input = [0, 0, -1, 0], sentInput = '', inputId = 0, actions = [], actionId = 0;
  const sentAt = new Map();

  const self = () => room.peers().find((peer) => peer.sameTab)?.peer ?? '';
  const publish = (patch) => { room.presence(patch).catch((error) => console.warn('room', error?.code)); };
  // Setelah sambungan berkedip, orang bisa muncul lagi dengan presence kosong sampai kabarnya tiba. Itu bukan tanda keluar.
  const spoke = (peer) => peer?.kind === 'viewer' && peer.presence?.v === VERSION;
  const connected = () => { try { return room.connected(); } catch { return false; } };

  // ---- Host
  function admit(peer) {
    const wait = refused.get(peer.peer); if (wait && now < wait.retry) return null;
    const me = peer.presence.me ?? {}, token = `${words(peer.by ?? '', 80)}/${words(me.k, 40)}`, slot = lobby.join(words(me.n), token);
    dirty = true;
    if (slot < 0) { refused.set(peer.peer, { error: -1 - slot, retry: now + 1 }); return null; }
    refused.delete(peer.peer);
    const member = { peer: peer.peer, slot, name: lobby.slots().find((other) => other.slot === slot)?.name ?? '', wear: wearing(me.w), input: -1, at: now, heard: now, missing: 0, away: false, done: list(peer.presence.do, 8).reduce((most, row) => Math.max(most, whole(row?.[0], 0, 1e9, 0)), 0) };
    members.set(peer.peer, member);
    if (lobby.phase() === SessionPhase.InMatch) { core.person(slot, true); events.push({ type: 'back', name: member.name }); }
    return member;
  }
  function hear(member, { me, in: moves, do: requests }) {
    if (lobby.phase() === SessionPhase.Lobby && me) {
      const character = whole(me.c, 0, CHARACTERS - 1), wear = wearing(me.w), wish = `${character}${!!me.g}${wear}`;
      if (member.wish !== wish) { member.wish = wish; member.wear = wear; lobby.character(member.slot, character); lobby.guard(member.slot, !!me.g); dirty = true; }
    }
    const row = list(moves, 5), id = whole(row[0], 0, 1e9, -1);
    if (id >= 0 && id !== member.input) {
      member.input = id; member.at = member.heard = now;
      if (member.away) { member.away = false; core.person(member.slot, true); events.push({ type: 'back', name: member.name }); dirty = true; }
      core.remote(member.slot, number(row[1], -1, 1, 0), number(row[2], -1, 1, 0), number(row[3], -1, 1, -1), whole(row[4], 0, 31, 0));
    }
    for (const request of list(requests, 8)) {
      const id = whole(request?.[0], 0, 1e9, 0); if (id <= member.done) continue;
      member.done = id; core.remoteDo(member.slot, whole(request[1], 0, 3, 0), whole(request[2], -1, 9, -1));
    }
  }
  function hostTick(dt) {
    const me = self(), here = new Map(), running = lobby.phase() === SessionPhase.InMatch;
    for (const peer of room.peers()) {
      if (peer.sameTab || peer.kind !== 'viewer' || !me || peer.presence?.to !== me) continue;
      here.set(peer.peer, peer);
      const member = members.get(peer.peer) ?? admit(peer);
      if (member) { member.missing = 0; hear(member, peer.presence); }
    }
    for (const peer of refused.keys()) if (!here.has(peer)) { refused.delete(peer); dirty = true; }
    for (const member of [...members.values()]) {
      // Halaman yang masih ada tetapi memilih keluar langsung dilepas; yang hilang diberi jeda karena sambungan bisa berkedip.
      const stillOpen = room.peers().some((peer) => peer.peer === member.peer && spoke(peer));
      if (!here.has(member.peer) && connected()) member.missing += dt;
      if (member.missing > 0 && (stillOpen || member.missing > GONE_AFTER)) {
        members.delete(member.peer); dirty = true;
        if (stillOpen) lobby.leave(member.slot); else lobby.drop(member.slot);
        if (running && !member.away) { core.person(member.slot, false); events.push({ type: 'left', name: member.name }); }
      } else if (running && !member.away && now - member.heard > AWAY_AFTER) {
        member.away = true; core.person(member.slot, false); events.push({ type: 'left', name: member.name }); dirty = true;
      }
    }
    const before = lobby.phase(), second = Math.ceil(lobby.countdown());
    if (lobby.step(dt)) {
      dirty = true;
      if (lobby.phase() === SessionPhase.InMatch) {
        match = whole(Math.random() * 1e9, 1, 1e9); score = facts = null; cues = [];
        for (const member of members.values()) member.heard = now + 5; // beri waktu memuat
        events.push({ type: 'start', slot: 0, ...setup, members: roster() });
      }
    }
    if (before !== lobby.phase() || second !== Math.ceil(lobby.countdown())) dirty = true;
  }
  const slotWear = (slot) => (slot === 0 ? profile.wear : [...members.values()].find((member) => member.slot === slot)?.wear ?? [0, 0]);
  const slotPeer = (slot) => (slot === 0 ? self() : [...members.values()].find((member) => member.slot === slot)?.peer ?? '');
  function hostPresence() {
    const phase = lobby.phase(), running = phase === SessionPhase.InMatch;
    return {
      host: {
        p: phase, c: Math.max(0, Math.ceil(lobby.countdown())), t: setup.tier, n: setup.team, l: setup.level, o: setup.mode, u: setup.rule, y: setup.sky, d: setup.day, f: setup.roof, m: match, h: hidden, r: score, w: facts,
        s: lobby.slots().map((p) => [p.slot, slotPeer(p.slot), p.name, p.character, (running || phase === SessionPhase.Results ? p.isGuard : p.wantsGuard) ? 1 : 0, p.connected ? 1 : 0, ...slotWear(p.slot)]),
        x: [...refused].slice(0, 8).map(([peer, { error }]) => [peer, error]),
      },
      game: match && phase >= SessionPhase.InMatch ? {
        m: match, s: core.snapshot(), i: core.state()[K.GuardItem], q: cues.map(({ row }) => row),
        a: [...members.values()].filter((member) => member.input >= 0).map((member) => [member.slot, member.input, Math.round((now - member.at) * 1000)]),
      } : null,
    };
  }

  // ---- Tamu
  function readHost(host) {
    const slots = list(host.s, MAX_PLAYERS).map((row) => ({ slot: whole(row?.[0], 0, 7), peer: words(row?.[1], 64), name: words(row?.[2]), character: whole(row?.[3], 0, CHARACTERS - 1), guard: !!row?.[4], connected: !!row?.[5], wear: wearing(row?.slice?.(6)) }));
    const error = list(host.x, 8).find((row) => row?.[0] === self());
    return { phase: whole(host.p, 0, 3), countdown: whole(host.c, 0, 9), tier: whole(host.t, 1, 3), team: whole(host.n, 4, 8, 5), level: whole(host.o, 0, Modes.length - 1) === ENDLESS ? whole(host.l, legCode(0, 0), legCode(ROUTES - 1, 0)) : whole(host.l, 0, Levels.length - 1), mode: whole(host.o, 0, Modes.length - 1), rule: whole(host.u, 0, Rules.length - 1), sky: whole(host.y, -1, Weathers.length - 1), day: whole(host.d, 0, 1e6), roof: whole(host.f, 0, WEAR_PER_KIND - 1), facts: list(host.w, 32), match: whole(host.m, 0, 1e9), hidden: !!host.h, score: readScore(host.r), slots, error: error ? JoinErrors[whole(error[1], 1, 4)] : '' };
  }
  const readScore = (row) => (Array.isArray(row) && row.length === 14 ? { time: number(row[0], 0, 1e5), house: number(row[1], 0, 1e5), furniture: number(row[2], 0, 1e5), grandma: number(row[3], 0, 1e5), teamwork: number(row[4], 0, 1e5), total: number(row[5], 0, 1e6), stars: whole(row[6], 0, 5), next: !!row[7], seconds: number(row[8], 0, 1e5),
    race: { items: number(row[9], 0, 1e4), grandma: number(row[10], 0, 1e4), house: number(row[11], 0, 1e4), total: number(row[12], 0, 1e5), medal: whole(row[13], 0, 3) } } : null);
  // Fakta perjalanan untuk slot sendiri: yang dipakai bersama, lalu hitungan terpeleset dan terseret per slot.
  function readTrip({ facts: row, score: won, tier, level, mode, rule, day, slots }) {
    const own = (from) => whole(row[SHARED.length + from + joined], 0, 1e4), shared = Object.fromEntries(SHARED.map((name, i) => [name, whole(row[i], 0, 65535)]));
    return { ...shared, mode: coreMode(mode), level: core.look(level), rule: mode === CHALLENGE ? rule : 0, tier, day: mode === DAILY || mode === CHALLENGE ? day : 0, stars: won.stars, medal: mode === RACE ? won.race.medal : 0, score: won.total, guard: slots.find((p) => p.slot === joined)?.guard ? 1 : 0, slips: own(0), swept: own(MAX_PLAYERS) };
  }
  function guestTick(dt) {
    const peer = room.peers().find((other) => other.peer === hostPeer), host = peer?.presence?.host;
    if (!host || typeof host !== 'object') {
      if (connected()) lost += dt; else lost += dt / 3; // sambungan sendiri yang putus ditunggu lebih lama
      // Host yang masih membuka halaman tetapi menutup sesinya langsung diketahui; sambungan yang putus ditunggu dulu.
      if ((seen && spoke(peer) && connected()) || lost > HOST_LOST_AFTER) { leave(); events.push({ type: 'closed' }); }
      return;
    }
    lost = 0; seen = true; info = readHost(host);
    const mine = info.slots.find((other) => other.peer === self()); joined = mine ? mine.slot : -1;
    if (joined >= 0 && info.phase === SessionPhase.InMatch && info.match !== match) {
      match = info.match; playing = true; shownScore = false; lastCode = ''; lastCue = -1; heard = now; sentAt.clear();
      core.startGuest(joined, info.level);
      events.push({ type: 'start', slot: joined, tier: info.tier, team: info.team, level: info.level, mode: info.mode, rule: info.rule, sky: info.sky, day: info.day, roof: info.roof, members: roster() });
    }
    const game = peer.presence.game;
    if (playing && game && game.m === match && typeof game.s === 'string' && game.s !== lastCode) {
      const ack = list(game.a, 8).find((row) => row?.[0] === joined), sent = ack ? sentAt.get(ack[1]) : undefined;
      if (core.receive(game.s, sent === undefined ? -1 : sent + number(ack[2], 0, 2000) / 1000, whole(game.i, -1, 7))) { lastCode = game.s; heard = now; }
      const fresh = list(game.q, 16).filter((row) => Array.isArray(row) && row.length === 8 && row.every(Number.isFinite));
      for (const row of fresh) if (row[0] > lastCue && lastCue >= 0) events.push({ type: 'cue', cue: { type: row[1], a: row[2], b: row[3], value: row[4], pos: row.slice(5) } });
      lastCue = Math.max(lastCue, 0, ...fresh.map((row) => row[0]));
    }
    if (playing && info.phase === SessionPhase.Results && info.score && info.match === match && !shownScore) { shownScore = true; events.push({ type: 'results', score: info.score, trip: readTrip(info) }); }
    if (playing && info.phase < SessionPhase.InMatch) { playing = false; events.push({ type: 'lobby' }); }
  }
  function guestPresence() {
    const patch = { to: hostPeer, me: { n: profile.name, c: profile.character, g: profile.guard, k: key, w: profile.wear } };
    if (playing) {
      sentAt.set(++inputId, core.clock); if (sentAt.size > 80) sentAt.delete(sentAt.keys().next().value);
      patch.in = [inputId, ...input]; patch.do = actions;
      sentInput = String(input);
    } else { patch.in = null; patch.do = null; }
    return patch;
  }

  function roster() {
    if (state === 'host') { const running = lobby.phase() >= SessionPhase.InMatch; return lobby.slots().map((p) => ({ ...p, guard: running ? p.isGuard : p.wantsGuard, me: p.slot === 0, host: p.slot === 0, wear: slotWear(p.slot) })); }
    return (info?.slots ?? []).map((p) => ({ ...p, me: p.slot === joined, host: p.peer === hostPeer }));
  }
  function reset() { members.clear(); refused.clear(); cues = []; score = facts = null; match = 0; info = null; joined = -1; playing = false; seen = false; lost = 0; actions = []; input = [0, 0, -1, 0]; dirty = true; }
  function leave() { state = 'off'; reset(); publish({ v: VERSION, to: null, me: null, in: null, do: null, host: null, game: null }); }

  return {
    get state() { return state; },
    get online() { return connected(); },
    get phase() { return state === 'host' ? lobby.phase() : info?.phase ?? SessionPhase.Lobby; },
    get countdown() { return state === 'host' ? Math.ceil(lobby.countdown()) : info?.countdown ?? 0; },
    get setup() { return state === 'guest' && info ? { tier: info.tier, team: info.team, level: info.level, mode: info.mode, rule: info.rule, sky: info.sky, day: info.day, roof: info.roof } : setup; },
    get joined() { return state === 'host' || joined >= 0; },
    get error() { return state === 'guest' && joined < 0 ? info?.error ?? '' : ''; },
    get hostPeer() { return hostPeer; },
    // Alasan tamu sedang menunggu di tengah pertandingan.
    get waiting() { return state !== 'guest' || !playing || info?.phase !== SessionPhase.InMatch ? '' : offline > OFFLINE_AFTER ? 'offline' : info.hidden ? 'hidden' : now - heard > 2 ? 'slow' : ''; },
    roster,
    // Sesi yang sedang dibuka orang lain.
    sessions() {
      return room.peers().filter((peer) => !peer.sameTab && spoke(peer) && peer.presence.host && typeof peer.presence.host === 'object')
        .map((peer) => { const host = readHost(peer.presence.host); return { peer: peer.peer, name: host.slots.find((p) => p.peer === peer.peer)?.name ?? '', count: host.slots.length, playing: host.phase === SessionPhase.InMatch }; });
    },
    open(next, options) {
      reset(); profile = { ...next }; setup = { ...options }; hostPeer = '';
      lobby.open(); const slot = lobby.join(profile.name, 'host');
      if (slot < 0) return JoinErrors[-1 - slot];
      state = 'host'; lobby.character(0, profile.character); lobby.guard(0, profile.guard);
      publish({ v: VERSION, to: null, me: null, in: null, do: null });
      return '';
    },
    join(peer, next) { reset(); profile = { ...next }; hostPeer = peer; state = 'guest'; publish({ v: VERSION, host: null, game: null, ...guestPresence() }); }, // sekaligus: halaman tanpa `to` dianggap memilih keluar
    leave,
    setProfile(next) { profile = { ...profile, ...next }; dirty = true; if (state === 'host') { lobby.character(0, profile.character); lobby.guard(0, profile.guard); } },
    setSetup(next) { setup = { ...setup, ...next }; dirty = true; },
    go() { dirty = true; return state === 'host' && lobby.go(0, setup.team); },
    // trips[slot] = core.trip(slot) untuk setiap slot.
    finish(result, trips) { if (state !== 'host') return; facts = [...SHARED.map((name) => trips[0][name]), ...trips.map((trip) => trip.slips), ...trips.map((trip) => trip.swept)]; score = [result.time, result.house, result.furniture, result.grandma, result.teamwork, result.total, result.stars, result.next ? 1 : 0, short(result.seconds), result.race.items, result.race.grandma, short(result.race.house), short(result.race.total), result.race.medal]; lobby.finish(); dirty = true; },
    reopen() { if (state !== 'host') return; lobby.reopen(); match = 0; score = facts = null; dirty = true; },
    setHidden(value) { hidden = value; input = [0, 0, input[2], 0]; dirty = true; this.send(0); },
    move(x, y, lift, brace, interact, push, turn = 0) { input = [short(x), short(y), lift, (brace ? 1 : 0) | (interact ? 2 : 0) | (push ? 4 : 0) | (turn < 0 ? 8 : turn > 0 ? 16 : 0)]; },
    act(kind, value = -1) { actions = [...actions, [++actionId, kind, value]].slice(-6); dirty = true; }, // 1 pegang, 2 lepas, 3 aba-aba
    cue(q) { if (state === 'host' && match) cues.push({ at: now, row: [++cueId, q.type, q.a, q.b, short(q.value), ...q.pos.map(short)] }); },
    // Panggil di awal frame. Mengembalikan kejadian yang perlu ditampilkan.
    tick(dt) {
      now += dt; events = []; offline = connected() ? 0 : offline + dt;
      if (state === 'host') hostTick(dt); else if (state === 'guest') guestTick(dt);
      return events;
    },
    // Panggil di akhir frame.
    send(dt) {
      if (state === 'off') return;
      sinceSend += dt; cues = cues.filter((cue) => now - cue.at < 1.2).slice(-14);
      const busy = state === 'host' ? match > 0 : playing, eager = dirty || (state === 'guest' && playing && String(input) !== sentInput);
      if (sinceSend < (eager ? 0.033 : busy ? SEND_EVERY : IDLE_EVERY) && dt > 0) return;
      sinceSend = 0; dirty = false; publish(state === 'host' ? hostPresence() : guestPresence());
    },
  };
}
