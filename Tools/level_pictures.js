// Potret kecil kelima dunia untuk pemilih level, diambil dari permainannya sendiri.
// Jalankan setelah Web/build.sh: node Tools/level_pictures.js [folder keluaran] [nama level]
// Butuh Playwright. THREE_DIR = paket three lokal bila cdn.jsdelivr.net tidak terjangkau.
const { chromium } = require('playwright'), http = require('http'), fs = require('fs'), path = require('path');
const ROOT = path.join(__dirname, '../out/web'), OUT = process.argv[2] ?? path.join(__dirname, '../Web/img'), ONLY = process.argv[3];
// Level: [tempat rumah, tinggi kamera, jarak, arah kamera, cuaca]
const SHOTS = { Kampung: [60, -13, 17, 0.62, 0], Lumpur: [52, -12, 16, 0.55, 2], Sungai: [66, -16, 19, 0.7, 0], Gunung: [92, -9, 19, 0.5, 0], Pesisir: [70, -13, 18, -0.6, 0] };
const [WIDTH, HEIGHT] = [448, 252];

(async () => {
  const server = http.createServer((request, response) => {
    const name = request.url.split('?')[0], file = path.join(ROOT, name === '/' ? 'index.html' : name);
    if (!file.startsWith(ROOT) || !fs.existsSync(file)) { response.writeHead(404); response.end(); return; }
    let data = fs.readFileSync(file); if (name === '/js/main.js') data = `${data}\nwindow.studioPeek = { begin, prefs, cam, applyPrefs, get view() { return view; }, get S() { return S; } };`;
    response.writeHead(200, { 'content-type': name.endsWith('.js') ? 'text/javascript' : 'text/html' }); response.end(data);
  }).listen(0);
  const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] }), page = await browser.newPage({ viewport: { width: WIDTH, height: HEIGHT }, deviceScaleFactor: 2 });
  page.on('pageerror', (error) => console.log(error.stack)); if (process.env.THREE_DIR) await page.route(/cdn\.jsdelivr\.net/, (route) => route.fulfill({ path: path.join(process.env.THREE_DIR, new URL(route.request().url()).pathname.replace(/^\/npm\/three@[\d.]+\//, '')), contentType: 'text/javascript', headers: { 'access-control-allow-origin': '*' } }));
  const { preset } = await import(path.join(ROOT, 'js/quality.js')), names = Object.keys(SHOTS);
  await page.addInitScript((text) => localStorage.setItem('pindah-rumah', text), JSON.stringify({ gfx: { ...preset('ultra'), dynamic: false, scale: 1 }, tutorial: false, shake: false, level: ONLY ? names.indexOf(ONLY) : 0, records: Object.fromEntries(names.map((name) => [name, { stars: 5 }])) }));
  await page.goto(`http://127.0.0.1:${server.address().port}/`); await page.waitForFunction(() => window.studioPeek?.view && document.getElementById('loading').hidden, null, { timeout: 120000 });
  await page.evaluate(async () => { Object.assign(window, await import('/js/core.js')); const real = requestAnimationFrame.bind(window); window.requestAnimationFrame = (f) => { window.nextFrame = f; return 0; }; await new Promise((done) => real(() => real(done))); });
  fs.mkdirSync(OUT, { recursive: true });
  for (const [name, [at, pitch, distance, yaw, sky]] of Object.entries(SHOTS)) {
    if (ONLY && name !== ONLY) continue;
    const url = await page.evaluate(async ({ level, at, pitch, distance, yaw, sky }) => {
      const { begin, prefs, cam, applyPrefs } = studioPeek; Object.assign(prefs, { level, sky, mode: 0, role: 'carrier' }); applyPrefs(); begin('match'); core.autopilot(1);
      for (let i = 0; i < 60 * 300 && core.state()[K.Pos] < at; i++) { core.step(); if (i % 6 === 0) core.view(0, STEP * 6); if (i % 60 === 0) core.takeCues(); }
      let clock = 1e6; const { camera, renderer } = studioPeek.view, look = camera.lookAt.bind(camera);
      // Kamera permainan dipinjam: letaknya diganti tepat sebelum gambar dibuat.
      camera.lookAt = (target) => { const p = pitch * Math.PI / 180, x = target.x, y = target.y, z = target.z; camera.position.set(x - Math.cos(p) * Math.cos(yaw) * distance, y - Math.sin(p) * distance, z - Math.cos(p) * Math.sin(yaw) * distance); look(x, y, z); };
      cam.snap = true; for (let i = 0; i < 5; i++) { nextFrame(clock); clock += 16.7; }
      camera.lookAt = look; const small = document.createElement('canvas'); [small.width, small.height] = [448, 252]; const pen = small.getContext('2d'); pen.imageSmoothingQuality = 'high'; pen.drawImage(renderer.domElement, 0, 0, 448, 252); return small.toDataURL('image/webp', 0.82);
    }, { level: names.indexOf(name), at, pitch, distance, yaw, sky });
    const data = Buffer.from(url.split(',')[1], 'base64'); fs.writeFileSync(path.join(OUT, `${name}.webp`), data); console.log(name, data.length, 'byte');
  }
  await browser.close(); server.close();
})().catch((error) => { console.error(error); process.exit(1); });
