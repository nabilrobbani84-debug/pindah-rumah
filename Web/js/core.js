// Memuat PRSimCore (WebAssembly) dan memberi nama pada larik keadaannya. Susunannya mengikuti Web/src/bridge.cpp.
import code from './wasm.js';

export const STEP = 1 / 60;
export const Mode = { Free: 0, Carrying: 1, Inside: 2, Down: 3 };
export const Phase = { Preparing: 0, Carrying: 1, Broken: 2, Finished: 3 };
export const Balance = ['Balance.Resting', 'Balance.Stable', 'Balance.Unsteady', 'Balance.Critical'];
export const Sections = ['Start', 'RiceField', 'Mud', 'Bridge', 'River', 'Village', 'Goal'];
export const SectionStart = [0, 20, 60, 92, 128, 156, 196, 215];
export const Cue = { PhaseChanged: 0, SectionReached: 1, EventWarning: 2, EventStarted: 3, EventEnded: 4, HouseImpact: 5, PlayerSlipped: 6, PlayerSwept: 7,
  CalloutStarted: 8, CalloutSuccess: 9, CalloutFailed: 10, CheckpointReset: 11, SnagReleased: 12, Interior: 13 };
export const Inside = { ItemBump: 0, ItemFell: 1, ItemRecovered: 2, FireStarted: 3, FireOut: 4, GrandmaMood: 5, GrandmaFell: 6, GrandmaRescued: 7, GrandmaFainted: 8, GrandmaPraise: 9, GuardStunned: 10 };
export const Event = { None: 0, Chicken: 1, Ducks: 2, SuddenRain: 3, BridgeSway: 4, PostSnag: 5, RoadBlock: 6, Gust: 7 };
export const Items = ['Cabinet', 'Stove', 'Table', 'ChairA', 'ChairB', 'Utensils', 'Jar', 'Photo'];
export const Sound = { StepDirt: 0, StepMud: 1, StepWood: 2, StepWater: 3, WoodCreak: 4, BambooRub: 5, HouseImpact: 6, FurnitureThud: 7, Clatter: 8, Splash: 9,
  Chicken: 10, Duck: 11, Shout: 12, GrandmaGasp: 13, GrandmaPraise: 14, Warning: 15, Click: 16, Fanfare: 17 };
// Indeks bagian kepala larik keadaan.
export const K = { Tick: 0, Phase: 1, Where: 2, Balance: 3, Event: 4, Started: 5, Side: 6, Sky: 7, Time: 8, Integrity: 9, Stability: 10, Wetness: 11, BridgeRoll: 12,
  Repair: 13, Fire: 14, Callout: 15, Boost: 16, Snag: 17, Composure: 18, GrandmaPose: 19, GuardStun: 20, GuardTarget: 21, GuardItem: 22, CartX: 23, CartSide: 24,
  Distance: 25, Tilt: 26, Pos: 27, Rot: 30, Vel: 34, MyMode: 37, NearGrip: 38, MyGrip: 39, Stamina: 40, Slip: 41, Load: 42, UpX: 43, UpY: 44, Human: 45 };
export const GRIPS = 50, GRIP_SIZE = 6, GRIP_COUNT = 10, ITEMS = 110, ITEM_SIZE = 10, PLAYERS = 190, PLAYER_SIZE = 7, BODIES = 250, BODY_SIZE = 56, BODY_COUNT = 17, MAX_PLAYERS = 8;
const STATE_SIZE = BODIES + BODY_COUNT * BODY_SIZE;

const bytes = Uint8Array.from(atob(code), (c) => c.charCodeAt(0));
const { instance } = await WebAssembly.instantiate(bytes, { env: Object.fromEntries(['exp', 'sin', 'cos', 'tan', 'atan', 'atan2', 'acos', 'asin', 'pow', 'log', 'tanh']
  .map((name) => [name, Math[name]]).concat([['fmod', (a, b) => a % b]])) });
const wasm = instance.exports;
wasm.pr_boot();

// Memori wasm bisa tumbuh dan memutus larik lama, jadi tampilannya selalu diambil ulang.
const doubles = (at, count) => new Float64Array(wasm.memory.buffer, at, count);
const state = new Float64Array(STATE_SIZE); // salinan, supaya tetap utuh saat pembuatan suara menumbuhkan memori di tengah frame
const text = (at) => {
  if (!at) return '';
  const all = new Uint8Array(wasm.memory.buffer);
  let end = at;
  while (all[end]) end++;
  return String.fromCharCode(...all.subarray(at, end));
};

export const core = {
  clock: 0, // detik simulasi sejak pertandingan mulai
  start({ seed, team, human, guard, difficulty, skill = 0.8 }) { core.clock = 0; wasm.pr_start(seed, team, human ? 1 : 0, guard ? 1 : 0, difficulty, skill); },
  autopilot: (on) => wasm.pr_autopilot(on ? 1 : 0),
  input: (x, y, lift, brace, interact, push) => wasm.pr_input(x, y, lift, brace, interact, push),
  grab: (grip) => wasm.pr_grab(grip),
  release: () => wasm.pr_release(),
  callout: () => wasm.pr_callout(),
  step() { core.clock += STEP; wasm.pr_step(core.clock); },
  // ahead = sisa waktu yang belum genap satu langkah.
  view(ahead, dt) { wasm.pr_view(core.clock + ahead, dt); state.set(doubles(wasm.pr_state(), STATE_SIZE)); return state; },
  state: () => state, // keadaan terakhir tanpa menghitung ulang; dipakai uji
  takeCues() {
    const count = wasm.pr_cue_count(), data = doubles(wasm.pr_cues(), count * 7), out = [];
    for (let i = 0; i < count; i++) out.push({ type: data[i * 7], a: data[i * 7 + 1], b: data[i * 7 + 2], value: data[i * 7 + 3], pos: [data[i * 7 + 4], data[i * 7 + 5], data[i * 7 + 6]] });
    wasm.pr_cue_clear();
    return out;
  },
  tutorial: () => text(wasm.pr_tutorial()),
  warning: (event) => text(wasm.pr_warning(event)),
  score: () => { const [time, house, furniture, grandma, teamwork, total, stars, next, seconds] = Array.from({ length: 9 }, (_, i) => wasm.pr_score(i)); return { time, house, furniture, grandma, teamwork, total, stars, next: !!next, seconds }; },
  // base = true: dasar sungai di bawah papan jembatan, pada cuaca kering.
  sample(x, y, base = false) { const d = doubles(wasm.pr_sample(x, y, base ? 1 : 0), 3); return { height: d[0], type: d[1], water: d[2] }; },
  height: (x, y) => doubles(wasm.pr_sample(x, y, 0), 1)[0],
  path: (x) => wasm.pr_path(x),
  obstacles: () => Array.from({ length: wasm.pr_obstacle_count() }, (_, i) => { const d = doubles(wasm.pr_obstacle(i), 6); return { x: d[0], y: d[1], z: d[2], radius: d[3], height: d[4], kind: d[5] }; }),
  grip: (i) => Array.from(doubles(wasm.pr_grip(i), 3)),
  post: (i) => Array.from(doubles(wasm.pr_post(i), 3)),
  sound(id, variant) { const at = wasm.pr_sound(id, variant); return new Float32Array(wasm.memory.buffer, at, wasm.pr_sound_len()).slice(); },
  ambient: (count, p) => new Float32Array(wasm.memory.buffer, wasm.pr_ambient(count, p.wind, p.rain, p.river, p.birds, p.music, p.tension), count).slice(),
};
