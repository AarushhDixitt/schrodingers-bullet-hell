// Mass: heavy things fall into black holes fastest, a cat can always climb out, an elite tears free, and the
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
    hole = M ? Holes.add(X, Y, M, { arrive: 0 }) : null; if (hole) hole.born = 1; P.x = X + away; P.y = Y;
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
  // cats: more of them, more pull; and full speed always gets them out, from any distance
  stage(1e5, 300); const pull = (n, x) => { Fields.begin(); return Math.abs(Fields.accel(x, Y, 0, Mass.cats(n))[0]); };
  out.cats = [1, 4, 16, 256].map(n => +(pull(n, X + 300) / pull(1, X + 300)).toFixed(2));
  out.escape = [80, 110, 160, 260].map(d => { stage(1e5, d); while (P.nq < 4) { P.splitCd = 0; P.coh = 100; if (!P.split()) break; } P.invuln = 1e9; const inp = QCAT.Input, real = inp.poll; const v0 = P.x; let gone = 0;
    for (let i = 0; i < 60; i++) { Object.assign(hole, { x: X, y: Y, vx: 0, vy: 0 }); Holes.update(0); Fields.begin(); P.update(1 / 60, { mx: 1, my: 0, aim: { mode: 'point', x: 0, y: 0 } }); } gone = P.x - v0; return Math.round(gone); });
  // an elite in a hole: part of its health, then free, and the hole is heavier by what it lost
  stage(20, 900); const el = G.addEnemy('titan', X, Y, {}); let n = 0; while (!(el.loose > 0) && n++ < 400) step();
  out.elite = { lost: +(1 - el.hp / el.maxHp).toFixed(2), sec: +(n / 60).toFixed(1) }; const d1 = dist(el); for (let i = 0; i < 40; i++) step(); out.elite.away = Math.round(dist(el) - d1); out.elite.M = Math.round(hole.M);
  // the Higgs field makes everything with mass heavier, light it leaves alone
  stage(20, 900); const hg = G.addEnemy('higgs', X + 500, Y, {}); hg.t = 1; Fields.begin(); const a = (k, neutral) => Math.hypot(...Fields.accel(X + 450, Y, k, 1, neutral)); const inside = [a(0), a(1), a(2), a(3), a(3, true)]; hg.dead = true; Fields.begin(); const plain = [a(0), a(1), a(2), a(3), a(3, true)];
  out.higgs = inside.map((v, i) => +(v / plain[i]).toFixed(2));
  // the setting
  stage(60, 500); for (const [t, x] of [['titan', 700], ['turret', 300], ['electron', 520], ['darkmatter', 600]]) G.addEnemy(t, X + x, Y + 90, {}).t = 5; P.x = X + 500; G.frame(1 / 60);
  const lens = bend => { Settings.bend = bend; const P_ = []; const o = { lenses: P_ }; Holes.post(o); return [Mass.lenses(o.lenses).length, Mass.wells([]).length]; };
  out.bend = { all: lens('all'), holes: lens('holes'), off: lens('off') }; Settings.bend = 'all';
  const near = Mass.tide(X + 45, Y), far = Mass.tide(X + 900, Y); out.tide = [near && +near[0].toFixed(2), far];
  return out;
});
const f = r.fall;
ok('heavier things fall faster', f.electron < f.proton && f.proton < f.professor && f.professor < f.titan, JSON.stringify(f));
ok('quark triads and mirror pairs are pulled too', r.triad[1] < r.triad[0] - 40 && r.mirror[1] < r.mirror[0] - 40, JSON.stringify([r.triad, r.mirror]));
ok('more cats are pulled harder, up to a limit', r.cats[1] > 1.3 && r.cats[2] > r.cats[1] && r.cats[3] < 3, r.cats.join(' '));
ok('16 cats can always run away from the heaviest holes', r.escape.every(d => d > 30), r.escape.join(' '));
ok('a hole takes a bite out of an elite, which then tears free', Math.abs(r.elite.lost - 0.4) < 0.04 && r.elite.away > 60 && r.elite.M === 34, JSON.stringify(r.elite));
ok('the Higgs field adds mass, but not to light', r.higgs.join() === '1.6,1.6,1,1.6,1', r.higgs.join(' '));
ok('space bending: everything heavy, black holes only (dark matter keeps its lens), off', JSON.stringify(r.bend) === '{"all":[4,4],"holes":[2,1],"off":[1,0]}', JSON.stringify(r.bend));
ok('things stretch near a hole and not far away', r.tide[0] > 1.3 && r.tide[1] === null, JSON.stringify(r.tide));
ok('no errors', !errs.length, errs.join(' | '));
await b.close(); console.log(bad ? bad + ' failed' : 'mass: all passed'); process.exit(bad ? 1 : 0);
