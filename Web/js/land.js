// Daratan satu level: medan, air, tumbuhan, bangunan, rintangan. Dibangun saat level dipilih dan dibuang saat diganti.
// Pembuatannya berupa generator: setiap yield adalah tempat berhenti sebentar, jadi world.js bisa mencicilnya di sela frame.
// Bentuk medan yang diinjak selalu dibaca dari simulasi, jadi yang terlihat sama dengan yang dihitung.
import * as T from 'three';
import { core, K } from './core.js';
import { randomFrom } from './textures.js';
import { at, setTurn, yawTurn, smooth, mix, clamp, linear, assetInstances, instanced, matrix, between, merged, surface, metreUV, scaleUV, settle, freeze, HOME_LIGHTS } from './kit.js';
import { share } from './air.js';
import { grassTuft } from './plants.js';
import { groundHeight, buildGround, groundMaterial } from './ground.js';
import { legTheme } from './legs.js';

const PLANK = 0.36;
const nowhere = () => 0, inside = (x, from, to, edge = 6) => smooth(from, from + edge, x) * (1 - smooth(to - edge, to, x));
// Letak dan warna yang khas tiap level, urutannya sama dengan Levels di core.js. wet: 1 di tempat perairan menggantikan bukit.
// water: [x awal, x akhir, y awal, y akhir, tinggi, jenis air]; flow memakai meter per detik, [searah jalan, menyilang].
const STREAM = { color: 0x4a5f3a, clear: 1.2, ripple: 0.4, size: 4.6, flow: [0.1, 1.7], foam: 0.55 }, PADDY = { color: 0x5d6a4c, clear: 0.75, ripple: 0.09, size: 3.2, flow: [0.05, 0.02], foam: 0 }, TEA = { color: 0x55562c, clear: 0.9, ripple: 0.32, size: 5.2, flow: [0.1, 2.2], foam: 0.4 },
  TORRENT = { color: 0x3a6f68, clear: 1.6, ripple: 0.6, size: 4.4, flow: [0.2, 3.2], foam: 0.9 }, SEA = { color: 0x1f8f98, clear: 3.4, ripple: 0.5, size: 8.5, flow: [0.12, -0.4], foam: 1 }, MURK = { color: 0x7d5c3c, clear: 0.16, ripple: 0.12, size: 1.6, flow: [0.03, 0.02], foam: 0 };
const THEMES = [
  { // Kampung Halaman: tanah cokelat, sawah, sungai lebar.
    wet: (x) => smooth(82, 96, x) * (1 - smooth(151, 164, x)),
    soil: [linear(0.33, 0.21, 0.11), linear(0.24, 0.15, 0.08), linear(0.14, 0.09, 0.05), linear(0.2, 0.17, 0.11), linear(0.17, 0.15, 0.1), linear(0.4, 0.385, 0.35)],
    grassy: (type, x, y, off) => (type === 0 || type === 1 ? smooth(2.9, 4.1, off) : type === 2 ? smooth(18.5, 21, Math.abs(y) + off - Math.abs(y - core.path(x))) * (x < 60 ? 1 : 0) + (x > 60 ? smooth(11, 14, off) : 0) : 0),
    palms: 90, noPalm: (x, y) => x > 18 && x < 62 && Math.abs(y) < 23, yard: 197,
    groves: [66, 74, 85, 131, 153],
    trees: [[-8, -9], [1, 17], [17, -15], [64, 17], [80, -16], [160, 18], [170, 20], [184, -17], [196, 15], [214, -12], [222, 10], [226, -4]],
    rocks: [[98, 7, 1.3], [104, -8, 1], [118, 9, 1.5], [139, 10, 1.2], [146, -11, 1.6], [133, -7.5, 0.9], [125, -6, 0.8], [70, -12, 0.9], [201, 9.5, 0.6]],
    homes: [[162, 10.5], [171, -11], [181, 11], [190, -10.5], [-2, 12], [9, -13], [217, 13], [212, -14]],
    flags: [157, 167, 177, 187],
    grazing: [[34, 14, 0.6], [51, -13, 2.4], [68, -14.5, 4], [155, -14, 1]],
    water: [[93.5, 153, -170, 170, -0.055, STREAM], [22, 58, -21, 25, -0.31, PADDY]], // sungai searah arus simulasi, +Y
  },
  { // Jalan Berlumpur: tanah merah, hutan jati, padang kerbau.
    wet: nowhere,
    soil: [linear(0.36, 0.15, 0.07), linear(0.28, 0.115, 0.055), linear(0.21, 0.088, 0.045), linear(0.2, 0.17, 0.11), linear(0.2, 0.09, 0.05), linear(0.4, 0.36, 0.32)],
    grassy: (type, x, y, off) => smooth(3.7, 5.3, off),
    palms: 26, noPalm: (x, y) => x > 90 && x < 166 && Math.abs(y - core.path(x)) < 14, yard: 164,
    groves: [24, 47, 60, 91, 128, 159],
    trees: [[-9, -11], [2, 14], [15, -13], [22, 12], [29, -11], [35, 13], [42, -13], [50, 11], [58, -12], [63, 13], [70, -14], [78, 12], [84, -12], [90, 14], [97, -14], [104, 15], [110, -12], [116, 13], [123, -15], [132, 17], [141, -18], [152, 16], [160, -15], [184, 13], [190, -10], [196, 3]],
    rocks: [[21, -7, 0.9], [34, 7.5, 1.2], [57, 8, 1], [72, 7, 1.3], [80, -7.5, 1.4], [89, 8.5, 1], [101, 8, 0.9], [115, -8.5, 1.1], [127, 9, 0.7]],
    homes: [[-3, 12], [8, -13], [180, 13], [187, -13], [170, -14]],
    flags: [166],
    grazing: [[131, 11, 0.8], [137, -12, 3.6], [148, 13, 2.2], [158, -11.5, 5]],
    water: [],
  },
  { // Penyeberangan Sungai: sungai lebar berwarna teh, kebun bambu rapat, lampu di tengah kabut.
    wet: (x) => inside(x, 58, 162, 9),
    soil: [linear(0.27, 0.19, 0.1), linear(0.2, 0.14, 0.075), linear(0.14, 0.1, 0.05), linear(0.2, 0.17, 0.11), linear(0.15, 0.13, 0.08), linear(0.4, 0.385, 0.35), linear(0.5, 0.42, 0.28), linear(0.3, 0.28, 0.25)],
    grassy: (type, x, y, off) => (type === 4 ? 0 : smooth(3.6, 5.2, off)),
    palms: 46, noPalm: (x, y) => x > 18 && x < 60 && Math.abs(y - core.path(x)) < 9, yard: 163,
    groves: [19, 25, 29, 35, 41, 46, 52, 56, 163],
    trees: [[-9, -10], [2, 14], [15, -14], [170, 14], [180, -12], [188, 9]],
    rocks: [[62, 8, 1.3], [70, -8, 1.1], [81, 9, 1.5], [90, -7, 1], [97, 8, 1.4], [108, -8.5, 1.2], [118, 8.5, 1.1], [123, -6.5, 1.3], [133, 8, 1], [147, -8.5, 1.4], [157, 8, 1.2]],
    homes: [[-3, 12], [8, -13], [178, 12], [186, -12]],
    flags: [164], grazing: [[-14, 12, 1], [12, -15, 3]],
    water: [[56, 163.5, -170, 170, -0.055, TEA]],
  },
  { // Kampung Gunung: jalan batu, sawah bertingkat, punggungan, dan jurang dengan air terjun.
    wet: (x, y) => inside(x, 113, 145) * (1 - smooth(-29, -37, y)),
    soil: [linear(0.3, 0.2, 0.11), linear(0.22, 0.15, 0.085), linear(0.2, 0.125, 0.065), linear(0.2, 0.17, 0.11), linear(0.2, 0.2, 0.185), linear(0.4, 0.385, 0.35), linear(0.5, 0.42, 0.28), linear(0.34, 0.3, 0.25)],
    grassy: (type, x, y, off) => (type === 4 || (type === 2 && x < 100) ? 0 : x > 86 && x < 116 ? 0.75 * smooth(3, 4.4, off) : smooth(3.7, 5.4, off)),
    tufts: (type, x, off) => (type === 0 || type === 7 || (type === 2 && x > 144)) && off > 4.6 && !(x > 87 && x < 145),
    lift: (x, y) => (inside(x, 113, 145) * 13 * smooth(-29, -37, y)), terraced: 1.35,
    palms: 0, noPalm: (x, y) => x > 56 && x < 88 && Math.abs(y - core.path(x)) < 20, pines: 78, yard: 185,
    groves: [3, 47, 187],
    trees: [[-9, -11], [14, 13], [190, 13], [205, -12], [212, 8]],
    rocks: [[22, -7.5, 1.3], [33, 8, 1.6], [45, -8, 1.2], [53, 7.5, 1.1], [92, 6, 1.4], [101, -6.5, 1.7], [109, 7, 1.3], [118, 6, 2.2], [126, -8, 2.6], [135, 9, 2.1], [141, -6, 1.8], [158, 8, 1.4], [172, -8.5, 1.5]],
    homes: [[-3, 12], [8, -13], [51, 12], [70, 14], [151, -13], [178, 13], [203, 13], [207, -13]],
    flags: [186], grazing: [[60, 15.5, 1], [73, -15, 4]],
    water: [[112.5, 145.5, -31, 170, -3.5, TORRENT]],
    falls: { x: 129, y: -30.6, wide: 9, top: 9.6, foot: -3.6 },
  },
  { // Kampung Pesisir: pasir putih, laut di kanan jalan, perahu, dan layar pinisi di kejauhan.
    wet: (x, y) => (y > core.path(x) ? inside(x, 2, 170, 14) : inside(x, 88, 122)),
    soil: [linear(0.52, 0.42, 0.27), linear(0.4, 0.31, 0.19), linear(0.3, 0.22, 0.13), linear(0.2, 0.17, 0.11), linear(0.33, 0.31, 0.24), linear(0.46, 0.44, 0.39), linear(0.62, 0.52, 0.35), linear(0.42, 0.37, 0.29)],
    grassy: (type, x, y, off) => (type === 4 || y > core.path(x) ? 0 : 0.85 * smooth(8, 15, off)),
    tufts: (type, x, off, y) => type !== 4 && y < core.path(x) && off > 6.5 && !(x > 86 && x < 124),
    lift: (x, y) => { const off = y - core.path(x); return off > 0 ? -3.4 * inside(x, 2, 170, 14) * smooth(11, 40, off) : -0.6 * inside(x, 88, 122) * smooth(8, 30, -off); },
    palms: 88, noPalm: (x, y) => y > core.path(x) - 7, yard: 159,
    groves: [],
    trees: [[-9, -11], [178, -12], [186, -9]],
    rocks: [[60, 13, 1.2], [79, 14, 1.5], [92, 7, 1.7], [98, -7.5, 1.3], [104, 7.5, 1.9], [113, -8, 1.6], [118, 7, 1.4], [125, 15, 1.3], [148, 16, 1.6]],
    homes: [[-3, -12], [8, -13.5], [36, -13], [62, -13], [132, -14], [166, -13], [177, -13]],
    flags: [160], grazing: [],
    water: [[-30, 55, 12, 480, -0.25, SEA], [55, 89, 5.5, 480, -0.25, SEA], [89, 121, -170, 480, -0.25, SEA], [121, 230, 15, 480, -0.25, SEA]],
    ships: [[70, 150, 0.5, 1], [150, 230, 2.4, 1.15], [10, 260, -0.4, 0.9]], platforms: [[42, 46], [108, 38], [138, 62]],
  },
];

// Bentuk dan bahan yang dipakai semua level; tidak ikut dibuang.
export function makeStock(textures, materials, plants, baker, water) {
  // Tiang dan batang: satu tabung satuan yang direntangkan, dengan serat berukuran asli.
  const plain = (color, roughness = 0.9, set = null, more = {}) => surface(baker, { color, roughness, set, metric: true, ...more });
  const pole = new T.CylinderGeometry(1, 1, 1, 12);
  pole.userData.shared = true;
  // Rumpun dipakai semua level: padi, rumput, dan gelagah.
  const tufts = { rice: grassTuft({ blades: 11, height: 0.95, width: 0.03, spread: 0.34, bottom: linear(0.07, 0.13, 0.02), top: linear(0.42, 0.46, 0.09), seed: 9, segments: 2 }), tuft: grassTuft({ blades: 7, height: 0.36, width: 0.023, spread: 0.24, bottom: linear(0.055, 0.1, 0.018), top: linear(0.24, 0.34, 0.06), segments: 2 }), reed: grassTuft({ blades: 12, height: 1.15, width: 0.03, spread: 0.5, bottom: linear(0.06, 0.1, 0.02), top: linear(0.3, 0.34, 0.09), seed: 4 }) };
  return { textures, materials, plants, baker, water, pole, tufts, plain, bark: plain(0x7d6550, 0.95, 'bark'), wood: plain(0x7a553a, 0.85, 'woodOld'), stone: plain(0x92928b, 0.9, 'stone'), bamboo: plain(0xc9b464, 0.5, 'bamboo'), rope: plain(0xc4a972, 0.95, 'thatch') };
}

export function* buildLand(level, stock, weather) {
  const { textures, baker, water, materials, plants, pole, plain, tufts: { rice, tuft, reed } } = stock, shape = core.shape(), obstacles = core.obstacles(), features = core.features(), look = core.look(level);
  const theme = level === look ? THEMES[look] : legTheme(level, look, THEMES[look], { shape, obstacles, features, waters: { STREAM, PADDY, TEA, TORRENT, SEA } }), middle = theme.center ?? (() => 0);
  const root = new T.Group(), random = randomFrom(2024), thinned = [], canopies = [], lampSpots = [], homeSpots = [], updates = [], owned = new Set();
  const own = (material) => { owned.add(material); return material; }, add = (...objects) => root.add(...objects), floor = (x, y) => groundHeight(theme, shape, x, y);
  const soil = own(groundMaterial(baker, weather)); add(yield* buildGround(soil, theme, shape, features)); yield 0.4;

  // Air: satu bahan untuk tiap jenis, dipakai semua bidang sejenis.
  const waters = new Map(), wet = (look) => { if (!waters.has(look)) waters.set(look, own(water.make(look))); return waters.get(look); };
  const addWater = (x0, x1, y0, y1, z, look) => { const mesh = new T.Mesh(new T.PlaneGeometry(x1 - x0, y1 - y0).rotateX(-Math.PI / 2).translate((x0 + x1) / 2, 0, (y0 + y1) / 2), wet(look)); mesh.position.y = z; mesh.receiveShadow = true; add(mesh); return mesh; };
  const floods = [];
  for (const [x0, x1, y0, y1, z, look] of theme.water) { const mesh = addWater(x0, x1, y0, y1, z, look); if (shape.find('River')) { mesh.userData.moves = true; floods.push({ mesh, z }); } }
  // Petak sawah di tiap undakan.
  if (features.steps.length) {
    const edges = [...features.steps.map((s) => s.x), shape.find('Terrace').to];
    edges.slice(0, -1).forEach((edge, i) => { const x0 = edge + 0.42, x1 = edges[i + 1] - 0.42; addWater(x0, x1, middle((x0 + x1) / 2) - 19.5, middle((x0 + x1) / 2) + 19.5, core.elevation((x0 + x1) / 2) - 0.235, PADDY); });
  }
  if (features.puddles.length) {
    const murk = wet(MURK), disc = new T.CircleGeometry(1, 56).rotateX(-Math.PI / 2);
    // Tepi genangan sedikit berombak supaya tidak tampak seperti cakram.
    const rim = disc.attributes.position; for (let i = 1; i < rim.count; i++) { const a = Math.atan2(rim.getZ(i), rim.getX(i)), k = 1 + 0.05 * Math.sin(a * 3) + 0.04 * Math.sin(a * 7 + 1); rim.setX(i, rim.getX(i) * k); rim.setZ(i, rim.getZ(i) * k); }
    for (const p of features.puddles) { const y = core.path(p.x) + p.offset, mesh = new T.Mesh(disc, murk); mesh.position.copy(at(p.x, y, core.sample(p.x, y, true).height + 0.145)); mesh.scale.set(p.halfX * 0.97, 1, p.halfY * 0.97); mesh.receiveShadow = true; add(mesh); }
  }

  // Padi berbaris dan rumput, dipecah per petak supaya yang di luar pandangan tidak digambar.
  const shuffled = (list) => { for (let i = list.length - 1; i > 0; i--) { const j = Math.floor(random() * (i + 1)); [list[i], list[j]] = [list[j], list[i]]; } return list; };
  const keep = (mesh) => { mesh.userData.full = mesh.count; thinned.push(mesh); add(mesh); };
  const scatter = (geometry, list) => { if (!list.length) return; const mesh = plants.grove(geometry, plants.blades, shuffled(list), { cast: false, vary: 0.14 }); mesh.userData.full = list.length; thinned.push(mesh); add(mesh); };
  const place = (x, y, low = 0.8, high = 1.2) => { const size = mix(low, high, random()); return matrix(at(x, y, floor(x, y) - 0.015), yawTurn(random() * 6.28), new T.Vector3(mix(0.85, 1.15, random()), size, mix(0.85, 1.15, random()))); };
  const field = shape.find('RiceField');
  if (field) for (let from = field.from + 3; from < field.to - 3; from += 8.5) {
    const list = [];
    for (let x = from + 0.5; x < Math.min(field.to - 3, from + 8.1); x += 0.42) for (const side of [-1, 1]) for (let off = 4.6; off < 22; off += 0.4) {
      const y = core.path(x) + side * off + (random() - 0.5) * 0.14;
      if (Math.abs(y - middle(x)) < 20.5 && Math.abs(off - 11.6) > 0.35) list.push(place(x, y));
    }
    scatter(rice, list); yield;
  }
  if (features.steps.length) for (const { x: edge } of features.steps) {
    const list = [];
    for (let x = edge + 0.8; x < edge + 4.4; x += 0.42) for (const side of [-1, 1]) for (let off = 5.3; off < 19; off += 0.42) list.push(place(x, core.path(x) + side * off + (random() - 0.5) * 0.14));
    scatter(rice, list); yield;
  }
  // Rumput: rapat di dekat jalan, makin jarang ke tepi. Tiap petak dipisah supaya jumlahnya bisa berkurang menurut jarak.
  const wild = (x, y, off, s) => (theme.tufts ? theme.tufts(s.type, x, off, y) : s.type === 0) && s.water <= 0 && !(x > theme.yard && off < 7.2);
  for (let from = -28; from < shape.goal + 34; from += 16.75) {
    const list = [];
    for (let i = 0; i < 5200; i++) {
      if (i % 650 === 0) yield;
      const x = from + random() * 16.75, off = 3.4 + random() ** 1.7 * 25, y = core.path(x) + off * (random() < 0.5 ? -1 : 1), s = core.sample(x, y, true);
      if (wild(x, y, off, s) && 0.35 + 0.65 * Math.sin(x * 0.7 + Math.sin(y * 0.6) * 2) * Math.sin(y * 0.5 + x * 0.21) + random() * 0.8 > 0.3) list.push(place(x, y, 0.55, 1.35));
    }
    yield; scatter(tuft, list); yield 0.4 + 0.35 * clamp((from + 28) / (shape.goal + 62), 0, 1);
  }

  // Pohon kelapa dan rumpun bambu.
  const palms = [], groves = [], span = shape.goal + 56;
  const addPalm = (x, y, height) => palms.push(matrix(at(x, y, floor(x, y) - 0.05), yawTurn(random() * 6.28), (height / 8.2)));
  for (const o of obstacles) if (o.kind === 0) addPalm(o.x, o.y, o.height);
  for (let i = 0; i < theme.palms; i++) {
    const x = -24 + random() * span, off = 12 + random() * 26, y = core.path(x) + off * (random() < 0.5 ? -1 : 1);
    if (theme.wet(x, y) > 0.05 || theme.noPalm(x, y)) continue;
    addPalm(x, y, 6.5 + random() * 4.5);
  }
  for (const x of theme.groves) { const y = core.path(x) + (x % 2 ? -9 : 9); groves.push(matrix(at(x, y, floor(x, y)), yawTurn(random() * 6), 1)); }
  for (let i = 0; i < 16; i++) { const x = -20 + random() * (span - 12), y = middle(x) + (24 + random() * 12) * (random() < 0.5 ? -1 : 1); if (theme.wet(x, y) < 0.05 && !theme.pines && !theme.ships) groves.push(matrix(at(x, y, floor(x, y)), yawTurn(random() * 6), 1 + random() * 0.4)); }
  for (const o of obstacles) if (o.kind === 7) groves.push(matrix(at(o.x, o.y, o.z - 0.05), yawTurn(random() * 6), 1.05));
  const chunks = (list) => { const out = {}; for (const m of list) (out[Math.floor(m.elements[12] / 45)] ??= []).push(m); return Object.values(out); };
  for (const list of chunks(palms)) { add(plants.palms(list)); yield; }
  for (const list of chunks(groves)) { add(plants.bamboos(list)); yield; }
  if (theme.pines) buildPines();
  yield;

  // Seluruh gumpalan daun satu pohon digambar sekaligus. Tajuk disembunyikan bila menghalangi kamera.
  const addCanopy = (blobs, center, reach) => {
    const leaves = plants.canopy(blobs.map(({ x, y, z, size, turn }) => matrix(new T.Vector3(x, y, z), yawTurn(turn), size * 1.12)));
    add(leaves); canopies.push({ leaves, center, reach });
  };
  const addTree = (x, y, height) => {
    const base = at(x, y, floor(x, y)), trunk = new T.Mesh(scaleUV(new T.CylinderGeometry(0.17, 0.3, height * 0.8, 14, 6), 1.5, height * 0.8), stock.bark), blobs = [];
    trunk.position.copy(base).y += height * 0.4; trunk.castShadow = true;
    for (let i = 0; i < 7; i++) {
      const size = 1.2 + random() * 0.8;
      blobs.push({ size, x: base.x + (random() - 0.5) * 3.2, y: base.y + height * (0.74 + random() * 0.32), z: base.z + (random() - 0.5) * 3.2, turn: random() * 6 });
    }
    add(trunk);
    addCanopy(blobs, new T.Vector3(base.x, base.y + height * 0.9, base.z), 3.4);
  };
  for (const [x, y] of theme.trees) addTree(x, core.path(x) + y, 7 + random() * 3);

  // Batu, pagar, sumur.
  const rocks = [], posts = [], rails = [];
  for (const o of obstacles) {
    const base = at(o.x, o.y, o.z);
    if (o.kind === 1) addTree(o.x, o.y, o.height);
    else if (o.kind === 2) rocks.push(matrix(base.clone().setY(base.y - 0.12), yawTurn(random() * 6), o.radius * 1.75));
    else if (o.kind === 3) {
      posts.push(between(new T.Matrix4(), base.clone().setY(base.y - 0.3), base.clone().setY(base.y + o.height), 0.075));
      for (const b of obstacles) if (b.kind === 3 && b.x > o.x && b.x - o.x < 11.5 && Math.abs(b.y - o.y) < 4) for (const z of [0.5, 1]) rails.push(between(new T.Matrix4(), base.clone().setY(o.z + z), at(b.x, b.y, b.z + z), 0.035));
    } else if (o.kind === 4) {
      const ring = new T.Mesh(new T.CylinderGeometry(0.6, 0.64, o.height, 20, 1, true), own(plain(0x92928b, 0.9, 'stone', { side: T.DoubleSide, moss: 0.7 }))), lip = new T.Mesh(new T.TorusGeometry(0.57, 0.08, 8, 22).rotateX(Math.PI / 2), stock.stone), pool = new T.Mesh(new T.CircleGeometry(0.55, 20).rotateX(-Math.PI / 2), wet(PADDY));
      scaleUV(ring.geometry, 3.9, o.height); scaleUV(lip.geometry, 3.6, 0.5); ring.position.copy(base).y += o.height / 2; lip.position.copy(base).y += o.height; pool.position.copy(base).y += o.height - 0.35;
      for (const m of [ring, lip]) m.castShadow = m.receiveShadow = true;
      add(ring, lip, pool);
    }
  }
  for (const [x, y, s] of theme.rocks) rocks.push(matrix(at(x, core.path(x) + y, Math.max(floor(x, core.path(x) + y), -0.75) - 0.1), yawTurn(random() * 6), s));
  add(assetInstances('SM_BatuSungai', materials, rocks), instanced(pole, stock.wood, posts), instanced(pole, stock.bamboo, rails));

  yield 0.78; yield* buildUndergrowth(); yield 0.88;

  for (const kind of ['Bridge', 'Narrow']) { const crossing = shape.find(kind); if (crossing) updates.push(buildBridge(crossing, core.deckHalf((crossing.from + crossing.to) / 2), kind)); }
  const raft = shape.find('Raft'); if (raft) updates.push(buildRaft(raft));
  const tide = shape.find('Tide'); if (tide) updates.push(buildTide(tide));
  if (theme.falls) updates.push(buildFalls(theme.falls));
  if (theme.ships) updates.push(buildHarbour());
  const glow = buildLamps();
  if (features.roots.length) buildRoots();
  yield 0.94;

  // Rumah warga memakai aset rumah yang sama dengan detail rendah.
  const homes = { SM_Rumah_Tiang_Jauh: [], SM_Rumah_Badan_Jauh: [], SM_Rumah_Atap_Jauh: [], SM_Rumah_Ukiran_Jauh: [], SM_Tangga: [], SM_Jendela: [] };
  const lights = [];
  for (const [x, off] of theme.homes) {
    const y = core.path(x) + off, yaw = (off > 0 ? -1 : 1) * Math.PI / 2, base = matrix(at(x, y, floor(x, y) + 1.72), yawTurn(yaw + (random() - 0.5) * 0.12));
    const put = (name, px, py, pz, turn = 0, scale = 1) => homes[name].push(base.clone().multiply(matrix(at(px, py, pz), yawTurn(turn), scale)));
    put('SM_Rumah_Tiang_Jauh', 0, 0, 0); put('SM_Rumah_Badan_Jauh', 0, 0, 0); put('SM_Rumah_Atap_Jauh', 0, 0, 0); put('SM_Rumah_Ukiran_Jauh', 0, 0, 0); put('SM_Tangga', 3.72, 0, -1.78, Math.PI);
    for (const wx of [-1.775, 1.775]) for (const side of [-1, 1]) put('SM_Jendela', wx, side * 1.97, 0.04);
    for (const { x: px, y: py, z: pz, turn, wide, tall } of HOME_LIGHTS) lights.push(base.clone().multiply(matrix(at(px, py, pz), yawTurn(turn), new T.Vector3(wide, tall, 1))));
    homeSpots.push(at(4.4, 0, -0.2).applyMatrix4(base));
  }
  const windows = instanced(new T.PlaneGeometry(1, 1), materials.glow, lights, { cast: false, receive: false }); windows.renderOrder = 2; if (lights.length) add(windows);
  for (const [name, list] of Object.entries(homes)) add(assetInstances(name, materials, list, { cast: name !== 'SM_Rumah_Ukiran_Jauh' && name !== 'SM_Jendela' }));

  // Titik tujuan: umpak batu dan umbul-umbul.
  const pads = [], poles = [], goal = shape.goal, goalY = core.path(goal), dyes = [0xc2185b, 0xf2b632, 0x0f7a5a, 0xc2185b].map((color) => new T.Color(color));
  for (let i = 0; i < 6; i++) { const p = core.post(i); pads.push(matrix(at(goal + p[0], goalY + p[1], core.sample(goal + p[0], goalY + p[1], true).height + 0.015), undefined, new T.Vector3(0.38, 0.06, 0.38))); }
  const cloth = new T.PlaneGeometry(0.5, 2.6, 3, 10).translate(0.27, 0, 0), hung = [];
  const addFlag = (x, y, i) => {
    const base = at(x, y, core.height(x, y)), tip = base.clone(); tip.y += 4.4; poles.push(between(new T.Matrix4(), base, tip, 0.035));
    base.y += 3; hung.push([matrix(base), dyes[i % 4]]);
  };
  [[-4.6, -3.6], [4.6, -3.6], [-4.6, 3.6], [4.6, 3.6]].forEach(([dx, dy], i) => addFlag(goal + dx, goalY + dy, i));
  theme.flags.forEach((x, i) => { for (const side of [-1, 1]) addFlag(x, core.path(x) + side * 5.4, i + (side > 0 ? 1 : 0)); });
  const flutter = { value: 0 }, gust = { value: 0 }, turning = { value: 0 }; buildFlags();
  add(instanced(pole, stock.stone, pads), instanced(pole, stock.bamboo, poles));
  // Untaian bendera kertas di kedua sisi tempat tujuan.
  { const pieces = [], PENNANT = new T.BufferGeometry(); PENNANT.setAttribute('position', new T.Float32BufferAttribute([-0.15, 0, 0, 0.15, 0, 0, 0, -0.36, 0.04], 3)); PENNANT.setIndex([0, 2, 1]); PENNANT.computeVertexNormals();
    const tones = [linear(0.55, 0.02, 0.1), linear(0.85, 0.5, 0.05), linear(0.02, 0.25, 0.14), linear(0.8, 0.75, 0.66), linear(0.05, 0.16, 0.42)], line = [];
    for (const side of [-1, 1]) { const a = at(goal - 4.6, goalY + side * 3.6, core.height(goal - 4.6, goalY + side * 3.6) + 4.3), b = at(goal + 4.6, goalY + side * 3.6, core.height(goal + 4.6, goalY + side * 3.6) + 4.3), spot_ = (t) => { const p = a.clone().lerp(b, t); p.y -= 0.75 * 4 * t * (1 - t); return p; }; for (let i = 0; i < 22; i++) { line.push(between(new T.Matrix4(), spot_(i / 22), spot_((i + 1) / 22), 0.009)); pieces.push([PENNANT, tones[i % 5], matrix(spot_((i + 0.5) / 22), new T.Quaternion().setFromEuler(new T.Euler(0.25 * Math.sin(i * 1.9), 0, 0)))]); } }
    add(new T.Mesh(own(merged(pieces)), own(new T.MeshStandardMaterial({ vertexColors: true, roughness: 0.9, side: T.DoubleSide }))), instanced(pole, stock.wood, line)); }

  // Kerbau merumput di pinggir, dan kerbau yang rebah di jalan.
  add(assetInstances('SM_Kerbau', materials, theme.grazing.map(([x, off, yaw]) => { const y = core.path(x) + off; return matrix(at(x, y, floor(x, y) - 0.05), yawTurn(yaw), 1); })));
  if (features.herd.length) updates.push(buildHerd());

  settle(freeze(root)); yield 1;

  // Umbul-umbul: semua digambar sekaligus, dan kibarannya dihitung kartu grafis untuk gambar maupun bayangannya.
  function buildFlags() {
    const wave = (shader) => {
      Object.assign(shader.uniforms, { flutter, gust, turning });
      shader.vertexShader = shader.vertexShader.replace('#include <common>', '#include <common>\nuniform float flutter, gust, turning; mat3 flagTurn(){ float a = .5 + sin(turning + float(gl_InstanceID)) * .3, c = cos(a), s = sin(a); return mat3(c, 0., -s, 0., 1., 0., s, 0., c); }')
        .replace('#include <beginnormal_vertex>', '#include <beginnormal_vertex>\nobjectNormal = flagTurn() * objectNormal;')
        .replace('#include <begin_vertex>', 'vec3 transformed = flagTurn() * vec3(position.xy, sin(flutter + float(gl_InstanceID) * 2. + position.y * 1.8 + position.x * 3.) * .16 * position.x * (1. + 1.4 * gust));');
    };
    const material = own(new T.MeshStandardMaterial({ roughness: 0.85, side: T.DoubleSide })), dark = own(new T.MeshDepthMaterial()); material.onBeforeCompile = (shader) => { share(shader); wave(shader); }; dark.onBeforeCompile = wave; material.customProgramCacheKey = dark.customProgramCacheKey = () => 'umbul-umbul';
    const mesh = instanced(cloth, material, hung.map(([place]) => place), { receive: false }); hung.forEach(([, dye], i) => mesh.setColorAt(i, dye)); mesh.customDepthMaterial = dark; mesh.boundingSphere.radius += 1; add(mesh);
  }

  // Semak, pakis, pisang, gelagah, dan kerikil di tepian: hanya hiasan, jadi selalu di luar jalur yang dilewati rumah.
  function* buildUndergrowth() {
    const bushes = [], ferns = [], bananas = [], reeds = [], pebbles = [], clearOf = (x, y, gap) => obstacles.every((o) => Math.hypot(o.x - x, o.y - y) > o.radius + gap) && theme.homes.every(([hx, off]) => Math.hypot(hx - x, core.path(hx) + off - y) > 4.6);
    const put = (list, x, y, low, high, sink = 0.05) => list.push(matrix(at(x, y, floor(x, y) - sink), yawTurn(random() * 6.28), mix(low, high, random())));
    for (let i = 0; i < 900; i++) {
      if (i % 150 === 0) yield;
      const x = -26 + random() * (shape.goal + 54), off = 7.6 + random() ** 1.2 * 27, y = core.path(x) + off * (random() < 0.5 ? -1 : 1), s = core.sample(x, y, true); if (s.water > 0 || theme.wet(x, y) > 0.35 || (Math.abs(off) < 26 && !wild(x, y, off, s)) || !clearOf(x, y, 0.8)) continue;
      const kind = random(); if (kind < 0.42) put(ferns, x, y, 0.7, 1.35); else if (kind < 0.86) put(bushes, x, y, 0.35, 0.95, -0.12); else if (off > 10.5 && !theme.pines) put(bananas, x, y, 0.8, 1.25);
    }
    for (const [x, off, size] of theme.rocks) for (let i = 0; i < 3; i++) { const a = random() * 6.28, px = x + Math.cos(a) * size * 1.5, py = core.path(x) + off + Math.sin(a) * size * 1.5; if (Math.abs(py - core.path(px)) > 6.4 && core.sample(px, py, true).water <= 0 && floor(px, py) > -0.05) put(ferns, px, py, 0.5, 0.9); }
    // Tepian air: cari tempat tinggi tanah memotong muka air, lalu tabur kerikil dan gelagah di sana.
    for (const [x0, x1, y0, y1, z, look] of theme.water) if (look !== PADDY) for (let i = 0; i < 2600; i++) {
      if (i % 500 === 0) yield;
      const x = Math.min(shape.goal, x0 - 4 + random() * (x1 - x0 + 8)), y = Math.max(y0, core.path(x) - 34) + random() * (Math.min(y1, core.path(x) + 34) - Math.max(y0, core.path(x) - 34)), h = floor(x, y) - z, off = Math.abs(y - core.path(x)); if (off < 4.8 || h > 0.32 || h < -0.4) continue;
      if (random() < 0.8) pebbles.push(matrix(at(x, y, floor(x, y) + 0.01), yawTurn(random() * 6.28), new T.Vector3(1, 0.62, 0.8).multiplyScalar(0.05 + 0.2 * random() ** 3))); else if (h > -0.12 && look !== SEA && off > 6) reeds.push(place(x, y, 0.7, 1.3));
    }
    for (const list of chunks(bushes)) keep(plants.bushes(shuffled(list))); yield; for (const list of chunks(ferns)) keep(plants.ferns(shuffled(list))); yield; for (const list of chunks(bananas)) add(plants.bananas(list)); for (const list of chunks(reeds)) scatter(reed, list); yield;
    if (pebbles.length) { const stone = new T.IcosahedronGeometry(1, 2), p = stone.attributes.position; for (let i = 0; i < p.count; i++) { const v = new T.Vector3().fromBufferAttribute(p, i), k = 1 + 0.1 * Math.sin(v.x * 3 + 1) + 0.08 * Math.sin(v.z * 4 + v.y * 3); p.setXYZ(i, v.x * k, v.y * k, v.z * k); } stone.computeVertexNormals(); for (const list of chunks(pebbles)) keep(plants.grove(stone, stock.stone, shuffled(list), { cast: false, vary: 0.22 })); }
  }

  // Papan mengikuti ayunan simulasi; tiang dan tali pegangan diam.
  // Di atas jurang jembatannya digantung: tanpa tiang di tengah, dengan kabel utama dari gapura di kedua ujung.
  function buildBridge({ from, to }, half, kind) {
    const hanging = shape.chasm > 3;
    const plankCount = Math.floor((to - from) / PLANK);
    const plankShade = new Float32Array(plankCount * 3), planks = new T.InstancedMesh(metreUV(new T.BoxGeometry(PLANK * 0.93, 0.07, half * 2)), own(plain(kind === 'Narrow' ? 0xb99a62 : 0xb07f50, 0.82, 'woodOld', { metric: 'plank' })), plankCount);
    for (let i = 0; i < plankCount; i++) plankShade.fill(0.68 + random() * 0.32, i * 3, i * 3 + 3);
    planks.instanceColor = new T.InstancedBufferAttribute(plankShade, 3);
    planks.castShadow = planks.receiveShadow = true; planks.frustumCulled = false;
    const piles = [], ropes = [];
    for (const side of [-1, 1]) {
      let last = null;
      for (let x = from + 2; x <= to - 1; x += 3.25) {
        const y = core.path(x) + side * (half + 0.08), deck = core.sample(x, core.path(x)).height, top = at(x, y, deck + 1);
        piles.push(between(new T.Matrix4(), at(x, y, hanging ? deck - 0.25 : Math.min(deck, -1.5) - 0.6), top, hanging ? 0.06 : 0.095));
        if (last) for (const [drop, height] of [[0.14, 0], [0.12, -0.42]]) {
          const a = last.clone(), b = top.clone(), m = a.clone().lerp(b, 0.5); a.y += height; b.y += height; m.y += height - drop;
          ropes.push(between(new T.Matrix4(), a, m, 0.022), between(new T.Matrix4(), m, b, 0.022));
        }
        last = top;
      }
      if (hanging) {
        const y = (x) => core.path(x) + side * (half + 0.3), base = core.elevation((from + to) / 2), sag = (x) => { const t = (x - from) / (to - from); return base + 1.05 + 3.6 * (2 * t - 1) ** 2; };
        for (const x of [from + 0.4, to - 0.4]) piles.push(between(new T.Matrix4(), at(x, y(x), base - 1), at(x, y(x), base + 4.9), 0.17));
        for (let x = from + 0.4; x < to - 0.5; x += 1.65) { const next = Math.min(to - 0.4, x + 1.65); ropes.push(between(new T.Matrix4(), at(x, y(x), sag(x)), at(next, y(next), sag(next)), 0.05)); if (x > from + 1) ropes.push(between(new T.Matrix4(), at(x, y(x), sag(x)), at(x, core.path(x) + side * half, base + 0.4), 0.018)); }
      }
    }
    const beams = [];
    for (const y of [-half + 0.8, 0, half - 0.8]) for (let x = from + 1; x < to - 1; x += 4) beams.push(between(new T.Matrix4(), at(x, core.path(x) + y, core.sample(x, core.path(x)).height - 0.2), at(x + 4, core.path(x + 4) + y, core.sample(Math.min(x + 4, to), core.path(x + 4)).height - 0.2), 0.09));
    add(planks, instanced(pole, stock.wood, piles), instanced(pole, stock.rope, ropes), instanced(pole, stock.wood, beams));
    const spot = new T.Vector3(), turn = new T.Quaternion(), m4 = new T.Matrix4(), one = new T.Vector3(1, 1, 1);
    // Papan titian yang menyerong ikut diputar supaya tepinya rata.
    const slant = Array.from({ length: plankCount }, (_, i) => { const x = from + PLANK * (i + 0.5); return Math.atan2(core.path(x + 0.5) - core.path(x - 0.5), 1); }), mids = slant.map((_, i) => core.path(from + PLANK * (i + 0.5))), turns = slant.map((a) => yawTurn(a)), seen = new Float32Array(plankCount * 2).fill(NaN);
    return (S, time, dt, camera) => {
      planks.visible = camera.position.x > from - 130 && camera.position.x < to + 130; if (!planks.visible) return;
      let moved = false; // jembatan yang diam tidak perlu dihitung dan dikirim ulang
      for (let i = 0; i < plankCount; i++) {
        const x = from + PLANK * (i + 0.5), mid = mids[i], z = core.height(x, mid), roll = Math.atan2(core.height(x, mid + 1) - z, 1); if (Math.abs(z - seen[i * 2]) < 1e-4 && Math.abs(roll - seen[i * 2 + 1]) < 1e-4) continue;
        seen[i * 2] = z; seen[i * 2 + 1] = roll; moved = true;
        setTurn(turn, Math.cos(roll / 2), Math.sin(roll / 2), 0, 0); if (slant[i]) turn.premultiply(turns[i]);
        planks.setMatrixAt(i, m4.compose(spot.set(x, z - 0.04, mid), turn, one.set(1, 1, Math.cos(slant[i]))));
      }
      if (moved) planks.instanceMatrix.needsUpdate = true;
    };
  }

  // Beringin besar di tepi jalan, dengan akar yang melintang tepat di tempat simulasi menahannya.
  function buildRoots() {
    const skin = own(plain(0x86694c, 0.95, 'bark', { moss: 0.5 })), strands = [], rootSkin = own(plain(0x86694c, 0.95, 'bark', { moss: 0.4 }));
    features.roots.forEach(({ x: center }, n) => {
      const side = n % 2 ? -1 : 1, line = (shift, reach, sink) => new T.CatmullRomCurve3(Array.from({ length: 15 }, (_, i) => { const off = side * (reach - (i / 14) * (reach + 7.4)), y = core.path(center) + off, x = center + 0.22 * Math.sin(y * 0.8) + shift(off, i); return at(x, y, core.sample(x, y, true).height - sink - (i === 14 ? 0.12 : 0)); }));
      const tube = (curve, radius) => { const mesh = new T.Mesh(scaleUV(new T.TubeGeometry(curve, 60, radius, 10), 16, radius * 6.3), rootSkin); mesh.castShadow = mesh.receiveShadow = true; add(mesh); };
      tube(line(() => 0, 9.2, 0.075), 0.115);
      tube(line((off, i) => 0.24 + 0.1 * Math.sin(i * 1.3), 9.2, 0.03), 0.06); tube(line((off, i) => -0.26 - 0.08 * Math.sin(i * 1.7 + 1), 9.2, 0.03), 0.05);
      const y = core.path(center) + side * 10.4, base = at(center, y, floor(center, y)), trunk = new T.Mesh(scaleUV(new T.CylinderGeometry(0.75, 1.5, 6.4, 20, 8), 6.5, 6.4), skin), blobs = [];
      trunk.position.copy(base).y += 3; trunk.castShadow = trunk.receiveShadow = true;
      for (let i = 0; i < 9; i++) { const a = i * 0.7, foot = base.clone().add(new T.Vector3(Math.cos(a) * 2.1, -0.2, Math.sin(a) * 2.1)), knee = base.clone().add(new T.Vector3(Math.cos(a) * 0.7, 1.5, Math.sin(a) * 0.7)); strands.push(between(new T.Matrix4(), foot, knee, 0.2)); }
      for (let i = 0; i < 13; i++) { const a = random() * 6.28, r = 1.4 + random() * 3.4, top = base.clone().add(new T.Vector3(Math.cos(a) * r, 6 + random(), Math.sin(a) * r)), low = top.clone(); low.y -= 2 + random() * 3; strands.push(between(new T.Matrix4(), top, low, 0.035)); }
      for (let i = 0; i < 12; i++) { const a = random() * 6.28, r = random() * 4; blobs.push({ x: base.x + Math.cos(a) * r, y: base.y + 6.6 + random() * 2.6, z: base.z + Math.sin(a) * r, size: 2 + random() * 1.1, turn: a }); }
      add(trunk); addCanopy(blobs, new T.Vector3(base.x, base.y + 7.6, base.z), 5.6);
    });
    add(instanced(pole, skin, strands));
  }

  // Yang rebah terbenam sebatas perut; setelah diteriaki ia berdiri, lalu berjalan ke pinggir.
  function buildHerd() {
    const mesh = assetInstances('SM_Kerbau', materials, features.herd.map(() => matrix(new T.Vector3()))), m4 = new T.Matrix4(), one = new T.Vector3(1, 1, 1);
    for (const part of mesh.children) part.frustumCulled = false; add(mesh);
    return (S, time) => {
      features.herd.forEach((b, i) => {
        const away = S[K.Herd + i], stand = smooth(0, 0.15, away), walk = smooth(0.15, 1, away), y = core.path(b.x) + mix(b.offset, b.aside, walk), moving = away > 0.15 && away < 1, home = 0.5 + i * 2.2, side = b.aside > 0 ? Math.PI / 2 : -Math.PI / 2;
        const yaw = mix(home, side, smooth(0.05, 0.3, away)), bob = moving ? 0.04 * Math.abs(Math.sin(time * 7)) : 0, breath = 0.015 * Math.sin(time * 1.6 + i);
        m4.compose(at(b.x, y, core.height(b.x, y) - 0.5 * (1 - stand) + bob + breath), yawTurn(yaw + (moving ? 0.05 * Math.sin(time * 7) : 0)), one);
        for (const part of mesh.children) part.setMatrixAt(i, m4);
      });
      for (const part of mesh.children) part.instanceMatrix.needsUpdate = true;
    };
  }

  // Rakit: batang bambu berjajar tiap ruas, diikat balok melintang, mengambang mengikuti hitungan simulasi.
  function buildRaft({ from, to }) {
    const long = shape.pontoon, half = core.deckHalf((from + to) / 2), count = Math.ceil((to - from) / long), across = 26, each = across + 3, total = count * each, parts = [], marks = [];
    for (let i = 0; i < across; i++) { const y = -half + 0.12 + (i / (across - 1)) * (half * 2 - 0.24); parts.push(between(new T.Matrix4(), at(-long / 2 + 0.05, y, -0.13 + 0.012 * (i % 3)), at(long / 2 - 0.05, y, -0.13 + 0.012 * (i % 3)), 0.125)); }
    for (const x of [-long * 0.36, 0, long * 0.36]) parts.push(between(new T.Matrix4(), at(x, -half, -0.3), at(x, half, -0.3), 0.1));
    const poles_ = new T.InstancedMesh(pole, own(plain(0xcdb765, 0.55, 'bamboo')), total), tint = new Float32Array(total * 3); for (let i = 0; i < total; i++) tint.fill(0.62 + random() * 0.38, i * 3, i * 3 + 3);
    poles_.instanceColor = new T.InstancedBufferAttribute(tint, 3); poles_.castShadow = poles_.receiveShadow = true; poles_.frustumCulled = false; add(poles_);
    for (let i = 0; i <= count; i++) for (const side of [-1, 1]) { const x = Math.min(from + i * long, to - 0.6), y = core.path(x) + side * (half + 0.95); marks.push(between(new T.Matrix4(), at(x, y, -2), at(x, y, 1.5), 0.08)); }
    add(instanced(pole, stock.wood, marks));
    const base = new T.Matrix4(), m4 = new T.Matrix4(), turn = new T.Quaternion(), pitch = new T.Quaternion(), one = new T.Vector3(1, 1, 1), axis = new T.Vector3(0, 0, 1);
    return (S, time, dt, camera) => {
      poles_.visible = camera.position.x > from - 110 && camera.position.x < to + 110; if (!poles_.visible) return;
      for (let i = 0; i < count; i++) {
        const x = Math.min(from + (i + 0.5) * long, to - 0.5), mid = core.deck(x), z = core.height(x, mid), roll = Math.atan2(core.height(x, mid + 1) - core.height(x, mid - 1), 2), rise = Math.atan2(core.height(x + 1.6, mid) - core.height(x - 1.6, mid), 3.2);
        setTurn(turn, Math.cos(roll / 2), Math.sin(roll / 2), 0, 0).premultiply(pitch.setFromAxisAngle(axis, i === 0 || i === count - 1 ? rise : 0));
        base.compose(at(x, mid, z), turn, one);
        for (let k = 0; k < each; k++) poles_.setMatrixAt(i * each + k, m4.multiplyMatrices(base, parts[k]));
      }
      poles_.instanceMatrix.needsUpdate = true;
    };
  }

  // Ombak yang naik ke jalan: tinggi airnya diambil dari simulasi, buihnya di tempat airnya tipis.
  function buildTide({ from, to }) {
    const nx = 36, ny = 34, x0 = from - 3, dx = (to - from + 6) / (nx - 1), y0 = -13, dy = 1.2, geometry = new T.PlaneGeometry(1, 1, nx - 1, ny - 1), p = geometry.attributes.position, color = new Float32Array(p.count * 4), normal = geometry.attributes.normal;
    geometry.setAttribute('color', new T.BufferAttribute(color, 4)); p.setUsage(T.DynamicDrawUsage); geometry.attributes.color.setUsage(T.DynamicDrawUsage); for (let i = 0; i < normal.count; i++) normal.setXYZ(i, 0, 1, 0);
    const material = own(water.make({ color: 0xffffff, ripple: 0.8, size: 5, flow: [0, -1.4], veil: true, vertexColors: true, opacity: 1, depthWrite: false, side: T.DoubleSide })); const sheet = new T.Mesh(geometry, material); sheet.frustumCulled = false; sheet.renderOrder = 2; add(sheet);
    const sea = theme.water[0][4], along = Array.from({ length: nx }, (_, i) => core.path(x0 + i * dx)); let skip = 0;
    return (S, time, dt, camera) => {
      sheet.visible = camera.position.x > from - 60 && camera.position.x < to + 60; if (!sheet.visible || skip++ % 2) return;
      for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) {
        const k = j * nx + i, x = x0 + i * dx, off = y0 + j * dy, y = along[i] + off, s = core.probe(x, y), out = smooth(13, 25, off), wet = s.water > 0.004, ripple = 0.02 * Math.sin(x * 1.7 + time * 2.1) * Math.sin(y * 1.3 - time * 1.7);
        p.setXYZ(k, x, mix(wet ? s.height + s.water + ripple * Math.min(1, s.water * 6) : s.height - 0.06, sea + 0.012, out), y);
        const thin = wet ? 1 - smooth(0.02, 0.1 + 0.03 * Math.sin(x * 0.9 + y * 1.7), s.water) : 0, side = smooth(x0, from + 2, x) * (1 - smooth(to - 2, to + 3, x)), c = k * 4; color[c] = mix(0.1, 1, thin); color[c + 1] = mix(0.42, 1, thin); color[c + 2] = mix(0.44, 1, thin); color[c + 3] = (wet ? mix(0.5, 0.85, thin) * smooth(0.004, 0.02, s.water) : 0) * (1 - out) * side;
      }
      p.needsUpdate = geometry.attributes.color.needsUpdate = true;
    };
  }

  function buildFalls({ x, y, wide, top, foot }) {
    const map = textures.water.clone(); map.repeat.set(1.4, 0.9);
    const sheet = new T.PlaneGeometry(wide, top - foot, 12, 10), p = sheet.attributes.position; for (let i = 0; i < p.count; i++) p.setZ(i, 0.5 * Math.sin(p.getX(i) * 1.9) + 1.6 * Math.max(0, p.getY(i) / (top - foot)) ** 2 * -1);
    sheet.computeVertexNormals();
    const material = own(new T.MeshStandardMaterial({ color: 0xdff0f0, roughness: 0.3, normalMap: map, normalScale: new T.Vector2(1.6, 1.6), transparent: true, opacity: 0.9, side: T.DoubleSide })), fall = new T.Mesh(sheet, material); fall.position.copy(at(x, y, (top + foot) / 2)); add(fall);
    const mist = own(new T.PointsMaterial({ map: textures.puff, color: 0xe9f4f3, size: 6, transparent: true, opacity: 0.4, depthWrite: false })), cloud = new T.BufferGeometry(), spots = new Float32Array(42 * 3), seeds = Array.from({ length: 42 }, () => [random(), random(), random()]); cloud.setAttribute('position', new T.BufferAttribute(spots, 3).setUsage(T.DynamicDrawUsage));
    const spray = new T.Points(cloud, mist); spray.frustumCulled = false; add(spray);
    return (S, time, dt, camera) => {
      map.offset.y = (time * 1.1) % 1; spray.visible = Math.abs(camera.position.x - x) < 90; if (!spray.visible) return;
      seeds.forEach(([a, b, c], i) => { const age = (time * (0.16 + 0.1 * b) + c) % 1; spots.set([x + (a - 0.5) * (wide + 5 * age), foot + 0.6 + age * 4.2, y + 1 + b * 2.4 + age * 3], i * 3); }); cloud.attributes.position.needsUpdate = true;
    };
  }

  // Pohon runjung berlapis untuk pegunungan, satu bentuk digambar berkali-kali.
  function buildPines() {
    const list = [];
    for (let tries = 0; list.length < theme.pines && tries < 600; tries++) {
      const x = -24 + random() * span, y = core.path(x) + (10.5 + random() ** 1.3 * 34) * (random() < 0.5 ? -1 : 1); if (theme.wet(x, y) > 0.05 || theme.noPalm(x, y)) continue;
      const size = 0.75 + random() * 0.6; list.push(matrix(at(x, y, floor(x, y) - 0.15), yawTurn(random() * 6), size));
    }
    for (const part of chunks(list)) add(plants.pines(part, stock.bark));
  }

  // Perahu di pasir, layar pinisi di laut, dan bagang tempat nelayan.
  function buildHarbour() {
    const hull = (long, wide, deep, sheer) => {
      const g = new T.PlaneGeometry(1, 1, 18, 8), p = g.attributes.position;
      for (let i = 0; i < p.count; i++) { const u = p.getX(i) * 2, a = (p.getY(i) + 0.5) * Math.PI, girth = Math.sqrt(Math.max(0, 1 - Math.abs(u) ** 2.6)); p.setXYZ(i, u * long / 2, deep * (1 - Math.sin(a) * girth) + sheer * u * u - deep * (1 - girth) * 0.15, -Math.cos(a) * wide * 0.5 * girth); }
      g.computeVertexNormals(); return g;
    };
    const paint = own(new T.MeshStandardMaterial({ vertexColors: true, roughness: 0.75, side: T.DoubleSide })), white = new T.Color(1, 1, 1), wood = linear(0.3, 0.18, 0.09), bench = new T.BoxGeometry(0.22, 0.05, 0.86), move = (x, y, z, sx = 1, sy = sx, sz = sx) => new T.Matrix4().compose(new T.Vector3(x, y, z), new T.Quaternion(), new T.Vector3(sx, sy, sz));
    const boat = merged([[hull(4.6, 1.15, 0.62, 0.42), white], [bench, wood, move(-0.8, 0.42, 0)], [bench, wood, move(0.7, 0.42, 0)]]), paints = [[0.05, 0.28, 0.5], [0.62, 0.12, 0.08], [0.72, 0.52, 0.1], [0.06, 0.38, 0.3]];
    const beached = obstacles.filter((o) => o.kind === 8), afloat = theme.afloat ?? [[30, 19, 0.3], [76, 21, 1.1], [101, 17, -0.4], [134, 23, 0.7]], fleet = new T.InstancedMesh(boat, paint, beached.length + afloat.length), tint = new T.Color(), m4 = new T.Matrix4(), one = new T.Vector3(1, 1, 1);
    beached.forEach((o, i) => { fleet.setMatrixAt(i, m4.compose(at(o.x, o.y, o.z - 0.04), yawTurn(Math.atan2(core.path(o.x + 1) - core.path(o.x - 1), 2) + 0.06 * (i % 3 - 1)), one)); });
    for (let i = 0; i < fleet.count; i++) fleet.setColorAt(i, tint.setRGB(...paints[i % paints.length], T.LinearSRGBColorSpace));
    fleet.castShadow = fleet.receiveShadow = true; fleet.frustumCulled = false; add(fleet);

    const sail = (points) => new T.ShapeGeometry(new T.Shape(points.map(([x, y]) => new T.Vector2(x, y)))), cloth_ = linear(0.82, 0.78, 0.68), mast = new T.CylinderGeometry(0.12, 0.2, 1, 6);
    const ship = merged([[hull(24, 5.6, 2.7, 1.9), linear(0.1, 0.07, 0.05)], [new T.BoxGeometry(6, 1.6, 3), linear(0.5, 0.42, 0.3), move(-6, 3, 0)], [mast, wood, move(3.5, 9.5, 0, 1, 17, 1)], [mast, wood, move(-4, 8, 0, 1, 14, 1)],
      [sail([[3.2, 4], [3.2, 15.5], [-3.2, 12], [-3.4, 4]]), cloth_], [sail([[-4.3, 4], [-4.3, 13], [-10.4, 10], [-10.8, 4]]), cloth_], [sail([[4, 16.5], [4.2, 5], [9.5, 4]]), cloth_], [sail([[4.6, 16.5], [9.8, 4.4], [13, 4.6]]), cloth_], [sail([[5.4, 16.8], [13.4, 5], [16.5, 5.4]]), cloth_], [sail([[3, 16], [-1.6, 13.4], [3, 18]]), cloth_], [sail([[-4.4, 13.6], [-8.8, 11], [-4.4, 15]]), cloth_]]);
    const ships = theme.ships.map(([x, y, yaw, size]) => { const mesh = new T.Mesh(ship, paint); mesh.position.copy(at(x, y, -1)); mesh.scale.setScalar(size); mesh.userData.yaw = yaw; mesh.userData.moves = true; add(mesh); return mesh; });

    const stilts = [], decks = []; for (const [x, y] of theme.platforms) {
      for (let i = 0; i < 4; i++) for (let j = 0; j < 4; j++) stilts.push(between(new T.Matrix4(), at(x + i * 1.6 - 2.4, y + j * 1.6 - 2.4, -4), at(x + i * 1.6 - 2.4, y + j * 1.6 - 2.4, 2.2), 0.06));
      for (let i = 0; i < 9; i++) decks.push(between(new T.Matrix4(), at(x + i * 0.65 - 2.6, y - 2.7, 1.9), at(x + i * 0.65 - 2.6, y + 2.7, 1.9), 0.07)); decks.push(between(new T.Matrix4(), at(x, y, 1.9), at(x, y, 3.4), 0.95), between(new T.Matrix4(), at(x - 3.6, y, 2.1), at(x + 5, y, 4.8), 0.05));
    }
    add(instanced(pole, stock.wood, stilts), instanced(pole, stock.bamboo, decks));
    return (S, time) => {
      afloat.forEach(([x, y, yaw], i) => { const roll = 0.06 * Math.sin(time * 1.1 + i * 2); fleet.setMatrixAt(beached.length + i, m4.compose(at(x, y, theme.water[0][4] - 0.22 + 0.07 * Math.sin(time * 0.9 + i)), yawTurn(yaw + 0.05 * Math.sin(time * 0.3 + i)).multiply(new T.Quaternion(Math.sin(roll), 0, 0, Math.cos(roll))), one)); }); fleet.instanceMatrix.needsUpdate = true;
      ships.forEach((mesh, i) => { mesh.quaternion.copy(yawTurn(mesh.userData.yaw)); mesh.rotateX(0.025 * Math.sin(time * 0.5 + i)); });
    };
  }

  // Lampu minyak di tepi jalan: menyala saat gelap atau berkabut, jadi jalannya tetap terbaca.
  function buildLamps() {
    const stands = [], bulbs = [], spots = lampSpots; let side = 1;
    for (let x = 9; x < shape.goal; x += 12.5) {
      const half = core.deckHalf(x), kind = shape.stages.findLast((stage) => x >= stage.from).kind, ridge = kind === 'Ridge', raft_ = kind === 'Raft', off = raft_ ? half + 0.95 : ridge ? 3.25 : half ? half + 0.1 : kind === 'Village' ? 4.6 : 5.3; side = -side;
      const y = core.path(x) + side * off, base = half && !ridge ? core.sample(x, core.path(x)).height : core.sample(x, y, true).height; if ((!half && core.sample(x, y, true).water > 0.02) || obstacles.some((o) => Math.hypot(o.x - x, o.y - y) < o.radius + 0.7)) continue;
      const top = base + 2.15; stands.push(between(new T.Matrix4(), at(x, y, base - (half ? 0.3 : 0.2)), at(x, y, top), 0.045), between(new T.Matrix4(), at(x, y, top - 0.05), at(x, y - side * 0.42, top + 0.02), 0.03)); bulbs.push(matrix(at(x, y - side * 0.4, top - 0.24), undefined, new T.Vector3(0.1, 0.24, 0.1))); spots.push(new T.Vector3(x, top - 0.22, y - side * 0.4));
    }
    const flame = own(new T.MeshBasicMaterial({ color: 0xffffff })), halo = own(new T.PointsMaterial({ map: textures.puff, color: 0xffa648, size: 3.4, transparent: true, opacity: 0, depthWrite: false, blending: T.AdditiveBlending, fog: false })), points = new T.BufferGeometry(); points.setAttribute('position', new T.Float32BufferAttribute(spots.flatMap((p) => p.toArray()), 3));
    const light = new T.Points(points, halo); light.frustumCulled = false; light.renderOrder = 3; add(instanced(pole, stock.bamboo, stands), instanced(pole, flame, bulbs, { cast: false, receive: false }), light);
    return (dark, time) => { const lit = smooth(0.25, 0.8, dark), flicker = 0.92 + 0.08 * Math.sin(time * 9); flame.color.setRGB(mix(0.32, 1.9 * flicker, lit), mix(0.25, 1.15 * flicker, lit), mix(0.17, 0.42, lit)); halo.opacity = 0.75 * lit * flicker; light.visible = lit > 0.01; };
  }

  const spot = new T.Vector3(), beside = new T.Vector3(); let density = 1;
  return {
    root, soil, theme, lamps: [...lampSpots, ...homeSpots],
    setDensity(value) { density = value; },
    // dark: 0 terang, 1 gelap atau berkabut; gale: seberapa kencang anginnya, 0 sampai 1.
    update(S, time, dt, camera, focus, gale, dark) {
      for (const step of updates) step(S, time, dt, camera);
      // Tumbuhan kecil berkurang bertahap menurut jarak; daftarnya sudah teracak, jadi menipisnya merata.
      for (const mesh of thinned) { const far = Math.max(0, spot.copy(mesh.boundingSphere.center).distanceTo(camera.position) - mesh.boundingSphere.radius * 0.6); mesh.count = Math.ceil(mesh.userData.full * density * mix(1, 0.12, smooth(18, 105, far))); mesh.visible = far < 170; }
      for (const { mesh, z } of floods) mesh.position.y = z + 0.08 * smooth(0.3, 1, S[K.Wetness]);
      glow(dark, time); windows.visible = dark > 0.02;
      for (const canopy of canopies) {
        const a = camera.position, ab = spot.subVectors(focus, a), t = clamp(beside.copy(canopy.center).sub(a).dot(ab) / Math.max(ab.lengthSq(), 1e-6), 0, 1);
        canopy.leaves.visible = beside.copy(a).addScaledVector(ab, t).distanceTo(canopy.center) > canopy.reach;
      }
      flutter.value = (flutter.value + dt * (3 + 4 * gale)) % (Math.PI * 2); gust.value = gale; turning.value = (time * 0.4) % (Math.PI * 2);
    },
    dispose() {
      root.removeFromParent();
      root.traverse((o) => { if (o.geometry && !o.geometry.userData.shared) o.geometry.dispose(); if (o.isInstancedMesh) o.dispose(); });
      for (const material of owned) { material.normalMap?.dispose(); material.dispose(); }
    },
  };
}
