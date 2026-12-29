// Peraga pemain di depan rumah saat lemari dibuka, dan gambar kecil untuk setiap tokoh, sarung, tutup kepala, dan atap.
// Gambar kecil dibuat dari model yang sama dengan permainan, satu per frame supaya layar tidak tersendat.
import * as T from 'three';
import { core, Act, WearKinds } from './core.js';
import { buildFigures } from './figures.js';
import { roofMaterial } from './house.js';
import { assetObject } from './kit.js';
import { compileLater } from './graphics.js';

const WIDTH = 160, HEIGHT = 120, SPOT = { x: 4.2, side: -4.7, yaw: -1.85 }; // sisi rumah yang kena matahari
// Letak kamera dan titik yang dilihat untuk tiap jenis gambar.
const VIEWS = { face: [[1.15, 1.62, 0.42], [0, 1.545, 0], 26], Hat: [[1.3, 1.68, 0.5], [0, 1.6, 0], 27], Sarong: [[1.75, 1.0, 0.7], [0, 0.72, 0], 30], Roof: [[8.6, 4.2, 7.4], [0, 0.75, 0], 32] };

export function buildStudio(renderer, world, textures, materials, baker) {
  const scene = new T.Scene(), camera = new T.PerspectiveCamera(30, WIDTH / HEIGHT, 0.1, 60), sun = new T.DirectionalLight(0xfff1d8, 2.7), person = new T.Group(), home = new T.Group();
  scene.background = new T.Color(0x9fc7b4); sun.position.set(5, 7, 3); scene.add(sun, new T.HemisphereLight(0xdfeeff, 0x8a7a58, 2.1), person, home);
  const model = buildFigures(person, textures, baker, { count: 1, still: true }), cover = roofMaterial(materials, textures);
  for (const part of ['SM_Rumah_Tiang', 'SM_Rumah_Badan', 'SM_Rumah_Atap', 'SM_Rumah_Ukiran']) home.add(assetObject(part, { ...materials, M_Rumbia: cover.material }));
  let pose = null;
  const doll = new T.Group(), mannequin = buildFigures(doll, textures, baker, { count: 1 }), spot = new T.Vector3(); doll.visible = false; world.add(doll);

  const done = new Map(), queue = [];
  const show = (canvas, picture) => canvas.getContext('2d').drawImage(picture, 0, 0);
  function shoot({ kind, look, item }) {
    const [from, to, fov] = VIEWS[kind]; camera.fov = fov; camera.position.set(...from); camera.lookAt(...to); camera.updateProjectionMatrix();
    home.visible = kind === 'Roof'; person.visible = !home.visible;
    if (home.visible) cover.paint(item);
    else { pose ??= core.doll(0, { x: 0, y: 0, z: 0, yaw: 0 }, 0.02); model.setLooks([look], [[kind === 'Sarong' ? item : 0, kind === 'Hat' ? item : 0]]); model.update(pose); }
    // Digambar di sudut kanvas utama, disalin, lalu tertimpa gambar permainan pada frame yang sama.
    const ratio = renderer.getPixelRatio(), size = [WIDTH / ratio, HEIGHT / ratio], full = renderer.getSize(new T.Vector2());
    renderer.setViewport(0, 0, ...size); renderer.setScissor(0, 0, ...size); renderer.setScissorTest(true);
    renderer.render(scene, camera);
    renderer.setScissorTest(false); renderer.setViewport(0, 0, full.x, full.y);
    const picture = document.createElement('canvas'); picture.width = WIDTH; picture.height = HEIGHT;
    picture.getContext('2d').drawImage(renderer.domElement, 0, renderer.domElement.height - HEIGHT, WIDTH, HEIGHT, 0, 0, WIDTH, HEIGHT);
    return picture;
  }
  return {
    spot, scene, compile: () => compileLater(renderer, scene, camera),
    // Elemen kanvas untuk satu pilihan. kind: 'face' untuk tokoh, atau nama jenis di WearKinds.
    picture(kind, look, item = 0) {
      const canvas = document.createElement('canvas'), key = `${kind}/${kind === 'Roof' ? 0 : look}/${item}`; canvas.width = WIDTH; canvas.height = HEIGHT; canvas.className = 'picture'; canvas.setAttribute('aria-hidden', 'true');
      if (done.has(key)) show(canvas, done.get(key)); else queue.push({ key, kind, look, item, canvas });
      return canvas;
    },
    // Panggil sekali per frame sebelum permainan digambar.
    work() {
      while (queue.length) {
        const job = queue.shift(); if (!job.canvas.isConnected) continue; // menunya sudah dibangun ulang
        const fresh = !done.has(job.key); if (fresh) done.set(job.key, shoot(job));
        show(job.canvas, done.get(job.key)); if (fresh) return;
      }
    },
    dress(look, wear) { mannequin.setLooks([look], [wear]); },
    stand(on, dt = 0, cheering = false) {
      doll.visible = on; if (!on) return;
      const y = core.path(SPOT.x) + SPOT.side, z = core.height(SPOT.x, y); spot.set(SPOT.x, z, y);
      mannequin.update(core.doll(1, { x: SPOT.x, y, z, yaw: SPOT.yaw, act: cheering ? Act.Cheer : Act.None }, dt));
    },
    yaw: SPOT.yaw, kinds: WearKinds,
  };
}
