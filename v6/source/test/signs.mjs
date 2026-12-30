// Version 6.1: the bosses' signs, the lost cats as drones, the logical qubit, folds timed right, QBism's earned rerolls, specialisations.
// OUT=<folder> also takes pictures
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import http from 'node:http'; import fs from 'node:fs';
const root = path.dirname(new URL(import.meta.url).pathname), out = process.env.OUT; if (out) fs.mkdirSync(out, { recursive: true });
const srv = http.createServer((q, r) => { r.setHeader('content-type', 'text/html; charset=utf-8'); r.end(fs.readFileSync(path.join(root, 'harness.html'))); }).listen(0);
await new Promise(r => srv.on('listening', r)); const url = 'http://localhost:' + srv.address().port + '/';
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
const errors = []; page.on('pageerror', e => errors.push(e.message + ' ' + (e.stack || '').split('\n')[1])); page.on('console', m => { if (m.type() === 'error') errors.push('console: ' + m.text()); });
await page.addInitScript(() => { try { localStorage.setItem('qcat:quality', '"low"'); } catch (e) {} });
const ev = (f, a) => page.evaluate(f, a), fails = [], check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + k).padEnd(70), JSON.stringify(v)); if (!ok) fails.push(k); };
const shot = async (name, rect) => { if (!out) return; await ev(() => { QCAT.Announce.clear(); QCAT.Game.card = null; QCAT.Game.render(); }); await page.screenshot({ path: path.join(out, name + '.png') }); };
await page.goto(url); await page.waitForTimeout(out ? 5000 : 700);
await ev(() => {
  const Q = QCAT, G = Q.Game, P = Q.Player; Q.Save.d.tut = true; Q.Save.d.life.runs = 3;
  window.T = {
    go(school, perks = [], n = 6, opts = {}) { Q.UI.start(n, 'arcade', { variant: 'endless', diff: 'graduate', ...opts }); document.getElementById('scr-choice').hidden = true; G.state = 'playing'; if (school) Q.Mods.choose(school); for (const p of perks) Q.Mods.take(p); G.card = null; T.clear(); },
    clear() { G.enemies.length = 0; G.spawns.length = 0; Q.EB.n = 0; P.invuln = 0; P.meas = null; Q.Holes.clear(); G.slowT = 0; },
    cats(n) { P.boost = n > 16 ? 99 : 0; P.boostQ = n > 16 ? 4 : 0; P.fridge = 1; while (P.n < n) { P.splitCd = 0; if (!P.split()) break; } P.fridge = 0; for (const b of P.branches) b.grace = 0; return P.n; },
    boss(k) { Q.UI.start(0, 'lab'); G.removeBoss(); const b = G.spawnBoss(k, 0) || G.boss; Q.Director.phase = 'boss'; Q.debug.god(true); G.state = 'playing'; P.x = 1500; P.y = 800; return G.boss; },
  };
});

// ----- Maxwell's memory -----
let r = await ev(() => { const Q = QCAT, D = Q.BOSS_DEFS.maxwell, b = T.boss('maxwell'), o = {}; b.bits = 0; b.lit = []; D.count(b, 1, Q.PI_.ice); D.count(b, 3); D.count(b); o.first = [b.lit[0] === Q.PI_.ice, b.lit[1] === Q.PI_.red, b.lit.length]; D.count(b, 200); o.full = b.lit.length; return o; });
check('Maxwell: a light for every four bits, in the first one’s colour, 16 at most', r.first.join() === 'true,true,2' && r.full === 16, r);
if (out) { await ev(() => { const b = T.boss('maxwell'); QCAT.debug.ff(9); }); await shot('maxwell'); await ev(() => { const b = QCAT.Game.boss; b.bits = 0; b.erase = 1.9; QCAT.debug.ff(0.05); }); await shot('maxwell-erasing'); }

// ----- the Oscillator's dots -----
r = await ev(() => { const Q = QCAT, D = Q.BOSS_DEFS.oscillator, b = T.boss('oscillator'), E = Q.EB, off = []; let most = 0, strings = 0; const due = [];
  for (let k = 0; k < 60 * 50; k++) { Q.debug.ff(1 / 60, false); Q.Player.x = 1500; Q.Player.y = 900; const H = D.homes(); most = Math.max(most, H.length);
    for (const h of H) if (h.t < 1 / 60) { let d = 0, n = 0; for (let i = 0; i < E.n; i++) if (E.flag[i] & 32 && E.cx[i] === h.x && E.cy[i] === h.y) { d += Math.hypot(E.x[i] - h.x, E.y[i] - h.y); n++; } off.push(d / n); } }
  off.sort((a, b) => a - b); return { n: off.length, half: off[off.length >> 1], most }; });
check('Oscillator: when the ring closes the bullets are at the dot', r.n > 5 && r.half < 25 && r.most < 12, r);
if (out) { for (let k = 0; k < 40; k++) if (await ev(() => { QCAT.debug.ff(0.3); return QCAT.BOSS_DEFS.oscillator.homes().some(h => h.t < 0.7); })) break; await shot('oscillator'); }

r = await ev(() => { const Q = QCAT, D = Q.BOSS_DEFS.maxwell, b = T.boss('maxwell'), at = (dx, dy) => D.hit(b, b.wx + dx, dy), o = [];
  for (const erase of [0, 3]) { b.erase = erase; for (let k = 0; k < 40; k++) { b.t += 0.05; D.demon(b); } const { head: h, hip: p, fA, fB } = b.demon.p; o.push(at(h.x, h.y), at((h.x + p.x) / 2, (h.y + p.y) / 2), at((p.x + fA.x + fB.x + p.x) / 4, (p.y * 2 + fA.y + fB.y) / 4), at(h.x + 60, h.y), at(h.x - 60, h.y), at(h.x, h.y - 60), at(p.x + 60, p.y)); } return o.join(); });
check('Maxwell: shots hit the head, the trunk and the legs where they are drawn, not the air beside them', r === '1,1,1,0,0,0,0,1,1,1,0,0,0,0', r);
r = await ev(() => { const Q = QCAT, D = Q.BOSS_DEFS.maxwell, b = T.boss('maxwell'), o = { on: 0, n: 0, starts: 0, ok: true }; let was = 0; b.erase = 0; b.atk = null;
  for (let k = 0; k < 3600; k++) { b.t += 1 / 60; const w = D.demon(b).twirl; o.n++; if (w > 0) o.on++; if (w > 0 && !was) o.starts++; was = w; for (const q of Object.values(b.demon.p)) if (!(Math.abs(q.x) < 200)) o.ok = false; } return o; });
check('Maxwell: twirls the fork now and then, at most a quarter of the time', r.ok && r.starts >= 5 && r.on / r.n < 0.25, r);
r = await ev(() => { const b = T.boss('threebody'), w = QCAT.Mass.wells([]); return [w.length, b.bodies.every(o => w.some(q => q[0] === o.x && q[1] === o.y)), w.some(q => q[0] === b.x && q[1] === b.y)].join(); });
check('Three-Body: a dent under each sun, none in the middle', r === '3,true,false' || r === '4,true,false', r);
if (out) { await ev(() => { T.boss('threebody'); QCAT.debug.ff(4, false); }); await shot('threebody'); }

// ----- lost cats as drones -----
r = await ev(() => { const Q = QCAT, P = Q.Player; T.go('mw'); T.cats(8); const b = P.branches[3], name = b.name; P.fate = [0.99]; P.measureHit([b], 'bullet'); const g = P.ghosts[0]; const saved = JSON.parse(JSON.stringify(P.ghosts.filter(g => g.drone)))[0]; Q.debug.ff(0.5); return { drone: g.drone, name: g.name === name, id: g.id === b.bits, saved: saved.id === b.bits && 'vet' in saved }; });
check('Many-Worlds: a drone is the cat you lost, also in a saved run', r.drone && r.name && r.id && r.saved, r);
if (out) { await ev(() => { const P = QCAT.Player; for (let k = 0; k < 2; k++) { P.invuln = 0; P.meas = null; if (P.n > 2) { P.fate = []; P.branchVanish(P.branches[k], true, 'bullet'); P.collapseTo(P.branches.filter((b, i) => i !== k)); } } P.ghosts[0].vet = true; T.clear(); QCAT.debug.god(true); QCAT.debug.ff(0.8); }); await shot('drones'); }

// ----- the logical qubit -----
r = await ev(() => { const Q = QCAT, G = Q.Game, P = Q.Player, o = {}; T.go(); P.reset(1000, 700); P.ghosts.length = 0; const e = G.addEnemy('logical', 1200, 700); e.spawning = 0; const hp = e.hp; G.damageEnemy(e, 3, e.x, e.y); o.one = e.hp === hp; T.cats(2); G.damageEnemy(e, 3, e.x, e.y); o.two = e.hp < hp; P.fold(); P.finishFold(); P.folding = 0; const h2 = e.hp; o.n = P.n; G.damageEnemy(e, 3, e.x, e.y); o.oneAgain = e.hp === h2; e.x = P.x + 60; e.y = P.y; G.foldBlast(P.x, P.y, 4); o.fold = e.hp < h2; return o; });
check('logical qubit: one cat does nothing, two do, a fold does', r.one && r.two && r.oneAgain && r.n === 1 && r.fold, r);
r = await ev(() => { const Q = QCAT, G = Q.Game, P = Q.Player, D = Q.Director; Q.UI.start(1, 'arcade', { variant: 'campaign', diff: 'high' }); G.state = 'playing'; G.card = null; Q.debug.god(true); let first = 0; const kinds = new Set(); for (let k = 0; k < 90; k++) { Q.debug.ff(1, false); P.coh = 100; for (const e of [...G.enemies]) { kinds.add(e.type); if (e.type !== 'logical') G.killEnemy(e, 'shot'); else for (let j = 0; j < 9; j++) G.damageEnemy(e, 5, e.x, e.y); } if (!first && kinds.has('logical')) first = k; }
  const o = { stuck: D.phase, kinds: [...kinds], how: D.how }; P.fridge = 9; P.splitCd = 0; P.split(); for (let k = 0; k < 8; k++) { Q.debug.ff(0.5, false); for (const e of [...G.enemies]) if (!e.dead) G.damageEnemy(e, 50, e.x, e.y); } o.after = [D.phase, G.wave]; return o; });
check('wave 1 waits for a split, then ends', r.stuck === 'fight' && r.kinds.includes('logical') && /Split/.test(r.how) && r.after[0] !== 'fight', r);
if (out) { await ev(() => { const Q = QCAT; T.go(); Q.Player.reset(1000, 700); for (const [x, y] of [[1180, 640], [1220, 760]]) { const e = Q.Game.addEnemy('logical', x, y); e.spawning = 0; e.firstT = 0; } Q.debug.god(true); Q.debug.ff(0.3); for (const e of Q.Game.enemies) Q.Game.damageEnemy(e, 1, e.x, e.y); Q.debug.ff(0.05); }); await shot('logical-one'); await ev(() => { T.cats(4); for (const e of QCAT.Game.enemies) e.hp = 99; QCAT.debug.ff(0.4); }); await shot('logical-two'); }

// ----- folds timed right -----
r = await ev(() => { const Q = QCAT, G = Q.Game, P = Q.Player, real = G.foldBlast, o = {}; let got; G.foldBlast = (...a) => { got = a; };
  const at = (ms, perks = []) => { T.go('cph', perks); P.reset(1000, 700); T.cats(2); Q.debug.ff(0.6, false); T.clear(); P.foldCd = 0; P.lastPerfect = -99; P.vx = P.vy = 0; const b = P.branches[0], hr = G.hitR(); if (ms !== null) Q.Bullets.fire(b.px, b.py - (7 * 0.78 + hr) - 235 * ms / 1000 / 1, 0, 235, { r: 7 }); Q.EB.vy[0] = 235; P.fold(); P.finishFold(); P.folding = 0; return got; };
  for (const ms of [400, 140, 70, 5]) o[ms] = +at(ms)[5].toFixed(2); o.none = at(null)[5]; const p = at(5, ['purity']), q = at(5); o.purity = +(p[4] / q[4]).toFixed(2); o.radius = q[3]; const a = at(5); P.lastPerfect = G.rt; T.cats(2); T.clear(); P.foldCd = 0; P.perfect = true; P.timing = 1; P.foldTo = { x: 0, y: 0 }; P.foldN = 2; P.finishFold(); o.soon = got[5]; G.foldBlast = real; return o; });
check('a perfect fold hits harder the later it is, 1.5 to 3 times', r[400] === 1 && r.none === 1 && r[140] >= 1.5 && r[140] < r[70] && r[70] < r[5] && r[5] > 2.8 && r.radius === 1.5, r);
check('…not twice in a row, and Projective purity doubles it', r.soon === 1 && r.purity === 2, r);

// ----- QBism -----
r = await ev(() => { const Q = QCAT, P = Q.Player, o = {}, seed = Q.Seeded.r; T.go('qb'); o.start = [P.rerolls, Q.Mods.rerolls];
  for (let k = 0; k < 10; k++) P.learn(10); o.earned = [P.rerolls, P.evid]; for (let k = 0; k < 9; k++) P.learn(10); o.full = [P.rerolls, P.evid];
  T.cats(1); P.invuln = 0; P.meas = null; P.measureHit([P.branches[0]], 'bullet'); o.sure = [P.rerolls, P.dead];
  Q.Director.start(7); o.wave = P.rerolls; Q.Director.start(8); o.most = P.rerolls;
  const roll = (rolls, held) => { T.cats(4); P.invuln = 0; P.meas = null; P.dead = false; P.rerolls = held; P.fate = []; Q.Mods.immortal = 0; const st = Q.Game.stats, was = st.rerolls || 0; let n = 0; Q.Seeded.r = k => k === 'meas' ? rolls[n++] : seed.call(Q.Seeded, k); P.measureHit([P.branches[0]], 'bullet'); Q.Seeded.r = seed; return [P.rerolls, !!(P.meas && P.meas.kind === 'dead') || P.dead, st.rerolls - was, n, P.meas && P.meas.again || 0].join(); };
  o.first = roll([0, 0.9], 2); o.second = roll([0, 0, 0.9], 2); o.out = roll([0, 0, 0], 2);
  T.go('qb'); P.rerolls = 1; P.evid = 40; Q.RunSave.take(7, Q.Director.def); const s = JSON.parse(JSON.stringify(Q.RunSave.sn)); o.saved = [s.cat.rerolls, s.cat.evid]; T.go('cph'); P.learn(500); o.other = P.rerolls; return o; });
check('QBism: one a wave, more for good flying, two at most, kept in a saved run', r.start.join() === '1,2' && r.earned.join() === '2,0' && r.full.join() === '2,0' && r.sure.join() === '1,false' && r.wave === 2 && r.most === 2 && r.saved.join() === '1,40' && r.other === 0, r);
check('…a deadly hit rolls until you live or have none left', r.first === '1,false,1,2,0' && r.second === '0,false,2,3,0' && r.out === '0,true,2,3,2', r);
if (out) { await ev(() => { T.go('qb'); T.cats(4); QCAT.Player.evid = 40; QCAT.debug.god(true); QCAT.debug.ff(0.5); }); await shot('qbism'); }

// ----- specialisations -----
r = await ev(() => { const Q = QCAT, M = Q.Mods, o = {}; for (const id of Object.keys(Q.SPECS)) { M.newRun(true); M.funded = false; M.compute(); Q.Game.lives = 3; const a = [M.dmg, M.fire, M.drain, M.speed, M.foldDmg, M.fund, M.bossHp, M.choices, 3]; M.specialise(id); o[id] = [M.dmg, M.fire, M.drain, M.speed, M.foldDmg, M.fund, M.bossHp, M.choices, Q.Game.lives].filter((x, i) => x !== a[i]).length; } return o; });
check('every specialisation changes at least two things', Object.values(r).every(n => n >= 2) && Object.keys(r).length === 6, r);
r = await ev(() => { const Q = QCAT, o = {}; Q.UI.start(1, 'arcade', { variant: 'programme', diff: 'graduate' }); o.title = document.getElementById('choice-title').textContent; o.cards = document.querySelectorAll('#perks .pcard').length; o.map = document.getElementById('scr-map').hidden; o.state = Q.Game.state; return o; });
check('a Research run starts by choosing one of three', /specialisation/.test(r.title) && r.cards === 3 && r.map && r.state === 'choice', r);
for (const [n, w, h] of [['desktop', 1280, 720], ['upright', 390, 844], ['sideways', 844, 390]]) if (out) { await page.setViewportSize({ width: w, height: h }); await page.waitForTimeout(300); await page.screenshot({ path: path.join(out, 'spec-' + n + '.png') }); }
r = await ev(() => { const s = document.getElementById('scr-choice'); return [s.scrollHeight - s.clientHeight, ...[...document.querySelectorAll('.pcard')].map(c => c.scrollHeight - c.clientHeight)]; }); if (out) check('the cards fit a sideways phone', r.every(x => x < 3), r);
await page.setViewportSize({ width: 1280, height: 720 }); await page.keyboard.press('Digit2'); await page.waitForTimeout(400);
r = await ev(() => ({ spec: QCAT.Mods.spec, map: !document.getElementById('scr-map').hidden, state: QCAT.Game.state, stats: document.getElementById('map-stats').textContent, saved: QCAT.RunSave.sn && QCAT.RunSave.sn.mods.spec }));
check('then the map opens, and the run is saved with it', r.spec && r.map && r.state === 'map' && r.saved === r.spec, r);
if (out) await page.screenshot({ path: path.join(out, 'map.png') });
r = await ev(async () => { const Q = QCAT, was = Q.Mods.spec, d = Q.Mods.dmg, c = Q.Mods.choices; Q.UI.toTitle(); const t = Q.Mods.spec; Q.UI.continueRun(); return { was, now: Q.Mods.spec, same: Q.Mods.dmg === d && Q.Mods.choices === c, state: Q.Game.state }; });
check('Continue brings the specialisation back', r.was === r.now && r.same, r);

console.log(errors.length ? 'errors: ' + errors.slice(0, 5).join(' | ') : 'no errors'); if (errors.length) fails.push('errors');
console.log(fails.length ? 'FAILED: ' + fails.join(', ') : 'ALL OK'); await browser.close(); srv.close(); process.exit(fails.length ? 1 : 0);
