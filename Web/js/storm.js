// Petir, garis angin, daun beterbangan, percik hujan di tanah, dan penanda bahaya yang akan jatuh.
import * as T from 'three';
import { core, K, Event, Falling } from './core.js';
import { at, between, yawTurn, clamp, mix, smooth } from './kit.js';

const RADIUS = { [Falling.Lightning]: 4.5, [Falling.Coconut]: 1.6 }, WARNING = { [Falling.Lightning]: 3.2, [Falling.Coconut]: 2.2 };

export function buildStorm(scene, textures, burst, stoneMaterial) {
  const none = new T.Matrix4().makeScale(0, 0, 0), m4 = new T.Matrix4(), spot = new T.Vector3(), one = new T.Vector3(1, 1, 1), size = new T.Vector3(), flat = new T.Quaternion();
  const hide = (mesh) => { for (let i = 0; i < mesh.count; i++) mesh.setMatrixAt(i, none); mesh.instanceMatrix.needsUpdate = true; };

  // ---- Petir: batang bercabang yang tampak sekejap, dan satu cahaya langit per sambaran.
  const SEGMENTS = 40, rod = new T.CylinderGeometry(1, 1, 1, 6, 1, true), glowing = (color, opacity) => new T.MeshBasicMaterial({ color, transparent: true, opacity, fog: false, depthWrite: false, toneMapped: false, blending: T.AdditiveBlending });
  const boltMaterial = glowing(0xffffff, 1), haloMaterial = glowing(0x5f86ff, 0.3), bolt = new T.InstancedMesh(rod, boltMaterial, SEGMENTS), halo = new T.InstancedMesh(rod, haloMaterial, SEGMENTS);
  const burn = new T.Sprite(new T.SpriteMaterial({ map: textures.puff, color: 0xaec4ff, transparent: true, fog: false, depthTest: false, depthWrite: false, toneMapped: false, blending: T.AdditiveBlending }));
  for (const mesh of [bolt, halo]) { mesh.frustumCulled = false; mesh.renderOrder = 8; } halo.instanceMatrix = new T.InstancedBufferAttribute(new Float32Array(SEGMENTS * 16), 16);
  const shine = new T.Group(); shine.add(halo, bolt, burn); shine.visible = false; scene.add(shine);
  let boltLeft = 0, flash = 0, flashAt = -9, nextFar = 4;
  function strike(x, y, z, now, { height = 42, width = 0.11, bright = 1 } = {}) {
    hide(bolt); hide(halo); let n = 0; burn.position.set(x, z + height * 0.02, y); burn.scale.setScalar(height * 0.13);
    const piece = (a, b, r) => { if (n >= SEGMENTS) return; bolt.setMatrixAt(n, between(m4, a, b, r)); halo.setMatrixAt(n++, between(m4, a, b, r * 3.6)); };
    const from = new T.Vector3(x + (Math.random() - 0.5) * height * 0.35, z + height, y + (Math.random() - 0.5) * height * 0.35), foot = new T.Vector3(x, z, y), last = from.clone(), next = new T.Vector3();
    const branch = (start, reach) => { const a = start.clone(), b = a.clone(), way = Math.random() * 6.28; for (let k = 0; k < 4; k++) { b.set(a.x + Math.cos(way) * reach * (0.6 + Math.random() * 0.8), a.y - reach * (0.5 + Math.random()), a.z + Math.sin(way) * reach * (0.6 + Math.random() * 0.8)); piece(a, b, width * 0.42 * (1 - k * 0.2)); a.copy(b); } };
    for (let i = 1; i <= 15; i++) {
      const t = i / 15, loose = height * 0.045 * (1 - t); next.lerpVectors(from, foot, t); if (i < 15) { next.x += (Math.random() - 0.5) * 2 * loose + (Math.random() - 0.5); next.z += (Math.random() - 0.5) * 2 * loose + (Math.random() - 0.5); }
      piece(last, next, width * mix(0.7, 1, t)); if (i % 3 === 1 && i < 13) branch(next, height * 0.05); last.copy(next);
    }
    bolt.instanceMatrix.needsUpdate = halo.instanceMatrix.needsUpdate = true; boltLeft = 0.38; shine.visible = true;
    // Paling cepat satu kilatan per 1,2 detik, dan setiap kilatan hanya sekali terang lalu meredup.
    if (now - flashAt > 1.2 || now < flashAt) { flashAt = now; flash = bright; }
  }

  // ---- Penanda bahaya: lingkaran yang mengikuti permukaan tanah, dengan gelang dalam yang melebar sampai waktunya habis.
  const RINGS = 12, AROUND = 44, spots = (RINGS + 1) * AROUND, disc = new T.BufferGeometry(), places = new Float32Array(spots * 3), tones = new Float32Array(spots * 4), faces = [];
  for (let r = 0; r < RINGS; r++) for (let a = 0; a < AROUND; a++) { const b = (a + 1) % AROUND, p = r * AROUND; faces.push(p + a, p + b, p + AROUND + b, p + a, p + AROUND + b, p + AROUND + a); }
  disc.setAttribute('position', new T.BufferAttribute(places, 3).setUsage(T.DynamicDrawUsage)); disc.setAttribute('color', new T.BufferAttribute(tones, 4).setUsage(T.DynamicDrawUsage)); disc.setIndex(faces);
  const mark = new T.Mesh(disc, new T.MeshBasicMaterial({ vertexColors: true, transparent: true, depthWrite: false, side: T.DoubleSide, forceSinglePass: true, fog: false, toneMapped: false })); mark.frustumCulled = false; mark.renderOrder = 7; mark.visible = false; scene.add(mark);
  const tone = new T.Color(), alarm = new T.Color(); let markX = NaN, markY = NaN;
  const nut = new T.Mesh(new T.IcosahedronGeometry(0.17, 2), new T.MeshStandardMaterial({ color: 0x5b6b25, roughness: 0.8 })); nut.scale.set(1, 1.2, 1); nut.castShadow = true; nut.visible = false; scene.add(nut);
  function hazard(S, now, colorSafe, calm) {
    const kind = S[K.Fall]; mark.visible = kind >= 0; nut.visible = false; if (!mark.visible) return;
    const x = S[K.FallPos], y = S[K.FallPos + 1], left = S[K.FallLeft], reach = RADIUS[kind], late = clamp(1 - left / WARNING[kind], 0, 1);
    if (Math.abs(x - markX) > 0.05 || Math.abs(y - markY) > 0.05 || Number.isNaN(markX)) { markX = x; markY = y; for (let r = 0; r <= RINGS; r++) for (let a = 0; a < AROUND; a++) { const d = (r / RINGS) * reach, w = (a / AROUND) * 6.2832, px = x + Math.cos(w) * d, py = y + Math.sin(w) * d; const k = (r * AROUND + a) * 3; places[k] = px; places[k + 1] = core.height(px, py) + 0.1; places[k + 2] = py; } disc.attributes.position.needsUpdate = true; }
    tone.set(colorSafe ? 0xffd34d : 0xf7bd3e).lerp(alarm.set(colorSafe ? 0xff8f1f : 0xff5a45), smooth(0.35, 0.9, late)); const beat = calm ? 1 : 0.82 + 0.18 * Math.sin(now * (6 + 10 * late));
    for (let r = 0; r <= RINGS; r++) { const d = r / RINGS, alpha = d > 0.9 ? 0.95 * beat : Math.abs(d - late) < 0.07 ? 0.85 : d < late ? 0.3 : 0.13; for (let a = 0; a < AROUND; a++) { const k = (r * AROUND + a) * 4; tones[k] = tone.r; tones[k + 1] = tone.g; tones[k + 2] = tone.b; tones[k + 3] = alpha; } }
    disc.attributes.color.needsUpdate = true;
    // Kelapa terlihat jatuh dari setinggi pohonnya, tepat sampai saat hitungannya habis.
    nut.visible = kind === Falling.Coconut && left < 1.25; if (nut.visible) { nut.position.copy(at(x, y, S[K.FallPos + 2] + 0.15 + 4.9 * left * left)); nut.rotation.x = now * 5; }
  }

  // ---- Batu menggelinding dan jalur yang akan dilewatinya.
  const stone = new T.IcosahedronGeometry(0.68, 2), p = stone.attributes.position; for (let i = 0; i < p.count; i++) { const k = 1 + 0.13 * Math.sin(p.getX(i) * 9 + 1) * Math.sin(p.getY(i) * 8) + 0.07 * Math.sin(p.getZ(i) * 17); p.setXYZ(i, p.getX(i) * k, p.getY(i) * k, p.getZ(i) * k); } stone.computeVertexNormals();
  const boulder = new T.Mesh(stone, stoneMaterial); boulder.castShadow = boulder.receiveShadow = true; boulder.visible = false; scene.add(boulder);
  const arrow = new T.ShapeGeometry(new T.Shape([[0.7, 0], [-0.1, 1.1], [-0.65, 1.1], [0.12, 0], [-0.65, -1.1], [-0.1, -1.1]].map(([a, b]) => new T.Vector2(a, b)))).rotateX(-Math.PI / 2), LANE = 7;
  const lane = new T.InstancedMesh(arrow, new T.MeshBasicMaterial({ color: 0xf7bd3e, transparent: true, opacity: 0.85, side: T.DoubleSide, forceSinglePass: true, depthWrite: false, fog: false, toneMapped: false }), LANE); lane.frustumCulled = false; lane.renderOrder = 7; lane.visible = false; scene.add(lane);
  let rolled = 0, lastX = 0, dusty = 0;
  function roll(S, now, dt, colorSafe) {
    const rolling = S[K.Event] === Event.Boulder, x = S[K.CartX]; boulder.visible = rolling && x > 0; lane.visible = rolling && (!S[K.Started] || x > 0);
    const hx = S[K.Pos], downhill = core.elevation(hx + 0.5) >= core.elevation(hx - 0.5) ? -1 : 1;
    if (boulder.visible) {
      const y = core.path(x) + S[K.CartSide] * 2.7; if (Math.abs(x - lastX) < 3) rolled += (x - lastX) / 0.68; lastX = x;
      boulder.position.copy(at(x, y, core.height(x, y) + 0.62 + 0.06 * Math.abs(Math.sin(now * 13)))); boulder.rotation.set(0.2 * Math.sin(rolled * 0.5), 0, -rolled);
      dusty -= dt; if (dusty <= 0) { dusty = 0.09; burst('dust', x, y, core.height(x, y) + 0.1, 2, 0.9, 0.16); }
    }
    if (lane.visible) { lane.material.color.set(colorSafe ? 0xff8f1f : 0xff6b57); for (let i = 0; i < LANE; i++) { const lx = hx - downhill * (4 + i * 2.4 - ((now * 3) % 2.4)), ly = core.path(lx) + S[K.Side] * 2.7; lane.setMatrixAt(i, m4.compose(at(lx, ly, core.height(lx, ly) + 0.16), yawTurn((downhill < 0 ? Math.PI : 0) + Math.atan2(core.path(lx + 0.5) - core.path(lx - 0.5), 1)), one)); } lane.instanceMatrix.needsUpdate = true; }
  }

  // ---- Garis angin dan daun
  const STREAKS = 46, lines = new Float32Array(STREAKS * 6), drift = Array.from({ length: STREAKS }, () => [Math.random() * 34 - 17, Math.random() * 8 - 4, Math.random() * 34 - 17, 0.7 + Math.random() * 0.6]);
  const streaks = new T.LineSegments(new T.BufferGeometry(), new T.LineBasicMaterial({ color: 0xffffff, transparent: true, opacity: 0, fog: false, depthWrite: false })); streaks.geometry.setAttribute('position', new T.BufferAttribute(lines, 3).setUsage(T.DynamicDrawUsage)); streaks.frustumCulled = false; streaks.visible = false; scene.add(streaks);
  const LEAVES = 34, leaves = new T.InstancedMesh(new T.PlaneGeometry(0.2, 0.1), new T.MeshLambertMaterial({ color: 0x8f9a3a, side: T.DoubleSide }), LEAVES), blown = Array.from({ length: LEAVES }, () => [Math.random() * 30 - 15, Math.random() * 6 - 3, Math.random() * 30 - 15, Math.random() * 6]), tilt = new T.Euler();
  leaves.frustumCulled = false; leaves.visible = false; scene.add(leaves);
  function blow(dt, now, camera, force) {
    const gale = Math.min(1, Math.abs(force)), way = Math.sign(force) || 1, speed = way * (5 + 17 * gale); streaks.visible = gale > 0.18; leaves.visible = gale > 0.25;
    if (streaks.visible) {
      streaks.material.opacity = 0.34 * smooth(0.18, 0.7, gale);
      drift.forEach((d, i) => { d[2] += speed * d[3] * dt; if (Math.abs(d[2]) > 17) { d[2] = -Math.sign(speed) * 17; d[0] = Math.random() * 34 - 17; d[1] = Math.random() * 8 - 4.5; } const x = camera.position.x + d[0], y = camera.position.y + d[1] + 0.14 * Math.sin(now * 3 + i), z = camera.position.z + d[2]; const k = i * 6; lines[k] = x; lines[k + 1] = y; lines[k + 2] = z; lines[k + 3] = x + 0.1; lines[k + 4] = y + 0.05 * Math.sin(i); lines[k + 5] = z - speed * 0.1; });
      streaks.geometry.attributes.position.needsUpdate = true;
    }
    if (leaves.visible) {
      blown.forEach((d, i) => { d[2] += speed * 0.62 * dt; d[1] -= 0.35 * dt; if (Math.abs(d[2]) > 15 || d[1] < -5) { d[2] = -Math.sign(speed) * (8 + Math.random() * 7); d[0] = Math.random() * 30 - 15; d[1] = Math.random() * 6 - 2; } tilt.set(now * 4 + d[3], now * 3 + d[3] * 2, now * 5); leaves.setMatrixAt(i, m4.compose(spot.set(camera.position.x + d[0], camera.position.y + d[1] + 0.5 * Math.sin(now * 2.4 + d[3]), camera.position.z + d[2]), flat.setFromEuler(tilt), one)); }); flat.identity();
      leaves.instanceMatrix.needsUpdate = true;
    }
  }

  // ---- Percik hujan di tanah
  const DROPS = 64, rings = new T.InstancedMesh(new T.RingGeometry(0.55, 0.8, 14).rotateX(-Math.PI / 2), new T.MeshBasicMaterial({ color: 0xdfe9ea, transparent: true, opacity: 0.4, depthWrite: false }), DROPS), wet = Array.from({ length: DROPS }, () => ({ age: Math.random(), x: 0, y: 0, z: -99 })); rings.frustumCulled = false; rings.visible = false; scene.add(rings);
  function splash(dt, focus, rain) {
    const active = Math.round(DROPS * rain); rings.visible = active > 3; if (!rings.visible) return; rings.count = active;
    for (let i = 0; i < active; i++) { const d = wet[i]; d.age += dt * 3.2; if (d.age > 1) { d.age = Math.random() * 0.3; d.x = focus.x + (Math.random() * 2 - 1) * 13; d.y = focus.z + (Math.random() * 2 - 1) * 10; const s = core.probe(d.x, d.y); d.z = s.height + s.water + 0.03; } const r = 0.05 + 0.2 * d.age; rings.setMatrixAt(i, m4.compose(spot.set(d.x, d.z, d.y), flat, size.set(r, 1, r))); }
    rings.instanceMatrix.needsUpdate = true;
  }

  return {
    strike,
    get flash() { return flash; },
    reset() { boltLeft = flash = 0; nextFar = 4; shine.visible = mark.visible = nut.visible = boulder.visible = lane.visible = false; markX = NaN; },
    // stormy: badai petir sedang berlangsung. onFar(jarak) dipanggil saat petir jauh menyambar.
    update(S, now, dt, camera, focus, { rain, force, stormy, colorSafe, calm, onFar }) {
      flash = Math.max(0, flash - dt * 3.4 * Math.max(0.2, flash)); if (boltLeft > 0) { boltLeft -= dt; const glow = clamp(boltLeft / 0.24, 0, 1); boltMaterial.opacity = glow; haloMaterial.opacity = 0.3 * glow; burn.material.opacity = 0.6 * glow; shine.visible = boltLeft > 0; }
      if (stormy) { nextFar -= dt; if (nextFar <= 0 && S[K.Fall] !== Falling.Lightning) { nextFar = 6 + Math.random() * 6; const a = Math.random() * 6.28, far = 130 + Math.random() * 110; strike(camera.position.x + Math.cos(a) * far, camera.position.z + Math.sin(a) * far, -4, now, { height: 105, width: 0.42, bright: 0.45 }); onFar(far, camera.position.x + Math.cos(a) * 40, camera.position.z + Math.sin(a) * 40); } } else nextFar = Math.max(nextFar, 2.5);
      hazard(S, now, colorSafe, calm); roll(S, now, dt, colorSafe); blow(dt, now, camera, force); splash(dt, focus, rain);
    },
  };
}
