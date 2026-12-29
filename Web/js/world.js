// Langit, cahaya, cuaca, percikan, dan hewan lewat. Daratannya dibangun land.js, satu level pada satu waktu.
import * as T from 'three';
import { core, K, Event, Weathers } from './core.js';
import { randomFrom } from './textures.js';
import { at, yawTurn, mix, clamp, linear, assetInstances, matrix } from './kit.js';
import { buildLand, makeStock } from './land.js';
import { buildStorm } from './storm.js';

function buildSky() {
  const uniforms = { cloud: { value: 0 }, gloom: { value: 0 }, mist: { value: 0 }, heat: { value: 0 }, flash: { value: 0 }, time: { value: 0 }, sun: { value: new T.Vector3(-0.45, 0.62, -0.5).normalize() }, horizon: { value: new T.Color() } };
  const material = new T.ShaderMaterial({
    uniforms, side: T.BackSide, depthWrite: false, fog: false,
    vertexShader: 'varying vec3 dir; void main(){ dir = position; vec4 p = projectionMatrix * mat4(mat3(modelViewMatrix)) * vec4(position, 1.); gl_Position = p.xyww; }',
    fragmentShader: `varying vec3 dir; uniform float cloud, gloom, mist, heat, flash, time; uniform vec3 sun, horizon;
      float hash(vec2 p){ p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
      float noise(vec2 p){ vec2 i = floor(p), f = fract(p); f = f*f*(3.-2.*f); return mix(mix(hash(i), hash(i+vec2(1,0)), f.x), mix(hash(i+vec2(0,1)), hash(i+vec2(1,1)), f.x), f.y); }
      float fbm(vec2 p){ float s = 0., a = .5; for (int i = 0; i < 4; i++) { s += a * noise(p); p = p * 2.03 + 11.7; a *= .5; } return s; }
      void main(){ vec3 d = normalize(dir); float h = max(d.y, 0.);
        vec3 zenith = mix(mix(vec3(.09,.30,.72), vec3(.34,.50,.70), heat), mix(vec3(.30,.35,.40), vec3(.075,.095,.125), gloom), cloud);
        vec3 c = mix(horizon, zenith, pow(smoothstep(0., .75, h), .62));
        float s = max(dot(d, sun), 0.); c += vec3(1.,.72,.38) * (pow(s, 8.) * (.22 + .5 * heat) + pow(s, mix(700., 260., heat)) * 9.) * (1. - cloud * .92) * (1. - mist);
        vec2 q = d.xz / (h + .16) * 1.15 + time * .006;
        float n = fbm(q) * .72 + fbm(q * 2.7 + 4.) * .28, cover = smoothstep(mix(.52, .22, cloud), mix(.76, .58, cloud), n) * smoothstep(.015, .16, h);
        vec3 puff = mix(vec3(1.02,.98,.92), mix(vec3(.44,.47,.50), vec3(.17,.19,.225), gloom), cloud) * (.86 + .3 * fbm(q * 2.2 - .15));
        c = mix(c, puff, cover * .9 * (1. - .75 * heat * (1. - cloud))); c = mix(c, horizon, mist * (1. - .35 * h));
        c += flash * vec3(.62,.70,1.) * (.35 + .9 * n); gl_FragColor = vec4(c, 1.);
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

export function buildWorld(scene, renderer, textures, materials) {
  const wind = { value: 0 }, gust = { value: 0.35 }, random = randomFrom(2024);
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

  const stock = makeStock(textures, materials, swaying), sky = buildSky(), mountains = buildMountains();
  scene.add(sky.mesh, mountains.group);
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

  // Gerobak penghalang jalan.
  const cart = new T.Group(), box = new T.BoxGeometry(1, 1, 1);
  const cartPart = (geometry, material, x, y, z, sx, sy, sz, tilt = 0) => { const m = new T.Mesh(geometry, material); m.position.copy(at(x, y, z)); m.scale.set(sx, sz, sy); m.rotation.x = tilt; m.castShadow = m.receiveShadow = true; cart.add(m); };
  cartPart(box, stock.wood, 0, 0, 0.66, 1.6, 0.94, 0.08);
  for (const s of [-1, 1]) { cartPart(box, stock.wood, 0, s * 0.45, 0.88, 1.6, 0.05, 0.36); cartPart(box, stock.wood, 1.4, s * 0.32, 0.6, 1.5, 0.06, 0.06); const wheel = new T.Mesh(new T.TorusGeometry(0.42, 0.045, 8, 22), stock.wood); wheel.position.copy(at(0, s * 0.55, 0.45)); wheel.castShadow = true; cart.add(wheel); for (let k = 0; k < 3; k++) { const spoke = new T.Mesh(box, stock.wood); spoke.scale.set(0.82, 0.05, 0.04); spoke.rotation.z = (k * Math.PI) / 3; spoke.position.copy(wheel.position); cart.add(spoke); } }
  const hay = new T.Mesh(stock.crown, stock.plain(0xd0ab4a, 0.98, textures.thatch)); hay.position.y = 1.02; hay.scale.set(0.78, 0.62, 0.5); hay.castShadow = true; cart.add(hay);
  cart.visible = false; scene.add(cart);

  // Hujan sebagai garis tipis di sekitar kamera, miring mengikuti angin.
  const DROPS = 1500, drops = new Float32Array(DROPS * 6), falling = Array.from({ length: DROPS }, () => [random() * 26 - 13, random() * 16 - 7, random() * 26 - 13]);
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

  const state = { cloud: 0, rain: 0, wet: 0, fog: 0, gloom: 0, heat: 0, gale: 0, stormy: false }, looks = Weathers.map((_, i) => { const w = core.weather(i); return { cloud: w.cloud, rain: w.rain, fog: w.fog, gloom: w.lightning ? 1 : w.rain > 0.9 ? 0.45 : 0, heat: w.drain > 1.2 ? 1 : 0, lightning: w.lightning }; });
  const clear = new T.Color(0xc4e2ee), dull = new T.Color(0x98a3a8), black = new T.Color(0x46525b), milky = new T.Color(0xc6d1d1), dusty = new T.Color(0xf1dcae), glare = linear(1, 0.8, 0.52), noon = linear(1, 0.93, 0.8), horizon = new T.Color(), shadowSpot = new T.Vector3(), m4 = new T.Matrix4(), v4 = new T.Vector3(), one = new T.Vector3(1, 1, 1), still = new T.Quaternion(), warm = linear(1, 0.86, 0.66), cool = linear(0.8, 0.88, 0.96);

  const storm = buildStorm(scene, textures, (...args) => api.burst(...args));
  let land = null, shownLevel = -1, density = 1, fresh = true, bright = 0;

  const api = {
    state, sun,
    flashes: true, colorSafe: false, calm: false, // pilihan pemain
    onThunder: () => {},
    // Petir menyambar tempat yang sudah ditandai.
    strike(x, y, z, now) { storm.strike(x, y, z, now); },
    // Bangun daratan level yang sedang dipakai simulasi (core.start atau core.showLevel harus sudah dipanggil).
    show(level) {
      if (level === shownLevel) return false;
      land?.dispose(); land = buildLand(level, stock); shownLevel = level; scene.add(land.root); land.setDensity(density); api.reset();
      return true;
    },
    onAnimalCall: () => {},
    burst(kind, x, y, z, count, speed, size) {
      const p = puffs[kind];
      for (let i = 0; i < count && p.live.length < 60; i++) p.live.push({ x, y: z, z: y, vx: (Math.random() * 2 - 1) * speed, vy: (0.5 + Math.random()) * speed, vz: (Math.random() * 2 - 1) * speed, life: 0.4 + Math.random() * 0.4, size: size * (0.6 + Math.random() * 0.7) });
    },
    // Terapkan pilihan mutu dari graphics.js.
    setQuality(gfx) {
      density = { low: 0.3, medium: 0.65, high: 1 }[gfx.plants]; land?.setDensity(density);
      const size = { off: 0, low: 1024, medium: 2048, high: 2048, ultra: 4096 }[gfx.shadow]; sun.castShadow = size > 0;
      if (size && sun.shadow.mapSize.x !== size) { sun.shadow.mapSize.set(size, size); sun.shadow.map?.dispose(); sun.shadow.map = null; }
    },
    setHour() {},
    restore() {},
    grade(mood) { mood.sun.copy(sky.uniforms.sun.value); mood.haze = scene.fog.density; mood.exposure = 1; mood.shafts.setRGB(0.2, 0.18, 0.14).multiplyScalar(1 - state.cloud); },
    reset() { animals = []; animalsOut = false; fresh = true; for (const f of flocks) f.visible = false; storm.reset(); },
    // S = larik keadaan simulasi.
    update(S, time, dt, camera, focus) {
      const aim = looks[S[K.Sky]], ease = (a, b, k) => (fresh ? b : a + (b - a) * Math.min(1, dt * k));
      for (const name of ['cloud', 'fog', 'gloom', 'heat']) state[name] = ease(state[name], aim[name], 0.6);
      state.rain = ease(state.rain, aim.rain, 0.8); state.wet = S[K.Wetness]; state.stormy = aim.lightning; state.gale = ease(state.gale, clamp(Math.abs(S[K.Wind]) / 460, 0, 1), 3); fresh = false;
      const { cloud: c, fog, gloom, heat } = state; bright = api.flashes ? storm.flash * (api.calm ? 0.35 : 1) : 0;
      sun.intensity = mix(3.5, 0.8, c) * (1 - 0.5 * gloom) + 0.9 * heat + 2.4 * bright; sun.color.copy(warm).lerp(glare, heat * 0.7).lerp(cool, c);
      hemisphere.intensity = mix(0.55, 0.85, c) * (1 - 0.3 * gloom) + 0.15 * heat + 3.2 * bright; hemisphere.color.set(0xcfe2ff).lerp(noon, heat); scene.environmentIntensity = mix(0.5, 0.45, c) * (1 - 0.35 * gloom);
      horizon.copy(clear).lerp(dull, c).lerp(black, gloom * 0.72).lerp(milky, fog * (1 - gloom) * 0.85).lerp(dusty, heat * 0.6); scene.fog.color.copy(horizon); scene.fog.density = mix(0.0042, 0.0115, c) + 0.026 * fog + 0.002 * gloom;
      sky.uniforms.horizon.value.copy(horizon); sky.uniforms.cloud.value = c; sky.uniforms.gloom.value = gloom; sky.uniforms.mist.value = clamp(fog * 1.1 - 0.12, 0, 0.96); sky.uniforms.heat.value = heat; sky.uniforms.flash.value = bright; sky.uniforms.time.value = time;
      sky.mesh.position.copy(camera.position); mountains.group.position.set(camera.position.x, 0, camera.position.z);
      for (const { material, haze } of mountains.materials) material.color.setRGB(0.12, 0.24, 0.3).lerp(horizon, clamp(haze + c * 0.25 + fog * 0.7, 0, 1));
      land.groundMaterial.color.setScalar(mix(1, 0.62, state.wet)); land.groundMaterial.roughness = mix(0.96, 0.42, state.wet);
      const gusty = S[K.Event] === Event.Gust && S[K.Started] > 0;
      const gale = Math.max(state.gale, gusty ? 0.75 : 0), force = Math.max(gale, 0) * (gusty && Math.abs(S[K.Wind]) < 100 ? -S[K.Side] : Math.sign(S[K.Wind]) || 1);
      wind.value += dt * (1 + 2.1 * gale); gust.value = ease(gust.value, 0.1 + 0.12 * c + 0.36 * gale, 2);
      land.update(S, time, dt, camera, focus, gale, clamp(fog * 0.95 + gloom * 0.8 + (c - 0.6) * 0.6, 0, 1));
      storm.update(S, time, dt, camera, focus, { rain: state.rain, force, stormy: state.stormy, colorSafe: api.colorSafe, calm: api.calm, onFar: (far, x, y) => api.onThunder(far, x, y) });

      // Bayangan mengikuti rumah, dibulatkan ke kisi supaya tepinya tidak berkedip.
      shadowSpot.set(Math.round(focus.x * 2) / 2, 0, Math.round(focus.z * 2) / 2);
      sun.target.position.copy(shadowSpot); sun.position.copy(shadowSpot).addScaledVector(sky.uniforms.sun.value, 48);

      cart.visible = S[K.CartX] > 0 && S[K.Event] !== Event.Boulder;
      if (cart.visible) { const x = S[K.CartX], y = core.path(x) + S[K.CartSide] * 2.6; cart.position.copy(at(x, y, core.height(x, y))); cart.quaternion.copy(yawTurn(1.2)); }

      const active = Math.round(DROPS * state.rain);
      rain.visible = active > 4;
      if (rain.visible) {
        for (let i = 0; i < active; i++) {
          const d = falling[i], slant = force * 10; d[0] += 1.6 * dt; d[1] -= 17 * dt; d[2] += (0.8 + slant) * dt;
          if (d[1] < -7 || Math.abs(d[2]) > 16) { d[0] = Math.random() * 26 - 13; d[1] = d[1] < -7 ? 9 : Math.random() * 16 - 7; d[2] = Math.random() * 26 - 13; }
          const x = camera.position.x + d[0], y = camera.position.y + d[1], z = camera.position.z + d[2];
          const long = 0.45 + 0.25 * state.rain; drops.set([x, y, z, x - 0.09 * long, y + long, z - (0.05 + slant / 17) * long], i * 6);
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
