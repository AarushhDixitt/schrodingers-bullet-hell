// The bugs found on 26 December, one check for each, and the four changes that came with them: wormholes that carry
// everything, QBism's 25%, quitting in one press, and buttons that turn red before they do something you can't take back.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path';
const root = path.dirname(new URL(import.meta.url).pathname);
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const page = await browser.newPage({ viewport: { width: 1000, height: 640 } });
const errs = []; page.on('pageerror', e => errs.push(e.message)); page.on('console', m => { if (m.type() === 'error') errs.push(m.text().slice(0, 200)); });
await page.goto('file://' + path.join(root, process.argv[2] || 'harness.html')); await page.waitForTimeout(700);
let bad = 0; const check = (name, ok, v) => { if (!ok) bad++; console.log((ok ? 'ok   ' : 'FAIL ') + name, ok ? '' : JSON.stringify(v)); };
const ev = f => page.evaluate(f);
// helpers inside the page: an empty laboratory with the given laws, a cat that cannot be hit unless asked, and a frame
await ev(() => {
  const Q = QCAT, G = Q.Game, P = Q.Player; G.noRender = true;
  window.lab = (laws, god = true) => { Q.debug.start(0, 'lab'); G.noRender = true; G.card = null; G.enemies = []; G.spawns = []; G.triads = []; Q.EB.n = Q.PB.n = 0; Q.Anom.set(laws); Q.debug.god(god); P.x = 200; P.y = 1300; P.vx = P.vy = 0; };
  window.frames = (n, dt = 1 / 120, hold = false) => { const x = P.x, y = P.y; for (let i = 0; i < n; i++) { if (hold) { P.x = x; P.y = y; P.vx = P.vy = 0; } P.fireCd = 9; G.frame(dt); } };
  window.holes = () => { const s = Q.Anom.on.wormhole; s.pairs[0].a = { x: 600, y: 400 }; s.pairs[0].b = { x: 1600, y: 1000 }; s.pairs[1].a = { x: 600, y: 1000 }; s.pairs[1].b = { x: 1600, y: 400 }; s.next = null; s.move = 14; Q.LAWS.wormhole.doors(s); return s; };
  window.dist = (o, x, y) => Math.hypot(o.x - x, o.y - y);
});

// ---- wormholes
let r = await ev(() => {
  const Q = QCAT, G = Q.Game, P = Q.Player, B = Q.EB, o = {};
  lab(['wormhole']); holes(); Q.Bullets.fire(540, 400, 300, 0); frames(9); o.enemyBullet = [B.n, B.x[0], B.y[0], B.vx[0], B.warp[0]]; frames(30); o.warpOver = B.warp[0];
  lab(['wormhole']); holes(); Q.Bullets.firePlayer(480, 400, 1180, 0, 1, 0); frames(12); o.ownShot = [Q.PB.x[0], Q.PB.y[0]];
  lab(['wormhole'], false); holes(); P.invuln = 0; P.x = 600; P.y = 400; P.vx = 200; P.vy = 0; frames(1); o.cat = [P.x, P.y, P.invuln, Q.Anom.on.wormhole.cd];
  lab(['wormhole']); holes(); const e = G.addEnemy('electron', 600, 400); frames(1); o.enemy = dist(e, 1600, 1000);
  lab(['wormhole']); holes(); G.queueSpawn('@triad', 1100, 700); frames(115); const q = G.enemies.filter(e => e.type === 'quark'); const t = G.triads[0]; if (t) { t.x = 600; t.y = 434; t.vx = t.vy = 0; } frames(4);
  o.triad = [q.length, t && Math.round(dist(t, 1600, 1000)), Math.round(Math.max(...q.map(e => dist(e, t.x, t.y))))];
  // harmless while faint: a bullet just out of a hole lies on the cat, then the same without
  const hurt = warp => { lab([], false); P.invuln = 0; frames(1, 1 / 120, true); P.invuln = 0; Q.Bullets.fire(P.x, P.y, 0, 0, { life: 9 }); B.warp[0] = warp; const m = G.stats.measurements; frames(1, 1 / 120, true); return G.stats.measurements - m + (P.dead ? 1 : 0); };
  o.faint = [hurt(0.2), hurt(0)];
  return o;
});
check('wormhole: an enemy bullet travels and is faint for 0.2 s', r.enemyBullet[0] === 1 && Math.hypot(r.enemyBullet[1] - 1600, r.enemyBullet[2] - 1000) < 90 && r.enemyBullet[3] > 250 && r.enemyBullet[4] > 0 && r.enemyBullet[4] < 0.201 && r.warpOver <= 0, r);
check('wormhole: your own shot travels', r.ownShot[0] > 1500 && r.ownShot[1] === 1000, r.ownShot);
check('wormhole: you travel, are safe for 0.2 s and can go again after 0.5 s', Math.hypot(r.cat[0] - 1600, r.cat[1] - 1000) < 90 && r.cat[2] > 0.15 && r.cat[2] <= 0.2 && r.cat[3] > 0.45 && r.cat[3] <= 0.5, r.cat);
check('wormhole: an enemy travels', r.enemy < 100, r.enemy);
check('wormhole: three quarks travel together', r.triad[0] === 3 && r.triad[1] < 160 && r.triad[2] < 60, r.triad);
check('a bullet just out of a wormhole is harmless, a normal one is not', r.faint[0] === 0 && r.faint[1] > 0, r.faint);

// ---- 1, 2, 3: causes, the Dutch book, easy difficulties
r = await ev(() => {
  const Q = QCAT, G = Q.Game, P = Q.Player, o = {};
  const touch = f => { lab([], false); P.invuln = 0; let c = null; const m = P.measureHit; P.measureHit = function (h, cause) { c = c || cause; P.measureHit = m; }; f(); frames(2, 1 / 120, true); P.measureHit = m; return c; };
  o.proton = touch(() => G.addEnemy('proton', P.x, P.y)); o.electron = touch(() => G.addEnemy('electron', P.x, P.y));
  o.boss = Object.keys(Q.BOSS_DEFS).map(k => touch(() => { Q.debug.boss(k); const b = G.boss, d = b.bossDef, t = d.touch; b.spawning = b.harmless = b.ghost = false; d.touch = () => true; P.branches[0].grace = 0; G.collidePlayer(); d.touch = t; G.removeBoss(); }) === Q.BOSS_DEFS[k].name);
  o.bullet = touch(() => Q.Bullets.fire(P.x, P.y, 0, 0)); o.text = Q.UI.causeText('a proton');
  lab([]); G.mult = 20; G.killEnemy(G.addEnemy('electron', 900, 700), 'shot'); o.mult = G.mult; G.mult = 15.99; G.killEnemy(G.addEnemy('electron', 900, 700), 'shot'); o.cap = G.mult;
  Q.UI.start(1, 'arcade', { diff: 'highschool' }); G.noRender = true; o.hr = [G.hitR(), G.D.hitR, G.diffId]; P.branches[0].grace = 0; const b = P.branches[0], w = G.hitR(), full = w / G.D.hitR; o.line = [P.onLine(b.px - 100, b.py + (w + full) / 2, 0, 200, 0).length, P.onLine(b.px - 100, b.py + w * 0.9, 0, 200, 0).length];
  return o;
});
check('1: running into something is named', r.proton === 'a proton' && r.electron === 'an electron' && r.boss.every(Boolean) && r.bullet === 'bullet' && /run over by a proton/.test(r.text), r);
check('2: a kill never lowers the multiplier, and 16 is still the cap', r.mult === 20 && r.cap === 16, [r.mult, r.cap]);
check('3: the smaller cat of High School is smaller for lasers too', r.hr[1] < 1 && r.line[0] === 0 && r.line[1] === 1, r);

// ---- 4: a published programme counts once
r = await ev(() => {
  const Q = QCAT, G = Q.Game, o = {}; const run = pub => { Q.UI.start(1, 'arcade', { diff: 'graduate', variant: 'programme' }); G.noRender = true; const rec = Q.Save.rec('programme', G.diffId), c = rec.clears; G.stats.time = 100; Q.Programme.published = false; if (pub) Q.Programme.publish(); G.victory(); return [G.variant, G.counts(), rec.clears - c]; };
  o.stop = run(true); Q.UI.start(1, 'arcade', { diff: 'graduate', variant: 'endless' }); return o;
});
check('4: publishing and stopping counts one clear', r.stop[1] && r.stop[2] === 1, r);

// ---- 5, 6: the true position at ħ = 1, and Pauli's mirror
r = await ev(() => {
  const Q = QCAT, G = Q.Game, o = {}, B = Q.EB;
  lab(['wormhole']); holes(); const e = G.addEnemy('electron', 600, 400); e.qx = 600; e.qy = 400; e.lx = 600; e.ly = 400; Q.LAWS.wormhole.update(Q.Anom.on.wormhole, 1 / 120); o.q = [dist(e, 1600, 1000), Math.hypot(e.qx - 1600, e.qy - 1000)];
  lab(['pauli', 'wormhole']); const s = holes(), W = 2200; const a = G.addEnemy('electron', 500, 700); a.qx = 510; a.qy = 700; a.lx = 505; a.sp = [{ dx: 40, dy: 0, a: 0.3 }, { dx: -40, dy: 0, a: 2 }]; a.hist = [0, 480, 700, 0.1, 490, 700]; G.blasts.push({ x: 300, y: 300, t: 0, dur: 9 }); G.queueSpawn('@triad', 700, 700); const t = { x: 1000, y: 700, vx: 5, vy: 0, a: 0.4, members: [] }; G.triads.push(t);
  Q.LAWS.pauli.apply('X'); o.mirror = [a.qx === W - 510, a.lx === W - 505, Math.abs(a.sp[0].a - (Math.PI - 0.3)) < 1e-9, a.hist[1] === W - 480, a.hist[2] === 700, a.hist[4] === W - 490, s.pairs[0].a.x === W - 600, G.blasts[0].x === W - 300, t.s === -1, Math.abs(t.a - (Math.PI - 0.4)) < 1e-9]; G.blasts.length = 0; G.triads.length = 0;
  return o;
});
check('5: an enemy at ħ = 1 really comes out of the other end', r.q[0] < 100 && r.q[1] < 100, r.q);
check("6: Pauli's X mirrors everything", r.mirror.every(Boolean), r.mirror);

// ---- 7, 8, 9
r = await ev(() => {
  const Q = QCAT, G = Q.Game, o = {}, B = Q.EB;
  const id = Object.keys(Q.LAWS).find(k => /expan|hubble/i.test(k + Q.LAWS[k].name)); o.id = id;
  const grow = laws => { lab(laws); Q.Player.x = 100; Q.Player.y = 100; Q.Bullets.fire(1100, 200, 0, 200, { life: 99 }); const v0 = Math.hypot(B.vx[0], B.vy[0]); frames(60); const v1 = Math.hypot(B.vx[0], B.vy[0]); frames(120); return Math.hypot(B.vx[0], B.vy[0]) / v1; };
  o.alone = grow([id]); o.both = grow([id, 'doppler']); o.dop = grow(['doppler']);
  return o;
});
check('7: the expansion adds up under Doppler too', r.alone > 1.5 && r.both > 1.4 && r.both / r.dop > 1.4, r);
r = await ev(() => {
  const Q = QCAT, o = {}; Q.Events.list.length = 0; lab([]); Q.Events.start('gflip'); o.ev = !!Q.Anom.on.gravity; Q.Anom.set(['gravity']); for (const v of Q.Events.list.slice()) v.dur = v.t = 0; for (let i = 0; i < 5; i++) { for (const v of Q.Events.list) { v.t = 1e9; } frames(2); } o.left = Q.Events.list.length; o.stays = !!Q.Anom.on.gravity;
  Q.Anom.set([]); Q.Events.start('gflip'); o.on = !!Q.Anom.on.gravity; for (let i = 0; i < 5; i++) { for (const v of Q.Events.list) v.t = 1e9; frames(2); } o.off = !Q.Anom.on.gravity;
  // Uncertainty: the same shake at 60, 120 and 240 steps a second
  const L = Q.LAWS.uncertainty, shake = hz => { const s = {}; L.start(s); Q.Player.vx = Q.Player.vy = 0; let sum = 0, a = [0, 0]; s.dp = 240; const N = 20000; for (let i = 0; i < N; i++) { L.update(s, 1 / hz); a[0] = a[1] = 0; L.acc(s, 0, 0, 1, a); L.acc(s, 0, 0, 2, a); L.acc(s, 0, 0, 0, a); sum += (a[0] / hz) ** 2; } return Math.sqrt(sum / N * hz); };
  o.shake = [shake(60), shake(120), shake(240)]; return o;
});
check("8: a passing gravity flip leaves the wave's own gravity alone, and still ends by itself", r.ev && r.stays && r.on && r.off, r);
check('9: Uncertainty shakes equally far at every frame rate', r.shake[1] > 0 && Math.abs(r.shake[0] / r.shake[1] - 1) < 0.05 && Math.abs(r.shake[2] / r.shake[1] - 1) < 0.05, r.shake);

// ---- 10, 11, 12
r = await ev(() => {
  const Q = QCAT, G = Q.Game, P = Q.Player, o = {}; lab([]); G.box = { x0: 700, y0: 400, x1: 1500, y1: 1000 }; P.x = 740; P.y = 700; let out = 0;
  for (let i = 0; i < 300; i++) { G.queueSpawn('electron', 700 + Math.random() * 120, 640 + Math.random() * 120); const s = G.spawns.pop(); if (s.x < 740 || s.x > 1460 || s.y < 440 || s.y > 960) out++; } o.out = out; G.box = null;
  lab([]); let n = 0; G.cue(0.3, () => n++); frames(20); G.state = 'paused'; for (let i = 0; i < 80; i++) G.frame(1 / 60); o.paused = n; G.state = 'playing'; frames(30); o.after = n; G.cue(0.1, () => n++); lab([]); frames(40); o.newRun = n;
  Q.debug.boss('slit'); G.bossDeath(G.boss); o.cues = G.cues.length;
  Q.UI.start(1, 'arcade', { diff: 'graduate' }); G.noRender = true; Q.debug.god(); for (let i = 0; i < 40 && Q.Director.phase !== 'wave'; i++) { G.card = null; frames(20); } Q.Anom.set(['zombie']); delete Q.Director.def.last; o.phase = Q.Director.phase; Q.Director.budget = 0; Q.Director.t = 9; G.enemies = []; G.spawns = []; Q.Anom.on.zombie.boxes = [{ x: 1500, y: 300, t: 0, dur: 9, type: 'electron' }]; frames(30); o.waits = Q.Director.phase; Q.Anom.on.zombie.boxes.length = 0; Q.PB.n = 0; G.enemies = []; frames(10); o.done = Q.Director.phase;
  return o;
});
check('10: arrivals stay inside a shrunken arena', r.out === 0, r.out);
check('11: late explosions wait during a pause and are forgotten by the next run', r.paused === 0 && r.after === 1 && r.newRun === 1 && r.cues > 0, r);
check("12: the wave waits for the last enemy's box", r.waits === r.phase && r.done !== r.phase, r);

// ---- QBism
r = await ev(() => { const Q = QCAT, G = Q.Game; lab([]); G.mult = 2; const was = Q.Mods.score, pts = m => { Q.Mods.score = m; const s = G.score; const won = G.addScore(1000, 0, 0, null, true); return [G.score - s, won]; }; const o = { full: pts(1), less: pts(0.75) }; Q.Mods.score = was; return o; });
check('QBism takes a quarter of every score', Math.abs(r.less[0] / r.full[0] - 0.75) < 0.001 && r.less[0] === r.less[1], r);

// ---- buttons
r = await ev(() => { const Q = QCAT, G = Q.Game; Q.UI.start(1, 'arcade', { diff: 'graduate' }); G.card = null; Q.UI.pause(); const $ = i => document.getElementById(i), o = { st: G.state }; $('b-restart').click(); const c = getComputedStyle($('b-restart')); o.red = [$('b-restart').textContent, c.backgroundColor, G.state]; $('b-quit').click(); o.quit = G.state; return o; });
check('Restart asks and turns red', r.st === 'paused' && /again/i.test(r.red[0]) && r.red[1] === 'rgb(200, 30, 58)' && r.red[2] === 'paused', r);
check('Quit goes to the title page in one press', r.quit === 'title', r);
r = await ev(() => Object.fromEntries(['QCAT4-eyJ2IjoxfQ==', 'hello', '', 'QCAT5-00FF'].map(c => [c, QCAT.Save.importCode ? QCAT.Save.importCode(c) : QCAT.Save.decode(c)])));
check('old, foreign, empty and broken save codes are refused with a reason', /old save code/.test(JSON.stringify(r['QCAT4-eyJ2IjoxfQ=='])) && /not a save code/.test(JSON.stringify(r.hello)) && /empty/.test(JSON.stringify(r[''])) && /changed, damaged/.test(JSON.stringify(r['QCAT5-00FF'])), r);
console.log(bad ? bad + ' FAILED' : 'ALL PASSED'); console.log('ERRORS:', errs.length ? errs.join('\n') : 'none');
await browser.close(); process.exit(bad || errs.length ? 1 : 0);
