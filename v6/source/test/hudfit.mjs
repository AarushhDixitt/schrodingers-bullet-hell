// During a run no two texts at the top of the screen lie over each other, even with three laws, a long score and a school. Every text the HUD
// draws in one frame is written down with the box it covers.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const url = 'file://' + path.join(path.dirname(fileURLToPath(import.meta.url)), 'harness.html');
const SIZES = { sideways: [926, 428], 'small sideways': [812, 375], upright: [428, 926], desktop: [1440, 815], 'small desktop': [1000, 560] };
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + (info ? '  ' + info : '')); };
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
await Promise.all(Object.entries(SIZES).map(async ([name, [width, height]]) => {
  const touch = width < 1000, c = await b.newContext({ viewport: { width, height }, hasTouch: touch, isMobile: touch }), p = await c.newPage(), errs = [];
  p.on('pageerror', e => errs.push(e.message));
  await p.addInitScript(() => localStorage.setItem('qcat:quality', '"low"'));
  await p.goto(url); await p.waitForTimeout(1200);
  const look = which => p.evaluate(async ([which, touch]) => {
    const Q = QCAT, T = [];
    if (which === 'wave') {
      Q.Save.d.tut = Q.Save.d.tutAsked = 1; Q.UI.hideAll(); if (touch) Q.Input.touchMode = true; Q.debug.start(38);
      for (let k = 0; k < 3; k++) document.querySelector('#scr-choice:not([hidden]) .pcard')?.click();
      Q.Mods.school = 'mw';
    } else for (let k = 0; k < 40 && Q.Game.card; k++) { Q.Game.card.t = 99; Q.debug.ff(0.1); }
    Q.Player.dead = false; Q.Game.score = 142850; Q.Game.mult = 14.15;
    const A = Object.getOwnPropertyDescriptor(CanvasRenderingContext2D.prototype, 'globalAlpha'), x = Q.R.hctx, real = CanvasRenderingContext2D.prototype.fillText;
    await new Promise(r => setTimeout(r, 300)); if (which === 'wave' && Q.Game.card) Q.Game.card.t = Math.max(Q.Game.card.t, 1);
    x.fillText = function (s, X, Y) {
      const m = this.measureText(s), t = this.getTransform(), a = A.get.call(this), q = Q.R.hs;
      if (a > 0.2 && s.trim()) T.push({ s: String(s), f: this.font, x0: (t.a * (X - m.actualBoundingBoxLeft) + t.e) / q, x1: (t.a * (X + m.actualBoundingBoxRight) + t.e) / q, y0: (t.d * (Y - m.actualBoundingBoxAscent) + t.f) / q, y1: (t.d * (Y + m.actualBoundingBoxDescent) + t.f) / q });
      return real.apply(this, arguments);
    };
    await new Promise(r => requestAnimationFrame(() => { T.length = 0; requestAnimationFrame(() => requestAnimationFrame(r)); })); delete x.fillText;
    const top = T.filter(t => t.y1 < innerHeight * 0.45), hit = new Set();
    for (const a of top) for (const e of top) if (a.s < e.s && a.f !== e.f && Math.min(a.x1, e.x1) - Math.max(a.x0, e.x0) > 1 && Math.min(a.y1, e.y1) - Math.max(a.y0, e.y0) > 1) hit.add(a.s + ' × ' + e.s);
    return { n: top.length, hit: [...hit], card: !!Q.Game.card };
  }, [which, touch]);
  const card = await look('wave'); ok(name + ', the card: no texts overlap', card.card && card.n > 4 && !card.hit.length, card.n + ' texts ' + card.hit.join(' | '));
  const run = await look('run'); ok(name + ', the run: no texts overlap', !run.card && run.n > 4 && !run.hit.length, run.n + ' texts ' + run.hit.join(' | '));
  // Superdeterminism adds a verdict and what the next three hits need
  await p.evaluate(() => { const Q = QCAT; Q.Mods.school = 'sd'; Q.Mods.fateN = 3; Q.Player.fate = [0.1, 0.4, 0.3]; });
  const fate = await look('run'); ok(name + ', a decided hit: no texts overlap', fate.n > 4 && !fate.hit.length, fate.n + ' texts ' + fate.hit.join(' | '));
  ok(name + ': no errors', !errs.length, errs.join(' ')); await c.close();
}));
await b.close(); console.log(bad ? 'hudfit: ' + bad + ' FAILED' : 'hudfit: all passed'); process.exit(bad ? 1 : 0);
