// Berkas yang dipasang di Cloudflare (lihat wrangler.jsonc). Isinya hanya menyerahkan simulasi hasil Web/build.sh ke worker.js.
import core from '../out/server/core.wasm';
import { BUILD } from '../out/server/build.js';
import worker, { RoomObject, BoardObject, useCore } from './worker.js';

useCore(core, BUILD);
export default worker;
export { RoomObject, BoardObject };
