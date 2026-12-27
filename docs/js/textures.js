// Tekstur prosedural: seluruhnya digambar dari rumus, tanpa berkas gambar.
import * as T from 'three';

export function randomFrom(seed) {
  let a = seed >>> 0;
  return () => { a = (a + 0x6d2b79f5) >>> 0; let t = a; t = Math.imul(t ^ (t >>> 15), t | 1); t ^= t + Math.imul(t ^ (t >>> 7), t | 61); return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
}

function canvasTexture(width, height, draw, { color = true } = {}) {
  const canvas = document.createElement('canvas');
  canvas.width = width; canvas.height = height;
  draw(canvas.getContext('2d'), width, height);
  const texture = new T.CanvasTexture(canvas);
  texture.wrapS = texture.wrapT = T.RepeatWrapping;
  texture.anisotropy = 4;
  if (color) texture.colorSpace = T.SRGBColorSpace;
  return texture;
}

// Serat kayu berjalan sepanjang V dan berulang tanpa sambungan.
function wood(contrast, lines) {
  return canvasTexture(256, 512, (g, w, h) => {
    const random = randomFrom(11);
    g.fillStyle = '#eceae6'; g.fillRect(0, 0, w, h);
    for (let i = 0; i < lines; i++) {
      const x = random() * w, wave = 2 + random() * 5, phase = random() * 6.28, turns = 1 + Math.floor(random() * 2);
      g.strokeStyle = `rgba(${random() < 0.75 ? '40,26,14' : '255,250,240'},${contrast * (0.05 + random() * 0.22)})`;
      g.lineWidth = 0.6 + random() * 2.2;
      for (const shift of [-w, 0, w]) {
        g.beginPath();
        for (let y = 0; y <= h; y += 16) g.lineTo(x + shift + Math.sin((y / h) * 6.283 * turns + phase) * wave, y);
        g.stroke();
      }
    }
    for (let i = 0; i < 5; i++) {
      const x = random() * w, y = random() * h;
      for (let r = 9; r > 1; r -= 2) { g.strokeStyle = `rgba(50,30,15,${0.16 * contrast})`; g.beginPath(); g.ellipse(x, y, r * 0.6, r * 1.6, 0, 0, 7); g.stroke(); }
    }
  });
}

function thatch() {
  return canvasTexture(256, 256, (g, w, h) => {
    const random = randomFrom(5);
    g.fillStyle = '#b9b1a4'; g.fillRect(0, 0, w, h);
    for (let i = 0; i < 1900; i++) {
      const x = random() * w, y = random() * h, length = 22 + random() * 60, lean = (random() - 0.5) * 10, shade = 90 + random() * 165;
      g.strokeStyle = `rgba(${shade},${shade * 0.95},${shade * 0.86},.55)`; g.lineWidth = 0.7 + random() * 1.5;
      for (const [dx, dy] of [[0, 0], [w, 0], [-w, 0], [0, h], [0, -h]]) { g.beginPath(); g.moveTo(x + dx, y + dy); g.lineTo(x + dx + lean, y + dy + length); g.stroke(); }
    }
  });
}

function bamboo() {
  return canvasTexture(64, 256, (g, w, h) => {
    const random = randomFrom(3);
    g.fillStyle = '#f2f0e4'; g.fillRect(0, 0, w, h);
    for (let i = 0; i < 90; i++) { g.fillStyle = `rgba(70,60,20,${random() * 0.12})`; g.fillRect(random() * w, 0, 1 + random() * 2, h); }
    for (const y of [40, 168]) { g.fillStyle = 'rgba(60,48,20,.55)'; g.fillRect(0, y, w, 4); g.fillStyle = 'rgba(255,255,240,.7)'; g.fillRect(0, y + 4, w, 4); }
  });
}

// Bercak halus untuk tanah, batu, dan dedaunan.
function speckle(size, count, dark, spread = 16) {
  return canvasTexture(size, size, (g, w, h) => {
    const random = randomFrom(count);
    g.fillStyle = '#e6e4e0'; g.fillRect(0, 0, w, h);
    for (let i = 0; i < count; i++) {
      const x = random() * w, y = random() * h, r = 0.7 + random() ** 4 * spread, light = random() < 0.5;
      g.fillStyle = light ? `rgba(255,255,255,${0.05 + random() * 0.14})` : `rgba(30,24,16,${dark * (0.05 + random() * 0.16)})`;
      for (const dx of [-w, 0, w]) for (const dy of [-h, 0, h]) {
        if (x + dx + r < 0 || x + dx - r > w || y + dy + r < 0 || y + dy - r > h) continue;
        g.beginPath(); g.ellipse(x + dx, y + dy, r, r * (0.6 + random() * 0.4), random() * 3, 0, 7); g.fill();
      }
    }
  });
}

// Anak daun menyirip melintang tulang daun, supaya pelepah kelapa tidak tampak seperti papan.
function leaf() {
  return canvasTexture(128, 128, (g, w, h) => {
    const random = randomFrom(21);
    g.fillStyle = '#dfe8d2'; g.fillRect(0, 0, w, h);
    for (let y = 0; y < h; y += 8) { g.fillStyle = `rgba(16,34,8,${0.34 + random() * 0.3})`; g.beginPath(); g.moveTo(0, y); g.lineTo(w, y + 3); g.lineTo(w, y + 5.4); g.lineTo(0, y + 3); g.fill(); g.fillStyle = `rgba(255,255,200,${0.1 + random() * 0.2})`; g.fillRect(0, y + 5, w, 2); }
  });
}

// Kotak-kotak lipa' sabbe (sarung sutra Bugis). Putih supaya warnanya datang dari tiap tokoh.
function plaid() {
  return canvasTexture(128, 128, (g, w, h) => {
    g.fillStyle = '#ffffff'; g.fillRect(0, 0, w, h);
    const bands = [[0, 26, 'rgba(0,0,0,.42)'], [34, 5, 'rgba(255,214,90,.75)'], [64, 18, 'rgba(0,0,0,.26)'], [92, 4, 'rgba(255,255,255,.9)'], [104, 4, 'rgba(255,214,90,.6)']];
    for (const [at, size, color] of bands) { g.fillStyle = color; g.fillRect(at, 0, size, h); g.fillRect(0, at, w, size); }
  });
}

function waterNormal() {
  return canvasTexture(256, 256, (g, w, h) => {
    const random = randomFrom(8), waves = Array.from({ length: 26 }, () => ({ u: Math.round((random() - 0.5) * 18), v: Math.round((random() - 0.5) * 18), p: random() * 6.28, a: 0.3 + random() }));
    const image = g.createImageData(w, h);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      let dx = 0, dy = 0;
      for (const k of waves) { const c = Math.cos(((x * k.u + y * k.v) / w) * 6.2832 + k.p) * k.a; dx += c * k.u; dy += c * k.v; }
      const i = (y * w + x) * 4, scale = 0.022, length = Math.hypot(dx * scale, dy * scale, 1);
      image.data[i] = 128 + (127 * dx * scale) / length; image.data[i + 1] = 128 + (127 * dy * scale) / length; image.data[i + 2] = 128 + 127 / length; image.data[i + 3] = 255;
    }
    g.putImageData(image, 0, 0);
  }, { color: false });
}

function puff() {
  return canvasTexture(64, 64, (g) => { const glow = g.createRadialGradient(32, 32, 2, 32, 32, 31); glow.addColorStop(0, 'rgba(255,255,255,1)'); glow.addColorStop(0.5, 'rgba(255,255,255,.55)'); glow.addColorStop(1, 'rgba(255,255,255,0)'); g.fillStyle = glow; g.fillRect(0, 0, 64, 64); });
}

export function makeTextures() {
  return { woodOld: wood(1.1, 210), wood: wood(0.62, 170), thatch: thatch(), bamboo: bamboo(), ground: speckle(1024, 9000, 0.42, 11), stone: speckle(256, 900, 1.6), leaf: leaf(), plaid: plaid(), water: waterNormal(), crown: speckle(256, 1500, 1.7, 9), puff: puff() };
}
