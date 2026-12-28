// Bayangan Balap Waktu terbaik: jejak rumah dicatat empat kali per detik, disimpan di peramban, lalu ditampilkan house.js sebagai rumah tembus pandang.
import { K } from './core.js';

const RATE = 4, MOST = 2400; // sepuluh menit
const key = (name) => `pindah-rumah-bayangan-${name}`;
const clamp = (v, low, high) => Math.min(high, Math.max(low, v));
const yawOf = (S) => { const [w, x, y, z] = [S[K.Rot], S[K.Rot + 1], S[K.Rot + 2], S[K.Rot + 3]]; return Math.atan2(2 * (w * z + x * y), 1 - 2 * (y * y + z * z)); };

export function makeRecorder() {
  const path = [];
  return {
    // Posisi dalam cm dan arah dalam miliradian, supaya muat di Int16.
    add(S) { while (path.length / 4 < Math.min(MOST, S[K.Time] * RATE)) path.push(...[S[K.Pos] * 100, S[K.Pos + 1] * 100, S[K.Pos + 2] * 100, yawOf(S) * 1000].map((v) => clamp(Math.round(v), -32767, 32767))); },
    save(name) {
      const bytes = new Uint8Array(Int16Array.from(path).buffer); let text = '';
      for (let i = 0; i < bytes.length; i += 4096) text += String.fromCharCode(...bytes.subarray(i, i + 4096));
      try { localStorage.setItem(key(name), btoa(text)); } catch { /* penyimpanan penuh atau diblokir: rekornya tetap tercatat */ }
    },
  };
}

// null bila belum ada atau rusak.
export function readGhost(text) {
  let raw; try { raw = atob(text ?? ''); } catch { return null; }
  if (raw.length < 16 || raw.length % 8 || raw.length > MOST * 8) return null;
  const data = new Int16Array(Uint8Array.from(raw, (c) => c.charCodeAt(0)).buffer), count = data.length / 4, reach = new Float64Array(count);
  for (let i = 0; i < count; i++) reach[i] = Math.max(i ? reach[i - 1] : -Infinity, data[i * 4] / 100);
  const pick = (i, k) => data[Math.min(count - 1, i) * 4 + k];
  return {
    seconds: count / RATE,
    pose(time) {
      const f = clamp(time * RATE, 0, count - 1), i = Math.floor(f), t = f - i, a = pick(i, 3) / 1000, turn = pick(i + 1, 3) / 1000 - a, mixed = (k) => (pick(i, k) * (1 - t) + pick(i + 1, k) * t) / 100;
      return { x: mixed(0), y: mixed(1), z: mixed(2), yaw: a + Math.atan2(Math.sin(turn), Math.cos(turn)) * t };
    },
    // Detik ketika bayangan pertama kali mencapai jarak x. Kelonggaran 5 cm: rumah yang diam tetap bergeser beberapa milimeter.
    timeAt(x) {
      x -= 0.05;
      if (x <= reach[0]) return 0;
      let low = 0, high = count - 1; if (x > reach[high]) return high / RATE;
      while (high - low > 1) { const mid = (low + high) >> 1; if (reach[mid] >= x) high = mid; else low = mid; }
      return (low + (x - reach[low]) / Math.max(1e-6, reach[high] - reach[low])) / RATE;
    },
  };
}
export function loadGhost(name) { try { return readGhost(localStorage.getItem(key(name))); } catch { return null; } }
