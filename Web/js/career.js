// Layar kemajuan: tingkat dan koin di menu, lemari, daftar pencapaian, dan hadiah di layar hasil.
// Aturannya di PRProgress; di sini hanya ditampilkan dan disimpan.
import { progress, DAILY, Rules, Badges, Goals, Levels, WearKinds, WearNames, WEAR_PER_KIND, CHARACTERS } from './core.js';
import { today } from './prefs.js';

const HAT = 1, ROOF = 2;
// Satu gambar garis per pencapaian, menurut urutan Badges.
const ICONS = [
  'M3 11 12 4l9 7M6 10v9h12v-9M10 19v-5h4v5', 'M12 20S4 14.5 4 9a4 4 0 0 1 8-1.5A4 4 0 0 1 20 9c0 5.5-8 11-8 11Z', 'M9 3h6M10 3v4c-3 2-4 4-4 7 0 4 2 7 6 7s6-3 6-7c0-3-1-5-4-7V3', 'm12 3 2 7 7 2-7 2-2 7-2-7-7-2 7-2Z',
  'M3 20h18M5 8l4 6 3-4 3 4 4-10M15 4h4v4', 'M4 10v4h3l8 5V5l-8 5ZM18 9a4 4 0 0 1 0 6', 'M12 3s5 6 5 10a5 5 0 0 1-10 0c0-4 5-10 5-10ZM4 21h16', 'M3 9c3-3 6 3 9 0s6 3 9 0M3 15c3-3 6 3 9 0s6 3 9 0',
  'm12 3 2.7 5.8 6.3.7-4.7 4.3 1.3 6.2L12 17l-5.6 3 1.3-6.2L3 9.5l6.3-.7Z', 'm8 3 4 6 4-6M12 21a6 6 0 1 0 0-12 6 6 0 0 0 0 12ZM12 13v4', 'm12 3 8 3v6c0 5-4 8-8 9-4-1-8-4-8-9V6ZM9 12l2 2 4-4', 'M8 11a3 3 0 1 0 0-6 3 3 0 0 0 0 6ZM16 11a3 3 0 1 0 0-6 3 3 0 0 0 0 6ZM2 20c0-4 2-6 6-6s6 2 6 6M16 14c4 0 6 2 6 6',
  'M3 5c0 5 3 6 6 6h6c3 0 6-1 6-6M8 11c0 6 1 9 4 9s4-3 4-9M10 17h4', 'M4 6h16v14H4ZM4 10h16M8 3v4M16 3v4M8.5 15l2.5 2.5 4.5-4.5', 'M7 21c0-4 9-5 9-9s-7-3-7-7M6 21h12M9 5V3', 'M8 4 3 8l3 4 2-1v9h8v-9l2 1 3-4-5-4c-1 2-7 2-8 0Z',
  'M7 14a4 4 0 0 1 .4-8A5.2 5.2 0 0 1 17.4 7 3.6 3.6 0 0 1 17 14M13 10l-3 5h4l-3 6', 'M3 8h18v8H3ZM9 8v8M15 8v8M11 12h2',
  'M6 3h12v18H6ZM9 8l1.5 1.5L13 7M9 13.5l1.5 1.5 2.5-2.5M15 8.5h1M15 14h1', 'M3 20c5 0 3-6 8-6s3-6 8-6M19 3v5h-5M4 6l3-3 3 3M5 6v4h4V6',
];
const icon = (i) => { const box = document.createElement('i'); box.className = 'badge-icon'; box.innerHTML = `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${ICONS[i]}"/></svg>`; return box; };
const make = (tag, text = '', className = '') => { const e = document.createElement(tag); e.textContent = text; if (className) e.className = className; return e; };
const count = (bits) => { let n = 0; for (let b = bits; b; b &= b - 1) n++; return n; };

// ctx: $, t, prefs, save, stored, studio, sound, amount (angka menurut bahasa), clock (menit dan detik), radio, changed (penampilan berubah)
export function makeCareer(ctx) {
  const { $, t, prefs, studio, sound, amount, clock, radio } = ctx;
  let trying = null, focus = 0, cheerUntil = 0; // trying = barang yang sedang dicoba tetapi belum dibeli
  const outfit = () => prefs.wear.map((item, kind) => (trying?.kind === kind ? trying.item : item));
  const nameOf = (kind, item) => t(WearNames[kind][1 + item]);
  const span = (xp) => { const level = progress.levelFor(xp), from = progress.levelXp(level), to = progress.levelXp(level + 1); return { level, part: (xp - from) / (to - from), left: to - xp }; };

  function header() {
    const mine = prefs.progress, { level, part, left } = span(mine.xp);
    $('me-level').textContent = t('Progress.Level', level); $('me-next').textContent = t('Progress.Next', amount(left), level + 1); $('me-bar').firstElementChild.style.width = `${part * 100}%`;
    for (const id of ['me-coins', 'wear-coins']) $(id).textContent = t('Progress.Coins', amount(mine.coins));
    $('me-lost').hidden = ctx.stored();
    $('badges-count').textContent = t('Badge.Count', count(mine.badges), Badges.length);
    $('badge-list').replaceChildren(...Badges.map(([name, note], i) => { const row = make('li', '', (mine.badges >> i) & 1 ? 'on' : ''), box = make('div'); box.append(make('b', t(name)), make('span', t(note))); row.append(icon(i), box); return row; }));
  }

  // Sasaran harian dalam kalimat, misalnya "Nenek tidak jatuh".
  const goalText = ({ goal, target }) => t(Goals[goal], Goals[goal] === 'Goal.Fast' ? clock(target) : target);
  function dailyNote() {
    const mine = prefs.progress, day = today(), daily = progress.daily(day);
    const done = mine.lastDaily === day ? t(mine.lastGoal === day ? 'Mode.DailyWon' : 'Mode.DailyDone', amount(mine.dailyBest)) : '';
    return [t('Mode.DailyNote', t(`Level.${Levels[daily.level]}`), goalText(daily)), done].filter(Boolean);
  }

  // ---- Lemari
  function buildWardrobe() {
    header();
    $('wear-kinds').replaceChildren(...WearKinds.map((kind, k) => {
      const box = document.createElement('fieldset'), options = make('div', '', 'options three'), now = outfit()[k];
      options.append(...Array.from({ length: WEAR_PER_KIND }, (_, item) => {
        const wear = k * WEAR_PER_KIND + item, owned = progress.owns(prefs.progress, wear), state = make('small', owned ? (prefs.wear[k] === item ? t('Wear.Worn') : item ? t('Wear.Owned') : '\u00a0') : amount(progress.price(wear)), owned ? '' : 'price');
        const option = radio(`wear${k}`, item, [studio.picture(kind, prefs.character, item), make('span', nameOf(k, item)), state], item === now); option.classList.add('pictured'); return option;
      }));
      box.append(make('legend', t(WearNames[k][0])), options); return box;
    }));
    showBuy();
  }
  function showBuy() {
    $('buy').hidden = !trying; if (!trying) return;
    const price = progress.price(trying.kind * WEAR_PER_KIND + trying.item), short = price - prefs.progress.coins, name = nameOf(trying.kind, trying.item);
    $('buy').disabled = short > 0; $('buy').textContent = short > 0 ? t('Wear.Short', name, amount(short)) : t('Wear.Buy', name, amount(price));
  }
  function refocus(kind, item) { $('wardrobe').querySelector(`input[name=wear${kind}][value="${item}"]`)?.focus({ preventScroll: true }); }
  $('wear-kinds').addEventListener('change', (event) => {
    const kind = Number(event.target.name.slice(4)), item = Number(event.target.value); focus = kind; sound.click();
    if (progress.owns(prefs.progress, kind * WEAR_PER_KIND + item)) { trying = null; prefs.wear[kind] = item; ctx.save(); } else trying = { kind, item };
    buildWardrobe(); refocus(kind, item); ctx.changed(outfit());
  });
  $('buy').addEventListener('click', () => {
    if (!trying) return;
    const { kind, item } = trying, after = progress.buy(prefs.progress, kind * WEAR_PER_KIND + item, today()); if (!after) return;
    prefs.progress = after; prefs.wear[kind] = item; trying = null; cheerUntil = performance.now() + 1800; ctx.save(); sound.bought();
    buildWardrobe(); refocus(kind, item); ctx.changed(outfit());
  });

  // ---- Hadiah
  function reward(trip, match) {
    const before = prefs.progress, { after, gain } = progress.collect(before, trip, today()), old = span(before.xp), now = span(after.xp), lines = [];
    prefs.progress = after; ctx.save();
    const line = (text, kind, i = -1) => { const row = make('li', '', kind); if (i >= 0) row.append(icon(i)); row.append(make('span', text)); lines.push(row); };
    if (match.mode === DAILY) { if (gain.dailyFirst) line(t('Results.DailyDone'), 'good'); line(t(gain.goalMet ? 'Results.GoalMet' : 'Results.GoalMissed', goalText(progress.daily(match.day))), gain.goalMet ? 'good' : ''); }
    if (gain.ruleToday) line(t('Results.RuleToday'), 'good'); if (gain.ruleFirst) line(t('Results.RuleFirst', t(Rules[match.rule][0])), 'good');
    if (gain.levelAfter > gain.levelBefore) line(t('Results.LevelUp', gain.levelAfter), 'good');
    for (let i = 0; i < CHARACTERS; i++) { const at = progress.unlockLevel(i); if (at > gain.levelBefore && at <= gain.levelAfter) line(t('Results.NewCharacter', t(`Character.${i}`)), 'good'); }
    Badges.forEach(([name], i) => { if ((gain.badges >> i) & 1) line(t('Results.NewBadge', t(name)), 'good', i); });
    $('won-xp').textContent = t('Progress.Xp', amount(gain.xp)); $('won-coins').textContent = t('Progress.CoinsWon', amount(gain.coins)); $('won-level').textContent = t('Progress.Level', now.level);
    const bar = $('won-bar').firstElementChild; bar.style.transition = 'none'; bar.style.width = `${(now.level > old.level ? 0 : old.part) * 100}%`; void bar.offsetWidth; bar.style.transition = ''; bar.style.width = `${now.part * 100}%`;
    $('won-list').replaceChildren(...lines); $('won-list').hidden = !lines.length;
    if (gain.levelAfter > gain.levelBefore || gain.badges) sound.bought();
    return gain;
  }

  return {
    header, reward, dailyNote, goalText, outfit, buildWardrobe,
    enter() { trying = null; focus = 0; buildWardrobe(); },
    leave() { trying = null; },
    get cheering() { return performance.now() < cheerUntil; },
    // Yang sedang dilihat kamera: tinggi titik pandang di badan peraga dan jaraknya, atau rumah untuk atap.
    get view() { return focus === ROOF ? { roof: true, height: 0.7, distance: 10.5 } : focus === HAT ? { height: 1.42, distance: 2.7 } : { height: 1.0, distance: 3.9 }; },
  };
}
