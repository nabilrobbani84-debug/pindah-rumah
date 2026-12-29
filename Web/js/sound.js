// Suara prosedural dari PRSimCore: efek dibuat saat pertama dipakai, latar alam dirender berkelanjutan, musik dijadwalkan music.js.
import { core, Sound } from './core.js';
import { makeMusic } from './music.js';

const RATE = 48000, CHUNK = 8192, VARIANTS = 3;
const HUSH = { [Sound.Thunder]: 0.45, [Sound.Collapse]: 0.2, [Sound.Fanfare]: 0.4 }; // bunyi besar yang membuat musik mundur sebentar
let context = null, master, effects, tune, nextChunk = 0;
const bank = {}, params = { wind: 0.3, rain: 0, river: 0, birds: 1 }, song = { theme: 0, live: false, hurry: false, energy: 0.3, mellow: 0 };
let volume = 0.8, musicVolume = 0.5, active = 0;

function buffer(id) {
  const variant = Math.floor(Math.random() * VARIANTS), key = id * VARIANTS + variant;
  if (!bank[key]) { const data = core.sound(id, variant); bank[key] = context.createBuffer(1, data.length, RATE); bank[key].copyToChannel(data, 0); }
  return bank[key];
}

export const sound = {
  // Harus dipanggil dari klik atau tombol, sesuai aturan browser.
  start() {
    if (context) { if (context.state === 'suspended') context.resume().catch(() => {}); return; }
    const Context = window.AudioContext || window.webkitAudioContext;
    if (!Context) return;
    try {
      context = new Context({ sampleRate: RATE });
      const limiter = context.createDynamicsCompressor(); limiter.threshold.value = -10; limiter.ratio.value = 6;
      master = context.createGain(); master.gain.value = volume; master.connect(limiter); limiter.connect(context.destination);
      effects = context.createGain(); effects.connect(master);
      tune = makeMusic(context, master); Object.assign(tune.mood, song); tune.setVolume(musicVolume);
      context.resume().catch(() => {});
    } catch { context = null; }
  },
  setVolume(v) { volume = v; if (master) master.gain.setTargetAtTime(v, context.currentTime, 0.05); },
  pause(on) { if (context) (on ? context.suspend() : context.resume()).catch(() => {}); },
  setMusic(v) { musicVolume = v; tune?.setVolume(v); },
  ambient(next) { Object.assign(params, next); },
  // Suasana musik; selama rumah digotong tenaganya dihitung PRSimCore dari keadaan rumah.
  mood(next) { Object.assign(song, next); if (tune) Object.assign(tune.mood, song); },
  ending(won) { if (context?.state === 'running') tune.ending(won); },
  play(id, x, y, z, gain = 1) {
    if (!context || context.state !== 'running' || active > 26) return;
    const source = context.createBufferSource(), level = context.createGain(), panner = new PannerNode(context, { panningModel: 'equalpower', distanceModel: 'inverse', refDistance: 7, rolloffFactor: 1.1, positionX: x, positionY: z, positionZ: y });
    source.buffer = buffer(id); source.playbackRate.value = 0.94 + Math.random() * 0.12; level.gain.value = gain; if (id in HUSH && gain > 0.7) tune.dip(HUSH[id], source.buffer.duration * 0.45);
    source.connect(level).connect(panner).connect(effects);
    active++; source.onended = () => { active--; panner.disconnect(); }; source.start();
  },
  ui(id, gain = 1) {
    if (!context || context.state !== 'running') return;
    const source = context.createBufferSource(), level = context.createGain();
    source.buffer = buffer(id); level.gain.value = gain; if (id in HUSH) tune.dip(HUSH[id], source.buffer.duration * 0.45); source.connect(level).connect(effects); source.start();
  },
  click(strong = false) { this.ui(Sound.Click, strong ? 0.8 : 0.5); },
  bought() { this.ui(Sound.Fanfare, 0.55); },
  update(camera, forward) {
    if (!context || context.state !== 'running') return;
    const l = context.listener, p = camera.position;
    if (l.positionX) { l.positionX.value = p.x; l.positionY.value = p.y; l.positionZ.value = p.z; l.forwardX.value = forward.x; l.forwardY.value = forward.y; l.forwardZ.value = forward.z; l.upX.value = 0; l.upY.value = 1; l.upZ.value = 0; }
    else { l.setPosition(p.x, p.y, p.z); l.setOrientation(forward.x, forward.y, forward.z, 0, 1, 0); }
    if (nextChunk < context.currentTime) nextChunk = context.currentTime + 0.06;
    while (nextChunk < context.currentTime + 0.45) {
      const chunk = context.createBuffer(1, CHUNK, RATE), source = context.createBufferSource();
      chunk.copyToChannel(core.ambient(CHUNK, params), 0);
      source.buffer = chunk; source.connect(master); source.start(nextChunk); nextChunk += CHUNK / RATE;
    }
    tune.update();
  },
};
