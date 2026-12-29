// Pemandangan etape Tanpa Akhir. Jalan dan rintangannya dirakit simulasi; di sini hiasannya disusun mengikuti bagian yang muncul,
// dengan warna tanah dan tumbuhan dari level asalnya. Kode jalur yang sama selalu memberi pemandangan yang sama.
import { core } from './core.js';
import { smooth, mix, clamp } from './kit.js';
import { randomFrom } from './textures.js';

const WATERY = ['Bridge', 'Narrow', 'River', 'Raft'], within = (x, from, to, edge) => smooth(from, from + edge, x) * (1 - smooth(to - edge, to, x));

// look: urutan level asal, base: temanya di land.js, waters: jenis air di land.js.
export function legTheme(place, look, base, { shape, obstacles, features, waters }) {
  const random = randomFrom(place * 31 + 7), { goal, stages } = shape, path = (x) => core.path(x), last = stages.at(-1).from, span = (goal + 56) / 250;
  const of = (...kinds) => stages.filter((s) => kinds.includes(s.kind)), hits = (list, x, more = 0) => list.some((s) => x > s.from - more && x < s.to + more);
  // Bagian berair yang bersambung digabung menjadi satu perairan.
  const pools = []; for (const s of of(...WATERY)) { if (pools.at(-1)?.to === s.from) pools.at(-1).to = s.to; else pools.push({ from: s.from, to: s.to, kind: s.kind }); }
  const wetAt = (x) => pools.reduce((most, p) => Math.max(most, smooth(p.from - 9, p.from + 3, x) * (1 - smooth(p.to - 4, p.to + 8, x))), 0);
  const surfaceOf = ({ from, to }) => { const x = from + Math.min(16, (to - from) / 2), s = core.sample(x, path(x) + core.deckHalf(x) + 5, true); return s.height + s.water; }; // muka air menurut simulasi
  const theme = { ...base, center: path, yard: last + 1, palms: Math.round(base.palms * span), pines: base.pines && Math.round(base.pines * span), wet: (x) => wetAt(x), noPalm: () => false,
    flags: [last + 2, ...of('Village').flatMap((s) => [1, 11, 21, 31].map((x) => s.from + x))], water: pools.map((p) => [p.from + 1.5, p.to - 1.5, -170, 170, surfaceOf(p), waters.STREAM]), falls: null, ships: null, platforms: null,
    trees: [], rocks: [], homes: [], grazing: [], groves: [] };
  const grass = (type) => type <= 1; theme.tufts = grass; // tanah kering atau basah
  let seaside = 0; // 1: laut di sisi +Y, jadi bangunan dan pohon hanya di sisi lain

  if (look === 0) { // sawah dan sungai
    const fields = of('RiceField'); for (const { from, to } of fields) { const mids = [from, (from + to) / 2, to].map(path); theme.water.push([from + 2, to - 2, Math.min(...mids) - 22, Math.max(...mids) + 22, -0.31, waters.PADDY]); }
    theme.noPalm = (x, y) => hits(fields, x, 2) && Math.abs(y - path(x)) < 23;
    theme.grassy = (type, x, y, off) => (type <= 1 ? smooth(2.9, 4.1, off) : type !== 2 ? 0 : hits(fields, x) ? smooth(18.5, 21, off) : smooth(11, 14, off));
  } else if (look === 1) { // hutan jati dan kerbau
    const open = of('Pasture', 'Roots', 'Slope'); theme.noPalm = (x, y) => hits(open, x) && Math.abs(y - path(x)) < 14;
  } else if (look === 2) { // sungai berwarna teh
    const thick = of('Grove'); theme.noPalm = (x, y) => hits(thick, x, 1) && Math.abs(y - path(x)) < 9; for (const pool of theme.water) pool[5] = waters.TEA;
    for (const { from, to } of thick) for (let x = from + 2; x < to; x += 5.4) theme.groves.push(Math.round(x));
  } else if (look === 3) { // pegunungan
    const terraces = of('Terrace'), ridges = of('Ridge'), slopes = of('Descent'), chasm = pools[0], wall = chasm ? path((chasm.from + chasm.to) / 2) - 29 : 0;
    theme.noPalm = (x, y) => hits(terraces, x) && Math.abs(y - path(x)) < 20;
    theme.grassy = (type, x, y, off) => (type === 4 || hits(terraces, x) ? 0 : hits(ridges, x, 2) ? 0.75 * smooth(3, 4.4, off) : smooth(3.7, 5.4, off));
    theme.tufts = (type, x, off) => (grass(type) || type === 7 || (type === 2 && hits(slopes, x))) && off > 4.6 && !hits(ridges, x, 1) && !hits(pools, x, 1);
    if (chasm) {
      const { from, to } = chasm, z = surfaceOf(chasm), open = (x) => within(x, from - 1, to + 1, 6), rise = core.elevation((from + to) / 2);
      theme.wet = (x, y) => open(x) * (1 - smooth(wall, wall - 8, y)); theme.lift = (x, y) => open(x) * 13 * smooth(wall, wall - 8, y);
      theme.water = [[from - 1.5, to + 1.5, wall - 2, 170, z, waters.TORRENT]]; theme.falls = { x: (from + to) / 2, y: wall - 1.6, wide: 9, top: rise + 6.3, foot: z - 0.1 };
    } else theme.lift = null;
  } else { // pantai
    const capes = of('Cape'), cape = (x) => capes.reduce((most, s) => Math.max(most, within(x, s.from - 2, s.to + 2, 6)), 0), shore = { Tide: 5.5, Cape: -200, Dunes: 15, Goal: 15 }, end = goal + 3; seaside = 1;
    theme.wet = (x, y) => (y > path(x) ? within(x, 2, end, 14) : cape(x));
    theme.lift = (x, y) => { const off = y - path(x); return off > 0 ? -3.4 * within(x, 2, end, 14) * smooth(11, 40, off) : -0.6 * cape(x) * smooth(8, 30, -off); };
    theme.tufts = (type, x, off, y) => type !== 4 && y < path(x) && off > 6.5 && !hits(capes, x, 2); theme.noPalm = (x, y) => y > path(x) - 7;
    theme.water = stages.map((s, i) => { let low = Infinity; for (let x = s.from; x <= s.to; x += 2) low = Math.min(low, path(x)); return [i ? s.from : -30, i < stages.length - 1 ? s.to : goal + 63, low + (shore[s.kind] ?? 12), 480, -0.25, waters.SEA]; });
    theme.ships = [[goal * 0.4, 150, 0.5, 1], [goal * 0.9, 230, 2.4, 1.15], [10, 260, -0.4, 0.9]]; theme.platforms = [0.25, 0.62, 0.8].map((part, i) => [goal * part, path(goal * part) + [46, 38, 60][i]]);
    theme.afloat = [0.18, 0.46, 0.6, 0.8].map((part, i) => [goal * part, path(goal * part) + [21, 23, 20, 25][i], [0.3, 1.1, -0.4, 0.7][i]]);
  }

  // Hiasan yang berdiri: tidak di jalan, tidak di air, dan tidak menimpa rintangan atau hiasan lain.
  const taken = obstacles.map((o) => [o.x, o.y, o.radius]), sown = of('RiceField', 'Terrace');
  const clear = (x, y, size, away) => {
    if (theme.wet(x, y) > 0.05 || (hits(sown, x, size) && Math.abs(y - path(x)) < 24) || taken.some(([a, b, r]) => Math.hypot(a - x, b - y) < r + size) || features.herd.some((h) => Math.hypot(h.x - x, path(h.x) + h.aside - y) < size + 2)) return false;
    for (let dx = -10; dx <= 10; dx += 2) if (Math.hypot(dx, path(x + dx) - y) < away) return false; // jalan yang membelok
    return true;
  };
  // Coba beberapa kali; tempat yang tidak ditemukan dilewati saja.
  const put = (list, pick, size, away, extra = []) => { for (let tries = 0; tries < 12; tries++) { const [x, off] = pick(), y = path(x) + off; if (!clear(x, y, size, away)) continue; taken.push([x, y, size]); list.push([x, off, ...extra]); return true; } return false; };
  const anywhere = () => -8 + random() * (goal + 26), side = () => (seaside ? -1 : random() < 0.5 ? -1 : 1);
  [[-3, 1], [8, -1], ...of('Village').flatMap((s) => [[6, 1], [15, -1], [25, 1], [34, -1]].map(([x, way]) => [s.from + x, way])), [goal + 11, 1], [goal + 8, -1]]
    .forEach(([x, way]) => put(theme.homes, () => [x + (random() - 0.5) * 2, (seaside ? -1 : way) * (10.6 + random() * 2.6)], 4.4, 9));
  for (let i = 0; i < (look === 1 ? 14 : look === 3 ? 4 : seaside ? 3 : 8); i++) put(theme.trees, () => [anywhere(), side() * (11.5 + random() * 7)], 2.4, 9.5);
  for (let i = 0; i < (look === 0 || look === 1 ? 2 : 1); i++) put(theme.grazing, () => [anywhere(), side() * (12 + random() * 3)], 2.6, 9, [random() * 6]);
  if (look !== 2 && look !== 4) for (let i = 0; i < 4; i++) { const x = Math.round(anywhere()); if (theme.wet(x, path(x)) < 0.05 && clear(x, path(x) + (x % 2 ? -9 : 9), 1.6, 7.5)) theme.groves.push(x); }
  // Batu boleh di air, tetapi selalu di luar lebar rumah dan pemikulnya.
  for (let i = 0, count = Math.round(goal / 13); i < count; i++) {
    const x = 14 + ((i + random()) * (goal - 18)) / count, cape = seaside && hits(of('Cape'), x), off = seaside && !cape ? 13 + random() * 3 : (random() < 0.5 ? -1 : 1) * (7 + random() * 2), y = path(x) + off, size = mix(0.8, look === 3 && hits(pools, x) ? 2.4 : 1.6, random());
    let near = Infinity; for (let dx = -8; dx <= 8; dx += 2) near = Math.min(near, Math.hypot(dx, path(x + dx) - y));
    if (near > 5.2 + size * 0.7 && !hits(sown, x) && !hits(of('Village'), x) && taken.every(([a, b, r]) => Math.hypot(a - x, b - y) > r + size * 0.8)) theme.rocks.push([x, off, clamp(size, 0.8, 2.4)]);
  }
  return theme;
}
