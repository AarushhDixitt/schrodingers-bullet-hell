// Do the equations in 07c_gravity give what they should? Each is held against an answer that was worked out another way, and then momentum
// has to last. The same checks as Tachyon Edition's tests/gravity.cpp. Runs in the laboratory, without drawing.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), url = 'file://' + path.join(here, 'harness.html');
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + '  ' + info); };
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const p = await b.newPage({ viewport: { width: 1000, height: 640 } }), errs = []; p.on('pageerror', e => errs.push(e.message));
await p.goto(url); await p.waitForTimeout(600);
const r = await p.evaluate(() => {
  const { Game: G, Holes, Player: P, Gravity: g, Grid, Anom, Settings, debug, EB, PB } = QCAT, out = {}, c = g.C, rs = 17.3, TAU = 2 * Math.PI, deg = 180 / Math.PI; G.noRender = true;
  const lab = (...laws) => { debug.start(1, 'lab', {}); debug.god(true); Anom.set(laws); Holes.clear(); G.enemies.length = G.spawns.length = G.triads.length = 0; P.x = 1100; P.y = 700; P.vx = P.vy = 0; };
  const pass = (s, inp = {}) => { for (let t = 0; t < s - 1e-9; t += 1 / 120) { G.enemies.length = G.spawns.length = 0; EB.n = 0; P.coh = 100; P.invuln = 9; G.step(1 / 120, { mx: 0, my: 0, aim: { mode: 'point', x: 0, y: 0 }, ...inp }); } };
  const hole = (x, y, M) => { const h = Holes.add(x, y, M, { arrive: 0 }); h.born = 1; h.kickT = 1e9; h.jetT = 1e9; return h; };
  const source = (drag = 0) => { g.clear(); for (let i = 0; i < 400; i++) { g.begin(); g.tell(1, 0, 0, 0, 0, rs, rs * c * c / 2, drag, rs * 1.2, 20); g.end(1 / 60); } };
  lab();
  // light: the angle from the exact integral 2∫du/√(1/b² - u² + rs u³) - π
  out.light = [60, 100, 250].map(b => {
    let u1 = 1 / b; for (let i = 0; i < 60; i++) u1 = Math.sqrt(1 / (b * b) + rs * u1 ** 3); let sum = 0; const n = 20000;
    for (let i = 0; i < n; i++) { const q = (i + 0.5) / n * Math.PI / 2, u = u1 * Math.sin(q); sum += u1 * Math.cos(q) / Math.sqrt(Math.max(1e-18, 1 / (b * b) - u * u + rs * u ** 3)) * Math.PI / 2 / n; }
    source(); const v = [c, 0]; let x = -4000, y = b; while (Math.hypot(x, y) < 4100) { const k = g.shine(x, y, v, 1 / 120); x += v[0] * k / 120; y += v[1] * k / 120; }
    return [b, -Math.atan2(v[1], v[0]) * deg, (2 * sum - Math.PI) * deg];
  });
  { // an orbit turns on by itself, as Mercury's does. Compared with u'' = GM/h² - u + 3GMu²/c², in tiny steps
    const GM = rs * c * c / 2, r0 = 300, v0 = 0.8 * Math.sqrt(GM / r0), h = r0 * v0, dt = 1 / 960, v = [0, v0]; source(); let x = r0, y = 0, was = r0, turned = 0, a0 = 0, into = true, turns = 0;
    for (let i = 0; i < 200000 && !turns; i++) { const k = g.fly(x, y, v, 1, dt); x += v[0] * k * dt; y += v[1] * k * dt; const a = Math.atan2(y, x); let d = a - a0; if (d > Math.PI) d -= TAU; if (d < -Math.PI) d += TAU; turned += d; a0 = a; const q = Math.hypot(x, y); if (into && q > was) into = false; else if (!into && q < was) turns++; was = q; }
    let u = 1 / r0, w = 0, q = 0, back = false; for (;;) { const f = GM / (h * h) - u + 3 * GM * u * u / (c * c); w += f * 1e-4; u += w * 1e-4; q += 1e-4; if (!back && w < 0) back = true; if (back && w >= 0) break; }
    out.orbit = [(turned - TAU) * deg, (q - TAU) * deg];
  }
  { // two holes. Their exact answer slows light down by n = (1 + S)³/(1 - S), and light follows ∇ln n: that path in tiny steps, against the game's
    const apart = 160, big = 24, GM = big * c * c / 2, tell = at => { g.clear(); for (let i = 0; i < 400; i++) { g.begin(); at.forEach((y, k) => g.tell(k + 1, 0, y, 0, 0, big, GM, 0, big * 1.2, 20)); g.end(1 / 60); } };
    const game = b => { const v = [c, 0]; let x = -4000, y = b; while (x < 4000) { const k = g.shine(x, y, v, 1 / 240); x += v[0] * k / 240; y += v[1] * k / 240; } return -Math.atan2(v[1], v[0]) * deg; };
    let m = big; for (let i = 0; i < 50; i++) m = big / (1 + m / (4 * apart)); // each one's own, lighter mass
    const slope = (x, y) => { let S = 0, gx = 0, gy = 0; for (const q of [0, -apart]) { const dy = y - q, r = Math.hypot(x, dy), s = m / (4 * r); S += s; gx -= s * x / (r * r); gy -= s * dy / (r * r); } const k = 3 / (1 + S) + 1 / (1 - S); return [gx * k, gy * k]; };
    let x = -4000, y = 250, a = 0; const h = 0.5; while (x < 4000) { const [gx, gy] = slope(x + Math.cos(a) * h / 2, y + Math.sin(a) * h / 2); a += (gy * Math.cos(a) - gx * Math.sin(a)) * h; x += Math.cos(a) * h; y += Math.sin(a) * h; }
    const pull = (x, y) => { const o = [0, 0]; g.walker(o, x, y); return Math.hypot(...o); }, S = 2 * m / (2 * (80 - m / 2 + Math.sqrt(80 * 80 - 80 * m)));
    tell([0, -apart]); out.two = { light: game(250), exact: -a * deg, middle: pull(0, -80) / GM, clock: g.clock(0, -80), clock0: (1 - S) / (1 + S), far: pull(1100, -80) }; tell([0]); out.two.far /= 2 * pull(1100, 0);
  }
  out.pair = [20, 6000, 4e6].map(M => { // two holes side by side pull harder than one, but one cat still gets away
    lab(); const h1 = hole(700, 700, M), h2 = hole(700, 700, M), r = h1.L.rh, hold = () => [h1, h2].forEach((h, k) => Object.assign(h, { x: 700 - k * r * 7, y: 700, vx: 0, vy: 0, tvx: 0, tvy: 0, kickT: 1e9, jetT: 1e9 }));
    for (let i = 0; i < 120; i++) { hold(); pass(1 / 120); } P.x = 700 + r + 12; P.y = 700; P.vx = P.vy = 0; let near = 1e9; for (let i = 0; i < 480; i++) { hold(); pass(1 / 120, { mx: 1 }); near = Math.min(near, Math.hypot(P.x - 700, P.y - 700)); } return [M, r, near, P.x - 700]; });
  source(); out.clock = [g.clock(1.75 * rs, 0), Math.sqrt(1 - 1 / 1.75), g.clock(2000, 0)];
  source(g.spun(rs, 0.7)); { const a = [0, 0], q = [0, 0]; g.dragged(a, 100, 0); g.dragged(q, 200, 0); out.drag = [a[0], a[1], a[1] / q[1]]; }
  { lab(); const h = hole(600, 700, 1000); const hold = s => { for (let t = 0; t < s - 1e-9; t += 1 / 60) { Object.assign(h, { x: 600, y: 700, vx: 0, vy: 0 }); Holes.update(1 / 60); } }, pull = () => { const o = [0, 0]; g.walker(o, 1780, 700); return Math.abs(o[0]); }; hold(4); const before = pull(); Holes.list.length = 0; hold(0.9); const still = pull(); hold(0.2); out.news = [before, still, pull()]; }
  { // a merger
    lab(); hole(1000, 700, 6e4); hole(1200, 700, 5.5e4); P.x = 200; P.y = 1300; let along = 0, across = 0, far = 0, top = 0, wob = 0, speed = 0;
    for (let i = 0; i < 600; i++) { Holes.update(1 / 60); if (!g.waves.length) continue; g.ripple(1500, 700); along = Math.max(along, Math.abs(g.wx)); across = Math.max(across, Math.abs(g.wy)); speed = Math.max(speed, Math.abs(g.wvy)); g.ripple(2000, 700); far = Math.max(far, Math.abs(g.wy)); top = Math.max(top, g.height(1500, 700)); if (Holes.list[0]) wob = Math.max(wob, Math.hypot(Holes.list[0].wobX, Holes.list[0].wobY)); }
    out.wave = { along, across, far, top, speed, wob, n: Holes.list.length, turns: Holes.list[0].turns, round: Math.hypot(Holes.list[0].wobX, Holes.list[0].wobY), left: g.waves.length };
  }
  { lab(); const h = hole(200, 700, 1000); h.kickT = 0; let top = 0; for (let i = 0; i < 1800; i++) { Holes.update(1 / 60); top = Math.max(top, Math.hypot(h.vx, h.vy)); } out.wall = [top, h.L.drift * 1.3]; } // a hole near the wall isn't flung across the arena
  { lab('newton3'); for (const q of P.branches) q.fireT = 1e9; P.x = 300; P.y = 300; pass(0.4, { mx: 1, my: 0.6 }); const v0 = Math.hypot(P.vx, P.vy); pass(1.5); const v1 = Math.hypot(P.vx, P.vy);
    lab('newton3', 'tunnel'); for (const q of P.branches) q.fireT = 1e9; pass(30, { mx: 1 }); out.drift = [v0, v1, P.vx, c]; }
  lab(); out.clean = [g.sources.length, g.waves.length, Holes.list.length];
  return out;
});
const f = n => n.toFixed(2);
for (const [b, got, exact] of r.light) ok(`light ${b} units off the middle is bent as far as the exact path`, Math.abs(got / exact - 1) < (b < 80 ? 0.12 : 0.06), `${f(got)}° exactly ${f(exact)}°`);
ok("an orbit turns on by itself, like Mercury's", Math.abs(r.orbit[0] / r.orbit[1] - 1) < 0.1, `${f(r.orbit[0])}° exactly ${f(r.orbit[1])}°, Newton 0°`);
ok('two holes bend light as the exact answer says', Math.abs(r.two.light / r.two.exact - 1) < 0.02, `${f(r.two.light)}° exactly ${f(r.two.exact)}°`);
ok('between two holes the pulls cancel and clocks run at (1 - S)/(1 + S)', r.two.middle < 1e-9 && Math.abs(r.two.clock - r.two.clock0) < 1e-3, f(r.two.clock));
ok('together they weigh a little less than apart', r.two.far < 1 && r.two.far > 0.925, f(r.two.far));
ok('one cat gets away from two holes side by side', r.pair.every(([, R, near, x]) => near > R && x > R * 3 + 100), JSON.stringify(r.pair.map(q => q.map(Math.round))));
ok('clocks run slower near a hole', Math.abs(r.clock[0] - r.clock[1]) < 1e-6 && r.clock[2] > 0.99, r.clock.map(f).join(' '));
ok('a turning hole takes space along', r.drag[1] > 0 && Math.abs(r.drag[0]) < 1e-9 && Math.abs(r.drag[2] - 4) < 1e-6, r.drag.map(f).join(' '));
ok('a hole that vanishes is felt until the news arrives', r.news[1] > r.news[0] * 0.8 && r.news[2] === 0, r.news.map(f).join(' '));
ok("a merger's wave moves things across its way, not along, and fades", r.wave.across > 3 && r.wave.along < r.wave.across * 0.25 && r.wave.far < r.wave.across * 0.7, JSON.stringify(r.wave));
ok('the new hole turns, wobbles, and is round in the end', r.wave.n === 1 && r.wave.turns > 0.6 && r.wave.wob > 0.1 && r.wave.round < 0.01);
ok('a hole near the wall is not flung away', r.wall[0] < r.wall[1], r.wall.map(f).join(' '));
ok('nothing slows the cats down but a push', Math.abs(r.drift[1] / r.drift[0] - 1) < 1e-3, r.drift.map(f).join(' ')); ok('and nothing is faster than light', r.drift[2] < r.drift[3] && r.drift[2] > 0.9 * r.drift[3], r.drift.map(f).join(' '));
ok('a new run starts with nothing left over', r.clean.join() === '0,0,0', r.clean.join()); ok('no errors', !errs.length, errs.join(' | '));
await b.close(); console.log(bad ? bad + ' failed' : 'gravity: all passed'); process.exit(bad ? 1 : 0);
