// Do Cloud Edition and Tachyon Edition still play by the same numbers? Reads every table of this version (enemies and what they weigh,
// bosses, laws, waves, prices …), the numbers that stand in the middle of the code (how long a boss is weak, how gravity works) and the two
// texts both share, and compares them with the newest Tachyon Edition in this repository. Every difference is a line, and makes it fail.
//   node test/editions.mjs                  against the newest version
//   node test/editions.mjs v2.2             against that one
import fs from 'node:fs'; import path from 'node:path'; import { createRequire } from 'node:module';
const { chromium } = createRequire(import.meta.url)('playwright');
const root = path.resolve(import.meta.dirname, '..'), editions = path.resolve(root, '../../SBH_TachyonEdition/versions');
const newest = fs.readdirSync(editions).filter(f => /^v[\d.]+$/.test(f) && fs.existsSync(path.join(editions, f, 'data/enemies.json'))).sort((a, b) => a.slice(1).localeCompare(b.slice(1), 'en', { numeric: true })).pop();
const version = process.argv[2] || newest, tachyon = path.join(editions, version), read = f => fs.readFileSync(f, 'utf8');
const files = (dir, ends) => fs.readdirSync(dir, { recursive: true }).filter(f => ends.test(f)).map(f => path.join(dir, f)).sort((a, b) => path.basename(a) < path.basename(b) ? -1 : 1);

let compared = 0; const wrong = []; const show = v => v === undefined ? 'nothing' : (JSON.stringify(v) ?? String(v)).slice(0, 110);
const differ = (at, a, b) => wrong.push(`${at}: Cloud ${show(a)}, Tachyon ${show(b)}`);
const match = (at, a, b) => {
  if (OWN.has(at)) return;
  if (a && b && typeof a === 'object' && typeof b === 'object') { for (const k of new Set([...Object.keys(a), ...Object.keys(b)])) match(at + '.' + k, a[k], b[k]); return; }
  compared++; if (a !== b) differ(at, a, b);
};

// ---- the tables. Tachyon keeps them as files; here they are asked for in a page made from the source. The names are those of tools/export/tables.mjs there
const TABLES = {
  'config.json': { tuning: 'CFG', difficulties: 'DIFFS', chapters: 'CHAPTERS', campaign: 'CAMPAIGN', aims: 'EXP_AIMS', spread: 'SPREAD', catScale: 'CATSCALE' },
  'enemies.json': { types: 'ET', groups: 'GROUPS', elites: 'ELITE_IDS', holes: 'HOLE_CLASS' },
  'bosses.json': { bosses: 'BOSS_DEFS', attacks: 'ATK_NAMES' },
  'laws.json': { laws: 'LAWS', clash: 'LAW_CLASH', order: 'LAW_ORDER', weather: 'EVENTS' },
  'meta.json': { upgrades: 'UPGRADES', schools: 'SCHOOLS', specs: 'SPECS', perks: 'PERKS', papers: 'ACH', modBase: 'MOD_BASE', lifeKeys: 'LIFE_KEYS', rooms: 'ROOM_KINDS', reviews: 'REVIEWS', traits: 'TRAITS', setups: 'SETUP_NAME', variants: 'VARIANT_NAME' },
};
// these stand in Tachyon's code instead of its tables; the list below compares them
const OWN = new Set(['bosses.bosses.laplace.hands', 'bosses.bosses.threebody.GM', 'laws.laws.wormhole.SAFE', 'laws.laws.wormhole.AGAIN', 'lab.about']);
const shared = f => JSON.parse(read(path.join(root, 'src/data', f)));
let html = read(path.join(root, 'src/template.html')), code = `const SOUND_CREDITS = [], CLIPS = {}, ORCH = ${read(path.join(root, 'orchestra/orchestra.json'))}, PAPER = ${JSON.stringify(shared('paper.json'))}, LAB_IDS = ${JSON.stringify(shared('lab.json'))};\n`;
for (const f of files(path.join(root, 'src/js'), /\.js$/)) code += read(f) + '\n';
html = html.split('{{SCRIPT}}').join(code).replace(/\{\{[A-Z_]+\}\}/g, '');
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage(), errors = []; p.on('pageerror', e => /atob/.test(e.message) || errors.push(e.message)); // atob: the sounds are left out
await p.route('http://cloud/', r => r.fulfill({ contentType: 'text/html', body: '<!doctype html><meta charset="utf-8"><body>' + html })); await p.goto('http://cloud/');
const cloud = await p.evaluate(tables => {
  const plain = o => { // what a file can hold: functions stay out, and with them whatever held nothing else
    if (typeof o === 'function' || o === undefined) return undefined; if (typeof o === 'number') return Number.isFinite(o) ? +o.toPrecision(10) : String(o); if (o === null || typeof o !== 'object') return o; if (o instanceof Node) return undefined;
    if (Array.isArray(o)) return o.map(v => plain(v) ?? null);
    const r = {}; for (const k in o) { const v = plain(o[k]); if (v !== undefined) r[k] = v; } return Object.keys(r).length || !Object.keys(o).length ? r : undefined; };
  return Object.fromEntries(Object.entries(tables).map(([f, t]) => [f, Object.fromEntries(Object.entries(t).map(([k, name]) => [k, plain((0, eval)(name))]))]));
}, TABLES).finally(() => b.close());
const tidy = o => { if (!o || typeof o !== 'object' || Array.isArray(o)) return o; const r = {}; for (const k in o) { const v = tidy(o[k]); if (v && typeof v === 'object' && !Array.isArray(v) && !Object.keys(v).length) continue; r[k] = v; } return r; }; // an object with nothing in it was one of functions only
for (const [f, t] of Object.entries(TABLES)) { const theirs = JSON.parse(read(path.join(tachyon, 'data', f))); for (const k of Object.keys(t)) match(f.slice(0, -5) + '.' + k, tidy(cloud[f][k]), tidy(theirs[k])); }

// ---- the texts both editions share. A lab code says "law 7", so the lists have to be in the same order
for (const f of ['paper.json', 'lab.json']) match(f.slice(0, -5), shared(f), JSON.parse(read(path.join(tachyon, 'data/text', f))));

// ---- numbers inside the code: what it is, where Cloud has it, where Tachyon has it. The brackets are the number; with several, all of them in that order.
// A line that finds nothing fails too: then the code has changed, and the line has to be put right
const HERE = Object.fromEntries(files(path.join(root, 'src/js'), /\.js$/).map(f => [path.basename(f), read(f)])), THERE = Object.fromEntries(files(path.join(tachyon, 'src'), /\.(cpp|h)$/).map(f => [path.relative(path.join(tachyon, 'src'), f), read(f)]));
const N = String.raw`(-?[\d.]+(?:e\d+)?f?)`, re = s => new RegExp(s.replaceAll('#', N));
const value = s => parseFloat(s), find = (all, [file, what]) => { const m = all[file] && re(what).exec(all[file]); return m ? m.slice(1).map(value) : undefined; };
const mass = (name, js, cpp = `\\b${name} = #`) => ['mass rules, ' + name, ['07a_mass.js', js], ['space/mass.cpp', cpp]], massH = (name, js, cpp = `\\b${name} = #`) => ['mass rules, ' + name, ['07a_mass.js', js], ['space/mass.h', cpp]];
const hole = (name, n = '#', c = n) => ['mergers, ' + name, ['07b_holes.js', `\\b${name}: ${n}`], [/WIDEST|NEAR|TOUCH/.test(name) ? 'space/inspiral.h' : 'space/inspiral.cpp', `\\b${name}(?:\\[\\])? = ${c}`]];
const CODE = [
  // how long each boss is weak, and what opens it
  ['Observer dazzled after a blink', ['09_bosses.js', String.raw`blink: \{[^\n]*b\.dazzle = #`], ['game/bosses/observer.cpp', String.raw`called = false; dazzle = #`]],
  ['Observer dazzled after a stare', ['09_bosses.js', String.raw`stare: \{[^\n]*b\.dazzle = #`], ['game/bosses/observer.cpp', String.raw`s\.end = \[this\] \{ dazzle = #`]],
  ['Observer crying from', ['09_bosses.js', String.raw`'tears' && b\.at > #`], ['game/bosses/observer.cpp', String.raw`doing\("tears"\) && at > #`]],
  ['Laplace confused', ['09_bosses.js', String.raw`Player\.near\(p\.x, p\.y, #\)[^\n]*b\.confused = #; FX`], ['game/bosses/laplace.cpp', String.raw`confused <= 0 && player\.near\(g\.x, g\.y, #\)\.empty\(\)\) \{ confused = #`]],
  ['Laplace’s clock hands', ['09_bosses.js', String.raw`hands: \[\[#, #, #\], \[#, #, #\], \[#, #, #\]\]`], ['game/bosses/laplace.cpp', String.raw`HANDS\[\] = \{\{#, #, #\}, \{#, #, #\}, \{#, #, #\}\}`]],
  ['Celestial Die stunned', ['09_bosses.js', String.raw`b\.stun = #;`], ['game/bosses/die.cpp', String.raw`[^ ] *stun = #;(?![^\n]*double)`]],
  ['Celestial Die weak after landing', ['09_bosses.js', String.raw`b\.at < # \* Game\.tele\(true\)\) && 'LANDED'`], ['game/bosses/die.cpp', String.raw`at < # \* tele\(\)\) \? "LANDED"`]],
  ['Maxwell’s memory', ['09b_bosses.js', String.raw`MEMORY = #`], ['game/bosses/maxwell.cpp', String.raw`MEMORY = #`]],
  ['Maxwell erasing', ['09b_bosses.js', String.raw`erase: ([1-9][\d.]*)`], ['game/bosses/maxwell.cpp', String.raw`\berase = ([1-9][\d.]*)`]],
  ['Three-Body gravity', ['09b_bosses.js', String.raw`\bGM: #`], ['game/bosses/threebody.cpp', String.raw`\bGM = #`]],
  ...['CORE', 'EIGHT', 'LINE', 'THROWN', 'PASS'].map(n => ['Three-Body, ' + n, ['09b_bosses.js', `\\b${n}: #`], ['game/bosses/threebody.cpp', `\\b${n} = #`]]),
  ['Oscillator’s turning point', ['09c_bosses.js', String.raw`Math\.abs\(Math\.cos\(b\.ph\)\) > # && 'TURNING`], ['game/bosses/oscillator.cpp', String.raw`std::abs\(std::cos\(ph\)\) > #`]],
  ['Cyclotron quenched', ['09c_bosses.js', String.raw`b\.quench = #;`], ['game/bosses/cyclotron.cpp', String.raw`wanted = -wanted; quench = #`]],
  ['Apparatus counter dead', ['09c_bosses.js', String.raw`b\.deadT = #;`], ['game/bosses/apparatus.cpp', String.raw`\(spike -= dt\) <= 0\) \{ dead = #`]],
  ['Apparatus behind its friend', ['09d_bosses.js', String.raw`armourMul = b => \(b\.friend && !b\.friend\.dead \? # : #\)`], ['game/bosses/apparatus.cpp', String.raw`armour\(\) override \{ return guarded\(\) \? # : #`]],
  ['Local Realist violated', ['09d_bosses.js', String.raw`b\.violT = #;`], ['game/bosses/bell.cpp', String.raw`VIOLATED = #`]],
  // knock-back
  ['a fold’s push', ['12_game.js', String.raw`e\.vx \+= dx / \(d \|\| 1\) \* # / `], ['game/fight.cpp', String.raw`if \(!e\.boss\) \{ e\.vx \+= dx / d \* # / `]],
  ['the push of a touch', ['12_game.js', String.raw`e\.vx \+= dx / d \* # / `], ['game/fight.cpp', String.raw`d = 1; e\.vx \+= dx / d \* # / `]],
  // weight
  mass('PULL', String.raw`PULL: \[#, #\]`, String.raw`PULL = #, PULL_POW = #`), mass('CATS', String.raw`CATS: \[#, #, #\]`, String.raw`CATS = #, CATS_POW = #, CATS_TOP = #`),
  mass('HOLDS', String.raw`HOLDS: \[#, #, #\]`, String.raw`HOLDS = #, HOLDS_AT = #, HOLDS_POW = #`), mass('EACH', 'EACH: #'), mass('DEEP', 'DEEP: #, GLOW: #', 'DEEP = #, GLOW = #'), mass('BENDS', 'BENDS: #, CROWD: #', 'BENDS = #, CROWD = #'), mass('TUG', String.raw`TUG: \[#, #\]`, String.raw`TUG\[\] = \{#, #\}`), mass('TURN', 'TURN: #, NEAR: #', 'TURN = #, NEAR = #'),
  mass('far', String.raw`far: m => # \*`, String.raw`far\(double m\) \{ return # \*`), massH('KG', 'KG: #'), massH('HIGGS', 'HIGGS: #'), massH('MEAL', 'MEAL: #'), massH('LIGHT', 'LIGHT: #'), massH('BITE', 'BITE: #, LOOSE: #', 'BITE = #, LOOSE = #'), massH('HELD', String.raw`HELD: \[#, #, #, #\]`, String.raw`HELD_PULL = #, HELD_DASH = #;[^\n]*\n[^\n]*return # \+ holeR / #`),
  // black holes and light
  ...['WIDEST', 'NEAR', 'TOUCH', 'GAS', 'RAM', 'LOSS', 'TOP', 'PLUNGE', 'RIPPLE'].map(n => hole(n)), hole('AHEAD', '#, SOFT: #', '#, SOFT = #'), hole('LAG', String.raw`\[#, #\]`, String.raw`\{#, #\}`),
  ...['C', 'WAVE'].map(n => ['gravity, ' + n, ['07c_gravity.js', `\\b${n}: #`], ['space/gravity.h', `\\b${n} = #`]]), ['gravity, LATE', ['07c_gravity.js', String.raw`\bLATE: #`], ['space/gravity.cpp', String.raw`\bLATE = #`]],
  ['wormhole, safe after coming out', ['10_laws.js', String.raw`\bSAFE: #`], ['space/bullets.h', String.raw`\bFAINT = #`]], ['wormhole, until the next trip', ['10_laws.js', String.raw`\bAGAIN: #`], ['game/laws/spacetime.cpp', String.raw`\bAGAIN = #`]],
];
for (const [name, js, cpp] of CODE) {
  let a = find(HERE, js), c = find(THERE, cpp); compared++;
  if (name === 'mass rules, HELD' && c) c = [c[0], c[2], c[3], c[1]]; // the same four, in another order
  if (!a || !c) wrong.push(`${name}: not found in ${[!a && 'Cloud’s ' + js[0], !c && 'Tachyon’s ' + cpp[0]].filter(Boolean).join(' or ')}, so this check needs a new line`);
  else if (a.join() !== c.join()) differ(name, a.length > 1 ? a : a[0], c.length > 1 ? c : c[0]);
}
if (compared < 2500) wrong.push(`only ${compared} things were compared, there should be over 2500`);
for (const e of errors) wrong.push('Cloud Edition says: ' + e);

console.log(`Cloud Edition against Tachyon Edition ${version}: ${compared} things compared`); for (const w of wrong) console.log('FAIL ' + w);
console.log(wrong.length ? `${wrong.length} differ` : 'editions: all the same'); process.exit(wrong.length ? 1 : 0);
