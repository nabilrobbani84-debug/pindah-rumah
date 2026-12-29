// Udara: kabut mengental di tempat rendah dan menyala ke arah matahari. Dipasang ke semua bahan yang mengenal kabut.
import * as T from 'three';

export const air = { glow: { value: new T.Color(0, 0, 0) }, sun: { value: new T.Vector3(0, 1, 0) }, low: { value: new T.Vector2(0, 0.3) }, beam: { value: new T.Color(1, 1, 1) } };
// Bawaan three.js tidak memberi jalan untuk nilai bersama, jadi dititipkan lewat onBeforeCompile bawaan maupun buatan sendiri.
export const share = (shader) => Object.assign(shader.uniforms, { airGlow: air.glow, airSun: air.sun, airLow: air.low });
// Panggil sebelum bahan pertama disusun.
export function installAir() {
  const chunk = T.ShaderChunk;
  chunk.fog_pars_vertex = chunk.fog_pars_vertex.replace('varying float vFogDepth;', 'varying float vFogDepth; varying vec3 vFogWay;');
  chunk.fog_vertex = chunk.fog_vertex.replace('vFogDepth = - mvPosition.z;', 'vFogDepth = - mvPosition.z; vFogWay = mvPosition.xyz * mat3(viewMatrix);');
  chunk.fog_pars_fragment = chunk.fog_pars_fragment.replace('varying float vFogDepth;', 'varying float vFogDepth; varying vec3 vFogWay; uniform vec3 airGlow, airSun; uniform vec2 airLow;');
  chunk.fog_fragment = chunk.fog_fragment.replace('gl_FragColor.rgb = mix( gl_FragColor.rgb, fogColor, fogFactor );', `
    float airFar = length(vFogWay), airRise = vFogWay.y * airLow.y, airBase = exp(-max(cameraPosition.y + 1., 0.) * airLow.y);
    float airThin = airLow.x * airBase * (abs(airRise) < 1e-3 ? 1. : (1. - exp(-airRise)) / airRise) * airFar;
    fogFactor = 1. - (1. - fogFactor) * exp(-min(airThin, 3.)); float airward = max(dot(vFogWay / max(airFar, 1e-3), airSun), 0.);
    gl_FragColor.rgb = mix(gl_FragColor.rgb, fogColor + airGlow * (pow(airward, 5.) * .55 + pow(airward, 40.) * .35), fogFactor);`);
  // Lampu yang padam atau di luar jangkauan, dan sisi yang membelakangi cahaya, tidak menyumbang apa pun: bayangan dan pantulannya tidak perlu dihitung.
  chunk.lights_fragment_begin = chunk.lights_fragment_begin.replaceAll('directLight.visible && receiveShadow', 'directLight.visible && receiveShadow && dot( geometryNormal, directLight.direction ) > 0.0')
    .replaceAll('\tRE_Direct( directLight,', '\tif ( directLight.visible && dot( geometryNormal, directLight.direction ) > 0.0 ) RE_Direct( directLight,');
  T.Material.prototype.onBeforeCompile = function (shader) { share(shader); };
}
