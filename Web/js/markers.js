// Penanda di dunia: tokoh sendiri, arah dorongan, dan sudut rumah yang rendah.
import * as T from 'three';
import { core, K, Mode, Phase } from './core.js';
import { at } from './kit.js';

const CORNERS = [[3.1, 2.15], [3.1, -2.15], [-3.1, 2.15], [-3.1, -2.15]];

export function buildMarkers(scene, figures, house) {
  const flat = (color, opacity = 1, over = true) => new T.MeshBasicMaterial({ color, transparent: true, opacity, depthTest: !over, depthWrite: false, side: T.DoubleSide, forceSinglePass: true });
  const own = new T.Mesh(new T.ConeGeometry(0.13, 0.26, 4).rotateX(Math.PI), flat(0xf7bd3e)); own.renderOrder = 21;

  // Dua sudut panah di tanah, menunjuk ke arah yang diminta pemain. Rumah boleh menutupinya.
  const shape = new T.Shape([[0.55, 0], [-0.1, 0.8], [-0.5, 0.8], [0.12, 0], [-0.5, -0.8], [-0.1, -0.8]].map(([x, y]) => new T.Vector2(x, y)));
  const way = new T.Group(), wayMaterial = flat(0xf7bd3e, 0.7, false), chevron = new T.ShapeGeometry(shape).rotateX(-Math.PI / 2);
  for (const x of [0, 0.75]) { const m = new T.Mesh(chevron, wayMaterial); m.position.x = x; m.renderOrder = 19; way.add(m); }

  // Panah ke atas di sudut yang harus dinaikkan.
  const low = new T.Group(), lowMaterial = flat(0xf7bd3e, 0.95), head = new T.Mesh(new T.ConeGeometry(0.36, 0.5, 4), lowMaterial), stem = new T.Mesh(new T.BoxGeometry(0.2, 0.5, 0.2), lowMaterial);
  head.position.y = 0.5; for (const m of [head, stem]) { m.renderOrder = 22; low.add(m); }
  scene.add(own, way, low);

  const spot = new T.Vector3(), lowest = new T.Vector3(), center = new T.Vector3();
  let strength = 0;
  return {
    update({ S, now, dt, live, carrier, move, colorSafe, calm, eye }) {
      own.visible = live && carrier;
      if (own.visible) { figures.head(S, Math.max(0, S[K.Human]), own.position); own.position.y += 0.62 + (calm ? 0 : 0.05 * Math.sin(now * 4)); own.rotation.y = now * 1.5; }

      const carrying = live && carrier && S[K.MyMode] === Mode.Carrying, push = Math.hypot(move[0], move[1]);
      strength += ((carrying && S[K.Balance] !== 0 && push > 0.15 ? push : 0) - strength) * Math.min(1, dt * 9);
      way.visible = strength > 0.05;
      if (way.visible) {
        if (push > 0.15) way.rotation.y = -Math.atan2(move[1], move[0]);
        const a = -way.rotation.y, reach = 1 / Math.max(Math.abs(Math.cos(a - houseYaw(S))) / 4.3, Math.abs(Math.sin(a - houseYaw(S))) / 3.3), x = S[K.Pos] + Math.cos(a) * reach, y = S[K.Pos + 1] + Math.sin(a) * reach;
        at(x, y, Math.max(core.height(x, y), S[K.Pos + 2] - 2.4) + 0.12, way.position); wayMaterial.opacity = 0.7 * Math.min(1, strength);
        way.children.forEach((m, i) => { m.position.x = i * 0.75 + (calm ? 0 : 0.1 * Math.sin(now * 6 - i)); });
      }

      low.visible = live && carrier && S[K.Balance] >= 2 && S[K.Phase] === Phase.Carrying;
      if (low.visible) {
        house.getWorldPosition(center); let best = 1e9;
        // Bila dua sudut hampir sama rendah, pilih yang dekat kamera supaya tidak tertutup rumah.
        for (const [x, y] of CORNERS) { spot.copy(at(x, y, -0.7)).applyQuaternion(house.quaternion).add(center); const rank = spot.y + 0.03 * spot.distanceTo(eye); if (rank < best) { best = rank; lowest.copy(spot); } }
        const danger = S[K.Balance] === 3;
        low.position.copy(lowest); low.position.x += (lowest.x - center.x) * 0.16; low.position.z += (lowest.z - center.z) * 0.16; low.position.y += calm ? 1.5 : 1.5 + 0.16 * Math.sin(now * (danger ? 11 : 6));
        low.rotation.y = now * 1.2; low.scale.setScalar(danger ? 1.25 : 0.9);
        lowMaterial.color.setHex(danger ? (colorSafe ? 0xff8f1f : 0xff6b57) : (colorSafe ? 0xffd34d : 0xf7bd3e));
      }
    },
    get lowVisible() { return low.visible; },
    get wayVisible() { return way.visible; },
  };
}
const houseYaw = (S) => { const w = S[K.Rot], x = S[K.Rot + 1], y = S[K.Rot + 2], z = S[K.Rot + 3]; return Math.atan2(2 * (w * z + x * y), 1 - 2 * (y * y + z * z)); };
