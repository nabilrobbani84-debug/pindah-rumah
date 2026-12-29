// Ruang dengan kode untuk halaman di luar claude.ai: membuat, masuk, mengundang, dan kembali setelah halaman dimuat ulang.
// Hanya mengurus sambungan; aturan sesinya tetap di party.js, layarnya di main.js.
import { makeRelay, newCode, readCode } from './relay.js';

const STORE = 'pindah-rumah-ruang', HOST_WAIT = 12, RETURN_WAIT = 60;
// Alamat server ditulis saat dibangun (Web/build.sh). Titik berarti server yang sama dengan halaman ini. Kosong berarti fitur ini tidak ada.
export function serverAddress() {
  const text = document.querySelector('meta[name="pindah-rumah:server"]')?.content ?? ''; if (!text) return '';
  try { const url = new URL(text, location.href); return /^https?:$/.test(url.protocol) ? url.origin : ''; } catch { return ''; }
}
export const inviteLink = (code) => `${location.origin}${location.pathname}#ruang=${code}`;
// Kode dari tautan undangan, dibaca sekali lalu dibuang dari alamat supaya muat ulang tidak mengundang lagi.
export function takeInvite() {
  const found = /[#&]ruang=([^&]*)/.exec(location.hash); if (!found) return '';
  try { history.replaceState(null, '', location.pathname + location.search); } catch { /* alamatnya boleh tetap */ }
  return readCode(decodeURIComponent(found[1].replace(/%(?![0-9a-f]{2})/gi, '')));
}

// entered(saluran, pembuat) saat pertama masuk; failed(alasan) sekali bila ruangnya tidak bisa dipakai lagi.
export function makeRooms({ server, key, entered, failed }) {
  let relay = null, code = '', make = false, tries = 0, inside = false, hostBy = 0;
  const remember = (value) => { try { if (value) sessionStorage.setItem(STORE, JSON.stringify(value)); else sessionStorage.removeItem(STORE); } catch { /* tidak wajib */ } };
  function connect(next, mine) {
    leave(); code = next; make = mine;
    const line = makeRelay(server, { code, make, key,
      ready() { if (relay !== line) return; inside = true; hostBy = performance.now() + HOST_WAIT * 1000; remember({ code, make }); entered(line, make); },
      trouble(why) { if (relay !== line) return; relay = null; inside = false; if (why === 'taken' && make && tries-- > 0) { connect(newCode(), true); return; } remember(null); failed(why); } });
    relay = line;
  }
  function leave() { const line = relay; relay = null; inside = false; line?.leave(); remember(null); }
  return {
    get code() { return code; }, get busy() { return !!relay && !inside; }, get inside() { return inside; }, get connected() { return inside && relay.connected(); },
    // Sudah masuk, tetapi pembuat ruangnya tidak kunjung terlihat.
    get abandoned() { return inside && !make && performance.now() > hostBy; },
    create() { tries = 3; connect(newCode(), true); },
    enter(text) { const next = readCode(text); if (next) { tries = 0; connect(next, false); } return !!next; },
    // Tab yang dimuat ulang kembali ke ruangnya. Pembuatnya membuka lagi ruang dengan kode yang sama.
    resume() { let old = null; try { old = JSON.parse(sessionStorage.getItem(STORE) || 'null'); } catch { /* diblokir */ } const next = readCode(old?.code); if (next) { tries = 3; connect(next, !!old.make); } return !!next; },
    // Pembuatnya pergi di tengah sesi: tunggu di ruang, siapa tahu ia hanya memuat ulang halaman.
    await() { hostBy = performance.now() + RETURN_WAIT * 1000; },
    fail(why) { leave(); failed(why); },
    leave,
  };
}
