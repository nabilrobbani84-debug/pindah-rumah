// Pilihan yang disimpan di peramban. Isinya bisa berasal dari versi lama atau rusak, jadi setiap nilai diperiksa.
const NUMBERS = { quality: [0, 2, true], volume: [0, 1], music: [0, 1], look: [0.3, 2.5], hud: [0.85, 1.4], character: [0, 7, true], team: [4, 8, true], tier: [1, 3, true], unlocked: [1, 3, true] };
const SWITCHES = ['shake', 'follow', 'colorSafe', 'captions', 'tutorial'];

export const defaults = ({ coarse = false, calm = false } = {}) => ({ lang: 'id', quality: coarse ? 1 : 2, volume: 0.8, music: 0.5, look: 1, hud: 1, shake: !calm, follow: true, colorSafe: false, captions: false, tutorial: true, role: 'carrier', character: 0, name: '', team: 5, tier: 1, unlocked: 1, best: {} });

export function readPrefs(saved, base) {
  const out = { ...base, best: {} };
  if (!saved || typeof saved !== 'object') return out;
  for (const [key, [low, high, whole]] of Object.entries(NUMBERS)) { const v = saved[key]; if (Number.isFinite(v) && v >= low && v <= high && (!whole || Number.isInteger(v))) out[key] = v; }
  for (const key of SWITCHES) if (typeof saved[key] === 'boolean') out[key] = saved[key];
  if (saved.lang === 'id' || saved.lang === 'en') out.lang = saved.lang;
  if (saved.role === 'carrier' || saved.role === 'guard') out.role = saved.role;
  if (typeof saved.name === 'string') out.name = saved.name.slice(0, 16);
  for (const tier of [1, 2, 3]) { const v = saved.best?.[tier]; if (Number.isFinite(v) && v > 0) out.best[tier] = Math.min(10000, Math.round(v)); }
  out.tier = Math.min(out.tier, out.unlocked);
  return out;
}
