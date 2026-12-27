// Tokoh: posenya dihitung BodySolver di PRSimCore, di sini hanya dibalut bentuk, warna, dan mimik.
import * as T from 'three';
import { BODIES, BODY_SIZE, BODY_COUNT, MAX_PLAYERS } from './core.js';
import { linear, between } from './kit.js';

const SHIRTS = [[0.55, 0.12, 0.08], [0.1, 0.35, 0.3], [0.7, 0.48, 0.1], [0.16, 0.2, 0.45], [0.35, 0.1, 0.32], [0.65, 0.62, 0.55], [0.12, 0.12, 0.14], [0.2, 0.42, 0.12]];
const SARONGS = [[0.2, 0.16, 0.42], [0.62, 0.1, 0.16], [0.12, 0.34, 0.2], [0.66, 0.42, 0.1], [0.12, 0.36, 0.44], [0.62, 0.08, 0.26], [0.55, 0.48, 0.2], [0.42, 0.14, 0.32]];
const HEADWEAR = ['songkok', 'caping', 'songkok', 'bun', 'caping', 'bun', 'songkok', 'caping'];
export const swatch = (i) => [linear(...SHIRTS[i % 8]).getStyle(), linear(...SARONGS[i % 8]).getStyle()];

const LIMBS = 9, BALLS = 13; // bagian per tokoh
const Where = { Pelvis: 0, Chest: 1, Neck: 2, Head: 3, Shoulder: 4, Elbow: 6, Hand: 8, Hip: 10, Knee: 12, Foot: 14 };

export function buildFigures(scene, textures) {
  const profile = (points, segments = 12) => new T.LatheGeometry(points.map(([r, y]) => new T.Vector2(r, y)), segments);
  const soft = (map = null) => new T.MeshStandardMaterial({ color: 0xffffff, roughness: 0.82, map });
  const limbShape = profile([[0, -0.53], [0.7, -0.51], [1, -0.46], [1.02, -0.1], [0.92, 0.25], [0.8, 0.46], [0.55, 0.52], [0, 0.535]], 10);
  const torsoShape = profile([[0, -0.5], [0.92, -0.48], [0.95, -0.25], [0.9, 0], [1, 0.22], [1.02, 0.34], [0.8, 0.45], [0.4, 0.5], [0, 0.51]], 14);
  const skirtShape = profile([[0.72, 0.5], [0.86, 0.36], [0.98, 0.1], [1.05, -0.25], [1.1, -0.5], [0.98, -0.5]], 18);
  const uv = skirtShape.attributes.uv; for (let i = 0; i < uv.count; i++) uv.setXY(i, uv.getX(i) * 5, uv.getY(i) * 2.2);
  const capingShape = profile([[1, -0.5], [1.02, -0.44], [0.55, 0.05], [0.12, 0.48], [0, 0.5]], 20), songkokShape = profile([[1, -0.5], [1.02, 0.4], [0.92, 0.5], [0, 0.5]], 16);
  const make = (geometry, material, per) => { const m = new T.InstancedMesh(geometry, material, BODY_COUNT * per); m.castShadow = m.receiveShadow = true; m.frustumCulled = false; m.instanceMatrix.setUsage(T.DynamicDrawUsage); scene.add(m); return m; };
  const skirtMaterial = soft(textures.plaid); skirtMaterial.side = T.DoubleSide;
  const limbs = make(limbShape, soft(), LIMBS), torsos = make(torsoShape, soft(), 1), skirts = make(skirtShape, skirtMaterial, 1);
  const heads = make(new T.SphereGeometry(1, 20, 14), soft(), 2), balls = make(new T.SphereGeometry(1, 10, 8), soft(), BALLS), brows = make(new T.BoxGeometry(1, 1, 1), soft(), 2);
  const capings = make(capingShape, soft(textures.thatch), 1), songkoks = make(songkokShape, soft(), 1);
  const all = [limbs, torsos, skirts, heads, balls, brows, capings, songkoks], hidden = new T.Matrix4().makeScale(0, 0, 0);

  const wears = [];
  const dress = (body, shirt, sarong, skin, wear, hair) => {
    wears[body] = wear;
    const paint = (mesh, i, color) => mesh.setColorAt(i, color), b = body * BALLS, white = linear(0.85, 0.84, 0.8), dark = linear(0.02, 0.015, 0.012);
    for (let i = 0; i < LIMBS; i++) paint(limbs, body * LIMBS + i, i < 2 ? shirt : skin);
    paint(torsos, body, shirt); paint(skirts, body, sarong);
    paint(heads, body * 2, skin); paint(heads, body * 2 + 1, hair);
    [skin, skin, skin, skin, white, white, dark, dark, skin, skin, skin, hair, linear(0.16, 0.03, 0.025)].forEach((c, i) => paint(balls, b + i, c));
    paint(brows, body * 2, hair.clone().multiplyScalar(0.8)); paint(brows, body * 2 + 1, hair.clone().multiplyScalar(0.8));
    paint(capings, body, linear(0.8, 0.62, 0.32)); paint(songkoks, body, linear(0.02, 0.02, 0.028));
  };
  const tone = (i) => linear(0.42, 0.235, 0.13).multiplyScalar(0.8 + 0.09 * (i % 5)), black = linear(0.018, 0.013, 0.012);
  const wearLook = (body, look) => dress(body, linear(...SHIRTS[look % 8]), linear(...SARONGS[look % 8]), tone(look), HEADWEAR[look % 8], black);
  for (let i = 0; i < MAX_PLAYERS; i++) wearLook(i, i);
  dress(MAX_PLAYERS, linear(0.5, 0.1, 0.24), linear(0.42, 0.26, 0.08), tone(2), 'bun', linear(0.5, 0.5, 0.51));
  for (let i = 0; i < 8; i++) wearLook(MAX_PLAYERS + 1 + i, i + 3);

  const joints = Array.from({ length: 16 }, () => new T.Vector3()), m = new T.Matrix4(), a = new T.Vector3(), b = new T.Vector3(), up = new T.Vector3(), face = new T.Vector3(), side = new T.Vector3(), forward = new T.Vector3(), axis = new T.Vector3(), across = new T.Vector3(), eye = new T.Vector3(), scaled = new T.Matrix4();
  // Basis: depan = X, atas = Y, kanan = Z.
  const place = (mesh, i, position, x, y, z, sx, sy, sz) => { m.makeBasis(x, y, z).multiply(scaled.makeScale(sx, sy, sz)).setPosition(position); mesh.setMatrixAt(i, m); };
  const along = (mesh, i, from, to, rx, rz) => {
    axis.subVectors(to, from); const length = axis.length() || 1e-4; axis.multiplyScalar(1 / length);
    across.crossVectors(forward, axis); if (across.lengthSq() < 1e-4) across.set(0, 0, 1); across.normalize();
    place(mesh, i, a.addVectors(from, to).multiplyScalar(0.5), b.crossVectors(axis, across).normalize(), axis, across, rx, length, rz);
  };

  return {
    // looks[i] = tokoh untuk pemain i.
    setLooks(looks) { looks.forEach((look, i) => wearLook(i, look)); for (const mesh of all) if (mesh.instanceColor) mesh.instanceColor.needsUpdate = true; },
    head: (S, body, out) => { const o = BODIES + body * BODY_SIZE + 8 + 9; return out.set(S[o], S[o + 2], S[o + 1]); },
    update(S) {
      for (let body = 0; body < BODY_COUNT; body++) {
        const o = BODIES + body * BODY_SIZE;
        if (!S[o]) { for (let i = 0; i < LIMBS; i++) limbs.setMatrixAt(body * LIMBS + i, hidden); for (let i = 0; i < BALLS; i++) balls.setMatrixAt(body * BALLS + i, hidden); for (const mesh of [torsos, skirts, capings, songkoks]) mesh.setMatrixAt(body, hidden); for (const mesh of [heads, brows]) { mesh.setMatrixAt(body * 2, hidden); mesh.setMatrixAt(body * 2 + 1, hidden); } continue; }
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
        if (wear === 'bun') place(heads, body * 2 + 1, point(-0.018, 0, 0.022), face, up, side, 0.106, 0.12, 0.101); else place(heads, body * 2 + 1, point(-0.022, 0, 0.012), face, up, side, 0.096, 0.112, 0.097);
        for (let i = 0; i < 2; i++) {
          // Takut: mata membelalak dan alis naik. Menahan beban: mata menyipit dan alis turun ke tengah.
          const s = i === 0 ? -1 : 1, open = Math.max(0.006, 0.017 + 0.012 * fear - 0.009 * effort);
          place(balls, n + 4 + i, point(0.085, s * 0.038, 0.018), face, up, side, 0.014, open, 0.02);
          place(balls, n + 6 + i, point(0.0965, s * 0.037, 0.017), face, up, side, 0.006, Math.min(open, 0.0105 - 0.003 * fear), 0.0095);
          place(balls, n + 8 + i, point(0, s * 0.092, 0.0), face, up, side, 0.02, 0.03, 0.012);
          const tilt = s * (0.24 * fear - 0.35 * effort), c = Math.cos(tilt), sn = Math.sin(tilt);
          place(brows, body * 2 + i, point(0.094, s * 0.038, 0.047 + 0.016 * fear - 0.009 * effort), face, a.copy(up).multiplyScalar(c).addScaledVector(side, sn), b.copy(side).multiplyScalar(c).addScaledVector(up, -sn), 0.012, 0.01, 0.042);
        }
        place(balls, n + 10, point(0.106, 0, -0.012), face, up, side, 0.019, 0.02, 0.015);
        if (wear === 'bun') place(balls, n + 11, point(-0.115, 0, 0.055), face, up, side, 0.045, 0.045, 0.05); else balls.setMatrixAt(n + 11, hidden);
        place(balls, n + 12, point(0.092, 0, -0.054), face, up, side, 0.01, 0.006 + 0.022 * fear, 0.028 - 0.007 * fear + 0.006 * effort);
        if (wear === 'caping') place(capings, body, point(0, 0, 0.12), face, up, side, 0.25, 0.16, 0.25); else capings.setMatrixAt(body, hidden);
        if (wear === 'songkok') place(songkoks, body, point(-0.006, 0, 0.092), face, up, side, 0.104, 0.085, 0.099); else songkoks.setMatrixAt(body, hidden);
      }
      for (const mesh of all) mesh.instanceMatrix.needsUpdate = true;
    },
  };
}
