// Empat browser sungguhan menyelesaikan satu level bersama lewat server ruang: node Tools/four_browsers.js [alamat] [level]
// Tanpa alamat, dipakai peniru server dari room_server.mjs dan hasil Web/build.sh. Butuh Playwright dengan Chromium.
// Setiap browser punya penyimpanan dan jeda jaringan sendiri. Orangnya tiruan: hanya melihat keadaan dan menggerakkan gamepad,
// jadi semua input melewati jalan yang sama dengan pemain. Empat jaringan sungguhan tetap harus dicoba empat orang.
// THREE_DIR: folder paket three, bila cdn.jsdelivr.net tidak bisa dijangkau.
const { chromium } = require('playwright'), path = require('path');
const PEOPLE = [
  { name: 'Rani', net: [15, 10, 0], view: { width: 640, height: 400 } },
  { name: 'Bayu', net: [40, 30, 0.002], view: { width: 640, height: 400 } },
  { name: 'Sitti', net: [90, 60, 0.01], view: { width: 390, height: 700 } },
  { name: 'Andi', net: [150, 80, 0.02], view: { width: 390, height: 700 } },
]; // jeda, sebaran, dan peluang tersendat 0,3 detik; dalam milidetik, sekali jalan
const GRIPS = [0, 4, 3, 7], T0 = Date.now(), say = (...words) => console.log(((Date.now() - T0) / 1000).toFixed(1).padStart(6), ...words);

// Sebelum halaman dimuat: gambar 3D dilewati (empat layar tanpa GPU terlalu berat), dan sambungan diberi jeda berurutan seperti TCP.
function prepare({ prefs, net: [wait, spread, stall] }) {
  if (!localStorage.getItem('pindah-rumah')) localStorage.setItem('pindah-rumah', JSON.stringify(prefs));
  for (const name of ['drawElements', 'drawArrays', 'drawElementsInstanced', 'drawArraysInstanced', 'drawRangeElements']) WebGL2RenderingContext.prototype[name] = () => {};
  const Real = window.WebSocket, late = () => wait + Math.random() * spread + (Math.random() < stall ? 300 : 0);
  const lane = () => { let last = 0; return (run) => { const at = Math.max(last, performance.now() + late()); last = at; setTimeout(run, at - performance.now()); }; };
  window.WebSocket = class extends Real {
    constructor(...all) { super(...all); this.up = lane(); this.down = lane(); }
    send(data) { this.up(() => { if (this.readyState === 1) super.send(data); }); }
    set onmessage(run) { super.onmessage = run && ((event) => this.down(() => run.call(this, event))); }
  };
  window.stick = { id: 'uji', connected: true, axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })) };
  navigator.getGamepads = () => [window.stick];
}
// Di dalam halaman: menerjemahkan kehendak pemain tiruan ke tongkat dan tombol gamepad.
async function takeOver({ play, wantGrip }) {
  const game = await import(new URL('js/core.js', location.href)), { core, K, Phase } = game, real = core.input, buttons = window.stick.buttons, until = new Map();
  let yaw = 0.12, lift = -1; const push = (i, seconds) => until.set(i, performance.now() + seconds * 1000), hold = (i, on) => { buttons[i].pressed = on; };
  // Kamera menoleh sendiri mengikuti jalan; arahnya terbaca dari tongkat yang baru saja dipakai halaman dan gerak yang dihasilkannya.
  core.input = (...input) => { const [right, back] = window.stick.axes; if (Math.hypot(input[0], input[1]) > 0.3) yaw = Math.atan2(input[1], input[0]) - Math.atan2(right, -back); lift = input[2]; return real.apply(core, input); };
  const wish = Object.create(core, {
    input: { value: (x, y, up, brace, interact) => {
      const c = Math.cos(yaw), s = Math.sin(yaw), f = c * x + s * y, r = c * y - s * x, m = Math.min(1, Math.hypot(f, r)), k = m > 0.02 ? (0.18 + 0.77 * m) / Math.hypot(f, r) : 0;
      window.stick.axes[0] = r * k; window.stick.axes[1] = -f * k;
      hold(7, brace); if (interact) push(2, 0.1); if (up === 1) push(0, 0.05); else if (up === 0 && lift === -1) push(0, 0.1); else if (up === -1 && lift !== -1) push(1, 0.1);
    } },
    grab: { value: () => push(2, 0.12) }, callout: { value: () => push(3, 0.12) },
  });
  const player = { m: { ...game, core: wish }, S: null, hands: true, press: 0, wantGrip, party: { state: 'host' }, play: new Function(`return function ${play}`)() }, seen = { slips: 0, last: 0 };
  setInterval(() => {
    const S = core.state(), playing = !document.getElementById('hud').hidden && !document.querySelector('dialog[open]');
    for (const i of [0, 1, 2, 3]) hold(i, (until.get(i) ?? 0) > performance.now()); if (!playing || !S) { window.stick.axes.fill(0); hold(7, false); return; }
    player.S = S; player.press -= 1 / 30; if (S[K.Phase] !== Phase.Finished) player.play();
    const x = S[K.Pos]; if (x < seen.last - 0.3) seen.slips++; seen.last = Math.max(x, seen.last); // rumah tidak boleh melompat mundur di layar
  }, 33);
  window.report = () => { const S = core.state(); return { x: S[K.Pos], clock: S[K.Time], phase: S[K.Phase], mode: S[K.MyMode], grip: S[K.MyGrip], slips: seen.slips, note: `keseimbangan ${S[K.Balance]}, tinggi ${S[K.Pos + 2].toFixed(2)}, angkat ${lift}, tersangkut ${S[K.Snag]}, arah ${yaw.toFixed(2)}`, playing: !document.getElementById('hud').hidden }; };
}

(async () => {
  const address = process.argv[2]?.startsWith('http') ? process.argv[2].replace(/\/$/, '') : null, level = Number(process.argv[address ? 3 : 2] ?? 2);
  const server = address ? null : await (await import('./room_server.mjs')).startServer({ page: (html) => html.replace(/(<meta name="pindah-rumah:server" content=")[^"]*/, '$1.') }), url = address ?? server.url;
  const { Player, cleanUp } = await import('../Web/test_players.mjs'); cleanUp(); const play = Player.prototype.play.toString();
  const browsers = await Promise.all([1, 2].map(() => chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--disable-background-timer-throttling', '--disable-renderer-backgrounding'] })));
  const problems = [], pages = [];
  const ready = (page) => page.waitForFunction(() => document.getElementById('loading').hidden, null, { timeout: 90000 });
  for (const [i, person] of PEOPLE.entries()) {
    const context = await browsers[i % 2].newContext({ viewport: person.view }), prefs = { name: person.name, character: i, level, team: 5, tier: 1, mode: 0, role: 'carrier', quality: 0, tutorial: false, records: Object.fromEntries(['Kampung', 'Lumpur', 'Sungai', 'Gunung', 'Pesisir'].map((name) => [name, { stars: 3 }])) };
    if (process.env.THREE_DIR) { await context.route(/cdn\.jsdelivr\.net/, (route) => route.fulfill({ path: path.join(process.env.THREE_DIR, new URL(route.request().url()).pathname.replace(/^.*three@[\d.]+\//, '')), contentType: 'text/javascript', headers: { 'access-control-allow-origin': '*' } })); await context.route(/fonts\.g/, (route) => route.fulfill({ body: '', contentType: 'text/css' })); }
    await context.addInitScript(prepare, { prefs, net: person.net }); const page = await context.newPage(); pages.push(page);
    page.on('pageerror', (error) => problems.push(`${person.name}: ${error.message}`)); page.on('console', (m) => { if (m.type() === 'error') problems.push(`${person.name}: ${m.text().slice(0, 200)}`); });
  }
  const [host, ...guests] = pages, open = async (page, hash = '') => { await page.goto(`${url}/${hash}`); await ready(page); };
  await open(host); await host.click('#friends-open'); await host.click('#host-open'); await host.waitForFunction(() => /^[A-Z]{5}$/.test(document.getElementById('room-now').textContent.trim()), null, { timeout: 20000 });
  const code = (await host.textContent('#room-now')).trim(); say('ruang', code, 'di', url);
  const join = async (page) => { await open(page, `#ruang=${code}`); await page.waitForFunction(() => document.getElementById('friends').open); await page.click('#room-join'); };
  for (const page of guests) await join(page);
  await host.waitForFunction((n) => document.querySelectorAll('#members li').length === n, PEOPLE.length, { timeout: 30000 }); say('empat orang berkumpul');
  for (const [i, page] of pages.entries()) await page.evaluate(takeOver, { play, wantGrip: GRIPS[i] });
  await host.click('#play'); const start = Date.now(); let apart = 0, told = 0, again = null, left = false;
  for (;;) {
    await host.waitForTimeout(1000); const all = await Promise.all(pages.map((page) => page.evaluate(() => window.report?.() ?? null).catch(() => null))), [h] = all;
    // Selisih yang wajar: rumah di layar tamu tertinggal sebesar jeda jaringan.
    if (h.phase === 1 && !left) for (const one of all.slice(1)) if (one?.playing && one.clock > 1) apart = Math.max(apart, Math.abs(one.x - h.x));
    if (Date.now() - start > told * 15000) { told++; say(all.map((one, i) => (one ? `${PEOPLE[i].name} ${one.x.toFixed(1)} m${one.mode === 1 || one.grip >= 0 ? ' memegang' : ''}` : `${PEOPLE[i].name} -`)).join(' | '), '|', h.note); }
    if (!again && h.x > 60) { // di tengah jalan, orang dengan jaringan terburuk memuat ulang halamannya
      left = true; const t = Date.now(); again = guests[2].reload().then(() => ready(guests[2])).then(() => guests[2].waitForFunction(() => !document.getElementById('hud').hidden, null, { timeout: 40000 })).then(() => guests[2].evaluate(takeOver, { play, wantGrip: GRIPS[3] })).then(() => { say(`${PEOPLE[3].name} kembali ke perjalanan setelah ${((Date.now() - t) / 1000).toFixed(1)} detik`); setTimeout(() => { left = false; }, 2000); });
    }
    if (h.phase === 3) break; if (Date.now() - start > 480000) { say('BELUM SAMPAI di', h.x.toFixed(1)); problems.push('level tidak selesai'); break; }
  }
  await again; await Promise.all(pages.map((page) => page.waitForFunction(() => document.getElementById('results').open, null, { timeout: 30000 })));
  const totals = await Promise.all(pages.map((page) => page.evaluate(() => [...document.querySelectorAll('#scores td')].map((cell) => cell.textContent).join(' ')))), slips = await Promise.all(pages.map((page) => page.evaluate(() => window.report().slips)));
  say(`sampai di tujuan setelah ${((Date.now() - start) / 1000).toFixed(0)} detik; selisih letak rumah terbesar ${apart.toFixed(2)} m; lompatan mundur ${slips.join(', ')}`); say('hasil:', totals[0]);
  if (new Set(totals).size !== 1) problems.push(`hasil berbeda: ${totals.join(' / ')}`); if (slips.some(Boolean)) problems.push('rumah melompat');
  await Promise.all(browsers.map((browser) => browser.close())); await server?.stop();
  console.log(problems.length ? `GAGAL\n${problems.join('\n')}` : 'Empat browser lolos.'); process.exit(problems.length ? 1 : 0);
})().catch((error) => { console.error(error); process.exit(1); });
