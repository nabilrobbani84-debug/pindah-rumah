// Air: dasar yang tampak membias, warna yang makin pekat di tempat dalam, pantulan benda di ruang layar di atas pantulan langit,
// riak berlapis yang mengalir, lingkar di sekitar tiang dan kaki, tetes hujan, dan buih di tepian.
import * as T from 'three';
import { share } from './air.js';
import { DROPS } from './ground.js';

const POLES = 12;
export function buildWater(textures, baker, behind, weather) {
  const poles = { value: Array.from({ length: POLES }, () => new T.Vector4(0, 0, 0, 1)) }, project = { value: new T.Matrix4() };
  // look: warna kekeruhan, clear = seberapa dalam mata menembus (meter), ripple = tinggi riak, flow = arah dan laju arus (meter per detik),
  // foam = buih di tepian, veil = lapisan tipis yang memakai kepekatan titiknya sendiri (ombak dan air terjun).
  function make({ color, clear = 0.9, ripple = 0.5, size = 3.6, flow = [0, 0], foam = 0.5, veil = false, ...rest }) {
    const material = new T.MeshStandardMaterial({ color, roughness: 0.1, transparent: true, opacity: 0.86, ...rest });
    material.onBeforeCompile = (shader) => {
      share(shader);
      Object.assign(shader.uniforms, { waveMap: { value: textures.water }, layerMap: { value: baker.ground }, clock: weather.time, rain: weather.rain, poles, seenOn: behind.on, seenColor: behind.color, seenDepth: behind.depth, seenSize: behind.size, unproject: behind.unproject, project, flow: { value: new T.Vector2(...flow) }, water: { value: new T.Vector4(1 / clear, ripple, 1 / size, foam) } });
      shader.vertexShader = shader.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vPlace;').replace('#include <fog_vertex>', '#include <fog_vertex>\nvPlace = (modelMatrix * vec4(transformed, 1.)).xyz;');
      shader.fragmentShader = shader.fragmentShader.replace('#include <common>', `#include <common>
        precision highp sampler2DArray; uniform sampler2D waveMap, seenColor; uniform highp sampler2D seenDepth; uniform sampler2DArray layerMap; uniform float clock, rain, seenOn; uniform vec4 poles[${POLES}], water; uniform vec2 flow, seenSize; uniform mat4 unproject, project; varying vec3 vPlace; ${DROPS}
        vec3 seenAt(vec2 uv){ vec4 p = unproject * vec4(vec3(uv, texture2D(seenDepth, uv).x) * 2. - 1., 1.); return p.xyz / p.w; }
        // Pantulan di ruang layar: sinar ditelusuri di gambar benda padat; yang keluar layar kembali ke pantulan langit.
        vec4 mirrored(vec3 from, vec3 ray){ float step_ = .22 + .012 * -from.z, travel = step_ * (.4 + fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715))))), last = 0.;
          for (int i = 0; i < 26; i++) { vec3 q = from + ray * travel; vec4 s = project * vec4(q, 1.); vec2 uv = s.xy / s.w * .5 + .5; if (s.w <= 0. || uv.x < 0. || uv.x > 1. || uv.y < 0. || uv.y > 1.) break; float gap = seenAt(uv).z - q.z;
            if (gap > 0. && gap < step_ * 2.6 + .4) { float lo = last, hi = travel; for (int k = 0; k < 5; k++) { float m = (lo + hi) * .5; vec3 e = from + ray * m; vec4 t = project * vec4(e, 1.); vec2 w = t.xy / t.w * .5 + .5; if (seenAt(w).z > e.z) { hi = m; uv = w; } else lo = m; }
              if (texture2D(seenDepth, uv).x >= 1.) break; vec2 edge = smoothstep(vec2(0.), vec2(.09), uv) * smoothstep(vec2(0.), vec2(.09), 1. - uv); return vec4(texture2D(seenColor, uv).rgb, edge.x * edge.y * smoothstep(0., .12, ray.z * -1. + .72)); }
            last = travel; travel += step_; step_ *= 1.19; } return vec4(0.); }`)
        .replace('#include <normal_fragment_maps>', `
          float reach = length(vViewPosition), calm = 1. / (1. + reach * .02); vec2 at = vPlace.xz, stream = flow * clock;
          vec2 slope = (texture2D(waveMap, (at - stream) * water.z).xy - .5) * 1.1 + (texture2D(waveMap, mat2(.8, .6, -.6, .8) * (at - stream * .6) * water.z * .37 + clock * .008).xy - .5) * 1.6 + (texture2D(waveMap, mat2(.6, -.8, .8, .6) * (at - stream * 1.3) * water.z * 2.3 - clock * .013).xy - .5) * .5 * calm;
          slope *= water.y * calm * (.55 + .9 * texture(layerMap, vec3((at - stream * .4) * .023, 0.)).r); float churn = 0.;
          for (int i = 0; i < ${POLES}; i++) { vec4 pole = poles[i]; if (pole.z <= 0.) continue; vec2 off = at - pole.xy; float far = length(off), out_ = max(far - pole.w, 0.); if (out_ > 2.6) continue; float ring = sin(out_ * 15. - clock * 7.5) * exp(-out_ * 1.7) * pole.z; slope += off / max(far, .05) * ring * .28; churn = max(churn, pole.z * smoothstep(.16, .0, abs(out_ - .1)) + pole.z * .5 * smoothstep(.75, 1., ring / max(pole.z, .01)) * exp(-out_ * 1.2)); }
          if (rain > .02 && reach < 34.) slope += dropRings(at, clock) * .3 * rain * smoothstep(34., 14., reach);
          normal = normalize((viewMatrix * vec4(normalize(vec3(-slope.x, 1., -slope.y)), 0.)).xyz) * (gl_FrontFacing ? 1. : -1.);
          ${veil ? '#ifdef STEEP\nnormal = normalize(normalize(vNormal) + (viewMatrix * vec4(slope.x, 0., slope.y, 0.)).xyz * 1.6);\n#endif' : ''}`)
        .replace('#include <opaque_fragment>', veil ? '#include <opaque_fragment>' : `
          vec3 inward = normalize(-vViewPosition); float fresnel = .02 + .98 * pow(1. - clamp(dot(normal, -inward), 0., 1.), 5.), cover = diffuseColor.a, froth = 0.; vec3 murk = totalDiffuse, glint = min(reflectedLight.directSpecular * .4, vec3(1.3)) * (1. - .8 * smoothstep(.12, .7, length(fwidth(normal)))) * (1. - .85 * rain); reflectedLight.directSpecular = glint; totalSpecular = glint + reflectedLight.indirectSpecular; outgoingLight = murk + totalSpecular;
          vec4 lump = texture(layerMap, vec3((at - stream * .8) * .21 + slope * .05, 2.)), lace = texture(layerMap, vec3((at - stream) * .33 - slope * .05 + clock * .004, 2.)); lace.x = .3 * lace.x + .7 * clamp(1. - 3.4 * abs(lace.x - texture(layerMap, vec3((at - stream) * .39 + .37 + slope * .03 - clock * .005, 2.)).x), 0., 1.);
          if (seenOn > .5) { vec2 uv = gl_FragCoord.xy / seenSize; vec3 mine = -vViewPosition, bed = seenAt(uv); float thick = max(0., mine.z - bed.z); vec2 bend = normal.xy - (viewMatrix * vec4(0., 1., 0., 0.)).xy; vec2 uv2 = clamp(uv + bend * .5 * min(1., thick * .6) / max(1., -mine.z * .55), .002, .998); vec3 bed2 = seenAt(uv2); if (bed2.z > mine.z) { uv2 = uv; bed2 = bed; }
            float path = distance(bed2, mine); vec3 through = exp(-path * water.x * vec3(1.45, .95, 1.15)); vec3 body = texture2D(seenColor, uv2).rgb * through + murk * (1. - through);
            vec4 seen = mirrored(mine, reflect(inward, normalize(mix(normal, (viewMatrix * vec4(0., 1., 0., 0.)).xyz, .35)))); vec3 sky = reflectedLight.indirectSpecular; sky = mix(sky, seen.rgb * fresnel, seen.a);
            outgoingLight = body * (1. - fresnel) + sky + reflectedLight.directSpecular; cover = 1.;
            float down = thick * abs(dot(normalize(mine), (viewMatrix * vec4(0., 1., 0., 0.)).xyz)); froth = .7 * smoothstep(.2, .0, down + (lump.x - .5) * .22 + .04 * sin(clock * 1.3 + at.x * .7 + at.y)) * smoothstep(.42, .8, lace.x + .2 * smoothstep(.1, 0., down)); outgoingLight = mix(texture2D(seenColor, uv).rgb, outgoingLight, smoothstep(0., .03, down)); }
          froth = max(froth * water.w, churn * smoothstep(.4, .85, lace.x) * .7); outgoingLight = mix(outgoingLight, (totalDiffuse / max(diffuseColor.rgb, vec3(.02))) * vec3(.8, .84, .84), clamp(froth, 0., .9)); diffuseColor.a = max(cover, froth); gl_FragColor = vec4(outgoingLight, diffuseColor.a);`);
    };
    material.customProgramCacheKey = () => `air ${veil}`; return material;
  }
  return {
    make,
    // Tiang rumah dan kaki yang sedang berada di air: [x, z, kuat, jari-jari].
    setPoles(list) { poles.value.forEach((p, i) => (list[i] ? p.set(...list[i]) : p.set(0, 0, 0, 1))); },
    update(camera) { project.value.copy(camera.projectionMatrix); },
  };
}
