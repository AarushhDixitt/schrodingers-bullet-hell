// The one-page paper about a run, the obituary of a cat that didn't die, and lab codes. OUT=<folder> also takes pictures
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import http from 'node:http'; import fs from 'node:fs';
const root = path.dirname(new URL(import.meta.url).pathname), out = process.env.OUT; if (out) fs.mkdirSync(out, { recursive: true });
const srv = http.createServer((q, r) => { r.setHeader('content-type', 'text/html; charset=utf-8'); r.end(fs.readFileSync(path.join(root, 'harness.html'))); }).listen(0);
await new Promise(r => srv.on('listening', r)); const url = 'http://localhost:' + srv.address().port + '/';
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await (await browser.newContext({ viewport: { width: 1280, height: 720 }, permissions: ['clipboard-read', 'clipboard-write'] })).newPage();
const errors = []; page.on('pageerror', e => errors.push(e.message + ' ' + (e.stack || '').split('\n')[1])); page.on('console', m => { if (m.type() === 'error') errors.push('console: ' + m.text()); });
await page.addInitScript(() => { try { localStorage.setItem('qcat:quality', '"low"'); } catch (e) {} });
const ev = (f, a) => page.evaluate(f, a), fails = [], check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + k).padEnd(70), JSON.stringify(v)); if (!ok) fails.push(k); };
await page.goto(url); await page.waitForTimeout(out ? 5000 : 700);
await ev(() => { const Q = QCAT; Q.Save.d.tut = true; window.RUN = (won, o = {}) => { Q.UI.start(6, 'arcade', { variant: 'campaign', diff: o.diff || 'graduate' }); document.getElementById('scr-choice').hidden = true; Q.Game.state = 'playing'; Q.debug.ff(0.2, false); Object.assign(Q.Game.stats, { time: 900, kills: 312, splits: 40, folds: 31, perfect: 7, survived: 14, maxBranches: 16, bossKills: 3, grazes: 88, deaths: 2, log10p: -9.2, lastCause: 'bullet', deadName: 'Dr. Pickle', lucky: { p: 0.5, wave: 4, cause: 'proton', n: 2 }, lost: ['Mochi', 'Kiwi', 'Bessel', 'Berry', 'Kiwi'].map(name => ({ name, wave: 3, cause: 'bullet' })) }, o.stats || {}); if (o.wave) Q.Game.wave = o.wave; if (won) Q.Game.victory(); else { Q.Game.lives = 0; Q.Game.gameOver(); } }; });

// ----- every kind of run gets whole sentences -----
let r = await ev(() => { const Q = QCAT, P = Q.Paper, bad = [], odd = /[{}]|undefined|NaN|\bnull\b(?! hyp)/, kinds = { plain: {}, nothing: { kills: 0, splits: 0, folds: 0, perfect: 0, survived: 0, maxBranches: 1, bossKills: 0, grazes: 0, deaths: 1, time: 40, lucky: null, lost: [], log10p: 0 }, one: { kills: 1, splits: 1, folds: 0, survived: 1, maxBranches: 2, bossKills: 1, deaths: 1, lost: [{ name: 'Mochi', wave: 1, cause: 'bullet' }], lucky: { p: 0.9, wave: 9, cause: 'The Celestial Die', n: 10 } } }; let n = 0, seen = 0;
  for (const [k, stats] of Object.entries(kinds)) for (const won of [false, true]) { RUN(won, { stats }); for (let i = 0; i < 60; i++) { P.write(won, 'A title'); const S = P.sheet, all = [...S.parts.map(p => p.text), ...S.comments, ...S.refs, S.verdict, P.alive()]; n++; if (S.comments.length !== 4 || S.parts.some(p => !p.text) || all.some(t => !t || odd.test(t) || /\b1 (cats|times|waves|particles|measurements|branches)\b/.test(t))) bad.push([k, won, all]); seen += /Mochi/.test(P.alive()); } }
  return { n, bad: bad.slice(0, 3), seen }; });
check('every kind of run gets whole sentences', r.n === 360 && !r.bad.length && r.seen > 0, r);

// ----- the page -----
await ev(() => RUN(false)); await page.waitForTimeout(400); if (out) await page.screenshot({ path: path.join(out, 'over.png') });
await page.click('#b-over-paper'); await page.waitForTimeout(400);
r = await ev(() => { const p = document.querySelector('#scr-paper .panel'); return { shown: !document.getElementById('scr-paper').hidden, title: document.getElementById('s1-title').textContent === QCAT.Game.stats.paperTitle, by: document.getElementById('s1-by').textContent, stamp: document.getElementById('s1-stamp').textContent, spill: p.scrollHeight - p.clientHeight, h: p.getBoundingClientRect().height }; });
check('the page opens under the title the report has, without scrolling', r.shown && r.title && /^Dr\. Pickle1, Kiwi, Berry, Bessel and 1 more2/.test(r.by) && r.stamp && r.spill < 2 && r.h <= 720, r);
if (out) for (const [n, w, h] of [['desktop', 1280, 720], ['upright', 390, 844], ['sideways', 844, 390]]) { await page.setViewportSize({ width: w, height: h }); await page.waitForTimeout(300); await page.screenshot({ path: path.join(out, 'paper-' + n + '.png') }); }
for (const w of [390, 844]) { await page.setViewportSize({ width: w, height: w === 390 ? 844 : 390 }); await page.waitForTimeout(150); const x = await ev(() => { const p = document.querySelector('#scr-paper .panel'); return p.scrollWidth - p.clientWidth; }); check('nothing sticks out sideways at ' + w, x <= 0, x); }
await page.setViewportSize({ width: 1280, height: 720 }); await page.keyboard.press('Escape'); await page.waitForTimeout(150);
r = await ev(() => [document.getElementById('scr-paper').hidden, document.getElementById('scr-over').hidden]); check('Escape goes back to the report', r.join() === 'true,false', r);
await ev(() => RUN(true, { wave: 40 })); await page.waitForTimeout(400);
r = await ev(() => { const o = document.getElementById('win-obit'), p = document.querySelector('#scr-win .panel'); return { text: o.textContent, spill: p.scrollHeight - p.clientHeight, btn: !!document.getElementById('b-win-paper') }; });
check('whoever wins gets an obituary, withdrawn', /has not died/.test(r.text) && r.btn, r);
if (out) { for (const [n, w, h] of [['desktop', 1280, 720], ['upright', 390, 844], ['sideways', 844, 390]]) { await page.setViewportSize({ width: w, height: h }); await page.waitForTimeout(300); await page.screenshot({ path: path.join(out, 'win-' + n + '.png') }); } await page.setViewportSize({ width: 1280, height: 720 }); }

// ----- lab codes -----
r = await ev(() => { const Q = QCAT, L = Q.LAB_IDS, ok = { laws: L.laws.filter(x => !Q.LAWS[x]).concat(Object.keys(Q.LAWS).filter(x => !L.laws.includes(x))), bosses: L.bosses.filter(x => !Q.BOSS_DEFS[x]) }; let bad = 0, noticed = 0, tries = 0;
  for (let k = 0; k < 40; k++) { const some = (a, n) => a.filter(() => Math.random() < n / a.length), s = { laws: some(L.laws, 3), boss: Math.random() < 0.5 ? L.bosses[k % 10] : '', cats: Math.random() < 0.5 ? 5 + k % 4 : 0, cheats: some(L.cheats, 2), things: some(L.things, 4).map((t, i) => [t, 1 + i % 16]) }, c = Q.writeLab(L, s); if (JSON.stringify(Q.readLab(L, 'look: ' + c.toLowerCase() + ' ok?')) !== JSON.stringify(s)) bad++; for (let i = 5; i < c.length; i++) { if (c[i] === '-') continue; tries++; if (!Q.readLab(L, c.slice(0, i) + (c[i] === '7' ? '8' : '7') + c.slice(i + 1)) || c[i] === '7') noticed++; } }
  return { ...ok, bad, missed: tries - noticed }; });
check('codes come back as they were, and a wrong letter is noticed', !r.laws.length && !r.bosses.length && !r.bad && !r.missed, r);
r = await ev(async () => { const Q = QCAT, U = Q.UI, o = {}, press = (box, t) => [...document.querySelectorAll('#' + box + ' button')].find(b => b.textContent === t).click(); U.start(0, 'lab'); press('lab-anoms', Q.LAWS.tunnel.name); press('lab-spawn', 'Protons ×3'); press('lab-spawn', 'Protons ×3'); press('lab-spawn', 'Logical qubits ×2'); press('lab-events', document.querySelector('#lab-events button').textContent); press('lab-cheats', '64 cats'); press('lab-cheats', 'Bullet time'); press('lab-boss', Q.BOSS_DEFS.die.name);
  o.code = U.labCode(); o.has = Q.readLab(Q.LAB_IDS, o.code); U.start(0, 'lab'); o.empty = Q.readLab(Q.LAB_IDS, U.labCode()); U.labLoad(o.code); o.same = U.labCode() === o.code; o.boss = Q.Game.boss.type; o.law = Q.Anom.active('tunnel'); o.cats = Q.Player.n; o.slow = Q.Game.debugSpeed; Q.debug.speed(1); Q.debug.ff(1.5, false); o.mobs = Q.Game.enemies.filter(e => e.type === 'proton').length; o.wrong = U.labLoad('LAB1-00000'); return o; });
check('a setup goes into a code and comes back', r.has.things.length === 3 && r.has.boss === 'die' && r.has.cats === 6 && !r.empty.things.length && !r.empty.boss && !r.empty.laws.length && r.same && r.boss === 'die' && r.law && r.cats === 64 && r.slow === 0.4 && r.mobs >= 4 && r.wrong === false, r);
r = await ev(() => { const Q = QCAT, U = Q.UI, bad = []; U.start(0, 'lab'); for (const t of Q.LAB_IDS.things) { const c = Q.writeLab(Q.LAB_IDS, { laws: [], boss: '', cats: 0, cheats: [], things: [[t, 1]] }); U.labLoad(c); if (U.labCode() !== c) bad.push(t); } return bad; });
check('every thing a code can name can be called here', !r.length, r);
await ev(() => { document.getElementById('lab').classList.remove('min'); QCAT.UI.labLoad(QCAT.writeLab(QCAT.LAB_IDS, { laws: ['planck'], boss: '', cats: 0, cheats: [], things: [] })); }); await page.click('#lab-copy'); await page.click('#lab-clear'); await ev(() => QCAT.Anom.set([])); await page.click('#lab-load'); await page.waitForTimeout(300);
r = await ev(() => QCAT.Anom.ids()); check('Copy this setup, then Load a copied code', r.join() === 'planck', r);
if (out) await page.screenshot({ path: path.join(out, 'lab.png') });
r = await ev(() => { const c = document.getElementById('lab-code'); QCAT.Anom.set([]); c.hidden = false; return true; }); await page.fill('#lab-code', 'try this: LAB1-'); r = await ev(() => document.getElementById('lab-code').hidden); check('the box waits for a whole code', r === false, r);

console.log(errors.length ? 'errors: ' + errors.slice(0, 5).join(' | ') : 'no errors'); if (errors.length) fails.push('errors');
console.log(fails.length ? 'FAILED: ' + fails.join(', ') : 'ALL OK'); await browser.close(); srv.close(); process.exit(fails.length ? 1 : 0);
