// Rantai gambar: dunia digambar ke bidang HDR, lalu oklusi sekitar, air tembus pandang, pendar, tata warna, penghalus tepi, dan
// penajaman, memakai EffectComposer three.js. Bila semua efek mati atau berkas tambahan gagal dimuat, dunia digambar langsung ke layar.
import * as T from 'three';
import { outputSize, sceneSize, makeGovernor, gpuClass } from './quality.js';

const PASSES = ['EffectComposer', 'Pass', 'ShaderPass', 'GTAOPass', 'UnrealBloomPass', 'SMAAPass', 'FXAAPass'];
const QUAD = 'varying vec2 vUv; void main(){ vUv = uv; gl_Position = vec4(position.xy, 0., 1.); }';
const VIEW_FROM_DEPTH = 'vec3 viewAt(vec2 uv, float d){ vec4 p = unproject * vec4(vec3(uv, d) * 2. - 1., 1.); return p.xyz / p.w; }';
const screen = (uniforms, fragmentShader, extra = {}) => new T.ShaderMaterial({ uniforms, vertexShader: QUAD, fragmentShader, depthTest: false, depthWrite: false, toneMapped: false, blending: T.NoBlending, ...extra });

// Oklusi sekitar dikalikan ke gambar sebelum benda tembus pandang, ditambah bayangan sentuh: sinar pendek ke arah matahari di
// ruang layar yang mengisi celah kecil di bawah kaki dan tiang.
const shadeMaterial = () => screen({ ao: { value: null }, depth: { value: null }, unproject: { value: new T.Matrix4() }, project: { value: new T.Matrix4() }, sun: { value: new T.Vector3() }, contact: { value: 0 }, strength: { value: 1 }, haze: { value: 0 }, texel: { value: new T.Vector2() } }, `
  varying vec2 vUv; uniform sampler2D ao, depth; uniform mat4 unproject, project; uniform vec3 sun; uniform float contact, strength, haze; uniform vec2 texel;
  ${VIEW_FROM_DEPTH}
  void main(){
    float d = texture2D(depth, vUv).x; if (d >= 1.) { gl_FragColor = vec4(1.); return; }
    vec3 p = viewAt(vUv, d); float sum = 0., total = 0.;
    for (int i = 0; i < 4; i++) { vec2 at = vUv + (vec2(float(i & 1), float(i >> 1)) - .5) * texel; float w = 1. / (.02 + abs(viewAt(at, texture2D(depth, at).x).z - p.z)); sum += texture2D(ao, at).r * w; total += w; }
    float shade = mix(1., pow(sum / total, 1.25), strength);
    if (contact > 0. && p.z > -34.) {
      float reach = .012 * -p.z + .07, jitter = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715)))), hit = 0.;
      for (int i = 0; i < 9; i++) { vec3 q = p + sun * reach * (float(i) + jitter + .35) / 9.; vec4 s = project * vec4(q, 1.); vec2 at = s.xy / s.w * .5 + .5; float gap = viewAt(at, texture2D(depth, at).x).z - q.z; if (gap > .006 * -p.z * .25 && gap < reach * 1.4) { hit = 1. - float(i) / 9.; break; } }
      shade *= 1. - contact * hit * smoothstep(34., 22., -p.z);
    }
    float far = haze * length(p); shade = mix(1., shade, exp(-far * far));
    gl_FragColor = vec4(vec3(shade), 1.);
  }`, { transparent: true, blending: T.CustomBlending, blendSrc: T.DstColorFactor, blendDst: T.ZeroFactor, blendSrcAlpha: T.ZeroFactor, blendDstAlpha: T.OneFactor });

// Kedalaman bidang untuk layar menu dan hasil: yang jauh dari pusat perhatian mengabur seperti lensa kamera.
const FOCUS = { uniforms: { tDiffuse: { value: null }, depth: { value: null }, unproject: { value: new T.Matrix4() }, focus: { value: 12 }, range: { value: 5 }, blur: { value: 0 }, aspect: { value: 1 } }, vertexShader: QUAD, fragmentShader: `
  varying vec2 vUv; uniform sampler2D tDiffuse, depth; uniform mat4 unproject; uniform float focus, range, blur, aspect;
  ${VIEW_FROM_DEPTH}
  float circle(vec2 uv){ float z = -viewAt(uv, texture2D(depth, uv).x).z; return clamp((abs(z - focus) - range) / (z > focus ? focus * 3. : focus * .8), 0., 1.) * blur; }
  void main(){ float mine = circle(vUv); vec3 sum = texture2D(tDiffuse, vUv).rgb; float total = 1.;
    if (blur > 0.) for (int i = 1; i < 30; i++) { float r = sqrt(float(i) / 30.), a = float(i) * 2.399963; vec2 off = vec2(cos(a) / aspect, sin(a)) * r * blur; float c = circle(vUv + off), w = smoothstep(r * blur * .75, r * blur, max(min(c, mine * 1.5), c * step(c, mine))); sum += min(texture2D(tDiffuse, vUv + off).rgb, vec3(6.)) * w; total += w; }
    gl_FragColor = vec4(sum / total, 1.); }` };

// Kabur gerak hanya saat kamera berputar cepat. Beberapa piksel pertama diabaikan, jadi berjalan biasa tetap tajam.
const MOTION = { uniforms: { tDiffuse: { value: null }, depth: { value: null }, back: { value: new T.Matrix4() }, amount: { value: 0 }, aspect: { value: 1 } }, vertexShader: QUAD, fragmentShader: `
  varying vec2 vUv; uniform sampler2D tDiffuse, depth; uniform mat4 back; uniform float amount, aspect;
  void main(){ vec4 was = back * vec4(vec3(vUv, texture2D(depth, vUv).x) * 2. - 1., 1.); vec2 move = (vUv - (was.xy / was.w * .5 + .5)) * amount; float size = length(move * vec2(aspect, 1.));
    move *= clamp((size - .004) / max(size, 1e-5), 0., 1.) * min(1., .03 / max(size, 1e-5)); vec3 sum = vec3(0.);
    for (int i = 0; i < 9; i++) sum += texture2D(tDiffuse, vUv + move * (float(i) / 8. - .5)).rgb; gl_FragColor = vec4(sum / 9., 1.); }` };

// Berkas cahaya: langit terang di sekitar matahari ditarik menjauhi matahari, terhalang benda di depannya.
const SHAFT_MASK = `varying vec2 vUv; uniform sampler2D source, depth; uniform vec2 sun; uniform float aspect;
  void main(){ vec2 d = (vUv - sun) * vec2(aspect, 1.); float open = step(1., texture2D(depth, vUv).x); vec3 c = min(texture2D(source, vUv).rgb, vec3(3.)); gl_FragColor = vec4(c * open * exp(-dot(d, d) * 2.6), 1.); }`;
const SHAFT_BLUR = `varying vec2 vUv; uniform sampler2D source; uniform vec2 sun; uniform float reach;
  void main(){ vec2 way = (sun - vUv) * reach; vec3 sum = vec3(0.); float jitter = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715)))), weight = 0.;
    for (int i = 0; i < 18; i++) { float t = (float(i) + jitter) / 18., w = 1. - .75 * t; sum += texture2D(source, vUv + way * t).rgb * w; weight += w; } gl_FragColor = vec4(sum / weight, 1.); }`;

// Pemetaan nada ACES, lalu tata warna di ruang tampilan. Keluarannya sudah berkode sRGB supaya penghalus tepi bekerja benar.
const FINISH = { uniforms: { tDiffuse: { value: null }, shafts: { value: null }, shaftColor: { value: new T.Color() }, toneMappingExposure: { value: 1 }, grade: { value: 0 }, dark: { value: new T.Color() }, light: { value: new T.Color() }, saturation: { value: 1 }, contrast: { value: 1 }, vignette: { value: 0 }, aspect: { value: 1 } }, vertexShader: QUAD, fragmentShader: `
  varying vec2 vUv; uniform sampler2D tDiffuse, shafts; uniform vec3 shaftColor, dark, light; uniform float grade, saturation, contrast, vignette, aspect;
  #include <tonemapping_pars_fragment>
  void main(){ vec3 c = texture2D(tDiffuse, vUv).rgb; if (shaftColor.r + shaftColor.g + shaftColor.b > 0.) c += texture2D(shafts, vUv).rgb * shaftColor;
    c = sRGBTransferOETF(vec4(ACESFilmicToneMapping(c), 1.)).rgb; float l = dot(c, vec3(.2126, .7152, .0722));
    c = mix(c, clamp(mix(vec3(l), c, saturation) + dark * (1. - l) * (1. - l) + light * l * l, 0., 1.), grade); c = mix(c, clamp((c - .46) * contrast + .46, 0., 1.), grade);
    vec2 e = (vUv - .5) * vec2(min(aspect, 1.9), 1.); c *= 1. - vignette * smoothstep(.42, 1.12, length(e)); gl_FragColor = vec4(c, 1.); }` };

// Dari ukuran gambar ke ukuran kanvas: Catmull-Rom saat membesar, rata-rata empat titik saat mengecil, lalu ditajamkan secukupnya.
const PRESENT = { uniforms: { tDiffuse: { value: null }, texel: { value: new T.Vector2() }, ratio: { value: 1 }, sharpen: { value: 0.3 }, grain: { value: 0 }, time: { value: 0 } }, vertexShader: QUAD, fragmentShader: `
  varying vec2 vUv; uniform sampler2D tDiffuse; uniform vec2 texel; uniform float ratio, sharpen, grain, time;
  vec3 cubic(vec2 uv){ vec2 at = uv / texel, c = floor(at - .5) + .5, f = at - c, w0 = f * (-.5 + f * (1. - .5 * f)), w1 = 1. + f * f * (-2.5 + 1.5 * f), w2 = f * (.5 + f * (2. - 1.5 * f)), w3 = f * f * (-.5 + .5 * f), w12 = w1 + w2, p0 = (c - 1.) * texel, p3 = (c + 2.) * texel, p12 = (c + w2 / w12) * texel;
    vec3 s = texture2D(tDiffuse, vec2(p12.x, p0.y)).rgb * (w12.x * w0.y) + texture2D(tDiffuse, vec2(p0.x, p12.y)).rgb * (w0.x * w12.y) + texture2D(tDiffuse, p12).rgb * (w12.x * w12.y) + texture2D(tDiffuse, vec2(p3.x, p12.y)).rgb * (w3.x * w12.y) + texture2D(tDiffuse, vec2(p12.x, p3.y)).rgb * (w12.x * w3.y);
    return s / (w12.x * w0.y + w0.x * w12.y + w12.x * w12.y + w3.x * w12.y + w12.x * w3.y); }
  void main(){ vec3 c; vec2 o = texel * max(1., ratio);
    if (ratio < .995) c = cubic(vUv); else if (ratio > 1.05) { vec2 h = texel * ratio * .25; c = .25 * (texture2D(tDiffuse, vUv + h).rgb + texture2D(tDiffuse, vUv - h).rgb + texture2D(tDiffuse, vUv + vec2(h.x, -h.y)).rgb + texture2D(tDiffuse, vUv + vec2(-h.x, h.y)).rgb); } else c = texture2D(tDiffuse, vUv).rgb;
    vec3 a = texture2D(tDiffuse, vUv + vec2(0., o.y)).rgb, b = texture2D(tDiffuse, vUv - vec2(0., o.y)).rgb, d = texture2D(tDiffuse, vUv + vec2(o.x, 0.)).rgb, e = texture2D(tDiffuse, vUv - vec2(o.x, 0.)).rgb, low = min(c, min(min(a, b), min(d, e))), high = max(c, max(max(a, b), max(d, e)));
    vec3 k = sqrt(clamp(min(low, 1. - high) / max(high, 1e-4), 0., 1.)) * -sharpen * .19; c = clamp((c + (a + b + d + e) * k) / (1. + 4. * k), 0., 1.);
    float n = fract(sin(dot(gl_FragCoord.xy + fract(time) * 61.7, vec2(12.9898, 78.233))) * 43758.5453) - .5, l = dot(c, vec3(.299, .587, .114)); gl_FragColor = vec4(c + n * (grain * (1. - abs(l * 2. - 1.) * .6) + 1. / 255.), 1.); }` };

// Tanpa KHR_parallel_shader_compile kesiapannya tidak bisa ditanyakan, jadi programnya disusun langsung.
export const compileLater = (renderer, root, camera, scene = root) => (renderer.extensions.has('KHR_parallel_shader_compile') ? renderer.compileAsync(root, camera, scene) : Promise.resolve(renderer.compile(root, camera, scene)));

export async function buildGraphics(renderer, scene, camera, { coarse = false } = {}) {
  const gl = renderer.getContext(), info = gl.getExtension('WEBGL_debug_renderer_info'), gpuName = String(gl.getParameter(info ? info.UNMASKED_RENDERER_WEBGL : gl.RENDERER) ?? '');
  const gpu = gpuClass(gpuName, coarse), limit = Math.min(renderer.capabilities.maxTextureSize, gl.getParameter(gl.MAX_RENDERBUFFER_SIZE), ...gl.getParameter(gl.MAX_VIEWPORT_DIMS));
  let kit = null;
  try { if (!renderer.extensions.has('EXT_color_buffer_float') && !renderer.extensions.has('EXT_color_buffer_half_float')) throw new Error('bidang HDR tidak didukung'); kit = Object.assign({}, ...(await Promise.all(PASSES.map((name) => import(`three/addons/postprocessing/${name}.js`))))); } catch (error) { console.info('Efek gambar tidak tersedia:', error.message); }

  const governor = makeGovernor(), mood = { sun: new T.Vector3(0, 1, 0), haze: 0, exposure: 1, saturation: 1, contrast: 1, dark: new T.Color(0, 0, 0), light: new T.Color(0, 0, 0), shafts: new T.Color(0, 0, 0), focus: 0, focusAt: 12, focusRange: 5, motion: 0 };
  // Salinan warna dan kedalaman benda padat, dibaca air untuk pembiasan dan buih.
  const behind = { on: { value: 0 }, color: { value: null }, depth: { value: null }, size: { value: new T.Vector2(1, 1) }, unproject: { value: new T.Matrix4() } };
  let gfx = null, chain = null, output = { width: 2, height: 2 }, inner = { width: 2, height: 2 }, was = new T.Matrix4(), seen = new T.Matrix4(), known = false; const undo = new T.Matrix4();

  // Titik tengah penggambaran: tidak terlihat, digambar tepat setelah semua benda padat dan sebelum benda tembus pandang pertama.
  const middle = new T.Mesh(new T.BufferGeometry().setAttribute('position', new T.BufferAttribute(new Float32Array(9), 3)), new T.MeshBasicMaterial({ transparent: true, colorWrite: false, depthWrite: false, depthTest: false }));
  middle.frustumCulled = false; middle.renderOrder = -1000; middle.visible = false; scene.add(middle);
  middle.onBeforeRender = () => chain?.halfway();

  function build() {
    const { EffectComposer, Pass, FullScreenQuad, ShaderPass, GTAOPass, UnrealBloomPass, SMAAPass, FXAAPass } = kit, size = [inner.width, inner.height];
    const target = (depth) => { const t = new T.WebGLRenderTarget(...size, { type: T.HalfFloatType, depthBuffer: depth }); if (depth) t.depthTexture = new T.DepthTexture(...size); return t; };
    const composer = new EffectComposer(renderer, target(false)), main = target(true), quad = new FullScreenQuad(null), cinema = gfx.post === 'ultra', polished = gfx.post !== 'off';
    composer.setPixelRatio(1); composer.renderTarget2.dispose(); composer.renderTarget2 = main;
    const needsCopy = gfx.ao !== 'off' || gfx.water === 'high', copy = needsCopy ? target(true) : null, own = [main, composer.renderTarget1, ...(copy ? [copy] : [])], garbage = [quad, ...(copy ? [copy] : [])];
    const fill = (material, to) => { const auto = renderer.autoClear; renderer.autoClear = false; quad.material = material; renderer.setRenderTarget(to); quad.render(renderer); renderer.autoClear = auto; };

    // Pemandangan
    const world = new Pass(); world.needsSwap = false;
    world.render = (r, _, read) => { r.setRenderTarget(read); r.render(scene, camera); };
    composer.addPass(world);

    let ao = null, shade = null;
    if (gfx.ao !== 'off') {
      ao = new GTAOPass(scene, camera, 2, 2); ao.output = GTAOPass.OUTPUT.Off; ao.setGBuffer(copy.depthTexture);
      ao.updateGtaoMaterial({ radius: 0.75, distanceExponent: 1.4, thickness: 1.2, scale: 1.25, samples: gfx.ao === 'high' ? 16 : 8 }); ao.updatePdMaterial({ samples: gfx.ao === 'high' ? 16 : 8, radius: 5, rings: 2 });
      shade = shadeMaterial(); shade.uniforms.ao.value = ao.gtaoMap; shade.uniforms.depth.value = copy.depthTexture; shade.uniforms.contact.value = gfx.ao === 'high' ? 0.42 : 0; garbage.push(ao, shade); own.push(ao.gtaoRenderTarget, ao.pdRenderTarget);
    }
    const halfway = () => {
      renderer.initRenderTarget(copy); // ukurannya baru saja berganti: siapkan dulu di kartu grafis
      renderer.copyTextureToTexture(main.depthTexture, copy.depthTexture);
      if (ao) {
        ao.render(renderer); const u = shade.uniforms; u.unproject.value.copy(camera.projectionMatrixInverse); u.project.value.copy(camera.projectionMatrix); u.sun.value.copy(mood.sun).transformDirection(camera.matrixWorldInverse); u.haze.value = mood.haze;
        fill(shade, main);
      }
      if (gfx.water === 'high') renderer.copyTextureToTexture(main.texture, copy.texture);
      renderer.setRenderTarget(main);
    };

    // Lensa: kedalaman bidang dan kabur gerak, masing-masing hanya berjalan saat dibutuhkan.
    let focus = null, motion = null, shafts = null, bloom = null;
    if (cinema) {
      focus = new ShaderPass(FOCUS); motion = new ShaderPass(MOTION); focus.uniforms.depth.value = motion.uniforms.depth.value = main.depthTexture; composer.addPass(focus); composer.addPass(motion);
    }
    if (polished) {
      const small = [0, 1].map(() => new T.WebGLRenderTarget(2, 2, { type: T.HalfFloatType, depthBuffer: false })), shared = { source: { value: null }, depth: { value: main.depthTexture }, sun: { value: new T.Vector2() }, aspect: { value: 1 }, reach: { value: 0.5 } }, mask = screen(shared, SHAFT_MASK), streak = screen(shared, SHAFT_BLUR), spot = new T.Vector3();
      shafts = new Pass(); shafts.needsSwap = false; shafts.setSize = (w, h) => small.forEach((t) => t.setSize(Math.ceil(w / 4), Math.ceil(h / 4))); garbage.push(...small, mask, streak); own.push(...small);
      shafts.look = () => { spot.copy(mood.sun).transformDirection(camera.matrixWorldInverse); const ahead = -spot.z; spot.copy(camera.position).addScaledVector(mood.sun, 400).project(camera); const near = 1 - T.MathUtils.smoothstep(Math.max(Math.abs(spot.x), Math.abs(spot.y)), 1.1, 2.1); shared.sun.value.set(spot.x * 0.5 + 0.5, spot.y * 0.5 + 0.5); return ahead > 0.15 ? near * T.MathUtils.smoothstep(ahead, 0.15, 0.4) : 0; };
      shafts.render = (r, _, read) => { shared.aspect.value = camera.aspect; shared.source.value = read.texture; fill(mask, small[0]); shared.source.value = small[0].texture; shared.reach.value = 0.85; fill(streak, small[1]); shared.source.value = small[1].texture; shared.reach.value = 0.3; fill(streak, small[0]); };
      shafts.out = small[0].texture; composer.addPass(shafts);
      bloom = new UnrealBloomPass(new T.Vector2(2, 2), cinema ? 0.24 : 0.18, 0.55, 1.05); bloom.highPassUniforms.smoothWidth.value = 0.6; const resizeBloom = bloom.setSize.bind(bloom); bloom.setSize = (w, h) => { const k = Math.min(1, 1080 / h); resizeBloom(w * k, h * k); }; composer.addPass(bloom); own.push(bloom.renderTargetBright, ...bloom.renderTargetsHorizontal, ...bloom.renderTargetsVertical);
    }
    const finish = new ShaderPass(FINISH); finish.material.toneMapped = false; if (shafts) finish.uniforms.shafts.value = shafts.out; composer.addPass(finish);
    const smooth = gfx.aa === 'smaa' ? new SMAAPass() : gfx.aa === 'fxaa' ? new FXAAPass() : null;
    if (smooth) { if (smooth.material) smooth.material.toneMapped = false; for (const t of [smooth._edgesRT, smooth._weightsRT]) if (t) { t.texture.type = T.UnsignedByteType; own.push(t); } composer.addPass(smooth); }
    // Tanpa penghalusan akhir, kanvas sebesar gambarnya dan peramban yang menskalakan. Ini paling ringan untuk ponsel.
    // Dengan resolusi dinamis kanvas tetap sebesar pilihan pemain, dan gambarnya diskalakan di sini.
    const present = polished || gfx.scale !== 1 || gfx.dynamic ? new ShaderPass(PRESENT) : null;
    if (present) { present.material.toneMapped = false; composer.addPass(present); }
    for (const pass of composer.passes) if (pass.material) { pass.material.depthTest = pass.material.depthWrite = false; pass.material.blending = T.NoBlending; }

    return {
      halfway, main, present: !!present, bytes: () => own.reduce((sum, t) => sum + t.width * t.height * ((t.texture.type === T.HalfFloatType ? 8 : 4) + (t.depthTexture ? 4 : 0)), 0),
      resize() {
        composer.setSize(inner.width, inner.height); copy?.setSize(inner.width, inner.height); const k = gfx.ao === 'high' ? 0.75 : 0.5; ao?.setSize(Math.max(2, Math.round(inner.width * k)), Math.max(2, Math.round(inner.height * k))); shade?.uniforms.texel.value.set(1 / (inner.width * k), 1 / (inner.height * k));
        if (present) { present.uniforms.texel.value.set(1 / inner.width, 1 / inner.height); present.uniforms.ratio.value = inner.width / output.width; present.uniforms.sharpen.value = inner.width < output.width * 0.995 ? 0.85 : 0.45; }
      },
      render(time) {
        middle.visible = needsCopy; composer.readBuffer = main; composer.writeBuffer = composer.renderTarget1;
        behind.on.value = gfx.water === 'high' ? 1 : 0; behind.color.value = copy?.texture ?? null; behind.depth.value = copy?.depthTexture ?? null; behind.size.value.set(inner.width, inner.height); behind.unproject.value.copy(camera.projectionMatrixInverse);
        if (focus) { focus.enabled = mood.focus > 0.0004; focus.uniforms.blur.value = mood.focus; focus.uniforms.focus.value = mood.focusAt; focus.uniforms.range.value = mood.focusRange; focus.uniforms.unproject.value.copy(camera.projectionMatrixInverse); focus.uniforms.aspect.value = camera.aspect; }
        if (motion) { seen.multiplyMatrices(camera.projectionMatrix, camera.matrixWorldInverse); motion.enabled = known && mood.motion > 0; motion.uniforms.amount.value = mood.motion; motion.uniforms.back.value.multiplyMatrices(was, undo.copy(seen).invert()); motion.uniforms.aspect.value = camera.aspect; [was, seen] = [seen, was]; known = true; }
        const u = finish.uniforms, glow = shafts ? shafts.look() : 0; u.shaftColor.value.copy(mood.shafts).multiplyScalar(glow); if (shafts) shafts.enabled = glow > 0.01 && mood.shafts.r > 0.004;
        u.toneMappingExposure.value = mood.exposure; u.grade.value = polished ? 1 : 0; u.dark.value.copy(mood.dark); u.light.value.copy(mood.light); u.saturation.value = mood.saturation; u.contrast.value = mood.contrast; u.vignette.value = cinema ? 0.34 : polished ? 0.22 : 0; u.aspect.value = camera.aspect;
        if (present) { present.uniforms.time.value = time; present.uniforms.grain.value = cinema ? 0.02 : 0; }
        composer.render(0);
      },
      // Efek yang baru menyala nanti, seperti berkas cahaya dan kabur gerak, dijalankan sekali supaya programnya sudah siap.
      warm() { for (const pass of [shafts, focus, motion]) pass?.render(renderer, composer.renderTarget1, main); renderer.setRenderTarget(null); },
      dispose() { middle.visible = false; behind.on.value = 0; behind.color.value = behind.depth.value = null; for (const pass of composer.passes) pass.dispose(); composer.dispose(); main.depthTexture.dispose(); copy?.depthTexture.dispose(); for (const g of garbage) g.dispose(); },
    };
  }

  // Waktu kartu grafis per frame, bila peramban mengizinkan pengukurannya.
  const clock = gl.getExtension('EXT_disjoint_timer_query_webgl2'), waiting = []; let gpuMs = 0, measuring = false;
  function poll() { while (waiting.length && gl.getQueryParameter(waiting[0], gl.QUERY_RESULT_AVAILABLE)) { const q = waiting.shift(); if (!gl.getParameter(clock.GPU_DISJOINT_EXT)) gpuMs += (gl.getQueryParameter(q, gl.QUERY_RESULT) / 1e6 - gpuMs) * 0.1; gl.deleteQuery(q); } }

  renderer.info.autoReset = false;
  const api = {
    gpu, gpuName, limit, mood, behind, governor, supported: !!kit, extraBytes: () => 0, showStats: false,
    get output() { return output; }, get inner() { return inner; }, get effects() { return !!chain; },
    // Terapkan pilihan mutu. Rantai lama dibuang supaya memorinya kembali.
    apply(next) {
      const direct = !kit || (next.aa === 'off' && next.ao === 'off' && next.post === 'off' && next.water === 'low' && next.scale === 1 && !next.dynamic);
      chain?.dispose(); chain = null; gfx = { ...next }; if (!kit) Object.assign(gfx, { aa: 'off', ao: 'off', post: 'off', water: 'low' });
      governor.reset(); known = false; if (!direct) chain = build(); api.resize(); return gfx;
    },
    resize() {
      const full = outputSize({ width: innerWidth, height: innerHeight, ratio: devicePixelRatio || 1 }, gfx.resolution, { strong: gpu === 'strong', limit, full: gfx.policy === 'full' });
      inner = sceneSize(full, gfx.scale, gfx.dynamic ? governor.factor : 1, limit); output = chain?.present ? full : inner;
      renderer.setPixelRatio(1); renderer.setSize(output.width, output.height, false); camera.aspect = innerWidth / innerHeight; camera.updateProjectionMatrix(); chain?.resize();
    },
    // Panggil sekali per frame dengan jarak antarframe. Hanya bekerja bila pemain menyalakan resolusi dinamis; selain itu ukuran gambar tidak pernah berubah sendiri.
    pace(ms) { if (gfx.dynamic && gfx.policy !== 'full' && governor.sample(ms)) api.resize(); },
    // Siapkan program semua bahan di bawah root tanpa menggambar. Janjinya selesai saat kartu grafis selesai menyusunnya di latar.
    compile(root = scene) { renderer.setRenderTarget(chain?.main ?? null); const ready = compileLater(renderer, root, camera, scene); renderer.setRenderTarget(null); return ready; },
    // Gambar semua benda sekali, juga yang tersembunyi, ke bidang kecil di balik layar muat: program bayangan dan bentuk yang baru dipakai nanti ikut disiapkan.
    warm() {
      const changed = [], small = chain ? new T.WebGLRenderTarget(4, 4, { type: T.HalfFloatType }) : null;
      scene.traverse((o) => { if (o.isLight || o === middle) return; if (!o.visible || o.frustumCulled) changed.push([o, o.visible, o.frustumCulled]); o.visible = true; o.frustumCulled = false; });
      renderer.setRenderTarget(small); if (!small) { renderer.setScissorTest(true); renderer.setScissor(0, 0, 4, 4); }
      renderer.render(scene, camera); renderer.setScissorTest(false); renderer.setRenderTarget(null); small?.dispose(); chain?.warm();
      for (const [o, visible, culled] of changed) { o.visible = visible; o.frustumCulled = culled; }
    },
    render(time) {
      renderer.info.reset(); renderer.toneMapping = T.ACESFilmicToneMapping; renderer.toneMappingExposure = mood.exposure;
      if (clock && api.showStats) { poll(); if (waiting.length < 4) { waiting.push(gl.createQuery()); gl.beginQuery(clock.TIME_ELAPSED_EXT, waiting.at(-1)); measuring = true; } }
      if (chain) chain.render(time); else { renderer.setRenderTarget(null); renderer.render(scene, camera); }
      if (measuring) { gl.endQuery(clock.TIME_ELAPSED_EXT); measuring = false; }
    },
    // Waktu satu gambar penuh di perangkat ini, dalam milidetik, sampai kartu grafisnya benar-benar selesai. Dipanggil di balik layar muat.
    probe(time) {
      const px = new Uint8Array(4), shot = (count) => { const from = performance.now(); for (let i = 0; i < count; i++) api.render(time); gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, px); return (performance.now() - from) / count; };
      shot(1); const rough = shot(1); if (rough > 60) return rough; // sudah jelas
      for (const until = performance.now() + 150; performance.now() < until;) shot(2); // kartu yang menganggur butuh waktu untuk naik ke kecepatan penuh
      return Math.min(shot(4), shot(4), shot(4));
    },
    get programs() { return renderer.info.programs?.length ?? 0; }, get gpuMs() { return clock ? gpuMs : 0; }, objects: () => renderer.info.memory.geometries + renderer.info.memory.textures,
    stats() { const { render, memory } = renderer.info; return { gpuMs: clock ? gpuMs : null, output, inner, calls: render.calls, triangles: render.triangles, textures: memory.textures, geometries: memory.geometries, bytes: (chain?.bytes() ?? 0) + output.width * output.height * 8 + api.extraBytes() }; },
  };
  return api;
}
