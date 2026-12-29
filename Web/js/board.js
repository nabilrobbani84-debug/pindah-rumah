// Papan peringkat mingguan Balap Waktu di browser: mengirim rekaman perjalanan dan menampilkan daftarnya.
// Waktunya dihitung server (Server/board.js); halaman ini hanya mengirim input yang direkam, tokoh, dan kunci acak perangkat.
import { core, Levels } from './core.js';

const STORE = 'pindah-rumah-papan', PATIENCE = 20000;
const ERRORS = { old: 'Web.RoomOld', busy: 'Board.Busy', bad: 'Board.Rejected' };
const make = (tag, text = '', className = '') => { const element = document.createElement(tag); element.textContent = text; if (className) element.className = className; return element; };
// Kunci acak ini satu-satunya tanda bahwa dua kiriman berasal dari pemain yang sama. Baru dibuat saat pertama kali mengirim.
function deviceKey(create) {
  let key = null; try { key = localStorage.getItem(STORE); } catch { /* diblokir: setiap kiriman menjadi pemain baru */ }
  if (/^[0-9a-f]{32}$/.test(key ?? '')) return key; if (!create) return undefined;
  key = Array.from(crypto.getRandomValues(new Uint8Array(16)), (b) => b.toString(16).padStart(2, '0')).join(''); try { localStorage.setItem(STORE, key); } catch { /* sda. */ } return key;
}
const pack = (bytes) => { let text = ''; for (let i = 0; i < bytes.length; i += 8192) text += String.fromCharCode(...bytes.subarray(i, i + 8192)); return btoa(text); };

// ctx: $, t, server, sound, exact (waktu menurut bahasa), swatch (warna tokoh)
export function makeBoard({ $, t, server, sound, exact, swatch }) {
  let tape = null, character = 0, asked = 0;
  async function ask(body) {
    const answer = await fetch(`${server}/board`, { method: 'POST', body: JSON.stringify(body), signal: AbortSignal.timeout(PATIENCE) }); if (!answer.ok) throw new Error(`papan ${answer.status}`); return answer.json();
  }
  // Dipanggil setiap layar hasil dibuka. Hanya Balap Waktu yang dimainkan sendiri yang punya rekaman.
  function offer(run, who, level) {
    tape = server ? run : null; character = who; $('ranking').hidden = !tape; if (!tape) return;
    $('board-level').value = String(level); $('board-send').hidden = false; $('board-send').disabled = false; $('board-show').hidden = true; $('board-note').textContent = t('Board.Note');
  }
  async function send() {
    const mine = tape; if (!mine) return; sound.click(true); $('board-send').disabled = true; $('board-note').textContent = t('Board.Sending'); let text = '', done = false;
    try {
      const answer = await ask({ key: deviceKey(true), character, build: core.build, tape: pack(mine) });
      if (answer.error) text = t(ERRORS[answer.error] ?? 'Board.Rejected');
      else { done = true; text = answer.better ? t('Board.Rank', answer.me.rank, exact(answer.seconds)) : t('Board.Kept', exact(answer.me.seconds), answer.me.rank); }
      if (answer.error === 'bad' || answer.error === 'old') done = null;
    } catch (error) { console.warn('papan', error?.name); text = t('Board.Unreachable'); }
    if (tape !== mine) return; $('board-note').textContent = text; $('board-send').disabled = false; $('board-send').hidden = done !== false; $('board-show').hidden = !done; if (done) $('board-show').focus();
  }
  function open(level) { if (level !== undefined) $('board-level').value = String(level); sound.click(); $('board').showModal(); show(); }
  async function show() {
    const turn = ++asked, level = Number($('board-level').value); $('board-status').hidden = false; $('board-status').textContent = t('Menu.Loading'); $('board-list').replaceChildren(); $('board-me').hidden = true;
    let answer = null; try { answer = await ask({ level, key: deviceKey(false) }); } catch (error) { console.warn('papan', error?.name); }
    if (turn !== asked) return; // sudah memilih level lain
    if (!answer || answer.error) { $('board-status').textContent = t(answer?.error === 'busy' ? 'Board.Busy' : 'Board.Unreachable'); return; }
    const hours = Math.ceil(answer.left / 3600), left = hours > 36 ? t('Board.Days', Math.round(hours / 24)) : t('Board.Hours', hours);
    $('board-status').textContent = answer.rows.length ? left : `${t('Board.Empty')} ${left}`;
    $('board-list').replaceChildren(...answer.rows.map((row, i) => line(i + 1, row, row.me)));
    if (answer.me && answer.me.rank > answer.rows.length) { $('board-me').replaceChildren(line(answer.me.rank, answer.me, true)); $('board-me').hidden = false; }
  }
  function line(rank, row, mine) {
    const item = make('li', '', mine ? 'mine' : ''), dot = document.createElement('i'), box = make('div'); dot.style.background = swatch(row.character)[0];
    box.append(make('b', `${t(`Character.${row.character}`)} ${row.tag}`)); const note = [mine ? t('Web.You') : '', row.team ? t('Board.Team', row.team) : '', row.guard ? t('Role.Guard') : ''].filter(Boolean).join(', '); if (note) box.append(make('span', note));
    item.append(make('em', String(rank)), dot, box, make('strong', exact(row.seconds))); return item;
  }
  function translate() { const level = $('board-level').value; $('board-level').replaceChildren(...Levels.map((name, i) => { const option = make('option', t(`Level.${name}`)); option.value = String(i); return option; })); $('board-level').value = level || '0'; }

  $('board-send').addEventListener('click', send); $('board-show').addEventListener('click', () => open()); $('board-level').addEventListener('change', show);
  return { usable: !!server, offer, open, translate };
}
