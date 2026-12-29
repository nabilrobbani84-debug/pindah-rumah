// Pemutar musik. Lagunya disusun MusicComposer di PRSimCore; berkas ini membunyikan tiap nada lewat Web Audio,
// yang mencampurnya di utas suara sendiri. Bunyi tiap alat disiapkan sedikit demi sedikit, satu setiap kali dipanggil.
import { core } from './core.js';

const RATE = 24000, AHEAD = 0.4, KACAPI = 0, SULING = 1, GONG = 3, ENDING = 5.2;

export function makeMusic(context, output) {
  const level = context.createGain(), duck = context.createGain(), bank = new Map(), mood = { theme: 0, live: false, hurry: false, energy: 0.3, mellow: 0 };
  level.gain.value = 0; duck.connect(level).connect(output);
  // Gema halaman yang pendek, hanya untuk alat bernada.
  const air = context.createGain(), dark = context.createBiquadFilter(); air.gain.value = 0.26; dark.type = 'lowpass'; dark.frequency.value = 2100; air.connect(dark);
  for (const [seconds, side] of [[0.137, -0.7], [0.211, 0.7]]) { const wait = context.createDelay(0.5), back = context.createGain(), pan = new StereoPannerNode(context, { pan: side }); wait.delayTime.value = seconds; back.gain.value = 0.34; dark.connect(wait); wait.connect(back).connect(wait); wait.connect(pan).connect(duck); }
  const voices = [0, 1, 2, 3, 4].map((voice) => {
    const [gain, side] = core.music.mix(voice), bus = context.createGain(), pan = new StereoPannerNode(context, { pan: side }); bus.gain.value = gain; bus.connect(pan).connect(duck);
    if (voice === KACAPI || voice === SULING || voice === GONG) pan.connect(air); return bus;
  });
  core.music.restart(); let songAt = 0, composed = 0, quietUntil = 0, wanted = [], prepared = -1, loud = 0, coming = [];

  const keyOf = (n) => `${n.voice},${n.pitch},${n.length}`;
  function sample(n) {
    const key = keyOf(n); let buffer = bank.get(key);
    if (!buffer) { const data = core.music.note(n.voice, n.pitch, n.length); buffer = context.createBuffer(1, data.length, RATE); buffer.copyToChannel(data, 0); bank.set(key, buffer); }
    return buffer;
  }
  function strike(n, at) {
    const source = context.createBufferSource(), loudness = context.createGain(); source.buffer = sample(n); loudness.gain.value = n.gain; source.connect(loudness).connect(voices[n.voice]);
    source.start(Math.max(at, context.currentTime)); coming.push({ source, at }); source.onended = () => loudness.disconnect();
  }
  // Bunyi satu lagu disiapkan satu per satu; milik lagu sebelumnya dilepas.
  function prepare() {
    if (prepared !== mood.theme) { prepared = mood.theme; wanted = core.music.palette(prepared); const keys = new Set(wanted.map(keyOf)); for (const key of bank.keys()) if (!keys.has(key)) bank.delete(key); }
    while (wanted.length) { const n = wanted.pop(); if (!bank.has(keyOf(n))) { sample(n); return; } }
  }

  return {
    mood, bank,
    setVolume(v) { if (v === loud) return; loud = v; level.gain.setTargetAtTime(v, context.currentTime, 0.15); },
    // Beri tempat bagi bunyi besar: musik mundur sebentar lalu kembali.
    dip(depth = 0.35, seconds = 0.7) { const now = context.currentTime; duck.gain.cancelScheduledValues(now); duck.gain.setTargetAtTime(depth, now, 0.03); duck.gain.setTargetAtTime(1, now + seconds, 0.5); },
    ending(won) {
      const now = context.currentTime + 0.05; for (const { source, at } of coming) if (at > now) source.stop();
      coming = []; quietUntil = now + ENDING; if (loud > 0) for (const n of core.music.ending(mood.theme, won)) strike(n, now + n.at);
    },
    update() {
      const now = context.currentTime; prepare(); coming = coming.filter(({ at }) => at > now);
      if (loud <= 0 || now < quietUntil) return;
      if (songAt + composed < now) songAt = now + 0.06 - composed; // mulai lagi setelah jeda, tab yang disembunyikan, atau penutup
      const until = now + AHEAD - songAt; if (until <= composed) return;
      for (const n of core.music.compose(until, mood)) strike(n, songAt + n.at);
      composed = until;
    },
  };
}
