// the cabinet: every cat, trail and palette draws, fits its sprite, can be read, and can be bought
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path';
const root = path.dirname(new URL(import.meta.url).pathname);
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
const errors = []; page.on('pageerror', e => errors.push(e.message + ' ' + (e.stack || '').split('\n')[1]));
await page.goto('file://' + path.join(root, 'harness.html')); await page.waitForTimeout(800);
const ev = (f, a) => page.evaluate(f, a), fails = [], check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + k).padEnd(48), JSON.stringify(v)); if (!ok) fails.push(k); };

let r = await ev(() => {
  const Q = QCAT, S = 192, bad = { cut: [], faces: [], odd: [] }, px = c => c.getContext('2d').getImageData(0, 0, S, S).data;
  for (const k in Q.CAT_SKINS) {
    const D = [0, 1, 2, 3].map(v => px(Q.catSprite(0, v, k))); let edge = 0;
    for (let i = 0; i < S; i++) for (const p of [i, (S - 1) * S + i, i * S, i * S + S - 1]) edge = Math.max(edge, D[0][p * 4 + 3]);
    if (edge > 90) bad.cut.push(k + ' ' + edge);
    const diff = (a, b) => { let n = 0; for (let i = 0; i < a.length; i += 4) if (Math.abs(a[i] - b[i]) + Math.abs(a[i + 1] - b[i + 1]) + Math.abs(a[i + 2] - b[i + 2]) > 60) n++; return n; };
    if ([[0, 1], [0, 2], [0, 3], [1, 2]].some(([a, b]) => diff(D[a], D[b]) < 40)) bad.faces.push(k);
    if (!(Q.CAT_SKINS[k].cost >= 0 || Q.CAT_SKINS[k].boss) || !Q.CAT_SKINS[k].desc) bad.odd.push(k);
  }
  return { n: Object.keys(Q.CAT_SKINS).length, bad };
});
check('no cat is cut off by its sprite', !r.bad.cut.length, r.bad.cut); check('every cat can blink, die and smile', !r.bad.faces.length, r.bad.faces); check('every cat has a price and a line', !r.bad.odd.length, r.n);

r = await ev(() => {
  const Q = QCAT, P = Q.PB, c = document.createElement('canvas'); c.width = c.height = 200; const x = c.getContext('2d', { willReadFrequently: true }), out = {}, none = [];
  for (const k in Q.TRAILS) {
    Q.Save.d.cos.trail = k; P.n = 1; P.x[0] = 120; P.y[0] = 100; P.vx[0] = 1180; P.vy[0] = 0; P.age[0] = 0.3; P.life[0] = 0.5; P.col[0] = 3; P.flag[0] = 0; P.kind[0] = 0;
    x.clearRect(0, 0, 200, 200); Q.Bullets.drawPlayer(x, { x0: 0, x1: 200, y0: 0, y1: 200 }, false); const d = x.getImageData(0, 0, 200, 200).data; let a = 200, b = 0, t = 200, u = 0;
    for (let i = 0; i < 40000; i++) if (d[i * 4 + 3] > 30) { const X = i % 200, Y = i / 200 | 0; a = Math.min(a, X); b = Math.max(b, X); t = Math.min(t, Y); u = Math.max(u, Y); }
    out[k] = [b - a, u - t]; if (b <= a) none.push(k);
  }
  P.n = 0; Q.Save.d.cos.trail = 'bolt'; return { out, none };
});
check('every trail draws', !r.none.length, r.none); check('and none is a wall across the screen', Object.values(r.out).every(([w, h]) => w <= 64 && h <= 28), r.out);

r = await ev(() => { const lum = c => (0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]) / 255, out = {}; for (const k in QCAT.PALETTES) { const S = QCAT.PALETTES[k].stops; if (S) out[k] = +Math.min(...S.map(lum)).toFixed(2); } return out; });
check('no palette hides a cat', Object.values(r).every(v => v >= 0.25), r);

r = await ev(() => {
  const Q = QCAT, C = Q.Save.d.cos, tab = i => document.querySelectorAll('#cab-tabs .tab')[i].click(), cards = () => [...document.querySelectorAll('#cab-body .cos')], card = n => cards().find(b => b.children[1].textContent === n);
  Q.Save.d.medals = 20; Q.Screens.cabinet('scr-title'); const n = [0, 1, 2, 3].map(i => { tab(i); return cards().length; });
  tab(0); card('Superposition').click(); const focus = document.activeElement === card('Superposition'); tab(2); card('Paw prints').click(); const m = Q.Save.d.medals; tab(3); card('Hubble').click();
  return { n, focus, all: Object.keys(Q.CAT_SKINS).length + Object.keys(Q.TRAILS).length + Object.keys(Q.PALETTES).length, m, left: Q.Save.d.medals, skin: C.skin, trail: C.trail, pal: C.pal };
});
check('buying takes medals and puts it on', r.skin === 'superpos' && r.trail === 'paw' && r.m === 2 && r.left === 2 && r.pal === 'default', r);
check('four tabs hold everything, the bosses in the second', r.n.length === 4 && r.n[1] === 10 && r.n.reduce((a, b) => a + b) === r.all, r.n); check('buying keeps the focus on the card', r.focus, r.focus);

// a boss cat: locked, then its boss is beaten in a real run, then it can be worn. Medals are never touched.
r = await ev(() => {
  const Q = QCAT, S = Q.Save.d, G = Q.Game, tab = i => document.querySelectorAll('#cab-tabs .tab')[i].click(), look = () => [...document.querySelectorAll('#cab-body .cos')][3], by = Object.keys(Q.BOSS_DEFS).map(b => Object.values(Q.CAT_SKINS).filter(c => c.boss === b).length);
  S.medals = 50; tab(1); const name = look().children[1].textContent, before = look().children[2].textContent; look().click(); const stay = S.cos.skin;
  Q.debug.start(1, 'arcade'); const live = G.counts(); G.spawnBoss('die', 0); G.bossDeath(G.boss);
  Q.Screens.cabinet('scr-title'); const after = look().children[2].textContent; look().click();
  return { by, name, before, stay, live, after, skin: S.cos.skin, medals: S.medals };
});
check('one cat for every boss', r.by.length === 10 && r.by.every(n => n === 1), r.by);
check('it stays locked until the boss is beaten', r.name === 'The Celestial Die' && r.before === 'Beat this boss' && r.stay === 'superpos' && r.live && r.after === 'Owned' && r.skin === 'die' && r.medals >= 50, r);
console.log(fails.length ? 'FAILED: ' + fails.join(', ') : 'ALL PASSED'); console.log('ERRORS:', errors.length ? '\n' + [...new Set(errors)].slice(0, 8).join('\n') : 'none');
await browser.close();
