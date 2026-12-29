// Numbers and texts: every table of v6 that is plain data, as JSON. Functions stay behind; they are written in C++.
import { save } from './page.mjs';

const FILES = { // file: { name here: name in v6 }
  'config.json': { tuning: 'CFG', difficulties: 'DIFFS', chapters: 'CHAPTERS', campaign: 'CAMPAIGN', aims: 'EXP_AIMS', spread: 'SPREAD', catScale: 'CATSCALE' },
  'enemies.json': { types: 'ET', groups: 'GROUPS', looks: 'SCI_LOOK', skinTones: 'SKINS_TONE', hair: 'HAIR_COL', hello: 'PHYS_HELLO', click: 'PHYS_CLICK', bye: 'PHYS_BYE', assistHello: 'ASSIST_HELLO', assistBye: 'ASSIST_BYE', elites: 'ELITE_IDS', holes: 'HOLE_CLASS' },
  'bosses.json': { bosses: 'BOSS_DEFS', attacks: 'ATK_NAMES' },
  'laws.json': { laws: 'LAWS', clash: 'LAW_CLASH', glyphs: 'LAW_GLYPH', order: 'LAW_ORDER', weather: 'EVENTS', weatherGlyphs: 'EVENT_GLYPH' },
  'meta.json': { upgrades: 'UPGRADES', schools: 'SCHOOLS', specs: 'SPECS', perks: 'PERKS', papers: 'ACH', modBase: 'MOD_BASE', lifeKeys: 'LIFE_KEYS', rooms: 'ROOM_KINDS', reviews: 'REVIEWS', traits: 'TRAITS', setups: 'SETUP_NAME', variants: 'VARIANT_NAME' },
  'looks/cabinet.json': { cats: 'CAT_SKINS', trails: 'TRAILS', palettes: 'PALETTES', paletteGroups: 'PAL_GROUPS', cursors: 'CURSORS', themes: 'THEMES', icons: 'ICON_PATHS' },
  'text/notes.json': { notes: 'NOTES', sources: 'NOTE_SRC', footTag: 'FOOT_TAG', footKind: 'FOOT_KIND', sections: 'NB_SECTIONS', volumes: 'NB_VOLS', matter: 'MATTER_IDS' },
  'text/words.json': { catFirst: 'CAT_FIRST', catTitle: 'CAT_TITLE', catSurname: 'CAT_SUR', catSuffix: 'CAT_SUF', causeShort: 'CAUSE_SHORT', causeText: 'CAUSE_TEXT', fates: 'FATES', tips: 'TIPS', pickups: 'PICKUP_INFO', pickupGlyph: 'PICKUP_GLYPH', guideTabs: 'GUIDE_TABS', guideEnemies: 'GUIDE_ENEMIES', refs: 'REFS', credits: 'CREDITS', soundCredits: 'SOUND_CREDITS', months: 'MON', actions: 'ACTION_NAMES', padButtons: 'PAD_NAMES' },
  'text/settings.json': { tabs: 'SETTINGS_UI', pages: 'SET_PAGE', controls: 'CONTROL_ROWS', defaults: 'Settings', binds: 'BINDS_DEFAULT', pad: 'PAD_DEFAULT' },
};
export async function tables(p) {
  const { out, fns } = await p.evaluate(files => {
    const fns = []; const plain = (o, at, d) => {
      if (typeof o === 'function') { fns.push(at); return undefined; }
      if (typeof o === 'number') return Number.isFinite(o) ? +o.toPrecision(10) : String(o);
      if (o === null || typeof o !== 'object') return o; if (o instanceof Node || d > 9) return undefined;
      if (Array.isArray(o)) return o.map((v, i) => plain(v, at + '[]', d + 1) ?? null);
      const r = {}; for (const k in o) { const v = plain(o[k], at + '.' + k, d + 1); if (v !== undefined) r[k] = v; } return r; };
    const out = {}; for (const [f, t] of Object.entries(files)) { out[f] = {}; for (const [k, n] of Object.entries(t)) out[f][k] = plain((0, eval)(n), n, 0); } return { out, fns };
  }, FILES);
  // one line per entry: small enough, and still nice to read and change
  const text = o => '{\n' + Object.entries(o).map(([k, v]) => ` ${JSON.stringify(k)}: ` + (v && typeof v === 'object' ? (Array.isArray(v) ? (v.some(x => x && typeof x === 'object') ? '[\n' + v.map(x => '  ' + JSON.stringify(x)).join(',\n') + '\n ]' : JSON.stringify(v)) : '{\n' + Object.entries(v).map(([a, b]) => `  ${JSON.stringify(a)}: ${JSON.stringify(b)}`).join(',\n') + '\n }') : JSON.stringify(v))).join(',\n') + '\n}\n';
  // the settings: a program has two more than a page, and a browser's own vibration one less
  const T = out['text/settings.json'], display = T.tabs.find(t => t[0] === 'Display')[1]; T.colourBlind = await p.evaluate(() => SETTINGS_UI.flatMap(t => Array.isArray(t[1]) ? t[1] : []).find(r => r[1] === 'cb')[4].opts());
  display.splice(display.indexOf('Speed'), 0, 'Window', ['tog', 'fullscreen', 'Full screen', 'F11 and Alt + Enter switch it too.', { says: ['The game fills the screen.', 'The game runs in a window.'] }]);
  display.splice(display.findIndex(r => r[1] === 'fps'), 0, ['tog', 'vsync', 'Wait for the screen', null, { says: ['Draws as often as your screen can show it. Smooth, and light on your PC.', 'Draws as many pictures as it can. The picture may tear.'] }]);
  display.splice(display.findIndex(r => r[1] === 'fps') + 1, 0, ['btn', 'btnSpeed', 'Speed report', 'How fast the last seconds were and on what PC, as text. Useful when something stutters. F3 shows it as a graph.', { text: 'Copy' }]);
  T.controls.buzz = T.controls.buzz.filter(r => r[1] !== 'uiHaptics'); T.controls.buzz.find(r => r[1] === 'vibAmt')[3] = null;
  out['text/words.json'].credits.splice(2, 0, ['Engine', 'Carbon Lattice']);
  for (const [f, t] of Object.entries(out)) save(f, text(t));
  return fns;
}
