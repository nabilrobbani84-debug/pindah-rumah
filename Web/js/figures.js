// Tokoh: posenya dihitung BodySolver di PRSimCore, di sini hanya dibalut bentuk, warna, dan mimik.
import * as T from 'three';
import { BODIES, BODY_SIZE, BODY_COUNT, MAX_PLAYERS } from './core.js';
import { linear, between, merged, assetParts, LOOKS } from './kit.js';

const SHIRTS = [[0.55, 0.12, 0.08], [0.1, 0.35, 0.3], [0.7, 0.48, 0.1], [0.16, 0.2, 0.45], [0.35, 0.1, 0.32], [0.65, 0.62, 0.55], [0.12, 0.12, 0.14], [0.2, 0.42, 0.12],
  [0.72, 0.3, 0.42], [0.62, 0.66, 0.7], [0.85, 0.3, 0.08], [0.8, 0.77, 0.66]]; // delapan tokoh awal, lalu empat yang terbuka lewat tingkat
const SARONGS = [[0.2, 0.16, 0.42], [0.62, 0.1, 0.16], [0.12, 0.34, 0.2], [0.66, 0.42, 0.1], [0.12, 0.36, 0.44], [0.62, 0.08, 0.26], [0.55, 0.48, 0.2], [0.42, 0.14, 0.32],
  [0.08, 0.3, 0.24], [0.1, 0.16, 0.4], [0.5, 0.36, 0.05], [0.36, 0.05, 0.07]];
const HEADWEAR = ['songkok', 'caping', 'songkok', '', 'caping', '', 'songkok', 'caping', 'kerudung', 'passapu', '', 'recca'], BUNS = [3, 5, 10], FLOWER = 10, SLEEPY = 9, ELDER = 11;
// Isi lemari menurut urutan di PRProgress.cpp. Urutan 0 berarti memakai milik tokohnya sendiri.
const WEAR_SARONGS = [null, [0.3, 0.05, 0.42], [0.05, 0.27, 0.6], [0.8, 0.46, 0.03], [0.07, 0.07, 0.08], [0.01, 0.46, 0.32]], WEAR_HATS = ['', 'daun', 'passapu', 'recca', 'wajan', 'ayam'];
export const swatch = (i) => [linear(...SHIRTS[i % SHIRTS.length]).getStyle(), linear(...SARONGS[i % SARONGS.length]).getStyle()];

const LIMBS = 9, BALLS = 15; // bagian per tokoh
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

// count = banyaknya tokoh; peraga di lemari hanya memakai satu.
export function buildFigures(scene, textures, count = BODY_COUNT) {
  const profile = (points, segments = 12) => new T.LatheGeometry(points.map(([r, y]) => new T.Vector2(r, y)), segments);
  const soft = (map = null) => new T.MeshStandardMaterial({ color: 0xffffff, roughness: 0.82, map });
  const limbShape = profile([[0, -0.53], [0.7, -0.51], [1, -0.46], [1.02, -0.1], [0.92, 0.25], [0.8, 0.46], [0.55, 0.52], [0, 0.535]], 10);
  const torsoShape = profile([[0, -0.5], [0.92, -0.48], [0.95, -0.25], [0.9, 0], [1, 0.22], [1.02, 0.34], [0.8, 0.45], [0.4, 0.5], [0, 0.51]], 14);
  const skirtShape = profile([[0.72, 0.5], [0.86, 0.36], [0.98, 0.1], [1.05, -0.25], [1.1, -0.5], [0.98, -0.5]], 18);
  const uv = skirtShape.attributes.uv; for (let i = 0; i < uv.count; i++) uv.setXY(i, uv.getX(i) * 5, uv.getY(i) * 2.2);
  const make = (geometry, material, per) => { const m = new T.InstancedMesh(geometry, material, count * per); m.castShadow = m.receiveShadow = true; m.frustumCulled = false; m.instanceMatrix.setUsage(T.DynamicDrawUsage); scene.add(m); return m; };
  const skirtMaterial = soft(textures.plaid); skirtMaterial.side = T.DoubleSide;
  const limbs = make(limbShape, soft(), LIMBS), torsos = make(torsoShape, soft(), 1), skirts = make(skirtShape, skirtMaterial, 1);
  const heads = make(new T.SphereGeometry(1, 20, 14), soft(), 2), balls = make(new T.SphereGeometry(1, 10, 8), soft(), BALLS), brows = make(new T.BoxGeometry(1, 1, 1), soft(), 2);
  const hats = Object.fromEntries(Object.entries(hatShapes(profile)).map(([name, shape]) => { const material = soft(name === 'caping' ? textures.thatch : null); material.vertexColors = !!shape.attributes.color; if (name === 'kerudung' || name === 'daun') material.side = T.DoubleSide; if (name === 'wajan') { material.roughness = 0.45; material.metalness = 0.4; } return [name, make(shape, material, 1)]; }));
  const all = [limbs, torsos, skirts, heads, balls, brows, ...Object.values(hats)], hidden = new T.Matrix4().makeScale(0, 0, 0);

  const wears = [];
  // hat = kunci HATS atau kosong; bun = rambut disanggul.
  const dress = (body, { shirt, sarong, skin, hat = '', hair, bun = false, flower = false, beard = false, sleepy = false }) => {
    wears[body] = { hat, bun, flower, beard, sleepy };
    const paint = (mesh, i, color) => mesh.setColorAt(i, color), b = body * BALLS, white = linear(0.85, 0.84, 0.8), dark = linear(0.02, 0.015, 0.012);
    for (let i = 0; i < LIMBS; i++) paint(limbs, body * LIMBS + i, i < 2 ? shirt : skin);
    paint(torsos, body, shirt); paint(skirts, body, sarong);
    paint(heads, body * 2, skin); paint(heads, body * 2 + 1, hair);
    [skin, skin, skin, skin, white, white, dark, dark, skin, skin, skin, hair, linear(0.16, 0.03, 0.025), hair, linear(0.9, 0.55, 0.05)].forEach((c, i) => paint(balls, b + i, c));
    paint(brows, body * 2, hair.clone().multiplyScalar(0.8)); paint(brows, body * 2 + 1, hair.clone().multiplyScalar(0.8));
    for (const [name, mesh] of Object.entries(hats)) paint(mesh, body, HAT_COLORS[name] ?? WHITE);
  };
  const HAT_COLORS = { caping: linear(0.8, 0.62, 0.32), songkok: linear(0.02, 0.02, 0.028), passapu: linear(0.5, 0.04, 0.05), kerudung: linear(0.62, 0.16, 0.3) }, WHITE = new T.Color(1, 1, 1), grey = linear(0.62, 0.62, 0.62);
  const tone = (i) => linear(0.42, 0.235, 0.13).multiplyScalar(0.8 + 0.09 * (i % 5)), black = linear(0.018, 0.013, 0.012);
  // wear = [sarung, tutup kepala] dari lemari.
  const wearLook = (body, look, [cloth = 0, hat = 0] = []) => dress(body, { shirt: linear(...SHIRTS[look]), sarong: linear(...(WEAR_SARONGS[cloth] ?? SARONGS[look])), skin: tone(look), hat: WEAR_HATS[hat] || HEADWEAR[look], hair: look === ELDER ? grey : black, bun: BUNS.includes(look), flower: look === FLOWER, beard: look === ELDER, sleepy: look === SLEEPY });
  for (let i = 0; i < Math.min(count, MAX_PLAYERS); i++) wearLook(i, i);
  if (count > MAX_PLAYERS) {
    dress(MAX_PLAYERS, { shirt: linear(0.5, 0.1, 0.24), sarong: linear(0.42, 0.26, 0.08), skin: tone(2), bun: true, hair: linear(0.5, 0.5, 0.51) }); // nenek
    for (let i = 0; i < 8; i++) wearLook(MAX_PLAYERS + 1 + i, (i + 3) % 8);
  }

  const joints = Array.from({ length: 16 }, () => new T.Vector3()), m = new T.Matrix4(), a = new T.Vector3(), b = new T.Vector3(), up = new T.Vector3(), face = new T.Vector3(), side = new T.Vector3(), forward = new T.Vector3(), axis = new T.Vector3(), across = new T.Vector3(), eye = new T.Vector3(), scaled = new T.Matrix4();
  // Basis: depan = X, atas = Y, kanan = Z.
  const place = (mesh, i, position, x, y, z, sx, sy, sz) => { m.makeBasis(x, y, z).multiply(scaled.makeScale(sx, sy, sz)).setPosition(position); mesh.setMatrixAt(i, m); };
  const along = (mesh, i, from, to, rx, rz) => {
    axis.subVectors(to, from); const length = axis.length() || 1e-4; axis.multiplyScalar(1 / length);
    across.crossVectors(forward, axis); if (across.lengthSq() < 1e-4) across.set(0, 0, 1); across.normalize();
    place(mesh, i, a.addVectors(from, to).multiplyScalar(0.5), b.crossVectors(axis, across).normalize(), axis, across, rx, length, rz);
  };

  return {
    // looks[i] = tokoh untuk pemain i, wear[i] = isi lemari yang dipakainya.
    setLooks(looks, wear = []) { looks.slice(0, count).forEach((look, i) => wearLook(i, look, wear[i])); for (const mesh of all) if (mesh.instanceColor) mesh.instanceColor.needsUpdate = true; for (const [name, mesh] of Object.entries(hats)) mesh.visible = wears.some((w) => w.hat === name); },
    head: (S, body, out) => { const o = BODIES + body * BODY_SIZE + 8 + 9; return out.set(S[o], S[o + 2], S[o + 1]); },
    update(S) {
      for (let body = 0; body < count; body++) {
        const o = BODIES + body * BODY_SIZE;
        if (!S[o]) { for (let i = 0; i < LIMBS; i++) limbs.setMatrixAt(body * LIMBS + i, hidden); for (let i = 0; i < BALLS; i++) balls.setMatrixAt(body * BALLS + i, hidden); for (const mesh of [torsos, skirts, ...Object.values(hats)]) mesh.setMatrixAt(body, hidden); for (const mesh of [heads, brows]) { mesh.setMatrixAt(body * 2, hidden); mesh.setMatrixAt(body * 2 + 1, hidden); } continue; }
        const yaw = S[o + 1], fear = S[o + 2], effort = S[o + 3];
        for (let i = 0; i < 16; i++) joints[i].set(S[o + 8 + i * 3], S[o + 10 + i * 3], S[o + 9 + i * 3]);
        const pelvis = joints[Where.Pelvis], chest = joints[Where.Chest], neck = joints[Where.Neck], head = joints[Where.Head];
        forward.set(Math.cos(yaw), 0, Math.sin(yaw));
        const l = body * LIMBS, n = body * BALLS;
        along(torsos, body, axis.lerpVectors(pelvis, chest, -0.12).clone(), eye.lerpVectors(chest, neck, 0.75).clone(), 0.125, 0.185);
        // Sarung mengikuti kedua lutut supaya tetap menutup paha saat melangkah, jongkok, dan duduk.
        const knees = a.addVectors(joints[Where.Knee], joints[Where.Knee + 1]).multiplyScalar(0.5).clone(), spread = joints[Where.Knee].distanceTo(joints[Where.Knee + 1]);
        const top = pelvis.clone().addScaledVector(b.subVectors(chest, pelvis).normalize(), 0.09), drop = knees.clone().sub(pelvis);
        along(skirts, body, knees.addScaledVector(drop, 0.42), top, 0.2, Math.max(0.2, 0.15 + spread * 0.42));
        between(m, neck, head, 0.05); limbs.setMatrixAt(l + 8, m);
        for (let i = 0; i < 2; i++) {
          const shoulder = joints[Where.Shoulder + i], elbow = joints[Where.Elbow + i], hand = joints[Where.Hand + i], hip = joints[Where.Hip + i], knee = joints[Where.Knee + i], foot = joints[Where.Foot + i];
          limbs.setMatrixAt(l + i, between(m, shoulder, elbow, 0.058)); limbs.setMatrixAt(l + 2 + i, between(m, elbow, hand, 0.042));
          limbs.setMatrixAt(l + 4 + i, between(m, hip, knee, 0.075)); limbs.setMatrixAt(l + 6 + i, between(m, knee, a.copy(foot).setY(foot.y + 0.05), 0.052));
          balls.setMatrixAt(n + i, m.makeScale(0.052, 0.052, 0.052).setPosition(hand));
          place(balls, n + 2 + i, a.copy(foot).addScaledVector(forward, 0.05).setY(foot.y + 0.04), forward, up.set(0, 1, 0), side.crossVectors(forward, up), 0.13, 0.045, 0.052);
        }
        up.subVectors(head, neck); if (up.lengthSq() < 1e-6) up.set(0, 1, 0); up.normalize();
        side.crossVectors(forward, up).normalize(); face.crossVectors(up, side).normalize();
        const point = (f, s, u) => eye.copy(head).addScaledVector(face, f).addScaledVector(side, s).addScaledVector(up, u), wear = wears[body];
        place(heads, body * 2, head, face, up, side, 0.103, 0.125, 0.093);
        if (wear.bun) place(heads, body * 2 + 1, point(-0.018, 0, 0.022), face, up, side, 0.106, 0.12, 0.101); else place(heads, body * 2 + 1, point(-0.022, 0, 0.012), face, up, side, 0.096, 0.112, 0.097);
        for (let i = 0; i < 2; i++) {
          // Takut: mata membelalak dan alis naik. Menahan beban: mata menyipit dan alis turun ke tengah.
          const s = i === 0 ? -1 : 1, open = Math.max(0.006, (0.017 + 0.012 * fear - 0.009 * effort) * (wear.sleepy ? 0.5 : 1));
          place(balls, n + 4 + i, point(0.085, s * 0.038, 0.018), face, up, side, 0.014, open, 0.02);
          place(balls, n + 6 + i, point(0.0965, s * 0.037, 0.017), face, up, side, 0.006, Math.min(open, 0.0105 - 0.003 * fear), 0.0095);
          place(balls, n + 8 + i, point(0, s * 0.092, 0.0), face, up, side, 0.02, 0.03, 0.012);
          const tilt = s * (0.24 * fear - 0.35 * effort), c = Math.cos(tilt), sn = Math.sin(tilt);
          place(brows, body * 2 + i, point(0.094, s * 0.038, 0.047 + 0.016 * fear - 0.009 * effort), face, a.copy(up).multiplyScalar(c).addScaledVector(side, sn), b.copy(side).multiplyScalar(c).addScaledVector(up, -sn), 0.012, 0.01, 0.042);
        }
        place(balls, n + 10, point(0.106, 0, -0.012), face, up, side, 0.019, 0.02, 0.015);
        if (wear.bun && wear.hat !== 'kerudung') place(balls, n + 11, point(-0.115, 0, 0.055), face, up, side, 0.045, 0.045, 0.05); else balls.setMatrixAt(n + 11, hidden);
        if (wear.beard) place(balls, n + 13, point(0.074, 0, -0.098), face, up, side, 0.036, 0.052, 0.05); else balls.setMatrixAt(n + 13, hidden);
        if (wear.flower) place(balls, n + 14, point(-0.09, 0.05, 0.1), face, up, side, 0.03, 0.03, 0.034); else balls.setMatrixAt(n + 14, hidden);
        place(balls, n + 12, point(0.092, 0, -0.054), face, up, side, 0.01, 0.006 + 0.022 * fear, 0.028 - 0.007 * fear + 0.006 * effort);
        for (const [name, mesh] of Object.entries(hats)) {
          if (wear.hat !== name) { mesh.setMatrixAt(body, hidden); continue; }
          const [sx, sy, sz, front, high] = HATS[name]; place(mesh, body, point(front, 0, high), face, up, side, sx, sy, sz);
        }
      }
      for (const mesh of all) mesh.instanceMatrix.needsUpdate = true;
    },
  };
}
