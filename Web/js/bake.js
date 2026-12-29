// Tekstur permukaan yang dibakar di kartu grafis dari rumus: warna, normal, serta kekasaran dan celah (ORM). Tidak ada berkas gambar,
// jadi ukurannya bisa mengikuti pilihan mutu, dari 256 sampai 4096 piksel, tanpa menambah unduhan.
import * as T from 'three';
import { trunkOf } from './kit.js';

const NOISE = `
  float hash(vec2 p){ vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
  float noise(vec2 p, vec2 w){ vec2 i = floor(p), f = fract(p); f = f * f * f * (f * (f * 6. - 15.) + 10.); vec2 a = mod(i, w), b = mod(i + 1., w);
    return mix(mix(hash(a), hash(vec2(b.x, a.y)), f.x), mix(hash(vec2(a.x, b.y)), hash(b), f.x), f.y); }
  float fbm(vec2 p, vec2 w, int octaves){ float s = 0., a = .5, t = 0.; for (int i = 0; i < 8; i++) { if (i >= octaves) break; s += a * noise(p, w); t += a; p = p * 2. + 17.; w *= 2.; a *= .5; } return s / t; }
  // Jarak ke titik terdekat dan kedua terdekat, serta nomor acak selnya.
  vec3 cells(vec2 p, vec2 w){ vec2 i = floor(p), f = fract(p); vec3 r = vec3(9., 9., 0.); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 g = vec2(x, y), c = mod(i + g, w); vec2 d = g + .15 + .7 * vec2(hash(c), hash(c + 71.3)) - f; float l = dot(d, d); if (l < r.x) r = vec3(l, r.x, hash(c + 13.7)); else if (l < r.y) r.y = l; } return vec3(sqrt(r.xy), r.z); }
  float line(float x, float at, float half_){ return 1. - smoothstep(0., half_, abs(x - at)); }`;

// Tiap bahan: ukuran satu ulangan dalam meter, seberapa timbul, kekasaran dasar, dan dua rumus. relief() memberi tinggi 0 sampai 1,
// tint() memberi warna (dikalikan warna bahan) dan kekasaran. U melintang serat, V sepanjang serat.
const RECIPES = {
  wood: { hero: true, metres: [2, 2], bump: 3.2, relief: `
    float bend = fbm(uv * vec2(6., 2.), vec2(6., 2.), 3), ring = fbm(vec2(uv.x * 10. + bend * 1.5, uv.y * 1.), vec2(10., 1.), 2);
    float fibre = noise(vec2(uv.x * 210. + bend * 14., uv.y * 6.), vec2(210., 6.)) * .55 + noise(vec2(uv.x * 420. + bend * 22., uv.y * 14.), vec2(420., 14.)) * .45;
    float arch = .5 + .5 * sin(6.2832 * (ring * 13.)), crack = line(noise(vec2(uv.x * 34. + bend * 5., uv.y * 2.), vec2(34., 2.)), .5, .014) * smoothstep(.55, .75, noise(uv * vec2(20., 5.) + 3., vec2(20., 5.)));
    vec3 c = cells(uv * vec2(4., 3.) + 7., vec2(4., 3.)); float knot = step(.72, c.z) * smoothstep(.16, .02, c.x);
    return clamp(.52 + .2 * (fibre - .5) + .12 * (arch - .5) - .5 * crack - .22 * knot * (.6 + .4 * sin(c.x * 160.)), 0., 1.);`,
    tint: `float bend = fbm(uv * vec2(6., 2.), vec2(6., 2.), 3), wide = fbm(uv * vec2(8., 2.) + 5., vec2(8., 2.), 4), grey = smoothstep(.45, .8, fbm(uv * vec2(16., 3.) + 9., vec2(16., 3.), 4)); vec3 c = cells(uv * vec2(4., 3.) + 7., vec2(4., 3.)); float knot = step(.72, c.z) * smoothstep(.2, .02, c.x);
    vec3 tone = mix(vec3(.62, .5, .4), vec3(1.12, 1.04, .94), smoothstep(.3, .72, h)); tone = mix(tone, vec3(dot(tone, vec3(.34))) * vec3(1., .99, .95), grey * .45); tone *= .82 + .36 * wide; tone = mix(tone, vec3(.34, .22, .14), knot * .75);
    return vec4(tone, .66 + .22 * (1. - h) + .1 * grey);` },
  woodOld: { hero: true, metres: [2, 2], bump: 5.5, relief: `
    float bend = fbm(uv * vec2(5., 2.), vec2(5., 2.), 4), fibre = noise(vec2(uv.x * 130. + bend * 16., uv.y * 5.), vec2(130., 5.)) * .6 + noise(vec2(uv.x * 330. + bend * 30., uv.y * 12.), vec2(330., 12.)) * .4;
    float crack = 0.; for (int i = 0; i < 2; i++) { float k = float(i); crack = max(crack, line(noise(vec2(uv.x * (22. + 19. * k) + bend * 6., uv.y * (2. + k)) + k * 9., vec2(22. + 19. * k, 2. + k)), .5, .035) * smoothstep(.42, .62, noise(uv * vec2(14., 4.) + k * 5., vec2(14., 4.)))); }
    return clamp(.56 + .36 * (fibre - .5) - .55 * crack, 0., 1.);`,
    tint: `float wide = fbm(uv * vec2(6., 2.) + 5., vec2(6., 2.), 4), grey = smoothstep(.38, .72, fbm(uv * vec2(12., 3.) + 9., vec2(12., 3.), 4)), green = smoothstep(.6, .82, fbm(uv * vec2(5., 4.) + 2., vec2(5., 4.), 5));
    vec3 tone = mix(vec3(.38, .3, .25), vec3(1.2, 1.1, .98), smoothstep(.18, .75, h)); tone = mix(tone, vec3(dot(tone, vec3(.36))) * vec3(1.05, 1.06, 1.02), grey * .6); tone *= .72 + .5 * wide; tone = mix(tone, tone * vec3(.75, .95, .55), green * .5); return vec4(tone, .74 + .2 * (1. - h));` },
  bamboo: { metres: [0.5, 2], bump: 2, relief: `
    float v = uv.y * 5. + .14 * sin(uv.y * 6.2832), n = abs(fract(v) - .5), fibre = noise(vec2(uv.x * 90., uv.y * 4.), vec2(90., 4.)) * .6 + noise(vec2(uv.x * 190., uv.y * 9.), vec2(190., 9.)) * .4; float node = smoothstep(.035, .012, n);
    return clamp(.45 + .1 * (fibre - .5) + .4 * node - .5 * line(n, .026, .006) - .2 * line(n, .0, .003), 0., 1.);`,
    tint: `float v = uv.y * 5. + .14 * sin(uv.y * 6.2832), n = abs(fract(v) - .5), patchy = fbm(uv * vec2(3., 8.), vec2(3., 8.), 4), spot = smoothstep(.62, .74, fbm(uv * vec2(7., 26.), vec2(7., 26.), 5));
    vec3 tone = mix(vec3(.86, .82, .62), vec3(1.08, 1.05, .93), patchy) * (.9 + .16 * hash(vec2(floor(v + .5), 3.))); tone = mix(tone, vec3(.4, .3, .16), .75 * line(n, .024, .012)); tone = mix(tone, vec3(1.2, 1.18, 1.08), .6 * line(n, .05, .02)); tone *= 1. - .22 * spot; tone *= .9 + .2 * noise(vec2(uv.x * 90., uv.y * 4.), vec2(90., 4.)); return vec4(tone, .42 + .16 * patchy + .2 * spot);` },
  thatch: { hero: true, metres: [1.6, 1.6], bump: 7, relief: `
    float best = 0.; for (int i = 0; i < 4; i++) { float k = float(i), lean = (fbm(uv * vec2(7., 4.) + k * 3., vec2(7., 4.), 2) - .5) * (5. + 3. * k), f = 110. + 24. * k; float x = uv.x * f + lean * 2.2 + k * 17.; float s = noise(vec2(x, uv.y * (5. + 2. * k)), vec2(f, 5. + 2. * k)), id = hash(vec2(mod(floor(x), f), k + floor(uv.y * 5.))); float rod = 1. - abs(fract(x) - .5) * 1.6; best = max(best, rod * (.45 + .55 * s) * (.55 + .45 * id) * (1. - .08 * k)); }
    float step_ = fract(uv.y * 4. + .05 * noise(vec2(uv.x * 60., 1.), vec2(60., 9.))); return clamp(best * .78 + .2 * (1. - step_), 0., 1.);`,
    tint: `float a = noise(vec2(uv.x * 130., uv.y * 5.), vec2(130., 5.)), b = noise(vec2(uv.x * 210. + 4., uv.y * 9.), vec2(210., 9.)), wide = fbm(uv * vec2(5., 4.), vec2(5., 4.), 4); float edge = fract(uv.y * 4. + .05 * noise(vec2(uv.x * 60., 1.), vec2(60., 9.)));
    vec3 tone = mix(mix(vec3(.62, .5, .36), vec3(1.24, 1.12, .88), a), vec3(.95, .93, .9), b * .45); tone *= .55 + .62 * smoothstep(.15, .85, h); tone *= .74 + .5 * wide; tone *= mix(.62, 1.04, smoothstep(0., .16, edge)); return vec4(tone, .94 - .1 * h);` },
  stone: { metres: [2, 2], bump: 6.5, relief: `
    float big = fbm(uv * 3., vec2(3.), 6), fine = fbm(uv * 26., vec2(26.), 4); float crag = 0., a = .5; vec2 p = uv * 5., w = vec2(5.); for (int i = 0; i < 5; i++) { crag += a * abs(noise(p, w) * 2. - 1.); p = p * 2. + 9.; w *= 2.; a *= .5; }
    return clamp(.16 + .42 * big + .42 * crag + .3 * (fine - .5), 0., 1.);`,
    tint: `float big = fbm(uv * 3., vec2(3.), 6), fine = fbm(uv * 40., vec2(40.), 3), vein = line(fbm(uv * 4. + 8., vec2(4.), 5), .5, .02); float lichen = smoothstep(.6, .72, fbm(uv * 7. + 4., vec2(7.), 5)) * smoothstep(.42, .6, fine);
    vec3 tone = mix(vec3(.5, .47, .44), vec3(1.16, 1.12, 1.05), smoothstep(.15, .8, h)) * (.78 + .44 * fine); tone = mix(tone, tone * vec3(1.14, .96, .76), smoothstep(.45, .7, big) * .5); tone += .16 * vein; tone = mix(tone, vec3(1.12, 1.16, .92), lichen * .55); return vec4(tone, .82 + .14 * (1. - h));` },
  clay: { metres: [1, 1], bump: 2.4, relief: `return clamp(.5 + .3 * (fbm(uv * vec2(3., 24.), vec2(3., 24.), 4) - .5) + .35 * (fbm(uv * 22., vec2(22.), 4) - .5) - .3 * step(.7, cells(uv * 20., vec2(20.)).z) * smoothstep(.22, .06, cells(uv * 20., vec2(20.)).x), 0., 1.);`,
    tint: `float wide = fbm(uv * 4., vec2(4.), 5), soot = smoothstep(.55, .8, fbm(uv * 3. + 5., vec2(3.), 4)); return vec4(mix(vec3(.72, .68, .64), vec3(1.14, 1.08, 1.), wide) * (.8 + .4 * h) * (1. - .45 * soot), .78 + .14 * (1. - h));` },
  palmBark: { metres: [1, 1.2], bump: 7, relief: `
    float v = uv.y * 11. + .5 * (fbm(uv * vec2(5., 3.), vec2(5., 3.), 3) - .5), f = fract(v), fibre = noise(vec2(uv.x * 80., uv.y * 16.), vec2(80., 16.)); return clamp(.35 + .45 * smoothstep(0., .75, f) * smoothstep(1., .93, f) + .22 * (fibre - .5), 0., 1.);`,
    tint: `float wide = fbm(uv * vec2(3., 4.), vec2(3., 4.), 5), moss = smoothstep(.58, .78, fbm(uv * vec2(4., 5.) + 6., vec2(4., 5.), 4)); vec3 tone = mix(vec3(.42, .37, .32), vec3(1.16, 1.1, 1.), smoothstep(.2, .8, h)) * (.74 + .5 * wide); return vec4(mix(tone, tone * vec3(.72, .92, .52), moss * .6), .88);` },
  bark: { metres: [1.2, 1.6], bump: 9, relief: `
    float bend = fbm(uv * vec2(4., 3.), vec2(4., 3.), 3), r = 0., a = .6; vec2 p = vec2(uv.x * 14. + bend * 4., uv.y * 5.), w = vec2(14., 5.); for (int i = 0; i < 4; i++) { r += a * (1. - abs(noise(p, w) * 2. - 1.)); p = p * 2. + 5.; w *= 2.; a *= .5; } return clamp(r * .95 - .08, 0., 1.);`,
    tint: `float wide = fbm(uv * vec2(3., 3.), vec2(3.), 5), moss = smoothstep(.5, .75, fbm(uv * vec2(4., 3.) + 6., vec2(4., 3.), 5)); vec3 tone = mix(vec3(.34, .29, .25), vec3(1.2, 1.12, 1.02), smoothstep(.25, .9, h)) * (.72 + .55 * wide); return vec4(mix(tone, tone * vec3(.66, .95, .45), moss * .7), .9);` },
  hide: { metres: [0.8, 0.8], bump: 3, relief: `vec3 c = cells(uv * 26. + fbm(uv * 8., vec2(8.), 3), vec2(26.)); return clamp(.35 + .5 * smoothstep(.0, .3, c.y - c.x) + .3 * (fbm(uv * 6., vec2(6.), 5) - .5), 0., 1.);`,
    tint: `float dust = smoothstep(.45, .75, fbm(uv * 4., vec2(4.), 5)); return vec4(mix(vec3(.8), vec3(1.7, 1.45, 1.15), dust * .55) * (.7 + .5 * h), .62 + .25 * dust);` },
  cloth: { metres: [0.12, 0.12], bump: 1.6, relief: `vec2 p = uv * 32.; float a = abs(sin(p.x * 3.14159)), b = abs(sin(p.y * 3.14159)), over = step(.5, fract((floor(p.x) + floor(p.y)) * .5)); return clamp(.3 + .6 * mix(a * (.6 + .4 * b), b * (.6 + .4 * a), over), 0., 1.);`,
    tint: `return vec4(vec3(.84 + .2 * h), .86);` },
};

// Lapisan tanah dalam satu larik tekstur: R tinggi, G dan B kemiringan, A kekasaran. Warnanya datang dari tiap level.
export const LAYERS = ['soil', 'grass', 'mud', 'sand', 'gravel'];
const GROUND_METRES = 4;
const GROUND = {
  soil: [5, `float big = fbm(uv * 6., vec2(6.), 6), fine = fbm(uv * 70., vec2(70.), 4), stone_ = 0.; for (int i = 0; i < 2; i++) { float k = 18. + 26. * float(i); vec3 c = cells(uv * k + float(i) * 5., vec2(k)); stone_ = max(stone_, step(.62, c.z) * smoothstep(.3, .08, c.x) * (.5 - .14 * float(i))); } return clamp(.24 + .3 * big + .3 * (fine - .5) + stone_, 0., 1.);`, '.86 + .12 * (1. - h)'],
  grass: [3.4, `float best = 0.; for (int i = 0; i < 5; i++) { float k = float(i), a = k * 1.2566 + .4; vec2 way = vec2(cos(a), sin(a)); vec2 q = floor(vec2(way.x, way.y) * 4. + .5), s = vec2(-q.y, q.x); float along = dot(uv, q), side = dot(uv, s); float n = noise(vec2(along * 13. + k * 3., side * 58. + 3. * fbm(uv * 12. + k, vec2(12.), 2)), vec2(4096.)); best = max(best, smoothstep(.42, .95, n) * (1. - .1 * k)); } return clamp(best * .7 + .32 * fbm(uv * 14., vec2(14.), 4), 0., 1.);`, '.9'],
  mud: [9, `vec2 p = uv + .05 * vec2(fbm(uv * 7., vec2(7.), 4), fbm(uv * 7. + 4., vec2(7.), 4)); float lump = smoothstep(.25, .78, fbm(p * 9., vec2(9.), 6)), ridge = 1. - abs(noise(p * 15., vec2(15.)) * 2. - 1.), fine = fbm(uv * 60., vec2(60.), 4); return clamp(.06 + .52 * lump + .24 * ridge * ridge + .2 * (fine - .4), 0., 1.);`, '.34 + .5 * smoothstep(.25, .7, h)'],
  sand: [2.2, `float warp = fbm(uv * 4., vec2(4.), 4), wave = .5 + .5 * sin(6.2832 * (uv.x * 22. + warp * 5.)); return clamp(.3 + .22 * pow(wave, 1.6) * smoothstep(.3, .6, fbm(uv * 3. + 6., vec2(3.), 3)) + .26 * fbm(uv * 8., vec2(8.), 4) + .16 * noise(uv * 340., vec2(340.)), 0., 1.);`, '.88'],
  gravel: [7, `vec2 p = uv + .012 * vec2(noise(uv * 34., vec2(34.)), noise(uv * 34. + 7., vec2(34.))); vec3 a = cells(p * 14., vec2(14.)), b = cells(p * 33. + 3., vec2(33.)), c = cells(p * 78. + 5., vec2(78.)); float big = sqrt(max(0., 1. - pow(a.x / (.3 + .2 * a.z), 2.))) * (.7 + .3 * a.z) * step(.25, a.z), mid = sqrt(max(0., 1. - pow(b.x / (.36 + .14 * b.z), 2.))) * (.42 + .2 * b.z), tiny = sqrt(max(0., 1. - pow(c.x / .5, 2.))) * .26; return clamp(max(max(big, mid), tiny) * .92 + .1 * (fbm(uv * 50., vec2(50.), 3) - .5), 0., 1.);`, '.7 + .22 * (1. - h)'],
};

// Ukuran sisi: [bahan utama, bahan lain, tanah].
const SIZES = { low: [512, 256, 512], medium: [1024, 512, 1024], high: [2048, 1024, 2048], ultra: [4096, 1024, 2048] };

export function makeBaker(renderer) {
  const camera = new T.Camera(), scene = new T.Scene(), quad = new T.Mesh(new T.PlaneGeometry(2, 2)), most = renderer.capabilities.getMaxAnisotropy(); quad.frustumCulled = false; scene.add(quad);
  const material = (body) => new T.ShaderMaterial({ glslVersion: T.GLSL3, uniforms: { mode: { value: 0 }, step_: { value: 1 / 1024 }, bump: { value: 1 }, size: { value: new T.Vector2(1, 1) } }, depthTest: false, depthWrite: false, toneMapped: false, blending: T.NoBlending,
    vertexShader: 'out vec2 vUv; void main(){ vUv = uv; gl_Position = vec4(position.xy, 0., 1.); }', fragmentShader: `precision highp float; in vec2 vUv; out vec4 outColor; uniform float mode, step_, bump; uniform vec2 size; ${NOISE} ${body}` });
  const slope = 'vec2 slope(vec2 uv){ float e = max(step_, .0009); vec2 d = vec2(relief(uv + vec2(e, 0.)) - relief(uv - vec2(e, 0.)), relief(uv + vec2(0., e)) - relief(uv - vec2(0., e))) / (2. * e); return d / size * bump * .01; }';
  const surface = ({ relief, tint }) => material(`float relief(vec2 uv){ ${relief} } vec4 tint(vec2 uv, float h){ ${tint} } ${slope}
    void main(){ float h = relief(vUv); if (mode < .5) { outColor = vec4(clamp(tint(vUv, h).rgb * .8, 0., 1.), 1.); return; }
      if (mode < 1.5) { outColor = vec4(normalize(vec3(-slope(vUv), 1.)) * .5 + .5, 1.); return; }
      float around = 0.; for (int i = 0; i < 12; i++) { float a = float(i) * 2.39996, r = .004 + .0016 * float(i); around += relief(vUv + vec2(cos(a), sin(a)) * r); }
      outColor = vec4(clamp(1. - max(0., around / 12. - h) * 1.9, .25, 1.), clamp(tint(vUv, h).a, .05, 1.), 0., 1.); }`);
  const target = (options) => { const t = new T.WebGLRenderTarget(4, 4, { depthBuffer: false, generateMipmaps: true, minFilter: T.LinearMipmapLinearFilter, magFilter: T.LinearFilter, wrapS: T.RepeatWrapping, wrapT: T.RepeatWrapping, ...options }); t.texture.anisotropy = Math.min(8, most); return t; };

  const sets = {}, jobs = [];
  for (const [name, recipe] of Object.entries(RECIPES)) {
    const targets = [target({ colorSpace: T.SRGBColorSpace }), target(), target()], [map, normalMap, orm] = targets.map((t) => t.texture), shader = surface(recipe);
    for (const texture of [map, normalMap, orm]) texture.repeat.set(1 / recipe.metres[0], 1 / recipe.metres[1]);
    shader.uniforms.bump.value = recipe.bump; shader.uniforms.size.value.set(...recipe.metres); sets[name] = { map, normalMap, orm }; jobs.push({ shader, targets, hero: !!recipe.hero });
  }
  const ground = new T.WebGLArrayRenderTarget(4, 4, LAYERS.length, { depthBuffer: false, generateMipmaps: true, minFilter: T.LinearMipmapLinearFilter, magFilter: T.LinearFilter, wrapS: T.RepeatWrapping, wrapT: T.RepeatWrapping }); ground.texture.anisotropy = Math.min(8, most); // terukur: 16x memakan waktu jauh lebih lama dan selisih gambarnya 0,003 dari 255
  const layers = LAYERS.map((name) => { const [bump, relief, rough] = GROUND[name], shader = material(`float relief(vec2 uv){ ${relief} } ${slope} void main(){ float h = relief(vUv); vec2 n = clamp(slope(vUv) * -.33 + .5, 0., 1.); outColor = vec4(h, n, ${rough}); }`); shader.uniforms.bump.value = bump; shader.uniforms.size.value.set(GROUND_METRES, GROUND_METRES); return shader; });

  let level = null, bytes = 0;
  const draw = (shader, to, layer = 0) => { quad.material = shader; renderer.setRenderTarget(to, layer); renderer.render(scene, camera); };
  const fit = (size) => Math.min(size, renderer.capabilities.maxTextureSize);
  function bake() {
    const [hero, other, soil] = SIZES[level].map(fit), plain = level === 'low', auto = renderer.autoClear; bytes = 0; renderer.autoClear = false;
    for (const { shader, targets, hero: big } of jobs) {
      const size = big ? hero : other;
      targets.forEach((t, mode) => {
        const side = mode === 2 ? size / 2 : size; if (plain && mode) { t.dispose(); return; }
        t.setSize(side, side); shader.uniforms.mode.value = mode; shader.uniforms.step_.value = 1 / side; draw(shader, t); bytes += side * side * 4 * 1.34;
      });
    }
    ground.setSize(soil, soil, LAYERS.length); ground.texture.generateMipmaps = false;
    layers.forEach((shader, i) => { shader.uniforms.step_.value = 1 / soil; if (i === layers.length - 1) ground.texture.generateMipmaps = true; draw(shader, ground, i); }); bytes += soil * soil * 4 * 1.34 * LAYERS.length;
    renderer.setRenderTarget(null); renderer.autoClear = auto;
  }
  // Pasang hasil bakaran ke bahan yang menyebut nama kumpulannya di userData.set. Mutu rendah hanya memakai warna.
  // Semua bahan yang pernah dipasangi diingat, karena bahan bersama bisa dibuat sebelum mutunya diketahui atau sedang tidak dipakai level ini.
  const worn = new Set();
  const wear = (m) => { const set = sets[m.userData.set]; if (!set) return; if (!worn.has(m)) { worn.add(m); m.addEventListener('dispose', () => worn.delete(m)); } const rich = level !== 'low', changed = !!m.normalMap !== rich; m.map = m.face ?? set.map; m.roughness = rich ? 1 : m.userData.rough; m.normalMap = rich ? set.normalMap : null; m.roughnessMap = rich ? set.orm : null; m.aoMap = rich ? set.orm : null; if (changed) m.needsUpdate = true; };
  return {
    sets, ground: ground.texture, metres: GROUND_METRES, wear,
    get rich() { return level !== 'low'; }, get bytes() { return bytes; },
    setLevel(next) { if (next === level) return false; level = next; bake(); worn.forEach(wear); return true; },
    rebake: bake,
    // Semua bahan yang terpasang di bawah satu simpul.
    dress(root) { const seen = new Set(); root.traverse((o) => { const m = trunkOf(o.material); if (m && !seen.has(m)) { seen.add(m); wear(m); } }); },
  };
}
