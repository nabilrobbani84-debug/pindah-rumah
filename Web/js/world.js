// Kampung: medan, air, langit, vegetasi, jembatan, rintangan, cuaca, percikan, dan hewan.
// Bentuk medan yang diinjak selalu dibaca dari simulasi, jadi yang terlihat sama dengan yang dihitung.
import * as T from 'three';
import { core, K, Event, SectionStart } from './core.js';
import { randomFrom } from './textures.js';
import { at, setTurn, yawTurn, smooth, mix, clamp, linear, assetInstances, instanced, matrix, between } from './kit.js';

const RIVER_FROM = 93.5, RIVER_TO = 153, PLANK = 0.36, BRIDGE_HALF = 3.4, GOAL_X = 206;
const inRiver = (x) => smooth(82, 96, x) * (1 - smooth(151, 164, x));

export function groundHeight(x, y) {
  const far = Math.abs(y), dry = 1 - inRiver(x), ends = smooth(-22, -70, x) + smooth(236, 285, x);
  const rim = smooth(20, 33, far) * (2.2 + 1.2 * Math.sin(x * 0.07) + 0.6 * Math.sin(x * 0.19 + y));
  const hills = smooth(30, 105, far) * (11 + 6 * Math.sin(x * 0.045 + y * 0.02) + 3 * Math.sin(x * 0.11 - y * 0.05));
  return core.sample(x, y, true).height + (rim + hills) * dry + ends * 9 * (0.7 + 0.3 * Math.sin(y * 0.09));
}

const SOIL = [linear(0.33, 0.21, 0.11), linear(0.24, 0.15, 0.08), linear(0.14, 0.09, 0.05), linear(0.2, 0.17, 0.11), linear(0.17, 0.15, 0.1), linear(0.4, 0.385, 0.35)];
const GRASS = linear(0.13, 0.235, 0.05), GRASS_DRY = linear(0.27, 0.27, 0.075), FOREST = linear(0.06, 0.14, 0.045);

function soilColor(x, y, out) {
  const s = core.sample(x, y, true), off = Math.abs(y - core.path(x)), wobble = 0.5 * Math.sin(x * 0.8) + 0.35 * Math.sin(x * 2.3 + y);
  out.copy(SOIL[s.type]);
  const open = s.type === 0 || s.type === 1 ? smooth(2.9, 4.1, off + wobble) : s.type === 2 ? smooth(18.5, 21, Math.abs(y) + wobble) * (x < 60 ? 1 : 0) + (x > 60 ? smooth(11, 14, off + wobble) : 0) : 0;
  if (open > 0) out.lerp(grassTone.copy(GRASS).lerp(GRASS_DRY, 0.5 + 0.5 * Math.sin(x * 0.21 + Math.sin(y * 0.17) * 2)), open);
  return out.lerp(FOREST, smooth(30, 60, Math.abs(y)) * (1 - inRiver(x) * 0.6));
}
const grassTone = new T.Color();

function buildGround(textures) {
  const xs = [], ys = [];
  for (let x = -120; x < -30; x += 6) xs.push(x);
  for (let x = -30; x <= 242; x += 0.5) xs.push(x);
  for (let x = 248; x <= 330; x += 6) xs.push(x);
  for (let y = -150; y < -36; y += 6) ys.push(y);
  for (let y = -36; y < -14; y += 1.1) ys.push(y);
  for (let y = -14; y <= 14; y += 0.5) ys.push(y);
  for (let y = 15.1; y <= 36; y += 1.1) ys.push(y);
  for (let y = 42; y <= 150; y += 6) ys.push(y);
  const material = new T.MeshStandardMaterial({ vertexColors: true, roughness: 0.96, map: textures.ground });
  const group = new T.Group(), spots = [[0, 0], [0.4, 0], [-0.4, 0], [0, 0.4], [0, -0.4]], one = new T.Color(), sum = new T.Color();
  const rows = ys.length, CHUNK = 72;
  for (let start = 0; start < xs.length - 1; start += CHUNK) {
    const columns = Math.min(CHUNK, xs.length - 1 - start) + 1;
    const position = new Float32Array(columns * rows * 3), color = new Float32Array(columns * rows * 3), uv = new Float32Array(columns * rows * 2), normal = new Float32Array(columns * rows * 3), index = [];
    for (let i = 0; i < columns; i++) for (let j = 0; j < rows; j++) {
      const x = xs[start + i], y = ys[j], v = i * rows + j;
      const near = Math.abs(y) < 24;
      position.set([x, groundHeight(x, y), y], v * 3);
      const e = 0.25, dx = (groundHeight(x + e, y) - groundHeight(x - e, y)) / (2 * e), dy = (groundHeight(x, y + e) - groundHeight(x, y - e)) / (2 * e), length = Math.hypot(dx, dy, 1);
      normal.set([-dx / length, 1 / length, -dy / length], v * 3);
      sum.setRGB(0, 0, 0);
      const used = near ? spots : spots.slice(0, 1);
      for (const [a, b] of used) sum.add(soilColor(x + a, y + b, one));
      sum.multiplyScalar(1.12 / used.length);
      color.set([sum.r, sum.g, sum.b], v * 3);
      uv.set([x * 0.22, y * 0.22], v * 2);
      if (i < columns - 1 && j < rows - 1) index.push(v, v + 1, v + rows + 1, v, v + rows + 1, v + rows);
    }
    const geometry = new T.BufferGeometry();
    geometry.setAttribute('position', new T.BufferAttribute(position, 3));
    geometry.setAttribute('normal', new T.BufferAttribute(normal, 3));
    geometry.setAttribute('color', new T.BufferAttribute(color, 3));
    geometry.setAttribute('uv', new T.BufferAttribute(uv, 2));
    geometry.setIndex(index);
    const mesh = new T.Mesh(geometry, material);
    mesh.receiveShadow = true;
    group.add(mesh);
  }
  return { group, material };
}

function buildSky() {
  const uniforms = { cloud: { value: 0 }, time: { value: 0 }, sun: { value: new T.Vector3(-0.45, 0.62, -0.5).normalize() }, horizon: { value: new T.Color() } };
  const material = new T.ShaderMaterial({
    uniforms, side: T.BackSide, depthWrite: false, fog: false,
    vertexShader: 'varying vec3 dir; void main(){ dir = position; vec4 p = projectionMatrix * mat4(mat3(modelViewMatrix)) * vec4(position, 1.); gl_Position = p.xyww; }',
    fragmentShader: `varying vec3 dir; uniform float cloud, time; uniform vec3 sun, horizon;
      float hash(vec2 p){ p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
      float noise(vec2 p){ vec2 i = floor(p), f = fract(p); f = f*f*(3.-2.*f); return mix(mix(hash(i), hash(i+vec2(1,0)), f.x), mix(hash(i+vec2(0,1)), hash(i+vec2(1,1)), f.x), f.y); }
      float fbm(vec2 p){ float s = 0., a = .5; for (int i = 0; i < 4; i++) { s += a * noise(p); p = p * 2.03 + 11.7; a *= .5; } return s; }
      void main(){ vec3 d = normalize(dir); float h = max(d.y, 0.);
        vec3 zenith = mix(vec3(.09,.30,.72), vec3(.30,.35,.40), cloud);
        vec3 c = mix(horizon, zenith, pow(smoothstep(0., .75, h), .62));
        float s = max(dot(d, sun), 0.); c += vec3(1.,.72,.38) * (pow(s, 8.) * .22 + pow(s, 700.) * 9.) * (1. - cloud * .92);
        vec2 q = d.xz / (h + .16) * 1.15 + time * .006;
        float n = fbm(q) * .72 + fbm(q * 2.7 + 4.) * .28, cover = smoothstep(mix(.52, .22, cloud), mix(.76, .58, cloud), n) * smoothstep(.015, .16, h);
        vec3 puff = mix(vec3(1.02,.98,.92), vec3(.44,.47,.50), cloud) * (.86 + .3 * fbm(q * 2.2 - .15));
        c = mix(c, puff, cover * .9); gl_FragColor = vec4(c, 1.);
        #include <tonemapping_fragment>
        #include <colorspace_fragment>
      }`,
  });
  const mesh = new T.Mesh(new T.SphereGeometry(500, 32, 20), material);
  mesh.frustumCulled = false; mesh.renderOrder = -10;
  return { mesh, uniforms };
}

// Pegunungan jauh sebagai siluet berlapis; warnanya menyatu ke kabut.
function buildMountains() {
  const group = new T.Group(), materials = [];
  [[330, 62, 0.45, 3], [420, 96, 0.68, 8]].forEach(([radius, height, haze, seed]) => {
    const steps = 220, position = [], index = [];
    for (let i = 0; i <= steps; i++) {
      const a = (i / steps) * Math.PI * 2, ridge = 0.5 + 0.26 * Math.sin(a * 5 + seed) + 0.15 * Math.sin(a * 11 + seed * 2) + 0.07 * Math.sin(a * 27 + seed) + 0.03 * Math.sin(a * 61);
      position.push(Math.cos(a) * radius, -10, Math.sin(a) * radius, Math.cos(a) * radius, height * ridge, Math.sin(a) * radius);
      if (i < steps) index.push(i * 2, i * 2 + 1, i * 2 + 2, i * 2 + 1, i * 2 + 3, i * 2 + 2);
    }
    const geometry = new T.BufferGeometry();
    geometry.setAttribute('position', new T.Float32BufferAttribute(position, 3));
    geometry.setIndex(index);
    const material = new T.MeshBasicMaterial({ side: T.DoubleSide, fog: false });
    materials.push({ material, haze });
    const mesh = new T.Mesh(geometry, material);
    mesh.frustumCulled = false; mesh.renderOrder = -9 + (radius < 400 ? 1 : 0);
    group.add(mesh);
  });
  return { group, materials };
}

// Helai daun runcing untuk padi dan rumput. Goyangannya dihitung di vertex shader.
function bladeGeometry(blades, height, width, spread, bottom, top) {
  const random = randomFrom(blades * 7), position = [], color = [], normal = [], index = [];
  for (let b = 0; b < blades; b++) {
    const a = (b / blades) * 6.283 + random(), h = height * (0.7 + random() * 0.4), lean = spread * (0.5 + random()), cx = Math.cos(a), cz = Math.sin(a), base = position.length / 3;
    for (let k = 0; k <= 2; k++) {
      const t = k / 2, out = lean * t * t, half = width * (1 - t * 0.55) * 0.5;
      const c = bottom.clone().lerp(top, t);
      for (const side of k === 2 ? [0] : [-1, 1]) {
        position.push(cx * (0.02 + out) - cz * half * side, h * t * (1 - 0.12 * t), cz * (0.02 + out) + cx * half * side);
        color.push(c.r, c.g, c.b); normal.push(cx * 0.3, 0.9, cz * 0.3);
      }
    }
    index.push(base, base + 1, base + 2, base + 1, base + 3, base + 2, base + 2, base + 3, base + 4);
  }
  const geometry = new T.BufferGeometry();
  geometry.setAttribute('position', new T.Float32BufferAttribute(position, 3));
  geometry.setAttribute('normal', new T.Float32BufferAttribute(normal, 3));
  geometry.setAttribute('color', new T.Float32BufferAttribute(color, 3));
  geometry.setIndex(index);
  return geometry;
}

export function buildWorld(scene, renderer, textures, materials, obstacles) {
  const wind = { value: 0 }, gust = { value: 0.35 }, random = randomFrom(2024), thinned = [];
  const swaying = new T.MeshStandardMaterial({ vertexColors: true, roughness: 0.8, side: T.DoubleSide });
  swaying.onBeforeCompile = (shader) => {
    shader.uniforms.wind = wind; shader.uniforms.gust = gust;
    shader.vertexShader = shader.vertexShader.replace('#include <common>', '#include <common>\nuniform float wind, gust;')
      .replace('#include <begin_vertex>', `#include <begin_vertex>
        #ifdef USE_INSTANCING
        vec2 root = instanceMatrix[3].xz; float bend = transformed.y * transformed.y * gust;
        transformed.x += bend * (sin(wind * 1.7 + root.x * .45 + root.y * .3) + .5 * sin(wind * 3.9 + root.x * 1.7));
        transformed.z += bend * .7 * sin(wind * 1.3 + root.y * .6);
        #endif`);
  };

  const sky = buildSky(), mountains = buildMountains(), ground = buildGround(textures);
  scene.add(sky.mesh, mountains.group, ground.group);
  scene.fog = new T.FogExp2(0xffffff, 0.0075);
  const sun = new T.DirectionalLight(0xffffff, 3), hemisphere = new T.HemisphereLight(0xcfe2ff, 0x6b5b38, 0.9);
  sun.castShadow = true;
  Object.assign(sun.shadow.camera, { left: -22, right: 22, top: 22, bottom: -22, near: 5, far: 95 });
  sun.shadow.bias = -0.0006; sun.shadow.normalBias = 0.035;
  scene.add(sun, sun.target, hemisphere);

  // Pantulan langit untuk air dan logam.
  const pmrem = new T.PMREMGenerator(renderer), mirror = new T.Scene();
  sky.uniforms.horizon.value.set(0xdfeaf0);
  mirror.add(sky.mesh.clone());
  scene.environment = pmrem.fromScene(mirror, 0, 1, 1000).texture;
  pmrem.dispose();

  // Air: sungai mengalir searah arus simulasi (+Y), petak sawah nyaris diam.
  const makeWater = (color, repeatX, repeatY, strength) => {
    const map = textures.water.clone();
    map.repeat.set(repeatX, repeatY);
    return new T.MeshStandardMaterial({ color, roughness: 0.12, metalness: 0.0, normalMap: map, normalScale: new T.Vector2(strength, strength), transparent: true, opacity: 0.84, envMapIntensity: 1.1 });
  };
  const riverWater = makeWater(0x46604a, 17, 62, 0.24), paddyWater = makeWater(0x55695a, 9, 11, 0.07);
  const addWater = (x0, x1, y0, y1, z, material) => {
    const mesh = new T.Mesh(new T.PlaneGeometry(x1 - x0, y1 - y0).rotateX(-Math.PI / 2), material);
    mesh.position.set((x0 + x1) / 2, z, (y0 + y1) / 2); mesh.receiveShadow = true; scene.add(mesh);
  };
  addWater(RIVER_FROM, RIVER_TO, -170, 170, -0.055, riverWater);
  addWater(22, 58, -21, 25, -0.31, paddyWater);

  // Padi berbaris, dipecah per petak supaya yang di luar pandangan tidak digambar.
  const shuffled = (list) => { for (let i = list.length - 1; i > 0; i--) { const j = Math.floor(random() * (i + 1)); [list[i], list[j]] = [list[j], list[i]]; } return list; };
  const scatter = (geometry, list, options) => { const mesh = instanced(geometry, swaying, shuffled(list), options); mesh.userData.full = list.length; thinned.push(mesh); scene.add(mesh); };
  const place = (x, y, low = 0.8, high = 1.2) => matrix(at(x, y, groundHeight(x, y) - 0.01), yawTurn(random() * 6.28), new T.Vector3(1, mix(low, high, random()), 1));
  const rice = bladeGeometry(9, 0.86, 0.05, 0.3, linear(0.1, 0.2, 0.03), linear(0.46, 0.52, 0.1)), tuft = bladeGeometry(7, 0.36, 0.045, 0.2, linear(0.07, 0.14, 0.03), linear(0.25, 0.4, 0.09));
  for (let from = 23; from < 57; from += 8.5) {
    const list = [];
    for (let x = from + 0.5; x < Math.min(57, from + 8.1); x += 0.5) for (const side of [-1, 1]) for (let off = 4.6; off < 22; off += 0.46) {
      const y = core.path(x) + side * off + (random() - 0.5) * 0.14;
      if (Math.abs(y) < 20.5 && Math.abs(off - 11.6) > 0.35) list.push(place(x, y));
    }
    scatter(rice, list, { cast: false });
  }
  for (let from = -28; from < 240; from += 33.5) {
    const list = [];
    for (let i = 0; i < 1500; i++) {
      const x = from + random() * 33.5, off = (3.5 + random() ** 1.4 * 26) * (random() < 0.5 ? -1 : 1), y = core.path(x) + off, s = core.sample(x, y, true);
      if (s.type !== 0 || s.water > 0 || (x > 197 && Math.abs(off) < 7.2)) continue;
      list.push(place(x, y, 0.6, 1.5));
    }
    if (list.length) scatter(tuft, list, { cast: false });
  }

  // Pohon kelapa dan rumpun bambu.
  const palms = [], groves = [];
  const addPalm = (x, y, height) => palms.push(matrix(at(x, y, groundHeight(x, y) - 0.05), yawTurn(random() * 6.28), (height / 8.2)));
  for (const o of obstacles) if (o.kind === 0) addPalm(o.x, o.y, o.height);
  for (let i = 0; i < 90; i++) {
    const x = -24 + random() * 262, off = 12 + random() * 26, y = core.path(x) + off * (random() < 0.5 ? -1 : 1);
    if (inRiver(x) > 0.05 || (x > 18 && x < 62 && Math.abs(y) < 23)) continue;
    addPalm(x, y, 6.5 + random() * 4.5);
  }
  for (const x of [66, 74, 85, 131, 153]) { const y = core.path(x) + (x % 2 ? -9 : 9); groves.push(matrix(at(x, y, groundHeight(x, y)), yawTurn(random() * 6), 1)); }
  for (let i = 0; i < 16; i++) { const x = -20 + random() * 250, y = (24 + random() * 12) * (random() < 0.5 ? -1 : 1); if (inRiver(x) < 0.05) groves.push(matrix(at(x, y, groundHeight(x, y)), yawTurn(random() * 6), 1 + random() * 0.4)); }
  const chunks = (list) => { const out = {}; for (const m of list) (out[Math.floor(m.elements[12] / 45)] ??= []).push(m); return Object.values(out); };
  for (const list of chunks(palms)) scene.add(assetInstances('SM_Kelapa', materials, list));
  for (const list of chunks(groves)) scene.add(assetInstances('SM_RumpunBambu', materials, list));

  // Pohon rindang; tajuknya disembunyikan bila menghalangi kamera.
  const canopies = [], crown = new T.IcosahedronGeometry(1, 3), points = crown.attributes.position, shades = new Float32Array(points.count * 3);
  for (let i = 0; i < points.count; i++) {
    const p = new T.Vector3().fromBufferAttribute(points, i), bump = 1 + 0.14 * Math.sin(p.x * 7 + p.y * 5) * Math.sin(p.z * 8 + p.y * 3) + 0.06 * Math.sin(p.x * 19) * Math.sin(p.z * 17);
    points.setXYZ(i, p.x * bump, p.y * bump * 0.72, p.z * bump);
    shades.fill(0.62 + 0.38 * smooth(-0.8, 0.9, p.y), i * 3, i * 3 + 3);
  }
  crown.setAttribute('color', new T.BufferAttribute(shades, 3));
  const outward = new Float32Array(points.count * 3); // normal bola yang dihaluskan, jadi tajuk tidak bersegi
  for (let i = 0; i < points.count; i++) new T.Vector3().fromBufferAttribute(points, i).normalize().toArray(outward, i * 3);
  crown.setAttribute('normal', new T.BufferAttribute(outward, 3));
  const crownMaterial = new T.MeshStandardMaterial({ color: 0x5c8a34, roughness: 0.9, vertexColors: true, map: textures.crown });
  crownMaterial.map.repeat.set(5, 3);
  const addTree = (x, y, height) => {
    const base = at(x, y, groundHeight(x, y)), trunk = new T.Mesh(new T.CylinderGeometry(0.17, 0.3, height * 0.8, 10), barkMaterial), leaves = new T.Group();
    trunk.position.copy(base).y += height * 0.4; trunk.castShadow = true;
    for (let i = 0; i < 7; i++) {
      const blob = new T.Mesh(crown, crownMaterial), size = 1.2 + random() * 0.8;
      blob.position.set(base.x + (random() - 0.5) * 3.2, base.y + height * (0.74 + random() * 0.32), base.z + (random() - 0.5) * 3.2);
      blob.scale.setScalar(size); blob.rotation.y = random() * 6; blob.castShadow = blob.receiveShadow = true; leaves.add(blob);
    }
    scene.add(trunk, leaves);
    canopies.push({ leaves, center: new T.Vector3(base.x, base.y + height * 0.9, base.z) });
  };
  const plain = (color, roughness = 0.9, map = null) => new T.MeshStandardMaterial({ color, roughness, map });
  const barkMaterial = plain(0x5d4a38, 0.95, textures.stone), poleMaterial = plain(0x5a3a22, 0.85, textures.wood), stoneMaterial = plain(0x8a8a84, 0.9, textures.stone), bambooMaterial = plain(0xc3ad58, 0.5, textures.bamboo);
  for (const [x, y] of [[-8, -9], [1, 17], [17, -15], [64, 17], [80, -16], [160, 18], [170, 20], [184, -17], [196, 15], [214, -12], [222, 10], [226, -4]]) addTree(x, core.path(x) + y, 7 + random() * 3);

  // Batu, pagar, sumur.
  const rocks = [], posts = [], rails = [], pole = new T.CylinderGeometry(1, 1, 1, 9);
  for (const o of obstacles) {
    const base = at(o.x, o.y, o.z);
    if (o.kind === 1) addTree(o.x, o.y, o.height);
    else if (o.kind === 2) rocks.push(matrix(base.clone().setY(base.y - 0.12), yawTurn(random() * 6), o.radius * 1.75));
    else if (o.kind === 3) {
      posts.push(between(new T.Matrix4(), base.clone().setY(base.y - 0.3), base.clone().setY(base.y + o.height), 0.075));
      for (const b of obstacles) if (b.kind === 3 && b.x > o.x && b.x - o.x < 6.5 && Math.abs(b.y - o.y) < 4) for (const z of [0.5, 1]) rails.push(between(new T.Matrix4(), base.clone().setY(o.z + z), at(b.x, b.y, b.z + z), 0.035));
    } else if (o.kind === 4) {
      const ring = new T.Mesh(new T.CylinderGeometry(0.6, 0.64, o.height, 20, 1, true), stoneMaterial.clone()), lip = new T.Mesh(new T.TorusGeometry(0.57, 0.08, 8, 22).rotateX(Math.PI / 2), stoneMaterial), pool = new T.Mesh(new T.CircleGeometry(0.55, 20).rotateX(-Math.PI / 2), riverWater);
      ring.material.side = T.DoubleSide; ring.position.copy(base).y += o.height / 2; lip.position.copy(base).y += o.height; pool.position.copy(base).y += o.height - 0.35;
      for (const m of [ring, lip]) m.castShadow = m.receiveShadow = true;
      scene.add(ring, lip, pool);
    }
  }
  for (const [x, y, s] of [[98, 7, 1.3], [104, -8, 1], [118, 9, 1.5], [139, 10, 1.2], [146, -11, 1.6], [133, -7.5, 0.9], [125, -6, 0.8], [70, -12, 0.9], [201, 9.5, 0.6]]) rocks.push(matrix(at(x, core.path(x) + y, Math.max(groundHeight(x, core.path(x) + y), -0.75) - 0.1), yawTurn(random() * 6), s));
  scene.add(assetInstances('SM_BatuSungai', materials, rocks), instanced(pole, poleMaterial, posts), instanced(pole, bambooMaterial, rails));

  // Jembatan: papan mengikuti ayunan simulasi, tiang dan tali pegangan diam.
  const from = SectionStart[3], to = SectionStart[4], plankCount = Math.floor((to - from) / PLANK);
  const plankShade = new Float32Array(plankCount * 3), planks = new T.InstancedMesh(new T.BoxGeometry(PLANK * 0.93, 0.07, BRIDGE_HALF * 2), plain(0x9a6c40, 0.82, textures.wood), plankCount);
  for (let i = 0; i < plankCount; i++) plankShade.fill(0.68 + random() * 0.32, i * 3, i * 3 + 3);
  planks.instanceColor = new T.InstancedBufferAttribute(plankShade, 3);
  planks.castShadow = planks.receiveShadow = true; planks.frustumCulled = false;
  const piles = [], ropes = [];
  for (const side of [-1, 1]) {
    let last = null;
    for (let x = from + 2; x <= to - 1; x += 3.25) {
      const y = core.path(x) + side * (BRIDGE_HALF + 0.08), deck = core.sample(x, core.path(x)).height, top = at(x, y, deck + 1);
      piles.push(between(new T.Matrix4(), at(x, y, Math.min(deck, -1.5) - 0.6), top, 0.095));
      if (last) for (const [drop, height] of [[0.14, 0], [0.12, -0.42]]) {
        const a = last.clone(), b = top.clone(), m = a.clone().lerp(b, 0.5); a.y += height; b.y += height; m.y += height - drop;
        ropes.push(between(new T.Matrix4(), a, m, 0.022), between(new T.Matrix4(), m, b, 0.022));
      }
      last = top;
    }
  }
  const beams = [];
  for (const y of [-2.6, 0, 2.6]) for (let x = from + 1; x < to - 1; x += 4) beams.push(between(new T.Matrix4(), at(x, core.path(x) + y, core.sample(x, core.path(x)).height - 0.2), at(x + 4, core.path(x + 4) + y, core.sample(Math.min(x + 4, to), core.path(x + 4)).height - 0.2), 0.09));
  scene.add(planks, instanced(pole, poleMaterial, piles), instanced(pole, plain(0xb59a66, 0.95), ropes), instanced(pole, poleMaterial, beams));

  // Rumah warga memakai aset rumah yang sama dengan detail rendah.
  const homes = { SM_Rumah_Tiang_Jauh: [], SM_Rumah_Badan_Jauh: [], SM_Rumah_Atap_Jauh: [], SM_Tangga: [], SM_Jendela: [] };
  for (const [x, off] of [[162, 10.5], [171, -11], [181, 11], [190, -10.5], [-2, 12], [9, -13], [217, 13], [212, -14]]) {
    const y = core.path(x) + off, yaw = (off > 0 ? -1 : 1) * Math.PI / 2, base = matrix(at(x, y, groundHeight(x, y) + 1.72), yawTurn(yaw + (random() - 0.5) * 0.12));
    const put = (name, px, py, pz, turn = 0, scale = 1) => homes[name].push(base.clone().multiply(matrix(at(px, py, pz), yawTurn(turn), scale)));
    put('SM_Rumah_Tiang_Jauh', 0, 0, 0); put('SM_Rumah_Badan_Jauh', 0, 0, 0); put('SM_Rumah_Atap_Jauh', 0, 0, 0); put('SM_Tangga', 3.72, 0, -1.78, Math.PI);
    for (const wx of [-1.775, 1.775]) for (const side of [-1, 1]) put('SM_Jendela', wx, side * 1.97, 0.04);
  }
  for (const [name, list] of Object.entries(homes)) scene.add(assetInstances(name, materials, list));

  // Titik tujuan: umpak batu dan umbul-umbul.
  const pads = [], poles = [], flags = [], goalY = core.path(GOAL_X), colors = [0xc2185b, 0xf2b632, 0x0f7a5a, 0xc2185b];
  for (let i = 0; i < 6; i++) { const p = core.post(i); pads.push(matrix(at(GOAL_X + p[0], goalY + p[1], 0.015), undefined, new T.Vector3(0.38, 0.06, 0.38))); }
  const cloth = new T.PlaneGeometry(0.5, 2.6, 3, 10).translate(0.27, 0, 0), flagMaterials = colors.map((color) => new T.MeshStandardMaterial({ color, roughness: 0.85, side: T.DoubleSide }));
  const addFlag = (x, y, i) => {
    const base = at(x, y, core.height(x, y)), tip = base.clone(); tip.y += 4.4; poles.push(between(new T.Matrix4(), base, tip, 0.035));
    const flag = new T.Mesh(cloth.clone(), flagMaterials[i % 4]); flag.position.copy(base).y += 3; flag.castShadow = true; scene.add(flag); flags.push(flag);
  };
  [[-4.6, -3.6], [4.6, -3.6], [-4.6, 3.6], [4.6, 3.6]].forEach(([dx, dy], i) => addFlag(GOAL_X + dx, goalY + dy, i));
  for (let i = 0; i < 4; i++) for (const side of [-1, 1]) addFlag(157 + i * 10, core.path(157 + i * 10) + side * 5.4, i + (side > 0 ? 1 : 0));
  scene.add(instanced(pole, stoneMaterial, pads), instanced(pole, bambooMaterial, poles));

  // Kerbau merumput sebagai penghuni sawah.
  const herd = [[34, 14, 0.6], [51, -13, 2.4], [68, -14.5, 4], [155, -14, 1]].map(([x, off, yaw]) => { const y = core.path(x) + off; return matrix(at(x, y, groundHeight(x, y) - 0.05), yawTurn(yaw), 1); });
  scene.add(assetInstances('SM_Kerbau', materials, herd));

  // Gerobak penghalang jalan.
  const cart = new T.Group(), box = new T.BoxGeometry(1, 1, 1);
  const cartPart = (geometry, material, x, y, z, sx, sy, sz, tilt = 0) => { const m = new T.Mesh(geometry, material); m.position.copy(at(x, y, z)); m.scale.set(sx, sz, sy); m.rotation.x = tilt; m.castShadow = m.receiveShadow = true; cart.add(m); };
  cartPart(box, poleMaterial, 0, 0, 0.66, 1.6, 0.94, 0.08);
  for (const s of [-1, 1]) { cartPart(box, poleMaterial, 0, s * 0.45, 0.88, 1.6, 0.05, 0.36); cartPart(box, poleMaterial, 1.4, s * 0.32, 0.6, 1.5, 0.06, 0.06); const wheel = new T.Mesh(new T.TorusGeometry(0.42, 0.045, 8, 22), poleMaterial); wheel.position.copy(at(0, s * 0.55, 0.45)); wheel.castShadow = true; cart.add(wheel); for (let k = 0; k < 3; k++) { const spoke = new T.Mesh(box, poleMaterial); spoke.scale.set(0.82, 0.05, 0.04); spoke.rotation.z = (k * Math.PI) / 3; spoke.position.copy(wheel.position); cart.add(spoke); } }
  const hay = new T.Mesh(crown, plain(0xd0ab4a, 0.98, textures.thatch)); hay.position.y = 1.02; hay.scale.set(0.78, 0.62, 0.5); hay.castShadow = true; cart.add(hay);
  cart.visible = false; scene.add(cart);

  // Hujan sebagai garis tipis di sekitar kamera.
  const DROPS = 1100, drops = new Float32Array(DROPS * 6), falling = Array.from({ length: DROPS }, () => [random() * 26 - 13, random() * 16 - 7, random() * 26 - 13]);
  const rain = new T.LineSegments(new T.BufferGeometry(), new T.LineBasicMaterial({ color: 0xcfdde4, transparent: true, opacity: 0.42, fog: false }));
  rain.geometry.setAttribute('position', new T.BufferAttribute(drops, 3).setUsage(T.DynamicDrawUsage)); rain.frustumCulled = false; rain.visible = false; scene.add(rain);

  // Percikan: debu, lumpur, air, bulu.
  const KINDS = { dust: [0xc9b08a, 0.42, true], mud: [0x4a3320, 1, false], water: [0xd5e6ea, 0.8, false], feather: [0xeee2cc, 0.95, true] }, puffs = {};
  for (const [name, [color, opacity, floaty]] of Object.entries(KINDS)) {
    // Debu dan air berupa gumpalan lembut yang selalu menghadap kamera; lumpur dan bulu berupa butiran.
    const airy = name === 'dust' || name === 'water';
    const mesh = new T.InstancedMesh(airy ? new T.PlaneGeometry(3.4, 3.4) : new T.IcosahedronGeometry(1, 1), new T.MeshLambertMaterial({ color, map: airy ? textures.puff : null, transparent: airy, opacity, depthWrite: !airy }), 60);
    mesh.frustumCulled = false; mesh.count = 0; scene.add(mesh);
    puffs[name] = { mesh, floaty, airy, scale: new T.Vector3(), live: [] };
  }

  // Ayam dan bebek.
  const flocks = ['SM_Ayam', 'SM_Bebek'].map((name) => { const group = assetInstances(name, materials, Array.from({ length: 7 }, () => matrix(new T.Vector3(), undefined, 0))); group.children.forEach((m) => { m.frustumCulled = false; }); group.visible = false; scene.add(group); return group; });
  let animals = [], animalsOut = false;

  const state = { cloud: 0, rain: 0, wet: 0 }, clear = new T.Color(0xc4e2ee), dull = new T.Color(0x98a3a8), horizon = new T.Color(), shadowSpot = new T.Vector3(), m4 = new T.Matrix4(), q4 = new T.Quaternion(), v4 = new T.Vector3(), one = new T.Vector3(1, 1, 1), still = new T.Quaternion(), warm = linear(1, 0.86, 0.66), cool = linear(0.8, 0.88, 0.96);

  const api = {
    state, sun,
    onAnimalCall: () => {},
    burst(kind, x, y, z, count, speed, size) {
      const p = puffs[kind];
      for (let i = 0; i < count && p.live.length < 60; i++) p.live.push({ x, y: z, z: y, vx: (Math.random() * 2 - 1) * speed, vy: (0.5 + Math.random()) * speed, vz: (Math.random() * 2 - 1) * speed, life: 0.4 + Math.random() * 0.4, size: size * (0.6 + Math.random() * 0.7) });
    },
    setDensity(density) { for (const mesh of thinned) mesh.count = Math.ceil(mesh.userData.full * density); },
    reset() { animals = []; animalsOut = false; state.cloud = state.rain = 0; for (const f of flocks) f.visible = false; },
    // S = larik keadaan simulasi.
    update(S, time, dt, camera, focus) {
      const sky_ = S[K.Sky], wantCloud = [0, 0.55, 0.75, 1][sky_], wantRain = [0, 0, 0.45, 1][sky_], ease = (a, b, k) => a + (b - a) * Math.min(1, dt * k);
      state.cloud = ease(state.cloud, wantCloud, 0.6); state.rain = ease(state.rain, wantRain, 0.8); state.wet = S[K.Wetness];
      const c = state.cloud;
      sun.intensity = mix(3.5, 0.8, c); sun.color.copy(warm).lerp(cool, c);
      hemisphere.intensity = mix(0.55, 0.85, c); scene.environmentIntensity = mix(0.5, 0.45, c);
      horizon.copy(clear).lerp(dull, c); scene.fog.color.copy(horizon); scene.fog.density = mix(0.0042, 0.0115, c);
      sky.uniforms.horizon.value.copy(horizon); sky.uniforms.cloud.value = c; sky.uniforms.time.value = time;
      sky.mesh.position.copy(camera.position); mountains.group.position.set(camera.position.x, 0, camera.position.z);
      for (const { material, haze } of mountains.materials) material.color.setRGB(0.12, 0.24, 0.3).lerp(horizon, clamp(haze + c * 0.25, 0, 0.96));
      ground.material.color.setScalar(mix(1, 0.62, state.wet)); ground.material.roughness = mix(0.96, 0.42, state.wet);
      const gusty = S[K.Event] === Event.Gust && S[K.Started] > 0;
      wind.value += dt * (gusty ? 2.6 : 1); gust.value = ease(gust.value, 0.1 + 0.12 * c + (gusty ? 0.3 : 0), 2);
      riverWater.normalMap.offset.y = (time * 0.32) % 1; paddyWater.normalMap.offset.x = (time * 0.012) % 1;

      // Bayangan mengikuti rumah, dibulatkan ke kisi supaya tepinya tidak berkedip.
      shadowSpot.set(Math.round(focus.x * 2) / 2, 0, Math.round(focus.z * 2) / 2);
      sun.target.position.copy(shadowSpot); sun.position.copy(shadowSpot).addScaledVector(sky.uniforms.sun.value, 48);

      for (let i = 0; i < plankCount; i++) {
        const x = from + PLANK * (i + 0.5), mid = core.path(x), z = core.height(x, mid), roll = Math.atan2(core.height(x, mid + 1) - z, 1);
        planks.setMatrixAt(i, m4.compose(v4.set(x, z - 0.04, mid), setTurn(q4, Math.cos(roll / 2), Math.sin(roll / 2), 0, 0), one));
      }
      planks.instanceMatrix.needsUpdate = true;
      planks.visible = ropes.length > 0 && camera.position.x > from - 130 && camera.position.x < to + 130;

      for (const canopy of canopies) {
        const a = camera.position, ab = v4.subVectors(focus, a), t = clamp(canopy.center.clone().sub(a).dot(ab) / Math.max(ab.lengthSq(), 1e-6), 0, 1);
        canopy.leaves.visible = a.clone().addScaledVector(ab, t).distanceTo(canopy.center) > 3.4;
      }
      flags.forEach((flag, i) => {
        const p = flag.geometry.attributes.position;
        for (let k = 0; k < p.count; k++) p.setZ(k, Math.sin(time * 3 + i * 2 + p.getY(k) * 1.8 + p.getX(k) * 3) * 0.16 * p.getX(k) * (gusty ? 2 : 1));
        p.needsUpdate = true; flag.rotation.y = 0.5 + Math.sin(time * 0.4 + i) * 0.3;
      });

      cart.visible = S[K.CartX] > 0;
      if (cart.visible) { const x = S[K.CartX], y = core.path(x) + S[K.CartSide] * 2.6; cart.position.copy(at(x, y, core.height(x, y))); cart.quaternion.copy(yawTurn(1.2)); }

      const active = Math.round(DROPS * state.rain);
      rain.visible = active > 4;
      if (rain.visible) {
        for (let i = 0; i < active; i++) {
          const d = falling[i]; d[0] += 1.6 * dt; d[1] -= 17 * dt; d[2] += 0.8 * dt;
          if (d[1] < -7) { d[0] = Math.random() * 26 - 13; d[1] = 9; d[2] = Math.random() * 26 - 13; }
          const x = camera.position.x + d[0], y = camera.position.y + d[1], z = camera.position.z + d[2];
          drops.set([x, y, z, x - 0.05, y + 0.55, z - 0.025], i * 6);
        }
        rain.geometry.setDrawRange(0, active * 2); rain.geometry.attributes.position.needsUpdate = true;
      }

      for (const p of Object.values(puffs)) {
        p.live = p.live.filter((d) => (d.life -= dt) > 0);
        p.live.forEach((d, i) => {
          d.vy += (p.floaty ? -0.6 : -9) * dt;
          if (p.floaty) { const k = Math.exp(-3 * dt); d.vx *= k; d.vy *= k; d.vz *= k; }
          d.x += d.vx * dt; d.y += d.vy * dt; d.z += d.vz * dt;
          const s = d.size * (p.floaty ? 1.6 - d.life : 1) * Math.min(1, d.life * 5);
          p.mesh.setMatrixAt(i, m4.compose(v4.set(d.x, d.y, d.z), p.airy ? camera.quaternion : still, p.scale.set(s, s, s)));
        });
        p.mesh.count = p.live.length; p.mesh.instanceMatrix.needsUpdate = true;
      }

      const event = S[K.Event], want = S[K.Started] > 0 && (event === Event.Chicken || event === Event.Ducks), hx = S[K.Pos], hy = S[K.Pos + 1];
      if (want && !animalsOut) animals = Array.from({ length: 7 }, (_, i) => ({ duck: event === Event.Ducks ? 1 : 0, x: hx + 1.8 + (Math.random() * 5.2 - 2.6), y: hy + S[K.Side] * (6.5 + 0.7 * i), vx: 0.4 + Math.random() * 0.8, vy: -S[K.Side] * (1.7 + Math.random() * 0.9), phase: i, call: Math.random() * 1.5 }));
      animalsOut = want;
      flocks.forEach((flock, kind) => {
        const mine = animals.filter((a) => a.duck === kind && Math.hypot(a.x - hx, a.y - hy) < 25);
        flock.visible = mine.length > 0;
        mine.forEach((a, i) => {
          a.x += a.vx * dt; a.y += a.vy * dt; a.phase += dt * 16; a.call -= dt;
          const z = core.height(a.x, a.y), water = core.sample(a.x, a.y).water;
          if (a.call <= 0) { a.call = 0.8 + Math.random() * 1.6; api.onAnimalCall(kind, a.x, a.y, z); if (!kind) api.burst('feather', a.x, a.y, z + 0.25, 2, 0.6, 0.03); }
          m4.compose(v4.set(a.x, z + Math.max(0, water - 0.12) + 0.03 * Math.abs(Math.sin(a.phase)), a.y), yawTurn(Math.atan2(a.vy, a.vx) + 0.08 * Math.sin(a.phase)), one);
          flock.children.forEach((mesh) => mesh.setMatrixAt(i, m4));
        });
        flock.children.forEach((mesh) => { mesh.count = mine.length; mesh.instanceMatrix.needsUpdate = true; });
      });
    },
  };
  return api;
}
