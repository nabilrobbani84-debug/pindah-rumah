// Ruang main bersama lewat server sendiri (Server/room.js), untuk halaman yang dibuka di luar claude.ai.
// Bentuknya sama dengan `room` claude.ai, jadi party.js tidak perlu tahu ia sedang memakai yang mana.
// Sambungan yang putus dicoba lagi sendiri dengan nama yang sama, sehingga tempat di sesi tidak hilang.
export const PROTOCOL = 1, LETTERS = 'BCDFGHJKLMNPQRSTVWXZ';
export const Close = { Bad: 4400, Full: 4403, NoRoom: 4404, Taken: 4409, Replaced: 4410, Old: 4426, Flood: 4429 };
const LIMIT = 4096, JAM = 12000, QUIET = 2.5, DEAD = 5, REPORT = 0.4, FIRST = 10, GIVE_UP = 60, WAIT = [0.3, 0.6, 1.2, 2.5, 4], SPACING = 0.03;
const real = { now: () => performance.now() / 1000, after: (seconds, run) => { const id = setTimeout(run, seconds * 1000); return () => clearTimeout(id); }, socket: (url) => new WebSocket(url) };

export function newCode() {
  let code = ''; while (code.length < 5) for (const b of crypto.getRandomValues(new Uint8Array(8))) if (b < 240 && code.length < 5) code += LETTERS[b % 20];
  return code;
}
// Kode yang diketik orang: huruf kecil, spasi, dan tanda hubung dimaafkan. Hasilnya kosong bila bukan kode.
export function readCode(text) { const code = String(text ?? '').toUpperCase().replace(/[\s-]/g, ''); return code.length === 5 && [...code].every((c) => LETTERS.includes(c)) ? code : ''; }
export function roomUrl(server, code) { const url = new URL(`/room/${code}`, server); url.protocol = url.protocol === 'http:' ? 'ws:' : 'wss:'; return url.href; }

// ready() dipanggil sekali saat pertama tersambung; trouble(alasan) sekali bila ruang ini tidak bisa dipakai lagi.
export function makeRelay(server, { code, make, key, ready = () => {}, trouble = () => {} }, tools = {}) {
  const { now, after, socket } = { ...real, ...tools }, url = roomUrl(server, code), wake = () => { if (!up && !ended) retry(true); };
  let ws = null, up = false, ended = false, me = '', entered = false, tries = 0, lostAt = now(), stopTimer = null, stopWatch = null, stopFlush = null, stopReport = null;
  let mine = {}, sent = new Map(), others = new Map(), shown = null, received = 0, told = 0, heardAt = 0, askedAt = -1, sentAt = -1;

  const entry = (peer, presence, sameTab) => Object.freeze({ peer, by: peer, isMe: sameTab, sameTab, kind: 'viewer', guest: false, presence, updatedAt: 0 });
  const merge = (state, patch) => { const next = { ...state }; for (const [key, value] of Object.entries(patch ?? {})) if (value === null) delete next[key]; else next[key] = value; return next; };
  function end(reason) { if (ended) return; ended = true; up = false; stopTimer?.(); stopWatch?.(); stopFlush?.(); stopReport?.(); globalThis.removeEventListener?.('online', wake); try { ws?.close(1000); } catch { /* sudah tertutup */ } if (reason) trouble(reason); }

  function connect() {
    let line; try { line = socket(url); } catch { dropped(0); return; } // misalnya halaman https dengan server http
    ws = line; received = told = 0; askedAt = -1; heardAt = now();
    line.onopen = () => { if (ws === line) { sent = new Map(Object.entries(mine).map(([k, v]) => [k, JSON.stringify(v)])); line.send(JSON.stringify({ t: 'hi', v: PROTOCOL, k: key, make, p: mine })); } };
    line.onmessage = ({ data }) => { if (ws === line) { heardAt = now(); askedAt = -1; let message = null; try { message = JSON.parse(data); } catch { return; } hear(message); } };
    line.onclose = ({ code: why }) => { if (ws === line) dropped(why); };
    line.onerror = () => {}; // selalu disusul onclose
    stopWatch?.(); watch(line);
  }
  // Jaringan ponsel bisa mati tanpa kabar. Bila sepi, tanya; bila tetap tidak ada jawaban, sambung ulang.
  function watch(line) {
    stopWatch = after(1, () => {
      if (ws !== line || ended) return; const t = now();
      if (askedAt >= 0 ? t - askedAt > DEAD : !up && t - heardAt > 2 * DEAD) { try { line.close(4000); } catch { /* sudah tertutup */ } dropped(0); return; }
      if (up && askedAt < 0 && t - heardAt > QUIET) { askedAt = t; line.send(`{"a":${received},"q":1}`); told = received; }
      watch(line);
    });
  }
  function dropped(why) {
    if (ended) return; if (up) lostAt = now(); up = false; ws = null; stopWatch?.();
    // Server yang baru menyala belum mengenal ruang ini sampai pembuatnya kembali, jadi yang sudah pernah masuk mencoba lagi dulu.
    const reason = { [Close.Full]: 'full', [Close.Taken]: 'taken', [Close.Replaced]: 'replaced', [Close.Old]: 'old', [Close.Bad]: 'bad', [Close.NoRoom]: entered ? '' : 'missing' }[why] ?? '';
    if (reason) { end(reason); return; }
    if (now() - lostAt > (entered ? GIVE_UP : FIRST)) { end(entered ? 'lost' : 'unreachable'); return; }
    retry(false);
  }
  function retry(soon) { stopTimer?.(); if (ws && soon) return; stopTimer = after(soon ? 0 : WAIT[Math.min(tries++, WAIT.length - 1)], () => { if (!ended && !ws) connect(); }); }

  function hear(message) {
    if (typeof message !== 'object' || message === null) return;
    received++;
    if (typeof message.me === 'string') { me = message.me; received = 1; others = new Map((Array.isArray(message.all) ? message.all : []).map(([peer, state]) => [String(peer), entry(String(peer), merge({}, state), false)])); shown = null; up = true; tries = 0; if (!entered) { entered = true; ready(); } flush(); }
    else if (message.again) { received = 0; sent.clear(); flush(true); }
    else if (typeof message.f === 'string') { others.set(message.f, entry(message.f, merge(others.get(message.f)?.presence, message.p), false)); shown = null; }
    else if (typeof message.o === 'string') { others.delete(message.o); shown = null; }
    // Laporan terima biasanya menumpang kiriman sendiri; yang sedang diam melapor sendiri, supaya server tahu ia tidak tertinggal.
    if (up && received - told >= 12) report(); else if (up && received > told) stopReport ??= after(REPORT, report);
  }
  function report() { stopReport?.(); stopReport = null; if (up && received > told) { told = received; ws.send(`{"a":${received}}`); } }
  // Hanya bagian yang berubah yang dikirim. Bila salurannya macet, yang lama ditimpa keadaan terbaru, tidak diantrekan.
  function flush(all = false) {
    if (!up || ws.bufferedAmount > JAM) return;
    const wait = SPACING - (now() - sentAt); if (wait > 0.002 && !all) { stopFlush ??= after(wait, () => { stopFlush = null; flush(); }); return; }
    const patch = {}; let changed = all;
    for (const [name, value] of Object.entries(mine)) { const text = JSON.stringify(value); if (sent.get(name) !== text) { sent.set(name, text); patch[name] = value; changed = true; } }
    for (const name of [...sent.keys()]) if (!(name in mine)) { sent.delete(name); patch[name] = null; changed = true; }
    if (!changed) return; sentAt = now(); told = received; ws.send(JSON.stringify({ p: patch, a: received }));
  }

  globalThis.addEventListener?.('online', wake); connect();
  return {
    code,
    connected: () => up,
    peers: () => (shown ??= Object.freeze([entry(me, mine, true), ...others.values()])),
    presence(patch) {
      const next = merge(mine, JSON.parse(JSON.stringify(patch)));
      if (new TextEncoder().encode(JSON.stringify(next)).length > LIMIT) return Promise.reject(Object.assign(new Error('keadaan terlalu besar'), { code: 'invalid_argument' }));
      mine = next; shown = null; flush(); return Promise.resolve();
    },
    onPeers: () => () => {},
    leave: () => { flush(true); end(''); }, // yang lain langsung tahu halaman ini pamit, bukan terputus
  };
}
