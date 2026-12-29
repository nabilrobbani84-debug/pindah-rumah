// Tumbuhan: daun digambar sekali ke tekstur tembus pandang, lalu disusun menjadi tajuk, pelepah, rumpun, dan semak. Semua
// digambar berkelompok, bergoyang bersama angin, dan daunnya menyala saat matahari ada di baliknya.
import * as T from 'three';
import { randomFrom } from './textures.js';
import { assetParts, linear, matrix, merged, mix, smooth } from './kit.js';
import { air, share } from './air.js';

// Piksel tembus pandang diisi warna daun, supaya tepinya tidak menghitam saat dikecilkan.
function card(width, height, fill, draw) {
  const canvas = document.createElement('canvas'); canvas.width = width; canvas.height = height; const g = canvas.getContext('2d', { willReadFrequently: true }); draw(g, width, height);
  const { data } = g.getImageData(0, 0, width, height); for (let i = 0; i < data.length; i += 4) { const a = data[i + 3] / 255; if (a < 0.98) for (let k = 0; k < 3; k++) data[i + k] = data[i + k] * a + fill[k] * (1 - a); }
  const texture = new T.DataTexture(new Uint8Array(data.buffer), width, height); Object.assign(texture, { flipY: true, colorSpace: T.SRGBColorSpace, generateMipmaps: true, minFilter: T.LinearMipmapLinearFilter, magFilter: T.LinearFilter, anisotropy: 8, needsUpdate: true }); return texture;
}
// Satu helai daun dari pangkal (x, y) ke arah a, dengan tulang daun dan sisi yang lebih terang.
function blade(g, x, y, a, long, wide, hue, light, sat = 46) {
  g.save(); g.translate(x, y); g.rotate(a); const path = (side) => { g.beginPath(); g.moveTo(0, 0); g.bezierCurveTo(long * 0.28, wide * side, long * 0.7, wide * 0.85 * side, long, 0); g.closePath(); };
  g.fillStyle = `hsl(${hue},${sat}%,${light}%)`; path(1); g.fill(); g.fillStyle = `hsl(${hue - 4},${sat + 4}%,${light + 7}%)`; path(-1); g.fill();
  g.strokeStyle = `hsla(${hue - 12},${sat}%,${light + 20}%,.55)`; g.lineWidth = Math.max(0.7, long * 0.016); g.beginPath(); g.moveTo(0, 0); g.lineTo(long * 0.94, 0); g.stroke(); g.restore();
}
// Daun yang tumbuh dari ranting-ranting: rimbun di tengah, bergerigi di tepi.
const cluster = (seed, count, long, wide, hue, light) => card(512, 512, [70, 104, 38], (g, w, h) => {
  const random = randomFrom(seed), twigs = 9;
  for (let layer = 0; layer < 3; layer++) for (let t = 0; t < twigs; t++) {
    const a = (t / twigs) * 6.283 + layer * 0.4 + random() * 0.4, reach = w * (0.3 + 0.13 * random()); g.strokeStyle = 'rgb(74,60,36)'; g.lineWidth = 2.4; g.beginPath(); g.moveTo(w / 2, h / 2); g.lineTo(w / 2 + Math.cos(a) * reach, h / 2 + Math.sin(a) * reach); g.stroke();
    for (let i = 0; i < count; i++) { const k = 0.18 + 0.82 * (i / count), side = i % 2 ? 1 : -1, l = long * (0.75 + random() * 0.5); blade(g, w / 2 + Math.cos(a) * reach * k, h / 2 + Math.sin(a) * reach * k, a + side * (0.55 + random() * 0.5), l, l * wide, hue + random() * 18 - 9, light + layer * 5 + random() * 8 - 4); }
  }
});
// Pelepah: tulang di tengah, anak daun di kedua sisi. U dari pangkal ke ujung, V melintang.
const frond = (seed, count, wide, hue, light, sweep, round = 0) => card(1024, 256, [84, 112, 44], (g, w, h) => {
  const random = randomFrom(seed);
  for (let i = 0; i < count; i++) for (const side of [-1, 1]) { const t = (i + 0.5 * (side > 0)) / count, x = w * (0.06 + 0.9 * t), envelope = round ? Math.sin(Math.PI * Math.min(1, 0.12 + t * 0.95)) : smooth(-0.05, 0.16, t) * (1 - 0.72 * smooth(0.55, 1, t)), l = h * 0.5 * envelope * (0.86 + 0.16 * random()) / Math.sin(sweep + 0.35 * (1 - t)); blade(g, x, h / 2, side * (sweep + 0.35 * (1 - t)) * (0.94 + 0.1 * random()), Math.min(l, h * 0.98), wide * (0.85 + 0.3 * random()), hue + random() * 14 - 7, light + random() * 9 - 4, 44); }
  g.strokeStyle = 'rgb(150,140,70)'; g.lineWidth = 7; g.beginPath(); g.moveTo(0, h / 2); g.lineTo(w * 0.55, h / 2); g.stroke(); g.lineWidth = 3.5; g.beginPath(); g.moveTo(w * 0.5, h / 2); g.lineTo(w * 0.97, h / 2); g.stroke();
});
const banana = () => card(1024, 384, [92, 128, 44], (g, w, h) => {
  const random = randomFrom(77), half = (t) => h * 0.47 * Math.sin(Math.PI * Math.min(1, 0.06 + t * 0.97)) ** 0.55, shade = g.createLinearGradient(0, 0, 0, h); shade.addColorStop(0, 'rgb(76,120,34)'); shade.addColorStop(0.49, 'rgb(118,156,58)'); shade.addColorStop(0.51, 'rgb(104,146,50)'); shade.addColorStop(1, 'rgb(66,108,30)');
  g.fillStyle = shade; g.beginPath(); g.moveTo(0, h / 2); for (let i = 0; i <= 60; i++) g.lineTo((w * i) / 60, h / 2 - half(i / 60)); for (let i = 60; i >= 0; i--) g.lineTo((w * i) / 60, h / 2 + half(i / 60)); g.fill(); g.globalCompositeOperation = 'source-atop';
  for (let i = 0; i < 150; i++) for (const side of [-1, 1]) { const x = (w * i) / 150; g.strokeStyle = random() < 0.5 ? 'rgba(40,74,16,.28)' : 'rgba(190,214,110,.2)'; g.lineWidth = 1 + random() * 2.4; g.beginPath(); g.moveTo(x, h / 2); g.quadraticCurveTo(x + 26, h / 2 + side * h * 0.25, x + 34, h / 2 + side * h * 0.5); g.stroke(); }
  g.globalCompositeOperation = 'destination-out'; for (let i = 0; i < 15; i++) { const x = w * (0.12 + random() * 0.8), side = i % 2 ? 1 : -1, deep = 0.1 + random() * 0.55; g.beginPath(); g.moveTo(x + 40, h / 2 + side * h * 0.52); g.lineTo(x + 6 + 30 * (1 - deep), h / 2 + side * h * 0.5 * (1 - deep)); g.lineTo(x + 40 + 4 + random() * 16, h / 2 + side * h * 0.52); g.fill(); }
  g.globalCompositeOperation = 'source-over'; g.strokeStyle = 'rgb(196,206,122)'; g.lineWidth = 11; g.beginPath(); g.moveTo(0, h / 2); g.lineTo(w * 0.7, h / 2); g.stroke(); g.lineWidth = 5; g.beginPath(); g.moveTo(w * 0.6, h / 2); g.lineTo(w * 0.98, h / 2); g.stroke();
});

// Bentuk kumpulan: titik, normal, UV, warna, dan seberapa ikut bergoyang.
function sheaf() {
  const p = [], n = [], u = [], c = [], s = [], index = [];
  return {
    // Bidang bersudut (kiri, kanan) di beberapa ruas; tiap ruas {left, right, normal, t, shade, sway}.
    strip(rows, [u0, u1] = [0, 1]) { const start = p.length / 3; rows.forEach(({ left, right, normal, t, shade, sway }) => { p.push(...left.toArray(), ...right.toArray()); n.push(...normal.toArray(), ...normal.toArray()); u.push(t, u0, t, u1); c.push(...shade, ...shade); s.push(sway, sway); }); for (let i = 0; i < rows.length - 1; i++) { const k = start + i * 2; index.push(k, k + 1, k + 2, k + 1, k + 3, k + 2); } },
    build() { const g = new T.BufferGeometry(); for (const [name, list, size] of [['position', p, 3], ['normal', n, 3], ['uv', u, 2], ['color', c, 3], ['sway', s, 1]]) g.setAttribute(name, new T.Float32BufferAttribute(list, size)); g.setIndex(index); g.userData.shared = true; return g; },
  };
}
const V = (x, y, z) => new T.Vector3(x, y, z), UP = V(0, 1, 0);

// Gumpal daun berjari-jari 1: kartu ranting di permukaan bola, normalnya menghadap keluar supaya tajuk tampak membulat.
function blob(cards, flat, seed, core = false) {
  const random = randomFrom(seed), out = sheaf();
  for (let i = 0; i < cards; i++) {
    const y = 1 - (2 * (i + 0.5)) / cards, a = i * 2.39996 + random() * 0.6, r = Math.sqrt(1 - y * y), way = V(Math.cos(a) * r, y, Math.sin(a) * r), at = way.clone().multiplyScalar(0.55 + 0.42 * random()).multiply(V(1, flat, 1));
    const normal = way.clone().addScaledVector(V(random() - 0.5, random() - 0.5, random() - 0.5), 1.3).normalize(), side = V(0, 0, 0).crossVectors(normal, Math.abs(normal.y) > 0.9 ? V(1, 0, 0) : UP).normalize().applyAxisAngle(normal, random() * 6.28), up = V(0, 0, 0).crossVectors(side, normal), size = 0.4 + 0.24 * random();
    const shade = 0.5 + 0.55 * smooth(-0.9, 0.9, at.y / flat) * (0.8 + 0.3 * random()), warm = random(), color = [shade * mix(0.9, 1.15, warm), shade, shade * mix(1, 0.75, warm)], row = (t) => { const mid = at.clone().addScaledVector(up, (t * 2 - 1) * size).addScaledVector(normal, -0.16 * (t * 2 - 1) ** 2 * size); return { left: mid.clone().addScaledVector(side, -size), right: mid.clone().addScaledVector(side, size), normal: way, t, shade: color, sway: 0.55 + 0.45 * at.length() }; };
    out.strip([row(0), row(1)]);
  }
  // Inti gelap di tengah supaya langit tidak tembus; memakai bagian tekstur yang penuh daun, jadi tetap sekali gambar.
  if (core) for (let a = 0; a < 8; a++) out.strip(Array.from({ length: 6 }, (_, k) => { const rise = (k / 5 - 0.5) * Math.PI, spot = (turn) => V(Math.cos(rise) * Math.cos(turn), Math.sin(rise) * 0.9, Math.cos(rise) * Math.sin(turn)).multiplyScalar(0.66), l = spot((a * Math.PI) / 4), r = spot(((a + 1) * Math.PI) / 4); return { left: l, right: r, normal: l.clone().add(r).normalize(), t: 0.5, shade: [0.16, 0.17, 0.14], sway: 0 }; }), [0.5, 0.5]);
  return out.build();
}
// Rangkaian pelepah yang melengkung dari satu pucuk. droop: seberapa menjuntai; fold: lipatan anak daun ke bawah.
function crownOf({ count, long, wide, droop, lift, fold, rows = 7, seed, top = 0, dry = 0, twist = 0.25, uv = [0, 1], tiers = 1 }) {
  const random = randomFrom(seed), out = sheaf();
  for (let i = 0; i < count; i++) {
    const old = i < dry, tier = (i % tiers) / tiers, a = i * 2.39996 + random() * 0.4, size = long * (0.82 + 0.3 * random()), rise = old ? -0.9 - 0.3 * random() : lift * (0.5 + random() * 0.8) + tier * 0.5, out_ = V(Math.cos(a), 0, Math.sin(a)), side = V(-Math.sin(a), 0, Math.cos(a)), left = [], right = []; let spot = V(0, top + tier * 0.1, 0), pitch = rise;
    for (let k = 0; k < rows; k++) {
      const t = k / (rows - 1), way = out_.clone().multiplyScalar(Math.cos(pitch)).addScaledVector(UP, Math.sin(pitch)), normal = out_.clone().multiplyScalar(-Math.sin(pitch)).addScaledVector(UP, Math.cos(pitch)), lean = side.clone().applyAxisAngle(way, twist * (random() - 0.5) * 2), half = wide * size * 0.5, drop = fold * half * (0.6 + 0.7 * t);
      const tone = old ? [1.7, 1.05, 0.55] : [0.86 + 0.3 * t, 0.86 + 0.22 * t, 0.8], shade = tone.map((v) => v * (0.62 + 0.42 * smooth(0, 0.35, t)) * (0.88 + 0.2 * (i % 3) / 2)), sway = t * t;
      const mid = { left: spot.clone(), normal: normal.clone().addScaledVector(UP, 0.35).normalize(), t, shade, sway }, l = spot.clone().addScaledVector(lean, -half).addScaledVector(normal, -drop), r = spot.clone().addScaledVector(lean, half).addScaledVector(normal, -drop);
      left.push({ ...mid, left: l, right: spot.clone(), normal: mid.normal.clone().addScaledVector(side, -0.5).normalize() }); right.push({ ...mid, left: spot.clone(), right: r, normal: mid.normal.clone().addScaledVector(side, 0.5).normalize() });
      spot = spot.clone().addScaledVector(way, size / (rows - 1)); pitch -= (droop * (0.5 + 1.1 * t)) / (rows - 1);
    }
    const middle = (uv[0] + uv[1]) / 2; out.strip(left, [uv[0], middle]); out.strip(right, [middle, uv[1]]);
  }
  return out.build();
}
// Rumpun rumput: helai runcing melengkung dengan tiga ruas.
export function grassTuft({ blades, height, width, spread, bottom, top, seed = 3, segments = 3 }) {
  const random = randomFrom(seed + blades * 7), out = sheaf();
  for (let b = 0; b < blades; b++) {
    const a = (b / blades) * 6.283 + random() * 1.4, tall = height * (0.55 + random() * 0.6), lean = spread * (0.4 + random()), way = V(Math.cos(a), 0, Math.sin(a)), side = V(-Math.sin(a), 0, Math.cos(a)).applyAxisAngle(UP, random() - 0.5), foot = way.clone().multiplyScalar(spread * 0.28 * random()), hue = random(), rows = [];
    for (let k = 0; k <= segments; k++) { const t = k / segments, mid = foot.clone().addScaledVector(way, lean * t * t).addScaledVector(UP, tall * (t - 0.18 * t * t)), half = width * 0.5 * (1 - t ** 1.7) + 0.0008, color = bottom.clone().lerp(top, t ** 0.8); rows.push({ left: mid.clone().addScaledVector(side, -half), right: mid.clone().addScaledVector(side, half), normal: UP.clone().addScaledVector(way, 0.35).normalize(), t, shade: [color.r * mix(0.85, 1.25, hue), color.g, color.b * mix(1.1, 0.8, hue)], sway: t * t * tall }); }
    out.strip(rows);
  }
  return out.build();
}

export function buildPlants(materials, wind, gust) {
  const maps = { leaf: cluster(5, 9, 78, 0.27, 92, 27), bamboo: cluster(9, 8, 104, 0.085, 78, 34), palm: frond(3, 62, 3.6, 82, 30, 0.72), fern: frond(8, 34, 6.5, 96, 30, 1.15, 1), needle: frond(12, 74, 2.1, 118, 20, 0.62), banana: banana() };
  // Daun: normal lembut tanpa dibalik, tembus cahaya matahari, dan tetap rimbun di kejauhan walau teksturnya mengecil.
  function foliage(map, { color = 0xffffff, reach = 0.12, plain = false } = {}) {
    const material = new T.MeshStandardMaterial({ color, roughness: 0.72, vertexColors: true, side: T.DoubleSide, map, alphaTest: plain ? 0 : 0.5 });
    material.onBeforeCompile = (shader) => {
      share(shader); Object.assign(shader.uniforms, { wind, gust, beam: air.beam });
      shader.vertexShader = shader.vertexShader.replace('#include <common>', '#include <common>\nuniform float wind, gust; attribute float sway;')
        .replace('#include <begin_vertex>', `#include <begin_vertex>
          #ifdef USE_INSTANCING
          vec2 root = instanceMatrix[3].xz; float stretch = length(instanceMatrix[1].xyz);
          #else
          vec2 root = modelMatrix[3].xz; float stretch = 1.;
          #endif
          float bend = sway * gust * ${reach.toFixed(3)} / max(stretch, .2) * ${plain ? '8.' : '4.'}; transformed.x += bend * (sin(wind * 1.7 + root.x * .45 + root.y * .3 + position.y) + .5 * sin(wind * 3.9 + root.x * 1.7 + position.z * 2.)); transformed.z += bend * .8 * sin(wind * 1.3 + root.y * .6 + position.x * 1.5);`);
      shader.fragmentShader = shader.fragmentShader.replace('#include <common>', '#include <common>\nuniform vec3 beam;')
        .replace('#include <alphatest_fragment>', plain ? '' : `
          { vec2 px = dFdx(vMapUv * vec2(textureSize(map, 0))), py = dFdy(vMapUv * vec2(textureSize(map, 0))); float small = max(0., .5 * log2(max(dot(px, px), dot(py, py)))); float a = diffuseColor.a * (1. + small * .28); a = (a - alphaTest) / max(fwidth(a), 1e-4) + .5; if (a < .5) discard; diffuseColor.a = 1.; }`)
        .replace('#include <normal_fragment_begin>', 'float faceDirection = 1.; vec3 normal = normalize(vNormal); vec3 nonPerturbedNormal = normal;')
        .replace('#include <lights_fragment_end>', `#include <lights_fragment_end>
          float against = max(dot(normalize(-vViewPosition), normalize((viewMatrix * vec4(airSun, 0.)).xyz)), 0.); reflectedLight.directDiffuse += diffuseColor.rgb * vec3(1.05, 1.1, .5) * beam * (.05 + .3 * against * against * against) * RECIPROCAL_PI * 2.;`);
    };
    material.customProgramCacheKey = () => `daun ${reach} ${plain}`; return material;
  }
  const leaf = foliage(maps.leaf), shoot = foliage(maps.bamboo, { reach: 0.2 }), palm = foliage(maps.palm, { reach: 0.42 }), fern = foliage(maps.fern, { reach: 0.1 }), needle = foliage(maps.needle, { reach: 0.1 }), broad = foliage(maps.banana, { reach: 0.2 }), blades = foliage(null, { reach: 0.42, plain: true });

  // Batang memakai aset Blender; daunnya diganti kartu yang ditanam di tempat yang sama.
  const parts = (name, wanted) => assetParts(name).filter(({ material }) => (material === 'M_Daun') === wanted);
  const topOf = (geometry) => { const p = geometry.attributes.position, box = new T.Box3().setFromBufferAttribute(p), sum = V(0, 0, 0); let count = 0; for (let i = 0; i < p.count; i++) if (p.getY(i) > box.max.y - 0.12) { sum.add(V(p.getX(i), p.getY(i), p.getZ(i))); count++; } return sum.divideScalar(count || 1); };
  const trunk = parts('SM_Kelapa', false), peak = topOf(trunk.find(({ material }) => material === 'M_BatangKelapa').geometry), crowns = [crownOf({ count: 19, long: 3.5, wide: 0.36, droop: 1.75, lift: 0.75, fold: 0.42, rows: 8, seed: 31, dry: 2 }), crownOf({ count: 15, long: 3.1, wide: 0.38, droop: 2.05, lift: 0.95, fold: 0.5, rows: 7, seed: 47, dry: 1 })].map((g) => g.translate(peak.x, peak.y - 0.05, peak.z));
  const culms = parts('SM_RumpunBambu', false), sprays = (() => { // tiap daun aset menjadi letak satu ranting
    const random = randomFrom(15), out = sheaf(); for (const { geometry } of parts('SM_RumpunBambu', true)) { const p = geometry.attributes.position, step = Math.max(1, Math.floor(p.count / 150)); for (let i = 0; i < p.count; i += step) { const at = V(p.getX(i), p.getY(i), p.getZ(i)), a = random() * 6.28, side = V(Math.cos(a), 0.3 * (random() - 0.5), Math.sin(a)).normalize(), up = V(-Math.sin(a) * 0.5, 0.8, Math.cos(a) * 0.5).normalize(), size = 0.42 + 0.3 * random(), k = 0.7 + 0.45 * random(), row = (t) => { const mid = at.clone().addScaledVector(up, (t * 2 - 1.3) * size); return { left: mid.clone().addScaledVector(side, -size), right: mid.clone().addScaledVector(side, size), normal: V(at.x, 1.2, at.z).normalize(), t, shade: [k, k, k * 0.8], sway: 0.4 + at.y * 0.12 }; }; out.strip([row(0), row(1)]); } } return out.build(); })();
  const clump = blob(64, 0.78, 4, true), bush = blob(26, 0.72, 11), fernTop = crownOf({ count: 11, long: 0.95, wide: 0.42, droop: 1.35, lift: 1.0, fold: 0.2, rows: 5, seed: 21 }), bananaTop = crownOf({ count: 9, long: 2.1, wide: 0.42, droop: 1.55, lift: 1.05, fold: 0.22, rows: 7, seed: 61, dry: 1, twist: 0.5 }).translate(0, 1.9, 0);
  const stem = merged([[new T.CylinderGeometry(0.1, 0.15, 2, 10, 3).translate(0, 1, 0), linear(0.24, 0.27, 0.09)], [new T.CylinderGeometry(0.07, 0.1, 1.1, 8).translate(0.3, 0.55, 0.16), linear(0.27, 0.3, 0.1)]]); stem.userData.shared = true;
  const pineTop = (() => { const random = randomFrom(33), pieces = []; for (let w = 0; w < 10; w++) { const t = w / 9, g = crownOf({ count: 7 - Math.floor(t * 3), long: mix(2.1, 0.55, t ** 0.9), wide: 0.62, droop: 0.75, lift: mix(0.05, 0.7, t), fold: 0.3, rows: 4, seed: 100 + w, twist: 0.4 }); g.rotateY(random() * 6); g.translate(0, mix(1.7, 7.4, t), 0); pieces.push(g); } const all = new T.BufferGeometry(); for (const name of ['position', 'normal', 'uv', 'color', 'sway']) { const size = pieces[0].attributes[name].itemSize; all.setAttribute(name, new T.Float32BufferAttribute(pieces.flatMap((g) => [...g.attributes[name].array]), size)); } let base = 0; const index = []; for (const g of pieces) { for (const i of g.index.array) index.push(base + i); base += g.attributes.position.count; g.dispose(); } all.setIndex(index); all.userData.shared = true; return all; })();
  const pineTrunk = new T.CylinderGeometry(0.05, 0.2, 7.6, 9, 4).translate(0, 3.8, 0); { const { uv } = pineTrunk.attributes; for (let i = 0; i < uv.count; i++) uv.setXY(i, uv.getX(i) * 1.2, uv.getY(i) * 7.6); } pineTrunk.userData.shared = true;
  const stemMaterial = new T.MeshStandardMaterial({ vertexColors: true, roughness: 0.6 }), white = new T.Color();

  // Kelompok: satu bentuk di banyak tempat, dengan warna sedikit berbeda tiap tanaman.
  const random = randomFrom(5), grove = (geometry, material, list, { cast = true, receive = true, vary = 0.16 } = {}) => {
    const mesh = new T.InstancedMesh(geometry, material, list.length); list.forEach((m, i) => { mesh.setMatrixAt(i, m); if (vary) { const k = 1 - vary + 2 * vary * random(), warm = 1 + (random() - 0.35) * vary * 1.6; mesh.setColorAt(i, white.setRGB(k * warm, k, k * (2 - warm))); } }); mesh.castShadow = cast; mesh.receiveShadow = receive; mesh.computeBoundingSphere(); mesh.boundingSphere.radius += 1; return mesh;
  };
  const group = (...meshes) => { const g = new T.Group(); g.add(...meshes); return g; };
  return {
    grove, blades,
    palms(list) { const even = list.filter((_, i) => i % 2 === 0), odd = list.filter((_, i) => i % 2), g = group(...trunk.map(({ material, geometry }) => grove(geometry, materials[material], list, { vary: 0.08 }))); if (even.length) g.add(grove(crowns[0], palm, even)); if (odd.length) g.add(grove(crowns[1], palm, odd)); return g; },
    bamboos: (list) => group(...culms.map(({ material, geometry }) => grove(geometry, materials[material], list, { vary: 0.1 })), grove(sprays, shoot, list)),
    canopy: (list) => grove(clump, leaf, list),
    bushes: (list) => grove(bush, leaf, list, { cast: false, vary: 0.25 }), ferns: (list) => grove(fernTop, fern, list, { cast: false, vary: 0.2 }),
    bananas: (list) => group(grove(stem, stemMaterial, list, { vary: 0.08 }), grove(bananaTop, broad, list)),
    pines: (list, bark) => group(grove(pineTrunk, bark, list, { vary: 0 }), grove(pineTop, needle, list)),
    matrix,
  };
}
