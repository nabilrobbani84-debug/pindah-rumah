// Satu ruang main bersama: meneruskan keadaan terakhir ("presence") tiap halaman ke halaman lain di ruang yang sama.
// Ruang tidak tahu aturan permainan; simulasi tetap di halaman host. Berkas ini tidak bergantung pada Cloudflare, jadi bisa diuji di Node.
//
// Pesan halaman : {t:'hi', v, k, make, p}  salam pertama. k = kunci rahasia halaman, tidak pernah diteruskan ke siapa pun.
//                 {p, a, q}                perubahan keadaan, jumlah pesan yang sudah diterima, dan tanya "masih di sana?".
// Pesan ruang   : {me, all:[[siapa, keadaan]]}  diterima.   {f, p}  perubahan milik f.   {o}  keluar.   {again:1}  kirim ulang semuanya.   {q}  jawaban.
export const PROTOCOL = 1;
// Tanpa huruf hidup supaya tidak membentuk kata, dan tanpa huruf yang mirip angka.
export const LETTERS = 'BCDFGHJKLMNPQRSTVWXZ', CODE = new RegExp(`^[${LETTERS}]{5}$`);
export const Close = { Bad: 4400, Full: 4403, NoRoom: 4404, Taken: 4409, Replaced: 4410, Old: 4426, Flood: 4429 };

const PUBLIC = ['v', 'to', 'host', 'game'], PRIVATE = ['me', 'in', 'do'], KEYS = [...PUBLIC, ...PRIVATE]; // PRIVATE hanya sampai ke halaman yang dituju `to`
const MAX_PEOPLE = 8, MAX_TEXT = 6000, MAX_STATE = 4096, GRACE = 30, HELLO_WITHIN = 10;
const RATE = 60, BURST = 180;            // pesan per detik per halaman; permainan biasa memakai sekitar 25
const LATE_AFTER = 1.2, IN_FLIGHT = 4;   // halaman yang tertinggal selama ini hanya dikirimi keadaan terakhir

const size = (value) => new TextEncoder().encode(JSON.stringify(value)).length;
async function nameOf(code, key) {
  const sum = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(`${code}/${key}`));
  return Array.from(new Uint8Array(sum, 0, 8), (b) => b.toString(16).padStart(2, '0')).join('');
}

// Sambungan (conn) disediakan pembungkusnya: send(teks), close(kode), dan keep(catatan) yang bertahan bila ruang ditidurkan.
export class Room {
  constructor(code, clock) { this.code = code; this.clock = clock; this.people = new Map(); this.waiting = new Map(); this.entering = new Set(); this.maker = ''; this.emptyAt = -Infinity; }

  // Ruang yang ditidurkan bangun dengan sambungan lama tetapi tanpa ingatan, jadi semua diminta mengirim ulang.
  wake(conns) {
    for (const [conn, note] of conns) {
      if (!note?.peer) { conn.close(Close.Bad); continue; }
      if (note.maker) this.maker = note.peer;
      this.people.set(note.peer, this.person(conn, {}));
    }
    for (const { conn } of this.people.values()) conn.send('{"again":1}');
  }
  person(conn, state) { return { conn, state, tokens: BURST, at: this.clock(), acked: 0, sentAt: [], late: new Map() }; }
  find(conn) { for (const [peer, person] of this.people) if (person.conn === conn) return [peer, person]; return []; }

  open(conn) {
    const now = this.clock(); for (const [other, since] of this.waiting) if (now - since > HELLO_WITHIN) { this.waiting.delete(other); other.close(Close.Bad); }
    if (this.waiting.size >= MAX_PEOPLE * 2) { conn.close(Close.Full); return; }
    this.waiting.set(conn, now);
  }

  async message(conn, text) {
    let data = null; if (typeof text === 'string' && text.length <= MAX_TEXT) try { data = JSON.parse(text); } catch { /* ditolak di bawah */ }
    const [peer, person] = this.find(conn);
    if (!data || typeof data !== 'object' || Array.isArray(data)) { this.refuse(conn, Close.Bad); return; }
    if (!person) { if (this.waiting.has(conn)) await this.hello(conn, data); return; }
    const now = this.clock(); person.tokens = Math.min(BURST, person.tokens + (now - person.at) * RATE); person.at = now;
    if (--person.tokens < 0) { this.refuse(conn, Close.Flood); return; }
    if (Number.isInteger(data.a)) this.acknowledge(person, data.a);
    if (data.p !== undefined && !this.change(peer, person, data.p)) { this.refuse(conn, Close.Bad); return; }
    if (data.q) this.post(person, { q: 1 });
  }

  async hello(conn, { t, v, k, make, p }) {
    if (t !== 'hi' || typeof k !== 'string' || k.length < 16 || k.length > 64) { this.refuse(conn, Close.Bad); return; }
    if (v !== PROTOCOL) { this.refuse(conn, Close.Old); return; }
    this.waiting.delete(conn); this.entering.add(conn); // salam kedua dari sambungan yang sama diabaikan
    const peer = await nameOf(this.code, k); if (!this.entering.delete(conn)) return; // terputus selagi namanya dihitung
    const old = this.people.get(peer), others = this.people.size - (old ? 1 : 0), now = this.clock();
    if (make && others > 0 && this.maker !== peer) { conn.close(Close.Taken); return; }
    if (!make && !old && others === 0 && now - this.emptyAt > GRACE) { conn.close(Close.NoRoom); return; }
    if (others >= MAX_PEOPLE) { conn.close(Close.Full); return; }
    const state = this.merge({}, p ?? {}); if (!state) { conn.close(Close.Bad); return; }
    if (make) this.maker = peer;
    if (old) { this.people.delete(peer); this.tell(peer, { o: peer }); old.conn.close(Close.Replaced); }
    const person = this.person(conn, state); this.people.set(peer, person); conn.keep({ peer, maker: this.maker === peer });
    this.post(person, { me: peer, all: [...this.people].filter(([other]) => other !== peer).map(([other, { state: theirs }]) => [other, this.view(theirs, peer)]) });
    for (const [other, them] of this.people) if (other !== peer) this.post(them, { f: peer, p: this.view(state, other) });
  }

  merge(state, patch) {
    if (typeof patch !== 'object' || patch === null || Array.isArray(patch)) return null;
    const next = { ...state }; for (const key of KEYS) if (Object.hasOwn(patch, key)) { if (patch[key] === null) delete next[key]; else next[key] = patch[key]; }
    return size(next) <= MAX_STATE ? next : null;
  }
  view(state, viewer) { return Object.fromEntries(Object.entries(state).filter(([key]) => PUBLIC.includes(key) || state.to === viewer)); }

  change(peer, person, patch) {
    const before = person.state, after = this.merge(before, patch); if (!after) return false;
    person.state = after; const touched = KEYS.filter((key) => Object.hasOwn(patch, key));
    for (const [other, them] of this.people) {
      if (other === peer) continue;
      const mine = after.to === other, was = before.to === other;
      const keys = mine && !was ? [...new Set([...touched, ...PRIVATE])] : was && !mine ? [...touched.filter((key) => PUBLIC.includes(key)), ...PRIVATE] : touched.filter((key) => mine || PUBLIC.includes(key));
      if (keys.length) this.deliver(other, them, peer, keys);
    }
    return true;
  }
  // Yang tertinggal jauh tidak dikirimi antrean lama: cukup keadaan terakhir begitu ia menyusul.
  deliver(viewer, them, from, keys) {
    if (this.behind(them)) { const late = them.late.get(from) ?? new Set(); for (const key of keys) late.add(key); them.late.set(from, late); return; }
    const state = this.view(this.people.get(from).state, viewer); this.post(them, { f: from, p: Object.fromEntries(keys.map((key) => [key, state[key] ?? null])) });
  }
  behind(person) { return person.sentAt.length > IN_FLIGHT && this.clock() - person.sentAt[0] > LATE_AFTER; }
  acknowledge(person, count) {
    const fresh = Math.min(count - person.acked, person.sentAt.length); if (fresh <= 0) return;
    person.acked += fresh; person.sentAt.splice(0, fresh); if (!person.late.size || this.behind(person)) return;
    const late = person.late, [viewer] = this.find(person.conn); person.late = new Map();
    for (const [from, keys] of late) if (this.people.has(from)) this.deliver(viewer, person, from, [...keys]);
  }

  post(person, message) { person.sentAt.push(this.clock()); person.conn.send(JSON.stringify(message)); }
  tell(except, message) { for (const [peer, person] of this.people) if (peer !== except) this.post(person, message); }
  refuse(conn, code) { conn.close(code); this.closed(conn); }
  closed(conn) {
    this.waiting.delete(conn); this.entering.delete(conn); const [peer, person] = this.find(conn); if (!person) return;
    this.people.delete(peer); for (const other of this.people.values()) other.late.delete(peer);
    if (this.people.size) this.tell('', { o: peer }); else this.emptyAt = this.clock();
  }
}
