// Superdeterminism (the next hit is decided and shown), discoveries with a price, and veterans with traits
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import http from 'node:http'; import fs from 'node:fs';
const root = path.dirname(new URL(import.meta.url).pathname);
const srv = http.createServer((q, r) => { r.setHeader('content-type', 'text/html; charset=utf-8'); r.end(fs.readFileSync(path.join(root, 'harness.html'))); }).listen(0);
await new Promise(r => srv.on('listening', r)); const url = 'http://localhost:' + srv.address().port + '/';
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
const errors = []; page.on('pageerror', e => errors.push(e.message + ' ' + (e.stack || '').split('\n')[1])); page.on('console', m => { if (m.type() === 'error') errors.push('console: ' + m.text()); });
await page.addInitScript(() => { try { localStorage.setItem('qcat:quality', '"low"'); } catch (e) {} });
const ev = (f, a) => page.evaluate(f, a), fails = [], check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + k).padEnd(64), JSON.stringify(v)); if (!ok) fails.push(k); };
const open = async () => { await page.goto(url); await page.waitForTimeout(700); await ev(() => {
  const Q = QCAT; Q.Save.d.tut = true; Q.Save.d.life.runs = 3;
  // a run that has started, with nothing in the arena; n cats
  window.T = {
    go(school, perks = [], opts = {}) { Q.UI.start(6, 'arcade', { variant: 'endless', diff: 'graduate', ...opts }); document.getElementById('scr-choice').hidden = true; Q.Game.state = 'playing'; if (school) Q.Mods.choose(school); for (const p of perks) Q.Mods.take(p); Q.Game.card = null; this.clear(); Q.debug.ff(0.1, false); this.clear(); },
    clear() { Q.Game.enemies.length = 0; Q.EB.n = 0; Q.Player.invuln = 0; Q.Player.meas = null; Q.Holes.clear(); Q.Game.slowT = 0; },
    cats(n) { const P = Q.Player; P.boost = n > 16 ? 99 : 0; P.boostQ = n > 16 ? 4 : 0; P.fridge = 1; while (P.n < n) { P.splitCd = 0; if (!P.split()) break; } P.fridge = 0; for (const b of P.branches) b.grace = 0; return P.n; },
    hit(k = 1) { const P = Q.Player; P.invuln = 0; P.meas = null; P.measureHit(P.branches.slice(0, k), 'bullet'); const dead = P.dead; if (dead) { P.dead = false; P.respawn(); } P.invuln = 0; P.meas = null; return !dead; },
  };
}); };
await open();

// ----- Superdeterminism -----
let r = await ev(() => { const Q = QCAT, P = Q.Player; T.go('sd'); const u = P.fate.slice(); return { held: u.length, inRange: u.every(x => x >= 0 && x < 1) }; });
check('one hit is held as soon as you choose it', r.held === 1 && r.inRange, r);
r = await ev(() => { const P = QCAT.Player; T.go('sd'); const n = {}; for (let k = 0; k < 1000; k++) { const x = P.fateText((k + 0.5) / 1000); n[x] = (n[x] || 0) + 1; } return n; });
{ const num = Object.keys(r).join(' ').match(/\d+/g).map(Number), few = (r['exactly 2 cats'] || 0) + (r['2 to 4 cats'] || 0), many = (r['4 or more cats'] || 0) + (r['8 or more cats'] || 0) + (r['16 or more cats'] || 0);
  check('never an odd number of cats', num.length > 6 && num.every(n => [2, 4, 8, 16].includes(n)), r);
  check('few cats are asked for about as often as many', few >= 250 && Math.abs(few - many) < 60, [few, many]); }
r = await ev(() => { const P = QCAT.Player, bad = []; T.go('sd'); // from one cat, splitting alone reaches a number that survives: no hit is fatal whatever you do
  for (let k = 0; k < 1000; k++) { const u = k / 1000, [, lo] = P.needs(u); T.clear(); P.reset(); if (T.cats(lo) !== lo || !P.fits(u) || /fatal/.test(P.fateText(u))) bad.push([u, lo, P.n]); } return bad; });
check('every decided hit can be survived', !r.length, r.slice(0, 5));
r = await ev(() => { const P = QCAT.Player, bad = []; // doing the move it shows, again and again, ends at SAFE: for every need and every number of cats a run can leave you with, with and without Tetraquark
  for (const tetra of [1, 4]) for (let k = 0; k < 40; k++) for (const n of [1, 2, 3, 4, 5, 6, 7, 8, 11, 12, 16]) { T.go('sd'); QCAT.Mods.foldMin = tetra; T.cats(2 ** Math.ceil(Math.log2(n))); P.branches.length = n; P.fate = [k / 40]; const did = [];
    for (let i = 0; i < 9 && P.fateMove(); i++) { const [m, times] = P.fateMove(); did.push(m); P.fridge = 1; P.coh = 90; P.splitCd = P.foldCd = 0; if (m === 'split') { for (let j = 0; j < times; j++) { P.splitCd = 0; P.split(); } } else { P.foldN = P.n; P.foldTo = { x: 0, y: 0 }; P.foldFrom = [P.x, P.y]; P.finishFold(); } P.fridge = 0; }
    if (!P.safe() || !!P.fateMove() || did.length > 3) bad.push([tetra, k / 40, n, P.n, did.join()]); } return bad; });
check('the move shown always leads to SAFE', !r.length, r.slice(0, 5));
r = await ev(() => { const P = QCAT.Player, share = {}; T.go('sd'); for (const n of [1, 2, 3, 4, 5, 7, 8, 16]) { T.go('sd'); T.cats(16); P.branches.length = n; let k = 0; for (let u = 0.0005; u < 1; u += 0.001) if (P.fits(u)) k++; share[n] = +(k / 1000).toFixed(2); } return share; });
check('no number of cats is safe most of the time', r[1] === 0 && Object.values(r).every(x => x < 0.62) && Math.min(r[2], r[4], r[8], r[16]) > 0.4, r);
r = await ev(() => { const P = QCAT.Player, bad = []; // what is shown is what happens, for every count and every number of cats hit
  for (const u of [0.03, 0.1, 0.24, 0.36, 0.42, 0.51, 0.62, 0.76, 0.9, 0.98]) for (const n of [1, 2, 4, 8, 16]) for (let k = 1; k <= n; k++) { T.go('sd'); T.cats(n); P.fate = [u]; const said = P.safe(), lived = T.hit(k); if (said !== lived) bad.push([u, n, k, said, lived]); }
  return bad; });
check('SAFE is always right, even when every cat is hit', !r.length, r);
r = await ev(() => { const Q = QCAT, P = Q.Player, act = () => { const [, lo, hi] = P.needs(P.fate[0]), pow = Math.log2(P.n) % 1 === 0; if (P.fits(P.fate[0])) return; if (P.n < lo && pow) P.split(); else P.fold(); }; let bad = []; // half a second to read it, then split or fold: there is time before anything can hit you again
  for (const n of [2, 4, 8, 16]) for (const u of [0.1, 0.25, 0.4, 0.5, 0.6, 0.75, 0.9, 0.98]) { T.go('sd'); T.cats(n); P.coh = 60; P.fate = [n === 2 ? 0.1 : n === 4 ? 0.4 : n === 8 ? 0.5 : 0.9]; P.invuln = 0; P.meas = null; P.measureHit([P.branches[0]], 'bullet'); P.meas = null; P.fate = [u]; let t = 0; while (P.invuln > 0 && t < 5) { Q.Game.slowT = 0; Q.Game.enemies.length = 0; if (t > 0.5) act(); Q.debug.ff(1 / 60, false); t += 1 / 60; } if (P.dead || !P.fits(P.fate[0])) bad.push([n, u, P.n, P.fateText(P.fate[0])]); }
  return bad; });
check('after a hit there is time to become the next number', !r.length, r);
r = await ev(() => { const Q = QCAT, P = Q.Player; T.go('sd'); T.cats(8); P.fate = [0.76]; T.hit(); const after = P.fate.length; P.fate = [0.42]; Q.debug.ff(1, false); T.clear(); const kept = P.fate[0]; P.measureRegion(b => b.bits & 1, { x: 0, y: 0 }); return { after, kept, region: P.fate[0] }; });
check('only a hit uses it up', r.after === 0 && r.kept === 0.42 && r.region === 0.42, r);
r = await ev(() => { const Q = QCAT, P = Q.Player; T.go('sd'); Q.Mods.immortal = 2; P.rerolls = 2; T.cats(4); P.fate = [0.01]; const lived = T.hit(); return { lived, immortal: Q.Mods.immortal, rerolls: P.rerolls }; });
check('nothing rerolls it, and the insurance is kept', !r.lived && r.immortal === 2 && r.rerolls === 2, r);
r = await ev(() => { const Q = QCAT, P = Q.Player; T.go('sd'); P.fate = [0.1]; Q.Mods.choose('cph'); T.cats(8); const same = P.fate[0], died = !T.hit(); return { same, died, left: P.fate.length }; });
check('changing school keeps the held hit', r.same === 0.1 && r.died && r.left === 0, r);
r = await ev(() => { const Q = QCAT, P = Q.Player; T.go('sd', ['initial']); Q.debug.ff(0.1, false); const three = P.fate.slice(); T.clear(); T.cats(8); P.fate[0] = 0.76; T.hit(); Q.debug.ff(0.1, false); return { n: three.length, order: P.fate[0] === three[1] && P.fate[1] === three[2] && P.fate.length === 3 }; });
check('Initial conditions: three, used in order', r.n === 3 && r.order, r);
r = await ev(() => { const Q = QCAT, P = Q.Player; T.go('sd', ['conspire', 'doomed']); T.cats(4); P.fate = [0.4]; const a = P.mood(); P.fate = [0.1]; const b = P.mood(); return [a, b]; });
check('Conspiracy and Nothing to lose', Math.abs(r[0] - 1.2) < 1e-9 && r[1] === 1.5, r);
r = await ev(() => { const Q = QCAT, seen = new Set(), other = new Set(); T.go('sd'); for (let k = 0; k < 400; k++) for (const id of Q.Mods.offer(3)) seen.add(id); T.go('qb'); for (let k = 0; k < 400; k++) for (const id of Q.Mods.offer(3)) other.add(id); return { own: ['initial', 'conspire', 'doomed'].every(k => seen.has(k)), imm: seen.has('immortal'), otherImm: other.has('immortal'), leak: other.has('initial') }; });
check('its three discoveries are offered, quantum immortality is not', r.own && !r.imm && r.otherImm && !r.leak, r);
r = await ev(() => { let on; const Q = QCAT, draw = () => { T.go('sd', [], { daily: Q.Daily.today() }); on = Q.Seeded.on; const P = Q.Player, l = [P.fate[0]]; for (let k = 0; k < 3; k++) { T.cats(16); P.fate[0] = 0.76; T.hit(); P.foresee(); l.push(P.fate[0]); } return l.join(); }; const a = draw(), b = draw(); return [on, a === b, a]; });
check('the daily run decides the same for everyone', r[0] && r[1] && !/NaN|^,/.test(r[2]), r);
// closing the page keeps the held hits
r = await ev(() => { const Q = QCAT; T.go('sd', ['initial']); Q.debug.ff(0.1, false); T.clear(); Q.RunSave.take(6, Q.Director.def); return Q.Player.fate.slice(); });
await open(); await page.click('#b-continue'); await page.waitForTimeout(300);
let t = await ev(() => ({ fate: QCAT.Player.fate.slice(), school: QCAT.Mods.school }));
check('a continued run has the same fate', r.length === 3 && r.join() === t.fate.join() && t.school === 'sd', [r, t.fate]);

// ----- discoveries with a price -----
r = await ev(() => { const Q = QCAT, price = new Set(Q.PERKS.filter(p => p.price).map(p => p.id)), out = { priced: [...price], most: 0, given: 0, seen: 0, short: 0 }; T.go('cph'); for (let k = 0; k < 600; k++) { const o = Q.Mods.offer(3), n = o.filter(x => price.has(x)).length; out.most = Math.max(out.most, n); out.seen += n; if (o.length < 3) out.short++; if (price.has(Q.Mods.offer(1)[0])) out.given++; } return out; });
check('at most one per choice, never given', r.priced.length === 6 && r.most === 1 && r.given === 0 && r.seen > 60 && !r.short, r);
r = await ev(() => { const Q = QCAT, P = Q.Player, fold = () => { P.foldCd = 0; P.steer = [0, 0]; P.fold(); P.folding = 1e-6; P.held = null; P.finishFold(); P.folding = 0; return P.n; }; const o = {};
  T.go('cph'); const d0 = Q.Mods.dmg; Q.Mods.take('tetra'); o.dmg = Q.Mods.dmg / d0; T.cats(16); P.coh = 50; o.from16 = fold(); o.coh = P.coh; o.nq = P.nq; o.norm = +P.norm().toFixed(6); o.name = P.branches[0].name === P.name; o.names = new Set(P.branches.map(b => b.name)).size;
  o.from4 = fold(); T.cats(8); T.hit(); if (P.n < 2) T.cats(8); o.split = (P.splitCd = 0, P.fridge = 1, P.split(), P.fridge = 0, P.n > 4);
  T.go('cph', ['tetra']); T.cats(2); o.from2 = fold(); Q.Mods.school = 'sd'; T.cats(8); P.fate = [0.1]; o.few = fold(); T.cats(8); P.fate = [0.9]; o.many = fold(); P.fate = []; Q.Mods.school = 'cph'; T.cats(8); P.foldCd = 0; P.fold(); P.held = {}; P.finishFold(); P.folding = 0; o.hole = P.n; T.cats(8); P.coh = 0; o.empty = fold(); return o; });
check('Tetraquark: folds stop at four cats', r.dmg === 2 && r.from16 === 4 && r.coh === 50 && r.nq === 2 && r.norm === 1 && r.name && r.names === 4 && r.from4 === 4 && r.split && r.from2 === 2 && r.few === 1 && r.many === 4 && r.hole === 1 && r.empty === 1, r);
r = await ev(() => { const Q = QCAT, P = Q.Player, G = Q.Game, o = {}; T.go('cph', ['roomtemp']); P.coh = 3; P.splitCd = 0; o.split = P.split(); o.coh = P.coh; G.pickups.length = 0; for (let k = 0; k < 300; k++) { const e = G.addEnemy('proton', 300, 300); if (e) { e.spawning = 0; G.killEnemy(e, 'shot'); } } o.cool = G.pickups.filter(p => p.kind === 'cool').length; let both = 0; for (let k = 0; k < 300; k++) if (Q.Mods.offer(3).includes('emission')) both++; o.both = both; return o; });
check('Room-temperature lab: free splits, no coolant', r.split && r.coh === 3 && r.cool === 0 && r.both === 0, r);
r = await ev(() => { const Q = QCAT; T.go('cph'); const a = [Q.Game.hitR(), Q.Mods.fire]; Q.Mods.take('deloc'); return [Q.Game.hitR() / a[0], Q.Mods.fire / a[1]].map(x => +x.toFixed(3)); });
check('Delocalised: faster, and easier to hit', r[0] === 1.4 && r[1] === 1.6, r);
r = await ev(() => { const Q = QCAT, P = Q.Player, G = Q.Game, real = G.foldBlast, o = []; G.foldBlast = (x, y, N, k, d) => o.push([N, k, d]); T.go('cph', ['purity']); for (const perfect of [false, true]) { T.cats(4); P.foldCd = 0; P.fold(); P.perfect = perfect; P.lastPerfect = -99; P.finishFold(); P.folding = 0; } G.foldBlast = real; return o; });
check('Projective purity: only perfect folds blast, ×3', r.length === 1 && r[0][2] === 3, r);
r = await ev(() => { const Q = QCAT, P = Q.Player, G = Q.Game, o = {}; T.go('cph', ['decay']); P.x = 1000; P.y = 700; T.cats(16); Q.debug.ff(0.3, false); T.clear(); G.blasts.length = 0; Q.Mods.fire = 0.001; const e = G.addEnemy('proton', P.x, P.y); e.spawning = 0; G.killEnemy(e, 'shot'); o.ring = G.blasts.length; const m = G.stats.measurements; P.invuln = 0; for (let k = 0; k < 20; k++) { G.blasts.forEach(b => b.t += 0); G.tickBlasts(1 / 60); } o.early = G.stats.measurements - m; for (let k = 0; k < 10; k++) G.tickBlasts(1 / 60); o.hit = G.stats.measurements - m; o.left = G.blasts.length; o.cause = P.dead || G.stats.lost.some(l => l.cause === 'vacuum decay'); return o; });
check('Vacuum decay: a ring first, then it hits you too', r.ring === 1 && r.early === 0 && r.hit === 1 && r.left === 0 && r.cause, r);
r = await ev(() => { const Q = QCAT, o = {}; T.go('cph'); Q.Game.lives = 3; let n = 0; for (let k = 0; k < 400; k++) if (Q.Mods.offer(3).includes('publish')) n++; o.three = n; Q.Game.lives = 5; n = 0; for (let k = 0; k < 400; k++) if (Q.Mods.offer(3).includes('publish')) n++; o.five = n;
  const real = Q.Mods.offer; let first = true; Q.Mods.offer = function (k) { const l = real.call(this, k); if (first) { first = false; return ['publish', 'rate', 'dmg']; } return l; }; window.__done = 0; Q.Screens.choice('Paper accepted', 'x', () => window.__done++); Q.Mods.offer = real; o.card = document.querySelector('.pcard').innerText; return o; });
check('Publish or perish: only with four lives or more', r.three === 0 && r.five > 5 && /has a price/i.test(r.card) && /Price: Two lives. You have 5/.test(r.card), r);
r = []; for (const k of ['Digit1', 'Digit1', 'Digit1']) { await page.keyboard.press(k); await page.waitForTimeout(120); r.push(await ev(() => [QCAT.Game.lives, document.getElementById('scr-choice').hidden, window.__done, QCAT.Mods.list().reduce((s, x) => s + x.n, 0)])); }
check('…two lives, then two more choices', r[0].join() === '3,false,0,1' && r[1].slice(1).join() === 'false,0,2' && r[2][1] === true && r[2][2] === 1 && r[2][3] === 3, r);

// ----- veterans -----
r = await ev(() => { const Q = QCAT, L = Q.Lineage, names = ['Mittens', 'Tiger', 'Bella', 'Oliver', 'Luna', 'Simba', 'Cleo', 'Felix', 'Nala', 'Milo', 'Mittens II', 'Tiger III']; const n = {}; for (let k = 0; k < 600; k++) { const t = L.traitOf(names[k % 12] + (k > 11 ? ' ' + k : '')).id; n[t] = (n[t] || 0) + 1; } return { same: names.every(x => L.traitOf(x) === L.traitOf(x)), n }; });
check('a trait follows from the name, all six about as often', r.same && Object.values(r.n).length === 6 && Math.min(...Object.values(r.n)) > 65, r.n);
const vets = () => ev(() => { const Q = QCAT, C = Q.Save.d.cats = {}; for (const [k, n] of ['Mittens', 'Tiger', 'Bella', 'Oliver', 'Luna', 'Simba', 'Cleo', 'Felix'].entries()) C[n] = { name: n, base: n, gen: 1, runs: 4, meas: 20 + k, coin: 0, first: 1, alive: true, died: null, last: 1 }; Q.Save.write(); });
await vets();
r = await ev(() => { const Q = QCAT, P = Q.Player, L = Q.Lineage; let most = 0, dup = 0, missing = 0, came = 0; T.go('cph'); for (let k = 0; k < 40; k++) { T.cats(16); const v = P.branches.filter(b => b.trait), n = P.branches.map(b => b.name); if (new Set(n).size !== n.length) dup++; most = Math.max(most, v.length); came = Math.max(came, L.returned.size); const back = [...L.returned].filter(x => L.isVet(x)); if (!back.every(x => n.includes(x))) missing++; P.foldCd = 0; P.fold(); P.finishFold(); P.folding = 0; } return { most, dup, missing, came, main: !!L.trait(P.name) }; });
check('veterans come back at every split, three at most', r.came >= 2 && r.most <= 3 + (r.main ? 1 : 0) && !r.dup && !r.missing, r);
r = await ev(() => { const Q = QCAT, P = Q.Player, L = Q.Lineage; for (let k = 0; k < 20; k++) { T.go('cph'); T.cats(16); if (P.branches.some(b => b.trait && b.name !== P.name)) break; } const b = P.branches.find(b => b.trait && b.name !== P.name); Q.Feed.clear(); P.invuln = 0; P.meas = null; P.fate = [0.99]; P.measureHit([b], 'bullet'); P.meas = null; const feed = Q.Feed.L.map(l => l.text + ' / ' + l.sub); P.foldCd = 0; P.fold(); P.finishFold(); P.folding = 0; let again = 0; for (let k = 0; k < 10; k++) { T.cats(16); if (P.branches.some(x => x.name === b.name)) again++; P.foldCd = 0; P.fold(); P.finishFold(); P.folding = 0; } return { name: b.name, feed, again, trait: L.trait(b.name) }; });
check('a collapsed veteran says goodbye and stays away', r.feed.includes(r.name + ' is gone / survived ' + (20 + ['Mittens', 'Tiger', 'Bella', 'Oliver', 'Luna', 'Simba', 'Cleo', 'Felix'].indexOf(r.name)) + ' measurements') && !r.again && r.trait === null, r);
r = await ev(() => { const Q = QCAT, P = Q.Player, o = {}, with_ = t => { T.go('cph'); T.cats(2); for (const b of P.branches) b.trait = null; P.branches[1].trait = t; };
  const drain = t => { with_(t); P.coherence(1e-6); return P.drain; }; o.cold = +(drain('cold') / drain(null)).toFixed(3);
  const dmg = t => { with_(t); Q.PB.n = 0; for (const b of P.branches) b.fireT = 0; P.shoot(1 / 120); return Q.PB.dmg[1] / Q.PB.dmg[0]; }; o.sharp = +dmg('sharp').toFixed(3); o.plain = +dmg(null).toFixed(3);
  const shots = t => { with_(t); let n = 0; const real = P.fireFrom; P.fireFrom = (x, y, c, g, own) => n++; for (const b of P.branches) b.fireT = 0; for (let k = 0; k < 1200; k++) P.shoot(1 / 120); P.fireFrom = real; return n; }; o.owl = +(shots('owl') / shots(null)).toFixed(2);
  const pity = t => { with_(t); const a = Q.Game.dropPity; Q.Game.drop({ r: 10, x: 0, y: 0 }); return Q.Game.dropPity - a; }; o.lucky = +(pity('lucky') / pity(null)).toFixed(3);
  const sore = t => { with_(t); const b = P.branches[1]; b.name = 'Felix'; Q.Lineage.vets.add('Felix'); Q.EB.n = 0; for (let k = 0; k < 10; k++) Q.Bullets.fire(b.px + 60 + k, b.py, 0, 0, {}); P.branchVanish(b, true, 'bullet'); return Q.EB.n; }; o.sore = [sore('sore'), sore('cold')]; return o; });
check('each trait does what it says', r.cold === 0.9 && r.sharp === 1.5 && r.plain === 1 && Math.abs(r.owl - 1.2) < 0.02 && r.lucky === 1.1 && r.sore[0] === 0 && r.sore[1] === 10, r);
await vets();
r = await ev(() => { const Q = QCAT, P = Q.Player; let n = 0; for (let k = 0; k < 6; k++) { T.go('cph', [], { daily: Q.Daily.today() }); T.cats(16); n += P.branches.filter(b => b.trait).length; } return [n, !!Q.Game.daily]; });
check('no traits in the daily run', r[0] === 0 && r[1], r);
r = await ev(() => { const box = document.createElement('div'); QCAT.Lineage.render(box); return { cards: box.querySelectorAll('.vcard').length, traits: [...box.querySelectorAll('.vcard')].map(c => c.querySelector('dt').textContent), intro: box.querySelector('.nbintro').textContent }; });
check('the Lineage page shows them', r.cards === 8 && r.traits.every(x => /^(Sharpshooter|Night owl|Cold nose|Collector|Lucky paw|Sore loser)$/.test(x)) && /good at one thing/.test(r.intro), r.traits);
r = await ev(() => { const Q = QCAT; T.go('sd', ['tetra']); T.cats(4); Q.Player.branches[1].trait = 'cold'; Q.Player.branches[1].name = 'Mittens'; Q.Game.stats.lucky = null; Q.Game.stats.lastCause = 'vacuum decay'; const ob = Q.UI.obituary(); Q.UI.pause(); const o = { ob: /A committed Superdeterminist/.test(ob) && /own vacuum decay/.test(ob), now: document.getElementById('pause-now').innerText, perks: document.getElementById('pause-perks').innerText }; Q.UI.resume(); return o; });
check('the obituary and the pause menu know all of it', r.ob && /Superdeterminism/.test(r.now) && /Mittens \(Cold nose/.test(r.now) && /Price: You can never fold below 4 cats/.test(r.perks), r);
check('no errors', !errors.length, errors.slice(0, 3));
await browser.close(); srv.close(); console.log(fails.length ? 'FAILED: ' + fails.join(' | ') : 'all passed'); process.exit(fails.length ? 1 : 0);
