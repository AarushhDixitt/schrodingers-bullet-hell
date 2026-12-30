// Mass: heavy things fall into black holes fastest, the bigger a hole the fewer cats can outrun it, an elite tears free, and the
// space-bending setting does what it says. Everything runs in the laboratory, without drawing.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), url = 'file://' + path.join(here, 'harness.html');
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + (info !== '' ? '  ' + info : '')); };
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const p = await b.newPage({ viewport: { width: 1000, height: 640 } }), errs = [];
p.on('pageerror', e => errs.push(e.message));
await p.goto(url); await p.waitForTimeout(600);
const r = await p.evaluate(() => {
  const { Game: G, Holes, Player: P, Mass, Fields, Settings, EB, PB, debug } = QCAT, X = 1200, Y = 900, out = {};
  G.noRender = true;
  let hole;
  const stage = (M, away) => {
    debug.start(1, 'lab', {}); debug.god(true); QCAT.Anom.set([]); Holes.clear(); G.enemies.length = G.spawns.length = G.triads.length = 0;
    hole = M ? Holes.add(X, Y, M, { arrive: 0 }) : null; if (hole) { hole.born = 1; for (let i = 0; i < 200; i++) Holes.tell(1 / 60); } P.x = X + away; P.y = Y; // the news of it has to arrive first
  };
  // one step with the hole and the cats held where they are
  const step = (hold = true) => { if (hole) Object.assign(hole, { x: X, y: Y, vx: 0, vy: 0, kickT: 1e9 }); EB.n = PB.n = 0; const x = P.x, y = P.y; G.frame(1 / 60); if (hold) Object.assign(P, { x, y, vx: 0, vy: 0 }); };
  const dist = e => Math.hypot(e.x - X, e.y - Y);
  // how far each thing is dragged in 4.5 seconds, starting 600 px from a 20-sun hole, with the cats on the far side
  const fall = make => { stage(20, 1200); const e = make(); const d0 = dist(e); for (let i = 0; i < 270 && !e.dead; i++) step(); return e.dead ? d0 : d0 - dist(e); };
  const at = (t, o) => () => G.addEnemy(t, X + 600, Y, o);
  out.fall = Object.fromEntries(['electron', 'proton', 'professor', 'titan'].map(t => [t, Math.round(fall(at(t)))]));
  // pairs and triads ride on a shared body: with the hole gone they come at the cats, with it they fall
  const group = type => { const run = M => { stage(M, 700); G.spawns.push({ type, x: X + 260, y: Y, t: 0, dur: 0.01, delay: 0, opts: {}, by: null }); step(); const c = G.enemies[0].rides, x0 = c.x; for (let i = 0; i < 70; i++) step(); return c.x - x0; }; return [run(0), run(60)].map(Math.round); };
  out.triad = group('@triad'); out.mirror = group('@mirror');
  // cats: more of them, more pull
  stage(1e5, 300); const pull = (n, x) => { Fields.begin(); return Math.abs(Fields.accel(x, Y, 0, Mass.cats(n))[0]); };
  out.cats = [1, 4, 16, 256].map(n => +(pull(n, X + 300) / pull(1, X + 300)).toFixed(2));
  // running away from a hole, `inside` px within the circle in which it holds 16 cats: how far they get before a cat is swallowed (null: one was)
  const flee = (M, nq, inside, foldAt, dash) => {
    stage(M, 1000); while (P.nq < nq) { P.splitCd = 0; P.coh = 100; if (!P.split()) break; }
    P.x = X + Math.max(150, Holes.reach(hole, 16, 425)) - inside; P.vx = P.vy = 0; if (dash) { P.steer = [1, 0]; P.dashCd = 0; P.coh = 60; P.dash(); } const x0 = P.x, hit = P.hit; let eaten = false; P.hit = () => { eaten = true; };
    for (const b of P.branches) { b.px = P.x + b.ox; b.py = P.y + b.oy; b.grace = 0; }
    for (let i = 0; i < 150 && !eaten; i++) { Object.assign(hole, { x: X, y: Y, vx: 0, vy: 0 }); Fields.begin(); if (i === foldAt) P.fold(); P.coh = 60; P.update(1 / 60, { mx: 1, my: 0, aim: { mode: 'point', x: 0, y: 0 } }); }
    P.hit = hit; return eaten ? null : Math.round(P.x - x0);
  };
  out.holds = [1.2, 20, 343, 5870, 1e5, 4e6].map(M => Math.round(Mass.holds(M)));
  out.one = [20, 1000, 1e5, 4e6].map(M => flee(M, 0, 60)); out.few = [flee(8, 4, 20), flee(200, 3, 20), flee(4000, 2, 20), flee(5e4, 1, 20)]; out.held = [flee(25, 4, 10), flee(400, 3, 40), flee(7000, 2, 80), flee(2e5, 1, 130)]; out.dash = [flee(400, 3, 12, -1, true), flee(400, 3, 90, -1, true)]; out.fold = [20, 100, 1e5, 4e6].map(M => flee(M, 4, 10, 30));
  // an elite in a hole (a Titan without its Anchor, which could fall in first and end it): part of its health, then free, and the hole is heavier by what it lost
  stage(20, 900); const el = G.addEnemy('titan', X, Y, {}); el.made = true; let n = 0; while (!(el.loose > 0) && n++ < 400) step();
  out.elite = { lost: +(1 - el.hp / el.maxHp).toFixed(2), sec: +(n / 60).toFixed(1) }; const d1 = dist(el); for (let i = 0; i < 40; i++) step(); out.elite.away = Math.round(dist(el) - d1); out.elite.M = Math.round(hole.M);
  // the Higgs field makes everything with mass heavier, light it leaves alone
  stage(20, 900); const hg = G.addEnemy('higgs', X + 500, Y, {}); hg.t = 1; Fields.begin(); const a = (k, neutral) => { if (k < 2) return Math.hypot(...Fields.accel(X + 450, Y, k, 1, neutral)); Fields.flown(X + 450, Y, k, 0, 300, 1, 1 / 60, neutral); return Math.abs(Fields.v[0]); }; /* bullets fly freely */ const inside = [a(0), a(1), a(2), a(3), a(3, true)]; hg.dead = true; Fields.begin(); const plain = [a(0), a(1), a(2), a(3), a(3, true)];
  out.higgs = inside.map((v, i) => +(v / plain[i]).toFixed(2));
  // weights: everything has one, by the one rule, and in the order of the real ones
  const { WEIGHS, UNREAL } = Mass, defs = [...Object.entries(QCAT.ET), ...Object.entries(QCAT.BOSS_DEFS)], order = Object.keys(WEIGHS).sort((a, b) => WEIGHS[a] - WEIGHS[b]);
  out.weights = { none: defs.filter(([k, d]) => !(WEIGHS[k] || UNREAL[k]) || d.mass !== Mass.of(k)).map(d => d[0]), unused: [...order, ...Object.keys(UNREAL)].filter(k => !defs.some(d => d[0] === k)), wrong: order.filter((k, i) => i && Mass.of(k) < Mass.of(order[i - 1])), bosses: Object.keys(QCAT.BOSS_DEFS).filter(k => { const e = G.spawnBoss(k, 0, 1), m = e.mass; G.removeBoss(); return m !== Mass.of(k); }), light: order.map(k => k + ' ' + Mass.of(k)).join(', ') };
  // how fast a fold throws them
  out.thrown = Object.fromEntries(['neutrino', 'electron', 'proton', 'lead', 'professor'].map(t => { stage(0, 0); P.x = X; const e = G.addEnemy(t, X + 60, Y, {}); e.t = 5; e.hp = e.maxHp = 1e6; e.vx = e.vy = 0; G.foldBlast(X, Y, 2); return [t, Math.round(e.vx)]; }));
  // the setting
  stage(60, 500); for (const [t, x] of [['titan', 700], ['turret', 300], ['electron', 520], ['darkmatter', 600], ['neutronstar', 640]]) G.addEnemy(t, X + x, Y + 90, {}).t = 5; P.x = X + 500; G.frame(1 / 60);
  const lens = bend => { Settings.bend = bend; const P_ = []; const o = { lenses: P_ }; Holes.post(o); return [Mass.lenses(o.lenses).length + o.holes.length, Mass.wells([]).length]; };
  out.bend = { all: lens('all'), dense: lens('dense'), holes: lens('holes'), off: lens('off') }; Settings.bend = 'all';
  const near = Mass.tide(X + 45, Y), far = Mass.tide(X + 900, Y); out.tide = [near && +near[0].toFixed(2), far];
  // every boss makes a dent of its own size, and only black holes light the lines up in full
  out.dents = Object.keys(QCAT.BOSS_DEFS).map(k => { stage(0, 0); const e = G.spawnBoss(k, 0, 1); e.t = 5; const w = Mass.wells([]); G.removeBoss(); return [k, w.length, Math.round(w[0]?.[3]), w[0]?.[8]]; });
  // neutron stars, quasars and magnetars pull a little: a star held at (X, Y), and what happens near it
  const STARS = ['neutronstar', 'quasar', 'magnetar'], star = (t, away) => { stage(0, away); const e = G.addEnemy(t, X, Y, {}); e.t = 5; return e; }, run = (nq, t) => {
    star(t, 70); while (P.nq < nq) { P.splitCd = 0; P.coh = 100; if (!P.split()) break; }
    P.x = X + 70; P.y = Y; P.vx = P.vy = 0; Fields.begin(); for (let i = 0; i < 90; i++) { P.coh = 60; P.update(1 / 60, { mx: 1, my: 0, aim: { mode: 'point', x: 0, y: 0 } }); } return Math.round(P.x - X - 70);
  };
  out.star = Object.fromEntries(STARS.map(t => {
    star(t, 150); P.vx = P.vy = 0; Fields.begin(); const still = n => Math.round(Math.abs(Fields.accel(X + 150, Y, 0, Mass.cats(n))[0]) / 13);
    const drift = [still(1), still(16)], far = Math.round(Math.abs(Fields.accel(X + Mass.far(G.enemies[0].mass) + 5, Y, 0, 1)[0]));
    const drag = who => { const e = star(t, 900), q = G.addEnemy(who, X + 150, Y, {}); q.t = 5; const b = Fields.accel(q.x, q.y, 1, Mass.enemy(q)); return Math.round(Math.abs(b[0]) / (q.drag || 1.5)); };
    // enemy bullets: one passes 100 px from it, one 300 px away, one leaves from its centre. [degrees turned, speed]
    const shot = (x, y, vx) => { star(t, 900); EB.n = 0; Fields.begin(); QCAT.Bullets.fire(x, y, vx, 0, { col: 1, r: 6.5, life: 9 }); for (let i = 0; i < 180; i++) QCAT.Bullets.move(EB, 1 / 60); const v = [EB.vx[0], EB.vy[0]]; EB.n = 0; return [Math.round(Math.abs(Math.atan2(v[1], v[0])) * 180 / Math.PI), Math.round(Math.hypot(...v))]; };
    return [t, { drift, far, electron: drag('electron'), titan: drag('titan'), pass: shot(X - 300, Y + 100, 200), wide: shot(X - 300, Y + 300, 200), own: shot(X, Y, 200), run: [0, 2, 4, 8].map(nq => run(nq, t)) }];
  }));
  return out;
});
const f = r.fall;
ok('heavier things fall faster', f.electron < f.proton && f.proton < f.professor && f.professor < f.titan, JSON.stringify(f));
const w = r.weights; console.log('     ' + w.light);
ok('every enemy and boss has a weight, in the order of the real ones', !w.none.length && !w.unused.length && !w.wrong.length && !w.bosses.length, JSON.stringify([w.none, w.unused, w.wrong, w.bosses]));
ok('a fold throws light things further, but nothing out of the arena', r.thrown.neutrino === 1200 && r.thrown.electron === 1000 && r.thrown.proton === 300 && r.thrown.professor === 64, JSON.stringify(r.thrown));
ok('quark triads and mirror pairs are pulled too', r.triad[1] < r.triad[0] - 40 && r.mirror[1] < r.mirror[0] - 40, JSON.stringify([r.triad, r.mirror]));
ok('more cats are pulled harder, up to a limit', r.cats[1] > 1.3 && r.cats[2] > r.cats[1] && r.cats[3] < 3, r.cats.join(' '));
ok('the bigger the hole, the fewer cats can outrun it', r.holds.join() === '32,16,8,4,2,2', r.holds.join(' '));
ok('one cat can run away from any hole', r.one.every(d => d > 60), JSON.stringify(r.one));
ok('16, 8, 4 and 2 cats can run away from a hole that is small enough', r.few.every(d => d > 60), JSON.stringify(r.few));
ok('... and not from one that is too big', r.held.every(d => d === null), JSON.stringify(r.held));
ok('a dash gets them out near the edge, but not from deep inside', r.dash[0] > 60 && r.dash[1] === null, JSON.stringify(r.dash));
ok('folding half a second after a hole takes hold gets them out', r.fold.every(d => d > 0), JSON.stringify(r.fold));
ok('a hole takes a bite out of an elite, which then tears free', Math.abs(r.elite.lost - 0.4) < 0.04 && r.elite.away > 60 && r.elite.M === 25, JSON.stringify(r.elite));
ok('the Higgs field adds mass, but not to light', r.higgs.join() === '1.6,1.6,1,1.6,1', r.higgs.join(' '));
ok('space bending: everything heavy, elites and bosses, neutron stars too, black holes only (dark matter keeps its lens), off', JSON.stringify(r.bend) === '{"all":[5,5],"dense":[3,2],"holes":[2,1],"off":[1,0]}', JSON.stringify(r.bend));
ok('every boss bends space, one dent for each body, without lighting up the grid as a hole does', r.dents.every(([k, n, w, glow]) => n === (k === 'threebody' ? 3 : 1) && w > 50 && w < 125 && glow * w * w < 1500), JSON.stringify(r.dents));
const [ns, qs, mg] = ['neutronstar', 'quasar', 'magnetar'].map(k => r.star[k]), all = [ns, qs, mg]; for (const k in r.star) console.log('     ' + k + ' ' + JSON.stringify(r.star[k]));
ok('quasars pull hardest, magnetars as hard as neutron stars, and only as far as their ring', qs.drift[0] > ns.drift[0] && ns.drift[0] === mg.drift[0] && mg.drift[0] > 5 && all.every(a => a.far === 0));
ok('any number of cats can run away from them', all.every(a => a.run.every(d => d > 60)), JSON.stringify(all.map(a => a.run)));
ok('they tug at other enemies, the heavier ones more', all.every(a => a.electron > 3 && a.titan > a.electron && a.titan < 160), JSON.stringify(all.map(a => [a.electron, a.titan])));
ok('enemy bullets turn a little close by, at the same speed, and their own fly straight', all.every(a => a.pass[0] >= 4 && a.pass[0] <= 25 && a.pass[1] === a.own[1] && a.wide[0] === 0 && a.own[0] === 0), JSON.stringify(all.map(a => [a.pass, a.wide, a.own])));
ok('things stretch near a hole and not far away', r.tide[0] > 1.3 && r.tide[1] === null, JSON.stringify(r.tide));
ok('no errors', !errs.length, errs.join(' | '));
await b.close(); console.log(bad ? bad + ' failed' : 'mass: all passed'); process.exit(bad ? 1 : 0);
