// Gamepad diterjemahkan ke kode tombol papan ketik, jadi aturan inputnya tetap satu. Di menu, tongkat dan D-pad memindahkan fokus.
const CODES = { 0: 'Space', 1: 'KeyC', 2: 'KeyE', 3: 'KeyQ', 4: 'KeyZ', 5: 'KeyX', 6: 'KeyF', 7: 'ShiftLeft' };
const START = 9, ARROWS = { 12: [0, -1], 13: [0, 1], 14: [-1, 0], 15: [1, 0] };
const FACES = { xbox: { A: 'A', B: 'B', X: 'X', Y: 'Y', LB: 'LB', RB: 'RB', LT: 'LT', RT: 'RT' }, sony: { A: '✕', B: '○', X: '□', Y: '△', LB: 'L1', RB: 'R1', LT: 'L2', RT: 'R2' } };
const NAMES = { E: 'X', Spasi: 'A', Space: 'A', C: 'B', Shift: 'RT', Q: 'Y', F: 'LT', Z: 'LB', X: 'RB' };

const stick = (x = 0, y = 0) => { const length = Math.hypot(x, y); if (!(length > 0.18)) return [0, 0]; const k = Math.min(1, (length - 0.18) / 0.77) / length; return [x * k, y * k]; };

export function makePad() {
  const held = new Set(), down = new Set(), blocked = new Set();
  let repeat = 0, lastWay = '', id = '';
  const pad = {
    held, x: 0, y: 0, lookX: 0, lookY: 0, connected: false, active: false,
    // Nama tombol untuk petunjuk; null bila tombolnya tidak punya padanan.
    label(name) { const face = FACES[/054c|sony|dualshock|dualsense|playstation/i.test(id) ? 'sony' : 'xbox']; return name === 'Esc' ? 'Start' : face[NAMES[name]] ?? null; },
    // inMenu: tombol yang sedang ditekan tidak boleh terbawa menjadi input permainan setelah menu ditutup.
    poll(inMenu, dt) {
      let source = null; try { source = [...(navigator.getGamepads?.() ?? [])].find((p) => p?.connected && p.buttons.length >= 10 && p.axes.length >= 2) ?? null; } catch { /* bingkai bisa melarang gamepad */ }
      const out = { pressed: [], start: false, confirm: false, back: false, way: null, lost: pad.connected && !source };
      pad.connected = !!source; held.clear(); [pad.x, pad.y] = [pad.lookX, pad.lookY] = [0, 0];
      if (!source) { down.clear(); blocked.clear(); return out; }
      id = source.id; [pad.x, pad.y] = stick(source.axes[0], source.axes[1]); [pad.lookX, pad.lookY] = stick(source.axes[2], source.axes[3]);
      pad.active = Math.hypot(pad.x, pad.y, pad.lookX, pad.lookY) > 0.2;
      let way = null;
      source.buttons.forEach((button, i) => {
        const on = button.pressed || button.value > 0.4;
        if (!on) { down.delete(i); blocked.delete(i); return; }
        const first = !down.has(i); down.add(i); pad.active = true;
        if (inMenu) blocked.add(i); else if (CODES[i] && !blocked.has(i)) held.add(CODES[i]);
        if (ARROWS[i]) way = ARROWS[i];
        if (!first) return;
        if (i === START) out.start = true;
        if (i === 0) out.confirm = true;
        if (i === 1) out.back = true;
        if (CODES[i]) out.pressed.push(CODES[i]);
      });
      if (inMenu) {
        if (!way && Math.max(Math.abs(pad.x), Math.abs(pad.y)) > 0.55) way = Math.abs(pad.x) > Math.abs(pad.y) ? [Math.sign(pad.x), 0] : [0, Math.sign(pad.y)];
        const name = String(way ?? ''); repeat -= dt;
        if (way && (name !== lastWay || repeat <= 0)) { out.way = way; repeat = name !== lastWay ? 0.38 : 0.13; }
        lastWay = name;
      } else lastWay = '';
      return out;
    },
  };
  return pad;
}

// Pindahkan fokus ke elemen terdekat pada arah yang diminta.
// Gamepad tidak bisa membuka daftar pilihan peramban, jadi pilihannya digeser langsung.
export function turnOption(select, step) {
  const open = [...select.options].filter((o) => !o.disabled), at = open.findIndex((o) => o.selected), next = open[(at + step + open.length) % open.length];
  if (next) { select.value = next.value; select.dispatchEvent(new Event('change', { bubbles: true })); }
}

export function moveFocus(scope, [dx, dy]) {
  const list = [...scope.querySelectorAll('button, input, select, summary')].filter((e) => !e.disabled && e.offsetParent !== null), current = document.activeElement;
  if (!list.length) return;
  if (!list.includes(current)) { (list.find((e) => e.classList.contains('main')) ?? list[0]).focus(); return; }
  if (dx && current.type === 'range') { if (dx > 0) current.stepUp(); else current.stepDown(); current.dispatchEvent(new Event('input', { bubbles: true })); return; }
  if (dx && current.tagName === 'SELECT') { turnOption(current, dx); return; }
  const from = current.getBoundingClientRect(), cx = from.x + from.width / 2, cy = from.y + from.height / 2;
  const scroller = current.closest('.scroll'); let best = null, least = Infinity;
  for (const e of list) {
    if (e === current) continue;
    const r = e.getBoundingClientRect(), along = dx ? (dx > 0 ? r.left - from.right : from.left - r.right) : dy > 0 ? r.top - from.bottom : from.top - r.bottom;
    if (along < -6) continue;
    // Jarak menyamping dihitung dari tepi terdekat, jadi tombol lebar di bawah tetap tercapai dari kolom mana pun.
    const aside = dx ? Math.max(0, r.top - cy, cy - r.bottom) : Math.max(0, r.left - cx, cx - r.right), cost = Math.max(0, along) + aside * 3 + (scroller?.contains(e) || !scroller ? 0 : 1e5); // yang masih tergulung didahulukan daripada tombol di bawahnya
    if (cost < least) { least = cost; best = e; }
  }
  if (best) { best.focus(); best.scrollIntoView({ block: 'nearest' }); }
}
