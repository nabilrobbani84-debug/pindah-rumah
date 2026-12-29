// Alat bersama untuk membangun gambar: konversi sumbu, material, dan aset hasil Tools/Blender.
import * as T from 'three';
import packed from './assets.js';
import { share } from './air.js';

// Simulasi memakai X depan, Y kanan, Z atas (kidal). three.js memakai X, Y atas, Z. Dua sumbu ditukar.
// out: wadah yang dipakai ulang, untuk hitungan yang terjadi setiap frame.
export const at = (x, y, z, out = new T.Vector3()) => out.set(x, z, y);
export const setTurn = (q, w, x, y, z) => q.set(-x, -z, -y, w);
export const yawTurn = (yaw) => new T.Quaternion().setFromAxisAngle(new T.Vector3(0, 1, 0), -yaw);
export const smooth = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
export const mix = (a, b, t) => a + (b - a) * t;
export const clamp = (x, a, b) => Math.min(b, Math.max(a, x));
export const linear = (r, g, b) => new T.Color().setRGB(r, g, b, T.LinearSRGBColorSpace);

// Cuaca yang dibaca semua permukaan: kebasahan, derasnya hujan, dan jam untuk riak tetesnya.
export const weather = { soak: { value: 0 }, rain: { value: 0 }, time: { value: 0 } };
// Cahaya lampu minyak di balik jendela dan pintu: menyala saat gelap, padam saat terang.
export const HOME_LIGHTS = [...[-1, 1].flatMap((side) => [[-1.775, 0.9], [0, 1.15], [1.775, 0.9]].map(([x, wide]) => ({ x, y: side * 1.9, z: 0.5, turn: 0, wide, tall: 0.91 }))), { x: 2.9, y: 0, z: 0.23, turn: Math.PI / 2, wide: 0.9, tall: 1.65 }];

// Warna, kekasaran, kelogaman, dan kumpulan tekstur di bake.js (atau 'daun' dari textures.js).
export const LOOKS = {
  M_KayuTua: [0x6e4f37, 0.8, 0, 'woodOld'], M_KayuPapan: [0xb48e66, 0.78, 0, 'wood'], M_Bambu: [0xd2be78, 0.5, 0, 'bamboo'], M_Rumbia: [0xa08a66, 0.96, 0, 'thatch'],
  M_TanahLiat: [0xb96a42, 0.82, 0, 'clay'], M_Logam: [0xb4b6b8, 0.42, 0.55, null], M_Kain: [0xa81a2c, 0.9, 0, 'cloth'], M_Daun: [0x5f9a37, 0.62, 0, 'leaf'],
  M_BatangKelapa: [0x8d7a66, 0.92, 0, 'palmBark'], M_Batu: [0x84857f, 0.88, 0, 'stone'], M_Bulu: [0xb8662a, 0.85, 0, null], M_BuluBebek: [0xe0d4b8, 0.85, 0, null],
  M_Paruh: [0xdb8d1f, 0.55, 0, null], M_KulitKerbau: [0x3a3435, 0.68, 0, 'hide'],
};

// Bahan yang bisa basah: yang menghadap langit menggelap dan mengilap saat hujan. metric: UV tiang dan batang dihitung dari ukuran
// aslinya, jadi serat pada bentuk yang direntangkan tidak ikut melar. moss: lumut di sisi atas.
const PLACED = `#ifdef USE_INSTANCING
  vec2 grow = GROW, slide = fract(instanceMatrix[3].xz * 3.71 + instanceMatrix[3].y);
  #else
  vec2 grow = vec2(1.), slide = vec2(0.);
  #endif
`;
function weathered(material) {
  const { metric = false, moss = 0 } = material.userData;
  material.onBeforeCompile = (shader) => {
    share(shader); shader.uniforms.soak = weather.soak;
    if (metric) shader.vertexShader = shader.vertexShader.replace('#include <uv_vertex>', PLACED.replace('GROW', metric === 'plank' ? 'vec2(1.)' : 'vec2(6.2832 * length(instanceMatrix[0].xyz), length(instanceMatrix[1].xyz))') + T.ShaderChunk.uv_vertex.replace(/vec3\( (\w+)_UV, 1 \)/g, 'vec3( $1_UV * grow + slide, 1 )'));
    shader.fragmentShader = shader.fragmentShader.replace('#include <common>', '#include <common>\nuniform float soak;')
      .replace('#include <roughnessmap_fragment>', `#include <roughnessmap_fragment>
        float skyward = inverseTransformDirection(normalize(vNormal), viewMatrix).y * (gl_FrontFacing ? 1. : -1.), damp = soak * (.35 + .65 * smoothstep(-.2, .6, skyward));
        ${moss ? `float mossy = smoothstep(.25, .8, skyward + .5 * (dot(diffuseColor.rgb, vec3(1.6)) - .5)) * ${moss.toFixed(2)}; diffuseColor.rgb = mix(diffuseColor.rgb, vec3(.085, .125, .025) * (.5 + 2.2 * diffuseColor.g), mossy); roughnessFactor = mix(roughnessFactor, .95, mossy);` : ''}
        diffuseColor.rgb *= 1. - .42 * damp; roughnessFactor *= 1. - .55 * damp;`);
  };
  material.customProgramCacheKey = () => `cuaca ${metric} ${moss}`;
  return material;
}
export function surface(baker, { color, roughness = 0.9, metalness = 0, set = null, map = null, metric = false, moss = 0, ...rest }) {
  const material = new T.MeshStandardMaterial({ color, roughness, metalness, map, ...rest }); material.userData = { set, rough: roughness, metric, moss }; weathered(material); baker.wear(material);
  return material;
}
// three.js menyimpan satu program per bahan. Bila satu bahan dipakai bergantian oleh benda biasa, benda berulang, dan benda berulang
// yang berwarna, kunci programnya disusun ulang di setiap pergantian, di setiap frame. Karena itu tiap jenis memakai salinannya sendiri.
// Warna, tekstur, dan sisipan shadernya tetap milik bahan asal; angka yang berubah saat bermain disalin follow().
const copies = [], pairs = new WeakMap(), trunks = new WeakMap(), depths = {};
export const trunkOf = (material) => trunks.get(material) ?? material;
function pour({ from, to }) { for (const key of Object.keys(from)) if (key !== 'uuid' && key !== 'version' && key !== '_listeners') to[key] = from[key]; }
function shade(trunk, kind) {
  let mine = pairs.get(trunk); if (!mine) pairs.set(trunk, (mine = {}));
  if (mine[kind]) return mine[kind];
  const copy = { from: trunk, to: new trunk.constructor(), seen: trunk.version }; pour(copy); copies.push(copy); trunks.set(copy.to, trunk);
  trunk.addEventListener('dispose', () => { copy.to.dispose(); const i = copies.indexOf(copy); if (i >= 0) copies.splice(i, 1); pairs.delete(trunk); });
  return (mine[kind] = copy.to);
}
// Dipanggil sebelum menggambar. Isi selengkapnya hanya disalin bila bahan asal ditandai berubah, atau diminta setelah mutu berganti.
export function follow(all = false) {
  for (const copy of copies) {
    const { from, to } = copy;
    if (all || from.version !== copy.seen) { pour(copy); if (from.version !== copy.seen) { copy.seen = from.version; to.needsUpdate = true; } } else { to.opacity = from.opacity; to.map = from.map; }
  }
}
// Panggil sekali setelah benda-benda di bawah root selesai dibuat. Benda padat digambar menurut nomor bahan asalnya, seperti urutan bawaan
// three.js: tanah yang mahal harus tetap digambar sesudah benda yang menutupinya.
export function settle(root) {
  root.traverse((o) => {
    if (!o.isMesh || Array.isArray(o.material)) return;
    const trunk = trunkOf(o.material); if (!trunk.transparent && o.renderOrder === 0) o.renderOrder = trunk.id * 1e-6;
    if (!o.isInstancedMesh) return;
    const kind = o.instanceColor ? 'tinted' : 'many'; o.material = shade(trunk, kind);
    if (!(trunk.alphaTest > 0)) o.customDepthMaterial ??= depths[kind] ??= new T.MeshDepthMaterial();
  });
  return root;
}
// Benda yang tidak pernah pindah: letaknya cukup dihitung sekali.
export function freeze(root) { root.traverse((o) => { if (!o.userData.moves) { o.updateMatrix(); o.matrixAutoUpdate = false; } }); root.updateMatrixWorld(true); return root; }

// Salinan bahan yang tetap bereaksi terhadap cuaca; clone() bawaan tidak membawa sisipan shadernya.
export function twin(material) { const copy = material.clone(); copy.userData = { ...material.userData }; copy.face = material.face; return weathered(copy); }

export function makeMaterials(textures, baker) {
  const out = {};
  for (const [name, [color, roughness, metalness, set]] of Object.entries(LOOKS)) out[name] = surface(baker, { color, roughness, metalness, vertexColors: true, ...(set === 'leaf' ? { map: textures.leaf, side: T.DoubleSide } : { set }), moss: name === 'M_Batu' ? 0.85 : 0 });
  const canvas = document.createElement('canvas'); canvas.width = canvas.height = 64; const g = canvas.getContext('2d'), warm = g.createRadialGradient(32, 40, 2, 32, 34, 46); warm.addColorStop(0, '#fff'); warm.addColorStop(0.45, '#b9b9b9'); warm.addColorStop(1, '#4a4a4a'); g.fillStyle = warm; g.fillRect(0, 0, 64, 64);
  out.glow = new T.MeshBasicMaterial({ map: new T.CanvasTexture(canvas), transparent: true, blending: T.AdditiveBlending, depthWrite: false, side: T.DoubleSide, forceSinglePass: true, fog: false });
  return out;
}

// UV dalam meter untuk bentuk kotak: tiap sisi diproyeksikan lurus dan serat (V) mengikuti rusuk terpanjang.
export function metreUV(geometry) {
  geometry.computeBoundingBox(); const size = geometry.boundingBox.getSize(new T.Vector3()).toArray(), { position, normal, uv } = geometry.attributes, long = size.indexOf(Math.max(...size)), at_ = (i, axis) => position.array[i * 3 + axis];
  for (let i = 0; i < position.count; i++) { const n = [normal.getX(i), normal.getY(i), normal.getZ(i)].map(Math.abs), face = n.indexOf(Math.max(...n)), rest = [0, 1, 2].filter((axis) => axis !== face), v = rest.includes(long) ? long : rest[1], u = rest.find((axis) => axis !== v); uv.setXY(i, at_(i, u) + face * 0.37, at_(i, v)); }
  return geometry;
}
// UV bentuk bulat (tabung, pipa) diubah ke meter.
export function scaleUV(geometry, around, along) { const { uv } = geometry.attributes; for (let i = 0; i < uv.count; i++) uv.setXY(i, uv.getX(i) * around, uv.getY(i) * along); return geometry; }

function unpack(text, Type) { const bytes = Uint8Array.from(atob(text), (c) => c.charCodeAt(0)); return new Type(bytes.buffer); }

const cache = {};
export function assetParts(name) {
  return (cache[name] ??= Object.entries(packed[name]).map(([material, d]) => {
    const geometry = new T.BufferGeometry(), shade = unpack(d.s, Uint8Array), color = new Uint8Array(shade.length * 3);
    for (let i = 0; i < shade.length; i++) color.fill(shade[i], i * 3, i * 3 + 3);
    geometry.setAttribute('position', new T.BufferAttribute(Float32Array.from(unpack(d.p, Int16Array), (v) => v / 1000), 3));
    geometry.setAttribute('normal', new T.BufferAttribute(unpack(d.n, Int8Array), 3, true));
    geometry.setAttribute('uv', new T.BufferAttribute(Float32Array.from(unpack(d.u, Int16Array), (v) => v / 500), 2));
    geometry.setAttribute('color', new T.BufferAttribute(color, 3, true));
    geometry.setIndex(new T.BufferAttribute(unpack(d.i, Uint16Array), 1));
    geometry.userData.shared = true; // dipakai semua level, jadi tidak ikut dibuang
    return { material, geometry };
  }));
}

// Satukan beberapa bentuk menjadi satu, masing-masing [bentuk, warna, matriks]. Hasilnya cukup sekali gambar.
export function merged(parts) {
  const positions = [], normals = [], colors = [], uvs = [], index = [];
  for (const [shape, color, place] of parts) {
    const g = shape.clone(); if (place) g.applyMatrix4(place);
    const start = positions.length / 3, { position, normal, uv, color: shade } = g.attributes;
    for (let i = 0; i < position.count; i++) { uvs.push(uv ? uv.getX(i) : 0, uv ? uv.getY(i) : 0); positions.push(position.getX(i), position.getY(i), position.getZ(i)); normals.push(normal.getX(i), normal.getY(i), normal.getZ(i)); colors.push(color.r * (shade ? shade.getX(i) : 1), color.g * (shade ? shade.getY(i) : 1), color.b * (shade ? shade.getZ(i) : 1)); }
    for (let i = 0; i < (g.index?.count ?? position.count); i++) index.push(start + (g.index ? g.index.getX(i) : i));
    g.dispose();
  }
  const out = new T.BufferGeometry();
  for (const [name, values] of Object.entries({ position: positions, normal: normals, color: colors })) out.setAttribute(name, new T.Float32BufferAttribute(values, 3));
  out.setAttribute('uv', new T.Float32BufferAttribute(uvs, 2)); return out.setIndex(index);
}

export function assetObject(name, materials) {
  const group = new T.Group();
  for (const { material, geometry } of assetParts(name)) { const mesh = new T.Mesh(geometry, materials[material]); mesh.castShadow = mesh.receiveShadow = true; group.add(mesh); }
  return group;
}

// Satukan semua bagian di dalam group yang tidak pernah bergerak terhadapnya menjadi satu bentuk per bahan, jadi digambar dengan satu panggilan.
export function weld(group) {
  group.updateMatrixWorld(true); const inverse = group.matrixWorld.clone().invert(), piles = new Map();
  group.traverse((o) => { if (!o.isMesh || o.isInstancedMesh) return; const pile = piles.get(o.material); if (pile) pile.push(o); else piles.set(o.material, [o]); });
  for (const [material, meshes] of piles) {
    if (meshes.length < 2) continue;
    const sources = meshes.map((o) => o.geometry.clone().applyMatrix4(new T.Matrix4().multiplyMatrices(inverse, o.matrixWorld))), out = new T.BufferGeometry(), total = sources.reduce((n, g) => n + g.attributes.position.count, 0), index = new Uint32Array(sources.reduce((n, g) => n + g.index.count, 0));
    for (const [name, first] of Object.entries(sources[0].attributes)) { const all = new first.array.constructor(total * first.itemSize); let at = 0; for (const g of sources) { all.set(g.attributes[name].array, at); at += g.attributes[name].array.length; } out.setAttribute(name, new T.BufferAttribute(all, first.itemSize, first.normalized)); }
    let at = 0, base = 0; for (const g of sources) { for (const i of g.index.array) index[at++] = i + base; base += g.attributes.position.count; }
    out.setIndex(new T.BufferAttribute(index, 1)); const mesh = new T.Mesh(out, material); mesh.castShadow = mesh.receiveShadow = true; for (const o of meshes) o.removeFromParent(); group.add(mesh);
  }
  for (const child of [...group.children]) if (child.isGroup && !child.children.length) child.removeFromParent();
  return group;
}

export function instanced(geometry, material, matrices, { cast = true, receive = true } = {}) {
  const mesh = new T.InstancedMesh(geometry, material, matrices.length);
  matrices.forEach((m, i) => mesh.setMatrixAt(i, m));
  mesh.castShadow = cast; mesh.receiveShadow = receive;
  mesh.computeBoundingSphere();
  return mesh;
}
export function assetInstances(name, materials, matrices, options) {
  const group = new T.Group();
  for (const { material, geometry } of assetParts(name)) group.add(instanced(geometry, materials[material], matrices, options));
  return group;
}
export const matrix = (position, turn = new T.Quaternion(), scale = 1) => new T.Matrix4().compose(position, turn, typeof scale === 'number' ? new T.Vector3(scale, scale, scale) : scale);

const UP = new T.Vector3(0, 1, 0), span = new T.Vector3(), middle = new T.Vector3(), turn = new T.Quaternion(), size = new T.Vector3();
// Matriks untuk bentuk setinggi 1 pada sumbu Y supaya merentang dari a ke b.
export function between(out, a, b, rx, rz = rx) {
  span.subVectors(b, a);
  const length = span.length() || 1e-5;
  turn.setFromUnitVectors(UP, span.multiplyScalar(1 / length));
  return out.compose(middle.addVectors(a, b).multiplyScalar(0.5), turn, size.set(rx, length, rz));
}
