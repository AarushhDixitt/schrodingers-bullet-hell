// The Observer's gaze: a sideways sprint shakes it off, walking or running straight away does not, and it finds you again.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path';
const root = path.dirname(new URL(import.meta.url).pathname);
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const page = await browser.newPage({ viewport: { width: 640, height: 400 } });
const errs = []; page.on('pageerror', e => errs.push(e.message)); page.on('console', m => { if (m.type() === 'error') errs.push(m.text().slice(0, 200)); });
await page.goto('file://' + path.join(root, 'harness.html')); await page.waitForTimeout(700);
// one try: the boss holds still, the cats start `dist` below it and hold `keys` for `secs`
const run = o => page.evaluate(o => {
  const { Game: G, Player: P, Input: I } = QCAT, D = QCAT.BOSS_DEFS.observer;
  I.down.clear(); QCAT.debug.start(0, 'lab'); G.removeBoss(); const b = G.spawnBoss('observer', 0); QCAT.Director.phase = 'boss';
  b.phase = o.phase || 1; b.atk = null; b.queue = [o.atk || 'gaze', 'rings', 'rings']; b.gazes = o.first ? 0 : 1; // the first gaze of a fight is slower
  const step = () => { G.lives = 9; P.coh = Math.max(P.coh, 50); P.invuln = 9; QCAT.EB.n = 0; G.frame(1 / 60); b.x = 1100; b.y = 160; };
  const move0 = D.move; D.move = function (b, dt) { b.x = 1100; b.y = 160; const r = move0.call(this, b, dt); b.x = 1100; b.y = 160; return r; };
  P.x = 1100; P.y = 160 + o.dist; P.coh = 100; for (let k = 0; k < (o.splits || 1); k++) { P.splitCd = 0; P.coh = 100; P.split(); } b.gazeA = Math.PI / 2;
  const hold = () => { P.x = 1100; P.y = 160 + o.dist; P.vx = P.vy = 0; };
  for (let i = 0; i < 70; i++) { b.gazeT = 0.05; step(); hold(); }
  const out = { seen: b.seen, cats: P.n, lostAt: null, hits: 0, hitsLost: 0 }; let obs = G.stats.observed, x0 = P.x;
  if (o.sprint) I.edges.add('dash');
  for (let i = 0; i < o.secs * 60; i++) {
    for (const k of o.keys) I.down.add(k); if (o.sprint) I.down.add('AltLeft'); step();
    if (b.lost > 0 && out.lostAt === null) out.lostAt = +(i / 60).toFixed(2);
    if (G.stats.observed > obs) { out.hits++; if (b.lost > 0) out.hitsLost++; obs = G.stats.observed; }
  }
  out.moved = Math.round(Math.hypot(P.x - x0, P.y - 160 - o.dist)); out.off = +Math.abs(Math.atan2(P.y - b.y, P.x - b.x) - b.gazeA).toFixed(2);
  I.down.clear(); let back = null; b.at = 1; b.dur = 99;
  for (let i = 0; i < 300 && back === null; i++) { step(); if (!(b.lost > 0) && b.seen) back = +(i / 60).toFixed(2); }
  out.foundAfter = back; D.move = move0; return out;
}, o);
let bad = 0; const check = (name, ok, r) => { if (!ok) bad++; console.log((ok ? 'ok   ' : 'FAIL ') + name, JSON.stringify(r)); };
for (const phase of [1, 2]) for (const dist of [300, 600, 900]) {
  const r = await run({ phase, dist, sprint: true, keys: ['KeyD'], secs: 1 });
  check(`phase ${phase}, ${dist} px: a sideways sprint loses it, unmeasured`, r.lostAt !== null && r.lostAt < 0.8 && r.hits === 0 && r.foundAfter !== null, r);
}
let r = await run({ dist: 900, keys: ['KeyD'], secs: 1 }); check('walking sideways does not', r.lostAt === null, r);
r = await run({ dist: 300, sprint: true, keys: ['KeyS'], secs: 0.8 }); check('sprinting straight away does not', r.lostAt === null, r);
r = await run({ phase: 2, dist: 600, atk: 'zeno', sprint: true, keys: ['KeyD'], secs: 1.5 }); check('Watched Pot can be shaken off too', r.lostAt !== null, r);
r = await run({ phase: 2, dist: 600, atk: 'zeno', keys: ['KeyD'], secs: 1.5 }); check('but not by walking', r.lostAt === null, r);
r = await run({ dist: 600, atk: 'doubletake', sprint: true, keys: ['KeyD'], secs: 1 }); check('Double Take runs', true, r);
const many = { dist: 330, splits: 5, secs: 1.2, keys: ['KeyD'] };
r = await run(many); check('16 cats walking out of it get measured', r.hits > 0, r);
r = await run({ ...many, sprint: true }); check('16 cats sprinting out of it do not', r.hits === 0 && r.lostAt !== null, r);
r = await run({ ...many, first: true }); check('the first gaze: walking out of it is enough', r.hits === 0, r);
r = await run({ first: true, dist: 600, sprint: true, keys: ['KeyD'], secs: 1 }); check('the first gaze: a sideways sprint loses it too', r.lostAt !== null, r);
r = await page.evaluate(() => { const { Game: G, Player: P } = QCAT, D = QCAT.BOSS_DEFS.observer, out = []; // measured or shot at how soon, and how fast it turns
  for (const first of [true, false]) { QCAT.debug.start(0, 'lab'); G.removeBoss(); const b = G.spawnBoss('observer', 0); QCAT.Director.phase = 'boss'; b.gazes = first ? 0 : 1; b.atk = null; b.queue = ['gaze', 'rings', 'rings']; let shot = null, turn = 0; b.gazeA = -Math.PI / 2; P.x = 1100; P.y = 700;
    for (let i = 0; i < 180; i++) { QCAT.EB.n = 0; P.invuln = 9; const a = b.gazeA; G.frame(1 / 60); if (i > 5) turn = Math.max(turn, Math.abs(b.gazeA - a) * 60); if (shot === null && QCAT.EB.n) shot = +(i / 60).toFixed(2); } out.push([shot, +turn.toFixed(2), b.gazes]); } return out; });
check('the first gaze turns at half the speed and only looks for 1.5 s', r[0][0] >= 1.4 && r[1][0] < 0.6 && Math.abs(r[0][1] - 0.42) < 0.03 && Math.abs(r[1][1] - 0.85) < 0.05 && r[0][2] === 1, r);
console.log(bad ? bad + ' FAILED' : 'ALL PASSED'); console.log('ERRORS:', errs.length ? errs.join('\n') : 'none');
await browser.close(); process.exit(bad || errs.length ? 1 : 0);
