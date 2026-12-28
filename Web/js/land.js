// Daratan satu level: medan, air, tumbuhan, bangunan, rintangan. Dibangun saat level dipilih dan dibuang saat diganti.
// Bentuk medan yang diinjak selalu dibaca dari simulasi, jadi yang terlihat sama dengan yang dihitung.
import * as T from 'three';
import { core, K } from './core.js';
import { randomFrom } from './textures.js';
import { at, setTurn, yawTurn, smooth, mix, clamp, linear, assetInstances, instanced, matrix, between } from './kit.js';

const PLANK = 0.36, BRIDGE_HALF = 3.4;
const nowhere = () => 0;
// Letak dan warna yang khas tiap level, urutannya sama dengan Levels di core.js.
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
  },
];

function groundHeight(theme, shape, x, y) {
  const far = Math.abs(y), dry = 1 - theme.wet(x), ends = smooth(-22, -70, x) + smooth(shape.goal + 30, shape.goal + 79, x);
  const rim = smooth(20, 33, far) * (2.2 + 1.2 * Math.sin(x * 0.07) + 0.6 * Math.sin(x * 0.19 + y));
  const hills = smooth(30, 105, far) * (11 + 6 * Math.sin(x * 0.045 + y * 0.02) + 3 * Math.sin(x * 0.11 - y * 0.05));
  return core.sample(x, y, true).height + (rim + hills) * dry + ends * 9 * (0.7 + 0.3 * Math.sin(y * 0.09));
}

const GRASS = linear(0.13, 0.235, 0.05), GRASS_DRY = linear(0.27, 0.27, 0.075), FOREST = linear(0.06, 0.14, 0.045), grassTone = new T.Color();
function soilColor(theme, x, y, out) {
  const s = core.sample(x, y, true), off = Math.abs(y - core.path(x)), wobble = 0.5 * Math.sin(x * 0.8) + 0.35 * Math.sin(x * 2.3 + y);
  out.copy(theme.soil[s.type]);
  const open = theme.grassy(s.type, x, y, off + wobble);
  if (open > 0) out.lerp(grassTone.copy(GRASS).lerp(GRASS_DRY, 0.5 + 0.5 * Math.sin(x * 0.21 + Math.sin(y * 0.17) * 2)), open);
  return out.lerp(FOREST, smooth(30, 60, Math.abs(y)) * (1 - theme.wet(x) * 0.6));
}

function buildGround(material, theme, shape, features) {
  const xs = [], ys = [], last = shape.goal + 36;
  for (let x = -120; x < -30; x += 6) xs.push(x);
  for (let x = -30; x <= last; x += 0.5) { xs.push(x); if (features.roots.some((root) => Math.abs(root.x - x - 0.25) < 1.1)) xs.push(x + 0.17, x + 0.33); }
  for (let x = last + 6; x <= last + 88; x += 6) xs.push(x);
  for (let y = -150; y < -36; y += 6) ys.push(y);
  for (let y = -36; y < -14; y += 1.1) ys.push(y);
  for (let y = -14; y <= 14; y += 0.5) ys.push(y);
  for (let y = 15.1; y <= 36; y += 1.1) ys.push(y);
  for (let y = 42; y <= 150; y += 6) ys.push(y);
  const group = new T.Group(), spots = [[0, 0], [0.4, 0], [-0.4, 0], [0, 0.4], [0, -0.4]], one = new T.Color(), sum = new T.Color();
  const rows = ys.length, CHUNK = 72, height = (x, y) => groundHeight(theme, shape, x, y), soil = (x, y, out) => soilColor(theme, x, y, out);
  for (let start = 0; start < xs.length - 1; start += CHUNK) {
    const columns = Math.min(CHUNK, xs.length - 1 - start) + 1;
    const position = new Float32Array(columns * rows * 3), color = new Float32Array(columns * rows * 3), uv = new Float32Array(columns * rows * 2), normal = new Float32Array(columns * rows * 3), index = [];
    for (let i = 0; i < columns; i++) for (let j = 0; j < rows; j++) {
      const x = xs[start + i], y = ys[j], v = i * rows + j;
      const near = Math.abs(y) < 24;
      position.set([x, height(x, y), y], v * 3);
      const e = 0.25, dx = (height(x + e, y) - height(x - e, y)) / (2 * e), dy = (height(x, y + e) - height(x, y - e)) / (2 * e), length = Math.hypot(dx, dy, 1);
      normal.set([-dx / length, 1 / length, -dy / length], v * 3);
      sum.setRGB(0, 0, 0);
      const used = near ? spots : spots.slice(0, 1);
      for (const [a, b] of used) sum.add(soil(x + a, y + b, one));
      sum.multiplyScalar(1.12 / used.length);
      color.set([sum.r, sum.g, sum.b], v * 3);
      uv.set([x * 0.22, y * 0.22], v * 2);
      if (i < columns - 1 && j < rows - 1) index.push(v, v + 1, v + rows + 1, v, v + rows + 1, v + rows);
    }
    const geometry = new T.BufferGeometry();
    geometry.setAttribute('position', new T.BufferAttribute(position, 3));
    geometry.setAttribute('normal', new T.BufferAttribute(normal, 3));
    geometry.setAttribute('color', new T.BufferAttribute(color, 3));
    geometry.setAttribute('uv', new T.BufferAttribute(uv, 2));
    geometry.setIndex(index);
    const mesh = new T.Mesh(geometry, material);
    mesh.receiveShadow = true;
    group.add(mesh);
  }
  return group;
}

// Helai daun runcing untuk padi dan rumput. Goyangannya dihitung di vertex shader.
function bladeGeometry(blades, height, width, spread, bottom, top) {
  const random = randomFrom(blades * 7), position = [], color = [], normal = [], index = [];
  for (let b = 0; b < blades; b++) {
    const a = (b / blades) * 6.283 + random(), h = height * (0.7 + random() * 0.4), lean = spread * (0.5 + random()), cx = Math.cos(a), cz = Math.sin(a), base = position.length / 3;
    for (let k = 0; k <= 2; k++) {
      const t = k / 2, out = lean * t * t, half = width * (1 - t * 0.55) * 0.5;
      const c = bottom.clone().lerp(top, t);
      for (const side of k === 2 ? [0] : [-1, 1]) {
        position.push(cx * (0.02 + out) - cz * half * side, h * t * (1 - 0.12 * t), cz * (0.02 + out) + cx * half * side);
        color.push(c.r, c.g, c.b); normal.push(cx * 0.3, 0.9, cz * 0.3);
      }
    }
    index.push(base, base + 1, base + 2, base + 1, base + 3, base + 2, base + 2, base + 3, base + 4);
  }
  const geometry = new T.BufferGeometry();
  geometry.setAttribute('position', new T.Float32BufferAttribute(position, 3));
  geometry.setAttribute('normal', new T.Float32BufferAttribute(normal, 3));
  geometry.setAttribute('color', new T.Float32BufferAttribute(color, 3));
  geometry.setIndex(index);
  return geometry;
}

// Bentuk dan bahan yang dipakai semua level; tidak ikut dibuang.
export function makeStock(textures, materials, swaying) {
  const crown = new T.IcosahedronGeometry(1, 3), points = crown.attributes.position, shades = new Float32Array(points.count * 3);
  for (let i = 0; i < points.count; i++) {
    const p = new T.Vector3().fromBufferAttribute(points, i), bump = 1 + 0.14 * Math.sin(p.x * 7 + p.y * 5) * Math.sin(p.z * 8 + p.y * 3) + 0.06 * Math.sin(p.x * 19) * Math.sin(p.z * 17);
    points.setXYZ(i, p.x * bump, p.y * bump * 0.72, p.z * bump);
    shades.fill(0.62 + 0.38 * smooth(-0.8, 0.9, p.y), i * 3, i * 3 + 3);
  }
  crown.setAttribute('color', new T.BufferAttribute(shades, 3));
  const outward = new Float32Array(points.count * 3); // normal bola yang dihaluskan, jadi tajuk tidak bersegi
  for (let i = 0; i < points.count; i++) new T.Vector3().fromBufferAttribute(points, i).normalize().toArray(outward, i * 3);
  crown.setAttribute('normal', new T.BufferAttribute(outward, 3));
  const crownMaterial = new T.MeshStandardMaterial({ color: 0x5c8a34, roughness: 0.9, vertexColors: true, map: textures.crown });
  crownMaterial.map.repeat.set(5, 3);
  const plain = (color, roughness = 0.9, map = null) => new T.MeshStandardMaterial({ color, roughness, map });
  const pole = new T.CylinderGeometry(1, 1, 1, 9);
  for (const geometry of [crown, pole]) geometry.userData.shared = true;
  return { textures, materials, swaying, crown, crownMaterial, pole, plain, bark: plain(0x5d4a38, 0.95, textures.stone), wood: plain(0x5a3a22, 0.85, textures.wood), stone: plain(0x8a8a84, 0.9, textures.stone), bamboo: plain(0xc3ad58, 0.5, textures.bamboo) };
}

export function buildLand(level, stock) {
  const { textures, materials, swaying, crown, crownMaterial, pole, plain } = stock, theme = THEMES[level], shape = core.shape(), obstacles = core.obstacles(), features = core.features();
  const root = new T.Group(), random = randomFrom(2024), thinned = [], canopies = [], flags = [], flows = [], updates = [], owned = new Set();
  const own = (material) => { owned.add(material); return material; }, add = (...objects) => root.add(...objects), floor = (x, y) => groundHeight(theme, shape, x, y);
  const groundMaterial = own(new T.MeshStandardMaterial({ vertexColors: true, roughness: 0.96, map: textures.ground }));
  add(buildGround(groundMaterial, theme, shape, features));

  // Air: permukaan datar dengan riak yang mengalir.
  const makeWater = (color, repeatX, repeatY, strength, axis, speed) => {
    const map = textures.water.clone(); map.repeat.set(repeatX, repeatY); flows.push({ map, axis, speed });
    return own(new T.MeshStandardMaterial({ color, roughness: 0.12, metalness: 0.0, normalMap: map, normalScale: new T.Vector2(strength, strength), transparent: true, opacity: 0.84, envMapIntensity: 1.1 }));
  };
  const addWater = (x0, x1, y0, y1, z, material) => { const mesh = new T.Mesh(new T.PlaneGeometry(x1 - x0, y1 - y0).rotateX(-Math.PI / 2), material); mesh.position.set((x0 + x1) / 2, z, (y0 + y1) / 2); mesh.receiveShadow = true; add(mesh); };
  if (shape.find('River')) addWater(93.5, 153, -170, 170, -0.055, makeWater(0x46604a, 17, 62, 0.24, 'y', 0.32)); // searah arus simulasi, +Y
  if (shape.find('RiceField')) addWater(22, 58, -21, 25, -0.31, makeWater(0x55695a, 9, 11, 0.07, 'x', 0.012));
  if (features.puddles.length) {
    const murk = makeWater(0x80603f, 1.3, 1.3, 0.22, 'x', 0.03), disc = new T.CircleGeometry(1, 40).rotateX(-Math.PI / 2); murk.opacity = 0.93; murk.roughness = 0.08;
    // Tepi genangan sedikit berombak supaya tidak tampak seperti cakram.
    const rim = disc.attributes.position; for (let i = 1; i < rim.count; i++) { const a = Math.atan2(rim.getZ(i), rim.getX(i)), k = 1 + 0.05 * Math.sin(a * 3) + 0.04 * Math.sin(a * 7 + 1); rim.setX(i, rim.getX(i) * k); rim.setZ(i, rim.getZ(i) * k); }
    for (const p of features.puddles) { const y = core.path(p.x) + p.offset, mesh = new T.Mesh(disc, murk); mesh.position.copy(at(p.x, y, core.sample(p.x, y, true).height + 0.145)); mesh.scale.set(p.halfX * 0.97, 1, p.halfY * 0.97); mesh.receiveShadow = true; add(mesh); }
  }

  // Padi berbaris dan rumput, dipecah per petak supaya yang di luar pandangan tidak digambar.
  const shuffled = (list) => { for (let i = list.length - 1; i > 0; i--) { const j = Math.floor(random() * (i + 1)); [list[i], list[j]] = [list[j], list[i]]; } return list; };
  const scatter = (geometry, list, options) => { const mesh = instanced(geometry, swaying, shuffled(list), options); mesh.userData.full = list.length; thinned.push(mesh); add(mesh); };
  const place = (x, y, low = 0.8, high = 1.2) => matrix(at(x, y, floor(x, y) - 0.01), yawTurn(random() * 6.28), new T.Vector3(1, mix(low, high, random()), 1));
  const rice = bladeGeometry(9, 0.86, 0.05, 0.3, linear(0.1, 0.2, 0.03), linear(0.46, 0.52, 0.1)), tuft = bladeGeometry(7, 0.36, 0.045, 0.2, linear(0.07, 0.14, 0.03), linear(0.25, 0.4, 0.09));
  if (shape.find('RiceField')) for (let from = 23; from < 57; from += 8.5) {
    const list = [];
    for (let x = from + 0.5; x < Math.min(57, from + 8.1); x += 0.5) for (const side of [-1, 1]) for (let off = 4.6; off < 22; off += 0.46) {
      const y = core.path(x) + side * off + (random() - 0.5) * 0.14;
      if (Math.abs(y) < 20.5 && Math.abs(off - 11.6) > 0.35) list.push(place(x, y));
    }
    scatter(rice, list, { cast: false });
  }
  for (let from = -28; from < shape.goal + 34; from += 33.5) {
    const list = [];
    for (let i = 0; i < 1500; i++) {
      const x = from + random() * 33.5, off = (3.5 + random() ** 1.4 * 26) * (random() < 0.5 ? -1 : 1), y = core.path(x) + off, s = core.sample(x, y, true);
      if (s.type !== 0 || s.water > 0 || (x > theme.yard && Math.abs(off) < 7.2)) continue;
      list.push(place(x, y, 0.6, 1.5));
    }
    if (list.length) scatter(tuft, list, { cast: false });
  }


  // Pohon kelapa dan rumpun bambu.
  const palms = [], groves = [], span = shape.goal + 56;
  const addPalm = (x, y, height) => palms.push(matrix(at(x, y, floor(x, y) - 0.05), yawTurn(random() * 6.28), (height / 8.2)));
  for (const o of obstacles) if (o.kind === 0) addPalm(o.x, o.y, o.height);
  for (let i = 0; i < theme.palms; i++) {
    const x = -24 + random() * span, off = 12 + random() * 26, y = core.path(x) + off * (random() < 0.5 ? -1 : 1);
    if (theme.wet(x) > 0.05 || theme.noPalm(x, y)) continue;
    addPalm(x, y, 6.5 + random() * 4.5);
  }
  for (const x of theme.groves) { const y = core.path(x) + (x % 2 ? -9 : 9); groves.push(matrix(at(x, y, floor(x, y)), yawTurn(random() * 6), 1)); }
  for (let i = 0; i < 16; i++) { const x = -20 + random() * (span - 12), y = (24 + random() * 12) * (random() < 0.5 ? -1 : 1); if (theme.wet(x) < 0.05) groves.push(matrix(at(x, y, floor(x, y)), yawTurn(random() * 6), 1 + random() * 0.4)); }
  const chunks = (list) => { const out = {}; for (const m of list) (out[Math.floor(m.elements[12] / 45)] ??= []).push(m); return Object.values(out); };
  for (const list of chunks(palms)) add(assetInstances('SM_Kelapa', materials, list));
  for (const list of chunks(groves)) add(assetInstances('SM_RumpunBambu', materials, list));

  // Seluruh gumpalan daun satu pohon digambar sekaligus. Tajuk disembunyikan bila menghalangi kamera.
  const addCanopy = (blobs, center, reach) => {
    const one = new T.Object3D();
    const leaves = instanced(crown, crownMaterial, blobs.map(({ x, y, z, size, turn }) => { one.position.set(x, y, z); one.scale.setScalar(size); one.rotation.y = turn; one.updateMatrix(); return one.matrix.clone(); }));
    add(leaves); canopies.push({ leaves, center, reach });
  };
  const addTree = (x, y, height) => {
    const base = at(x, y, floor(x, y)), trunk = new T.Mesh(new T.CylinderGeometry(0.17, 0.3, height * 0.8, 10), stock.bark), blobs = [];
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
      const ring = new T.Mesh(new T.CylinderGeometry(0.6, 0.64, o.height, 20, 1, true), own(stock.stone.clone())), lip = new T.Mesh(new T.TorusGeometry(0.57, 0.08, 8, 22).rotateX(Math.PI / 2), stock.stone), pool = new T.Mesh(new T.CircleGeometry(0.55, 20).rotateX(-Math.PI / 2), makeWater(0x46604a, 1, 1, 0.05, 'x', 0.02));
      ring.material.side = T.DoubleSide; ring.position.copy(base).y += o.height / 2; lip.position.copy(base).y += o.height; pool.position.copy(base).y += o.height - 0.35;
      for (const m of [ring, lip]) m.castShadow = m.receiveShadow = true;
      add(ring, lip, pool);
    }
  }
  for (const [x, y, s] of theme.rocks) rocks.push(matrix(at(x, core.path(x) + y, Math.max(floor(x, core.path(x) + y), -0.75) - 0.1), yawTurn(random() * 6), s));
  add(assetInstances('SM_BatuSungai', materials, rocks), instanced(pole, stock.wood, posts), instanced(pole, stock.bamboo, rails));

  const crossing = shape.find('Bridge'); if (crossing) updates.push(buildBridge(crossing));
  if (features.roots.length) buildRoots();

  // Rumah warga memakai aset rumah yang sama dengan detail rendah.
  const homes = { SM_Rumah_Tiang_Jauh: [], SM_Rumah_Badan_Jauh: [], SM_Rumah_Atap_Jauh: [], SM_Tangga: [], SM_Jendela: [] };
  for (const [x, off] of theme.homes) {
    const y = core.path(x) + off, yaw = (off > 0 ? -1 : 1) * Math.PI / 2, base = matrix(at(x, y, floor(x, y) + 1.72), yawTurn(yaw + (random() - 0.5) * 0.12));
    const put = (name, px, py, pz, turn = 0, scale = 1) => homes[name].push(base.clone().multiply(matrix(at(px, py, pz), yawTurn(turn), scale)));
    put('SM_Rumah_Tiang_Jauh', 0, 0, 0); put('SM_Rumah_Badan_Jauh', 0, 0, 0); put('SM_Rumah_Atap_Jauh', 0, 0, 0); put('SM_Tangga', 3.72, 0, -1.78, Math.PI);
    for (const wx of [-1.775, 1.775]) for (const side of [-1, 1]) put('SM_Jendela', wx, side * 1.97, 0.04);
  }
  for (const [name, list] of Object.entries(homes)) add(assetInstances(name, materials, list));

  // Titik tujuan: umpak batu dan umbul-umbul.
  const pads = [], poles = [], goal = shape.goal, goalY = core.path(goal), flagMaterials = [0xc2185b, 0xf2b632, 0x0f7a5a, 0xc2185b].map((color) => own(new T.MeshStandardMaterial({ color, roughness: 0.85, side: T.DoubleSide })));
  for (let i = 0; i < 6; i++) { const p = core.post(i); pads.push(matrix(at(goal + p[0], goalY + p[1], core.sample(goal + p[0], goalY + p[1], true).height + 0.015), undefined, new T.Vector3(0.38, 0.06, 0.38))); }
  const cloth = new T.PlaneGeometry(0.5, 2.6, 3, 10).translate(0.27, 0, 0);
  const addFlag = (x, y, i) => {
    const base = at(x, y, core.height(x, y)), tip = base.clone(); tip.y += 4.4; poles.push(between(new T.Matrix4(), base, tip, 0.035));
    const flag = new T.Mesh(cloth.clone(), flagMaterials[i % 4]); flag.position.copy(base).y += 3; flag.castShadow = true; add(flag); flags.push(flag);
  };
  [[-4.6, -3.6], [4.6, -3.6], [-4.6, 3.6], [4.6, 3.6]].forEach(([dx, dy], i) => addFlag(goal + dx, goalY + dy, i));
  theme.flags.forEach((x, i) => { for (const side of [-1, 1]) addFlag(x, core.path(x) + side * 5.4, i + (side > 0 ? 1 : 0)); });
  add(instanced(pole, stock.stone, pads), instanced(pole, stock.bamboo, poles));

  // Kerbau merumput di pinggir, dan kerbau yang rebah di jalan.
  add(assetInstances('SM_Kerbau', materials, theme.grazing.map(([x, off, yaw]) => { const y = core.path(x) + off; return matrix(at(x, y, floor(x, y) - 0.05), yawTurn(yaw), 1); })));
  if (features.herd.length) updates.push(buildHerd());

  // Papan mengikuti ayunan simulasi; tiang dan tali pegangan diam.
  function buildBridge({ from, to }) {
    const plankCount = Math.floor((to - from) / PLANK);
    const plankShade = new Float32Array(plankCount * 3), planks = new T.InstancedMesh(new T.BoxGeometry(PLANK * 0.93, 0.07, BRIDGE_HALF * 2), own(plain(0x9a6c40, 0.82, textures.wood)), plankCount);
    for (let i = 0; i < plankCount; i++) plankShade.fill(0.68 + random() * 0.32, i * 3, i * 3 + 3);
    planks.instanceColor = new T.InstancedBufferAttribute(plankShade, 3);
    planks.castShadow = planks.receiveShadow = true; planks.frustumCulled = false;
    const piles = [], ropes = [];
    for (const side of [-1, 1]) {
      let last = null;
      for (let x = from + 2; x <= to - 1; x += 3.25) {
        const y = core.path(x) + side * (BRIDGE_HALF + 0.08), deck = core.sample(x, core.path(x)).height, top = at(x, y, deck + 1);
        piles.push(between(new T.Matrix4(), at(x, y, Math.min(deck, -1.5) - 0.6), top, 0.095));
        if (last) for (const [drop, height] of [[0.14, 0], [0.12, -0.42]]) {
          const a = last.clone(), b = top.clone(), m = a.clone().lerp(b, 0.5); a.y += height; b.y += height; m.y += height - drop;
          ropes.push(between(new T.Matrix4(), a, m, 0.022), between(new T.Matrix4(), m, b, 0.022));
        }
        last = top;
      }
    }
    const beams = [];
    for (const y of [-2.6, 0, 2.6]) for (let x = from + 1; x < to - 1; x += 4) beams.push(between(new T.Matrix4(), at(x, core.path(x) + y, core.sample(x, core.path(x)).height - 0.2), at(x + 4, core.path(x + 4) + y, core.sample(Math.min(x + 4, to), core.path(x + 4)).height - 0.2), 0.09));
    add(planks, instanced(pole, stock.wood, piles), instanced(pole, own(plain(0xb59a66, 0.95)), ropes), instanced(pole, stock.wood, beams));
    const spot = new T.Vector3(), turn = new T.Quaternion(), m4 = new T.Matrix4(), one = new T.Vector3(1, 1, 1);
    return (S, time, dt, camera) => {
      planks.visible = camera.position.x > from - 130 && camera.position.x < to + 130; if (!planks.visible) return;
      for (let i = 0; i < plankCount; i++) {
        const x = from + PLANK * (i + 0.5), mid = core.path(x), z = core.height(x, mid), roll = Math.atan2(core.height(x, mid + 1) - z, 1);
        planks.setMatrixAt(i, m4.compose(spot.set(x, z - 0.04, mid), setTurn(turn, Math.cos(roll / 2), Math.sin(roll / 2), 0, 0), one));
      }
      planks.instanceMatrix.needsUpdate = true;
    };
  }

  // Beringin besar di tepi jalan, dengan akar yang melintang tepat di tempat simulasi menahannya.
  function buildRoots() {
    const skin = own(plain(0x6b523a, 0.95, textures.stone)), strands = [];
    features.roots.forEach(({ x: center }, n) => {
      const side = n % 2 ? -1 : 1, line = (shift, reach, sink) => new T.CatmullRomCurve3(Array.from({ length: 15 }, (_, i) => { const off = side * (reach - (i / 14) * (reach + 7.4)), y = core.path(center) + off, x = center + 0.22 * Math.sin(y * 0.8) + shift(off, i); return at(x, y, core.sample(x, y, true).height - sink - (i === 14 ? 0.12 : 0)); }));
      const tube = (curve, radius) => { const mesh = new T.Mesh(new T.TubeGeometry(curve, 60, radius, 8), skin); mesh.castShadow = mesh.receiveShadow = true; add(mesh); };
      tube(line(() => 0, 9.2, 0.075), 0.115);
      tube(line((off, i) => 0.24 + 0.1 * Math.sin(i * 1.3), 9.2, 0.03), 0.06); tube(line((off, i) => -0.26 - 0.08 * Math.sin(i * 1.7 + 1), 9.2, 0.03), 0.05);
      const y = core.path(center) + side * 10.4, base = at(center, y, floor(center, y)), trunk = new T.Mesh(new T.CylinderGeometry(0.75, 1.5, 6.4, 14), skin), blobs = [];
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

  const spot = new T.Vector3(), clouded = level === 1 ? 0.55 : 0;
  return {
    root, groundMaterial, clouded,
    setDensity(density) { for (const mesh of thinned) mesh.count = Math.ceil(mesh.userData.full * density); },
    update(S, time, dt, camera, focus, gusty) {
      for (const { map, axis, speed } of flows) map.offset[axis] = (time * speed) % 1;
      for (const step of updates) step(S, time, dt, camera);
      for (const canopy of canopies) {
        const a = camera.position, ab = spot.subVectors(focus, a), t = clamp(canopy.center.clone().sub(a).dot(ab) / Math.max(ab.lengthSq(), 1e-6), 0, 1);
        canopy.leaves.visible = a.clone().addScaledVector(ab, t).distanceTo(canopy.center) > canopy.reach;
      }
      flags.forEach((flag, i) => {
        const p = flag.geometry.attributes.position;
        for (let k = 0; k < p.count; k++) p.setZ(k, Math.sin(time * 3 + i * 2 + p.getY(k) * 1.8 + p.getX(k) * 3) * 0.16 * p.getX(k) * (gusty ? 2 : 1));
        p.needsUpdate = true; flag.rotation.y = 0.5 + Math.sin(time * 0.4 + i) * 0.3;
      });
    },
    dispose() {
      root.removeFromParent();
      root.traverse((o) => { if (o.geometry && !o.geometry.userData.shared) o.geometry.dispose(); if (o.isInstancedMesh) o.dispose(); });
      for (const material of owned) { material.normalMap?.dispose(); material.dispose(); }
      cloth.dispose();
    },
  };
}
