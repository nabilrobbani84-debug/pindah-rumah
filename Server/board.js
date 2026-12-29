// Papan peringkat mingguan Balap Waktu. Server tidak percaya waktu kiriman pemain: rekaman inputnya diputar ulang di simulasi
// yang sama (core.wasm), dan waktu hasil hitungan server itulah yang dicatat.
// Yang disimpan: sidik kunci perangkat, tokoh, waktu, dan ukuran tim. Tidak ada nama, alamat, atau teks bebas.
// Batasnya: orang yang menyusun input dengan alat bantu tetap bisa menang; yang dijamin hanya bahwa perjalanannya sungguh mungkin.
import { hexOf } from './room.js';

export const LEVELS = 5, TOP = 20, MAX_TAPE = 240000;
const CHARACTERS = 8, WEEK = 604800, SHIFT = 8 * 3600 - 4 * 86400; // pekan berganti Senin pukul 00.00 WITA
export const weekOf = (seconds) => Math.floor((seconds + SHIFT) / WEEK), weekEnd = (week) => (week + 1) * WEEK - SHIFT;
const KEY = /^[0-9a-f]{32}$/, isWhole = (value, count) => Number.isInteger(value) && value >= 0 && value < count;
const DAILY = 4000, PER_KEY = 8, PER_PLACE = 20, SPAN = 60; // rekaman per hari, dan per pemain serta per alamat jaringan setiap menit

// Memutar satu rekaman di modul yang masih segar, supaya tidak ada sisa dari pemain sebelumnya.
export function replay(core, tape) {
  const wasm = new WebAssembly.Instance(core, {}).exports; wasm.pr_boot();
  const at = wasm.pr_tape_room(tape.length); new Uint8Array(wasm.memory.buffer).set(tape, at);
  const result = wasm.pr_replay(), [level, team, tier, guard] = [0, 1, 2, 3].map((i) => wasm.pr_replay_head(i));
  return result === 1 ? { level, team, tier, guard, seconds: wasm.pr_race(3), medal: wasm.pr_race(4) } : null;
}

// sql(perintah, ...nilai) mengembalikan daftar baris; clock() waktu Unix dalam detik.
export class Board {
  constructor({ sql, core, build, clock }) {
    Object.assign(this, { sql, core, build, clock, seen: new Map() });
    sql('CREATE TABLE IF NOT EXISTS runs (week INTEGER, level INTEGER, who TEXT, seconds REAL, at INTEGER, character INTEGER, team INTEGER, guard INTEGER, tier INTEGER, medal INTEGER, tape TEXT, PRIMARY KEY (week, level, who)) WITHOUT ROWID');
    sql('CREATE INDEX IF NOT EXISTS standing ON runs (week, level, seconds, at)'); sql('CREATE INDEX IF NOT EXISTS tapes ON runs (tape)');
    sql('CREATE TABLE IF NOT EXISTS days (day INTEGER PRIMARY KEY, count INTEGER)');
  }
  // Jatah sederhana di ingatan: alamat jaringan tidak pernah disimpan, dan terlupakan saat server tertidur.
  allow(name, limit) {
    const now = this.clock(); for (const [key, times] of this.seen) if (now - times.at(-1) > SPAN) this.seen.delete(key);
    const times = (this.seen.get(name) ?? []).filter((at) => now - at < SPAN); if (times.length >= limit) return false;
    times.push(now); this.seen.set(name, times); return true;
  }
  async who(key) { return hexOf(`papan/${key}`); }

  async list({ level, key }) {
    if (!isWhole(level, LEVELS) || (key !== undefined && !KEY.test(key))) return { error: 'bad' };
    const week = weekOf(this.clock()), who = key ? await this.who(key) : '';
    const rows = this.sql('SELECT who, character, seconds, team, guard, medal FROM runs WHERE week = ? AND level = ? ORDER BY seconds, at LIMIT ?', week, level, TOP);
    const [{ total }] = this.sql('SELECT COUNT(*) AS total FROM runs WHERE week = ? AND level = ?', week, level);
    return { level, total, left: Math.max(0, Math.round(weekEnd(week) - this.clock())), me: who ? this.standing(week, level, who) : null,
      rows: rows.map((row) => ({ character: row.character, tag: tagOf(row.who), seconds: row.seconds, team: row.team, guard: !!row.guard, medal: row.medal, me: row.who === who })) };
  }
  standing(week, level, who) {
    const [mine] = this.sql('SELECT seconds, at, character FROM runs WHERE week = ? AND level = ? AND who = ?', week, level, who); if (!mine) return null;
    const [{ ahead }] = this.sql('SELECT COUNT(*) AS ahead FROM runs WHERE week = ? AND level = ? AND (seconds < ? OR (seconds = ? AND (at < ? OR (at = ? AND who < ?))))', week, level, mine.seconds, mine.seconds, mine.at, mine.at, who);
    return { rank: ahead + 1, seconds: mine.seconds, tag: tagOf(who), character: mine.character };
  }

  async submit({ key, character, build, tape }, place = '') {
    if (!KEY.test(key ?? '') || !isWhole(character, CHARACTERS) || typeof tape !== 'string' || tape.length > MAX_TAPE * 4 / 3 + 4) return { error: 'bad' };
    if (build !== this.build) return { error: 'old' };
    const who = await this.who(key), day = Math.floor(this.clock() / 86400);
    if (!this.allow(`k${who}`, PER_KEY) || !this.allow(`p${place}`, PER_PLACE)) return { error: 'busy' };
    const [used] = this.sql('SELECT count FROM days WHERE day = ?', day); if ((used?.count ?? 0) >= DAILY) return { error: 'busy' };
    this.sql('INSERT INTO days (day, count) VALUES (?, 1) ON CONFLICT (day) DO UPDATE SET count = count + 1', day);

    let run = null; try { run = replay(this.core, Uint8Array.from(atob(tape), (c) => c.charCodeAt(0))); } catch (error) { console.warn('rekaman ditolak', error?.message); }
    if (!run || !(run.seconds > 0)) return { error: 'bad' };
    // Pekan ditentukan setelah diputar, dan pekan yang sudah lewat dihapus.
    const week = weekOf(this.clock()), print = await hexOf(tape), { level } = run; this.sql('DELETE FROM runs WHERE week < ?', week); this.sql('DELETE FROM days WHERE day < ?', day);
    if (this.sql('SELECT who FROM runs WHERE tape = ? AND who <> ?', print, who).length) return { error: 'bad' }; // perjalanan orang lain
    const before = this.standing(week, level, who), better = !before || run.seconds < before.seconds;
    if (better) this.sql('INSERT OR REPLACE INTO runs (week, level, who, seconds, at, character, team, guard, tier, medal, tape) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)', week, level, who, run.seconds, Math.floor(this.clock()), character, run.team, run.guard, run.tier, run.medal, print);
    return { level, seconds: run.seconds, better, before: before?.seconds ?? 0, me: this.standing(week, level, who) };
  }
}
// Pembeda pemain di papan: empat angka dari sidik kuncinya, misalnya "I Tenri 4821".
const tagOf = (who) => String(parseInt(who.slice(0, 8), 16) % 10000).padStart(4, '0');
