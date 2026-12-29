// Memuat PRSimCore (WebAssembly) dan memberi nama pada larik keadaannya. Susunannya mengikuti Web/src/bridge.cpp.
import code, { BUILD } from './wasm.js';

export const STEP = 1 / 60;
export const Mode = { Free: 0, Carrying: 1, Inside: 2, Down: 3 };
export const Phase = { Preparing: 0, Carrying: 1, Broken: 2, Finished: 3, Rest: 4 };
export const Balance = ['Balance.Resting', 'Balance.Stable', 'Balance.Unsteady', 'Balance.Critical'];
export const Sections = ['Start', 'RiceField', 'Mud', 'Bridge', 'River', 'Village', 'Goal', 'Wallow', 'Slope', 'Roots', 'Pasture',
  'Grove', 'Narrow', 'Raft', 'Climb', 'Terrace', 'Ridge', 'Descent', 'Beach', 'Tide', 'Cape', 'Dunes'];
export const Levels = ['Kampung', 'Lumpur', 'Sungai', 'Gunung', 'Pesisir']; // urutan mode Cerita
// Kunci teks nama dan penjelasan tiap mode, dan nama medali menurut urutan MatchMode dan Medal di PRScore.h.
export const Modes = [['Mode.Story', 'Mode.StoryNote'], ['Mode.Race', 'Mode.RaceNote'], ['Mode.Daily', 'Mode.DailyNote'], ['Mode.Challenge', 'Mode.ChallengeNote'], ['Mode.Endless', 'Mode.EndlessNote']]; // harian memakai aturan Cerita
export const RACE = 1, DAILY = 2, CHALLENGE = 3, ENDLESS = 4;
// Aturan Mode Tantangan menurut urutan Twist di PRRules.h; yang pertama berarti tanpa aturan.
export const Rules = [['', ''], ['Rule.Rain', 'Rule.RainNote'], ['Rule.NoBrace', 'Rule.NoBraceNote'], ['Rule.Hungry', 'Rule.HungryNote'], ['Rule.Heavy', 'Rule.HeavyNote'], ['Rule.Fragile', 'Rule.FragileNote'], ['Rule.Slippery', 'Rule.SlipperyNote'], ['Rule.Busy', 'Rule.BusyNote'], ['Rule.OneChance', 'Rule.OneChanceNote']];
// Satu angka untuk satu tempat: di bawah Levels.length level tetap, mulai LEGS etape Tanpa Akhir. Sama dengan ToMap di bridge.cpp.
const LEGS = 1000, LEGS_PER_ROUTE = 128;
export const ROUTES = 10000, legCode = (route, leg) => LEGS + route * LEGS_PER_ROUTE + Math.min(leg, LEGS_PER_ROUTE - 1), legOf = (place) => (place >= LEGS ? (place - LEGS) % LEGS_PER_ROUTE : -1), routeOf = (place) => (place >= LEGS ? Math.floor((place - LEGS) / LEGS_PER_ROUTE) : -1);
export const coreMode = (mode) => [0, 1, 0, 2, 3][mode] ?? 0; // nomor MatchMode di PRScore.h, dipakai fakta perjalanan
export const Medals = ['', 'Medal.Bronze', 'Medal.Silver', 'Medal.Gold'];
export const Cue = { PhaseChanged: 0, SectionReached: 1, EventWarning: 2, EventStarted: 3, EventEnded: 4, HouseImpact: 5, PlayerSlipped: 6, PlayerSwept: 7,
  CalloutStarted: 8, CalloutSuccess: 9, CalloutFailed: 10, CheckpointReset: 11, SnagReleased: 12, Interior: 13, PostCaught: 14, BuffaloUp: 15, HouseCollapsed: 16,
  WeatherComing: 17, WeatherTurned: 18, HazardAimed: 19, HazardLanded: 20, BoulderHit: 21, PlayerStruck: 22, LegDone: 23, LegBegan: 24 };
export const Inside = { ItemBump: 0, ItemFell: 1, ItemRecovered: 2, FireStarted: 3, FireOut: 4, GrandmaMood: 5, GrandmaFell: 6, GrandmaRescued: 7, GrandmaFainted: 8, GrandmaPraise: 9, GuardStunned: 10 };
export const Act = { None: 0, Wave: 1, Cheer: 2, Droop: 3, Hammer: 4 }; // gerak tubuh, menurut Gesture di PRFace.h
export const Event = { None: 0, Chicken: 1, Ducks: 2, Boulder: 3, BridgeSway: 4, PostSnag: 5, RoadBlock: 6, Gust: 7, Coconut: 8 };
// Kunci teks nama dan pengaruh tiap cuaca, menurut urutan di PRWeather.h.
export const Weathers = [['Weather.Clear', 'Weather.ClearNote'], ['Weather.Cloudy', 'Weather.CloudyNote'], ['Weather.LightRain', 'Weather.LightRainNote'], ['Weather.HeavyRain', 'Weather.HeavyRainNote'],
  ['Weather.Storm', 'Weather.StormNote'], ['Weather.Fog', 'Weather.FogNote'], ['Weather.Wind', 'Weather.WindNote'], ['Weather.Hot', 'Weather.HotNote']];
export const Falling = { Lightning: 0, Coconut: 1 }, Struck = ['Notice.StruckLightning', 'Notice.StruckCoconut', 'Notice.StruckBoulder'];
export const Items = ['Cabinet', 'Stove', 'Table', 'ChairA', 'ChairB', 'Utensils', 'Jar', 'Photo'];
export const Sound = { StepDirt: 0, StepMud: 1, StepWood: 2, StepWater: 3, WoodCreak: 4, BambooRub: 5, HouseImpact: 6, FurnitureThud: 7, Clatter: 8, Splash: 9,
  Chicken: 10, Duck: 11, Shout: 12, GrandmaGasp: 13, GrandmaPraise: 14, Warning: 15, Click: 16, Fanfare: 17, Buffalo: 18, Thunder: 19, Collapse: 20, Rumble: 21, Wave: 22, Cheer: 23, Groan: 24, Hammer: 25 };
// Kemajuan: urutannya mengikuti PRProgress.h.
export const CHARACTERS = 12, WearKinds = ['Sarong', 'Hat', 'Roof'], WEAR_PER_KIND = 6;
export const WearNames = [['Wear.Sarong', 'Wear.Own', 'Wear.Sarong1', 'Wear.Sarong2', 'Wear.Sarong3', 'Wear.Sarong4', 'Wear.Sarong5'], ['Wear.Hat', 'Wear.Own', 'Wear.Hat1', 'Wear.Hat2', 'Wear.Hat3', 'Wear.Hat4', 'Wear.Hat5'], ['Wear.Roof', 'Wear.Own', 'Wear.Roof1', 'Wear.Roof2', 'Wear.Roof3', 'Wear.Roof4', 'Wear.Roof5']]; // nama jenis, lalu isinya
export const Goals = ['Goal.Stars', 'Goal.Grandma', 'Goal.Items', 'Goal.Callouts', 'Goal.Fast', 'Goal.Intact'];
export const Badges = [['Badge.FirstTrip', 'Badge.FirstTripNote'], ['Badge.GrandmaSafe', 'Badge.GrandmaSafeNote'], ['Badge.NothingFell', 'Badge.NothingFellNote'], ['Badge.Spotless', 'Badge.SpotlessNote'], ['Badge.Phoenix', 'Badge.PhoenixNote'], ['Badge.OneVoice', 'Badge.OneVoiceNote'], ['Badge.MudGym', 'Badge.MudGymNote'], ['Badge.RiverBath', 'Badge.RiverBathNote'], ['Badge.FiveStars', 'Badge.FiveStarsNote'], ['Badge.GoldMedal', 'Badge.GoldMedalNote'], ['Badge.GuardPerfect', 'Badge.GuardPerfectNote'], ['Badge.Together', 'Badge.TogetherNote'], ['Badge.Buffalo', 'Badge.BuffaloNote'], ['Badge.SevenDays', 'Badge.SevenDaysNote'], ['Badge.AllLevels', 'Badge.AllLevelsNote'], ['Badge.WellDressed', 'Badge.WellDressedNote'], ['Badge.StormRider', 'Badge.StormRiderNote'], ['Badge.SteadyHands', 'Badge.SteadyHandsNote'], ['Badge.AllRules', 'Badge.AllRulesNote'], ['Badge.FarAway', 'Badge.FarAwayNote']];
const PROGRESS = ['xp', 'coins', 'trips', 'badges', 'owned', 'levels', 'dailies', 'lastDaily', 'lastGoal', 'dailyBest', 'passed0', 'passed1', 'passed2', 'passed3', 'passed4', 'lastRule', 'bestMeters', 'bestLegs'];
const TRIP = ['mode', 'level', 'tier', 'day', 'stars', 'medal', 'score', 'seconds', 'itemsUp', 'itemFalls', 'grandmaFalls', 'collapses', 'callouts', 'integrity', 'herd', 'guard', 'slips', 'swept', 'people', 'storm', 'rule', 'legs', 'meters'];
const REWARD = ['xp', 'coins', 'levelBefore', 'levelAfter', 'badges', 'dailyFirst', 'goalMet', 'goalFirst', 'rulePassed', 'ruleFirst', 'ruleToday', 'newBest'];
// Indeks bagian kepala larik keadaan.
export const K = { Tick: 0, Phase: 1, Where: 2, Balance: 3, Event: 4, Started: 5, Side: 6, Sky: 7, Time: 8, Integrity: 9, Stability: 10, Wetness: 11, BridgeRoll: 12,
  Repair: 13, Fire: 14, Callout: 15, Boost: 16, Snag: 17, Composure: 18, GrandmaPose: 19, GuardStun: 20, GuardTarget: 21, GuardItem: 22, CartX: 23, CartSide: 24,
  Distance: 25, Tilt: 26, Pos: 27, Rot: 30, Vel: 34, MyMode: 37, NearGrip: 38, MyGrip: 39, Stamina: 40, Slip: 41, Load: 42, UpX: 43, UpY: 44, Human: 45, Herd: 46,
  Forecast: 49, Wind: 50, Wash: 51, Topple: 52, Sway: 53, Ruin: 54, Fall: 55, FallPos: 56, FallLeft: 59, Place: 60, Meters: 61, Rest: 62, Failed: 63 };
export const GRIPS = 80, GRIP_SIZE = 6, GRIP_COUNT = 10, ITEMS = 140, ITEM_SIZE = 10, PLAYERS = 220, PLAYER_SIZE = 7, BODIES = 280, BODY_SIZE = 64, BODY_COUNT = 17, MAX_PLAYERS = 8;
const STATE_SIZE = BODIES + BODY_COUNT * BODY_SIZE;

const bytes = Uint8Array.from(atob(code), (c) => c.charCodeAt(0));
const { instance } = await WebAssembly.instantiate(bytes, {}); // tanpa impor: hasilnya tidak bergantung pada browser (Web/src/math.cpp)
const wasm = instance.exports;
wasm.pr_boot();

// Memori wasm bisa tumbuh dan memutus larik lama, jadi tampilannya selalu diambil ulang.
const doubles = (at, count) => new Float64Array(wasm.memory.buffer, at, count);
// Untuk pembacaan yang terjadi ratusan kali per frame: satu tampilan yang dipakai ulang selama memorinya belum berganti.
let heap = new Float64Array(wasm.memory.buffer);
const cell = (at, i = 0) => { if (heap.buffer !== wasm.memory.buffer) heap = new Float64Array(wasm.memory.buffer); return heap[(at >> 3) + i]; };
const probed = { height: 0, type: 0, water: 0 };
const state = new Float64Array(STATE_SIZE); // salinan, supaya tetap utuh saat pembuatan suara menumbuhkan memori di tengah frame
const text = (at) => {
  if (!at) return '';
  const all = new Uint8Array(wasm.memory.buffer);
  let end = at;
  while (all[end]) end++;
  return new TextDecoder().decode(all.slice(at, end));
};
// Tulis beberapa teks berurutan, masing-masing diakhiri nol, ke penyangga di sisi wasm.
const putTexts = (...parts) => {
  const room = new Uint8Array(wasm.memory.buffer, wasm.pr_text(), 1024).fill(0);
  let at = 0;
  for (const part of parts) at += new TextEncoder().encodeInto(part, room.subarray(at, at + 400)).written + 1;
};

// Lobi bersama: aturannya di PRSim::Session.
export const SessionPhase = { Lobby: 0, Countdown: 1, InMatch: 2, Results: 3 };
export const JoinErrors = ['', 'Error.Full', 'Error.InvalidName', 'Error.InvalidToken', 'Error.MatchRunning'];
export const lobby = {
  open: () => wasm.pr_party_open(),
  join(name, token) { putTexts(name, token); return wasm.pr_party_join(); }, // slot, atau -1 - indeks JoinErrors
  drop: (slot) => wasm.pr_party_drop(slot),
  leave: (slot) => wasm.pr_party_leave(slot),
  character: (slot, value) => wasm.pr_party_character(slot, value),
  guard: (slot, wants) => wasm.pr_party_guard(slot, wants ? 1 : 0),
  go: (slot, team) => !!wasm.pr_party_go(slot, team),
  step: (dt) => !!wasm.pr_party_step(dt),
  phase: () => wasm.pr_party_phase(),
  countdown: () => wasm.pr_party_countdown(),
  finish: () => wasm.pr_party_finish(),
  reopen: () => wasm.pr_party_lobby(),
  slots() {
    const out = [];
    for (let slot = 0; slot < MAX_PLAYERS; slot++) {
      const [used, connected, character, wantsGuard, isGuard] = Array.from({ length: 5 }, (_, i) => wasm.pr_party_slot(slot, i));
      if (used) out.push({ slot, connected: !!connected, character, wantsGuard: !!wantsGuard, isGuard: !!isGuard, name: text(wasm.pr_party_name(slot)) });
    }
    return out;
  },
};

// Kemajuan pemain adalah objek biasa yang disimpan halaman; setiap perubahannya dihitung PRSimCore. Isinya bisa rusak, jadi selalu dirapikan dulu.
const ints = (at, names) => new Int32Array(wasm.memory.buffer, at, names.length);
const readNotes = (count) => { const d = doubles(wasm.pr_notes(), count * 5); return Array.from({ length: count }, (_, i) => ({ at: d[i * 5], voice: d[i * 5 + 1], pitch: d[i * 5 + 2], gain: d[i * 5 + 3], length: d[i * 5 + 4] })); };
const readInts = (at, names) => Object.fromEntries(Array.from(ints(at, names), (v, i) => [names[i], v]));
const writeInts = (at, names, from) => ints(at, names).set(names.map((name) => (Number.isFinite(from?.[name]) ? Math.min(2e9, Math.max(-2e9, from[name])) : 0)));
export const progress = {
  repair(saved, today) { writeInts(wasm.pr_progress(), PROGRESS, saved); wasm.pr_progress_repair(today); return readInts(wasm.pr_progress(), PROGRESS); },
  // Catat satu perjalanan. Mengembalikan kemajuan baru dan hadiahnya.
  collect(saved, trip, today) { progress.repair(saved, today); writeInts(wasm.pr_trip(), TRIP, trip); const gain = readInts(wasm.pr_collect(today), REWARD); return { after: readInts(wasm.pr_progress(), PROGRESS), gain }; },
  buy(saved, wear, today) { progress.repair(saved, today); return wasm.pr_buy(wear) ? readInts(wasm.pr_progress(), PROGRESS) : null; },
  owns: (saved, wear) => wasm.pr_price(wear) === 0 || (wasm.pr_price(wear) > 0 && ((saved.owned >> wear) & 1) === 1),
  price: (wear) => wasm.pr_price(wear),
  levelFor: (xp) => wasm.pr_level_for(xp),
  levelXp: (level) => wasm.pr_level_xp(level),
  unlockLevel: (character) => wasm.pr_unlock_level(character),
  daily(day) { const [level, tier, seed, goal, target] = [0, 1, 2, 3, 4].map((i) => wasm.pr_daily(day, i)); return { day, level, tier, seed, goal, target }; },
  ruleOf: (day) => wasm.pr_rule_of_day(day), routeOf: (day) => wasm.pr_route_of_day(day),
  passed: (saved, level, rule) => ((saved[`passed${level}`] >> rule) & 1) === 1, // aturan Mode Tantangan yang sudah lulus di level itu
};

const NOTHING = [];
export const core = {
  clock: 0, // detik simulasi sejak pertandingan mulai
  // level: level tetap, atau legCode untuk Tanpa Akhir. rule hanya berarti di Mode Tantangan.
  start({ seed, level = 0, mode = 0, rule = 0, sky = -1, team, human, guard, difficulty, skill = 0.8 }) { core.clock = 0; wasm.pr_start(seed, level, mode, rule, sky, team, human ? 1 : 0, guard ? 1 : 0, difficulty, skill); },
  startParty({ seed, level = 0, mode = 0, rule = 0, sky = -1, team, difficulty, skill = 0.8, slot }) { core.clock = 0; wasm.pr_party_begin(seed, level, mode, rule, sky, team, difficulty, skill, slot); },
  startGuest(slot, level = 0) { core.clock = 0; wasm.pr_guest(slot, level); },
  person: (slot, on) => wasm.pr_person(slot, on ? 1 : 0),
  remote: (slot, x, y, lift, flags) => wasm.pr_remote(slot, x, y, lift, flags),
  remoteDo: (slot, kind, value) => wasm.pr_remote_do(slot, kind, value),
  snapshot() { const at = wasm.pr_snapshot(); return btoa(String.fromCharCode(...new Uint8Array(wasm.memory.buffer, at, wasm.pr_snapshot_len()))); },
  // at = waktu halaman ini ketika input yang sedang dipakai host berlaku, atau -1.
  receive(code, at, guardItem) {
    let raw; try { raw = atob(code); } catch { return false; }
    if (raw.length > 1024) return false;
    const room = new Uint8Array(wasm.memory.buffer, wasm.pr_text(), 1024); for (let i = 0; i < raw.length; i++) room[i] = raw.charCodeAt(i);
    return !!wasm.pr_receive(raw.length, core.clock, at, guardItem);
  },
  autopilot: (on) => wasm.pr_autopilot(on ? 1 : 0),
  input: (x, y, lift, brace, interact, push, turn = 0) => wasm.pr_input(x, y, lift, turn, brace, interact, push), // turn: -1 kiri, 1 kanan
  grab: (grip) => wasm.pr_grab(grip),
  release: () => wasm.pr_release(),
  callout: () => wasm.pr_callout(),
  step() { core.clock += STEP; wasm.pr_step(core.clock); },
  // ahead = sisa waktu yang belum genap satu langkah.
  view(ahead, dt) { wasm.pr_view(core.clock + ahead, dt); const from = wasm.pr_state() >> 3; cell(0); state.set(heap.subarray(from, from + STATE_SIZE)); return state; },
  // Keadaan berisi satu tokoh saja, untuk buildFigures dengan count = 1.
  doll(which, { x, y, z, yaw, act = Act.None }, dt) { const out = new Float64Array(BODIES + BODY_SIZE); out.set(doubles(wasm.pr_doll(which, x, y, z, yaw, act, dt), BODY_SIZE), BODIES); return out; },
  state: () => state, // keadaan terakhir tanpa menghitung ulang; dipakai uji
  takeCues() {
    const count = wasm.pr_cue_count(); if (!count) return NOTHING;
    const data = doubles(wasm.pr_cues(), count * 7), out = [];
    for (let i = 0; i < count; i++) out.push({ type: data[i * 7], a: data[i * 7 + 1], b: data[i * 7 + 2], value: data[i * 7 + 3], pos: [data[i * 7 + 4], data[i * 7 + 5], data[i * 7 + 6]] });
    wasm.pr_cue_clear();
    return out;
  },
  tutorial: () => text(wasm.pr_tutorial()),
  warning: (event) => text(wasm.pr_warning(event)),
  score: () => { const [time, house, furniture, grandma, teamwork, total, stars, next, seconds] = Array.from({ length: 9 }, (_, i) => wasm.pr_score(i)); return { time, house, furniture, grandma, teamwork, total, stars, next: !!next, seconds, race: core.race() }; },
  race() { const [items, grandma, house, total, medal] = Array.from({ length: 5 }, (_, i) => wasm.pr_race(i)); return { items, grandma, house, total, medal }; },
  // Fakta perjalanan menurut pemain di slot ini, untuk progress.collect. day lebih dari 0 berarti tantangan harian.
  trip(slot, { tier, people = 1, day = 0 }) { wasm.pr_report(slot, tier, people, day); return readInts(wasm.pr_trip(), TRIP); },
  // Rekaman input Balap Waktu yang baru selesai dimainkan sendiri, untuk papan peringkat. Kosong bila tidak bisa dinilai.
  tape() { const size = wasm.pr_tape_size(), at = size && wasm.pr_tape(); return at ? new Uint8Array(wasm.memory.buffer, at, size).slice() : null; },
  // Memutar rekaman seperti server papan peringkat: 1 sampai di tujuan, 0 tidak sampai, -1 rusak. Menggantikan permainan yang sedang berjalan.
  replay(tape) { const at = wasm.pr_tape_room(tape.length); new Uint8Array(wasm.memory.buffer).set(tape, at); return wasm.pr_replay(); },
  build: BUILD, raceSeed: wasm.pr_race_seed(), tiers: [1, 2, 3].map((tier) => wasm.pr_tier(tier)), crewSkill: wasm.pr_crew_skill(),
  medals: (level) => [0, 1, 2].map((i) => wasm.pr_medal(level, i)), // batas detik emas, perak, perunggu
  // base = true: dasar sungai di bawah papan jembatan, pada cuaca kering.
  sample(x, y, base = false) { const d = doubles(wasm.pr_sample(x, y, base ? 1 : 0), 3); return { height: d[0], type: d[1], water: d[2] }; },
  // Seperti sample, tetapi hasilnya ditulis ke objek yang sama setiap kali: baca segera, jangan disimpan.
  probe(x, y) { const at = wasm.pr_sample(x, y, 0); probed.height = cell(at); probed.type = cell(at, 1); probed.water = cell(at, 2); return probed; },
  base(x, y) { const at = wasm.pr_sample(x, y, 1); probed.height = cell(at); probed.type = cell(at, 1); probed.water = cell(at, 2); return probed; }, // probe dengan base = true
  height: (x, y) => cell(wasm.pr_sample(x, y, 0)),
  floor: (x, y) => cell(wasm.pr_sample(x, y, 1)), // seperti sample(x, y, true).height
  path: (x) => wasm.pr_path(x),
  // Titian: tengahnya (rakit ikut bergeser) dan setengah lebarnya, 0 di jalan biasa.
  deck: (x) => wasm.pr_deck(x, 0), deckHalf: (x) => wasm.pr_deck(x, 1), elevation: (x) => wasm.pr_elevation(x),
  weather(i) { const [cloud, rain, fog, wind, drain, lightning] = [0, 1, 2, 3, 4, 5].map((field) => wasm.pr_weather(i, field)); return { cloud, rain, fog, wind, drain, lightning: !!lightning }; },
  // Bentuk level yang sedang dipakai. showLevel menggantinya tanpa memulai pertandingan, untuk membangun gambarnya.
  showLevel: (level) => wasm.pr_level(level),
  // Selama merancang, shape, features, obstacles, sample, path, dan sejenisnya menjawab untuk level itu, bukan yang sedang dimainkan. -1 mengakhirinya.
  draft: (level) => wasm.pr_draft(level),
  look: (level) => wasm.pr_look(level), // level yang alamnya dipakai sebuah tempat
  shape() {
    const d = doubles(wasm.pr_stages(), 21), stages = Array.from({ length: d[0] }, (_, i) => ({ from: d[3 + i * 2], kind: Sections[d[4 + i * 2]] }));
    stages.forEach((stage, i) => { stage.to = stages[i + 1]?.from ?? d[2]; });
    return { goal: d[1], length: d[2], chasm: wasm.pr_measure(0), pontoon: wasm.pr_measure(1), stages, find: (kind) => stages.find((stage) => stage.kind === kind) };
  },
  // Hiasan medan: kubangan, akar, kerbau, dan tepi undakan.
  features() {
    const all = (kind, names) => Array.from({ length: wasm.pr_feature_count(kind) }, (_, i) => { const d = doubles(wasm.pr_feature(kind, i), names.length); return Object.fromEntries(names.map((name, k) => [name, d[k]])); });
    return { puddles: all(0, ['x', 'offset', 'halfX', 'halfY']), roots: all(1, ['x']), herd: all(2, ['x', 'offset', 'aside']), steps: all(3, ['x']) };
  },
  obstacles: () => Array.from({ length: wasm.pr_obstacle_count() }, (_, i) => { const d = doubles(wasm.pr_obstacle(i), 6); return { x: d[0], y: d[1], z: d[2], radius: d[3], height: d[4], kind: d[5] }; }),
  grip: (i) => Array.from(doubles(wasm.pr_grip(i), 3)),
  post: (i) => Array.from(doubles(wasm.pr_post(i), 3)),
  sound(id, variant) { const at = wasm.pr_sound(id, variant); return new Float32Array(wasm.memory.buffer, at, wasm.pr_sound_len()).slice(); },
  ambient: (count, p) => new Float32Array(wasm.memory.buffer, wasm.pr_ambient(count, p.wind, p.rain, p.river, p.birds), count).slice(),
  // Musik: nada-nada sampai waktu until (detik lagu) menurut suasana sekarang. ending menjawab nada penutup, palette semua bunyi satu lagu.
  music: {
    restart: () => wasm.pr_music_restart(), // waktu lagu kembali ke nol
    // live = false: belum ada rumah yang digotong, misalnya di menu dan lemari; energy dipakai apa adanya.
    compose: (until, { theme, live, hurry, energy, mellow }) => readNotes(wasm.pr_music(until, theme, live ? 1 : 0, hurry ? 1 : 0, energy, mellow)),
    ending: (theme, won) => readNotes(wasm.pr_music_ending(theme, won ? 1 : 0)),
    palette: (theme) => readNotes(wasm.pr_music_palette(theme)),
    note(voice, pitch, length) { const at = wasm.pr_note(voice, pitch, length); return new Float32Array(wasm.memory.buffer, at, wasm.pr_sound_len()).slice(); },
    mix: (voice) => Array.from(doubles(wasm.pr_voice(voice), 2)), // kerasnya dan letak kiri-kanan
  },
};
