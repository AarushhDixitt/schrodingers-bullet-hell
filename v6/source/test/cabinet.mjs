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

// a prop hides what is behind it: no whisker, ear or glow comes out on its far side. Each strip is x, y, width, height on the 100 by 100 grid
r = await ev(() => {
  const Q = QCAT, out = [], strips = { box: [[0, 77, 9, 21], [91, 77, 9, 21]], scarf: [[3, 73, 8, 12], [89, 73, 8, 12]], boxing: [[8, 6, 14, 16]], pirate: [[0, 0, 14, 20], [86, 0, 14, 20]], headphones: [[0, 33, 7, 20], [93, 33, 7, 20]] };
  for (const k in strips) for (const [a, b, w, h] of strips[k]) { const d = Q.catSprite(0, 0, k).getContext('2d').getImageData(Math.ceil(a * 1.92), Math.ceil((b - 2) * 1.92), Math.floor(w * 1.92), Math.floor(h * 1.92)).data; let n = 0; for (let i = 3; i < d.length; i += 4) if (d[i] > 60) n++; if (n > 4) out.push(k + ' ' + n); }
  return out;
});
check('nothing shows past the far side of a box, hat or scarf', !r.length, r);

// they move: every cat blinks and breathes, each boss cat has parts of its own that move, and none of it is cut off by a card
r = await ev(() => {
  const Q = QCAT, S = 240, c = document.createElement('canvas'), x = c.getContext('2d', { willReadFrequently: true }), stiff = [], cut = [], own = [], leak = []; c.width = c.height = S;
  const at = (k, t, look) => { x.clearRect(0, 0, S, S); Q.drawCat(x, 0, 0, 120, 123.68, 184, t, 1, look, k); return x.getImageData(0, 0, S, S).data; }, diff = (a, b) => { let n = 0; for (let i = 3; i < a.length; i += 4) if (Math.abs(a[i] - b[i]) + Math.abs(a[i - 1] - b[i - 1]) + Math.abs(a[i - 2] - b[i - 2]) + Math.abs(a[i - 3] - b[i - 3]) > 60) n++; return n; };
  for (const k in Q.CAT_SKINS) {
    const boss = Q.CAT_SKINS[k].boss, still = at(k, null); let most = 0, edge = 0; if (!!boss !== !!Q.CAT_SKINS[k].live) own.push(k);
    for (let i = 0; i < (boss ? 40 : 12); i++) { const d = at(k, i * 0.37 + 0.05); most = Math.max(most, diff(still, d)); for (let j = 0; j < S; j++) for (const p of [j, (S - 1) * S + j, j * S, j * S + S - 1]) edge = Math.max(edge, d[p * 4 + 3]); }
    if (most < 60) stiff.push(k + ' ' + most); if (edge > 60) cut.push(k + ' ' + edge); if (diff(still, at(k, null)) || x.globalAlpha !== 1 || x.getTransform().e) leak.push(k);
  }
  return { stiff, cut, own, leak, eye: diff(at('observer', 1, [1, 0]), at('observer', 1, [-1, 0])) };
});
check('every cat moves', !r.stiff.length, r.stiff); check('and stays on its card', !r.cut.length, r.cut); check('only the boss cats have moving parts', !r.own.length, r.own); check('moving leaves the still picture alone', !r.leak.length, r.leak); check('the Observer looks where you aim', r.eye > 200, r.eye);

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

// every trail shows the cat's colour and at least one more of the palette, in every palette and for each of its four colours
r = await ev(() => {
  const Q = QCAT, P = Q.PB, c = document.createElement('canvas'), x = c.getContext('2d', { willReadFrequently: true }), bad = [], shots = Q.Settings.shots; c.width = c.height = 140; Q.Settings.shots = 1;
  const unit = v => { const m = Math.hypot(...v) || 1; return v.map(q => q / m); };
  for (const pal of ['default', 'ultraviolet', 'ice', 'hubble', 'prism']) for (const k in Q.TRAILS) for (const col of [0, 16]) {
    if (k === 'rainbow') continue; // a rainbow, whatever the palette
    Q.Save.d.cos.pal = pal; Q.applyLook(); Q.Save.d.cos.trail = k; P.n = 1; P.x[0] = 100; P.y[0] = 70; P.vx[0] = 1180; P.vy[0] = 0; P.age[0] = 0.3; P.life[0] = 0.5; P.col[0] = col; P.flag[0] = 0; P.kind[0] = 0;
    x.clearRect(0, 0, 140, 140); Q.Bullets.drawPlayer(x, { x0: 0, x1: 140, y0: 0, y1: 140 }, false); const d = x.getImageData(0, 0, 140, 140).data, seen = new Set(), S = Q.PAL.slice(0, 32).map(unit), pale = k === 'glyph' ? Q.PAL.slice(0, 32).flatMap(c => [0.15, 0.35].map(w => unit(c.map(q => q + (255 - q) * w)))) : []; // the equations are printed a little paler
    for (let i = 0; i < d.length; i += 4) if (d[i + 3] > 90) { const u = unit([d[i], d[i + 1], d[i + 2]]); let b = 0, g = 9; S.forEach((s, j) => { const q = Math.hypot(u[0] - s[0], u[1] - s[1], u[2] - s[2]); if (q < g) { g = q; b = j; } }); pale.forEach((s, j) => { const q = Math.hypot(u[0] - s[0], u[1] - s[1], u[2] - s[2]); if (q < g) { g = q; b = j >> 1; } }); if (g < 0.12) seen.add(S[b].map(v => Math.round(v * 9)).join()); }
    if (seen.size < 2) bad.push([pal, k, col]);
  }
  P.n = 0; Q.Settings.shots = shots; Q.Save.d.cos.trail = 'bolt'; Q.Save.d.cos.pal = 'default'; Q.applyLook(); return bad;
});
check('every trail uses more than one colour of the palette', !r.length, r);
r = await ev(() => { const Q = QCAT, C = Q.Save.d.cos, P = Q.PB, c = document.createElement('canvas'), x = c.getContext('2d', { willReadFrequently: true }), all = new Set(); c.width = c.height = 140; C.trail = 'rainbow';
  for (const pal in Q.PALETTES) for (const col of [0, 16]) { C.pal = pal; Q.applyLook(); P.n = 1; P.x[0] = 100; P.y[0] = 70; P.vx[0] = 1180; P.vy[0] = 0; P.age[0] = 0.3; P.life[0] = 0.5; P.col[0] = col; P.flag[0] = 0; P.kind[0] = 0; x.clearRect(0, 0, 140, 140); Q.Bullets.drawPlayer(x, { x0: 0, x1: 140, y0: 0, y1: 140 }, false); all.add(c.toDataURL()); }
  P.n = 0; C.trail = 'bolt'; C.pal = 'default'; Q.applyLook(); return all.size; });
check('Prism is the same rainbow in every palette', r === 1, r);

r = await ev(() => { const lum = c => (0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]) / 255, out = {}; for (const k in QCAT.PALETTES) { const S = QCAT.PALETTES[k].stops; if (S) out[k] = +Math.min(...S.map(lum)).toFixed(2); } return out; });
check('no palette hides a cat', Object.values(r).every(v => v >= 0.25), r);

// what else a palette colours: readable, told apart from each other and from the red that means danger, and nothing hostile changes
r = await ev(() => {
  const lum = c => (0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]) / 255, far = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]), RED = [255, 59, 85], bad = [];
  for (const k in QCAT.PALETTES) {
    const P = QCAT.PALETTES[k]; if (!P.stops) continue; const L = ['fx', 'mark', 'focus', 'hud', 'hud2', 'power'];
    if (![...L, 'back'].every(q => Array.isArray(P[q]) && P[q].length === 3)) { bad.push(k + ' lacks a colour'); continue; }
    for (const q of L) if (lum(P[q]) < (q === 'focus' ? 0.8 : 0.5)) bad.push(k + ' ' + q + ' is dark'); if (far(P.stops[0], RED) < 85) bad.push(k + ' gives a lone cat a red'); if (far(P.hud, P.hud2) < 60) bad.push(k + ' hud'); for (const q of ['hud', 'hud2']) if (far(P[q], RED) < 105) bad.push(k + ' ' + q + ' is near red');
  }
  return bad;
});
check('every palette colours all six, readably', !r.length, r);
r = await ev(() => Object.entries(QCAT.PALETTES).filter(([k, P]) => P.stops && new Set(P.stops.map(String)).size !== (k === 'prism' ? 7 : 4)).map(([k]) => k)); check('every palette has four colours, and Newton\'s prism has seven', !r.length, r);
r = await ev(() => { const Q = QCAT, S = Q.Save.d.cos, was = S.pal; S.pal = 'grey'; Q.applyLook(); const T = Q.Theme.pick(3), o = [T.bg, T.grid, T.hot, T.arena, ...T.neb]; S.pal = was; Q.applyLook(); return o.filter(c => Math.max(...c) - Math.min(...c) > 0.5); }); check('Greyscale has no colour in its background', !r.length, r);
// a lone cat (the first colour) stands out on its background, and two cats (the first and third) are told apart: CIELAB distance, and contrast as in WCAG
r = await ev(() => {
  const lin = v => (v /= 255) <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4, Y = c => 0.2126 * lin(c[0]) + 0.7152 * lin(c[1]) + 0.0722 * lin(c[2]), dim = [], twins = [];
  const lab = c => { const [r, g, b] = c.map(lin), f = t => t > 0.008856 ? Math.cbrt(t) : 7.787 * t + 16 / 116, y = f(0.2126 * r + 0.7152 * g + 0.0722 * b); return [116 * y - 16, 500 * (f((0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.9505) - y), 200 * (y - f((0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.089))]; };
  for (const [k, P] of Object.entries(QCAT.PALETTES)) {
    if (!P.stops) continue; const a = P.stops[0], b = P.stops[Math.floor(P.stops.length / 2)], A = lab(a), B = lab(b), back = P.back.map(v => v * 0.065 + 6), c = (Y(a) + 0.05) / (Y(back) + 0.05);
    if (c < 4) dim.push([k, +c.toFixed(1)]); if (Math.hypot(...A.map((v, i) => v - B[i])) < 30) twins.push(k);
  }
  return { dim, twins };
});
check('a lone cat stands out in every palette', !r.dim.length, r.dim); check('two cats never look alike', !r.twins.length, r.twins);

// no two palettes look alike: how far apart they are to the eye (OKLab), from the 32 colours round the wheel, the HUD's two accents and the background
r = await ev(() => {
  const Q = QCAT, C = Q.Save.d.cos, lin = v => (v /= 255) <= 0.04045 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4, L = {}, pairs = [];
  const lab = c => { const [r, g, b] = c.map(lin), l = Math.cbrt(0.4122 * r + 0.5363 * g + 0.0514 * b), m = Math.cbrt(0.2119 * r + 0.6807 * g + 0.1074 * b), s = Math.cbrt(0.0883 * r + 0.2817 * g + 0.63 * b); return [0.7 * (0.2105 * l + 0.7936 * m - 0.0041 * s), 1.978 * l - 2.4286 * m + 0.4506 * s, 0.0259 * l + 0.7828 * m - 0.8087 * s]; };
  const d = (a, b) => 100 * Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]), near = (A, B) => A.reduce((s, a) => s + Math.min(...B.map(b => d(a, b))), 0) / A.length;
  for (const k in Q.PALETTES) { C.pal = k; Q.applyLook(); L[k] = { ring: Q.PAL.slice(0, 32).map(lab), hud: [Q.COL.hud, Q.COL.hud2].map(lab), back: lab(Q.PALETTES[k].back || [124, 100, 255]) }; } C.pal = 'default'; Q.applyLook();
  const K = Object.keys(L); K.forEach((a, i) => K.slice(0, i).forEach(b => { const A = L[a], B = L[b]; pairs.push([+(0.6 * Math.max(near(A.ring, B.ring), near(B.ring, A.ring)) + 0.1 * (d(A.hud[0], B.hud[0]) + d(A.hud[1], B.hud[1])) + 0.2 * d(A.back, B.back)).toFixed(1), b, a]); }));
  const flat = k => { C.pal = k; Q.applyLook(); const n = new Set(Q.PAL.slice(0, 32).map(String)).size; C.pal = 'default'; Q.applyLook(); return n; };
  return { n: K.length, closest: pairs.sort((a, b) => a[0] - b[0]).slice(0, 4), flat: Object.keys(Q.PALETTES).filter(k => Q.PALETTES[k].flat).every(k => flat(k) === new Set(Q.PALETTES[k].stops.map(String)).size), blend: flat('lunar') };
});
check('no two palettes look alike', r.closest[0][0] >= 7, [r.n, r.closest]); check('flat palettes show only their own colours, the others blend', r.flat && r.blend > 12, [r.flat, r.blend]);
r = await ev(() => {
  const Q = QCAT, C = Q.Save.d.cos, S = Q.Settings, snap = () => ({ hud: Q.COLS.cyan, hud2: Q.COLS.gold, power: Q.PAL[Q.PI_.power].join(), fx: Q.COL.fx.join(), back: Q.Theme.pick(0).grid.map(Math.round).join() }), foes = () => ['red', 'orange', 'pink', 'violet', 'green', 'coral', 'cyan', 'gold', 'ice'].map(k => Q.COL[k].join()).join(' ');
  const wear = k => { C.pal = k; Q.applyLook(); }; wear('default'); const base = snap(), enemies = foes(); wear('ember'); const on = snap(), same = foes() === enemies;
  S.theme = 'chapter'; const chapter = Q.Theme.pick(0).grid.map(Math.round).join(); S.theme = 'auto'; S.cb = 'deutan'; Q.applyLook(); const cb = snap(); S.cb = 'off'; wear('default'); const back = snap();
  return { flake: !('cool' in Q.ROLES), base, on, same, chapter, cb, back };
});
check('wearing one changes the HUD, power-ups, effects, background', Object.keys(r.base).every(k => r.base[k] !== r.on[k]) && r.on.hud === '#ffa848', r.on); check('enemies and the coherence snowflake keep their colours', r.same && r.flake, [r.same, r.flake]);
check('taking it off puts everything back', JSON.stringify(r.base) === JSON.stringify(r.back) && r.base.hud === '#4cf2ff' && r.base.hud2 === '#ffcf4a', r.back); check('"Chapters only" and colour-blind modes ignore it', r.chapter === r.base.back && r.cb.hud === r.base.hud && r.cb.back === r.base.back, [r.chapter, r.cb]);

// coherence running out is a warning: the strip and the bar are blue, gold, then red in every palette
r = await ev(async () => {
  const Q = QCAT, C = Q.Save.d.cos, c = document.getElementById('hud').getContext('2d'), out = {}, frame = () => new Promise(requestAnimationFrame); let bar = '', strip = '';
  c.fill = function (...a) { if (this.shadowBlur > 0 && this.shadowColor === this.fillStyle) bar = this.fillStyle; return CanvasRenderingContext2D.prototype.fill.apply(this, a); };
  c.fillRect = function (x, y, w, h) { if (h === 10 && w === 300) strip = this.fillStyle; return CanvasRenderingContext2D.prototype.fillRect.call(this, x, y, w, h); };
  Q.debug.start(1, 'arcade'); Q.debug.god(true);
  for (const k of ['default', 'ember', 'phosphor']) { C.pal = k; Q.applyLook(); out[k] = []; for (const v of [90, 40, 12]) { for (let i = 0; i < 3; i++) { Q.Player.coh = v; Q.Player.fridge = 0; Q.Game.cohFlash = 0; await frame(); } out[k].push(strip, bar); } }
  delete c.fill; delete c.fillRect; C.pal = 'default'; Q.applyLook(); return out;
});
check('no palette changes the coherence strip or bar', Object.values(r).every(v => v.join() === '#4cf2ff,#4cf2ff,#ffcf4a,#ffcf4a,#ff3b55,#ff3b55'), r);

r = await ev(() => {
  const Q = QCAT, C = Q.Save.d.cos, tab = i => document.querySelectorAll('#cab-tabs .tab')[i].click(), cards = () => [...document.querySelectorAll('#cab-body .cos')], card = n => cards().find(b => b.children[1].textContent === n);
  Q.Save.d.medals = 9; Q.Screens.cabinet('scr-title'); const n = [0, 1, 2, 3].map(i => { tab(i); return cards().length; }); tab(0); const G = [...document.querySelectorAll('#cab-body .cosm')].map(g => g.children.length), line = document.querySelectorAll('#cab-body .cab-line').length;
  tab(0); card('Superposition').click(); const focus = document.activeElement === card('Superposition'); tab(1); card('Paw prints').click(); const m = Q.Save.d.medals; tab(2); card('Hubble').click();
  const lines = [...document.querySelectorAll('#cab-body .cab-line h3')].map(h => h.textContent), PG = [...document.querySelectorAll('#cab-body .cosm')].map(g => g.children.length);
  return { n, G, line, lines, PG, focus, all: Object.keys(Q.CAT_SKINS).length + Object.keys(Q.TRAILS).length + Object.keys(Q.PALETTES).length + Object.keys(Q.CURSORS).length, m, left: Q.Save.d.medals, skin: C.skin, trail: C.trail, pal: C.pal };
});
check('buying takes medals and puts it on', r.skin === 'superpos' && r.trail === 'paw' && r.m === 2 && r.left === 2 && r.pal === 'default', r);
check('four tabs hold everything, the boss cats below a line in the first', r.n.reduce((a, b) => a + b) === r.all && r.line === 1 && r.G.join() === '32,10' && r.lines.join() === 'Festivals,Flat colours' && r.PG.join() === '25,9,7', [r.n, r.G, r.lines, r.PG]); check('buying keeps the focus on the card', r.focus, r.focus);

// mouse cursors: bought like the rest, worn by the whole page, in the palette's colours, and drawn up to the pixel that clicks
r = await ev(async () => {
  const Q = QCAT, C = Q.Save.d.cos, root = document.documentElement, wait = ms => new Promise(f => setTimeout(f, ms)), look = () => [root.style.getPropertyValue('--cur'), root.style.getPropertyValue('--cur-on')], bad = [];
  const at = v => v.match(/ (\d+) (\d+),\w+$/).slice(1).map(Number), ink = async (v, [x, y]) => { const i = new Image(); i.src = v.match(/url\("([^"]+)"\)/)[1]; await i.decode(); const c = document.createElement('canvas'); c.width = c.height = 32; const g = c.getContext('2d'); g.drawImage(i, 0, 0); return [i.width, g.getImageData(x, y, 1, 1).data[3]]; };
  Q.applyLook(); await wait(150); const neon = look(); Q.Save.d.medals = 1; document.querySelectorAll('#cab-tabs .tab')[3].click();
  const card = n => [...document.querySelectorAll('#cab-body .cos')].find(b => b.children[1].textContent === n); card('Black hole').click(); const poor = C.cursor; card('Superposition').click(); await wait(300); const worn = look(), left = Q.Save.d.medals, own = !!C.own['cursor:superposition'];
  const uses = [getComputedStyle(document.body).cursor === getComputedStyle(root).cursor, getComputedStyle(document.getElementById('b-cab-back')).cursor.endsWith('pointer'), getComputedStyle(document.getElementById('b-cab-back')).cursor !== getComputedStyle(root).cursor];
  for (const k in Q.CURSORS) { C.cursor = k; Q.applyLook(); await wait(60); for (const [i, v] of look().entries()) { const [w, a] = await ink(v, at(v)); if (w !== 32 || (a < 200 && (i || !Q.CURSORS[k].gap))) bad.push([k, w, a]); } }
  C.cursor = 'neon'; C.pal = 'ember'; Q.applyLook(); await wait(100); const ember = look()[0]; C.pal = 'default'; C.cursor = 'gone'; Q.applyLook(); await wait(100); const back = look()[0] === neon[0];
  C.cursor = 'neon'; document.querySelectorAll('#cab-tabs .tab')[0].click(); return { poor, own, left, changed: worn[0] !== neon[0] && worn[1] !== worn[0], uses, bad, ember: ember !== neon[0], back };
});
check('a cursor is bought and worn by the page', r.poor === 'neon' && r.own && r.left === 0 && r.changed && r.uses.every(Boolean), r);
check('every cursor is drawn where it clicks', !r.bad.length, r.bad); check('a palette colours the cursor, and an unknown one falls back to Neon sign', r.ember && r.back, [r.ember, r.back]);

// the cards move while they are on screen, and stop when the cabinet closes
r = await ev(async () => {
  const Q = QCAT, wait = ms => new Promise(f => setTimeout(f, ms)), snap = () => [...document.querySelectorAll('#cab-body .mv')].map(c => c.toDataURL()), moved = (a, b) => a.map((v, i) => v === b[i] ? '' : i).filter(v => v !== ''); document.querySelectorAll('#cab-tabs .tab')[0].click(); const sc = document.getElementById('cab-body'); sc.scrollTop = 0;
  await wait(200); const a = snap(); await wait(400); const b = snap(), top = moved(a, b); sc.scrollTop = 1e6; await wait(200); const d = snap(); await wait(400); const e = snap(), end = moved(d, e), scr = document.getElementById('scr-cabinet'); scr.hidden = true; await wait(200); const g = snap(); await wait(300); const shut = moved(g, snap()); Q.Screens.cabinet('scr-title'); return { n: a.length, top, end, shut };
});
check('the cats on the cards that show move, the others rest', r.n === 42 && r.top.includes(0) && !r.top.includes(41) && r.end.includes(41) && !r.end.includes(0) && !r.shut.length, r);

// a boss cat: locked, still locked after a win on Graduate, then earned on Postdoc and worn. Medals are never touched.
r = await ev(() => {
  const Q = QCAT, S = Q.Save.d, G = Q.Game, tab = i => document.querySelectorAll('#cab-tabs .tab')[i].click(), look = () => [...document.querySelectorAll('#cab-body .cab-line + .cosm .cos')][3], by = Object.keys(Q.BOSS_DEFS).map(b => Object.values(Q.CAT_SKINS).filter(c => c.boss === b).length);
  S.medals = 50; tab(0); const name = look().children[1].textContent, before = look().children[2].textContent; look().click(); const stay = S.cos.skin;
  const win = d => { Q.debug.start(1, 'arcade'); G.diffId = d; const live = G.counts(); G.spawnBoss('die', 0); G.bossDeath(G.boss); Q.Screens.cabinet('scr-title'); return live; };
  const live = win('graduate'), easy = look().children[2].textContent; win('postdoc'); const after = look().children[2].textContent, sc = document.getElementById('cab-body'); sc.scrollTop = 1e6; const at = sc.scrollTop; look().click(); const skin = S.cos.skin, stays = Math.abs(sc.scrollTop - at) < 2;
  S.cos.skin = 'slit'; Q.Save.write(); Q.Save.load(); const unearned = Q.Save.d.cos.skin; Q.Save.d.cos.skin = 'die'; Q.Save.write(); Q.Save.load();
  return { by, name, before, easy, unearned, kept: Q.Save.d.cos.skin, papers: Object.keys(Q.BOSS_DEFS).every(b => Q.ACH_BY['b_' + b + '_4'].desc.includes('Postdoc or harder')), stay, live, after, at, stays, skin, medals: S.medals };
});
check('putting one on keeps the page where it is', r.at > 0 && r.stays, [r.at, r.stays]); check('one cat for every boss', r.by.length === 10 && r.by.every(n => n === 1), r.by);
check('a boss cat that was not earned comes off when the game loads, an earned one stays', r.unearned === 'classic' && r.kept === 'die' && r.papers, [r.unearned, r.kept, r.papers]);
check('it stays locked until the boss is beaten on Postdoc', r.name === 'The Celestial Die' && r.before === 'Beat on Postdoc' && r.easy === r.before && r.stay === 'superpos' && r.live && r.after === 'Owned' && r.skin === 'die' && r.medals >= 50, r);

// Unlock everything in the calibration room: every look, boss cats included, every grant, mode, difficulty, chapter and song. Undo takes back exactly that
r = await ev(() => {
  const Q = QCAT, C = Q.Calib, S = Q.Save.d; localStorage.removeItem('qcat:preunlock'); Q.UI.toTitle ? Q.UI.toTitle() : 0; if (!C.on) C.toggle(); C.panel(true);
  const chip = t => [...C.box.querySelectorAll('button')].find(b => b.textContent === t), state = () => JSON.stringify([S.unlock, S.reached, S.tracks, S.cos, S.upg]), shut = () => { Q.Screens.cabinet('scr-title'); const n = [0, 1, 2, 3].map(i => { document.querySelectorAll('#cab-tabs .tab')[i].click(); return document.querySelectorAll('#cab-body .cos.locked').length; }); return n; };
  const was = state(), before = shut(); C.panel(true); chip(C.L.unlock).click(); const after = shut(), left = [...Q.UPGRADES.filter(u => S.upg[u.id] !== u.max).map(u => u.id), ...Q.Audio2.tracks().filter(t => t.locked).map(t => t.id), ...['endless', 'rush', 'nobel', 'programme'].filter(m => !Q.Save.unlocked(m))];
  const boss = Object.keys(Q.CAT_SKINS).filter(k => Q.CAT_SKINS[k].boss), worn = boss.filter(k => { Q.Save.d.cos.skin = k; Q.Save.write(); Q.Save.load(); return Q.Save.d.cos.skin === k; }).length; Q.Save.d = S;
  C.panel(true); chip(C.L.undo).click(); const same = state() === was; C.toggle(); return { before, after, left, worn, of: boss.length, same };
});
check('Unlock everything leaves nothing locked', r.before[0] > 5 && r.after.every(n => n === 0) && !r.left.length && r.worn === r.of, r); check('and its Undo puts it all back', r.same, r.same);
console.log(fails.length ? 'FAILED: ' + fails.join(', ') : 'ALL PASSED'); console.log('ERRORS:', errors.length ? '\n' + [...new Set(errors)].slice(0, 8).join('\n') : 'none');
await browser.close();
