// Pintu masuk Cloudflare Workers: /room/KODE menjadi sambungan WebSocket ke satu Durable Object per ruang.
// Halaman gimnya sendiri disajikan dari aset statis (lihat wrangler.jsonc). Tidak ada kunci rahasia di sini maupun di browser.
import { Room, CODE, Close } from './room.js';

const MAX_SOCKETS = 24;
const reply = (status, text) => new Response(text, { status, headers: { 'content-type': 'text/plain; charset=utf-8', 'x-content-type-options': 'nosniff' } });

// Hanya halaman gim yang boleh memakai server ini, supaya jatah gratisnya tidak dihabiskan situs lain.
export function allowed(request, env) {
  const origin = request.headers.get('origin'); if (!origin) return false;
  return origin === new URL(request.url).origin || (env.ORIGINS ?? '').split(',').map((one) => one.trim()).filter(Boolean).includes(origin);
}

export default {
  async fetch(request, env) {
    const [, place, code = ''] = new URL(request.url).pathname.split('/');
    if (place !== 'room') return reply(404, 'Tidak ada');
    if (!CODE.test(code)) return reply(404, 'Kode tidak dikenal');
    if (request.headers.get('upgrade') !== 'websocket') return reply(426, 'Butuh WebSocket');
    if (!allowed(request, env)) return reply(403, 'Asal halaman tidak diizinkan');
    return env.ROOMS.get(env.ROOMS.idFromName(code)).fetch(request);
  },
};

// Memakai Hibernation API: ruang yang sepi ditidurkan tanpa memutus sambungan dan tanpa menghabiskan jatah waktu.
export class RoomObject {
  constructor(ctx) { this.ctx = ctx; this.conns = new WeakMap(); this.room = null; }
  conn(ws) {
    if (!this.conns.has(ws)) this.conns.set(ws, {
      send: (text) => { try { ws.send(text); } catch { /* sudah tertutup; webSocketClose menyusul */ } },
      close: (code) => { try { ws.serializeAttachment(null); ws.close(code, ''); } catch { /* sudah tertutup */ } },
      keep: (note) => ws.serializeAttachment(note),
    });
    return this.conns.get(ws);
  }
  open(code) {
    if (this.room) return this.room;
    this.room = new Room(code, () => Date.now() / 1000);
    const old = this.ctx.getWebSockets().map((ws) => [this.conn(ws), ws.deserializeAttachment()]); if (old.length) this.room.wake(old);
    return this.room;
  }
  // Kode ruang dititipkan pada label sambungan, supaya ruang yang baru bangun tahu namanya sendiri.
  codeOf(ws) { return this.ctx.getTags(ws)[0] ?? ''; }

  async fetch(request) {
    const code = new URL(request.url).pathname.split('/')[2], room = this.open(code);
    if (this.ctx.getWebSockets().length >= MAX_SOCKETS) return reply(503, 'Ruang penuh');
    const [client, server] = Object.values(new WebSocketPair());
    this.ctx.acceptWebSocket(server, [code]); room.open(this.conn(server));
    return new Response(null, { status: 101, webSocket: client });
  }
  async webSocketMessage(ws, text) { const room = this.roomOf(ws); if (room) await room.message(this.conn(ws), text); }
  webSocketClose(ws, code) { this.leave(ws); try { if (code >= 1000 && ![1004, 1005, 1006, 1015].includes(code)) ws.close(code, ''); else ws.close(); } catch { /* sudah tertutup */ } }
  webSocketError(ws) { this.leave(ws); }
  // Kabar dari sambungan yang sudah tutup bisa tiba setelah ruangnya lupa segalanya. Tanpa kode, ruang tidak boleh dibuat: nama semua orang dihitung dari kode itu.
  roomOf(ws) { const code = this.codeOf(ws); return this.room ?? (code ? this.open(code) : null); }
  leave(ws) { this.roomOf(ws)?.closed(this.conn(ws)); }
}
export { Close };
