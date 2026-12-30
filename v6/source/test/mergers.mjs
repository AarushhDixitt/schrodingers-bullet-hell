// Black holes that merge: nobody jumps, momentum lasts, waves carry off as much energy as Peters and Mathews say, the countdown is about right,
// three of them and very unequal ones find each other, also across the edges, and there is time to fold. Runs in the laboratory, without drawing.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), url = 'file://' + path.join(here, 'harness.html');
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + '  ' + info); };
const b = await chromium.launch(), p = await b.newPage({ viewport: { width: 1000, height: 640 } }), errs = []; p.on('pageerror', e => errs.push(e.message));
await p.goto(url); await p.waitForTimeout(600);
const r = await p.evaluate(() => {
  const { Game: G, Holes: H, Player: P, Gravity: g, Anom, debug } = QCAT, out = {}, dt = 1 / 120, W = 2200, HH = 1400; G.noRender = true;
  const lab = (...laws) => { debug.start(1, 'lab', {}); debug.god(true); Anom.set(laws); H.clear(); G.enemies.length = G.spawns.length = 0; P.x = 100; P.y = 100; G.stats.mergers = 0; };
  const hole = (x, y, M, vx = 0, vy = 0) => { const h = H.add(x, y, M, { arrive: 0 }); h.born = 1; h.kickT = 1e9; h.jetT = 1e9; Object.assign(h, { vx, vy, tvx: vx, tvy: vy }); return h; };
  // runs until they are one, and looks at every step
  const run = (most, wrap) => {
    const o = { t: 0, jump: 0, told: null, left: null, warn: null, off: 0, out: 0 }, was = new Map(); let n = G.stats.mergers || 0; o.warns = [];
    while (o.t < most) {
      const before = H.pairs.map(q => [q, q.left]); H.update(dt); o.t += dt;
      for (const q of H.pairs) if (q.born0 === undefined) { q.born0 = o.t; q.guess = q.left; if (o.told === null) { o.told = o.t; o.left = q.left; } }
      for (const h of H.list) { const k = was.get(h); if (k) { let dx = h.x - k[0], dy = h.y - k[1]; if (wrap) { dx -= W * Math.round(dx / W); dy -= HH * Math.round(dy / HH); } o.jump = Math.max(o.jump, Math.hypot(dx, dy) / dt / g.C); } was.set(h, [h.x, h.y]); if (!wrap && (h.x < 0 || h.x > W || h.y < 0 || h.y > HH)) o.out++; }
      if ((G.stats.mergers || 0) > n) { n = G.stats.mergers; for (const [q] of before) if (!H.list.includes(q.a) && !H.list.includes(q.b)) { o.warns.push(o.t - q.born0); o.guess = q.guess; } if (H.list.length < 2) break; }
    }
    o.n = H.list.length; o.m = n; return o;
  };
  out.pairs = [[1.8, 1.5], [30, 30], [60, 20], [6000, 20], [6e4, 5.5e4], [1e6, 10]].map(([m1, m2]) => { lab(); H.twins(1100, 700, m1, m2); const o = run(40); return { who: m1 + ' + ' + m2, ...o }; });
  { // momentum: two of them alone, while they circle, and into the new hole (equal masses give no recoil)
    lab(); const [a, b] = H.twins(1100, 700, 30, 30); for (const h of [a, b]) { h.vx += 40; h.vy -= 25; } let worst = 0; const drift = H.wander; H.wander = () => {}; // without the drift, which pushes from outside
    while (H.list.length > 1) { H.fall(dt); if (H.list.length > 1) worst = Math.max(worst, Math.hypot((a.vx + b.vx) / 2 - 40, (a.vy + b.vy) / 2 + 25)); } H.wander = drift; out.still = [worst, H.list[0].vx, H.list[0].vy];
  }
  { // the waves against the formula: 30 + 30 suns at a wide circle, no gas, one second
    lab(); const { GAS, WIDEST } = H; H.GAS = 0; const a = hole(0, 0, 30), b = hole(0, 0, 30), s = a.L.rh * 2, d = s * 4, GM = H.RS * s * g.C ** 2 / 2, v = Math.sqrt(GM / d) * 1; a.x = 1100 - d / 2; b.x = 1100 + d / 2; a.y = b.y = 700; a.vy = -v / 2; b.vy = v / 2;
    const L0 = d * v, L = () => (b.x - a.x) * (b.vy - a.vy) - (b.y - a.y) * (b.vx - a.vx); let want = 1; for (let i = 0; i < 60; i++) { const r = Math.hypot(b.x - a.x, b.y - a.y), vx = b.vx - a.vx, vy = b.vy - a.vy, v2 = vx * vx + vy * vy, in2 = ((b.x - a.x) * vx + (b.y - a.y) * vy) ** 2 / r / r; want -= want * H.LOSS * 8 / 15 * 0.25 * GM ** 3 / (g.C ** 5 * r ** 4) * (12 - 11 * in2 / v2) * dt; H.fall(dt); }
    out.lost = [1 - L() / L0, 1 - want]; H.GAS = GAS;
  }
  { lab(); hole(700, 700, 30); hole(1400, 620, 30); hole(1000, 1100, 60); out.three = run(60); }
  { lab('tunnel'); hole(2150, 700, 30, 0, -40); hole(120, 700, 30, 0, 40); out.edge = run(30, true); const h = H.list[0]; out.edge.x = h.x; }
  { lab(); H.twins(1100, 700, 340, 300); for (let i = 0; i < 120; i++) H.update(dt); QCAT.LAWS.pauli.apply('X'); const s = H.sense; out.mirror = { s, ...run(30) }; }
  { lab(); H.twins(1100, 700, 30, 30, { life: 1.5 }); const o = run(20); for (let i = 0; i < 300; i++) H.update(dt); out.life = [o.m, H.list.length]; } // an event's holes don't leave in the middle of a merger
  { lab(); const [a, b] = H.twins(1100, 700, 30, 30); for (let i = 0; i < 180; i++) H.update(dt); b.fade = 0.5; const n = H.pairs.length; for (let i = 0; i < 240; i++) H.update(dt); out.gone = [n, H.pairs.length, H.list.length, a.pair]; }
  { // as they come in a run: the holes of the law, wherever they drift
    const warns = []; let merged = 0, most = 0, stuck = 0, jump = 0; const R = (a, b) => 10 ** (a + Math.random() * (b - a));
    for (let k = 0; k < 24; k++) { lab(); (k % 2 ? [R(2.3, 3.6), R(0.25, 0.42)] : [R(3.8, 4.9), R(1, 1.9), R(0.6, 1)]).forEach((M, i) => H.spawn({ M, arrive: 0.1 + i })); most += H.list.length - 1; const o = run(45); merged += o.m; warns.push(...o.warns); jump = Math.max(jump, o.jump); stuck += H.pairs.filter(q => 45 - q.born0 > 25).length; }
    warns.sort((a, b) => a - b); out.wild = { merged, most, stuck, jump, least: warns[0], low: warns[Math.floor(warns.length * 0.15)], mid: warns[warns.length >> 1], high: warns[warns.length - 1] };
  }
  lab(); out.clean = [H.pairs.length, H.list.length]; return out;
});
const f = n => n === null || n === undefined ? '-' : n.toFixed(2);
for (const o of r.pairs) ok(`${o.who} suns become one`, o.m && o.n === 1 && o.jump < 0.62 && o.warns[0] > 1.4 && o.warns[0] < 9 && !o.out, `after ${f(o.warns[0])} s, the countdown began at ${f(o.guess)}, fastest ${f(o.jump)} c`);
ok('the countdown is about right', r.pairs.every(o => Math.abs(o.guess / o.warns[0] - 1) < 0.25));
ok('both together keep their momentum, and so does the new hole', r.still[0] < 0.01 && Math.hypot(r.still[1] - 40, r.still[2] + 25) < 0.5, r.still.map(f).join(' '));
ok('waves take as much as the formula says', Math.abs(r.lost[0] / r.lost[1] - 1) < 0.05, r.lost.map(x => x.toFixed(4)).join(' '));
ok('three holes become one', r.three.n === 1 && r.three.m === 2 && r.three.jump < 0.65, `after ${f(r.three.t)} s, fastest ${f(r.three.jump)} c`);
ok('across the edge', r.edge.n === 1 && r.edge.jump < 0.62 && r.edge.x >= 0 && r.edge.x <= 2200 && (r.edge.x > 1700 || r.edge.x < 500), `at x = ${f(r.edge.x)}`);
ok('a mirrored pair goes on the other way round', r.mirror.s === -1 && r.mirror.n === 1 && r.mirror.jump < 0.65, f(r.mirror.t));
ok('a merger you were told about still happens when its time is up, then the hole leaves', r.life[0] === 1 && r.life[1] === 0, r.life.join());
ok('a pair that loses one is forgotten', r.gone[0] === 1 && r.gone[1] === 0 && r.gone[2] === 1 && r.gone[3] === null, r.gone.join());
ok('in a run they find each other, never get stuck, and leave time to fold', r.wild.merged >= r.wild.most * 0.4 && !r.wild.stuck && r.wild.jump < 0.75 && r.wild.least > 0.9 && r.wild.low > 1.4 && r.wild.high < 14, JSON.stringify(r.wild));
ok('a new run starts without them', r.clean.join() === '0,0'); ok('no errors', !errs.length, errs.join(' | '));
await b.close(); console.log(bad ? bad + ' failed' : 'mergers: all passed'); process.exit(bad ? 1 : 0);
