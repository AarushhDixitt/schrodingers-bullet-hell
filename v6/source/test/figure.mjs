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
// ħ = 1 roughens the sound effects of a run, but the music and the title's own sounds stay as loud as ever
{
  const p = await b.newPage(); await p.goto(url); await p.waitForTimeout(1500);
  const lv = await p.evaluate(async () => {
    const A = QCAT.Audio2, G = QCAT.Game, out = {}, rnd = Math.random; QCAT.Settings.sound = QCAT.Settings.music = true;
    A.init(new OfflineAudioContext(2, 22050, 22050)); for (const m of ['title', 'wave']) { A.music(m, 1, true); for (let i = 0; i < 200 && A.score && !A.tuneUp(A.score); i++) await new Promise(f => setTimeout(f, 25)); } // the orchestra first, or only the second round would have it
    for (const mode of ['attract', 'arcade']) for (const what of ['music', 'click', 'shot']) for (const on of [false, true]) {
      const oc = new OfflineAudioContext(2, 22050 * 6, 22050), was = G.mode; let seed = 1; Math.random = () => (seed = seed * 16807 % 2147483647) / 2147483647; A.ctx = null; A.ready = false; A.last = {}; A.init(oc);
      G.mode = mode; A.crush(on); A.musicMix.gain.value = mode === 'arcade' ? 0.5 : 1;
      if (what === 'click') A.ui('light'); else if (what === 'shot') A.shot(1);
      else { A.trackId = null; A.music(mode === 'arcade' ? 'wave' : 'title', 1, true); for (let t = 0.05, s = 0; t < 5.7; t += 15 / A.bpm, s++) A.playStep(s, t); }
      A.ready = false; G.mode = was; Math.random = rnd; // the demo behind the page must not add its own sounds
      const d = (await oc.startRendering()).getChannelData(0);
      (out[mode + ' ' + what] ||= []).push(Math.sqrt(d.reduce((q, v) => q + v * v, 0) / d.length));
    }
    return out;
  });
  for (const k of ['attract music', 'attract click', 'arcade music']) ok('sound at ħ = 1, ' + k + ': as loud as before', lv[k][0] > 1e-4 && Math.abs(lv[k][1] / lv[k][0] - 1) < 0.1, lv[k].map(v => v.toFixed(5)).join(' then '));
  for (const k of ['arcade shot', 'arcade click']) ok('sound at ħ = 1, ' + k + ': rough, but still heard', lv[k][0] > 1e-5 && lv[k][1] / lv[k][0] > 0.6 && lv[k][1] / lv[k][0] < 1.6, lv[k].map(v => v.toFixed(5)).join(' then '));
  await p.close();
}
// a phone that is turned: the page is fitted again, and the camera looks at where the figure is now. An iPhone sends the visual viewport's event last
{
  const c = await b.newContext({ viewport: { width: 926, height: 428 }, hasTouch: true, isMobile: true }), p = await c.newPage();
  await p.addInitScript(() => localStorage.setItem('qcat:quality', '"low"'));
  await p.goto(url); await p.waitForTimeout(1800);
  await p.setViewportSize({ width: 428, height: 879 });
  await p.evaluate(() => setTimeout(() => visualViewport.dispatchEvent(new Event('resize')), 20)); await p.waitForTimeout(1200);
  const r = await p.evaluate(() => {
    const { UI, R } = QCAT, f = UI.figView(), w = document.getElementById('fig-win').getBoundingClientRect(), pp = document.querySelector('.preprint'), was = pp.style.cssText;
    UI.fitScreens(); return { off: Math.abs(f.x / R.sw * innerWidth - (w.left + w.width / 2 - innerWidth / 2)), was, now: pp.style.cssText, tall: w.height / innerHeight, btn: document.querySelector('.toc-i').getBoundingClientRect().height };
  });
  ok('turned: the camera aims at the figure', r.off < 2, r.off.toFixed(1) + ' px off'); ok('turned: the page is fitted again', r.was === r.now, r.was + ' / ' + r.now);
  ok('upright: the buttons get room from the figure', r.tall < 0.35 && r.btn > 60, 'figure ' + Math.round(r.tall * 100) + '% of the height, buttons ' + Math.round(r.btn) + ' px'); await c.close();
}
await b.close();
console.log(bad ? 'figure: ' + bad + ' FAILED' : 'figure: all passed'); process.exit(bad ? 1 : 0);
