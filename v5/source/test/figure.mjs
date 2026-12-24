// Figure 1 on the title page: the autopilot really plays, the caption follows it and fits, and none of it reaches the save.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), url = 'file://' + path.join(here, 'harness.html');
const SIZES = { desktop: [1440, 815], upright: [428, 768], small: [375, 553], sideways: [926, 428] };
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + (info ? '  ' + info : '')); };
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
await Promise.all(Object.entries(SIZES).map(async ([name, [width, height]]) => {
  const touch = width < 1000, c = await b.newContext({ viewport: { width, height }, hasTouch: touch, isMobile: touch }), p = await c.newPage(), errs = [];
  p.on('pageerror', e => errs.push(e.message));
  await p.addInitScript(() => localStorage.setItem('qcat:quality', '"low"'));
  await p.goto(url); await p.waitForTimeout(2200);
  const r = await p.evaluate(() => {
    const { Game: G, Player: P, UI, cam, debug } = QCAT, cap = document.querySelector('.pp-fig figcaption'), keep = () => JSON.stringify(Object.entries(localStorage).sort());
    const was = keep(), n = {}, said = new Set(), cut = new Set(); let near = 0, k = 0;
    // up to three minutes of play, a quarter of a second at a time; it stops once it has seen everything it waits for
    for (; k < 720 && !(k >= 240 && G.stats.survived && G.stats.folds); k++) {
      debug.ff(0.25, false);
      const f = UI.figView(), z = cam.zoom, x = cam.x + f.x / z, y = cam.y + f.y / z;
      near += G.enemies.filter(e => Math.abs(e.x - x) < f.hw / z && Math.abs(e.y - y) < f.hh / z).length;
      if (!P.dead) n[P.n] = (n[P.n] || 0) + 1;
      said.add(cap.textContent.replace(/\d+/g, '#')); if (cap.scrollHeight > cap.clientHeight + 2) cut.add(cap.textContent);
    }
    // the longest lines have to fit too, not only the ones that came up
    const C = QCAT.Caption, fits = f => { G.rt += 99; f(); if (cap.scrollHeight > cap.clientHeight + 2) cut.add(cap.textContent); };
    for (const id in QCAT.LAWS) fits(() => C.law(id));
    for (const o of ['15/16', '43.75%', '']) fits(() => C.hit('Schrodingers', o, !!o));
    fits(() => C.say(1, 1, ['256 cats folded into one, taking 128 enemies with them.']));
    const same = was === keep(), speed = [QCAT.Mods.speed], S = { splits: G.stats.splits, folds: G.stats.folds, hits: G.stats.measurements }; G.newRun('arcade'); speed.push(QCAT.Mods.speed);
    return { k, n, near: near / k, said: said.size, cut: [...cut], same, speed, S };
  });
  const top = Math.max(...Object.values(r.n)) / r.k;
  ok(name + ': the number of cats keeps changing', Object.keys(r.n).length >= 3 && top < 0.75, JSON.stringify(r.n));
  ok(name + ': it splits, folds and gets hit', r.S.splits > 3 && r.S.folds > 0 && r.S.hits > 0, JSON.stringify(r.S));
  ok(name + ': there are enemies in the window', r.near > 0.5, r.near.toFixed(1) + ' on average');
  ok(name + ': the caption changes and is never cut off', r.said >= 6 && !r.cut.length, r.said + ' lines' + (r.cut.length ? ' CUT: ' + r.cut.join(' | ') : ''));
  ok(name + ': its cats move 10% slower, a real run does not', r.speed[0] === 0.9 && r.speed[1] === 1, r.speed.join(' then '));
  ok(name + ': nothing is saved, no errors', r.same && !errs.length, errs.join());
}));
await b.close();
console.log(bad ? 'figure: ' + bad + ' FAILED' : 'figure: all passed'); process.exit(bad ? 1 : 0);
