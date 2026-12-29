// Tokoh: posenya dihitung BodySolver di PRSimCore, di sini hanya dibalut bentuk, warna, dan mimik.
import * as T from 'three';
import { K, Act, BODIES, BODY_SIZE, BODY_COUNT, MAX_PLAYERS } from './core.js';
import { linear, between, merged, assetParts, surface, scaleUV, smooth, clamp, matrix, LOOKS } from './kit.js';

const SHIRTS = [[0.55, 0.12, 0.08], [0.1, 0.35, 0.3], [0.7, 0.48, 0.1], [0.16, 0.2, 0.45], [0.35, 0.1, 0.32], [0.65, 0.62, 0.55], [0.12, 0.12, 0.14], [0.2, 0.42, 0.12],
  [0.72, 0.3, 0.42], [0.62, 0.66, 0.7], [0.85, 0.3, 0.08], [0.8, 0.77, 0.66]]; // delapan tokoh awal, lalu empat yang terbuka lewat tingkat
const SARONGS = [[0.2, 0.16, 0.42], [0.62, 0.1, 0.16], [0.12, 0.34, 0.2], [0.66, 0.42, 0.1], [0.12, 0.36, 0.44], [0.62, 0.08, 0.26], [0.55, 0.48, 0.2], [0.42, 0.14, 0.32],
  [0.08, 0.3, 0.24], [0.1, 0.16, 0.4], [0.5, 0.36, 0.05], [0.36, 0.05, 0.07]];
const HEADWEAR = ['songkok', 'caping', 'songkok', '', 'caping', '', 'songkok', 'caping', 'kerudung', 'passapu', '', 'recca'], BUNS = [3, 5, 10], FLOWER = 10, SLEEPY = 9, ELDER = 11;
// Isi lemari menurut urutan di PRProgress.cpp. Urutan 0 berarti memakai milik tokohnya sendiri.
const WEAR_SARONGS = [null, [0.3, 0.05, 0.42], [0.05, 0.27, 0.6], [0.8, 0.46, 0.03], [0.07, 0.07, 0.08], [0.01, 0.46, 0.32]], WEAR_HATS = ['', 'daun', 'passapu', 'recca', 'wajan', 'ayam'];
export const swatch = (i) => [linear(...SHIRTS[i % SHIRTS.length]).getStyle(), linear(...SARONGS[i % SARONGS.length]).getStyle()];

const Where = { Pelvis: 0, Chest: 1, Neck: 2, Head: 3, Shoulder: 4, Elbow: 6, Hand: 8, Hip: 10, Knee: 12, Foot: 14 };

// Tutup kepala: ukuran, geser ke depan, dan geser ke atas dari pusat kepala.
const HATS = {
  caping: [0.25, 0.16, 0.25, 0, 0.12], songkok: [0.104, 0.085, 0.099, -0.006, 0.092], recca: [0.106, 0.09, 0.101, -0.006, 0.096], passapu: [0.116, 0.11, 0.11, -0.008, 0.078],
  kerudung: [0.122, 0.142, 0.116, -0.012, 0.0], wajan: [0.185, 0.115, 0.185, 0, 0.09], ayam: [0.62, 0.62, 0.62, -0.02, 0.085], daun: [0.27, 0.27, 0.27, 0.0, 0.135],
};
function hatShapes(profile) {
  const move = (x, y, z, sx = 1, sy = sx, sz = sx) => new T.Matrix4().compose(new T.Vector3(x, y, z), new T.Quaternion(), new T.Vector3(sx, sy, sz)), white = new T.Color(1, 1, 1), gold = linear(0.75, 0.45, 0.06), iron = linear(0.05, 0.053, 0.06);
  // Daun pisang: melebar di tengah, menekuk mengikuti kepala, dengan tulang daun yang lebih terang.
  const leaf = new T.PlaneGeometry(2, 1, 16, 6).rotateX(-Math.PI / 2), p = leaf.attributes.position, tint = new Float32Array(p.count * 3);
  for (let i = 0; i < p.count; i++) {
    const x = p.getX(i), side = p.getZ(i) * 2, wide = 0.62 * Math.sqrt(Math.max(0, 1 - ((x + 0.08) / 1.09) ** 2)), z = side * wide, c = Math.abs(side) < 0.1 ? [0.42, 0.5, 0.12] : i % 2 ? [0.06, 0.26, 0.04] : [0.09, 0.33, 0.05];
    p.setXYZ(i, x, -0.42 * x * x - 0.55 * z * z + 0.03 * Math.cos(x * 22) * Math.abs(side), z); tint.set(c, i * 3);
  }
  leaf.setAttribute('color', new T.BufferAttribute(tint, 3)); leaf.computeVertexNormals();
  const peak = new T.ConeGeometry(0.62, 1.15, 4, 1).rotateY(Math.PI / 4), handle = new T.TorusGeometry(0.2, 0.05, 6, 12).rotateX(Math.PI / 2);
  return {
    caping: profile([[1, -0.5], [1.02, -0.44], [0.55, 0.05], [0.12, 0.48], [0, 0.5]], 20),
    songkok: profile([[1, -0.5], [1.02, 0.4], [0.92, 0.5], [0, 0.5]], 16),
    recca: merged([[profile([[1, -0.5], [1.02, 0.4], [0.92, 0.5], [0, 0.5]], 18), linear(0.03, 0.02, 0.016)], [profile([[1.03, -0.5], [1.045, -0.46], [1.05, 0.06], [1.03, 0.1]], 18), gold]]),
    passapu: merged([[profile([[1, -0.5], [1.1, -0.4], [1.08, -0.12], [1.0, 0.05], [0.8, 0.3], [0, 0.4]], 14), white], [peak, white, move(0.42, 0.5, 0, 0.62, 0.95, 1.25)], [new T.SphereGeometry(0.2, 8, 6), white, move(-1.02, -0.2, 0)]]),
    kerudung: merged([[new T.SphereGeometry(1, 20, 14, Math.PI + 0.82, Math.PI * 2 - 1.64), white], [profile([[1.5, -1.5], [1.3, -1.28], [0.9, -0.92], [0.76, -0.72]], 18), white]]),
    wajan: merged([[profile([[1.03, -0.5], [1.03, -0.42], [0.96, -0.12], [0.76, 0.2], [0.42, 0.42], [0, 0.5]], 20), iron], [handle, iron, move(0, -0.42, 1.12)], [handle, iron, move(0, -0.42, -1.12)]]),
    ayam: merged(assetParts('SM_Ayam').map(({ material, geometry }) => [geometry, new T.Color(LOOKS[material][0])])),
    daun: leaf,
  };
}

const ball = (radius = 1, around = 12, up = 8) => new T.SphereGeometry(radius, around, up), Y = new T.Vector3(0, 1, 0);
const profile = (points, segments = 12) => new T.LatheGeometry(points.map(([r, y]) => new T.Vector2(r, y)), segments);
const lump = (x, y, z, sx, sy = sx, sz = sx) => matrix(new T.Vector3(x, y, z), undefined, new T.Vector3(sx, sy, sz));
// Ruas jari: bulatan yang direntangkan dari a ke b.
const bone = (a, b, r) => { const p = new T.Vector3(...a), q = new T.Vector3(...b), way = q.clone().sub(p), long = way.length() / 2 + r * 0.75; return matrix(p.add(q).multiplyScalar(0.5), new T.Quaternion().setFromUnitVectors(Y, way.normalize()), new T.Vector3(r, long, r)); };
const shift = (geometry, change) => { const p = geometry.attributes.position, v = new T.Vector3(); for (let i = 0; i < p.count; i++) { v.fromBufferAttribute(p, i); change(v); p.setXYZ(i, v.x, v.y, v.z); } geometry.computeVertexNormals(); return geometry; };

// Kepala dipahat dari bola satuan: X ke muka, Y ke atas, Z ke kanan. Kisinya lebih rapat di wajah.
function headShape() {
  const AROUND = 40, RISE = 28, positions = [], colors = [], index = [];
  for (let j = 0; j <= RISE; j++) for (let i = 0; i <= AROUND; i++) {
    const w = (i / AROUND) * 2 - 1, q = (j / RISE) * 2 - 1, turn = Math.PI * w - 0.48 * Math.sin(Math.PI * w), rise = (Math.PI / 2) * (q - (0.36 * Math.sin(Math.PI * q)) / Math.PI);
    let f = Math.cos(rise) * Math.cos(turn), u = Math.sin(rise), s = Math.cos(rise) * Math.sin(turn); const front = smooth(0, 0.35, f), at = (s0, u0, ws, wu) => front * Math.exp(-(((Math.abs(s) - s0) / ws) ** 2) - ((u - u0) / wu) ** 2);
    const socket = at(0.41, 0.14, 0.17, 0.12), cheek = at(0.46, -0.14, 0.2, 0.17), nose = at(0, 0.1, 0.075, 0.19) * 0.1 + at(0, -0.1, 0.105, 0.09) * 0.2 + at(0.12, -0.15, 0.06, 0.055) * 0.075;
    const shade = 1 - 0.14 * socket - 0.24 * smooth(-0.6, -0.95, u), flush = cheek * 0.5 + at(0, -0.1, 0.13, 0.1) * 0.4; colors.push(shade * (1 + 0.1 * flush), shade * (1 - 0.1 * flush), shade * (1 - 0.1 * flush));
    f += nose - 0.115 * socket + 0.045 * at(0.34, 0.33, 0.25, 0.08) + 0.025 * at(0, 0.31, 0.15, 0.1) + 0.045 * cheek + 0.045 * at(0, -0.43, 0.28, 0.13) - 0.03 * at(0, -0.61, 0.2, 0.05) + 0.085 * at(0, -0.79, 0.25, 0.13);
    s *= (1 - 0.3 * smooth(-0.12, -0.95, u)) * (1 - 0.06 * smooth(0.25, 0.7, u)); if (f < 0) { f *= 1.05; u += 0.05 * f * smooth(0, -0.8, u); } positions.push(f, u, s);
  }
  for (let j = 0; j < RISE; j++) for (let i = 0; i < AROUND; i++) { const k = j * (AROUND + 1) + i; index.push(k, k + AROUND + 1, k + 1, k + 1, k + AROUND + 1, k + AROUND + 2); }
  const face = new T.BufferGeometry(); face.setAttribute('position', new T.Float32BufferAttribute(positions, 3)); face.setAttribute('color', new T.Float32BufferAttribute(colors, 3)); face.setIndex(index); face.computeVertexNormals();
  const skin = new T.Color(1, 0.95, 0.94), inner = new T.Color(0.62, 0.5, 0.48), rim = new T.TorusGeometry(0.72, 0.26, 7, 16), parts = [[face, new T.Color(1, 1, 1)]];
  for (const side of [-1, 1]) parts.push([rim, skin, matrix(new T.Vector3(-0.08, 0.02, side * 1.0), new T.Quaternion().setFromAxisAngle(Y, side * 0.35), new T.Vector3(0.13, 0.22, 0.12))], [ball(), inner, lump(-0.08, 0.02, side * 0.97, 0.12, 0.19, 0.05)], [ball(), skin, lump(-0.03, -0.17, side * 0.97, 0.07, 0.08, 0.05)]);
  return merged(parts);
}
// Bola mata menghadap X: manik hitam, selaput cokelat, lalu putih.
function eyeShape() {
  const angles = [180, 150, 110, 75, 45, 27, 25, 12, 11, 0], eye = profile(angles.map((a) => [Math.sin(a * 0.017453), Math.cos(a * 0.017453)]), 20).rotateZ(-Math.PI / 2), p = eye.attributes.position, tint = new Float32Array(p.count * 3);
  for (let i = 0; i < p.count; i++) { const a = Math.acos(clamp(p.getX(i), -1, 1)) / 0.017453; tint.set(a < 11.5 ? [0.004, 0.003, 0.003] : a < 25.5 ? [0.1, 0.042, 0.016] : a < 28 ? [0.06, 0.03, 0.02] : [0.78, 0.75, 0.7], i * 3); }
  eye.setAttribute('color', new T.BufferAttribute(tint, 3)); return eye;
}
// Tangan yang menggenggam: Y arah lengan, X sisi ibu jari, Z telapak. mirror membuat tangan sebelahnya.
function handShape(mirror) {
  const skin = new T.Color(1, 1, 1), warm = new T.Color(1.12, 0.95, 0.9), nail = new T.Color(1.35, 1.2, 1.15), z = mirror ? -1 : 1, at = (x, y, d) => [x, y, d * z], parts = [[ball(1, 12, 8), skin, lump(0, -0.002, 0, 0.04, 0.05, 0.02)], [ball(), warm, lump(0.004, -0.004, 0.009 * z, 0.031, 0.04, 0.014)]];
  for (let i = 0; i < 4; i++) { const x = 0.03 - i * 0.0195, long = [0.95, 1.05, 1, 0.8][i]; parts.push([ball(1, 8, 6), skin, bone(at(x, 0.036, 0), at(x, 0.036 + 0.036 * long, 0.02), 0.0105)], [ball(1, 8, 6), skin, bone(at(x, 0.036 + 0.036 * long, 0.02), at(x * 0.95, 0.056, 0.05 * long), 0.0095)], [ball(1, 6, 4), nail, lump(x * 0.95, 0.062, 0.053 * long * z, 0.006, 0.005, 0.006)]); }
  parts.push([ball(1, 8, 6), skin, bone(at(0.026, -0.02, 0.006), at(0.052, 0.016, 0.02), 0.0135)], [ball(1, 8, 6), skin, bone(at(0.052, 0.016, 0.02), at(0.044, 0.044, 0.04), 0.0105)]); return merged(parts);
}
// Kaki telanjang: X ke depan, Y ke atas, tumit di belakang, ibu jari kaki di sisi dalam.
function footShape(mirror) {
  const skin = new T.Color(1, 1, 1), sole = new T.Color(1.1, 0.98, 0.92), z = mirror ? -1 : 1, parts = [[ball(1, 12, 8), skin, lump(-0.048, 0.034, 0, 0.038, 0.034, 0.03)], [ball(1, 12, 8), skin, lump(0.006, 0.034, 0, 0.074, 0.03, 0.033)], [ball(1, 12, 8), sole, lump(0.058, 0.021, 0, 0.046, 0.021, 0.043)], [ball(1, 10, 8), skin, lump(-0.046, 0.068, 0, 0.028, 0.034, 0.028)]];
  for (let i = 0; i < 5; i++) { const side = (-0.031 + i * 0.0158) * z, r = [0.0135, 0.0098, 0.0092, 0.0086, 0.0082][i], x = 0.112 - i * i * 0.0022; parts.push([ball(1, 8, 6), skin, bone([x - 0.024, 0.017, side * 0.95], [x, 0.0135, side], r)], [ball(1, 6, 4), new T.Color(1.3, 1.15, 1.1), lump(x + r * 0.55, 0.0135 + r * 0.6, side, r * 0.55, r * 0.4, r * 0.6)]); }
  return merged(parts);
}
// Baju: badan dengan dada dan bahu, kerut di pinggang, kerah, dan kancing.
function shirtShape() {
  const body = scaleUV(profile([[0, -0.5], [0.92, -0.5], [0.98, -0.44], [0.96, -0.25], [0.91, -0.05], [0.96, 0.12], [1.0, 0.24], [1.0, 0.34], [0.88, 0.44], [0.58, 0.5], [0.36, 0.52], [0, 0.53]], 32), 5, 2.5);
  shift(body, (v) => { const a = Math.atan2(v.z, v.x), low = smooth(0.15, -0.45, v.y), k = 1 + low * (0.028 * Math.sin(a * 7 + v.y * 9) + 0.02 * Math.sin(a * 11 - v.y * 14)) + 0.05 * Math.exp(-((v.y - 0.17) ** 2) / 0.02) * Math.max(0, Math.cos(a)); v.x *= k; v.z *= k * (1 + 0.14 * smooth(0.02, 0.36, v.y)); });
  const white = new T.Color(1, 1, 1), hem = new T.Color(0.72, 0.72, 0.72), brass = new T.Color(1.6, 1.35, 0.8), parts = [[body, white], [new T.TorusGeometry(0.42, 0.075, 8, 22).rotateX(Math.PI / 2), hem, matrix(new T.Vector3(0.02, 0.485, 0), new T.Quaternion().setFromAxisAngle(new T.Vector3(0, 0, 1), -0.22), new T.Vector3(1.05, 1, 0.82))], [new T.BoxGeometry(0.05, 0.78, 0.085, 1, 6, 1), hem, lump(0.925, -0.06, 0, 1)]];
  for (let i = 0; i < 5; i++) parts.push([ball(1, 8, 6), brass, lump(0.965, 0.26 - i * 0.15, 0, 0.018, 0.014, 0.022)]); return merged(parts);
}
// Sarung dengan lipatan yang makin dalam ke bawah dan gulungan kain di pinggang.
function sarongShape() {
  const skirt = profile([[0.7, 0.53], [0.84, 0.5], [0.86, 0.42], [0.82, 0.38], [0.88, 0.3], [0.98, 0.08], [1.05, -0.2], [1.1, -0.44], [1.1, -0.5], [0.99, -0.49]], 56); scaleUV(skirt, 5, 2.2);
  return shift(skirt, (v) => { const a = Math.atan2(v.z, v.x), low = smooth(0.32, -0.45, v.y), k = 1 + low * (0.05 * Math.sin(a * 9 + 0.6) + 0.025 * Math.sin(a * 17 + 2 + v.y * 2)) + 0.09 * Math.exp(-((a / 0.2) ** 2)) * smooth(0.45, 0.1, v.y); v.x *= k; v.z *= k; });
}
// Helai rambut halus searah garis bujur kepala.
function strands() {
  const canvas = document.createElement('canvas'); canvas.width = 512; canvas.height = 64; const g = canvas.getContext('2d'); g.fillStyle = '#9a9a9a'; g.fillRect(0, 0, 512, 64);
  for (let i = 0; i < 1100; i++) { const x = (i * 197.3) % 512, k = 90 + ((i * 73) % 165); g.strokeStyle = `rgba(${k},${k},${k},.5)`; g.lineWidth = 0.6 + (i % 5) * 0.3; g.beginPath(); g.moveTo(x, 0); g.quadraticCurveTo(x + 5 * Math.sin(i), 32, x + 7 * Math.sin(i * 1.7), 64); g.stroke(); }
  const map = new T.CanvasTexture(canvas); map.colorSpace = T.SRGBColorSpace; map.wrapS = T.RepeatWrapping; map.anisotropy = 4; return map;
}

const WHITE = new T.Color(1, 1, 1);
// Bahan yang pitanya bisa dilengkungkan per tokoh lewat atribut bend.
function bendy(material) {
  const plain = material.onBeforeCompile, key = material.customProgramCacheKey();
  material.onBeforeCompile = (shader) => { plain(shader); shader.vertexShader = shader.vertexShader.replace('#include <common>', '#include <common>\nattribute float bend;').replace('#include <begin_vertex>', '#include <begin_vertex>\ntransformed.y += bend * position.z * position.z;'); };
  material.customProgramCacheKey = () => `${key} lengkung`; return material;
}
// Bagian per tokoh: lengan bawah, paha, betis, dan leher; kelopak mata; bibir, rongga mulut, alis, dan gigi; rambut, sanggul, dan janggut.
const LIMBS = 7, LIDS = 4, BITS = 6, HAIRS = 3, TEETH = 5;

// count = banyaknya tokoh; peraga di lemari hanya memakai satu. still = tanpa kedipan, untuk gambar kecil.
export function buildFigures(scene, textures, baker, { count = BODY_COUNT, still = false } = {}) {
  const soft = (rest = {}) => surface(baker, { color: 0xffffff, roughness: 0.62, ...rest }), all = [];
  const make = (geometry, material, per) => { const m = new T.InstancedMesh(geometry, material, count * per); m.castShadow = m.receiveShadow = true; m.frustumCulled = false; m.instanceMatrix.setUsage(T.DynamicDrawUsage); m.setColorAt(0, WHITE); m.userData.per = per; scene.add(m); all.push(m); return m; };
  const limbShape = profile([[0, -0.55], [0.55, -0.54], [0.95, -0.5], [1.06, -0.36], [1.1, -0.22], [0.96, 0.04], [0.74, 0.34], [0.68, 0.48], [0.5, 0.53], [0, 0.54]], 14), sleeveShape = scaleUV(profile([[0, -0.56], [0.6, -0.55], [0.92, -0.47], [1.04, -0.28], [1.04, -0.02], [1.1, 0.24], [1.26, 0.47], [1.2, 0.5], [0.9, 0.44]], 18), 2, 1.5);
  shift(sleeveShape, (v) => { const k = 1 + 0.05 * Math.sin(v.y * 26 + Math.atan2(v.z, v.x) * 2) * smooth(-0.3, 0.1, v.y); v.x *= k; v.z *= k; });
  // Pita tipis melengkung untuk bibir dan alis; ujungnya mundur mengikuti bulatnya wajah.
  const ribbon = shift(ball(1, 14, 8), (v) => { v.x -= 0.9 * v.z * v.z; v.y += 0.5 * v.z * v.z; }), lidShape = new T.SphereGeometry(1, 18, 8, 0, Math.PI * 2, 0, Math.PI / 2), hairShape = shift(new T.SphereGeometry(1, 28, 18), (v) => { const a = Math.atan2(v.z, v.x); const k = 1 + 0.018 * Math.sin(a * 13 + v.y * 5) * (1 - v.y * v.y); v.x *= k; v.z *= k; v.x -= 0.06 * smooth(0.2, -0.7, v.y); });
  { const y = lidShape.attributes.position, tint = new Float32Array(y.count * 3); for (let i = 0; i < y.count; i++) tint.fill(y.getY(i) < 0.12 ? 0.32 : 0.92, i * 3, i * 3 + 3); lidShape.setAttribute('color', new T.BufferAttribute(tint, 3)); }
  const cloth = () => soft({ roughness: 0.88, set: 'cloth', normalScale: new T.Vector2(0.45, 0.45) }), skirtMaterial = cloth(); skirtMaterial.side = T.DoubleSide; skirtMaterial.face = skirtMaterial.map = textures.plaid; const shirtMaterial = cloth(); shirtMaterial.vertexColors = true;
  const limbs = make(limbShape, soft(), LIMBS), sleeves = make(sleeveShape, cloth(), 2), torsos = make(shirtShape(), shirtMaterial, 1), skirts = make(sarongShape(), skirtMaterial, 1);
  const heads = make(headShape(), soft({ roughness: 0.55, vertexColors: true }), 1), eyes = make(eyeShape(), soft({ roughness: 0.08, vertexColors: true }), 2), lids = make(lidShape, soft({ vertexColors: true }), LIDS), bits = make(ribbon, bendy(soft({ roughness: 0.5 })), BITS), hairs = make(hairShape, soft({ roughness: 0.42, map: strands() }), HAIRS);
  // Lengkung tiap pita: ujungnya naik saat tersenyum dan turun saat sedih, tanpa bentuk atau panggilan gambar tambahan.
  const bend = new T.InstancedBufferAttribute(new Float32Array(count * BITS), 1).setUsage(T.DynamicDrawUsage); ribbon.setAttribute('bend', bend);
  const hands = [true, false].map((mirror) => make(handShape(mirror), soft({ vertexColors: true }), 1)), feet = [true, false].map((mirror) => make(footShape(mirror), soft({ vertexColors: true }), 1));
  const blossom = merged([[ball(), linear(0.8, 0.5, 0.03), lump(0, 0, 0, 0.35)], ...[0, 1, 2, 3, 4].map((i) => [ball(), linear(0.95, 0.86, 0.8), matrix(new T.Vector3(-0.1, 0.62 * Math.cos(i * 1.2566), 0.62 * Math.sin(i * 1.2566)), new T.Quaternion().setFromAxisAngle(new T.Vector3(1, 0, 0), i * 1.2566), new T.Vector3(0.18, 0.55, 0.36))])]), flowers = make(blossom, soft({ vertexColors: true }), 1);
  // Palu kayu untuk membangun rumah yang roboh; hanya digambar selama ada yang memaku.
  const mallets = make(merged([[new T.CylinderGeometry(0.011, 0.013, 0.34, 8), linear(0.36, 0.22, 0.1), lump(0, 0.1, 0, 1)], [new T.CylinderGeometry(0.042, 0.042, 0.13, 12).rotateZ(Math.PI / 2), linear(0.2, 0.11, 0.05), lump(0.015, 0.27, 0, 1)]]), soft({ roughness: 0.8, vertexColors: true }), 1); mallets.visible = false;
  const hats = Object.fromEntries(Object.entries(hatShapes(profile)).map(([name, shape]) => { const material = soft({ roughness: 0.82, map: name === 'caping' ? textures.thatch : null }); material.vertexColors = !!shape.attributes.color; if (name === 'kerudung' || name === 'daun') material.side = T.DoubleSide; if (name === 'wajan') { material.roughness = material.userData.rough = 0.45; material.metalness = 0.4; } return [name, make(shape, material, 1)]; }));
  for (const mesh of [eyes, lids, bits, flowers, ...hands]) mesh.castShadow = false;
  const hidden = new T.Matrix4().makeScale(0, 0, 0), hatList = Object.entries(hats).map(([name, mesh]) => ({ name, mesh, size: HATS[name] }));

  const wears = [], paints = [], slots = []; let shown = -1; // bit ke-i menyala bila tokoh i digambar
  // hat = kunci HATS atau kosong; bun = rambut disanggul.
  const dress = (body, { shirt, sarong, skin, hat = '', hair, bun = false, flower = false, beard = false, sleepy = false }) => {
    wears[body] = { hat, bun, flower, beard, sleepy }; const strand = hair.clone().multiplyScalar(1.5), lip = skin.clone().multiply(new T.Color(0.88, 0.6, 0.56)), brow = hair.clone().multiplyScalar(0.8);
    paints[body] = (paint) => {
      paint(limbs, Array(LIMBS).fill(skin)); paint(sleeves, [shirt, shirt]); paint(torsos, [shirt]); paint(skirts, [sarong]); paint(heads, [skin]); paint(lids, Array(LIDS).fill(skin)); paint(bits, [lip, lip, linear(0.05, 0.012, 0.01), brow, brow, linear(0.8, 0.76, 0.68)]); paint(hairs, Array(HAIRS).fill(strand));
      for (const mesh of [...hands, ...feet]) paint(mesh, [skin]); paint(eyes, [WHITE, WHITE]); paint(flowers, [WHITE]); paint(mallets, [WHITE]);
      for (const [name, mesh] of Object.entries(hats)) paint(mesh, [HAT_COLORS[name] ?? WHITE]);
    }; shown = -1;
  };
  const HAT_COLORS = { caping: linear(0.8, 0.62, 0.32), songkok: linear(0.02, 0.02, 0.028), passapu: linear(0.5, 0.04, 0.05), kerudung: linear(0.62, 0.16, 0.3) }, grey = linear(0.62, 0.62, 0.62);
  const tone = (i) => linear(0.42, 0.235, 0.13).multiplyScalar(0.8 + 0.09 * (i % 5)), black = linear(0.018, 0.013, 0.012);
  // wear = [sarung, tutup kepala] dari lemari.
  const wearLook = (body, look, [cloth_ = 0, hat = 0] = []) => dress(body, { shirt: linear(...SHIRTS[look]), sarong: linear(...(WEAR_SARONGS[cloth_] ?? SARONGS[look])), skin: tone(look), hat: WEAR_HATS[hat] || HEADWEAR[look], hair: look === ELDER ? grey : black, bun: BUNS.includes(look), flower: look === FLOWER, beard: look === ELDER, sleepy: look === SLEEPY });
  for (let i = 0; i < Math.min(count, MAX_PLAYERS); i++) wearLook(i, i);
  if (count > MAX_PLAYERS) {
    dress(MAX_PLAYERS, { shirt: linear(0.5, 0.1, 0.24), sarong: linear(0.42, 0.26, 0.08), skin: tone(2), bun: true, hair: linear(0.5, 0.5, 0.51) }); // nenek
    for (let i = 0; i < 8; i++) wearLook(MAX_PLAYERS + 1 + i, (i + 3) % 8);
  }

  const joints = Array.from({ length: 16 }, () => new T.Vector3()), m = new T.Matrix4(), a = new T.Vector3(), b = new T.Vector3(), up = new T.Vector3(), face = new T.Vector3(), side = new T.Vector3(), forward = new T.Vector3(), axis = new T.Vector3(), across = new T.Vector3(), eye = new T.Vector3(), ankle = new T.Vector3(), scaled = new T.Matrix4();
  // Basis: depan = X, atas = Y, kanan = Z.
  const place = (mesh, i, position, x, y, z, sx, sy, sz) => { m.makeBasis(x, y, z).multiply(scaled.makeScale(sx, sy, sz)).setPosition(position); mesh.setMatrixAt(i, m); };
  const along = (mesh, i, from, to, rx, rz) => {
    axis.subVectors(to, from); const length = axis.length() || 1e-4; axis.multiplyScalar(1 / length);
    across.crossVectors(forward, axis); if (across.lengthSq() < 1e-4) across.set(0, 0, 1); across.normalize();
    place(mesh, i, a.addVectors(from, to).multiplyScalar(0.5), b.crossVectors(axis, across).normalize(), axis, across, rx, length, rz);
  };

  const bottom = new T.Vector3(), over = new T.Vector3(), knees = new T.Vector3(), top = new T.Vector3(), down = new T.Vector3(), drop = new T.Vector3();
  let head = null; const point = (f, s, u) => eye.copy(head).addScaledVector(face, f).addScaledVector(side, s).addScaledVector(up, u);
  return {
    // looks[i] = tokoh untuk pemain i, wear[i] = isi lemari yang dipakainya.
    setLooks(looks, wear = []) { looks.slice(0, count).forEach((look, i) => wearLook(i, look, wear[i])); for (const [name, mesh] of Object.entries(hats)) mesh.visible = wears.some((w) => w.hat === name); flowers.visible = wears.some((w) => w.flower); },
    head: (S, body, out) => { const o = BODIES + body * BODY_SIZE + 8 + 9; return out.set(S[o], S[o + 2], S[o + 1]); },
    // clock hanya untuk napas, kedipan, dan lirikan; posenya tetap dari simulasi.
    update(S, clock = still ? 1.5 : performance.now() / 1000) {
      // Hanya tokoh yang ada dan dekat dengan rumah yang digambar; mereka mengisi tempat dari depan supaya sisanya tidak dihitung.
      let seen = 0; slots.length = 0; for (let body = 0; body < count; body++) { const o = BODIES + body * BODY_SIZE; if (S[o] && (count === 1 || Math.hypot(S[o + 8] - S[K.Pos], S[o + 9] - S[K.Pos + 1]) < 80)) { slots.push(body); seen |= 1 << body; } }
      if (shown !== seen) { shown = seen; slots.forEach((who, slot) => paints[who]((mesh, colors) => colors.forEach((c, i) => mesh.setColorAt(slot * mesh.userData.per + i, c)))); for (const mesh of all) { mesh.count = slots.length * mesh.userData.per; if (mesh.instanceColor) mesh.instanceColor.needsUpdate = true; } }
      mallets.visible = slots.some((who) => S[BODIES + who * BODY_SIZE + 61] === Act.Hammer);
      for (let body = 0; body < slots.length; body++) {
        const who = slots[body], o = BODIES + who * BODY_SIZE;
        const yaw = S[o + 1], fear = S[o + 2], effort = S[o + 3], joy = S[o + 56], sad = S[o + 57], cross = S[o + 58], pain = S[o + 59], talk = S[o + 60], wear = wears[who];
        for (let i = 0; i < 16; i++) joints[i].set(S[o + 8 + i * 3], S[o + 10 + i * 3], S[o + 9 + i * 3]);
        const pelvis = joints[Where.Pelvis], chest = joints[Where.Chest], neck = joints[Where.Neck]; head = joints[Where.Head];
        forward.set(Math.cos(yaw), 0, Math.sin(yaw));
        // Napas: makin berat bebannya, makin dalam dan cepat.
        const l = body * LIMBS, breath = 1 + (0.012 + 0.02 * effort + 0.012 * fear) * Math.sin(clock * (1.7 + 0.35 * (who % 3)) * (effort > 0.35 ? 2 : 1) + who * 2);
        along(torsos, body, bottom.lerpVectors(pelvis, chest, -0.12), over.lerpVectors(chest, neck, 0.75), 0.125 * breath, 0.185 * (0.5 + 0.5 * breath));
        // Sarung mengikuti kedua lutut supaya tetap menutup paha saat melangkah, jongkok, dan duduk.
        knees.addVectors(joints[Where.Knee], joints[Where.Knee + 1]).multiplyScalar(0.5); const spread = joints[Where.Knee].distanceTo(joints[Where.Knee + 1]);
        top.copy(pelvis).addScaledVector(b.subVectors(chest, pelvis).normalize(), 0.09); drop.copy(knees).sub(pelvis);
        along(skirts, body, knees.addScaledVector(drop, 0.42), top, 0.2, Math.max(0.2, 0.15 + spread * 0.42));
        between(m, neck, head, 0.047); limbs.setMatrixAt(l + 6, m);
        for (let i = 0; i < 2; i++) {
          const shoulder = joints[Where.Shoulder + i], elbow = joints[Where.Elbow + i], hand = joints[Where.Hand + i], hip = joints[Where.Hip + i], knee = joints[Where.Knee + i], foot = joints[Where.Foot + i];
          sleeves.setMatrixAt(body * 2 + i, between(m, shoulder, elbow, 0.06)); limbs.setMatrixAt(l + i, between(m, elbow, hand, 0.043)); limbs.setMatrixAt(l + 2 + i, between(m, hip, knee, 0.075));
          // Tangan melanjutkan lengan bawah, ibu jari ke depan atau ke atas, telapak ke arah badan.
          axis.subVectors(hand, elbow).normalize(); const reach = Math.abs(axis.dot(forward)); a.copy(forward).multiplyScalar(1 - reach); a.y += reach; a.addScaledVector(axis, -a.dot(axis)).normalize(); place(hands[i], body, hand, a, axis, b.crossVectors(a, axis), 1, 1, 1);
          // Palu di tangan kanan: tegak saat diangkat, dan rebah ke depan saat memukul.
          if (i && mallets.visible) {
            if (S[o + 61] !== Act.Hammer) mallets.setMatrixAt(body, hidden);
            else { const fell = 0.85 * smooth(-0.1, 0.22, shoulder.y - hand.y); eye.copy(hand).addScaledVector(axis, 0.05); a.multiplyScalar(1 - fell).addScaledVector(axis, fell).normalize(); down.copy(axis).addScaledVector(a, -axis.dot(a)); if (down.lengthSq() < 1e-4) down.set(0, -1, 0).addScaledVector(a, a.y); down.normalize(); place(mallets, body, eye, down, a, b.crossVectors(down, a), 1, 1, 1); }
          }
          // Tumit terangkat saat kaki tertinggal di belakang, dan ujung kaki terangkat saat melangkah ke depan.
          const trail = a.subVectors(pelvis, foot).dot(forward), pitch = clamp((trail - 0.12) * 2.2, 0, 0.75) - clamp((-trail - 0.2) * 1.2, 0, 0.35), c = Math.cos(pitch), sn = Math.sin(pitch), pivot = pitch > 0 ? 0.06 : -0.06; up.set(0, 1, 0); side.crossVectors(forward, up);
          a.copy(forward).multiplyScalar(c).addScaledVector(up, -sn); b.copy(up).multiplyScalar(c).addScaledVector(forward, sn); eye.copy(foot).addScaledVector(forward, 0.05 + pivot).addScaledVector(a, -pivot); ankle.copy(eye).addScaledVector(b, 0.075).addScaledVector(a, -0.046); place(feet[i], body, eye, a, b, side, 1, 1, 1);
          limbs.setMatrixAt(l + 4 + i, between(m, knee, ankle, 0.053));
        }
        up.subVectors(head, neck); if (up.lengthSq() < 1e-6) up.set(0, 1, 0); up.normalize();
        side.crossVectors(forward, up).normalize(); face.crossVectors(up, side).normalize();
        const covered = wear.hat === 'kerudung';
        place(heads, body, head, face, up, side, 0.103, 0.125, 0.093);
        const h = body * HAIRS; if (wear.bun) place(hairs, h, point(-0.016, 0, 0.022), face, up, side, 0.104, 0.12, 0.101); else place(hairs, h, point(-0.02, 0, 0.014), face, up, side, 0.098, 0.115, 0.098);
        if (wear.bun && !covered) place(hairs, h + 1, point(-0.115, 0, 0.055), face, up, side, 0.045, 0.045, 0.05); else hairs.setMatrixAt(h + 1, hidden);
        if (wear.beard) place(hairs, h + 2, point(0.072, 0, -0.1), face, up, side, 0.036, 0.055, 0.05); else hairs.setMatrixAt(h + 2, hidden);
        // Mata: kelopak berkedip, membelalak saat takut, menyipit saat menahan beban atau tertawa, terpejam saat kesakitan; bola mata sesekali melirik.
        const beat = 3.1 + 0.7 * (who % 4), phase = (clock + who * 1.37) % beat, blink = Math.max(pain * 0.92, still || phase > 0.17 ? 0 : Math.sin((Math.PI * phase) / 0.17)), look = still ? 0 : 0.24 * Math.sin(Math.floor(clock * 0.55 + who * 0.37) * 12.9898) * (1 - effort);
        const upper = (0.44 + 0.5 * fear - 0.26 * effort - 0.06 * joy - 0.2 * sad - 0.2 * cross - (wear.sleepy ? 0.36 : 0)) * (1 - blink) - 0.28 * blink, lower = (0.36 + 0.16 * fear - 0.14 * effort - 0.3 * joy - 0.1 * cross) * (1 - blink) + 0.26 * blink, R = 0.0175, lid = R * 1.1;
        for (let i = 0; i < 2; i++) {
          const s = i === 0 ? -1 : 1, k = body * LIDS + i * 2; point(0.0735, s * 0.0375, 0.0175); ankle.copy(eye);
          a.copy(face).multiplyScalar(Math.cos(look)).addScaledVector(side, Math.sin(look)); b.crossVectors(a, up); place(eyes, body * 2 + i, ankle, a, up, b, R, R, R);
          a.copy(face).multiplyScalar(Math.cos(upper)).addScaledVector(up, Math.sin(upper)); b.copy(up).multiplyScalar(Math.cos(upper)).addScaledVector(face, -Math.sin(upper)); place(lids, k, ankle, a, b, side, lid, lid, lid * 1.06);
          a.copy(face).multiplyScalar(Math.cos(lower)).addScaledVector(up, -Math.sin(lower)); b.copy(up).multiplyScalar(-Math.cos(lower)).addScaledVector(face, -Math.sin(lower)); place(lids, k + 1, ankle, a, b, down.copy(side).negate(), lid, lid, lid * 1.06);
          // Alis naik saat takut, turun ke tengah saat mengerahkan tenaga atau marah, dan miring ke luar saat sedih. Pitanya dibalik supaya melengkung ke atas.
          const tilt = s * (0.24 * fear + 0.42 * sad - 0.35 * effort - 0.5 * cross - 0.3 * pain) - s * 0.08, c = Math.cos(tilt), sn = Math.sin(tilt); a.copy(up).multiplyScalar(-c).addScaledVector(side, -sn); b.copy(side).multiplyScalar(-c).addScaledVector(up, sn); point(0.0955, s * 0.039, 0.044 + 0.016 * fear + 0.009 * joy + 0.005 * sad - 0.008 * effort - 0.011 * cross - 0.011 * pain); ankle.copy(eye); place(bits, body * BITS + 3 + i, ankle, face, a, b, 0.0055, 0.0055, 0.0225);
        }
        // Mulut: rise = seberapa tinggi ujung bibir. Bibir bawah melengkung lebih dalam, jadi tawa terbuka berbentuk mangkuk.
        const syllable = still ? 0.5 : Math.abs(Math.sin(clock * 9.5 + who * 2.1)) * (0.65 + 0.35 * Math.sin(clock * 3.7 + who)), open = 0.001 + 0.021 * fear + 0.004 * effort + 0.011 * joy * joy + 0.015 * talk * syllable * (1 - fear) + 0.007 * pain;
        const wide = 0.0265 - 0.007 * fear + 0.004 * effort + 0.008 * joy + 0.005 * pain - 0.003 * sad - 0.004 * talk * syllable, rise = 0.011 * joy - 0.009 * sad - 0.007 * cross - 0.005 * pain - 0.002 * fear, out = 0.0025 * joy, t = body * BITS;
        const lip = (i, f, u, deep, thick, half, ends) => { place(bits, t + i, point(f + out, 0, u - rise * 0.35), face, up, side, deep, thick, half); bend.array[t + i] = ends / thick; };
        lip(0, 0.0985, -0.0515 + open * 0.6, 0.0078, 0.0036, wide, rise - open * 0.25); lip(1, 0.0975, -0.0575 - open * 0.8, 0.0088, 0.0046, wide * 0.88, rise + open * 0.75); lip(2, 0.0965, -0.0543 - open * 0.1, 0.0062, 0.002 + open * 0.72, wide * 0.9, rise + open * 0.2);
        const bite = smooth(0.006, 0.013, open) * Math.max(joy, pain, 0.6 * talk); if (bite > 0.02) lip(TEETH, 0.0972, -0.0532 + open * 0.34, 0.0066, 0.0006 + 0.0034 * bite, wide * 0.74, rise - open * 0.1); else bits.setMatrixAt(t + TEETH, hidden);
        if (wear.flower) place(flowers, body, point(-0.09, 0.055, 0.1), face, up, side, 0.034, 0.034, 0.034); else flowers.setMatrixAt(body, hidden);
        for (const { name, mesh, size } of hatList) { if (!mesh.visible) continue; if (wear.hat !== name) mesh.setMatrixAt(body, hidden); else place(mesh, body, point(size[3], 0, size[4]), face, up, side, size[0], size[1], size[2]); }
      }
      for (const mesh of all) if (mesh.visible) mesh.instanceMatrix.needsUpdate = true;
      bend.needsUpdate = true;
    },
  };
}
