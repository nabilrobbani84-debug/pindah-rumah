// Alur permainan: menu, pertandingan, input, kamera, HUD, dan hasil. Aturannya ada di PRSimCore.
import texts from './strings.js';
import { core, SessionPhase, STEP, K, Mode, Phase, Balance, Sections, Cue, Inside, Event, Items, Sound, GRIPS, GRIP_SIZE, GRIP_COUNT, ITEMS, ITEM_SIZE, PLAYERS, PLAYER_SIZE, BODIES, BODY_SIZE, BODY_COUNT, MAX_PLAYERS, Levels, Modes, RACE, DAILY, CHALLENGE, ENDLESS, Rules, ROUTES, legCode, legOf, routeOf, Medals, Weathers, Falling, Struck, CHARACTERS, progress } from './core.js';
import { sound } from './sound.js';
import { makeParty } from './party.js';
import { makeCareer } from './career.js';
import { makeBoard } from './board.js';
import { makeRooms, serverAddress, inviteLink, takeInvite } from './rooms.js';
import { CHOICES, PRESETS, SCALE, preset, named, recommend, fourK, lighter, risk, native4K, fitting, untuned } from './quality.js';
import { makeMonitor } from './monitor.js';
import { HOURS, defaults, readPrefs, keepRecord, levelOpen, canPlay, today } from './prefs.js';
import { makeRecorder, loadGhost } from './ghost.js';
import { makePad, moveFocus, turnOption } from './gamepad.js';

const found = new Map(); // elemen dicari sekali saja; yang sudah dibangun ulang dicari lagi
const $ = (id) => { let element = found.get(id); if (!element?.isConnected) { element = document.getElementById(id); found.set(id, element); } return element; };
const clamp = (x, a, b) => Math.min(b, Math.max(a, x));
const coarse = matchMedia('(pointer: coarse)').matches, calm = matchMedia('(prefers-reduced-motion: reduce)').matches;

// ---- Pilihan yang disimpan di peramban ini
let saved = null; try { saved = JSON.parse(localStorage.getItem('pindah-rumah') || 'null'); } catch { /* penyimpanan bisa diblokir */ }
const base = defaults({ coarse, calm }), prefs = readPrefs(saved, base);
let stored = true; // false: peramban menolak menyimpan, dan pemain diberi tahu
const keep = (key, text) => { try { localStorage.setItem(key, text); stored = true; } catch { stored = false; } $('me-lost').hidden = stored; };
const save = () => keep('pindah-rumah', JSON.stringify(prefs));
keep('pindah-rumah-uji', '1'); // simpanan lama tidak ditulis ulang sebelum pemain mengubah sesuatu
// Tab lain dari peramban yang sama ikut memperbarui rekor dan koin, supaya tidak saling menimpa.
addEventListener('storage', (event) => {
  if (event.key !== 'pindah-rumah' || !event.newValue) return;
  let other; try { other = readPrefs(JSON.parse(event.newValue), base); } catch { return; }
  prefs.progress = other.progress; prefs.records = other.records; prefs.unlocked = Math.max(prefs.unlocked, other.unlocked);
  if (stage === 'menu') buildMenu();
});
const t = (key, ...values) => (texts[prefs.lang][key] ?? key).replace(/\{(\d)\}/g, (_, i) => values[i] ?? '');
// Tulis ke halaman hanya bila isinya berubah. Nilai terakhir diingat di sini, jadi halaman tidak perlu dibaca ulang setiap frame.
const written = new WeakMap();
const once = (element, key, value, write) => { let memo = written.get(element); if (!memo) written.set(element, (memo = {})); if (memo[key] !== value) { memo[key] = value; write(element, key, value); } };
const intoStyle = (element, key, value) => { element.style[key] = value; }, intoAttribute = (element, key, value) => { element.setAttribute(key, value); };
const setStyle = (element, key, value) => once(element, key, value, intoStyle), setAttribute = (element, key, value) => once(element, key, value, intoAttribute);
const setText = (element, value) => { if (element.textContent !== value) element.textContent = value; };
const comma = (value) => (prefs.lang === 'id' ? value.replace('.', ',') : value);
const exact = (seconds) => comma(`${Math.floor(seconds / 60)}:${(Math.floor(seconds * 10) / 10 % 60).toFixed(1).padStart(4, '0')}`);
const time = (seconds) => `${Math.floor(seconds / 60)}:${String(Math.floor(seconds % 60)).padStart(2, '0')}`;

function fail(key, error) { console.error(error); $('loading').hidden = false; $('loading-text').textContent = t(key); $('bar').hidden = true; }
const loaded = (part) => new Promise((done) => { $('bar').firstElementChild.style.width = `${part}%`; requestAnimationFrame(() => setTimeout(done, 0)); });

// ---- Muat grafis
let T, kit, view;
$('loading-text').textContent = t('Menu.Loading');
await loaded(25);
try { T = await import('three'); } catch (error) { fail('Web.LoadFailed', error); throw error; }
await loaded(50);
const canvas = $('view');
try {
  const renderer = new T.WebGLRenderer({ canvas, antialias: false, powerPreference: 'high-performance' });
  const [textures, kitModule, world, house, figures, markers, studio, graphicsModule, bakery, airModule] = await Promise.all(['./textures.js', './kit.js', './world.js', './house.js', './figures.js', './markers.js', './studio.js', './graphics.js', './bake.js', './air.js'].map((file) => import(file)));
  kit = kitModule; airModule.installAir(); const baker = bakery.makeBaker(renderer);
  renderer.toneMapping = T.ACESFilmicToneMapping; renderer.localClippingEnabled = true;
  renderer.shadowMap.enabled = true; renderer.shadowMap.type = T.PCFShadowMap;
  const scene = new T.Scene(), camera = new T.PerspectiveCamera(55, 1, 0.2, 900), maps = textures.makeTextures(), materials = kit.makeMaterials(maps, baker);
  const graphics = await graphicsModule.buildGraphics(renderer, scene, camera, { coarse });
  // Pemain yang belum pernah memilih mendapat mutu yang cocok untuk kartu grafisnya.
  base.gfx = recommend(graphics.gpu); if (!prefs.picked && untuned(prefs.tuned, graphics.gpuName, 0)) { prefs.gfx = { ...base.gfx }; prefs.tuned = null; }
  await loaded(70);
  const built = world.buildWorld(scene, renderer, maps, materials, baker, graphics.behind, graphics.compile); graphics.extraBytes = built.bytes;
  core.showLevel(prefs.level);
  await loaded(90);
  view = { baker, renderer, scene, camera, graphics, world: built, house: house.buildHouse(scene, materials, maps, baker), figures: figures.buildFigures(scene, maps, baker), swatch: figures.swatch };
  view.markers = markers.buildMarkers(scene, view.figures, view.house.root); view.ghost = house.buildGhost(scene); view.studio = studio.buildStudio(renderer, scene, maps, materials, baker);
  kit.settle(scene); kit.settle(view.studio.scene);
} catch (error) { fail('Web.NoGraphics', error); throw error; }

// ---- Keadaan
let stage = 'menu', paused = false, spare = 0, S = null, finishAt = 0, lifted = false, shake = 0, lastIntegrity = 100, creak = 1, order = [], names = [], fits = [], role = 'carrier', seats = '', match = { level: prefs.level, mode: 0, tier: 1, team: 5, day: 0, rule: 0, sky: -1 };
let lastMode = -1, lastBalance = 0, alarmAt = 0, hitAt = 0, moving = [0, 0], fell = false, lastWash = 0, rumble = 0, nail = 0, mended = 1, toppleAt = 0;
const OBSTACLES = ['Obstacle.Palm', 'Obstacle.Tree', 'Obstacle.Rock', 'Obstacle.Fence', 'Obstacle.Well', 'Obstacle.Cart', 'Obstacle.Buffalo', 'Obstacle.Bamboo', 'Obstacle.Boat'], ROCK = 2, CART = 5;
let shape = core.shape(), obstacles = core.obstacles(), riverSpan = null, recorder = null, ghost = null;
const racing = () => stage === 'match' && match.mode === RACE;
let party = null, partyStatus = 'connecting'; // connecting, ready, off
const hosting = () => party?.state === 'host', guesting = () => party?.state === 'guest', together = () => !!party && party.state !== 'off';
const keys = new Set(), touch = { on: false, stick: null, x: 0, y: 0, look: null, held: new Set() }, pad = makePad();
let usingPad = false;
const cam = { yaw: 0, pitch: -20, pivot: new T.Vector3(), distance: 12, snap: true, touched: -9, x: 0, y: 0 };
const nameOf = (slot) => (stage === 'match' && slot === S?.[K.Human] ? t('Web.You') : names[slot] || t(`Character.${order[slot] ?? slot}`));
const wrap = (angle) => Math.atan2(Math.sin(angle), Math.cos(angle));
const houseYaw = () => { const [w, x, y, z] = [S[K.Rot], S[K.Rot + 1], S[K.Rot + 2], S[K.Rot + 3]]; return Math.atan2(2 * (w * z + x * y), 1 - 2 * (y * y + z * z)); };

// Tokoh per slot: pilihan orang dulu, lalu bot memakai yang tersisa. Semua halaman menghitung urutan yang sama.
function dress(members) {
  const free = [0, 1, 2, 3, 4, 5, 6, 7].filter((i) => !members.some((p) => p.character === i));
  order = Array.from({ length: MAX_PLAYERS }, (_, slot) => members.find((p) => p.slot === slot)?.character ?? free.shift() ?? slot);
  names = Array.from({ length: MAX_PLAYERS }, (_, slot) => members.find((p) => p.slot === slot)?.name ?? '');
  fits = Array.from({ length: MAX_PLAYERS }, (_, slot) => members.find((p) => p.slot === slot)?.wear ?? [0, 0]);
}
// Tempat, tantangan, aturan, cuaca, dan tanggal untuk pilihan mode sekarang. Cuaca hanya bisa dipilih di mode Cerita. Harian ditentukan tanggal, bukan pilihan pemain.
const routeNow = () => (prefs.route < 0 ? progress.routeOf(today()) : prefs.route), routeText = (route) => String(route).padStart(4, '0');
function plan() {
  const { mode, team } = prefs, daily = mode === DAILY ? progress.daily(today()) : null, rule = mode === CHALLENGE ? prefs.rule : 0;
  return { mode, level: mode === ENDLESS ? legCode(routeNow(), 0) : daily?.level ?? prefs.level, tier: daily?.tier ?? (rule ? 2 : mode === ENDLESS ? 1 : prefs.tier), team, day: daily || rule ? today() : 0, rule, sky: mode === 0 ? prefs.sky : -1 };
}
const endless = () => stage === 'match' && match.mode === ENDLESS;
// Baca bentuk tempat yang baru ditampilkan.
function survey() {
  shape = core.shape(); obstacles = core.obstacles();
  const wet = shape.stages.filter(({ kind }) => ['Bridge', 'River', 'Narrow', 'Raft'].includes(kind)); riverSpan = wet.length ? [wet[0].from + 4, wet.at(-1).to - 4] : null;
}

// ---- Tanpa Akhir: etape berikutnya disiapkan selama etape ini dijalani, lalu ditukar di balik tirai saat istirahat habis.
let arrivedAt = 0; // waktu tirai mulai dibuka lagi
const nextLeg = () => S[K.Place] + 1, onBreak = () => S[K.Phase] === Phase.Rest;
// Host menahan simulasi sebentar bila daratan berikutnya belum siap, jadi tidak ada yang mulai berjalan di layar kosong.
const holding = () => endless() && !guesting() && onBreak() && S[K.Rest] < 0.25 && !view.world.ready(nextLeg());
function tendLegs() {
  if (!S || trip || $('results').open) return;
  if (S[K.Place] === view.world.place) { if (endless() && core.clock > 3) view.world.prepare(nextLeg()); return; }
  const place = S[K.Place], enter = () => { core.showLevel(place); view.world.show(place); survey(); buildTicks(); cam.snap = true; lastWash = 1; lastIntegrity = 100; arrivedAt = last / 1000 + 0.9; };
  if (view.world.ready(place)) enter(); else { view.world.prepare(place); trip = { level: place, then: enter, covered: true }; $('loading').hidden = false; setText($('loading-text'), t('Web.Loading')); } // tamu yang belum sempat menyiapkannya
}
function drawVeil(now) {
  const box = $('veil'), closing = endless() && onBreak() ? clamp((0.8 - S[K.Rest]) / 0.55, 0, 1) : 0, opening = endless() ? clamp((arrivedAt - now) / 0.55, 0, 1) : 0, shade = Math.max(closing, opening);
  if (box.hidden !== !shade) box.hidden = !shade; if (!shade) return;
  const place = closing ? nextLeg() : S[K.Place]; setText($('veil-title'), t('Hud.Leg', legOf(place) + 1)); setText($('veil-note'), t(`Level.${Levels[core.look(place)]}`)); setStyle(box, 'opacity', shade.toFixed(3));
}
// next: 'menu', 'wardrobe', atau 'match'. started = kejadian 'start' dari party.js; tanpa itu pertandingan dimainkan sendiri bersama bot.
function begin(next, started = null) {
  stage = next; spare = 0; finishAt = 0; lifted = false; lastIntegrity = 100; paused = false; cam.snap = true; cam.touched = -9; lastMode = -1; lastBalance = 0; moving = [0, 0]; fell = false; lastWash = 1; rumble = toppleAt = 0; arrivedAt = 0;
  const human = next === 'match', dressing = next === 'wardrobe'; if (!dressing) career.leave();
  match = started ? { level: started.level, mode: started.mode, tier: started.tier, team: started.team, day: started.day, rule: started.rule, sky: started.sky } : human ? plan() : { ...plan(), mode: 0, day: 0, rule: 0 };
  const { level, mode, tier, team, day, rule, sky } = match, seed = mode === RACE ? core.raceSeed : mode === DAILY ? progress.daily(day).seed : Math.floor(Math.random() * 1e9);
  dress(started ? started.members : [{ slot: dressing ? -1 : 0, character: prefs.character, name: '', wear: prefs.wear }]); // di lemari pemain digantikan peraga
  seats = '';
  if (!started) { role = prefs.role; core.start({ seed, level, mode, rule, sky, team: human ? team : 6, human: human || dressing, guard: human && role === 'guard', difficulty: human ? core.tiers[tier - 1] : 0.35, skill: core.crewSkill }); }
  else if (hosting()) core.startParty({ seed, level, mode, rule, sky, team, difficulty: core.tiers[tier - 1], slot: started.slot });
  view.world.show(level); survey(); $('veil').hidden = true;
  recorder = human && mode === RACE ? makeRecorder() : null; ghost = recorder && loadGhost(Levels[level]);
  view.figures.setLooks(order, fits); view.house.setRoof(started ? started.roof : prefs.wear[2]); view.world.reset(); core.takeCues(); $('notices').replaceChildren();
  S = core.view(0, 0);
  if (started) role = (hosting() ? S[PLAYERS + started.slot * PLAYER_SIZE + 1] === 1 : started.members.find((p) => p.slot === started.slot)?.guard) ? 'guard' : 'carrier';
  cam.yaw = guardRole() && human ? 0.5 : 0.12; cam.pitch = guardRole() && human ? -46 : -23;
  cam.arrive = human;
  $('menu').hidden = human || dressing; $('wardrobe').hidden = !dressing; $('hud').hidden = !human;
  if (human) { sound.start(); sound.pause(false); canvas.focus({ preventScroll: true }); buildTouch(); } else { restStick(); if (document.pointerLockElement) document.exitPointerLock(); }
}

// ---- Input
const guardRole = () => role === 'guard';
function moveVector() {
  let forward = (keys.has('KeyW') || keys.has('ArrowUp') ? 1 : 0) - (keys.has('KeyS') || keys.has('ArrowDown') ? 1 : 0) - touch.y - pad.y;
  let right = (keys.has('KeyD') || keys.has('ArrowRight') ? 1 : 0) - (keys.has('KeyA') || keys.has('ArrowLeft') ? 1 : 0) + touch.x + pad.x;
  const length = Math.hypot(forward, right); if (length > 1) { forward /= length; right /= length; }
  const c = Math.cos(cam.yaw), s = Math.sin(cam.yaw); // penjaga: kamera ikut berputar dengan rumah, jadi arahnya sudah dalam ruang rumah
  return [c * forward - s * right, s * forward + c * right];
}
const held = (key) => keys.has(key) || touch.held.has(key) || pad.held.has(key);
function sendInput() {
  const mode = S[K.MyMode];
  // Memegang rumah yang sedang terangkat berarti langsung ikut menahannya.
  if (mode !== Mode.Carrying) lifted = false; else if (lastMode !== Mode.Carrying && S[K.Balance] !== 0) lifted = true;
  lastMode = mode;
  const [x, y] = moving = moveVector();
  const input = [x, y, held('Space') ? 1 : lifted ? 0 : -1, held('ShiftLeft') || held('ShiftRight'), held('KeyE'), held('KeyF'), (held('KeyX') ? 1 : 0) - (held('KeyZ') ? 1 : 0)];
  core.input(...input); if (guesting()) party.move(...input);
}
// Tamu tidak mengubah keadaan sendiri; permintaannya dikirim ke host.
const act = {
  grab(grip) { if (!guesting()) return core.grab(grip); party.act(1, grip); return true; },
  release() { if (guesting()) party.act(2); else core.release(); },
  callout() { if (guesting()) party.act(3); else core.callout(); },
};
function press(code) {
  if (stage !== 'match' || paused || !S) return;
  if (code === 'KeyE') { if (S[K.MyMode] === Mode.Carrying) { if (S[K.Phase] !== Phase.Broken) { act.release(); sound.click(); } } else if (S[K.NearGrip] >= 0 && S[K.Phase] !== Phase.Broken && act.grab(S[K.NearGrip])) sound.click(true); }
  else if (code === 'Space') { if (S[K.MyMode] === Mode.Carrying) lifted = true; }
  else if (code === 'KeyC') lifted = false;
  else if (code === 'KeyQ') act.callout();
  else if (code === 'KeyG') ease();
}
addEventListener('keydown', (event) => {
  if (event.target instanceof HTMLInputElement || document.querySelector('dialog[open]') || stage !== 'match') return;
  if (event.code === 'Escape' || event.code === 'KeyP') { event.preventDefault(); openPause(); return; }
  if (event.ctrlKey || event.metaKey || event.altKey) return;
  if (['Space', 'ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(event.code)) event.preventDefault();
  usePad(false); if (!event.repeat) { keys.add(event.code); press(event.code); }
});
addEventListener('keyup', (event) => keys.delete(event.code));
addEventListener('blur', () => { keys.clear(); touch.held.clear(); });
document.addEventListener('visibilitychange', () => {
  if (together()) { keys.clear(); touch.held.clear(); party.setHidden(document.hidden); sound.pause(document.hidden); return; }
  if (document.hidden) { if (stage === 'match') openPause(); sound.pause(true); } else if (!paused) sound.pause(false);
});

const turnCamera = (dx, dy) => { cam.touched = performance.now() / 1000; cam.yaw += dx * 0.0042 * prefs.look; cam.pitch = clamp(cam.pitch - dy * 0.24 * prefs.look, -65, 20); };
canvas.addEventListener('pointerdown', (event) => {
  usePad(false);
  if (stage !== 'match' || paused) return;
  sound.start(); canvas.focus({ preventScroll: true });
  if (event.pointerType === 'touch') {
    if (!touch.on) { touch.on = true; buildTouch(); }
    if (!touch.stick && event.clientX < innerWidth * 0.45 && event.clientY > innerHeight * 0.3) { touch.stick = { id: event.pointerId, x: event.clientX, y: event.clientY }; Object.assign($('stick').style, { left: `${event.clientX}px`, top: `${event.clientY}px` }); $('stick').className = ''; $('stick').hidden = false; }
    else if (!touch.look) touch.look = { id: event.pointerId, x: event.clientX, y: event.clientY };
  } else {
    touch.look = { id: event.pointerId, x: event.clientX, y: event.clientY };
    try { canvas.requestPointerLock?.()?.catch?.(() => {}); } catch { /* bingkai bisa menolak; geser tetap bekerja */ }
  }
  try { canvas.setPointerCapture(event.pointerId); } catch { /* kursor terkunci */ }
});
canvas.addEventListener('pointermove', (event) => {
  if (document.pointerLockElement === canvas) { if (stage === 'match' && !paused) turnCamera(clamp(event.movementX, -200, 200), clamp(event.movementY, -200, 200)); return; }
  if (touch.stick?.id === event.pointerId) {
    let dx = (event.clientX - touch.stick.x) / 50, dy = (event.clientY - touch.stick.y) / 50; const length = Math.hypot(dx, dy); if (length > 1) { dx /= length; dy /= length; }
    touch.x = dx; touch.y = dy; $('stick').firstElementChild.style.transform = `translate(${dx * 42}px, ${dy * 42}px)`;
  } else if (touch.look?.id === event.pointerId) { const k = event.pointerType === 'touch' ? 1.5 : 1; turnCamera((event.clientX - touch.look.x) * k, (event.clientY - touch.look.y) * k); touch.look.x = event.clientX; touch.look.y = event.clientY; }
});
const lift = (event) => { if (touch.stick?.id === event.pointerId) restStick(); if (touch.look?.id === event.pointerId) touch.look = null; };
canvas.addEventListener('pointerup', lift); canvas.addEventListener('pointercancel', lift);
canvas.addEventListener('contextmenu', (event) => event.preventDefault());
let wasLocked = false;
document.addEventListener('pointerlockchange', () => { const locked = document.pointerLockElement === canvas; if (wasLocked && !locked && stage === 'match' && !paused) openPause(); wasLocked = locked; });

// Tongkat gerak tampak samar di sudut kiri sampai disentuh, lalu berpindah ke bawah jempol.
function restStick() { touch.stick = null; touch.x = touch.y = 0; $('stick').hidden = !touch.on || stage !== 'match'; $('stick').className = 'rest'; $('stick').removeAttribute('style'); $('stick').firstElementChild.style.transform = ''; }
function buildTouch() {
  document.body.classList.toggle('touch', touch.on); $('touch').hidden = !touch.on; restStick();
  const buttons = guardRole() ? [['KeyE', 'Web.TouchHold', 'big'], ['KeyF', 'Web.TouchPush'], ['KeyQ', 'Web.TouchCallout']] : [['KeyZ', 'Web.TouchTurnLeft'], ['KeyX', 'Web.TouchTurnRight'], ['KeyC', 'Web.TouchLower'], ['KeyQ', 'Web.TouchCallout'], ['ShiftLeft', 'Web.TouchBrace'], ['KeyE', 'Web.TouchGrab'], ['Space', 'Web.TouchLift', 'big']];
  $('touch').replaceChildren(...buttons.map(([code, key, size]) => {
    const button = document.createElement('button'); button.type = 'button'; button.textContent = t(key); button.dataset.code = code; if (size) button.className = size;
    button.addEventListener('pointerdown', (event) => { event.preventDefault(); try { button.setPointerCapture(event.pointerId); } catch { /* abaikan */ } touch.held.add(code); button.classList.add('on'); press(code); });
    for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) button.addEventListener(type, () => { touch.held.delete(code); button.classList.remove('on'); });
    return button;
  }));
}
// Petunjuk menyebut tombol papan ketik; di layar sentuh diganti nama tombol yang tampak.
const touchNames = { E: () => t(guardRole() ? 'Web.TouchHold' : 'Web.TouchGrab'), Spasi: () => t('Web.TouchLift'), Space: () => t('Web.TouchLift'), C: () => t('Web.TouchLower'), Shift: () => t('Web.TouchBrace'), Q: () => t('Web.TouchCallout'), F: () => t('Web.TouchPush'), Z: () => t('Web.TouchTurnLeft'), X: () => t('Web.TouchTurnRight'), WASD: () => '◎' };
const keyName = (name) => (usingPad ? (name === 'WASD' ? t('Web.LeftStick') : pad.label(name)) : touch.on ? touchNames[name]?.() : null) ?? name;
const shown = new WeakMap();
function usePad(on) { if (usingPad === on) return; usingPad = on; document.body.classList.toggle('pad', on); buildKeys(); }
function setKeyed(element, value) {
  const look = `${touch.on}${usingPad}${value}`; if (shown.get(element) === look) return; shown.set(element, look);
  element.replaceChildren(...value.split(/(\[[^\]]+\])/).filter(Boolean).map((part) => { if (part[0] !== '[') return part; const k = document.createElement('kbd'), name = part.slice(1, -1); k.textContent = keyName(name); return k; }));
}

// ---- Kejadian
// keyed: teksnya menyebut tombol, misalnya [Shift], yang digambar sebagai tombol.
function notice(text, kind = '', keyed = false) {
  const element = document.createElement('div'); element.className = `chip notice ${kind}`; if (keyed) setKeyed(element, text); else element.textContent = text;
  $('notices').append(element); while ($('notices').children.length > 3) $('notices').firstChild.remove();
  setTimeout(() => element.remove(), keyed ? 5200 : 3400);
}
const caption = (key) => { if (prefs.captions && stage === 'match') notice(t(key), 'caption'); };
view.world.onAnimalCall = (duck, x, y, z) => sound.play(duck ? Sound.Duck : Sound.Chicken, x, y, z, 0.6);
// Guntur dari petir jauh terdengar belakangan, sesuai jaraknya.
view.world.onThunder = (far, x, y) => { setTimeout(() => sound.play(Sound.Thunder, x, y, 20, 0.75), far * 3); caption('Caption.Thunder'); };

function onCue(q) {
  const house = [S[K.Pos], S[K.Pos + 1], S[K.Pos + 2]], o = PLAYERS + clamp(q.a, 0, 7) * PLAYER_SIZE, player = S[o] ? [S[o + 3], S[o + 4], S[o + 5]] : house, live = stage === 'match';
  const say = (key, kind, ...values) => { if (live) notice(t(key, ...values), kind); }, w = view.world;
  switch (q.type) {
    case Cue.HouseImpact: { const hit = clamp(q.value / 2, 0.15, 1); sound.play(Sound.HouseImpact, ...q.pos, hit); sound.play(Sound.WoodCreak, ...house, hit * 0.7); w.burst('dust', ...q.pos, Math.round(6 + 14 * hit), 1.6, 0.1); if (hit > 0.4 && S[K.Phase] !== Phase.Broken) caption('Caption.Impact');
      if (q.a >= 0 && live) { // -1 berarti tiang mendarat di tanah
        shake = Math.max(shake, 0.35 + 0.5 * hit); flash('Hud.House');
        if (core.clock - hitAt > 2 || core.clock < hitAt) { hitAt = core.clock; say('Notice.Hit', 'bad', t(OBSTACLES[obstacles[q.a]?.kind ?? (S[K.Event] === Event.Boulder ? ROCK : CART)])); } // gerobak dan batu besar ditambahkan di tengah jalan
      }
      break; }
    case Cue.EventWarning: if (live) sound.ui(Sound.Warning, 0.55); if (q.a === Event.Boulder) caption('Caption.Rumble'); break;
    case Cue.WeatherComing: if (live) flashSky(); break;
    case Cue.WeatherTurned: if (live) notice(t('Notice.Weather', t(Weathers[q.a][0]), t(Weathers[q.a][1])), '', true); break;
    case Cue.HazardAimed: if (q.a === Falling.Lightning) { if (live) sound.ui(Sound.Warning, 0.45); } else sound.play(Sound.BambooRub, q.pos[0], q.pos[1], q.pos[2] + 4, 0.8); break;
    case Cue.HazardLanded: {
      const near = clamp(1 - Math.hypot(q.pos[0] - house[0], q.pos[1] - house[1]) / 26, 0, 1);
      if (q.a === Falling.Lightning) { w.strike(...q.pos, performance.now() / 1000); sound.play(Sound.Thunder, ...q.pos, 1); w.burst('dust', ...q.pos, 18, 3, 0.16); w.burst('mud', ...q.pos, 14, 4, 0.06); shake = Math.max(shake, 0.25 + 0.6 * near); caption('Caption.Thunder'); }
      else { sound.play(Sound.FurnitureThud, ...q.pos, 0.9); w.burst('dust', ...q.pos, 7, 1.4, 0.09); shake = Math.max(shake, 0.15 * near); }
      break; }
    case Cue.BoulderHit: sound.play(Sound.HouseImpact, ...q.pos, 1); sound.play(Sound.WoodCreak, ...house, 1); w.burst('dust', ...q.pos, 24, 3, 0.15); shake = Math.max(shake, 0.8); if (live) flash('Hud.House'); say('Notice.Boulder', 'bad'); break;
    case Cue.PlayerStruck: sound.play(Sound.Shout, ...player, 1); w.burst('dust', ...player, 8, 1.6, 0.08); say(Struck[q.b] ?? 'Notice.Slipped', 'bad', nameOf(q.a)); break;
    case Cue.HouseCollapsed:
      fell = true; shake = 1; sound.play(Sound.Collapse, ...house, 1); w.burst('dust', house[0], house[1], house[2] - 1, 48, 3.8, 0.26); if (live) { flash('Hud.House'); caption('Caption.Collapse'); }
      break;
    case Cue.PlayerSlipped: sound.play(Sound.Shout, ...player, 0.8); sound.play(Sound.StepMud, ...player, 0.9); w.burst('mud', ...player, 16, 2.6, 0.05); say('Notice.Slipped', 'bad', nameOf(q.a)); break;
    case Cue.PlayerSwept: sound.play(Sound.Splash, ...player, 1); w.burst('water', ...player, 24, 3.4, 0.06); say('Notice.Swept', 'bad', nameOf(q.a)); break;
    case Cue.CalloutStarted: sound.play(Sound.Shout, ...player, 1); say('Notice.Callout', '', nameOf(q.a)); break;
    case Cue.CalloutSuccess: for (let i = 0; i < 3; i++) sound.play(Sound.Shout, house[0] + i * 1.5 - 1.5, house[1] + 2, house[2] - 1, 0.8); say('Notice.CalloutSuccess', 'good'); break;
    case Cue.CalloutFailed: say('Notice.CalloutFailed'); break;
    case Cue.CheckpointReset: say('Notice.Checkpoint', 'bad'); cam.snap = true; break;
    case Cue.SnagReleased: sound.play(Sound.BambooRub, ...house, 0.8); w.burst('mud', house[0], house[1], house[2] - 1.7, 20, 2.6, 0.06); say('Notice.SnagReleased', 'good'); break;
    case Cue.PostCaught: sound.play(Sound.WoodCreak, ...q.pos, 1); sound.play(Sound.HouseImpact, ...q.pos, 0.4); w.burst('mud', ...q.pos, 12, 1.8, 0.05); shake = Math.max(shake, 0.4); say('Notice.PostCaught', 'bad'); break;
    case Cue.BuffaloUp: sound.play(Sound.Buffalo, ...q.pos, 1); w.burst('mud', ...q.pos, 18, 1.6, 0.06); caption('Caption.Buffalo'); say('Notice.Buffalo', 'good'); break;
    case Cue.SectionReached: if (live) { sound.ui(Sound.GrandmaPraise, 0.4); notice(t(`Section.${Sections[q.a]}`), 'good'); } break;
    case Cue.LegDone: if (live) { sound.ui(Sound.Fanfare, 0.6); sound.play(Sound.Cheer, house[0] + 4, house[1] + 5, house[2], 0.7); say(q.value >= 0.5 ? 'Notice.LegDone' : 'Notice.LegClean', 'good', q.a, Math.round(q.value)); } else if (!guesting()) finishAt = core.clock + 3; break; // latar menu cukup satu etape
    case Cue.PhaseChanged:
      if (q.a === Phase.Broken && !q.b) say('Notice.Collapsed', 'bad'); // q.b: perjalanan gagal, jadi tidak ada yang dibangun lagi
      if (q.a === Phase.Finished) { finishAt = core.clock + (q.b ? 0.6 : 3); if (live) { sound.ending(!q.b); sound.play(q.b ? Sound.Groan : Sound.Cheer, house[0] + 4, house[1] + 5, house[2], 1); if (!q.b) notice(t('Hud.Arrived'), 'good'); } } // q.b: gagal
      else if (q.a === Phase.Carrying && fell) { fell = false; sound.play(Sound.GrandmaPraise, ...house, 0.8); w.burst('dust', house[0], house[1], house[2] - 1.5, 16, 1.6, 0.14); say('Notice.Rebuilt', 'good'); }
      break;
    case Cue.Interior: {
      const hit = clamp(q.value, 0.2, 1);
      if (q.a === Inside.ItemBump) sound.play(Sound.FurnitureThud, ...house, hit * 0.5);
      else if (q.a === Inside.ItemFell) { sound.play(q.b >= 5 ? Sound.Clatter : Sound.FurnitureThud, ...house, 0.9); caption('Caption.Crash'); say('Notice.ItemFell', 'bad', t(`Item.${Items[q.b]}`)); }
      else if (q.a === Inside.GrandmaFell || q.a === Inside.GrandmaFainted) { sound.play(Sound.GrandmaGasp, ...house, 1); caption('Caption.GrandmaScream'); if (q.a === Inside.GrandmaFell) say('Notice.GrandmaFell', 'bad'); }
      else if (q.a === Inside.GrandmaMood) { if (q.value > 0) { sound.play(Sound.GrandmaGasp, ...house, 0.6); caption('Caption.GrandmaScream'); } }
      else if (q.a === Inside.GrandmaPraise) { sound.play(Sound.GrandmaPraise, ...house, 0.7); caption('Caption.GrandmaPraise'); }
      else if (q.a === Inside.GrandmaRescued) { sound.play(Sound.GrandmaPraise, ...house, 0.7); say('Notice.GrandmaRescued', 'good'); }
      else if (q.a === Inside.FireStarted) { if (live) sound.ui(Sound.Warning, 0.7); say('Notice.Fire', 'bad'); }
      else if (q.a === Inside.FireOut) say('Notice.FireOut', 'good');
      else if (q.a === Inside.GuardStunned) sound.play(Sound.Shout, ...house, 0.6);
      break;
    }
  }
}

function footsteps() {
  for (let i = 0; i < BODY_COUNT; i++) {
    const o = BODIES + i * BODY_SIZE; if (!S[o] || !S[o + 4]) continue;
    const x = S[o + 8], y = S[o + 9], z = Math.min(S[o + 52], S[o + 55]), type = S[o + 5], water = S[o + 6], loud = clamp(S[o + 7] / 3, 0, 1), gain = clamp(0.25 + 0.5 * loud, 0.2, 0.75);
    if (water > 0.08) { sound.play(Sound.StepWater, x, y, z, gain); view.world.burst('water', x, y, z + water, 5, 1.7, 0.035); }
    else if (type === 2) { sound.play(Sound.StepMud, x, y, z, gain); view.world.burst('mud', x, y, z, 4, 1.4, 0.03); }
    else if (type === 3) sound.play(Sound.StepWood, x, y, z, gain);
    else { sound.play(Sound.StepDirt, x, y, z, gain); if ((type === 0 || type === 6) && loud > 0.35) view.world.burst('dust', x, y, z, 2, 0.45, 0.05); }
  }
}

// ---- HUD
const meters = {};
const trackFill = $('track').querySelector('i'), trackHouse = $('track').querySelector('svg');
function buildHud() {
  $('meters').replaceChildren(...['Hud.House', 'Hud.Grandma', ...(guardRole() ? [] : ['Hud.Stamina'])].map((key) => { const row = document.createElement('div'); row.className = 'meter'; const name = document.createElement('span'), box = document.createElement('div'), bar = document.createElement('i'); name.textContent = t(key); box.append(bar); row.append(name, box); meters[key] = bar; return row; }));
  if (guardRole()) { delete meters['Hud.Stamina']; meters.items = document.createElement('div'); $('meters').append(meters.items); } else delete meters.items;
  seats = ''; $('pace').hidden = !match.mode; $('pace').style.color = '';
  if (match.mode === DAILY) setText($('pace'), t('Hud.Goal', career.goalText(progress.daily(match.day)))); else if (match.mode === CHALLENGE) { const [name, note] = Rules[match.rule].map((key) => t(key)), more = document.createElement('span'); more.textContent = `: ${note}`; $('pace').replaceChildren(name, more); } // di layar sempit cukup namanya
  buildTicks();
}
function buildTicks() {
  for (const old of $('track').querySelectorAll('b')) old.remove();
  for (const { from } of shape.stages.slice(1)) { const tick = document.createElement('b'); tick.style.left = `${(from / shape.goal) * 100}%`; $('track').append(tick); }
}
function flash(key) { const box = meters[key]?.parentElement; if (!box) return; box.classList.remove('hit'); void box.offsetWidth; box.classList.add('hit'); }
const tone = (v) => (v > 0.6 ? 'var(--good)' : v > 0.3 ? 'var(--warn)' : 'var(--bad)');
// Daftar tim dan papan nama mengikuti slot yang terisi; tamu baru mengetahuinya dari snapshot pertama.
function buildTeam() {
  const active = Array.from({ length: MAX_PLAYERS }, (_, slot) => slot).filter((slot) => S[PLAYERS + slot * PLAYER_SIZE]);
  if (seats === active.join()) return; seats = active.join();
  $('team').replaceChildren(...active.map((slot) => { const row = document.createElement('div'); row.className = 'mate'; row.dataset.slot = slot; const dot = document.createElement('i'), name = document.createElement('b'), state = document.createElement('span'); dot.style.background = view.swatch(order[slot])[0]; name.textContent = nameOf(slot); row.append(dot, name, state); return row; }));
  $('tags').replaceChildren(...active.filter((slot) => names[slot] && slot !== S[K.Human]).map((slot) => { const tag = document.createElement('div'); tag.dataset.slot = slot; tag.textContent = names[slot]; tag.style.borderColor = view.swatch(order[slot])[0]; return tag; }));
}
const above = new T.Vector3();
function placeTags() {
  for (const tag of $('tags').children) {
    view.figures.head(S, Number(tag.dataset.slot), above); above.y += 0.42; above.project(view.camera);
    const seen = above.z < 1 && Math.abs(above.x) < 1.05 && Math.abs(above.y) < 1.05; tag.hidden = !seen;
    if (seen) tag.style.transform = `translate(${((above.x + 1) / 2) * innerWidth}px, ${((1 - above.y) / 2) * innerHeight}px) translate(-50%, -100%)`;
  }
}
let wordsAt = 0, tutorialKey = '', tutorialSince = 0, skyShown = '';
// Cuaca sekarang dan yang segera datang, di bawah jarak tempuh.
function showSky(sky, coming) {
  const shown = `${prefs.lang}${sky},${coming}`; if (shown === skyShown) return; skyShown = shown;
  $('sky').replaceChildren(skyIcon(sky), t(Weathers[sky][0]), ...(coming < 0 ? [] : [skyIcon(coming), t('Hud.Forecast', t(Weathers[coming][0]).toLowerCase())]));
}
function flashSky() { const box = $('sky'); box.classList.remove('coming'); void box.offsetWidth; box.classList.add('coming'); }
const WAITING = { offline: 'Web.PartyOffline', hidden: 'Web.PartyHostAway', slow: 'Web.PartySlow' };
function updateHud(now) {
  buildTeam();
  const words = now >= wordsAt || now < wordsAt - 1; if (words) wordsAt = now + 0.1; // kalimat cukup disusun sepuluh kali per detik; alat ukur setiap frame
  const bar = (key, v) => { const m = meters[key]; if (m) { setStyle(m, 'width', `${(clamp(v, 0, 1) * 100).toFixed(1)}%`); setStyle(m, 'background', tone(v)); } };
  bar('Hud.House', S[K.Integrity] / 100); bar('Hud.Grandma', S[K.Composure] / 100); bar('Hud.Stamina', S[K.Stamina]);
  if (words) {
  let fallen = 0; for (let i = 0; i < 8; i++) fallen += S[ITEMS + i * ITEM_SIZE + 7] === 2 ? 1 : 0;
  if (meters.items) { setText(meters.items, fallen ? t('Web.ItemsDown', fallen) : t('Web.AllUpright')); meters.items.style.color = fallen ? 'var(--bad)' : ''; }
  setText($('objective'), S[K.Failed] ? t('Hud.Failed') : onBreak() ? t('Hud.Rest', legOf(nextLeg()) + 1) : S[K.Phase] === Phase.Finished ? t('Hud.Arrived') : t('Hud.Objective', t(`Section.${Sections[S[K.Where]]}`), Math.max(0, Math.round(S[K.Distance])), time(S[K.Time])));
  if (endless()) { const best = prefs.progress.bestMeters; setText($('pace'), t(best ? 'Hud.Endless' : 'Hud.EndlessFirst', legOf(S[K.Place]) + 1, Math.floor(S[K.Meters]), best)); $('pace').style.color = best && S[K.Meters] > best ? 'var(--good)' : ''; }
  if (racing() && S[K.Phase] !== Phase.Finished) {
    // Lebih cepat atau lebih lambat dari bayangan di jarak yang sama; tanpa bayangan, target emas yang ditampilkan.
    const ahead = ghost ? S[K.Time] - ghost.timeAt(S[K.Pos]) : 0;
    setText($('pace'), ghost ? t('Hud.Ghost', `${ahead < 0 ? '−' : '+'}${comma(Math.abs(ahead).toFixed(1))}`) : t('Hud.Gold', time(core.medals(match.level)[0]))); $('pace').style.color = ghost ? (ahead <= 0 ? 'var(--good)' : 'var(--warn)') : '';
  }
  }
  const part = clamp(S[K.Pos] / shape.goal, 0, 1) * 100; setStyle(trackFill, 'width', `${part.toFixed(2)}%`); setStyle(trackHouse, 'left', `${part.toFixed(2)}%`);

  const sky = S[K.Sky], coming = S[K.Forecast]; showSky(sky, coming === sky ? -1 : coming);
  const topple = S[K.Topple], falling = topple > 0.3 && S[K.Phase] === Phase.Carrying, tilt = S[K.Tilt], state = falling ? 3 : S[K.Balance] === 1 && S[K.Sway] > 0.6 ? 2 : S[K.Balance], turn = Math.atan2(S[K.UpY], S[K.UpX]) + (guardRole() ? 0 : houseYaw()) - cam.yaw, r = Math.min(37, tilt * 2.3);
  setAttribute($('bubble'), 'cx', (Math.sin(turn) * r).toFixed(1)); setAttribute($('bubble'), 'cy', (-Math.cos(turn) * r).toFixed(1));
  const color = state === 3 ? 'var(--bad)' : state === 2 ? 'var(--warn)' : 'var(--good)'; setStyle($('bubble'), 'fill', color); setStyle($('balance-text'), 'color', color); setText($('balance-text'), t(Balance[state]));
  // Tepi layar di sisi yang rendah ikut memberi tahu, supaya mata tidak perlu mencari alat ukur.
  const risk = state >= 2 && S[K.Phase] === Phase.Carrying ? clamp((tilt - 4) / 8, 0.25, 1) : 0, glow = $('danger');
  setStyle(glow, 'opacity', (risk * 0.75).toFixed(2)); if (risk) { glow.style.transform = `translate(${(Math.sin(turn) * 50).toFixed(1)}vw, ${(-Math.cos(turn) * 50).toFixed(1)}vh)`; glow.style.setProperty('--glow', color); }
  // Gelang di alat ukur terisi selama rumah terlalu miring. Penuh berarti roboh.
  setAttribute($('topple'), 'stroke-dasharray', `${(topple * 100).toFixed(1)} 200`);
  if (falling && now > toppleAt) { toppleAt = now + 0.95 - 0.5 * topple; sound.ui(Sound.Warning, 0.35 + 0.3 * topple); sound.play(Sound.WoodCreak, S[K.Pos], S[K.Pos + 1], S[K.Pos + 2], 0.6 + 0.4 * topple); shake = Math.max(shake, 0.12 + 0.3 * topple); }
  $('balance').classList.toggle('alarm', state === 3);
  if (state === 3 && lastBalance !== 3 && core.clock > alarmAt) { alarmAt = core.clock + 4; sound.ui(Sound.Warning, 0.5); sound.play(Sound.WoodCreak, S[K.Pos], S[K.Pos + 1], S[K.Pos + 2], 1); }
  if (core.clock < alarmAt - 5) alarmAt = 0; // pertandingan baru
  lastBalance = state;

  if (words) for (const mate of $('team').children) {
    const slot = Number(mate.dataset.slot), o = PLAYERS + slot * PLAYER_SIZE, mode = S[o + 2]; let text = mode === Mode.Down ? t('Status.Down') : mode === Mode.Inside ? t('Status.Inside') : t('Status.Free');
    if (mode === Mode.Carrying) for (let g = 0; g < GRIP_COUNT; g++) { const at = GRIPS + g * GRIP_SIZE; if (S[at] === slot) text = S[at + 1] < 0.2 ? t('Status.Tired') : t('Status.Carrying', `${Math.round(S[at + 3] * 100)}%`); }
    setText(mate.lastChild, text); mate.classList.toggle('down', mode === Mode.Down);
  }

  const phase = S[K.Phase], event = S[K.Event];
  let warning = event ? t(core.warning(event)) : '';
  if (S[K.Failed]) warning = t('Hud.Failed'); else if (phase === Phase.Broken) warning = `${t('Hud.Collapsed')} ${t('Hud.Repairing', `${Math.round(S[K.Repair] * 100)}%`)}`; else if (falling) warning = t('Hud.Topple'); else if (S[K.Callout] && phase !== Phase.Finished) warning = t('Hud.CalloutOpen');
  if (together() && party.waiting) warning = t(WAITING[party.waiting]);
  $('warning').hidden = !warning; setText($('warning'), warning); $('warning').classList.toggle('urgent', falling);

  const grab = S[K.NearGrip] >= 0 && phase !== Phase.Broken && phase !== Phase.Finished && phase !== Phase.Rest;
  $('prompt').hidden = !grab; if (grab) setKeyed($('prompt'), t('Prompt.Grab'));
  const key = prefs.tutorial && phase !== Phase.Finished && !grab ? core.tutorial() : '';
  if (key !== tutorialKey && now - tutorialSince > (tutorialKey ? 0.9 : 0.25)) { tutorialKey = key; tutorialSince = now; } else if (key === tutorialKey) tutorialSince = Math.min(tutorialSince, now);
  $('tutorial').hidden = !tutorialKey; if (tutorialKey) setKeyed($('tutorial'), t(tutorialKey));
  const grabButton = touch.on && !guardRole() && $('touch').querySelector('[data-code=KeyE]'); if (grabButton) setText(grabButton, t(S[K.MyMode] === Mode.Carrying ? 'Web.TouchRelease' : 'Web.TouchGrab'));
}

// ---- Kamera
const pivot = new T.Vector3(), direction = new T.Vector3(), me = new T.Vector3(), housePos = new T.Vector3(), eye = new T.Vector3();
// Titik tengah gambar digeser ke bagian layar yang tidak tertutup menu.
function shift(x, y, dt) {
  const k = cam.snap ? 1 : 1 - Math.exp(-5 * dt); cam.x += (x - cam.x) * k; cam.y += (y - cam.y) * k;
  view.camera.setViewOffset(innerWidth, innerHeight, cam.x, cam.y, innerWidth, innerHeight);
}
function moveCamera(dt, now) {
  const { camera } = view, wide = innerWidth > 760, aspect = innerWidth / innerHeight;
  kit.at(S[K.Pos], S[K.Pos + 1], S[K.Pos + 2], housePos);
  let distance, yaw = cam.yaw, pitch = cam.pitch, fov = 55;
  if (stage === 'wardrobe') {
    const look = career.view, { spot, yaw: facing } = view.studio; pivot.copy(look.roof ? housePos : spot); pivot.y += look.height; distance = look.distance; pitch = look.roof ? -17 : -5;
    yaw = facing + Math.PI + (look.roof ? -0.42 : -0.12); cam.yaw += wrap(yaw - cam.yaw) * (cam.snap ? 1 : 1 - Math.exp(-4 * dt)); yaw = cam.yaw; if (!wide) distance *= 1.15;
    shift(wide ? -Math.min(424, innerWidth * 0.46) / 2 : 0, wide ? 0 : innerHeight * 0.27, dt);
  } else if (stage !== 'match') {
    pivot.copy(housePos).setY(housePos.y + 0.3); distance = 14.5; yaw = 2.5 + (calm ? 0 : now * 0.045); pitch = -13;
    // Saat memilih tokoh, kamera mendekati tokoh yang dipilih dari sisi luar, sedikit dari depan.
    if (page === 'crew' && S[PLAYERS + 1] !== Mode.Inside) { kit.at(S[PLAYERS + 3], S[PLAYERS + 4], S[PLAYERS + 5], me); pivot.copy(me); pivot.y += 1.05; distance = wide ? 4.6 : 4.2; pitch = -5; const facing = S[BODIES + 1], away = Math.atan2(housePos.z - me.z, housePos.x - me.x); yaw = Math.atan2(Math.sin(away) - 1.7 * Math.sin(facing), Math.cos(away) - 1.7 * Math.cos(facing)); }
    cam.yaw += wrap(yaw - cam.yaw) * (cam.snap ? 1 : 1 - Math.exp(-3.5 * dt)); yaw = cam.yaw;
    shift(wide ? -Math.min(424, innerWidth * 0.46) / 2 : 0, wide ? 0 : innerHeight * (page === 'home' ? 0.08 : 0.32), dt);
  } else {
    camera.clearViewOffset();
    const o = PLAYERS + Math.max(0, S[K.Human]) * PLAYER_SIZE, mode = S[K.MyMode]; kit.at(S[o + 3], S[o + 4], S[o + 5], me);
    if (S[K.Phase] === Phase.Finished && !S[K.Failed]) { pivot.copy(housePos); pivot.y -= 0.2; distance = 10.5; pitch = -9; if (!calm) cam.yaw += dt * 0.32; yaw = cam.yaw; } // sorak di tujuan: kamera turun dan berkeliling pelan
    else if (guardRole()) { pivot.copy(housePos).lerp(me, 0.6); distance = 6.6; pitch = clamp(pitch, -68, -30); cam.pitch = pitch; yaw += houseYaw(); }
    else if (S[K.Phase] === Phase.Broken) { pivot.copy(housePos).lerp(me, 0.3); pivot.y += 0.9; distance = 13.5; } // seluruh puing dan rekan yang membangun terlihat
    else if (mode === Mode.Carrying) {
      pivot.copy(housePos).lerp(me, 0.25); pivot.y += 0.6; distance = 12.5;
      // Kalau kamera tidak disentuh, pandangan menoleh pelan ke arah jalur. Menahan W saja cukup untuk mengikuti belokan.
      const along = Math.atan2(core.path(S[K.Pos] + 6) - core.path(S[K.Pos]), 6);
      if (prefs.follow && now - cam.touched > 2 && Math.hypot(moving[0], moving[1]) > 0.3 && Math.abs(wrap(Math.atan2(moving[1], moving[0]) - along)) < 1.2) { cam.yaw += wrap(along - cam.yaw) * (1 - Math.exp(-0.9 * dt)); yaw = cam.yaw; }
    }
    else { pivot.copy(me); pivot.y += 1.35; distance = mode === Mode.Down ? 5 : 6.8; }
  }
  if (aspect < 0.8) { distance *= 1.3; fov = 62; }
  const k = cam.snap ? 1 : 1 - Math.exp(-7 * dt); cam.pivot.lerp(pivot, k); cam.distance += (distance - cam.distance) * (cam.snap ? 1 : 1 - Math.exp(-3 * dt)); cam.snap = false; if (cam.arrive) { cam.arrive = false; if (!calm) cam.distance += 9; } // pertandingan dibuka dari jauh, lalu mendekat
  const p = (pitch * Math.PI) / 180; direction.set(Math.cos(p) * Math.cos(yaw), Math.sin(p), Math.cos(p) * Math.sin(yaw));
  eye.copy(cam.pivot).addScaledVector(direction, -cam.distance);
  eye.y = Math.max(eye.y, core.height(eye.x, eye.z) + 0.5, -0.05 + 0.5);
  shake = Math.max(0, shake - dt * 1.8);
  if (prefs.shake && shake > 0) { const a = shake * shake * 0.28; eye.x += Math.sin(now * 61) * a; eye.y += Math.sin(now * 53 + 1) * a; eye.z += Math.sin(now * 47 + 2) * a; }
  camera.position.copy(eye); camera.lookAt(cam.pivot);
  if (camera.fov !== fov) { camera.fov = fov; camera.updateProjectionMatrix(); }
}

// Papan nama di layar awal miring bersama rumahnya, seperti yang terlihat dari kamera.
function rockSign() {
  const [w, x, y, z] = [S[K.Rot], S[K.Rot + 1], S[K.Rot + 2], S[K.Rot + 3]], lean = 2 * (y * z - w * x) * Math.cos(cam.yaw) - 2 * (x * z + w * y) * Math.sin(cam.yaw);
  setStyle($('sign-house'), 'transform', `rotate(${(calm ? 0 : clamp(lean * 130, -7, 7)).toFixed(1)}deg)`);
}

// ---- Mutu gambar dan ukuran layar
const can4K = fourK({ coarse, limit: view.graphics.limit });
function applyGraphics() {
  const wanted = !can4K && prefs.gfx.resolution === '2160' ? { ...prefs.gfx, resolution: 'auto' } : prefs.gfx;
  view.world.setQuality(view.graphics.apply(wanted)); view.baker.dress(view.studio.scene); kit.follow(true); view.world.relief = false; showSizes(); if (monitor) { monitor.settle(); advise(null); }
  if ($('loading').hidden) { // program bahan yang baru disusun di latar; gambar terakhir bertahan sampai siap, paling lama tiga detik
    const job = Promise.race([view.graphics.compile(), new Promise((done) => setTimeout(done, 3000))]).catch(() => {}).then(() => { if (compiling === job) { compiling = null; wake(); } }); compiling = job;
  }
}
// Peramban ponsel mengirim banyak perubahan ukuran saat bilah alamatnya bergerak; semua bidang gambar cukup dibuat ulang sekali setelahnya.
let resizeAt = 0, awakeUntil = 0, resting = false, compiling = null, scriptMs = 0;
addEventListener('resize', () => { resizeAt = last / 1000 + 0.12; });
// Selama permainan dijeda gambar tidak digambar ulang, kecuali sebentar setelah ada yang berubah.
function wake() { awakeUntil = last / 1000 + 1.5; }
for (const name of ['input', 'change', 'close', 'pointerdown', 'visibilitychange']) document.addEventListener(name, () => wake(), true);
const pixels = ({ width, height }) => `${width} × ${height}`;
function showSizes() {
  const note = $('size-note'); if (!note) return;
  const { inner, output, gpu, supported } = view.graphics, danger = risk(prefs.gfx, { gpu, inner, bytes: view.graphics.stats().bytes, memory: navigator.deviceMemory });
  const uhd = native4K(inner, output) ? t('Web.Native4K') : prefs.gfx.resolution === '2160' ? t('Web.Below4K') : '';
  setText(note, [t('Web.SizeNote', pixels(inner), pixels(output)), uhd, prefs.gfx.dynamic ? t('Web.DynamicNote') : t(prefs.gfx.policy === 'full' ? 'Web.FullNote' : 'Web.AdaptiveNote'), t(supported ? 'Web.SyncNote' : 'Web.NoEffects')].filter(Boolean).join(' '));
  const warn = $('size-warning'); warn.hidden = !danger; if (danger) setText(warn, t(danger === 'gpu' ? 'Web.RiskGpu' : 'Web.RiskMemory', mega(view.graphics.stats().bytes)));
}
const mega = (bytes) => Math.round(bytes / 1048576).toLocaleString(locale());

// ---- Pemantau kinerja. Selalu menghitung karena murah; angkanya hanya ditampilkan bila dinyalakan di setelan.
const monitor = makeMonitor(), CAUSE = { shader: 'Web.CauseShader', loading: 'Web.CauseLoading', script: 'Web.CauseScript', graphics: 'Web.CauseGraphics' }, BLOCK = { '': 'Web.BlockNone', gpu: 'Web.BlockGpu', cpu: 'Web.BlockCpu', limit: 'Web.BlockLimit' };
let statsAt = 0, heapAt = 0, heapBytes = 0, advice = null, refused = false, counted = null;
function watch(ms, now) {
  const { graphics, world } = view, halted = paused || $('results').open, idle = !!compiling || !!trip || stage !== 'match';
  if (now > heapAt) { monitor.heap(heapBytes = performance.memory?.usedJSHeapSize ?? 0, 5000); heapAt = now + 5; if (stage === 'match' && !world.pending && counted !== shape) { counted = shape; monitor.level(S[K.Place], graphics.objects()); } }
  if (!halted) monitor.frame(ms, scriptMs, graphics.gpuMs, graphics.programs, idle || world.preparing); // saat dijeda tidak ada yang digambar, jadi tidak dinilai
  graphics.showStats = prefs.stats || monitor.strained; // waktu kartu grafis baru diukur ketika ada gunanya
  if (prefs.gfx.policy === 'adaptive') { if (monitor.strained) world.relief = true; else if (monitor.easy) world.relief = false; } else world.relief = false;
  if (monitor.struggling && !advice && !refused && !idle && !halted) suggest(monitor.bottleneck);
  if (now < statsAt) return; statsAt = now + 0.5; if ($('settings').open) showSizes();
  $('stats').hidden = !prefs.stats; if (!prefs.stats) return;
  const s = graphics.stats(), r = monitor.read(), short = (value) => comma(value.toFixed(1)), leak = monitor.leak;
  setText($('stats'), [t('Web.Stats', Math.round(r.fps), short(r.mean), s.gpuMs ? `${short(s.gpuMs)} ms` : '–', pixels(s.inner), pixels(s.output), s.calls, s.triangles.toLocaleString(locale()), mega(s.bytes), heapBytes ? `${mega(heapBytes)} MB` : '–'),
    t('Web.StatsMore', short(r.p95), short(r.p99), short(r.worst), short(r.cpu), monitor.spikes, monitor.last ? t(CAUSE[monitor.last]) : '–', t(BLOCK[monitor.bottleneck])), leak ? t(leak === 'ram' ? 'Web.LeakRam' : 'Web.LeakVram') : ''].filter(Boolean).join(' | ').replaceAll(' | ', '\n'));
}
// Perangkat tidak sanggup mempertahankan targetnya: beri tahu, tawarkan satu langkah, dan biarkan pemain memilih. Tidak ada yang diubah sendiri.
function suggest(cause) {
  if (cause !== 'gpu') { refused = true; if (cause === 'cpu') { notice(t('Web.AdviceCpu')); advise({ text: 'Web.AdviceCpu' }); } return; }
  let step = lighter(prefs.gfx, view.graphics.output); if (!step) { refused = true; return; }
  if (step.kind === 'effects' && monitor.read().mean > 30) { const more = lighter(step.gfx, view.graphics.output); if (more?.kind === 'effects') step = more; } // jauh di bawah target: satu tingkat tidak akan terasa
  advise({ text: { effects: 'Web.AdviceEffects', scale: 'Web.AdviceScale', resolution: 'Web.AdviceResolution' }[step.kind], gfx: step.gfx, value: step.kind === 'resolution' ? `${step.gfx.resolution}p` : '' }); notice(t('Web.AdviceNotice'));
}
const slowBrowser = () => (view.graphics.gpu === 'none' && !refused ? { text: 'Web.AdviceNoGpu' } : null);
// Saran juga bisa dijawab tanpa berhenti bermain: tombol G, atau disentuh.
function ease() { if (advice?.gfx) { sound.click(); setGraphics(advice.gfx); notice(t('Web.Eased')); } }
$('ease').addEventListener('click', ease);
function advise(next) {
  next ??= slowBrowser(); $('ease').hidden = !next?.gfx; if (next?.gfx) setKeyed($('ease'), t(touch.on ? 'Web.EaseTouch' : 'Web.Ease'));
  if (!next && !advice) return; advice = next;
  for (const box of document.querySelectorAll('.advice')) {
    box.hidden = !advice; if (!advice) { box.replaceChildren(); continue; }
    const text = document.createElement('p'), row = document.createElement('div'), button = (key, act) => { const b = document.createElement('button'); b.type = 'button'; b.className = 'button'; b.textContent = t(key); b.addEventListener('click', () => { sound.click(); act(); }); return b; };
    text.textContent = t(advice.text, advice.value ?? ''); row.className = 'options two'; const { gfx } = advice;
    row.append(...(gfx ? [button('Web.AdviceApply', () => setGraphics(gfx))] : []), button('Web.AdviceLater', () => { refused = true; advise(null); })); box.append(text, row); while (box.children.length > 2) box.firstChild.remove();
  }
}
// Kartu grafis kehabisan memori: mutu diturunkan dan permainan berlanjut begitu peramban memulihkannya.
canvas.addEventListener('webglcontextrestored', () => { prefs.gfx = preset('performance'); view.world.restore(); view.world.relief = false; applyGraphics(); syncGraphics(); save(); notice(t('Web.GraphicsReset'), 'bad'); });

// ---- Layar menu, setelan, hasil
function openPause() { if (trip?.covered || paused || stage !== 'match' || $('results').open) return; paused = true; $('restart').hidden = together(); keys.clear(); touch.held.clear(); if (document.pointerLockElement) document.exitPointerLock(); if (!together()) sound.pause(true); setText($('pause-note'), t(together() ? 'Menu.PauseNote' : 'Web.Paused')); setText($('leave'), t(together() ? 'Menu.Leave' : 'Web.ToMenu')); $('pause').showModal(); }
function closePause() { $('pause').close(); }
$('pause').addEventListener('close', () => { if (stage === 'match' && paused) { paused = false; sound.pause(false); canvas.focus({ preventScroll: true }); } });
$('gear').addEventListener('click', openPause); $('resume').addEventListener('click', closePause);
$('restart').addEventListener('click', () => { closePause(); startMatch(); });
$('leave').addEventListener('click', () => { if (together()) { rememberSession(''); party.leave(); } openPage('home'); travel(() => begin('menu'), true); closePause(); sound.pause(false); refreshParty(true); });
document.addEventListener('click', (event) => { const open = event.target.closest('[data-open]'), close = event.target.closest('[data-close]'); if (open) { sound.start(); sound.click(); $(open.dataset.open).showModal(); } if (close) { sound.click(); close.closest('dialog').close(); } });

// trip = fakta perjalanan menurut pemain di halaman ini, untuk XP, koin, dan pencapaian.
function showResults(score, trip) {
  const { mode } = match, race = mode === RACE, daily = mode === DAILY, story = mode === 0, far = mode === ENDLESS, ruled = mode === CHALLENGE, failed = !score.stars && (far || ruled);
  const next = match.level + 1, wasOpen = next < Levels.length && levelOpen(prefs.records, next), mine = prefs.progress, best = far ? mine.bestMeters : mine.lastDaily === match.day ? mine.dailyBest : 0;
  // Mode Tantangan dicatat sebagai aturan yang lulus, jadi nilainya tidak masuk rekor Cerita.
  const record = far ? { before: best, fresh: trip.meters > best } : daily ? { before: best, fresh: score.total > best } : ruled ? { before: 0, fresh: false } : keepRecord(prefs.records, { ...match, score });
  const gain = career.reward(trip, match);
  const opened = story && score.next && match.tier === prefs.unlocked && match.tier < 3; if (opened) prefs.unlocked++; save();
  const hasNext = story && next < Levels.length && levelOpen(prefs.records, next), levelNew = hasNext && !wasOpen;
  if (race && record.fresh) recorder?.save(Levels[match.level]);
  board.offer(race && !together() ? core.tape() : null, prefs.character, match.level);
  if (document.pointerLockElement) document.exitPointerLock();
  $('stars').innerHTML = Array.from({ length: 5 }, (_, i) => `<svg viewBox="0 0 24 24" class="${i < score.stars ? 'on' : ''}" aria-hidden="true"><path d="m12 2 3 6.6 7.2.8-5.4 4.9 1.5 7.1L12 17.8l-6.3 3.6 1.5-7.1L1.8 9.4 9 8.6Z"/></svg>`).join('');
  $('stars').hidden = race || failed; setText($('results').querySelector('h2'), t(failed ? 'Results.Failed' : 'Results.Title')); $('medals').hidden = !race; if (race) showMedals(score.race.medal);
  const rule = ruled ? t(Rules[match.rule][0]) : '', place = `Level.${Levels[core.look(match.level)]}`;
  const say = far ? [t('Results.Far', trip.meters.toLocaleString(locale())), record.fresh ? (record.before ? t('Results.NewRecord') : '') : t('Results.FarRecord', record.before.toLocaleString(locale()))]
    : ruled ? [failed ? t('Results.RuleLost') : t('Results.Stars', score.stars, time(score.seconds)), gain.rulePassed ? t('Results.RulePassed', rule, t(place)) : t('Results.RuleMissed', rule)]
    : race ? [t('Results.Final', exact(score.race.total)), record.fresh ? t('Results.NewRecord') : t('Results.Record', exact(record.before))]
    : [t('Results.Stars', score.stars, time(score.seconds)), record.before ? (record.fresh ? t('Results.NewRecord') : t('Results.Record', record.before.toLocaleString(locale()))) : '', levelNew ? t('Results.LevelOpen', t(`Level.${Levels[next]}`)) : '', opened ? t('Results.Unlocked') : score.next || daily ? '' : t('Results.TryAgain')];
  $('results-note').textContent = say.filter(Boolean).map((line) => line.replace(/ {2,}/g, ', ').replace(/([^.!])$/, '$1.')).join(' ');
  $('scores').hidden = ruled && failed;
  $('scores').replaceChildren(...(far ? [['Results.Legs', trip.legs], ['Results.Time', exact(score.seconds)], ['Results.Collapses', trip.collapses], ['Results.Route', routeText(routeOf(match.level))]] : race ? [['Results.Time', exact(score.seconds)], ['Results.ItemsDown', plus(score.race.items)], ['Results.GrandmaFell', plus(score.race.grandma)], ['Results.HouseDamage', plus(score.race.house)], ['Results.Total', exact(score.race.total)]]
    : [['Results.Time', score.time], ['Results.House', score.house], ['Results.Furniture', score.furniture], ['Results.Grandma', score.grandma], ['Results.Teamwork', score.teamwork], ['Results.Total', score.total]].map(([key, value]) => [key, value.toLocaleString(locale())])).map(([key, value]) => { const row = document.createElement('tr'); if (key === 'Results.Total') row.className = 'total'; for (const text of [t(key), value]) { const cell = document.createElement('td'); cell.textContent = text; row.append(cell); } return row; }));
  $('next').hidden = !hasNext || guesting(); $('next').classList.toggle('main', levelNew); $('again').classList.toggle('main', !levelNew); if (hasNext) setText($('next'), t('Results.Next', t(`Level.${Levels[next]}`)));
  $('again').hidden = guesting(); setText($('to-menu'), t(together() ? 'Results.Lobby' : 'Web.ToMenu')); $('to-menu').classList.toggle('main', guesting());
  for (const dialog of document.querySelectorAll('dialog[open]')) dialog.close();
  $('results').showModal(); $('results').querySelector('.inner').scrollTop = 0; if (hasNext) view.world.prepare(next); // level berikutnya disiapkan selagi skor dibaca
}
const locale = () => (prefs.lang === 'id' ? 'id-ID' : 'en-GB'), plus = (seconds) => t('Results.Seconds', comma(seconds.toFixed(1)));
function showMedals(won) {
  const targets = core.medals(match.level);
  $('medals').replaceChildren(...[1, 2, 3].map((rank) => { const box = document.createElement('div'), disc = document.createElement('i'), name = document.createElement('b'), target = document.createElement('span'); box.className = `medal ${['', 'bronze', 'silver', 'gold'][rank]}${won >= rank ? ' on' : ''}`; name.textContent = t(Medals[rank]); target.textContent = time(targets[3 - rank]); box.append(disc, name, target); return box; }));
}
$('next').addEventListener('click', () => { prefs.level = match.level + 1; save(); $('results').close(); if (hosting()) { party.setSetup({ level: prefs.level }); party.reopen(); toMenu(); party.go(); } else { buildMenu(); startMatch(); } });
$('again').addEventListener('click', () => { $('results').close(); if (hosting()) { party.reopen(); toMenu(); party.go(); } else startMatch(); });
$('to-menu').addEventListener('click', () => { $('results').close(); if (hosting()) party.reopen(); toMenu(); });
function toMenu() { openPage('home'); buildMenu(); travel(() => begin('menu'), true); refreshParty(true); }
$('results').addEventListener('cancel', (event) => event.preventDefault());

// Gambar kecil untuk pilihan berganti (urutan 0) dan delapan cuaca menurut urutan di PRWeather.h.
const CLOUD = 'M7 15a4 4 0 0 1 .4-8A5.2 5.2 0 0 1 17.4 8 3.6 3.6 0 0 1 17 15Z', SUN = 'M12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8Z', SKIES = ['M4 12a8 8 0 0 1 14-5.3M20 12a8 8 0 0 1-14 5.3M18 3v4h-4M6 21v-4h4', `${SUN}M12 2v2.5M12 19.5V22M2 12h2.5M19.5 12H22M5 5l1.7 1.7M17.3 17.3 19 19M19 5l-1.7 1.7M6.7 17.3 5 19`, 'M7 18a4 4 0 0 1 .4-8A5.2 5.2 0 0 1 17.4 11 3.6 3.6 0 0 1 17 18Z',
  `${CLOUD}M9 18.5v2M14 18.5v2`, `${CLOUD}M7.5 18l-1 3.5M12 18l-1 3.5M16.5 18l-1 3.5`, `${CLOUD}M13 12l-3 5h4l-3 5`, 'M4 8h12M8 12h12M3 16h13M9 20h9', 'M3 9h11a3 3 0 1 0-3-3M3 13h15a3 3 0 1 1-3 3M3 17h7', `${SUN}M12 1.5v3M12 19.5v3M1.5 12h3M19.5 12h3M4.4 4.4l2.2 2.2M17.4 17.4l2.2 2.2M19.6 4.4l-2.2 2.2M6.6 17.4l-2.2 2.2M10 12h4`];
function skyIcon(sky) { const box = document.createElement('i'); box.className = 'sky-icon'; box.innerHTML = `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${SKIES[sky + 1]}"/></svg>`; return box; }
function skyNote(sky) { setKeyed($('weather-note'), t(sky < 0 ? 'Web.WeatherAutoNote' : Weathers[sky][1])); }

function radio(name, value, face, checked, disabled = false) { const label = document.createElement('label'), input = document.createElement('input'), box = document.createElement('span'); label.className = 'option'; input.type = 'radio'; input.name = name; input.value = value; input.checked = checked; input.disabled = disabled; box.className = 'face'; box.append(...face); label.append(input, box); return label; }
// Halaman menu: 'home' layar awal, 'trip' memilih perjalanan, 'crew' memilih tokoh dan peran.
let page = 'home', faceShown = '';
function openPage(next) {
  if (page === next) return; const from = page; page = next; $('menu').dataset.page = next; if (stage !== 'menu') return;
  if (next === 'home') { $('home').querySelector(`[data-page-to=${from}]`).focus({ preventScroll: true }); return; }
  $(next).querySelector('.scroll').scrollTop = 0; ($(next).querySelector('input:checked:enabled') ?? $(next).querySelector('.actions button:enabled')).focus({ preventScroll: true });
}
$('menu').addEventListener('click', (event) => { const door = event.target.closest('[data-page-to]'); if (door) { sound.start(); sound.click(); openPage(door.dataset.pageTo); } });
addEventListener('keydown', (event) => {
  if (stage !== 'menu' || document.querySelector('dialog[open]')) return;
  const way = { ArrowUp: [0, -1], ArrowDown: [0, 1], ArrowLeft: [-1, 0], ArrowRight: [1, 0] }[event.code];
  if (event.code === 'Escape' && page !== 'home') { sound.click(); openPage('home'); } else if (way && page === 'home') { event.preventDefault(); moveFocus($('home'), way); }
});
// Pintu-pintu di layar awal menyebutkan pilihan yang sedang berlaku; untuk tamu, itu pilihan host.
function homeNotes() {
  const { mode, level, rule } = guesting() ? party.setup : plan(), world = Levels[core.look(level)], { character } = prefs;
  setText($('trip-note'), [t(Modes[mode][0]), mode === CHALLENGE ? t(Rules[rule][0]) : '', mode === ENDLESS ? t('Web.RouteNow', routeText(routeOf(level))) : t(`Level.${world}`)].filter(Boolean).join(', ')); setAttribute($('trip-picture'), 'src', `img/${world}.webp`);
  setText($('crew-note'), t('Web.CrewNow', t(`Character.${character}`), t(prefs.role === 'guard' ? 'Role.Guard' : 'Role.Carrier'))); setText($('me-name'), nickname());
  if (faceShown !== String(character)) { faceShown = String(character); $('me-face').replaceChildren(view.studio.picture('face', character)); }
}
function buildMenu() {
  board.translate();
  document.documentElement.lang = prefs.lang; $('loading-text').textContent = t('Menu.Loading');
  for (const element of document.querySelectorAll('[data-t]')) element.textContent = t(element.dataset.t);
  for (const element of document.querySelectorAll('[data-label]')) element.setAttribute('aria-label', t(element.dataset.label));
  for (const input of document.querySelectorAll('input[name=role]')) input.checked = input.value === prefs.role;
  homeNotes();
  $('characters').replaceChildren(...Array.from({ length: CHARACTERS }, (_, i) => { const open = canPlay(prefs.progress, i), option = radio('character', i, [view.studio.picture('face', i), open ? t(`Character.${i}`) : t('Progress.Level', progress.unlockLevel(i))], i === prefs.character, !open); option.classList.add('pictured'); return option; }));
  career.header();
  $('tiers').replaceChildren(...[1, 2, 3].map((i) => radio('tier', i, [t(`Tier.${i}`)], i === prefs.tier, i > prefs.unlocked)));
  $('weathers').replaceChildren(...[-1, ...Weathers.keys()].map((i) => { const option = radio('sky', i, [skyIcon(i), t(i < 0 ? 'Web.WeatherAuto' : Weathers[i][0])], i === prefs.sky); option.classList.add('sky'); return option; })); skyNote(prefs.sky);
  buildLevels();
  $('nickname').value = prefs.name; $('nickname').placeholder = t(`Character.${prefs.character}`);
  $('tier-note').textContent = prefs.unlocked < 3 ? t('Results.TryAgain') : ''; $('tier-note').hidden = prefs.unlocked >= 3;
  $('teams').replaceChildren(...[4, 5, 6, 7, 8].map((i) => radio('team', i, [String(i)], i === prefs.team))); $('team-note').textContent = t('Web.TeamNote', prefs.team - 1);
  buildKeys(); buildSettings();
}
// Pilihan mode dan level beserta rekornya. Level yang masih terkunci menyebutkan cara membukanya.
function buildLevels() {
  const small = (text) => { const e = document.createElement('small'); e.textContent = text; return e; };
  $('modes').replaceChildren(...Modes.map(([name, note], i) => { const option = radio('mode', i, [t(name), ...(i === DAILY ? career.dailyNote() : [t(note)]).map(small)], i === prefs.mode); if (i === DAILY) option.classList.add('wide'); return option; }));
  $('levels').replaceChildren(...Levels.map((name, i) => { const open = levelOpen(prefs.records, i), mine = prefs.records[name], best = prefs.mode === RACE ? mine.race : prefs.mode === CHALLENGE ? 0 : mine.story[prefs.tier]; const picture = document.createElement('img'), words = document.createElement('div'); Object.assign(picture, { className: 'picture', src: `img/${name}.webp`, alt: '', loading: 'lazy' }); words.append(t(`Level.${name}`), small(!open ? t('Web.LevelLocked', t(`Level.${Levels[i - 1]}`)) : best ? (prefs.mode === RACE ? t('Web.RaceRecord', exact(best), mine.raceTeam) : t('Results.Record', best.toLocaleString(locale()))) : prefs.mode === CHALLENGE ? t('Web.RulesPassed', Rules.filter((_, rule) => progress.passed(prefs.progress, i, rule)).length, Rules.length - 1) : t('Web.NoRecord'))); const option = radio('level', i, [picture, words], i === prefs.level, !open); option.classList.add('place'); return option; }));
  // Setiap aturan menyebutkan pengaruhnya; tanda centang berarti sudah lulus di level yang sedang dipilih.
  const todays = progress.ruleOf(today()), marked = (text) => { const e = small(text); e.className = 'mark'; return e; };
  $('rules').replaceChildren(...Rules.slice(1).map(([name, note], i) => radio('rule', i + 1, [t(name), small(t(note)), ...(i + 1 === todays ? [marked(t('Web.RuleToday'))] : []), ...(progress.passed(prefs.progress, prefs.level, i + 1) ? [marked(`✓ ${t('Web.RulePassed')}`)] : [])], i + 1 === prefs.rule)));
  $('route').value = routeText(routeNow()); const { bestMeters, bestLegs } = prefs.progress; setText($('route-note'), [t('Web.RouteNote'), bestMeters ? t('Web.RouteBest', bestMeters.toLocaleString(locale()), bestLegs) : ''].filter(Boolean).join(' '));
  showBoxes(prefs.mode);
}
function showBoxes(mode) { $('tiers-box').hidden = $('weather-box').hidden = mode !== 0; $('levels-box').hidden = mode === DAILY || mode === ENDLESS; $('board-open').hidden = !board.usable || mode !== RACE; $('rules-box').hidden = mode !== CHALLENGE; $('route-box').hidden = mode !== ENDLESS; }
function buildKeys() {
  const rows = [['WASD', 'Web.KeyMove'], ['', 'Web.KeyLook'], ['E', 'Web.KeyGrab'], ['Space', 'Web.KeyLift'], ['C', 'Web.KeyLower'], ['Z X', 'Web.KeyTurn'], ['Shift', 'Web.KeyBrace'], ['Q', 'Web.KeyCallout'], ['F', 'Web.KeyPush'], ['Esc', 'Web.KeyPause']];
  $('keys').replaceChildren(...rows.flatMap(([key, text]) => { const a = document.createElement('div'), b = document.createElement('p'); if (key) { a.className = 'pair'; for (const one of key.split(' ')) { const k = document.createElement('kbd'); k.textContent = usingPad ? keyName(one) : one === 'Space' && prefs.lang === 'id' ? 'Spasi' : one; a.append(k); } } else if (usingPad) { const k = document.createElement('kbd'); k.textContent = t('Web.RightStick'); a.append(k); } else a.textContent = t('Web.Mouse'); b.textContent = t(text); return [a, b]; }));
}
function buildSettings() {
  const field = (key, input) => { const row = document.createElement('label'); row.className = 'row'; const name = document.createElement('span'); name.textContent = t(key); row.append(name, input); return row; };
  const range = (key, name, min, max) => { const input = document.createElement('input'); Object.assign(input, { type: 'range', min, max, step: 0.05, value: prefs[name] }); input.addEventListener('input', () => { prefs[name] = Number(input.value); applyPrefs(); }); return field(key, input); };
  const check = (key, name) => { const input = document.createElement('input'); input.type = 'checkbox'; input.checked = prefs[name]; input.addEventListener('change', () => { prefs[name] = input.checked; applyPrefs(); }); return field(key, input); };
  const quality = document.createElement('fieldset'), legend = document.createElement('legend'), options = document.createElement('div'), size = document.createElement('p'); legend.textContent = t('Settings.Quality'); options.className = 'options'; size.className = 'note'; size.id = 'size-note'; const warning = document.createElement('p'); warning.className = 'note warn'; warning.id = 'size-warning'; warning.hidden = true;
  options.append(...PRESETS.map((name) => radio('preset', name, PRESET_LABELS[name].map((key, i) => { const line = document.createElement(i ? 'small' : 'span'); line.textContent = t(key); return line; }), prefs.gfx.preset === name, name === 'cinematic' && !can4K))); options.addEventListener('change', (event) => setGraphics(preset(event.target.value)));
  const pick = (key, name, list, value, set, blocked = () => false) => { const select = document.createElement('select'); select.name = name; select.append(...list.map((v) => { const option = document.createElement('option'); option.value = v; option.textContent = t(LABELS[v]); option.disabled = blocked(v); return option; })); select.value = value; select.addEventListener('change', () => set(select.value)); return field(key, select); };
  const choice = (key, name) => pick(key, name, CHOICES[name], prefs.gfx[name], (value) => setGraphics({ ...prefs.gfx, [name]: value }), (v) => v === '2160' && !can4K);
  const details = document.createElement('details'), summary = document.createElement('summary'), scale = document.createElement('input'), dynamic = document.createElement('input'), percent = document.createElement('span'); details.className = 'box'; details.open = detailsOpen; details.addEventListener('toggle', () => { detailsOpen = details.open; }); summary.textContent = t('Settings.Details');
  Object.assign(scale, { type: 'range', name: 'scale', min: SCALE[0], max: SCALE[1], step: 0.1, value: prefs.gfx.scale }); scale.addEventListener('input', () => { percent.textContent = `${Math.round(scale.value * 100)}%`; }); scale.addEventListener('change', () => setGraphics({ ...prefs.gfx, scale: Number(scale.value) })); percent.id = 'scale-value';
  Object.assign(dynamic, { type: 'checkbox', name: 'dynamic', checked: prefs.gfx.dynamic }); dynamic.addEventListener('change', () => setGraphics({ ...prefs.gfx, dynamic: dynamic.checked }));
  const scaleRow = field('Settings.Scale', scale); scaleRow.firstChild.append(' ', percent); percent.textContent = `${Math.round(prefs.gfx.scale * 100)}%`;
  dynamic.disabled = prefs.gfx.policy === 'full';
  details.append(summary, choice('Settings.Policy', 'policy'), choice('Settings.Resolution', 'resolution'), scaleRow, field('Settings.Dynamic', dynamic), choice('Settings.Texture', 'texture'), choice('Settings.Shadow', 'shadow'), choice('Settings.AntiAlias', 'aa'), choice('Settings.Occlusion', 'ao'), choice('Settings.Post', 'post'), choice('Settings.Water', 'water'), choice('Settings.Plants', 'plants'), check('Settings.Stats', 'stats'));
  quality.className = 'stack'; quality.append(legend, options, size, warning, details);
  const english = document.createElement('input'); english.type = 'checkbox'; english.checked = prefs.lang === 'en'; english.addEventListener('change', () => { prefs.lang = english.checked ? 'en' : 'id'; save(); buildMenu(); if (stage === 'match') { buildHud(); buildTouch(); } });
  $('fields').replaceChildren(quality, pick('Settings.Hour', 'hour', HOURS, prefs.hour, (value) => { prefs.hour = value; applyPrefs(); }), range('Settings.Volume', 'volume', 0, 1), range('Settings.Music', 'music', 0, 1), range('Settings.Look', 'look', 0.3, 2.5), range('Settings.HudScale', 'hud', 0.85, 1.4), check('Settings.CameraMotion', 'shake'), check('Settings.CameraFollow', 'follow'), check('Settings.Flash', 'flash'), check('Settings.ColorSafe', 'colorSafe'), check('Settings.Captions', 'captions'), check('Settings.Tutorial', 'tutorial'), field('Settings.English', english));
}
let detailsOpen = false;
const PRESET_LABELS = { full: ['Settings.PresetFull', 'Web.PresetFull'], performance: ['Settings.PresetPerformance', 'Web.PresetPerformance'], balanced: ['Settings.PresetBalanced', 'Web.PresetBalanced'], ultra: ['Settings.PresetUltra', 'Web.PresetUltra'], cinematic: ['Settings.Cinematic', 'Web.PresetCinematic'] };
const LABELS = { ultra: 'Settings.Ultra', full: 'Settings.PolicyFull', adaptive: 'Settings.PolicyAdaptive', auto: 'Settings.Auto', 1080: 'Settings.P1080', 1440: 'Settings.P1440', 2160: 'Settings.P2160', off: 'Settings.Off', low: 'Settings.Low', medium: 'Settings.Medium', high: 'Settings.High', fxaa: 'Settings.Fxaa', smaa: 'Settings.Smaa', day: 'Settings.Day', dusk: 'Settings.Dusk', night: 'Settings.Night' };
function setGraphics(next) { refused = false; prefs.picked = true; prefs.gfx = named(next); applyGraphics(); syncGraphics(); save(); }
// Samakan isi layar setelan dengan pilihan yang berlaku tanpa membangunnya ulang, supaya fokus tidak hilang.
function syncGraphics() {
  for (const input of $('fields').querySelectorAll('input[name=preset]')) input.checked = input.value === prefs.gfx.preset;
  for (const name of Object.keys(CHOICES)) { const select = $('fields').querySelector(`select[name=${name}]`); if (select) select.value = prefs.gfx[name]; }
  const scale = $('fields').querySelector('input[name=scale]'); if (scale) { scale.value = prefs.gfx.scale; setText($('scale-value'), `${Math.round(prefs.gfx.scale * 100)}%`); const dynamic = $('fields').querySelector('input[name=dynamic]'); dynamic.checked = prefs.gfx.dynamic; dynamic.disabled = prefs.gfx.policy === 'full'; } showSizes();
}
function applyPrefs() { view.world.setHour(prefs.hour); document.documentElement.style.setProperty('--hud', prefs.hud); document.body.classList.toggle('color-safe', prefs.colorSafe); Object.assign(view.world, { flashes: prefs.flash, colorSafe: prefs.colorSafe, calm }); sound.setVolume(prefs.volume); sound.setMusic(prefs.music); save(); }
$('menu').addEventListener('change', (event) => { const { name, value } = event.target; if (name === 'role') prefs.role = value; else if (name in prefs) prefs[name] = Number(value); if (name === 'sky') skyNote(prefs.sky); if (name === 'mode' || name === 'tier' || name === 'level') { buildLevels(); $('menu').querySelector(`input[name=${name}][value="${value}"]`)?.focus(); } $('team-note').textContent = t('Web.TeamNote', prefs.team - 1); $('nickname').placeholder = t(`Character.${prefs.character}`); sound.start(); sound.click(); homeNotes(); save();
  if (name === 'level' || name === 'mode' || name === 'character' || name === 'sky' || !name) travel(() => { if (stage === 'menu') begin('menu'); }); // latarnya menyusul begitu daratannya siap
  if (together()) { party.setProfile({ character: prefs.character, guard: prefs.role === 'guard' }); if (hosting()) party.setSetup(setupOf()); choseAt = performance.now(); }
});
// Kode jalur Tanpa Akhir: diketik, diacak, atau jalur hari ini.
function setRoute(route) { prefs.route = route; $('route').value = routeText(routeNow()); $('route').dispatchEvent(new CustomEvent('change', { bubbles: true })); }
$('route').addEventListener('input', () => { const digits = $('route').value.replace(/\D/g, ''); if (digits !== $('route').value) $('route').value = digits; });
$('route').addEventListener('change', () => { const typed = parseInt($('route').value, 10); if (Number.isInteger(typed) && typed !== routeNow()) prefs.route = typed; $('route').value = routeText(routeNow()); });
$('route-today').addEventListener('click', () => setRoute(-1)); $('route-random').addEventListener('click', () => setRoute(Math.floor(Math.random() * ROUTES)));
$('menu').addEventListener('submit', (event) => { event.preventDefault(); if (!together()) startMatch(); else if (hosting()) { sound.start(); sound.click(true); party.go(); refreshParty(true); } });
function startMatch() { touch.on ||= coarse && !usingPad; sound.click(true); travel(() => { begin('match'); buildHud(); }, true); }

// ---- Pindah level tanpa membekukan layar: daratannya disiapkan sedikit demi sedikit, lalu then() dijalankan saat siap.
// covered: pemain sedang menunggu, jadi layar muat ditampilkan dan pekerjaannya dipercepat.
let trip = null;
function travel(then, covered = false) {
  const { level } = plan(); view.world.prepare(level); trip = view.world.ready(level) ? null : { level, then, covered };
  $('loading').hidden = !trip?.covered; if (trip?.covered) setText($('loading-text'), t('Web.Loading')); if (!trip) then();
}
function tendTrip() {
  if (trip) view.world.prepare(trip.level); else if (guesting() && stage === 'menu') view.world.prepare(party.setup.level); // tamu ikut menyiapkan level pilihan host
  if (!view.world.preparing && !trip) return;
  view.world.work(trip?.covered ? 22 : stage === 'match' && !$('results').open ? 2 : 6);
  if (trip?.covered) setStyle($('bar').firstElementChild, 'width', `${Math.round(view.world.progress * 100)}%`);
  if (trip && view.world.ready(trip.level)) { const { then } = trip; trip = null; $('loading').hidden = true; then(); }
}

// ---- Lemari: latarnya memperlihatkan tokoh sendiri di depan rumah
$('wardrobe-open').addEventListener('click', () => { sound.start(); sound.click(); travel(openWardrobe, true); });
function openWardrobe() { begin('wardrobe'); career.enter(); view.studio.dress(prefs.character, prefs.wear); $('wardrobe').querySelector('.scroll').scrollTop = 0; $('wardrobe').querySelector('input:checked').focus({ preventScroll: true }); }
function closeWardrobe() { sound.click(); begin('menu'); buildMenu(); if (together()) { party.setProfile(profile()); if (hosting()) party.setSetup(setupOf()); } refreshParty(true); $('wardrobe-open').focus({ preventScroll: true }); }
$('wardrobe-close').addEventListener('click', closeWardrobe);
addEventListener('keydown', (event) => { if (event.code === 'Escape' && stage === 'wardrobe' && !document.querySelector('dialog[open]')) closeWardrobe(); });

// ---- Main bersama
const heardCues = [];
let choseAt = 0, partyShown = '', partyChecked = 0, invited = '', stranded = '', copiedAt = -1e9;
const nickname = () => prefs.name || t(`Character.${prefs.character}`);
const setupOf = () => ({ ...plan(), roof: prefs.wear[2] });
const profile = () => ({ name: nickname(), character: prefs.character, guard: prefs.role === 'guard', wear: prefs.wear.slice(0, 2) });
// Tab yang dimuat ulang kembali ke sesinya sendiri selama host masih ada. Kuncinya hanya menandai tab ini.
const SESSION = 'pindah-rumah-sesi';
let remembered = {}; try { remembered = JSON.parse(sessionStorage.getItem(SESSION) || '{}'); } catch { /* penyimpanan bisa diblokir */ }
const tabKey = typeof remembered.key === 'string' ? remembered.key : Array.from(crypto.getRandomValues(new Uint8Array(12)), (b) => b.toString(16).padStart(2, '0')).join('');
const server = serverAddress(), returnUntil = performance.now() + 12000;
let returnTo = typeof remembered.host === 'string' ? remembered.host : '';
function rememberSession(host) { returnTo = ''; try { sessionStorage.setItem(SESSION, JSON.stringify({ key: tabKey, host })); } catch { /* tidak wajib */ } }
if (tabKey !== remembered.key) rememberSession(''); // sejak awal, supaya muat ulang di lobi pun dikenali sebagai orang yang sama

async function connectParty() {
  try {
    if (!self.claude && server) { startRooms(); return; }
    const room = await self.claude?.use?.('room');
    if (!room) { partyStatus = 'off'; return; }
    room.onPeers(() => {}, () => { partyStatus = 'off'; }); // galat di sini selalu berarti halaman ini tidak bisa tersambung
    party = makeParty(room, tabKey); partyStatus = 'ready';
  } catch (error) { console.warn('room', error); partyStatus = 'off'; }
}
// ---- Ruang dengan kode, bila halaman ini dibangun dengan alamat server
const TROUBLE = { full: 'Error.Full', missing: 'Web.RoomMissing', replaced: 'Web.RoomReplaced', old: 'Web.RoomOld', unreachable: 'Web.RoomUnreachable', absent: 'Web.RoomAbsent' };
const rooms = makeRooms({ server, key: tabKey,
  entered(relay, make) { party = makeParty(relay, tabKey); if (make) { const error = party.open(profile(), setupOf()); if (error) { rooms.leave(); party = null; openFriends(t(error)); return; } sound.click(true); $('friends').close(); } refreshParty(true); },
  failed(why) {
    const text = t(TROUBLE[why] ?? 'Web.RoomLost', rooms.code);
    // Perjalanan host berjalan di perangkatnya sendiri, jadi ia boleh menyelesaikannya bersama bot.
    if (hosting() && stage === 'match') { stranded = text; notice(t('Web.RoomLostHost'), 'bad'); return; }
    const playing = stage === 'match'; if (together()) party.leave(); party = null; if (playing) { closeDialogs(); toMenu(); } openFriends(text);
  } });
function closeDialogs() { for (const dialog of document.querySelectorAll('dialog[open]')) dialog.close(); }
function openFriends(note) { $('friends-note').textContent = note; $('room-code').value = invited || rooms.code; if (!$('friends').open) $('friends').showModal(); if (invited || rooms.code) $('room-join').focus(); refreshParty(true); }
function invite() { const code = takeInvite(); if (!code || (together() && code === rooms.code)) return !!code; if (together() || stage !== 'menu') { notice(t('Web.RoomBusy', code)); return true; } rooms.leave(); invited = code; openFriends(t('Web.RoomInvited', code)); return true; }
function startRooms() { partyStatus = 'rooms'; addEventListener('hashchange', invite); if (!invite() && rooms.resume()) refreshParty(true); }
$('room-form').addEventListener('submit', (event) => { event.preventDefault(); keepName(); sound.start(); sound.click(true); const known = rooms.enter($('room-code').value); $('friends-note').textContent = t(known ? 'Web.RoomIntro' : 'Web.RoomBadCode'); if (known) invited = ''; refreshParty(true); });
$('friends').addEventListener('close', () => { if (partyStatus === 'rooms' && !together() && (rooms.busy || rooms.inside)) { rooms.leave(); party = null; } });
$('room-invite').addEventListener('click', async () => {
  const url = inviteLink(rooms.code); sound.click();
  if (coarse && navigator.share) { try { await navigator.share({ title: document.title, text: t('Web.RoomShareText', rooms.code), url }); return; } catch (error) { if (error.name === 'AbortError') return; } }
  try { await navigator.clipboard.writeText(url); copiedAt = performance.now(); setTimeout(() => refreshParty(true), 2600); } catch { $('room-link').value = url; $('room-link').hidden = false; $('room-link').select(); }
  refreshParty(true);
});

function onParty(event) {
  if (event.type === 'start') {
    closeDialogs();
    if (guesting()) rememberSession(party.hostPeer);
    trip = null; $('loading').hidden = true; touch.on ||= coarse; begin('match', event); buildHud(); sound.click(true);
  } else if (event.type === 'cue') heardCues.push(event.cue);
  else if (event.type === 'results') showResults(event.score, event.trip);
  else if (event.type === 'lobby') { closeDialogs(); toMenu(); }
  else if (event.type === 'closed') { rememberSession(''); closeDialogs(); toMenu(); rooms.await(); openFriends(t(partyStatus === 'rooms' ? 'Web.RoomClosed' : 'Error.Network')); }
  else if (stage === 'match') notice(t(event.type === 'left' ? 'Web.PartyLeft' : 'Web.PartyBack', event.name), event.type === 'left' ? 'bad' : 'good');
}
// Panel sesi di menu dan daftar sesi di dialog. Dihitung beberapa kali per detik, digambar hanya bila berubah.
function refreshParty(force = false) {
  const now = performance.now(); if (!force && (now - partyChecked < 200 || stage === 'match')) return; partyChecked = now;
  if (party && returnTo && !together()) { if (now > returnUntil) returnTo = ''; else if (party.sessions().some((s) => s.peer === returnTo)) party.join(returnTo, profile()); }
  // Di ruang berkode hanya ada satu sesi, jadi yang masuk langsung ikut begitu pembuatnya terlihat.
  if (stranded) { const text = stranded; stranded = ''; party.leave(); party = null; openFriends(text); return; }
  if (rooms.inside && party && !together()) { const found = party.sessions()[0]; if (found) { party.join(found.peer, profile()); $('friends').close(); } else if (rooms.abandoned) { rooms.fail('absent'); return; } }
  const inside = together(), byCode = partyStatus === 'rooms', copied = now - copiedAt < 2500, members = inside ? party.roster() : [], sessions = party && !inside ? party.sessions() : [];
  const shown = JSON.stringify([prefs.lang, partyStatus, inside && [party.state, party.phase, party.countdown, party.joined, party.error, party.setup], members, sessions, prefs.unlocked, now - choseAt < 1500, byCode && [rooms.code, rooms.busy, rooms.inside, rooms.connected, copied, invited]]);
  if (!force && shown === partyShown) return; partyShown = shown;

  $('party').hidden = $('wear-roof').hidden = !inside; $('teams-box').hidden = guesting(); setText($('friends-text'), t(inside ? 'Menu.Leave' : 'Menu.Multiplayer')); $('friends-text').nextElementSibling.hidden = inside;
  const counting = inside && party.phase === SessionPhase.Countdown;
  for (const id of ['play', 'play-trip']) { $(id).disabled = counting || guesting(); setText($(id), counting ? t('Lobby.Countdown', party.countdown) : guesting() ? t('Web.PartyWaiting') : t(inside ? 'Lobby.Start' : 'Web.Play')); }
  $('room-card').hidden = !(inside && byCode);
  if (inside) {
    if (byCode) { setText($('room-now'), rooms.code); setText($('room-invite'), t(copied ? 'Web.RoomCopied' : coarse && navigator.share ? 'Web.RoomShare' : 'Web.RoomCopy')); } else $('room-link').hidden = true;
    const host = members.find((p) => p.host);
    setText($('party-title'), t('Web.PartySession', host?.name ?? '')); setText($('party-note'), byCode && !rooms.connected ? t('Web.PartyOffline') : hosting() ? t('Web.PartyHostNote') : party.error ? t(party.error) : party.joined ? '' : t('Web.PartyJoining')); $('party-note').hidden = !$('party-note').textContent;
    $('members').replaceChildren(...members.map((p) => { const row = document.createElement('li'), dot = document.createElement('i'), name = document.createElement('b'), note = document.createElement('span'); dot.style.background = view.swatch(p.character)[0]; name.textContent = p.host ? t('Lobby.HostName', p.name) : p.name; const look = t(`Character.${p.character}`); note.textContent = [p.me ? t('Web.You') : '', look === p.name ? '' : look, p.guard ? t('Role.Guard') : ''].filter(Boolean).join(', '); row.append(dot, name, note); return row; }));
    const mine = members.find((p) => p.me), { tier, team, level, mode, rule, sky } = party.setup, fresh = now - choseAt < 1500; // pilihan baru butuh sebentar sampai ke host
    for (const input of $('characters').querySelectorAll('input')) { const value = Number(input.value); input.disabled = members.some((p) => !p.me && p.character === value) || !canPlay(prefs.progress, value); if (mine && !fresh) input.checked = value === mine.character; }
    for (const input of $('tiers').querySelectorAll('input')) { const value = Number(input.value); input.disabled = guesting() || value > prefs.unlocked; if (guesting()) input.checked = value === tier; }
    for (const [name, chosen] of [['level', level], ['mode', mode], ['rule', rule], ['sky', sky]]) for (const input of $('menu').querySelectorAll(`input[name=${name}]`)) { const value = Number(input.value); input.disabled = guesting() || (name === 'level' && !levelOpen(prefs.records, value)); if (guesting()) input.checked = value === chosen; }
    showBoxes(mode); for (const id of ['route', 'route-today', 'route-random']) $(id).disabled = guesting(); if (guesting() && mode === ENDLESS) $('route').value = routeText(routeOf(level)); skyNote(guesting() ? sky : prefs.sky);
    setText($('team-note'), t('Web.PartyTeam', members.length, Math.max(0, team - members.length)));
  } else {
    for (const input of $('characters').querySelectorAll('input')) { input.disabled = !canPlay(prefs.progress, Number(input.value)); input.checked = Number(input.value) === prefs.character; }
    for (const input of $('tiers').querySelectorAll('input')) { input.disabled = Number(input.value) > prefs.unlocked; input.checked = Number(input.value) === prefs.tier; }
    for (const id of ['route', 'route-today', 'route-random']) $(id).disabled = false; $('route').value = routeText(routeNow());
    for (const name of ['level', 'mode', 'rule', 'sky']) for (const input of $('menu').querySelectorAll(`input[name=${name}]`)) { const value = Number(input.value); input.disabled = name === 'level' && !levelOpen(prefs.records, value); input.checked = value === prefs[name]; }
    showBoxes(prefs.mode); skyNote(prefs.sky);
    setText($('team-note'), t('Web.TeamNote', prefs.team - 1));
  }
  homeNotes(); const busy = byCode && (rooms.busy || rooms.inside); $('room-form').hidden = !byCode; $('host-open').disabled = $('room-join').disabled = busy || (!byCode && partyStatus !== 'ready'); setText($('host-open'), t(byCode ? 'Web.RoomMake' : 'Menu.Host'));
  $('room-join').classList.toggle('main', !!invited); $('host-open').classList.toggle('main', !invited);
  setText($('friends-status'), byCode ? (rooms.busy ? t('Web.PartyConnecting') : rooms.inside ? t('Web.RoomWaiting') : '') : partyStatus === 'connecting' ? t('Web.PartyConnecting') : partyStatus === 'off' ? t('Web.PartyOff') : sessions.length ? '' : t('Web.PartyNone')); $('friends-status').hidden = !$('friends-status').textContent;
  $('sessions').replaceChildren(...(byCode ? [] : sessions).map((s) => {
    const row = document.createElement('li'), box = document.createElement('div'), name = document.createElement('b'), note = document.createElement('span'), button = document.createElement('button');
    name.textContent = t('Web.PartySession', s.name); note.textContent = [t('Web.PartyCount', s.count), s.playing ? t('Web.PartyPlaying') : ''].filter(Boolean).join(', '); box.append(name, note);
    button.type = 'button'; button.className = 'button'; button.textContent = t('Menu.Join'); button.addEventListener('click', () => { keepName(); sound.click(true); party.join(s.peer, profile()); $('friends').close(); refreshParty(true); }); row.append(box, button); return row;
  }));
}
function keepName() { prefs.name = $('nickname').value.trim().slice(0, 16); homeNotes(); save(); }
$('nickname').addEventListener('change', keepName);
$('friends-open').addEventListener('click', () => { sound.start(); sound.click(); if (together()) { rememberSession(''); party.leave(); if (partyStatus === 'rooms') { rooms.leave(); party = null; } refreshParty(true); return; } openFriends(t(partyStatus === 'rooms' ? 'Web.RoomIntro' : 'Web.PartyIntro')); });
$('host-open').addEventListener('click', () => { keepName(); if (partyStatus === 'rooms') { invited = ''; $('friends-note').textContent = t('Web.RoomIntro'); rooms.create(); refreshParty(true); return; } const error = party.open(profile(), setupOf()); if (error) { $('friends-note').textContent = t(error); return; } sound.click(true); $('friends').close(); refreshParty(true); });

// ---- Gamepad
const DIALOGS = [...document.querySelectorAll('dialog')];
function readPad(dt) {
  let dialog = null; for (const d of DIALOGS) if (d.open) dialog = d; // yang terakhir di halaman ada di atas
  const inMenu = !!dialog || stage !== 'match', input = pad.poll(inMenu, dt);
  if (input.lost && usingPad) { usePad(false); if (!together()) openPause(); return; } // baterai habis atau kabel lepas
  if (!pad.connected) return;
  if (pad.active) usePad(true);
  if (!inMenu) {
    if (input.start) { openPause(); return; }
    if (pad.lookX || pad.lookY) turnCamera(pad.lookX * 620 * dt, pad.lookY * 290 * dt);
    for (const code of input.pressed) press(code);
    return;
  }
  const dressing = stage === 'wardrobe', scope = dialog ?? $(dressing ? 'wardrobe' : page), focused = document.activeElement;
  if (input.way) moveFocus(scope, input.way);
  else if (input.start) { if (dialog === $('pause')) closePause(); else if (!dialog && !dressing) $('play').click(); }
  else if (input.confirm) { if (focused.tagName === 'SELECT') turnOption(focused, 1); else if (scope.contains(focused) && focused !== scope) focused.click(); else moveFocus(scope, [0, 1]); }
  else if (input.back && dressing && !dialog) closeWardrobe();
  else if (input.back && !dialog && page !== 'home') { sound.click(); openPage('home'); }
  else if (input.back && dialog) { if (dialog === $('pause')) closePause(); else dialog.querySelector('[data-close]')?.click(); }
}

// ---- Bunyi alam yang mengikuti keadaan: ombak pantai dan batu yang menggelinding
function surroundings(dt) {
  const tide = shape.find('Tide'), wash = S[K.Wash], x = S[K.Pos];
  if (tide && wash > 0.05 && lastWash <= 0.05) { const near = 1 - clamp(Math.max(tide.from - x, x - tide.to) / 40, 0, 1); sound.play(Sound.Wave, x, S[K.Pos + 1] + 9, 0, 0.35 + 0.65 * near); if (near > 0.8) caption('Caption.Wave'); }
  lastWash = wash; rumble -= dt;
  // Rumah yang roboh dipaku lagi beramai-ramai; pukulannya makin rapat menjelang selesai.
  if (S[K.Phase] === Phase.Broken && !S[K.Failed] && S[K.Repair] > mended) { nail -= dt; if (nail <= 0) { nail = 0.42 - 0.2 * S[K.Repair] + Math.random() * 0.18; sound.play(Sound.Hammer, x + Math.random() * 5 - 2.5, S[K.Pos + 1] + Math.random() * 4 - 2, S[K.Pos + 2], 0.45 + 0.3 * Math.random()); } } mended = S[K.Repair];
  if (S[K.Event] === Event.Boulder && S[K.CartX] > 0 && rumble <= 0) { rumble = 0.5; sound.play(Sound.Rumble, S[K.CartX], core.path(S[K.CartX]), S[K.Pos + 2], 0.9); }
}

// Musik mengikuti dunia yang tampak dan layar yang dibuka. Selama menggotong, tenaga dan tegangnya datang dari keadaan rumah.
const song = { place: -1, theme: 0, live: false, hurry: false, energy: 0, mellow: 0 };
function sing(live, rain) {
  if (song.place !== S[K.Place]) { song.place = S[K.Place]; song.theme = core.look(song.place); }
  song.live = live && !$('results').open; song.hurry = racing() || match.mode === DAILY; song.energy = stage === 'menu' ? 0.45 : 0.1; song.mellow = Math.max(prefs.hour === 'night' ? 1 : 0, live ? 0 : 0.6 * rain);
  sound.mood(song);
}

// ---- Suasana gambar: tata warna dan cahaya mengikuti cuaca dan waktu, lensa mengikuti layar yang sedang dibuka
let turned = 0, focusBlur = 0; const facing = new T.Quaternion();
function setMood(dt) {
  const { mood } = view.graphics, live = stage === 'match' && !$('results').open; view.world.grade(mood);
  const spin = dt > 0 ? facing.angleTo(view.camera.quaternion) / dt : 0; facing.copy(view.camera.quaternion); turned += (Math.min(spin, 4) - turned) * Math.min(1, dt * 14);
  mood.motion = !calm && prefs.shake && live && turned > 0.9 ? 0.5 * Math.min(1, (turned - 0.9) / 1.2) : 0;
  focusBlur += ((live ? 0 : 0.011) - focusBlur) * Math.min(1, dt * 3); mood.focus = focusBlur; mood.focusAt = view.camera.position.distanceTo(stage === 'wardrobe' ? view.studio.spot : housePos); mood.focusRange = stage === 'wardrobe' ? 2.2 : 7;
}

// ---- Putaran utama
let last = performance.now();
function frame(stamp) {
  requestAnimationFrame(frame);
  const began = performance.now(), real = (stamp - last) / 1000; last = stamp;
  const still = guesting() ? false : hosting() ? $('results').open : paused || $('results').open, dt = still ? 0 : clamp(real, 0, 0.1), now = stamp / 1000;
  if (party) { for (const event of party.tick(clamp(real, 0, 0.5))) onParty(event); refreshParty(); }
  readPad(clamp(real, 0, 0.1)); tendTrip(); const hold = holding(); if (hold) view.world.work(20);
  if (!document.hidden) { view.graphics.pace(real * 1000); watch(real * 1000, now); }
  if (resizeAt && now > resizeAt) { resizeAt = 0; view.graphics.resize(); showSizes(); wake(); }
  if (dt > 0) {
    spare += dt;
    if (hold) spare = 0;
    while (spare >= STEP) { if (stage === 'match') sendInput(); spare -= STEP; core.step(); }
  }
  S = core.view(spare, dt); tendLegs(); if (racing() && S[K.Phase] !== Phase.Finished) recorder?.add(S);
  if (S[K.Integrity] < lastIntegrity - 0.4) shake = Math.min(1, shake + (lastIntegrity - S[K.Integrity]) * 0.12); lastIntegrity = S[K.Integrity];
  for (const cue of core.takeCues()) { onCue(cue); party?.cue(cue); }
  for (const cue of heardCues.splice(0)) onCue(cue);
  if (dt > 0) footsteps();
  if (still && !resting) wake(); resting = still; // kekaburan latar menu sempat masuk dulu
  const draw = !compiling && (!still || now < awakeUntil); // selama jeda gambar terakhir tetap di layar dan kartu grafis beristirahat
  if (draw) {
    moveCamera(dt, now);
    view.house.update(S, now, stage === 'match' && guardRole(), stage === 'match', dt, view.world.dark); view.figures.update(S); view.markers.update({ S, now, dt, live: stage === 'match', carrier: !guardRole(), move: moving, colorSafe: prefs.colorSafe, calm, eye: view.camera.position }); view.ghost.update(racing() ? ghost : null, S); view.world.update(S, now, dt, view.camera, housePos);
  }

  const { cloud, rain, gale } = view.world.state, live = stage === 'match'; if (dt > 0) surroundings(dt);
  sound.ambient({ wind: Math.min(1, 0.25 + 0.3 * cloud + (S[K.Event] === Event.Gust && S[K.Started] ? 0.35 : 0.5 * gale)), rain, river: shape.find('Tide') ? 0.22 : riverSpan ? 1 - clamp(Math.max(riverSpan[0] - S[K.Pos], S[K.Pos] - riverSpan[1]) / 25, 0, 1) : 0, birds: 1 - cloud }); sing(live, rain); sound.update(view.camera, direction);
  creak -= dt;
  if (creak <= 0 && live && S[K.Balance] !== 0) { const stress = clamp(1.1 - S[K.Stability], 0.1, 1); creak = (0.7 + Math.random() * 0.9) / (0.4 + stress); sound.play(Math.random() < 0.5 ? Sound.WoodCreak : Sound.BambooRub, S[K.Pos], S[K.Pos + 1], S[K.Pos + 2], 0.25 + 0.6 * stress); }
  if (live) { updateHud(now); placeTags(); drawVeil(now); }
  if (stage === 'menu' && page === 'home') rockSign();
  view.studio.stand(stage === 'wardrobe', clamp(real, 0, 0.1), career.cheering); view.studio.work();
  if (draw) { setMood(real); kit.follow(); view.graphics.render(now); }
  if (finishAt && core.clock > finishAt) {
    finishAt = 0;
    if (!live) travel(() => begin('menu'));
    else if (!guesting()) { const score = core.score(), { tier, day } = match, people = hosting() ? party.roster().filter((p) => p.connected).length : 1, trips = Array.from({ length: MAX_PLAYERS }, (_, slot) => core.trip(slot, { tier, people, day })); if (hosting()) party.finish(score, trips); showResults(score, trips[S[K.Human]]); } // tamu menunggu skor dari host
  }
  party?.send(clamp(real, 0, 0.5));
  scriptMs = performance.now() - began;
}

const board = makeBoard({ $, t, server: self.claude ? '' : server, sound, exact, swatch: view.swatch }); $('board-open').addEventListener('click', () => board.open(guesting() ? party.setup.level : prefs.level));
const career = makeCareer({ $, t, prefs, save, stored: () => stored, studio: view.studio, sound, amount: (value) => value.toLocaleString(locale()), clock: time, radio, changed(outfit) { view.studio.dress(prefs.character, outfit); view.house.setRoof(outfit[2]); } });
buildMenu(); applyPrefs(); applyGraphics(); showSizes();
for (const { level } = plan(); view.world.prepare(level), !view.world.ready(level);) { view.world.work(30); await loaded(70 + 25 * view.world.progress); }
begin('menu');
// Semua program bahan disusun dan dicoba sekali di balik layar muat, dengan rumah tertutup dan terbuka, supaya permainan tidak tersendat saat sesuatu muncul pertama kali.
await Promise.all([view.graphics.compile(), view.studio.compile()]); await loaded(98);
const rehearse = async () => { for (const inside of [true, false]) { view.house.update(S, 0, inside, true); view.world.update(S, 0, 0, view.camera, housePos); view.graphics.warm(); await loaded(99); } };
await rehearse();
// Mutu yang belum pernah dipilih pemain dicocokkan dengan kecepatan perangkat yang sebenarnya, sekali saja, dan pemain diberi tahu.
const area = view.graphics.inner.width * view.graphics.inner.height; let eased = false;
if (!prefs.picked && view.graphics.gpu !== 'none' && untuned(prefs.tuned, view.graphics.gpuName, area)) {
  setText($('loading-text'), t('Web.Tuning'));
  for (;;) {
    moveCamera(0, 0); setMood(0); await loaded(99); const next = fitting(prefs.gfx, view.graphics.probe(0)); if (next === prefs.gfx) break;
    prefs.gfx = next; eased = true; applyGraphics(); await Promise.all([view.graphics.compile(), view.studio.compile()]); await rehearse();
  }
  prefs.tuned = { gpu: view.graphics.gpuName, pixels: area }; syncGraphics(); save();
}
await loaded(100);
$('loading').hidden = true; connectParty(); if (eased) notice(t('Web.Tuned')); advise(null);
last = performance.now(); requestAnimationFrame(frame);
