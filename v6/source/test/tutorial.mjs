// The tutorial, played with the real controls by a player who does what it says (and first a few things wrong). OUT=<folder> takes pictures of every step
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import fs from 'node:fs';
const url = 'file://' + path.join(path.dirname(new URL(import.meta.url).pathname), 'harness.html'), out = process.env.OUT; if (out) fs.mkdirSync(out, { recursive: true });
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const errors = [], fails = [];
const play = async ([name, w, h, touch]) => {
  const page = await (await browser.newContext({ viewport: { width: w, height: h }, hasTouch: !!touch, isMobile: !!touch, deviceScaleFactor: out ? 2 : 1 })).newPage();
  page.on('pageerror', e => errors.push(name + ': ' + e.message + ' ' + (e.stack || '').split('\n')[1])); page.on('console', m => { if (m.type() === 'error') errors.push(name + ': ' + m.text()); });
  const ev = (f, a) => page.evaluate(f, a), check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + name + ': ' + k).padEnd(74), JSON.stringify(v)); if (!ok) fails.push(name + ': ' + k); };
  await page.addInitScript(() => { try { localStorage.setItem('qcat:quality', '"low"'); } catch (e) {} }); await page.goto(url); await page.waitForTimeout(700);
  const step = () => ev(() => QCAT.Tutorial.k);
  await ev(touch => {
    const Q = QCAT, G = Q.Game, P = Q.Player, I = Q.Input, T = Q.Tutorial; if (touch) { I.touchMode = true; Q.UI.onTouchDetected && Q.UI.onTouchDetected(); }
    Q.UI.hideAll(); Q.UI.start(1, 'tutorial'); const frame = G.frame.bind(G); G.frame = () => {}; // time only moves when the test says so
    const key = (a, on) => { for (const c of I.binds[a]) I.down.delete(c); if (on) I.down.add(I.binds[a][0]); };
    window.hold = o => { for (const a of ['up', 'down', 'left', 'right', 'focus', 'dash']) key(a, !!o[a]); };
    window.go = (sec, f) => { G.noRender = true; let n = 0; for (; n < sec * 60; n++) { if (f && f()) break; frame(1 / 60); } hold({}); G.noRender = false; return n / 60; };
    window.show = () => { P.mark = null; for (let i = 0; i < 12; i++) { G.realDt = 0.02; G.render(); } T.box(); };
    window.press = a => I.edges.add(a);
    const to = (x, y) => hold({ left: x < P.x - 12, right: x > P.x + 12, up: y < P.y - 12, down: y > P.y + 12 });
    let next = 0; const some = a => { if (G.rt > next) { press(a); next = G.rt + 0.5; } };
    // what a player does in each step. bad = the mistakes to make first
    window.does = {
      'Move': s => s.dots[0] && to(s.dots[0].x, s.dots[0].y),
      'Shoot': () => { const e = G.enemies.find(e => !e.dead); if (e) { I.mouse.has = false; const a = Math.atan2(e.y - P.y, e.x - P.x); I.lastAimDir = { x: Math.cos(a), y: Math.sin(a) }; } },
      'Split': () => some('split'), 'Get hit': () => P.n < 2 && some('split'), 'Coherence': s => !s.full && some('split'),
      'Fold': s => some(P.n < 4 ? 'split' : 'fold'),
      'Choose where you land': s => { if (P.n < 4) some('split'); else { hold(s.wrong ? { left: s.dir < 0, right: s.dir > 0 } : {}); if (!s.at) s.at = G.rt + 0.4; if (G.rt > s.at) { press('fold'); s.at = 0; s.wrong = 1; s.sawBad = s.sawBad || s.bad; } } },
      'Fold to dodge': s => { s.sawBad = [...new Set([...(s.sawBad || []), s.bad])]; if (P.n < 2) some('split'); else if (!s.early) { if (G.rt > next) { s.early = 1; some('fold'); } } else if (s.near && (s.late || G.stats.survived > 1)) some('fold'); else if (!s.late) s.late = s.bad.startsWith('Too late'); },
      'Focus': s => { if (s.w && s.gap === undefined) { const xs = []; for (let i = 0; i < Q.EB.n; i++) xs.push(Q.EB.x[i]); xs.sort((a, b) => a - b); for (let i = 1; i < xs.length; i++) if (xs[i] - xs[i - 1] > 50) s.gap = (xs[i] + xs[i - 1]) / 2; } if (!s.w) s.gap = undefined; const g = s.gap; hold({ focus: 1, left: g < P.x - 5 || (g === undefined && G.rt % 1 < 0.5), right: g > P.x + 5 || (g === undefined && G.rt % 1 >= 0.5) }); },
      'Sprint': s => { hold({ dash: s.t > 3, right: 1 }); if (s.t > 3 && !s.p) { s.p = 1; press('dash'); } },
      'All together': () => { const e = G.enemies.find(e => !e.dead); if (e) { const a = Math.atan2(e.y - P.y, e.x - P.x); I.lastAimDir = { x: Math.cos(a), y: Math.sin(a) }; hold({ left: G.rt % 2 < 1, right: G.rt % 2 >= 1 }); } if (P.n < 4) some('split'); else if (P.coh < 30) some('fold'); },
    };
    window.read = () => { T.box(); const $ = i => document.getElementById(i), b = $('tut').getBoundingClientRect(), over = (a, r) => a && r && a.left < r.x + r.w - 1 && a.right > r.x + 1 && a.top < r.y + r.h - 1 && a.bottom > r.y + 1, hit = [];
      for (const id of ['t-split', 't-fold', 't-focus', 't-dash', 't-pause', 'b-pausebtn']) { const r = $(id).getBoundingClientRect(); if (r.width && over(b, { x: r.x, y: r.y, w: r.width, h: r.height })) hit.push(id); }
      for (const [k, r] of Object.entries(Q.HUDBOX)) if (over(b, r)) hit.push(k);
      return { name: $('tut-name').textContent, cap: $('tut-cap').hidden ? '' : $('tut-cap').textContent, say: $('tut-say').textContent, why: $('tut-why').textContent, next: !$('tut-b').hidden, ok: T.s.done, box: [b.left, b.top, b.right, b.bottom].map(Math.round), out: b.left < 0 || b.right > innerWidth || b.bottom > innerHeight, hit }; };
  }, touch);
  const total = await ev(() => document.querySelectorAll('#tut-dots i').length || (QCAT.Tutorial.box(), document.querySelectorAll('#tut-dots i').length)); let time = 0, bad = []; const saw = {};
  const look = async tag => { await ev(() => show()); const r = await ev(() => read()); if (r.out || r.hit.length) bad.push([r.name, tag, r.box, r.hit]); if (out) { await page.waitForTimeout(30); await page.screenshot({ path: `${out}/${name}_${String(await step() + 1).padStart(2, '0')}${tag}.png` }); } return r; };
  for (let k = 0; k < total; k++) {
    const from = time, a = await look('a'); if (!a.say || !a.why || a.next) check('step ' + (k + 1) + ' says what and why, without a Next yet', false, a);
    if (out) for (const [tag, sec] of [['b', 2.6], ['c', 1.4]]) { time += await ev(s => go(s, () => { const T = QCAT.Tutorial; if (T.s.done) return true; does[document.getElementById('tut-name').textContent](T.s); }), sec); if (!(await ev(() => QCAT.Tutorial.s.done))) await look(tag); }
    const t = await ev(() => go(60, () => { const T = QCAT.Tutorial; if (T.s.done) return true; does[document.getElementById('tut-name').textContent](T.s); })); time += t; const all = time - from;
    Object.assign(saw, await ev(() => ({ [document.getElementById('tut-name').textContent]: QCAT.Tutorial.s.sawBad })));
    const r = await look('z'); if (!r.ok || !r.next || await step() !== k) { check('step ' + (k + 1) + ' (' + r.name + ') can be done', false, { r, t }); break; }
    console.log('     ', r.name.padEnd(22), all.toFixed(1) + ' s ', a.cap ? '[' + a.cap + ']' : '', a.say, '|', a.why, '→', r.say, '|', r.why);
    const wait = await ev(() => { go(20); return [QCAT.Tutorial.k, QCAT.EB.n, QCAT.Game.enemies.length]; }); if (wait[0] !== k || wait[1] || wait[2]) check('it waits, with nothing flying around', false, wait);
    if (k === 2 && !touch) { await page.click('#tut-again'); check('Again starts the step over', await step() === k && !(await ev(() => QCAT.Tutorial.s.done)), true); await ev(() => go(10, () => { if (QCAT.Tutorial.s.done) return true; does['Split'](QCAT.Tutorial.s); })); await look('z'); }
    if (touch) await page.tap('#tut-next'); else if (k % 2) await page.click('#tut-next'); else await page.keyboard.press('Enter');
    if (await step() !== k + 1) { check('Next goes on', false, [k, await step()]); break; }
  }
  const end = await ev(() => { go(1); QCAT.Tutorial.box(); return { tut: QCAT.Save.d.tut, box: document.getElementById('tut').hidden, deaths: QCAT.Game.stats.deaths, active: document.activeElement.tagName }; });
  check('played from start to finish', end.tut && end.box && await step() === total && end.active === 'BODY', { ...end, playing: Math.round(time) + ' s' });
  check('nothing leaves the screen or covers a button or a panel', !bad.length, bad);
  check('mistakes get an answer', !!saw['Choose where you land'] && saw['Fold to dodge'].some(x => x.startsWith('Too early')) && saw['Fold to dodge'].some(x => x.startsWith('Too late')), saw);
  const slow = await ev(() => { QCAT.UI.toTitle(); QCAT.UI.start(1, 'tutorial'); go(44); QCAT.Tutorial.box(); const a = document.getElementById('tut-b').hidden; go(2); QCAT.Tutorial.box(); return [a, document.getElementById('tut-b').hidden, document.getElementById('tut-nt').textContent, QCAT.Tutorial.k]; });
  check('a step that takes long can be skipped, but nobody is pushed', JSON.stringify(slow) === '[true,false,"Skip this one",0]', slow);
  await page.close();
};
await Promise.all([['desk', 1280, 720, 0], ['up', 390, 844, 1], ['side', 844, 390, 1]].map(play));
await browser.close();
console.log(errors.length ? 'ERRORS:\n' + errors.join('\n') : 'ERRORS: none'); console.log(fails.length ? 'FAILED: ' + fails.join(', ') : 'ALL PASSED'); process.exit(errors.length || fails.length ? 1 : 0);
