// Alat bersama untuk membangun gambar: konversi sumbu, material, dan aset hasil Tools/Blender.
import * as T from 'three';
import packed from './assets.js';

// Simulasi memakai X depan, Y kanan, Z atas (kidal). three.js memakai X, Y atas, Z. Dua sumbu ditukar.
export const at = (x, y, z) => new T.Vector3(x, z, y);
export const setTurn = (q, w, x, y, z) => q.set(-x, -z, -y, w);
export const yawTurn = (yaw) => new T.Quaternion().setFromAxisAngle(new T.Vector3(0, 1, 0), -yaw);
export const smooth = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
export const mix = (a, b, t) => a + (b - a) * t;
export const clamp = (x, a, b) => Math.min(b, Math.max(a, x));
export const linear = (r, g, b) => new T.Color().setRGB(r, g, b, T.LinearSRGBColorSpace);

export const LOOKS = {
  M_KayuTua: [0x63452f, 0.8, 0, 'woodOld'], M_KayuPapan: [0xa98560, 0.78, 0, 'wood'], M_Bambu: [0xcdbd78, 0.5, 0, 'bamboo'], M_Rumbia: [0x9c8867, 0.96, 0, 'thatch'],
  M_TanahLiat: [0xb0623c, 0.82, 0, 'ground'], M_Logam: [0xb4b6b8, 0.42, 0.55, null], M_Kain: [0xa81a2c, 0.9, 0, null], M_Daun: [0x5f9a37, 0.62, 0, 'leaf'],
  M_BatangKelapa: [0x7d6a55, 0.92, 0, 'stone'], M_Batu: [0x7b7c77, 0.88, 0, 'stone'], M_Bulu: [0xb8662a, 0.85, 0, null], M_BuluBebek: [0xe0d4b8, 0.85, 0, null],
  M_Paruh: [0xdb8d1f, 0.55, 0, null], M_KulitKerbau: [0x3a3435, 0.68, 0, 'leaf'],
};
const REPEAT = { woodOld: [1.6, 0.6], wood: [1.6, 0.6], bamboo: [2, 0.7], thatch: [0.9, 0.9], stone: [1.2, 1.2], leaf: [2, 2], ground: [0.8, 0.8] };

export function makeMaterials(textures) {
  const out = {};
  for (const [name, [color, roughness, metalness, map]] of Object.entries(LOOKS)) {
    const material = new T.MeshStandardMaterial({ color, roughness, metalness, vertexColors: true });
    if (map) { material.map = textures[map].clone(); material.map.repeat.set(...REPEAT[map]); }
    if (name === 'M_Daun') material.side = T.DoubleSide;
    out[name] = material;
  }
  return out;
}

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
  const positions = [], normals = [], colors = [], index = [];
  for (const [shape, color, place] of parts) {
    const g = shape.clone(); if (place) g.applyMatrix4(place);
    const start = positions.length / 3, { position, normal, color: shade } = g.attributes;
    for (let i = 0; i < position.count; i++) { const k = shade ? shade.getX(i) : 1; positions.push(position.getX(i), position.getY(i), position.getZ(i)); normals.push(normal.getX(i), normal.getY(i), normal.getZ(i)); colors.push(color.r * k, color.g * k, color.b * k); }
    for (let i = 0; i < (g.index?.count ?? position.count); i++) index.push(start + (g.index ? g.index.getX(i) : i));
    g.dispose();
  }
  const out = new T.BufferGeometry();
  for (const [name, values] of Object.entries({ position: positions, normal: normals, color: colors })) out.setAttribute(name, new T.Float32BufferAttribute(values, 3));
  return out.setIndex(index);
}

export function assetObject(name, materials) {
  const group = new T.Group();
  for (const { material, geometry } of assetParts(name)) { const mesh = new T.Mesh(geometry, materials[material]); mesh.castShadow = mesh.receiveShadow = true; group.add(mesh); }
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
