// Rumah yang dipindahkan: badan, atap, perabot, penanda pegangan, api, dan tampilan potongan untuk penjaga.
import * as T from 'three';
import { core, K, ITEMS, ITEM_SIZE, GRIPS, GRIP_SIZE, GRIP_COUNT, Mode } from './core.js';
import { at, setTurn, yawTurn, matrix, assetObject, assetParts, linear, between, clamp, twin, surface, metreUV, scaleUV, weld, instanced, HOME_LIGHTS } from './kit.js';

const FLOOR = -0.6, ITEM_ASSETS = ['SM_Lemari', 'SM_Kompor', 'SM_Meja', 'SM_Kursi', 'SM_Kursi', 'SM_AlatDapur', 'SM_Tempayan', 'SM_FotoKeluarga'];

// Warna atap menurut urutan di PRProgress.cpp. Urutan terakhir memakai corak sarung.
const ROOFS = [0xa08a66, 0xa8462a, 0x3b3634, 0x6b8f3a, 0xe0a92f, 0xe04f7c], PLAID_ROOF = 5;
export function roofMaterial(materials, textures) {
  const material = twin(materials.M_Rumbia), thatch = material.map, plaid = textures.plaid.clone(); plaid.repeat.set(0.45, 0.45);
  return { material, paint(index) { material.color.set(ROOFS[index] ?? ROOFS[0]); material.face = index === PLAID_ROOF ? plaid : null; material.map = material.face ?? thatch; } };
}

const CUT = ['M_KayuPapan', 'M_KayuTua', 'M_Bambu']; // dinding yang dipotong saat melihat ke dalam
export function buildHouse(scene, materials, textures, baker) {
  const root = new T.Group(), roof = new T.Group();
  scene.add(root);
  // Material tersendiri: warnanya menggelap saat rumah rusak, dan bagian atasnya bisa dipotong.
  const cut = new T.Plane(), wall = { ...materials };
  for (const name of CUT) wall[name] = twin(materials[name]);
  const cover = roofMaterial(materials, textures), wallClean = wall.M_KayuPapan.color.clone(), wallBroken = linear(0.1, 0.075, 0.06);
  // Badan dan atap berada dalam satu cangkang yang bisa miring saat rumah roboh.
  const shell = new T.Group(), frame = assetObject('SM_Rumah_Tiang', wall); shell.matrixAutoUpdate = false; shell.add(assetObject('SM_Rumah_Badan', wall), roof); root.add(frame, shell);
  const glowing = instanced(new T.PlaneGeometry(1, 1), materials.glow, HOME_LIGHTS.map(({ x, y, z, turn, wide, tall }) => matrix(at(x, y, z), yawTurn(turn), new T.Vector3(wide, tall, 1))), { cast: false, receive: false }); glowing.renderOrder = 2;
  roof.add(assetObject('SM_Rumah_Atap', { ...materials, M_Rumbia: cover.material }), assetObject('SM_Rumah_Ukiran', materials), glowing);

  const add = (parent, name, x, y, z, turn = 0, scale = null, set = wall) => { const o = assetObject(name, set); o.position.copy(at(x, y, z)); o.quaternion.copy(yawTurn(turn)); if (scale) o.scale.set(...scale); parent.add(o); return o; };
  for (const side of [-1, 1]) {
    for (const x of [-1.775, 1.775]) add(roof, 'SM_Jendela', x, side * 1.97, 0.04);
    add(roof, 'SM_Jendela', 0, side * 1.97, 0.04, 0, [1.278, 1, 1]);
  }
  add(roof, 'SM_Pintu', 2.48, 0.52, FLOOR, Math.PI / 2); weld(roof);
  // Tangga dilepas dan diikat mendatar di bawah lantai selama rumah berpindah.
  const stairs = add(root, 'SM_Tangga', -0.9, 0, 0);
  stairs.position.y = -1.42; stairs.rotation.set(0, 0, -Math.atan(0.78)); stairs.position.x = -0.9 - 0.45;
  const mat = new T.Mesh(metreUV(new T.BoxGeometry(1.15, 0.025, 1.15)), surface(baker, { color: 0xb03a56, roughness: 0.95, set: 'cloth' }));
  mat.position.copy(at(-1.6, -0.9, FLOOR + 0.005)); mat.receiveShadow = true; root.add(mat);

  const items = ITEM_ASSETS.map((name) => { const o = assetObject(name, materials); root.add(o); return o; });
  const lamp = new T.PointLight(0xff8a30, 0, 7, 1.6), flames = [0, 1, 2].map((i) => {
    const m = new T.Mesh(new T.ConeGeometry(0.16 - i * 0.04, 0.6 - i * 0.12, 9, 1, true), new T.MeshBasicMaterial({ color: [0xff5a12, 0xffa21f, 0xffe28a][i], transparent: true, opacity: 0.88, depthWrite: false, side: T.DoubleSide, forceSinglePass: true }));
    m.visible = false; items[1].add(m); return m;
  });
  lamp.position.y = 1.1; items[1].add(lamp);

  // Penanda: pegangan kosong, dan cincin di bawah sasaran penjaga.
  const glow = (color) => new T.MeshBasicMaterial({ color, transparent: true, opacity: 0.95, depthTest: false });
  const marks = Array.from({ length: GRIP_COUNT }, (_, i) => { const g = core.grip(i), m = new T.Mesh(new T.SphereGeometry(1, 16, 12), glow(0xffc22e)); m.position.copy(at(...g)); m.renderOrder = 20; root.add(m); return m; });
  const target = new T.Mesh(new T.TorusGeometry(0.5, 0.035, 8, 36).rotateX(Math.PI / 2), glow(0xffc22e)); target.renderOrder = 20; target.visible = false; root.add(target);

  // Akar yang menjerat tiang.
  const snag = new T.Group(), rootMaterial = surface(baker, { color: 0x6b5236, roughness: 0.95, set: 'bark' }), limb = scaleUV(new T.CylinderGeometry(1, 1.3, 1, 7), 0.4, 0.8);
  for (let i = 0; i < 9; i++) {
    const a = i * 0.7, b = a + 1.5, p = new T.Vector3(Math.cos(a) * 0.55, -0.05, Math.sin(a) * 0.55), q = new T.Vector3(Math.cos(b) * 0.16, 0.18 + 0.05 * i, Math.sin(b) * 0.16), m = new T.Mesh(limb, rootMaterial);
    m.matrixAutoUpdate = false; between(m.matrix, p, q, 0.04); m.castShadow = true; snag.add(m);
  }
  snag.visible = false; root.add(snag);

  const up = new T.Vector3(), spot = new T.Vector3(), wreck = buildWreck(scene, wall, cover.material);
  let cutting = null, broken = 0;
  return {
    root, setRoof: cover.paint,
    // live = ada orang yang bermain; di menu dan lemari penanda pegangan disembunyikan.
    update(S, time, inside, live = true, dt = 0, dark = 0) {
      at(S[K.Pos], S[K.Pos + 1], S[K.Pos + 2], root.position);
      setTurn(root.quaternion, S[K.Rot], S[K.Rot + 1], S[K.Rot + 2], S[K.Rot + 3]);
      roof.visible = !inside;
      // Roboh: tiang patah dan badan rumah condong, lalu tegak lagi sedikit demi sedikit selama dibangun bersama.
      const ruin = S[K.Ruin]; broken = ruin > broken ? Math.min(ruin, broken + dt * 3.2) : ruin; frame.visible = broken < 0.02;
      const lean = 0.24 * broken * (S[K.UpY] > 0 ? 1 : -1); shell.matrix.set(1, 0.1 * broken, 0, 0.06 * broken, 0, 1, 0, 0, 0, lean, 1, -lean * FLOOR, 0, 0, 0, 1); shell.matrixWorldNeedsUpdate = true;
      roof.rotation.set(0.1 * broken * Math.sign(lean || 1), 0, 0.07 * broken); roof.position.set(0.1 * broken, -0.16 * broken, 0); wreck.update(broken, S, time, root);
      if (inside !== cutting) { cutting = inside; for (const name of CUT) { wall[name].clippingPlanes = inside ? [cut] : null; wall[name].needsUpdate = true; } }
      if (inside) { up.set(0, -1, 0).applyQuaternion(root.quaternion); cut.setFromNormalAndCoplanarPoint(up, spot.set(0, FLOOR + 0.66, 0).applyQuaternion(root.quaternion).add(root.position)); }
      wall.M_KayuPapan.color.copy(wallBroken).lerp(wallClean, 0.25 + 0.75 * S[K.Integrity] / 100);

      for (let i = 0; i < items.length; i++) {
        const o = ITEMS + i * ITEM_SIZE, half = S[o + 9];
        setTurn(items[i].quaternion, S[o + 3], S[o + 4], S[o + 5], S[o + 6]);
        at(S[o], S[o + 1], S[o + 2], items[i].position).add(spot.set(0, -half, 0).applyQuaternion(items[i].quaternion));
      }
      const fire = S[K.Fire];
      lamp.intensity = fire > 0.01 ? (8 + 14 * fire) * (0.8 + 0.25 * Math.sin(time * 23)) : 7 * dark * (0.95 + 0.05 * Math.sin(time * 9)); glowing.visible = dark > 0.02;
      flames.forEach((m, i) => { m.visible = fire > 0.01; const s = 0.6 + 1.5 * fire, f = 0.85 + 0.25 * Math.sin(time * (19 + i * 5) + i); m.scale.set(s, s * f, s); m.position.y = 0.66 + 0.28 * s * f; m.rotation.y = time * 3 + i; });

      const free = live && S[K.Human] >= 0 && S[K.MyMode] === Mode.Free;
      marks.forEach((m, i) => { m.visible = free && S[GRIPS + i * GRIP_SIZE] < 0 && S[GRIPS + i * GRIP_SIZE + 5] > 0; m.scale.setScalar(S[K.NearGrip] === i ? 0.17 + 0.03 * Math.sin(time * 8) : 0.09); });
      const kind = S[K.GuardTarget];
      target.visible = inside && kind > 0;
      if (target.visible) {
        const index = kind === 3 ? 1 : S[K.GuardItem], o = ITEMS + index * ITEM_SIZE; // 3 = api di kompor
        if (kind === 2 || index < 0) target.position.copy(at(-1.45, -0.9, FLOOR + 0.05)); else target.position.copy(at(S[o], S[o + 1], FLOOR + 0.05));
        target.scale.setScalar(1 + 0.08 * Math.sin(time * 7));
      }
      snag.visible = S[K.Snag] >= 0;
      if (snag.visible) snag.position.copy(at(...core.post(S[K.Snag])));
    },
  };
}

// Puing rumah roboh: enam tiang yang patah menyamping, dan papan, bambu, serta rumbia yang terlempar lalu kembali ke tempatnya.
function buildWreck(scene, wall, thatch) {
  const POSTS = 6, PIECES = 34, posts = new T.InstancedMesh(scaleUV(new T.CylinderGeometry(1, 1.08, 1, 9), 0.7, 1), wall.M_KayuTua, POSTS), m4 = new T.Matrix4(), none = new T.Matrix4().makeScale(0, 0, 0);
  const shapes = [[metreUV(new T.BoxGeometry(1.15, 0.035, 0.17)), wall.M_KayuPapan, 16], [scaleUV(new T.CylinderGeometry(0.035, 0.035, 1.3, 7), 0.25, 1.3).rotateZ(Math.PI / 2), wall.M_Bambu, 10], [metreUV(new T.BoxGeometry(0.7, 0.09, 0.42)), thatch, 8]];
  const heaps = shapes.map(([geometry, material, count]) => { if (!geometry.attributes.color) geometry.setAttribute('color', new T.BufferAttribute(new Float32Array(geometry.attributes.position.count * 3).fill(0.8), 3)); return new T.InstancedMesh(geometry, material, count); });
  posts.geometry.setAttribute('color', new T.BufferAttribute(new Float32Array(posts.geometry.attributes.position.count * 3).fill(0.75), 3));
  const all = [posts, ...heaps]; for (const mesh of all) { mesh.castShadow = mesh.receiveShadow = true; mesh.frustumCulled = false; mesh.visible = false; scene.add(mesh); }
  const roll = (i, k) => { const v = Math.sin(i * 127.1 + k * 311.7) * 43758.5453; return v - Math.floor(v); }; // acak yang tetap sama untuk setiap keping
  const pieces = Array.from({ length: PIECES }, (_, i) => { const side = i % 2 ? 1 : -1, end = i % 5 === 0, a = roll(i, 1) * 2 - 1; return { from: end ? at(side * 2.5, a * 1.6, 0.1 + roll(i, 2) * 0.9) : at(a * 2.4, side * 2, -0.3 + roll(i, 2) * 1.2), out: end ? [side * (3.5 + roll(i, 3) * 1.7), a * 2.6] : [a * 3.3, side * (2.7 + roll(i, 3) * 2)], turn: roll(i, 4) * 6.28, delay: roll(i, 5) * 0.3, spin: 3 + roll(i, 6) * 6 }; });
  const top = new T.Vector3(), foot = new T.Vector3(), way = new T.Vector3(), start = new T.Vector3(), end = new T.Vector3(), turn = new T.Quaternion(), tumble = new T.Euler(), one = new T.Vector3(1, 1, 1);
  let since = -1;
  return {
    update(broken, S, time, root) {
      const matrix = root.matrixWorld;
      const on = broken > 0.02; for (const mesh of all) mesh.visible = on; if (!on) { since = -1; return; }
      root.updateMatrixWorld(); if (since < 0) since = time; const age = time - since;
      for (let i = 0; i < POSTS; i++) {
        const [px, py] = core.post(i), splay = broken * (0.55 + 0.4 * roll(i, 7)); top.copy(at(px, py, -0.62)).applyMatrix4(matrix); foot.copy(at(px + Math.sign(px) * splay * 0.6 + (roll(i, 8) - 0.5) * broken * 0.7, py + Math.sign(py) * splay, -1.62)).applyMatrix4(matrix);
        way.subVectors(foot, top).setLength(1.02); foot.copy(top).add(way); posts.setMatrixAt(i, between(m4, foot, top, 0.105));
      }
      posts.instanceMatrix.needsUpdate = true;
      let index = 0; for (const mesh of heaps) {
        for (let k = 0; k < mesh.count; k++, index++) {
          const p = pieces[index], back = clamp((broken * (PIECES + 6) - index) / 6, 0, 1), thrown = clamp((age - p.delay) / 0.75, 0, 1), t = Math.min(back, thrown); if (t <= 0) { mesh.setMatrixAt(k, none); continue; }
          start.copy(p.from).applyMatrix4(matrix); end.copy(at(p.out[0], p.out[1], -1.3)).applyMatrix4(matrix); end.y = core.height(end.x, end.z) + 0.05 + 0.03 * (index % 4);
          const arc = 4 * t * (1 - t); start.lerp(end, t); start.y += arc * 1.1; tumble.set(arc * p.spin * 0.5, p.turn, 0.1 * roll(index, 9) + arc * p.spin * 0.4); mesh.setMatrixAt(k, m4.compose(start, turn.setFromEuler(tumble), one));
        }
        mesh.instanceMatrix.needsUpdate = true;
      }
    },
  };
}

// Rumah tembus pandang untuk bayangan Balap Waktu.
export function buildGhost(scene) {
  const material = new T.MeshBasicMaterial({ color: 0xffe2a0, transparent: true, opacity: 0.3, depthWrite: false }), root = new T.Group(), house = new T.Vector3();
  for (const name of ['SM_Rumah_Tiang_Jauh', 'SM_Rumah_Badan_Jauh', 'SM_Rumah_Atap_Jauh', 'SM_Rumah_Ukiran_Jauh']) for (const { geometry } of assetParts(name)) root.add(new T.Mesh(geometry, material));
  root.visible = false; scene.add(root);
  return {
    root,
    update(ghost, S) {
      root.visible = !!ghost && S[K.Time] > 0; if (!root.visible) return;
      const p = ghost.pose(S[K.Time]); root.position.copy(at(p.x, p.y, p.z)); root.quaternion.copy(yawTurn(p.yaw));
      // Memudar saat berimpit dengan rumah sendiri, supaya tidak menutupi yang sedang dikerjakan.
      material.opacity = 0.32 * clamp((root.position.distanceTo(house.copy(at(S[K.Pos], S[K.Pos + 1], S[K.Pos + 2]))) - 1.5) / 5, 0, 1); root.visible = material.opacity > 0.01;
    },
  };
}
