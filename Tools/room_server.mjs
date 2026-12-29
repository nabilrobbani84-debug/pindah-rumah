// Peniru Cloudflare kecil untuk pengembangan dan uji: menjalankan Server/worker.js di Node, lengkap dengan halaman gimnya.
//   node Tools/room_server.mjs [port] [jeda ms]     lalu buka http://localhost:8787
// Hanya meniru bagian yang dipakai worker.js. Ini BUKAN server untuk pemain sungguhan dan BUKAN bukti jalan di Cloudflare.
import { createServer } from 'node:http';
import { createHash } from 'node:crypto';
import { readFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { join, normalize, extname } from 'node:path';
import { DatabaseSync } from 'node:sqlite';

const TYPES = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.webp': 'image/webp' };
const PAGES = fileURLToPath(new URL('../out/web/', import.meta.url)), CORE = new URL('../out/server/core.wasm', import.meta.url);

// Penyimpanan SQLite satu Durable Object, dengan bentuk yang dipakai board.js.
export function memorySql() {
  const db = new DatabaseSync(':memory:');
  return { sql: { exec: (command, ...values) => { const rows = db.prepare(command).all(...values); return { toArray: () => rows.map((row) => ({ ...row })) }; } } };
}

// Jawaban 101 tidak bisa dibuat dengan Response milik Node, jadi dibungkus.
class WorkerResponse extends Response { constructor(body, init = {}) { super(body, { headers: init.headers, status: init.status === 101 ? 200 : init.status }); this.webSocket = init.webSocket; } }
class Side {
  constructor() { this.note = null; this.open = true; }
  send(text) { if (!this.open) throw new Error('tertutup'); this.other.deliver?.(text); }
  close(code = 1005) { if (!this.open) return; this.open = false; this.other.ended?.(code); }
  serializeAttachment(note) { this.note = structuredClone(note); } deserializeAttachment() { return structuredClone(this.note); }
}
globalThis.WebSocketPair ??= class { constructor() { this[0] = new Side(); this[1] = new Side(); this[0].other = this[1]; this[1].other = this[0]; } };

function frame(code, body) {
  const head = body.length < 126 ? Buffer.from([0x80 | code, body.length]) : body.length < 65536 ? Buffer.from([0x80 | code, 126, body.length >> 8, body.length & 255]) : Buffer.concat([Buffer.from([0x80 | code, 127, 0, 0, 0, 0]), Buffer.from([body.length >>> 24, (body.length >> 16) & 255, (body.length >> 8) & 255, body.length & 255])]);
  return Buffer.concat([head, body]);
}
// Membaca bingkai WebSocket dari browser (selalu disamarkan). Mengembalikan sisa yang belum lengkap.
function frames(buffer, take) {
  for (;;) {
    if (buffer.length < 2) return buffer;
    let size = buffer[1] & 127, at = 2; if (size === 126) { if (buffer.length < 4) return buffer; size = buffer.readUInt16BE(2); at = 4; } else if (size === 127) { if (buffer.length < 10) return buffer; size = Number(buffer.readBigUInt64BE(2)); at = 10; }
    if (buffer.length < at + 4 + size) return buffer;
    const mask = buffer.subarray(at, at + 4), body = Buffer.from(buffer.subarray(at + 4, at + 4 + size)); for (let i = 0; i < size; i++) body[i] ^= mask[i & 3];
    take(buffer[0] & 15, body, (buffer[0] & 128) !== 0); buffer = buffer.subarray(at + 4 + size);
  }
}

// Satu kelas Durable Object: satu objek per nama, dan sambungan yang tetap hidup walau objeknya ditidurkan.
function namespace(Kind, env) {
  const rooms = new Map();
  const get = (id) => {
    if (!rooms.has(id)) {
      const sockets = new Map(), ctx = { acceptWebSocket: (ws, tags = []) => sockets.set(ws, tags), getWebSockets: () => [...sockets.keys()], getTags: (ws) => sockets.get(ws) ?? [], storage: env.storage() };
      rooms.set(id, { sockets, ctx, object: null });
    }
    const room = rooms.get(id); room.object ??= new Kind(room.ctx, env); return room;
  };
  return { idFromName: (name) => name, get: (id) => ({ fetch: (request) => get(id).object.fetch(request), room: () => get(id) }), rooms, sleep: () => { for (const room of rooms.values()) room.object = null; }, cut: () => { for (const room of rooms.values()) { for (const ws of [...room.sockets.keys()]) { room.sockets.delete(ws); ws.open = false; ws.other.ended?.(1006); } room.object = null; } } };
}

export async function startServer({ port = 0, delay = 0, pages = PAGES, page = (html) => html, origins = '', worker, storage = memorySql } = {}) {
  const NodeResponse = globalThis.Response; globalThis.Response = WorkerResponse;
  worker ??= await import('../Server/worker.js'); worker.useCore(await WebAssembly.compile(await readFile(CORE)), (await import('../out/server/build.js')).BUILD);
  const env = { ORIGINS: origins, storage }; env.ROOMS = namespace(worker.RoomObject, env); env.BOARD = namespace(worker.BoardObject, env);
  const ask = (request, body) => worker.default.fetch(new Request(`http://${request.headers.host}${request.url}`, { method: request.method, headers: request.headers, body }), env);
  const later = delay ? (run) => setTimeout(run, delay) : (run) => run();

  const server = createServer(async (request, response) => {
    const path = decodeURIComponent(request.url.split('?')[0]), file = normalize(join(pages, path === '/' ? 'index.html' : path));
    if (request.method === 'GET' && file.startsWith(pages)) try { let body = await readFile(file); if (file.endsWith('index.html')) body = page(String(body)); response.writeHead(200, { 'content-type': TYPES[extname(file)] ?? 'application/octet-stream', 'cache-control': 'no-store' }); response.end(body); return; } catch { /* bukan berkas halaman; tanya worker */ }
    const parts = []; for await (const part of request) parts.push(part);
    const answer = await ask(request, ['GET', 'HEAD'].includes(request.method) ? undefined : Buffer.concat(parts)); response.writeHead(answer.status, Object.fromEntries(answer.headers)); response.end(Buffer.from(await answer.arrayBuffer()));
  });
  server.on('upgrade', async (request, line) => {
    line.on('error', () => {}); const answer = await ask(request);
    if (!answer.webSocket) { line.end(`HTTP/1.1 ${answer.status} Ditolak\r\nconnection: close\r\ncontent-length: 0\r\n\r\n`); return; }
    const near = answer.webSocket, far = near.other, code = new URL(request.url, 'http://x').pathname.split('/')[2], room = env.ROOMS.get(code).room; let rest = Buffer.alloc(0), over = false, text = [];
    const finish = (why) => { if (over) return; over = true; room().sockets.delete(far); far.open = false; Promise.resolve(room().object.webSocketClose(far, why)).catch((error) => console.error(error)); };
    line.write(`HTTP/1.1 101 Switching Protocols\r\nupgrade: websocket\r\nconnection: Upgrade\r\nsec-websocket-accept: ${createHash('sha1').update(`${request.headers['sec-websocket-key']}258EAFA5-E914-47DA-95CA-C5AB0DC85B11`).digest('base64')}\r\n\r\n`);
    near.deliver = (message) => later(() => { if (!line.destroyed) line.write(frame(1, Buffer.from(message))); });
    near.ended = (why) => later(() => { if (line.destroyed) return; if (why === 1006) { line.destroy(); return; } line.end(frame(8, Buffer.from([why >> 8, why & 255]))); room().sockets.delete(far); over = true; });
    line.setNoDelay(true);
    line.on('data', (part) => { rest = frames(Buffer.concat([rest, part]), (kind, body, last) => later(() => {
      if (kind === 8) { finish(body.length >= 2 ? body.readUInt16BE(0) : 1005); if (!line.destroyed) line.end(frame(8, body.subarray(0, 2))); } else if (kind === 9) line.write(frame(10, body));
      else if (kind === 1 || kind === 0) { text.push(body); if (last) { const whole = Buffer.concat(text).toString(); text = []; if (!over) Promise.resolve(room().object.webSocketMessage(far, whole)).catch((error) => console.error(error)); } }
    })); });
    line.on('close', () => finish(1006));
  });
  await new Promise((done) => server.listen(port, done));
  return { url: `http://localhost:${server.address().port}`, env, stop: () => new Promise((done) => { globalThis.Response = NodeResponse; server.closeAllConnections(); env.ROOMS.cut(); server.close(done); }) };
}

if (process.argv[1] === fileURLToPath(import.meta.url)) {
  const server = await startServer({ port: Number(process.argv[2] ?? 8787), delay: Number(process.argv[3] ?? 0), page: (html) => html.replace(/(<meta name="pindah-rumah:server" content=")[^"]*/, '$1.') });
  console.log(`Peniru server main bersama: ${server.url}`);
}
