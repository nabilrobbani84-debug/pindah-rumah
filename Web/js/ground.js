// Tanah: tinggi dan warnanya dibaca dari simulasi, lalu lima lapisan (tanah, rumput, lumpur, pasir, kerikil) dibaurkan menurut
// tinggi butirnya, jadi peralihannya bergerigi alami. Saat basah ia menggelap, mengilap, dan bergenang di tempat rendah.
import * as T from 'three';
import { core } from './core.js';
import { smooth, linear } from './kit.js';
import { share } from './air.js';

// Pola riak dari tetes hujan, dipakai tanah yang tergenang dan permukaan air.
export const DROPS = `
  float dropHash(vec2 p){ vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
  vec2 dropRings(vec2 p, float time){ vec2 s = vec2(0.); for (int i = 0; i < 2; i++) { vec2 q = p * (2.4 + 1.7 * float(i)) + 7. * float(i), c = floor(q); float t = time * 1.5 + dropHash(c) * 9., n = floor(t); t -= n; vec2 d = fract(q) - .5 - (vec2(dropHash(c + n), dropHash(c - n)) - .5) * .5; float l = length(d); s += d / max(l, .02) * sin((l - t * .42) * 70.) * smoothstep(.09, 0., abs(l - t * .42)) * (1. - t); } return s; }`;

export function groundHeight(theme, shape, x, y) {
  const far = Math.abs(y - (theme.center?.(x) ?? 0)), dry = 1 - theme.wet(x, y), ends = smooth(-22, -70, x) + smooth(shape.goal + 30, shape.goal + 79, x);
  const rim = smooth(20, 33, far) * (2.2 + 1.2 * Math.sin(x * 0.07) + 0.6 * Math.sin(x * 0.19 + y));
  const hills = smooth(30, 105, far) * (11 + 6 * Math.sin(x * 0.045 + y * 0.02) + 3 * Math.sin(x * 0.11 - y * 0.05));
  let extra = (rim + hills) * dry;
  if (theme.terraced) { const f = extra / theme.terraced, i = Math.floor(f); extra = (i + smooth(0.7, 1, f - i)) * theme.terraced; } // sawah bertingkat di lereng
  return core.floor(x, y) + extra + (theme.lift?.(x, y) ?? 0) + ends * 9 * dry * (0.7 + 0.3 * Math.sin(y * 0.09));
}

// Lapisan menurut jenis permukaan simulasi: [rumput, lumpur, pasir, kerikil]; sisanya tanah biasa.
const MIX = [[0, 0, 0, 0.06], [0, 0.35, 0, 0], [0, 1, 0, 0], [0, 0, 0, 0], [0, 0.1, 0.45, 0.45], [0, 0, 0, 1], [0, 0, 1, 0], [0, 0, 0, 0.75]];
const GRASS = linear(0.12, 0.2, 0.04), GRASS_DRY = linear(0.25, 0.25, 0.07), FOREST = linear(0.06, 0.13, 0.04), tone = new T.Color();
// Warna satu titik; bobot lapisannya ditambahkan ke weights.
function soilAt(theme, x, y, out, weights) {
  const s = core.base(x, y), off = Math.abs(y - core.path(x)), wobble = 0.5 * Math.sin(x * 0.8) + 0.35 * Math.sin(x * 2.3 + y);
  out.copy(theme.soil[s.type]);
  const open = theme.grassy(s.type, x, y, off + wobble), forest = smooth(30, 60, Math.abs(y - (theme.center?.(x) ?? 0))) * (1 - theme.wet(x, y) * (theme.lift ? 1 : 0.6));
  if (open > 0) out.lerp(tone.copy(GRASS).lerp(GRASS_DRY, 0.5 + 0.5 * Math.sin(x * 0.21 + Math.sin(y * 0.17) * 2)), open);
  const green = Math.min(1, Math.max(open, 0) + (1 - open) * forest); const w = MIX[s.type]; weights[0] += green; for (let i = 1; i < 4; i++) weights[i] += w[i] * (1 - green);
  return out.lerp(FOREST, forest);
}

export function* buildGround(material, theme, shape, features) {
  const xs = [], ys = [], last = shape.goal + 36;
  for (let x = -120; x < -30; x += 6) xs.push(x);
  for (let x = -30; x <= last; x += 0.5) { xs.push(x); if (features.roots.some((root) => Math.abs(root.x - x - 0.25) < 1.1)) xs.push(x + 0.17, x + 0.33); }
  for (let x = last + 6; x <= last + 88; x += 6) xs.push(x);
  for (let y = -150; y < -36; y += 6) ys.push(y);
  for (let y = -36; y < -14; y += 1.1) ys.push(y);
  for (let y = -14; y <= 14; y += 0.5) ys.push(y);
  for (let y = 15.1; y <= 36; y += 1.1) ys.push(y);
  for (let y = 42; y <= 150; y += 6) ys.push(y);
  const group = new T.Group(), spots = [[0, 0], [0.4, 0], [-0.4, 0], [0, 0.4], [0, -0.4]], middle = [spots[0]], one = new T.Color(), sum = new T.Color(), weights = [0, 0, 0, 0];
  const rows = ys.length, CHUNK = 72, height = (x, y) => groundHeight(theme, shape, x, y), middleOf = theme.center ?? (() => 0); // di etape, petak halusnya mengikuti jalan
  for (let start = 0; start < xs.length - 1; start += CHUNK) {
    const columns = Math.min(CHUNK, xs.length - 1 - start) + 1;
    const position = new Float32Array(columns * rows * 3), color = new Float32Array(columns * rows * 3), layers = new Uint8Array(columns * rows * 4), normal = new Float32Array(columns * rows * 3), index = [];
    for (let i = 0; i < columns; i++) for (let j = 0; j < rows; j++) {
      if (j === 0) yield;
      const x = xs[start + i], y = ys[j] + middleOf(x), v = i * rows + j, near = Math.abs(ys[j]) < 24;
      position.set([x, height(x, y), y], v * 3);
      const e = 0.25, dx = (height(x + e, y) - height(x - e, y)) / (2 * e), dy = (height(x, y + e) - height(x, y - e)) / (2 * e), length = Math.hypot(dx, dy, 1);
      normal.set([-dx / length, 1 / length, -dy / length], v * 3);
      sum.setRGB(0, 0, 0); weights.fill(0);
      const used = near ? spots : middle;
      for (const spot of used) sum.add(soilAt(theme, x + spot[0], y + spot[1], one, weights));
      sum.multiplyScalar(1.12 / used.length); color.set([sum.r, sum.g, sum.b], v * 3);
      for (let k = 0; k < 4; k++) layers[v * 4 + k] = Math.round((255 * weights[k]) / used.length);
      if (i < columns - 1 && j < rows - 1) index.push(v, v + 1, v + rows + 1, v, v + rows + 1, v + rows);
    }
    const geometry = new T.BufferGeometry();
    geometry.setAttribute('position', new T.BufferAttribute(position, 3));
    geometry.setAttribute('normal', new T.BufferAttribute(normal, 3));
    geometry.setAttribute('color', new T.BufferAttribute(color, 3));
    geometry.setAttribute('layers', new T.BufferAttribute(layers, 4, true));
    geometry.setIndex(index);
    const mesh = new T.Mesh(geometry, material);
    mesh.receiveShadow = true;
    group.add(mesh);
  }
  return group;
}

// Bahan tanah. weather = { soak, rain, time } dipakai bersama permukaan lain.
export function groundMaterial(baker, weather) {
  const material = new T.MeshStandardMaterial({ vertexColors: true, roughness: 1 });
  material.onBeforeCompile = (shader) => {
    share(shader); Object.assign(shader.uniforms, { layerMap: { value: baker.ground }, soak: weather.soak, rain: weather.rain, clock: weather.time });
    shader.vertexShader = shader.vertexShader.replace('#include <common>', '#include <common>\nattribute vec4 layers; varying vec4 vLayers; varying vec2 vPlane; varying vec3 vUpward;')
      .replace('#include <begin_vertex>', '#include <begin_vertex>\nvLayers = layers; vPlane = position.xz; vUpward = normal;');
    shader.fragmentShader = shader.fragmentShader.replace('#include <common>', `#include <common>
      precision highp sampler2DArray; uniform sampler2DArray layerMap; uniform float soak, rain, clock; varying vec4 vLayers; varying vec2 vPlane; varying vec3 vUpward; ${DROPS}
      // Corak lebar hampir tidak berubah antarpiksel, jadi cukup satu cuplikan biasa tanpa penyaringan miring yang mahal.
      float broadAt(vec2 uv, float layer, float spread, vec2 px, vec2 py){ float size = float(textureSize(layerMap, 0).x) * spread; return textureLod(layerMap, vec3(uv, layer), max(0., .5 * log2(max(length(px) * length(py) * size * size, 1e-9)))).r; }`)
      .replace('#include <map_fragment>', `
        vec2 p = vPlane / ${baker.metres.toFixed(1)}, px = dFdx(p), py = dFdy(p); const mat2 TURN = mat2(.8, .6, -.6, .8) * .391;
        float weights[5]; weights[0] = max(0., 1. - dot(vLayers, vec4(1.))); weights[1] = vLayers.x; weights[2] = vLayers.y; weights[3] = vLayers.z; weights[4] = vLayers.w;
        float broad = broadAt(p * .061, 0., .061, px, py), patches = vLayers.x > 0. ? broadAt(p.yx * .17, 1., .17, px, py) : 0.;
        vec4 soilMix = vec4(0.); float soilTotal = 0.;
        float least = max(.006, .05 * max(max(weights[0], weights[1]), max(weights[2], max(weights[3], weights[4])))); // sumbangan lapisan setipis ini di bawah satu tingkat warna
        for (int i = 0; i < 5; i++) { float w = weights[i]; if (w < least) continue; vec4 near_ = textureGrad(layerMap, vec3(p, i), px, py); near_.yz -= .5;
          #ifdef RICH
          vec4 wide = textureGrad(layerMap, vec3(TURN * p + .37, i), TURN * px, TURN * py); wide.yz = (wide.yz - .5) * mat2(.8, .6, -.6, .8); near_ = mix(near_, wide, i == 1 ? .5 : .34);
          #endif
          float k = w * (.22 + near_.x + .3 * (broad - .5)); k = k * k * k; soilMix += near_ * k; soilTotal += k; }
        soilMix /= max(soilTotal, 1e-6);
        float level = smoothstep(.96, .995, normalize(vUpward).y) * (1. - .75 * vLayers.x) * (1. - .8 * vLayers.z), pool = smoothstep(.0, .13, soak * .56 - .1 - soilMix.x * .55 - (broad - .42) * .7) * level * smoothstep(.35, .8, soak);
        diffuseColor.rgb *= mix(.42, 1.5, soilMix.x) * mix(.8, 1.22, broad) * mix(vec3(1.), mix(vec3(.66, .92, .56), vec3(1.12, 1.08, .74), patches * 1.4), vLayers.x) * mix(1., .52, soak * (1. - .55 * vLayers.x)) * mix(1., .55, pool);`)
      .replace('#include <roughnessmap_fragment>', 'float roughnessFactor = mix(mix(soilMix.w, soilMix.w * .5, soak * (1. - .6 * vLayers.x)), .035, pool);')
      .replace('#include <normal_fragment_maps>', `
        #ifdef RICH
        vec2 lean = soilMix.yz / .33 * (1. - pool * .97); if (pool > .05 && rain > .02) lean += dropRings(vPlane, clock) * .16 * rain * pool * smoothstep(26., 8., length(vViewPosition));
        normal = normalize((viewMatrix * vec4(normalize(vUpward + vec3(lean.x, 0., lean.y)), 0.)).xyz);
        #endif`)
      .replace('#include <aomap_fragment>', `
        #ifdef RICH
        float cavity = mix(1., smoothstep(-.1, .5, soilMix.x), .75 * (1. - pool)); reflectedLight.indirectDiffuse *= cavity; reflectedLight.directDiffuse *= mix(1., cavity, .4); reflectedLight.indirectSpecular *= cavity;
        #endif`);
  };
  material.customProgramCacheKey = () => 'tanah';
  material.setRich = (rich) => { if (!!material.defines?.RICH === rich) return; material.defines = rich ? { STANDARD: '', RICH: '' } : { STANDARD: '' }; material.needsUpdate = true; };
  return material;
}
