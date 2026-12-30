// The Three-Body Problem: do its suns really follow Newton, are the set pieces fair, and does nothing jump or leave the arena?
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url); const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const url = 'file://' + path.join(path.dirname(fileURLToPath(import.meta.url)), 'harness.html'); let bad = 0;
const ok = (name, pass, info) => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + '  ' + JSON.stringify(info)); };
const b = await chromium.launch(), p = await b.newPage({ viewport: { width: 1000, height: 640 } }), errs = []; p.on('pageerror', e => errs.push(e.message)); await p.goto(url); await p.waitForTimeout(600);
const r = await p.evaluate(() => {
  window.requestAnimationFrame = () => 0; let seed = 5; Math.random = () => (seed = seed * 16807 % 2147483647) / 2147483647;
  const Q = QCAT, G = Q.Game, P = Q.Player, S = Q.SUNS, o = {}, W = 2200, H = 1400, Y = H / 2 - 50; G.noRender = true;
  const sun = q => ({ x: q[0], y: q[1], vx: q[2], vy: q[3] }), gap = (B, i, j) => Math.hypot(B[i].x - B[j].x, B[i].y - B[j].y);
  const energy = B => B.reduce((a, q) => a + (q.vx ** 2 + q.vy ** 2) / 2, 0) - S.GM * (1 / gap(B, 0, 1) + 1 / gap(B, 0, 2) + 1 / gap(B, 1, 2));
  { const B = S.SLING.map(sun), e0 = energy(B); let near = 1e9; for (let i = 0; i < 180; i++) { S.fly(B, 1 / 60); near = Math.min(near, gap(B, 0, 1), gap(B, 0, 2), gap(B, 1, 2)); } o.energy = [energy(B) / e0, near, Math.hypot(...['vx', 'vy'].map(k => B.reduce((a, q) => a + q[k], 0)))]; }
  { const E = S.eight(), T = 6.32591398 * Math.sqrt(S.EIGHT ** 3 / S.GM), B = E[0].map(sun); let off = 0; for (let i = 0; i < 240; i++) S.fly(B, T / 240); B.forEach((q, k) => { off = Math.max(off, Math.hypot(q.x - E[0][k][0], q.y - E[0][k][1])); }); o.eight = [T, off]; }
  { const B = S.line(0.4).map(sun); let off = 0; for (let i = 0; i < 360; i++) { S.fly(B, 1 / 60); const a = Math.atan2(B[2].y - B[0].y, B[2].x - B[0].x); off = Math.max(off, Math.abs(Math.sin(a) * (B[1].x - B[0].x) - Math.cos(a) * (B[1].y - B[0].y)), Math.abs(gap(B, 0, 2) - 2 * S.LINE)); } o.line = off; }
  const lab = (diff = 0) => { Q.debug.start(0, 'lab'); Q.debug.god(true); G.removeBoss(); const b = G.spawnBoss('threebody', 0); Q.Director.phase = 'boss'; G.state = 'playing'; for (let i = 0; i < 150; i++) G.frame(1 / 60); return b; };
  o.throws = [[300, 300], [1900, 1100], [1100, 1250], [1900, 200], [500, 900], [1100, 250]].map(([x, y]) => { // the cat stands still: the thrown sun comes to it, and says so long before
    const b = lab(); P.x = x; P.y = y; b.atk = null; b.stage = b.sling = b.ejA = null; const D = Q.BOSS_DEFS.threebody.atk.sling; if (D.start) D.start(b); b.atk = 'sling'; b.at = 0; b.dur = D.dur; let near = 1e9, warned = 0, hitAt = 0, fast = 0;
    for (let i = 0; i < 300 && b.atk === 'sling'; i++) { P.x = x; P.y = y; G.frame(1 / 60); const s = b.sling; if (!s) continue; const q = b.bodies[s.who.indexOf(S.THROWN)]; if (s.t < 0) warned += 1 / 60; else { const d = Math.hypot(q.x - x, q.y - y); if (d < near) { near = d; hitAt = s.t; } fast = Math.max(fast, Math.hypot(q.vx, q.vy)); } }
    return [Math.round(near), +warned.toFixed(1), +hitAt.toFixed(1), Math.round(fast)]; });
  { const b = lab(); let last = null, step = 0, out = 0, open = 0, n = 0, opens = 0, was = false; const seen = {}; for (let i = 0; i < 60 * 240; i++) { b.hp = b.maxHp * (i < 7200 ? 0.9 : 0.2); G.lives = 9; G.frame(1 / 60); if (b.atk) seen[b.atk] = 1; if (last) b.bodies.forEach((q, k) => { step = Math.max(step, Math.hypot(q.x - last[k][0], q.y - last[k][1]) * 60); }); last = b.bodies.map(q => [q.x, q.y]); if (b.bodies.some(q => !(q.x >= 89 && q.x <= W - 89 && q.y >= 89 && q.y <= H - 89))) out++; n++; if (b.tidal) { open++; if (!was) opens++; } was = !!b.tidal; } o.long = { step: Math.round(step), out, open: +(open / n).toFixed(2), opens, seen: Object.keys(seen).sort().join() }; }
  return o;
});
ok('energy and momentum last through a slingshot', Math.abs(r.energy[0] - 1) < 0.02 && r.energy[2] < 1, r.energy);
ok('the slingshot is a close pass, and the two do not touch', r.energy[1] > 60 && r.energy[1] < 90, r.energy[1]);
ok('the figure-eight comes back to where it began, by gravity alone', r.eight[1] < 3, r.eight);
ok('three in a line stay in a line for six seconds', r.line < 1, r.line);
ok('the thrown sun flies through where the cat was', r.throws.every(t => t[0] < 60), r.throws);
ok('its dashed line is there for more than two seconds first', r.throws.every(t => t[1] >= 1.9), r.throws.map(t => t[1]));
ok('no sun jumps, and none leaves the arena, in four minutes', r.long.step < 2400 && r.long.out === 0, r.long);
ok('they are weak between 35 and 65% of the time', r.long.open > 0.35 && r.long.open < 0.65, r.long.open);
ok('no errors', !errs.length, errs); await b.close(); console.log(bad ? bad + ' failed' : 'suns: all passed'); process.exit(bad ? 1 : 0);
