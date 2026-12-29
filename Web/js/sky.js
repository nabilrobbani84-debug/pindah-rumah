// Langit: gradasi menurut jam, matahari atau bulan, bintang, dan awan volumetrik yang dihitung lewat penelusuran sinar ke bidang
// kecil, sedikit demi sedikit tiap frame, lalu dibaca sebagai kubah. Dari langit ini juga dibuat cahaya lingkungan HDR.
import * as T from 'three';
import { linear, mix, smooth } from './kit.js';
import { air, share } from './air.js';

// Suasana tiap jam. sun: arah menuju matahari atau bulan (X depan, Y atas, Z kanan). dark: seberapa terang lampu dan jendela.
const way = (x, y, z) => new T.Vector3(x, y, z).normalize(), tint = (r, g, b) => new T.Color().setRGB(r, g, b, T.LinearSRGBColorSpace);
const HOURS = {
  day: { sun: way(-0.5, 0.62, -0.52), color: linear(1, 0.9, 0.74), power: 4.3, zenith: linear(0.075, 0.23, 0.62), horizon: linear(0.55, 0.74, 0.86), glow: linear(0.32, 0.26, 0.17), above: linear(0.5, 0.68, 1), below: linear(0.3, 0.24, 0.13), fill: 0.62, dark: 0, stars: 0, moon: 0, exposure: 1, saturation: 1.1, contrast: 1.04, shade: tint(0.004, 0.006, 0.016), light: tint(0.022, 0.013, -0.012), shafts: 0.1, haze: 1 },
  gold: { sun: way(0.76, 0.36, -0.55), color: linear(1, 0.74, 0.43), power: 4.4, zenith: linear(0.12, 0.27, 0.52), horizon: linear(0.7, 0.62, 0.46), glow: linear(0.72, 0.42, 0.15), above: linear(0.62, 0.7, 0.86), below: linear(0.32, 0.23, 0.11), fill: 0.78, dark: 0.12, stars: 0, moon: 0, exposure: 0.98, saturation: 1.08, contrast: 1.06, shade: tint(0.002, 0.006, 0.016), light: tint(0.026, 0.01, -0.02), shafts: 0.13, haze: 1.15 },
  dusk: { sun: way(0.72, 0.2, 0.66), color: linear(1, 0.52, 0.24), power: 4.2, zenith: linear(0.115, 0.16, 0.36), horizon: linear(0.74, 0.42, 0.26), glow: linear(0.95, 0.38, 0.1), above: linear(0.58, 0.5, 0.68), below: linear(0.3, 0.17, 0.09), fill: 0.9, dark: 0.75, stars: 0.08, moon: 0, exposure: 1, saturation: 1.05, contrast: 1.06, shade: tint(0.008, 0.002, 0.022), light: tint(0.026, 0.006, -0.018), shafts: 0.14, haze: 1.15 },
  twilight: { sun: way(0.74, 0.44, -0.5), color: linear(0.78, 0.8, 1), power: 1.7, zenith: linear(0.05, 0.06, 0.2), horizon: linear(0.31, 0.19, 0.28), glow: linear(0.24, 0.12, 0.17), above: linear(0.4, 0.42, 0.78), below: linear(0.13, 0.11, 0.11), fill: 0.95, dark: 1, stars: 0.75, moon: 1, exposure: 1.2, saturation: 0.98, contrast: 1.04, shade: tint(0.012, 0.002, 0.03), light: tint(0.016, 0.004, -0.004), shafts: 0.12, haze: 1.2 },
  night: { sun: way(0.58, 0.56, -0.58), color: linear(0.62, 0.76, 1), power: 1.7, zenith: linear(0.018, 0.034, 0.1), horizon: linear(0.085, 0.13, 0.21), glow: linear(0.09, 0.13, 0.2), above: linear(0.3, 0.44, 0.86), below: linear(0.08, 0.08, 0.1), fill: 0.86, dark: 1, stars: 1, moon: 1, exposure: 1.34, saturation: 0.94, contrast: 1.02, shade: tint(0.002, 0.008, 0.028), light: tint(0.012, 0.006, -0.006), shafts: 0.1, haze: 1 },
};
const BY_LEVEL = ['day', 'gold', 'gold', 'twilight', 'dusk'], CHOICE = { day: 'day', dusk: 'dusk', night: 'night' };

const NOISE3 = `
  float h3(vec3 p){ p = fract(p * .1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
  float value3(vec3 p, float w){ vec3 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f); vec3 a = mod(i, w), b = mod(i + 1., w);
    return mix(mix(mix(h3(a), h3(vec3(b.x, a.yz)), f.x), mix(h3(vec3(a.x, b.y, a.z)), h3(vec3(b.xy, a.z)), f.x), f.y), mix(mix(h3(vec3(a.xy, b.z)), h3(vec3(b.x, a.y, b.z)), f.x), mix(h3(vec3(a.x, b.yz)), h3(b), f.x), f.y), f.z); }
  float cell3(vec3 p, float w){ vec3 i = floor(p), f = fract(p); float r = 9.; for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec3 g = vec3(x, y, z), c = mod(i + g, w); vec3 d = g + vec3(h3(c), h3(c + 31.7), h3(c + 73.1)) - f; r = min(r, dot(d, d)); } return 1. - sqrt(min(r, 1.)); }`;
const FULL = 'out vec2 vUv; void main(){ vUv = uv; gl_Position = vec4(position.xy, 0., 1.); }';

export function buildSky(renderer) {
  const camera = new T.Camera(), stage = new T.Scene(), quad = new T.Mesh(new T.PlaneGeometry(2, 2)); quad.frustumCulled = false; stage.add(quad);
  const pass = (fragmentShader, uniforms) => new T.ShaderMaterial({ glslVersion: T.GLSL3, uniforms, vertexShader: FULL, fragmentShader: `precision highp float; precision highp sampler3D; in vec2 vUv; out vec4 outColor; ${fragmentShader}`, depthTest: false, depthWrite: false, toneMapped: false, blending: T.NoBlending });
  const draw = (material, target, layer = 0) => { const auto = renderer.autoClear; renderer.autoClear = false; quad.material = material; renderer.setRenderTarget(target, layer); renderer.render(stage, camera); renderer.setRenderTarget(null); renderer.autoClear = auto; };

  // Derau tiga dimensi 48 x 48 x 48: gumpalan besar di R, butiran kecil di G.
  const SIDE = 48, noise = new T.WebGL3DRenderTarget(SIDE, SIDE, SIDE, { depthBuffer: false, format: T.RGFormat, minFilter: T.LinearFilter, magFilter: T.LinearFilter, wrapS: T.RepeatWrapping, wrapT: T.RepeatWrapping }); noise.texture.wrapR = T.RepeatWrapping;
  const noiseMaterial = pass(`uniform float slice; ${NOISE3} void main(){ vec3 p = vec3(vUv, slice); float soft = value3(p * 4., 4.) * .5 + value3(p * 8., 8.) * .3 + value3(p * 16., 16.) * .2, lump = cell3(p * 4., 4.) * .6 + cell3(p * 8., 8.) * .4, fine = cell3(p * 8. + .5, 8.) * .55 + cell3(p * 16., 16.) * .45; outColor = vec4(clamp(mix(soft, lump, .5) * 1.2 - .04, 0., 1.), fine, 0., 1.); }`, { slice: { value: 0 } });
  const makeNoise = () => { for (let z = 0; z < SIDE; z++) { noiseMaterial.uniforms.slice.value = (z + 0.5) / SIDE; draw(noiseMaterial, noise, z); } };

  // Awan: R cahaya matahari yang sampai, G cahaya langit, A kerapatan. Mendatar = arah angin mata, tegak = akar tinggi pandang.
  const layers = [0, 1, 2].map(() => new T.WebGLRenderTarget(4, 4, { depthBuffer: false, wrapS: T.RepeatWrapping, minFilter: T.LinearFilter, magFilter: T.LinearFilter }));
  const cloudMaterial = pass(`uniform sampler3D noise; uniform vec3 sun; uniform float cover, drift, steps;
    float density(vec3 p, float t){ vec3 q = p * vec3(.115, .2, .115) + vec3(drift, 0., drift * .4); float shape = smoothstep(0., .16, t) * smoothstep(1., .3, t), body = texture(noise, q).r * .72 + texture(noise, q * .37 + .3).r * .5; float d = body * mix(.72, 1., shape) - (1.06 - cover); d *= shape; if (d <= 0.) return 0.; d -= (1. - texture(noise, q * 3.7).g) * .2 * (1. - smoothstep(0., .5, d)); return clamp(d * 5., 0., 1.); }
    void main(){ float up = vUv.y * vUv.y, a = vUv.x * 6.2831853, flat_ = sqrt(max(0., 1. - up * up)); vec3 d = vec3(cos(a) * flat_, up, sin(a) * flat_); float rise = sqrt(up * up + .0065), from = 1.5 / rise, to = 3.3 / rise, stride = (to - from) / steps, jitter = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715))));
      float through = 1., lit = 0., amb = 0.; vec3 side = normalize(vec3(sun.x, max(sun.y, .22), sun.z));
      for (int i = 0; i < 40; i++) { if (float(i) >= steps || through < .02) break; float t = (float(i) + jitter) / steps; vec3 p = vec3(d.x, 0., d.z) * (from + (to - from) * t); p.y = t * 1.8; float here = density(p, t); if (here <= 0.) continue;
        float shade = 0.; for (int k = 1; k <= 4; k++) { vec3 q = p + side * .11 * float(k * k) * .7; shade += density(q, clamp(q.y / 1.8, 0., 1.)); }
        float beam = max(exp(-shade * 1.35), .6 * exp(-shade * .35)), block = 1. - exp(-here * min(stride, .5) * 4.2); lit += through * block * beam * (1. - .5 * exp(-here * 5.)); amb += through * block * (.38 + .62 * t); through *= 1. - block; }
      float far = smoothstep(.015, .1, up); outColor = vec4(lit, amb, 0., 1. - through) * far; }`, { noise: { value: noise.texture }, sun: { value: new T.Vector3() }, cover: { value: 0.4 }, drift: { value: 0 }, steps: { value: 24 } });

  const uniforms = { cloudA: { value: layers[0].texture }, cloudB: { value: layers[1].texture }, noise: { value: noise.texture }, turn: { value: 0 }, sun: air.sun, sunColor: { value: new T.Color() }, zenith: { value: new T.Color() }, horizon: { value: new T.Color() }, glow: { value: new T.Color() }, ground: { value: new T.Color() }, ambient: { value: new T.Color() }, mist: { value: 0 }, overcast: { value: 0 }, flash: { value: 0 }, stars: { value: 0 }, moon: { value: 0 }, time: { value: 0 }, capture: { value: 0 } };
  const material = new T.ShaderMaterial({ uniforms, side: T.BackSide, depthWrite: false, fog: false,
    vertexShader: 'varying vec3 dir; void main(){ dir = position; vec4 p = projectionMatrix * mat4(mat3(modelViewMatrix)) * vec4(position, 1.); gl_Position = p.xyww; }',
    fragmentShader: `precision highp float; precision highp sampler3D; varying vec3 dir; uniform sampler2D cloudA, cloudB; uniform sampler3D noise; uniform vec3 sun, sunColor, zenith, horizon, glow, ground, ambient; uniform float turn, mist, overcast, flash, stars, moon, time, capture;
      ${NOISE3}
      void main(){ vec3 d = normalize(dir); float h = max(d.y, 0.), facing = max(dot(d, sun), 0.), side = max(dot(normalize(d.xz + 1e-5), normalize(sun.xz)), 0.), clear_ = (1. - overcast * .9) * (1. - mist * .75);
        vec3 c = mix(horizon, zenith, pow(smoothstep(0., .72, h), .58));
        c += glow * (pow(side, 3.) * exp(-h * 5.5) * .55 + pow(facing, 6.) * .3 + pow(facing, 40.) * .35) * clear_;
        if (stars > 0. && capture < .5) { vec3 g = d * 190., i = floor(g), f = fract(g) - .5; float s = h3(i), big = step(.9968, s); c += vec3(.8, .88, 1.) * big * smoothstep(.34, .0, length(f - (vec3(h3(i + 3.), h3(i + 5.), h3(i + 7.)) - .5) * .4)) * (.5 + 1.6 * h3(i + 11.)) * (.75 + .25 * sin(time * 2. + s * 900.)) * stars * clear_ * smoothstep(.02, .3, h); c += vec3(.05, .055, .09) * pow(texture(noise, d * .7).r, 3.) * stars * clear_ * smoothstep(.45, 0., abs(dot(d, normalize(vec3(.3, .45, .84))))); }
        if (capture < .5) { float disc = moon > .5 ? smoothstep(.99935, .99945, facing) : smoothstep(.99962, .99972, facing); vec3 face = moon > .5 ? vec3(1.7, 1.75, 1.85) * (.62 + .5 * texture(noise, d * 9.).r) : sunColor * 14.; c += face * disc * clear_; c += sunColor * pow(facing, moon > .5 ? 900. : 350.) * (moon > .5 ? .12 : 1.2) * clear_; }
        vec2 at = vec2(atan(d.z, d.x) / 6.2831853, sqrt(h)); vec4 k = mix(textureLod(cloudA, at, 0.), textureLod(cloudB, at, 0.), turn);
        float wisp = texture(noise, vec3(d.xz / (h + .12) * .55, time * .004)).g - .5; float body = clamp(k.a + wisp * .55 * k.a * (1. - k.a) * 2.4, 0., 1.);
        float forward = .72 + .5 * pow(facing, 3.) + 1.5 * pow(facing, 22.) * (1. - k.a * .7); vec3 puff = sunColor * k.r * forward * .36 + ambient * k.g * 1.05; puff = mix(puff, horizon * k.a, .72 * exp(-h * 7.)); if (k.a > .001) c = mix(c, puff / k.a, body * (1. - mist * .8));
        c = mix(c, horizon, mist * (1. - .3 * h)); c += flash * vec3(.62, .7, 1.) * (.3 + 1.1 * k.g);
        if (d.y < 0.) c = mix(horizon, ground, capture * smoothstep(0., -.18, d.y)); gl_FragColor = vec4(c, 1.);
        #include <tonemapping_fragment>
        #include <colorspace_fragment>
      }` });
  const mesh = new T.Mesh(new T.SphereGeometry(500, 48, 24), material); mesh.frustumCulled = false; mesh.renderOrder = 60; // setelah semua benda padat, jadi hanya bagian yang benar-benar terlihat yang dihitung

  let size = [512, 128], pieces = 16, piece = 0, shown = 0, whole = true, coverNow = 0.4, drift = 0;
  const sunSide = cloudMaterial.uniforms.sun.value;
  function slab(target, index, count) { const w = size[0] / count; target.scissorTest = true; target.scissor.set(Math.floor(index * w), 0, Math.ceil(w) + 1, size[1]); draw(cloudMaterial, target); }
  function bakeAll() { cloudMaterial.uniforms.cover.value = coverNow; cloudMaterial.uniforms.drift.value = drift; sunSide.copy(air.sun.value); for (const t of layers) { t.scissorTest = false; } draw(cloudMaterial, layers[shown]); uniforms.cloudA.value = uniforms.cloudB.value = layers[shown].texture; uniforms.turn.value = 1; piece = 0; whole = false; }
  const api = {
    mesh, uniforms, hour: HOURS.day, bytes: () => size[0] * size[1] * 4 * 3 + SIDE ** 3 * 2,
    pick(choice, level) { api.hour = HOURS[CHOICE[choice] ?? BY_LEVEL[level] ?? 'day']; whole = true; },
    // Mutu awan: ukuran bidang dan jumlah langkah sinar.
    setDetail(w, h, steps, count) { if (size[0] === w && cloudMaterial.uniforms.steps.value === steps && layers[0].width === w) return; size = [w, h]; pieces = count; cloudMaterial.uniforms.steps.value = steps; for (const t of layers) t.setSize(w, h); whole = true; },
    restore() { makeNoise(); whole = true; },
    // Awan baru dihitung sepotong tiap frame di bidang ketiga, lalu dibaurkan masuk selama potongan berikutnya dikerjakan.
    step(dt, cover, gale) {
      drift += dt * (0.0016 + 0.006 * gale); coverNow = cover; if (whole) { bakeAll(); return; }
      if (piece === 0) { cloudMaterial.uniforms.cover.value = cover; cloudMaterial.uniforms.drift.value = drift; sunSide.copy(air.sun.value); }
      const next = (shown + 1) % 3; slab(layers[next], piece++, pieces); uniforms.turn.value = Math.min(1, piece / pieces);
      if (piece >= pieces) { piece = 0; uniforms.cloudA.value = layers[shown].texture; uniforms.cloudB.value = layers[next].texture; shown = next; uniforms.turn.value = 0; }
    },
  };
  makeNoise();
  return api;
}

// Cahaya lingkungan HDR dari langit di atas dan warna tanah di bawah. Dibuat ulang hanya bila suasana berubah cukup jauh.
export function buildAmbience(renderer, scene, sky) {
  const maker = new T.PMREMGenerator(renderer), room = new T.Scene(), dome = new T.Mesh(sky.mesh.geometry, sky.mesh.material); room.add(dome);
  let current = null, spare = null, mark = [], fresh = true, waited = 9, job = null, camera = null;
  // Satu tahap per frame: enam sisi langit, lalu tingkat kekasaran satu per satu dengan penyaring milik PMREMGenerator. Hasilnya dipasang setelah
  // lengkap. Dua peta dipakai bergantian, jadi tidak ada memori baru yang dipesan setiap kali suasana berubah.
  function* refresh() {
    const { capture, flash } = sky.uniforms, draw = (work) => { const bright = flash.value; capture.value = 1; flash.value = 0; work(); capture.value = 0; flash.value = bright; renderer.setRenderTarget(null); };
    maker._setSize(api.size); if (spare && spare.width !== maker._cubeSize) { spare.dispose(); spare = null; } spare ??= maker._allocateTarget();
    const source = maker._getSourceTarget(true); if (camera?.renderTarget !== source) camera = new T.CubeCamera(1, 1000, source);
    yield; draw(() => camera.update(renderer, room));
    const { _ggxMaterial: rough, _integrationMaterial: rougher } = maker, last = spare.texture.mipmaps.length - 1, size = maker._cubeSize;
    rough.uniforms.envMap.value = rougher.uniforms.envMap.value = source.texture;
    for (let lod = 0; lod <= last; lod++) {
      yield; const roughness = T.PMREMGenerator.lodToRoughness(lod, last), soft = lod > last - 3, material = soft ? rougher : rough; material.uniforms.roughness.value = roughness;
      if (soft) rougher.uniforms.sourceLod.value = Math.log2(size / 16); else rough.uniforms.lodBias.value = roughness > 0 ? Math.log2(size) + 0.5 * Math.log2(6 / (256 * roughness ** 4)) + 0.5 : 0;
      maker._renderCube(spare, lod, material);
    }
    renderer.setRenderTarget(null);
  }
  const whole = () => { const { capture, flash } = sky.uniforms, bright = flash.value; capture.value = 1; flash.value = 0; current?.dispose(); current = maker.fromScene(room, 0, 1, 1000, { size: api.size }); capture.value = 0; flash.value = bright; scene.environment = current.texture; };
  const api = {
    size: 256, every: 0.8, // detik paling singkat antara dua pembaruan
    // signature: angka-angka yang menggambarkan suasana. force: suasananya melompat, jadi petanya harus benar di frame ini juga.
    update(dt, signature, force = false) {
      waited += dt; let off = fresh ? 9 : 0; for (let i = 0; i < signature.length; i++) off = Math.max(off, Math.abs(signature[i] - (mark[i] ?? 0)));
      if (force || !current) { if (off < 0.06 && current) return; job = null; fresh = false; waited = 0; mark = [...signature]; whole(); return; }
      if (!job) { if (off < 0.06 || waited < api.every) return; fresh = false; waited = 0; mark = [...signature]; job = refresh(); }
      if (job.next().done) { job = null; [current, spare] = [spare, current]; scene.environment = current.texture; }
    },
    reset() { fresh = true; },
    restore() { fresh = true; job = null; current?.dispose(); spare?.dispose(); current = spare = null; },
  };
  return api;
}

// Pegunungan: hamparan bukit sungguhan yang mengelilingi kamera, jadi mendapat cahaya, kabut, dan rimbun hutannya sendiri.
export function buildMountains(baker) {
  const AROUND = 288, OUT = 30, index = [];
  for (let i = 0; i < AROUND; i++) for (let j = 0; j < OUT - 1; j++) { const v = i * OUT + j; index.push(v, v + 1, v + OUT, v + 1, v + OUT + 1, v + OUT); }
  const material = new T.MeshStandardMaterial({ color: 0xffffff, roughness: 1 });
  material.onBeforeCompile = (shader) => {
    share(shader); shader.uniforms.layerMap = { value: baker.ground };
    shader.vertexShader = shader.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vSpot;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvSpot = position;');
    shader.fragmentShader = shader.fragmentShader.replace('#include <common>', '#include <common>\nprecision highp sampler2DArray; uniform sampler2DArray layerMap; varying vec3 vSpot;')
      .replace('#include <map_fragment>', `vec4 far1 = texture(layerMap, vec3(vSpot.xz * .021, 2.)), far2 = texture(layerMap, vec3(vSpot.zx * .0061 + vSpot.y * .004, 0.)); float crown = far1.r * .7 + far2.r * .5, bare = smoothstep(.62, .8, far2.r + .003 * vSpot.y);
        diffuseColor.rgb = mix(mix(vec3(.022, .055, .02), vec3(.085, .15, .045), crown), vec3(.2, .17, .12), bare * .5) * mix(.5, 1.25, crown);`)
      .replace('#include <normal_fragment_maps>', 'normal = normalize(normal + (viewMatrix * vec4((far1.y - .5) * 1.4, 0., (far1.z - .5) * 1.4, 0.)).xyz);');
  };
  material.customProgramCacheKey = () => 'gunung';
  const mesh = new T.Mesh(new T.BufferGeometry(), material); mesh.frustumCulled = false; mesh.renderOrder = 50;
  return {
    mesh,
    // sea: sisi kanan jalan berupa laut lepas, hanya tersisa pulau rendah. tall: pengali tinggi.
    // Dicicil seperti buildLand; hasilnya baru dipakai setelah diserahkan ke use().
    *shape(sea, tall) {
      const geometry = new T.BufferGeometry(), position = new Float32Array((AROUND + 1) * OUT * 3); geometry.setAttribute('position', new T.BufferAttribute(position, 3)); geometry.setIndex(index);
      const ridge = (x, z) => { let s = 0, a = 0.5, f = 0.0105; for (let k = 0; k < 5; k++) { s += a * (1 - Math.abs(Math.sin(x * f + 1.7 * k + 1.3 * Math.sin(z * f * 0.7 + k)) * Math.cos(z * f * 0.9 - 2.1 * k + 1.1 * Math.sin(x * f * 0.6)))); f *= 2.03; a *= 0.48; } return s; };
      for (let i = 0; i <= AROUND; i++) for (let j = 0; j < OUT; j++) {
        if (j === 0 && i % 12 === 0) yield;
        const a = (i / AROUND) * Math.PI * 2, t = j / (OUT - 1), r = 165 + 330 * t ** 1.25, x = Math.cos(a) * r, z = Math.sin(a) * r, open = sea ? smooth(-0.12, 0.2, Math.sin(a)) : 0, k = i === AROUND ? j : i * OUT + j, lift = smooth(0, 0.3, t) * (0.35 + 0.65 * smooth(0.25, 0.9, t)) * (1 - 0.55 * smooth(0.93, 1, t));
        const h = -14 + (24 + 92 * smooth(0.45, 1.05, ridge(x, z))) * lift * tall, isle = -14 + 34 * smooth(0.8, 1.05, ridge(x * 1.4 + 90, z * 1.4)) * smooth(0.55, 0.8, t); position.set(i === AROUND ? position.slice(k * 3, k * 3 + 3) : [x, mix(h, isle, open), z], (i * OUT + j) * 3);
      }
      yield; geometry.computeVertexNormals(); return geometry;
    },
    use(geometry) { mesh.geometry.dispose(); mesh.geometry = geometry; },
  };
}
