// Langit, cahaya, cuaca, percikan, dan hewan lewat. Daratannya dibangun land.js, satu level pada satu waktu.
import * as T from 'three';
import { core, K, Event, Weathers, BODIES, BODY_SIZE } from './core.js';
import { randomFrom } from './textures.js';
import { SunLight } from 'three/addons/lights/SunLight.js';
import { at, yawTurn, mix, clamp, smooth, linear, assetInstances, matrix, weather, metreUV } from './kit.js';
import { air, share } from './air.js';
import { buildSky, buildAmbience, buildMountains } from './sky.js';
import { buildWater } from './water.js';
import { buildPlants } from './plants.js';
import { buildLand, makeStock } from './land.js';
import { buildStorm } from './storm.js';

const EASED = ['cloud', 'fog', 'gloom', 'heat'];

// compile(root) menyiapkan program bahan di bawah root dan selesai saat semuanya siap dipakai.
export function buildWorld(scene, renderer, textures, materials, baker, behind, compile) {
  const wind = { value: 0 }, gust = { value: 0.35 }, random = randomFrom(2024);
  const water = buildWater(textures, baker, behind, weather), stock = makeStock(textures, materials, buildPlants(materials, wind, gust), baker, water), sky = buildSky(renderer), mountains = buildMountains(baker), ambience = buildAmbience(renderer, scene, sky);
  scene.add(sky.mesh, mountains.mesh); scene.fog = new T.FogExp2(0xffffff, 0.0075);
  // Dua cara membuat bayangan: satu peta di sekitar rumah untuk perangkat ringan, atau peta bertingkat yang mengikuti pandangan.
  const lone = new T.DirectionalLight(0xffffff, 3), cascade = new SunLight(0xffffff, 3), suns = [lone, cascade], hemisphere = new T.HemisphereLight(0xcfe2ff, 0x6b5b38, 0.9);
  Object.assign(lone.shadow.camera, { left: -22, right: 22, top: 22, bottom: -22, near: 5, far: 95 }); lone.shadow.bias = -0.0006; lone.shadow.normalBias = 0.035; lone.shadow.radius = 1.6;
  cascade.shadow.camera.near = 0.5; cascade.shadow.camera.far = 80; cascade.shadow.bias = -0.0004; cascade.shadow.normalBias = 0.05; cascade.shadow.radius = 2.2; cascade.visible = false;
  // Cahaya lampu jalan: beberapa titik cahaya dipindah-pindah ke lampu terdekat dari rumah.
  const lamps = Array.from({ length: 3 }, () => new T.PointLight(0xff9a45, 0, 11, 1.5)); scene.add(...suns, lone.target, hemisphere, ...lamps);

  // Gerobak penghalang jalan.
  const cart = new T.Group(), box = new T.BoxGeometry(1, 1, 1);
  const cartPart = (geometry, material, x, y, z, sx, sy, sz, tilt = 0) => { const m = new T.Mesh(geometry, material); m.position.copy(at(x, y, z)); m.scale.set(sx, sz, sy); m.rotation.x = tilt; m.castShadow = m.receiveShadow = true; cart.add(m); };
  metreUV(box); cartPart(box, stock.wood, 0, 0, 0.66, 1.6, 0.94, 0.08);
  for (const s of [-1, 1]) { cartPart(box, stock.wood, 0, s * 0.45, 0.88, 1.6, 0.05, 0.36); cartPart(box, stock.wood, 1.4, s * 0.32, 0.6, 1.5, 0.06, 0.06); const wheel = new T.Mesh(new T.TorusGeometry(0.42, 0.045, 8, 22), stock.wood); wheel.position.copy(at(0, s * 0.55, 0.45)); wheel.castShadow = true; cart.add(wheel); for (let k = 0; k < 3; k++) { const spoke = new T.Mesh(box, stock.wood); spoke.scale.set(0.82, 0.05, 0.04); spoke.rotation.z = (k * Math.PI) / 3; spoke.position.copy(wheel.position); cart.add(spoke); } }
  const hay = new T.Mesh(new T.SphereGeometry(1, 20, 14), stock.plain(0xd0ab4a, 0.98, 'thatch')); hay.position.y = 1.02; hay.scale.set(0.78, 0.62, 0.5); hay.castShadow = true; cart.add(hay);
  cart.visible = false; scene.add(cart);

  // Hujan sebagai garis tipis di sekitar kamera, miring mengikuti angin.
  // Letak awalnya tetap; jatuhnya dihitung kartu grafis dari satu angka geseran, jadi tidak ada yang dikirim ulang setiap frame.
  const DROPS = 1500, seeds = new Float32Array(DROPS * 6), fallen = { value: new T.Vector3() }, lean = { value: new T.Vector3() }, eyeAt = { value: new T.Vector3() };
  for (let i = 0; i < DROPS; i++) { const seed = [random() * 26, random() * 16, random() * 26]; seeds.set(seed, i * 6); seeds.set(seed, i * 6 + 3); }
  const rain = new T.LineSegments(new T.BufferGeometry(), new T.LineBasicMaterial({ color: 0xcfdde4, transparent: true, opacity: 0.42, fog: false }));
  rain.material.onBeforeCompile = (shader) => {
    share(shader); Object.assign(shader.uniforms, { fallen, lean, eyeAt });
    shader.vertexShader = shader.vertexShader.replace('#include <common>', '#include <common>\nuniform vec3 fallen, lean, eyeAt;').replace('#include <begin_vertex>', 'vec3 transformed = eyeAt + mod(position + fallen, vec3(26., 16., 26.)) - vec3(13., 7., 13.) + lean * float(gl_VertexID & 1);');
  };
  rain.material.customProgramCacheKey = () => 'hujan'; rain.geometry.setAttribute('position', new T.BufferAttribute(seeds, 3)); rain.frustumCulled = false; rain.visible = false; scene.add(rain);

  // Percikan: debu, lumpur, air, bulu.
  const KINDS = { dust: [0xc9b08a, 0.42, true], mud: [0x4a3320, 1, false], water: [0xd5e6ea, 0.8, false], feather: [0xeee2cc, 0.95, true] }, puffs = {}, clouds = [];
  for (const [name, [color, opacity, floaty]] of Object.entries(KINDS)) {
    // Debu dan air berupa gumpalan lembut yang selalu menghadap kamera; lumpur dan bulu berupa butiran.
    const airy = name === 'dust' || name === 'water';
    const mesh = new T.InstancedMesh(airy ? new T.PlaneGeometry(3.4, 3.4) : new T.IcosahedronGeometry(1, 1), new T.MeshLambertMaterial({ color, map: airy ? textures.puff : null, transparent: airy, opacity, depthWrite: !airy }), 60);
    mesh.frustumCulled = false; mesh.count = 0; mesh.visible = false; mesh.instanceMatrix.setUsage(T.DynamicDrawUsage); scene.add(mesh);
    puffs[name] = { mesh, floaty, airy, count: 0, live: Array.from({ length: 60 }, () => ({ x: 0, y: 0, z: 0, vx: 0, vy: 0, vz: 0, life: 0, size: 0 })) }; clouds.push(puffs[name]); // enam puluh butir yang dipakai bergantian
  }

  // Ayam dan bebek.
  const flocks = ['SM_Ayam', 'SM_Bebek'].map((name) => { const group = assetInstances(name, materials, Array.from({ length: 7 }, () => matrix(new T.Vector3(), undefined, 0))); group.children.forEach((m) => { m.frustumCulled = false; }); group.visible = false; scene.add(group); return group; });
  let animals = [], animalsOut = false;

  const state = { cloud: 0, rain: 0, wet: 0, fog: 0, gloom: 0, heat: 0, gale: 0, stormy: false }, looks = Weathers.map((_, i) => { const w = core.weather(i); return { cloud: w.cloud, rain: w.rain, fog: w.fog, gloom: w.lightning ? 1 : w.rain > 0.9 ? 0.45 : 0, heat: w.drain > 1.2 ? 1 : 0, lightning: w.lightning }; });
  const shadowSpot = new T.Vector3(), m4 = new T.Matrix4(), v4 = new T.Vector3(), one = new T.Vector3(1, 1, 1), size = new T.Vector3(), still = new T.Quaternion(), cool = linear(0.8, 0.88, 0.96), glare = linear(1, 0.8, 0.52), dusty = linear(0.86, 0.68, 0.4), horizon = new T.Color(), over = new T.Color(), color = new T.Color(), turn = new T.Quaternion();
  const light = (c) => 0.2126 * c.r + 0.7152 * c.g + 0.0722 * c.b, grey = (out, c, amount, strength) => { const l = light(c); return out.setRGB(mix(c.r, l * 0.95, amount) * strength, mix(c.g, l, amount) * strength, mix(c.b, l * 1.05, amount) * strength, T.LinearSRGBColorSpace); };

  const storm = buildStorm(scene, textures, (...args) => api.burst(...args), materials.M_Batu);
  // ---- Pembuatan daratan yang dicicil. Level lama tetap tampil dan dimainkan sampai yang baru benar-benar siap digambar.
  const nursery = new T.Scene(), tiny = new T.WebGLRenderTarget(1, 1), wide = new T.OrthographicCamera(-2000, 2000, 2000, -2000, -2000, 2000); nursery.overrideMaterial = new T.MeshBasicMaterial({ colorWrite: false, depthWrite: false, depthTest: false }); tiny.depthBuffer = false;
  const REST = Symbol('istirahat'); let draft = null;
  function* raise(job) {
    let made = null, hills = null;
    try {
      made = yield* buildLand(job.level, stock, weather); made.soil.setRich(rich); hills = yield* mountains.shape(!!made.theme.ships, made.theme.pines ? 1.5 : 1);
      if (!job.hurry) {
        // Program bahan yang belum pernah dipakai disiapkan di latar, lalu bentuknya dikirim ke kartu grafis satu per satu, jadi tidak ada yang tersisa untuk frame pertama.
        const shaders = { ready: false }, done = () => { shaders.ready = true; }; compile(made.root).then(done, done);
        while (!shaders.ready && !job.hurry) yield REST;
        const parts = [...made.root.children], show = parts.map((part) => part.visible); nursery.add(made.root); for (const part of parts) part.visible = false;
        for (let i = 0; i < parts.length && !job.hurry; i++) { parts[i].visible = true; prime(parts[i]); parts[i].visible = false; yield; }
        parts.forEach((part, i) => { part.visible = show[i]; }); made.root.removeFromParent();
      }
      const out = { land: made, hills }; made = null; return out;
    } finally { made?.dispose(); if (made) hills?.dispose(); }
  }
  function prime(part) {
    const counts = []; part.traverse((o) => { if (o.isInstancedMesh) { counts.push(o, o.count); o.count = 0; } }); // cukup dikirim, tidak perlu digambar
    renderer.setRenderTarget(tiny); renderer.render(nursery, wide); renderer.setRenderTarget(null);
    for (let i = 0; i < counts.length; i += 2) counts[i].count = counts[i + 1];
  }
  // Lanjutkan pekerjaan sampai waktunya habis. Medan dijawab dari rancangan hanya selama potongan ini berjalan.
  function advance(until) {
    core.draft(draft.level);
    try { do { const { done, value } = draft.steps.next(); if (done) { draft.made = value; draft.progress = 1; return; } if (value === REST) return; if (value) draft.progress = value * 0.96; } while (performance.now() < until); }
    finally { core.draft(-1); }
  }
  function drop() { if (draft?.made) { draft.made.land.dispose(); draft.made.hills.dispose(); } else draft?.steps.return(); draft = null; }

  let land = null, shownLevel = -1, density = 1, fresh = true, bright = 0, hour = 'auto', dark = 0, rich = true;

  // Tiga lampu terdekat dari rumah yang benar-benar menerangi sekitarnya; terangnya pudar sebelum berpindah.
  const nearest = lamps.map(() => ({ spot: null, gap: 0 }));
  function lightUp(focus, time) {
    for (const n of nearest) { n.spot = null; n.gap = Infinity; }
    if (dark > 0.2) for (const spot of land.lamps) {
      const gap = Math.hypot(spot.x - focus.x, spot.z - focus.z); let i = nearest.length; while (i > 0 && gap < nearest[i - 1].gap) i--; if (i === nearest.length) continue;
      for (let k = nearest.length - 1; k > i; k--) { nearest[k].spot = nearest[k - 1].spot; nearest[k].gap = nearest[k - 1].gap; } nearest[i].spot = spot; nearest[i].gap = gap;
    }
    for (let i = 0; i < lamps.length; i++) { const { spot, gap } = nearest[i]; lamps[i].intensity = spot ? 26 * smooth(0.2, 0.9, dark) * smooth(30, 17, gap) * (0.94 + 0.06 * Math.sin(time * 9 + i * 2)) : 0; if (spot) lamps[i].position.copy(spot); }
  }
  // Lingkar riak di sekitar tiang rumah dan kaki yang terendam.
  const posts = Array.from({ length: 6 }, (_, i) => core.post(i)), poles = water.poles; function ripples(S) {
    let n = 0; const q = turn.set(-S[K.Rot + 1], -S[K.Rot + 3], -S[K.Rot + 2], S[K.Rot]);
    for (const post of posts) { v4.set(post[0], -1.75, post[1]).applyQuaternion(q); const x = v4.x + S[K.Pos], y = v4.z + S[K.Pos + 1], z = v4.y + S[K.Pos + 2], here = core.probe(x, y); if (here.water > 0.03 && z < here.height + here.water + 0.02) poles[n++].set(x, y, 0.85, 0.12); }
    for (let i = 0; i < 9 && n < poles.length; i++) { const o = BODIES + i * BODY_SIZE; if (!S[o]) continue; const x = S[o + 8], y = S[o + 9], here = core.probe(x, y); if (here.water > 0.05 && S[o + 10] < here.height + here.water + 1.1) poles[n++].set(x, y, 0.8, 0.2); }
    while (n < poles.length) poles[n++].set(0, 0, 0, 1);
  }

  // Bayangan jauh hampir tidak berubah antarframe. Selama kamera nyaris diam ia digambar berselang satu frame; bayangan dekat, tempat rumah dan
  // semua pemikul berada, tetap digambar setiap frame. Bagian jauh di peta bayangan dilindungi gunting supaya isinya tidak ikut terhapus.
  const { shadow } = cascade, fit = shadow.updateMatrices.bind(shadow), farMatrix = new T.Matrix4(), farEye = new T.Vector3(), farTurn = new T.Quaternion(), farSun = new T.Vector3(); let farDue = true, waited = 0;
  shadow.getViewportCount = () => (farDue ? 2 : 1);
  shadow.updateMatrices = (sun, camera) => {
    farMatrix.copy(shadow.getMatrix(1)); fit(sun, camera); if (!farDue) shadow.getMatrix(1).copy(farMatrix);
    shadow.map.scissorTest = !farDue; shadow.map.scissor.set(0, 0, shadow.mapSize.x, shadow.mapSize.y);
  };
  function planShadows(camera, jump) {
    if (!cascade.castShadow) return;
    waited = farDue ? 0 : waited + 1; farDue = jump || waited >= (api.relief ? 2 : 1) || !shadow.map || farEye.distanceToSquared(camera.position) > 0.12 || farTurn.angleTo(camera.quaternion) > (api.relief ? 0.03 : 0.005) || farSun.distanceToSquared(cascade.position) > 1e-6;
    if (farDue) { farEye.copy(camera.position); farTurn.copy(camera.quaternion); farSun.copy(cascade.position); }
  }

  const api = {
    state,
    get dark() { return dark; }, bytes: () => baker.bytes + sky.bytes() + suns.reduce((sum, l) => sum + (l.visible && l.castShadow ? l.shadow.mapSize.x * l.shadow.mapSize.y * (l === cascade ? 8 : 4) : 0), 0),
    flashes: true, colorSafe: false, calm: false, // pilihan pemain
    relief: false, // kebijakan adaptif sedang meringankan pekerjaan: bayangan jauh dan peta suasana diperbarui lebih jarang
    onThunder: () => {},
    // Petir menyambar tempat yang sudah ditandai.
    strike(x, y, z, now) { storm.strike(x, y, z, now); },
    // Bangun daratan level yang sedang dipakai simulasi (core.start atau core.showLevel harus sudah dipanggil).
    // Bila sudah disiapkan lewat prepare, pergantiannya terjadi seketika; bila belum, sisanya dikerjakan sekaligus di sini.
    show(level) {
      if (level === shownLevel) return false;
      api.prepare(level); while (!draft.made) { draft.hurry = true; advance(Infinity); }
      const { land: next, hills } = draft.made; draft = null;
      land?.dispose(); land = next; shownLevel = level; scene.add(land.root); land.setDensity(density); land.soil.setRich(rich); mountains.use(hills); sky.pick(hour, core.look(level)); api.reset();
      return true;
    },
    // Mulai menyiapkan daratan level lain di latar; work(ms) mengerjakannya paling lama ms milidetik, dipanggil sekali per frame.
    prepare(level) { if (level === shownLevel || draft?.level === level) return; drop(); draft = { level, made: null, hurry: false, progress: 0 }; draft.steps = raise(draft); },
    work(ms) { if (draft && !draft.made) advance(performance.now() + ms); },
    get place() { return shownLevel; },
    ready: (level) => level === shownLevel || (draft?.level === level && !!draft.made),
    get progress() { return draft ? draft.progress : 1; }, get preparing() { return !!draft && !draft.made; }, get pending() { return !!draft; },
    onAnimalCall: () => {},
    burst(kind, x, y, z, count, speed, size) {
      const p = puffs[kind];
      for (let i = 0; i < count && p.count < p.live.length; i++) {
        const d = p.live[p.count++]; d.x = x; d.y = z; d.z = y; d.vx = (Math.random() * 2 - 1) * speed; d.vy = (0.5 + Math.random()) * speed; d.vz = (Math.random() * 2 - 1) * speed; d.life = 0.4 + Math.random() * 0.4; d.size = size * (0.6 + Math.random() * 0.7);
      }
    },
    // Terapkan pilihan mutu dari graphics.js.
    setQuality(gfx) {
      density = { low: 0.22, medium: 0.35, high: 1 }[gfx.plants]; land?.setDensity(density); if (draft && !draft.made) { const { level } = draft; drop(); api.prepare(level); } // bahan yang setengah jadi dibuat ulang dengan mutu baru
      baker.setLevel(gfx.texture); rich = baker.rich; baker.dress(scene); if (draft?.made) { baker.dress(draft.made.land.root); draft.made.land.soil.setRich(rich); } land?.soil.setRich(rich);
      const cascaded = gfx.shadow === 'high' || gfx.shadow === 'ultra', size = Math.min({ off: 0, low: 1024, medium: 2048, high: 2048, ultra: 4096 }[gfx.shadow], renderer.capabilities.maxTextureSize / 2);
      cascade.visible = cascaded; lone.visible = !cascaded; lone.castShadow = !cascaded && size > 0; cascade.castShadow = cascaded; cascade.shadow.camera.far = gfx.shadow === 'ultra' ? 120 : 80;
      const { shadow } = cascaded ? cascade : lone; if (size && shadow.mapSize.x !== size) { shadow.mapSize.set(size, size); shadow.map?.dispose(); shadow.map = null; }
      const idle = (cascaded ? lone : cascade).shadow; idle.map?.dispose(); idle.map = null;
      const fine = gfx.post === 'ultra' ? 2 : gfx.post === 'medium' ? 1 : 0; sky.setDetail(...[[512, 128, 14, 12], [1024, 256, 22, 24], [2048, 512, 32, 40]][fine]); ambience.size = fine ? 256 : 128; ambience.reset();
      lamps.forEach((lamp, i) => { lamp.visible = i < [1, 3, 3][fine]; });
    },
    // Jam yang dipilih pemain: auto (khas tiap level), day, dusk, atau night. Hanya mengubah gambar.
    setHour(choice) { if (choice === hour) return; hour = choice; if (shownLevel >= 0) sky.pick(hour, core.look(shownLevel)); fresh = true; ambience.reset(); },
    // Setelah kartu grafis mengosongkan memorinya, semua hasil bakaran dibuat ulang.
    restore() { baker.rebake(); sky.restore(); ambience.restore(); farDue = true; },
    grade(mood) {
      const h = sky.hour, { cloud, fog } = state, open = (1 - cloud * 0.92) * (1 - fog * 0.6); mood.sun.copy(h.sun); mood.haze = scene.fog.density; mood.exposure = h.exposure * mix(1, 1.08, cloud); mood.saturation = mix(h.saturation, 1.02, cloud); mood.contrast = h.contrast;
      mood.dark.copy(h.shade); mood.light.copy(h.light).multiplyScalar(1 - 0.7 * cloud); mood.shafts.copy(h.color).multiplyScalar(h.shafts * open);
    },
    reset() { animals = []; animalsOut = false; fresh = true; for (const f of flocks) f.visible = false; storm.reset(); },
    // S = larik keadaan simulasi.
    update(S, time, dt, camera, focus) {
      const aim = looks[S[K.Sky]], ease = (a, b, k) => (fresh ? b : a + (b - a) * Math.min(1, dt * k));
      for (const name of EASED) state[name] = ease(state[name], aim[name], 0.6);
      state.rain = ease(state.rain, aim.rain, 0.8); state.wet = S[K.Wetness]; weather.soak.value = Math.max(state.wet, state.rain * 0.5); weather.rain.value = state.rain; weather.time.value = time % 600; state.stormy = aim.lightning; state.gale = ease(state.gale, clamp(Math.abs(S[K.Wind]) / 460, 0, 1), 3); const jump = fresh; fresh = false;
      const { cloud: c, fog, gloom, heat } = state; bright = api.flashes ? storm.flash * (api.calm ? 0.35 : 1) : 0;
      const h = sky.hour, night = h.moon, u = sky.uniforms;
      for (const sun of suns) { sun.intensity = h.power * mix(1, night ? 0.5 : 0.2, c) * (1 - 0.45 * gloom) * (1 - 0.35 * fog) * (1 + 0.2 * heat) + 2.4 * bright; sun.color.copy(h.color).lerp(glare, heat * 0.5).lerp(cool, c * (night ? 0.3 : 0.85)); }
      hemisphere.color.copy(h.above).lerp(cool, c * 0.6); hemisphere.groundColor.copy(h.below); hemisphere.intensity = h.fill * mix(1, 1.15, c) * (1 - 0.3 * gloom) + 3.2 * bright; scene.environmentIntensity = 0.62;
      // Mendung memucatkan warna langit, badai menggelapkannya, kabut memutihkannya, terik mendebukannya.
      grey(over, h.horizon, 0.75, mix(0.78, 0.4, gloom)); horizon.copy(h.horizon).lerp(over, c); grey(over, h.horizon, 0.55, 1.05); horizon.lerp(over, fog * (1 - gloom) * 0.85); horizon.lerp(color.copy(dusty).multiplyScalar(light(h.horizon) / light(dusty)), heat * 0.6);
      u.horizon.value.copy(horizon); u.zenith.value.copy(h.zenith).lerp(grey(over, horizon, 0.4, 0.55), c * 0.9); u.sunColor.value.copy(h.color).multiplyScalar(mix(night ? 0.5 : 2.6, night ? 0.22 : 0.9, c) * (1 - 0.6 * gloom)); u.ambient.value.copy(h.above).multiplyScalar(light(h.horizon) * mix(1.15, 0.8, c) * (1 - 0.45 * gloom)); u.ground.value.copy(h.below).multiplyScalar(light(h.horizon) * 1.2);
      air.sun.value.copy(h.sun); air.beam.value.copy(cascade.color).multiplyScalar(cascade.intensity * (1 - 0.8 * c)); air.glow.value.copy(h.glow).multiplyScalar((1 - c * 0.9) * (1 - fog * 0.5)); u.glow.value.copy(h.glow); air.low.value.x = (0.0035 * (h.haze - 0.6) + 0.004 * state.rain) * (1 - 0.5 * heat) + 0.012 * fog;
      scene.fog.color.copy(horizon); scene.fog.density = mix(0.0036 * h.haze, 0.0098, c) + 0.024 * fog + 0.002 * gloom;
      u.overcast.value = c; u.mist.value = clamp(fog * 1.1 - 0.12, 0, 0.96); u.flash.value = bright; u.time.value = time; u.stars.value = h.stars; u.moon.value = h.moon;
      sky.mesh.position.copy(camera.position); mountains.mesh.position.set(camera.position.x, 0, camera.position.z);
      dark = Math.max(h.dark, clamp(fog * 0.95 + gloom * 0.8 + (c - 0.6) * 0.6, 0, 1)); { const lit = smooth(0.3, 0.85, dark) * (0.94 + 0.06 * Math.sin(time * 7.3) * Math.sin(time * 3.1)); materials.glow.color.setRGB(1.55 * lit, 0.62 * lit, 0.13 * lit); } sky.step(dt, mix(0.42, 0.94, c), state.gale); ambience.update(dt, [c, gloom, heat, fog, light(h.horizon) * 3, h.sun.x], jump);
      const gusty = S[K.Event] === Event.Gust && S[K.Started] > 0;
      const gale = Math.max(state.gale, gusty ? 0.75 : 0), force = Math.max(gale, 0) * (gusty && Math.abs(S[K.Wind]) < 100 ? -S[K.Side] : Math.sign(S[K.Wind]) || 1);
      wind.value += dt * (1 + 2.1 * gale); gust.value = ease(gust.value, 0.1 + 0.12 * c + 0.36 * gale, 2);
      land.update(S, time, dt, camera, focus, gale, dark); lightUp(focus, time); ripples(S); water.update(camera);
      storm.update(S, time, dt, camera, focus, { rain: state.rain, force, stormy: state.stormy, colorSafe: api.colorSafe, calm: api.calm, onFar: (far, x, y) => api.onThunder(far, x, y) });

      // Bayangan mengikuti rumah, dibulatkan ke kisi supaya tepinya tidak berkedip.
      shadowSpot.set(Math.round(focus.x * 2) / 2, 0, Math.round(focus.z * 2) / 2);
      lone.target.position.copy(shadowSpot); lone.position.copy(shadowSpot).addScaledVector(h.sun, 48); cascade.position.copy(h.sun); planShadows(camera, jump); ambience.every = api.relief ? 1.6 : 0.8;

      cart.visible = S[K.CartX] > 0 && S[K.Event] !== Event.Boulder;
      if (cart.visible) { const x = S[K.CartX], y = core.path(x) + S[K.CartSide] * 2.6; cart.position.copy(at(x, y, core.height(x, y))); cart.quaternion.copy(yawTurn(1.2)); }

      const active = Math.round(DROPS * state.rain);
      rain.visible = active > 4;
      if (rain.visible) {
        const f = fallen.value, slant = force * 10, long = 0.45 + 0.25 * state.rain; f.set((f.x + 1.6 * dt) % 26, (f.y - 17 * dt) % 16, (f.z + (0.8 + slant) * dt) % 26);
        lean.value.set(-0.09 * long, long, -(0.05 + slant / 17) * long); eyeAt.value.copy(camera.position); rain.geometry.setDrawRange(0, active * 2);
      }

      for (const p of clouds) {
        let n = 0; p.mesh.visible = p.count > 0;
        for (let i = 0; i < p.count; i++) {
          const d = p.live[i]; if ((d.life -= dt) <= 0) continue;
          p.live[i] = p.live[n]; p.live[n] = d; // yang masih hidup dirapatkan ke depan
          d.vy += (p.floaty ? -0.6 : -9) * dt;
          if (p.floaty) { const k = Math.exp(-3 * dt); d.vx *= k; d.vy *= k; d.vz *= k; }
          d.x += d.vx * dt; d.y += d.vy * dt; d.z += d.vz * dt;
          const s = d.size * (p.floaty ? 1.6 - d.life : 1) * Math.min(1, d.life * 5);
          p.mesh.setMatrixAt(n++, m4.compose(v4.set(d.x, d.y, d.z), p.airy ? camera.quaternion : still, size.set(s, s, s)));
        }
        if (p.count) p.mesh.instanceMatrix.needsUpdate = true;
        p.count = p.mesh.count = n;
      }

      const event = S[K.Event], want = S[K.Started] > 0 && (event === Event.Chicken || event === Event.Ducks), hx = S[K.Pos], hy = S[K.Pos + 1];
      if (want && !animalsOut) animals = Array.from({ length: 7 }, (_, i) => ({ duck: event === Event.Ducks ? 1 : 0, x: hx + 1.8 + (Math.random() * 5.2 - 2.6), y: hy + S[K.Side] * (6.5 + 0.7 * i), vx: 0.4 + Math.random() * 0.8, vy: -S[K.Side] * (1.7 + Math.random() * 0.9), phase: i, call: Math.random() * 1.5 }));
      animalsOut = want;
      if (animals.length) for (let kind = 0; kind < 2; kind++) {
        const flock = flocks[kind]; let n = 0;
        for (const a of animals) {
          if (a.duck !== kind || Math.hypot(a.x - hx, a.y - hy) >= 25) continue;
          a.x += a.vx * dt; a.y += a.vy * dt; a.phase += dt * 16; a.call -= dt;
          const { height: z, water } = core.probe(a.x, a.y);
          if (a.call <= 0) { a.call = 0.8 + Math.random() * 1.6; api.onAnimalCall(kind, a.x, a.y, z); if (!kind) api.burst('feather', a.x, a.y, z + 0.25, 2, 0.6, 0.03); }
          m4.compose(v4.set(a.x, z + Math.max(0, water - 0.12) + 0.03 * Math.abs(Math.sin(a.phase)), a.y), yawTurn(Math.atan2(a.vy, a.vx) + 0.08 * Math.sin(a.phase)), one);
          for (const mesh of flock.children) mesh.setMatrixAt(n, m4);
          n++;
        }
        flock.visible = n > 0; for (const mesh of flock.children) { mesh.count = n; mesh.instanceMatrix.needsUpdate = true; }
      }
    },
  };
  return api;
}
