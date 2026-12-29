// Clearer fights: messages wait for a calm moment, a mark shows where a fold lands, and auto-aim opens the Local Realist's armour
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path';
const url = 'file://' + path.join(path.dirname(new URL(import.meta.url).pathname), 'harness.html');
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
const errors = []; page.on('pageerror', e => errors.push(e.message + ' ' + (e.stack || '').split('\n')[1])); page.on('console', m => { if (m.type() === 'error') errors.push('console: ' + m.text()); });
await page.addInitScript(() => { try { localStorage.setItem('qcat:quality', '"low"'); } catch (e) {} });
const ev = (f, a) => page.evaluate(f, a), fails = [], check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + k).padEnd(66), JSON.stringify(v)); if (!ok) fails.push(k); };
await page.goto(url); await page.waitForTimeout(700);
await ev(() => {
  const Q = QCAT, D = Q.Director; Q.Save.d.tut = true; Q.Save.d.life.runs = 3; Q.Save.d.ach = {};
  window.T = {
    toast() { const t = document.getElementById('toast'); return t.classList.contains('on') ? t.innerText : ''; },
    // a run in the middle of a fight that goes on by itself for as long as it takes
    fight() { Q.UI.hideAll(); Q.UI.start(6, 'arcade', { variant: 'endless', diff: 'graduate' }); document.getElementById('scr-choice').hidden = true; Q.Game.state = 'playing'; Q.Game.card = null; Q.Announce && Q.Announce.clear(); D.phase = 'fight'; D.t = 9; D.budget = 0; Q.Game.enemies.length = 0; const e = Q.Game.addEnemy('proton', 60, 60); e.spawning = 0; e.hp = 1e9; Q.Player.invuln = 1e9; Q.Player.x = 1500; Q.Player.y = 900; Q.UI.hushToasts(); },
  };
});
const wait = ms => page.waitForTimeout(ms), toast = () => ev(() => T.toast());

// ----- messages wait -----
await ev(() => { T.fight(); QCAT.Ach.unlock('perfect1'); QCAT.Ach.unlock('coin'); QCAT.Game.toasts.clear(); QCAT.Game.toastOnce('hint-hole', 'A tip about holes.'); });
await wait(1500); let r = await toast(); check('nothing pops up in the middle of a fight', r === '', r);
r = await ev(() => { const D = QCAT.Director; return { calm: QCAT.Game.calm(), queue: QCAT.UI.toastQ.length }; }); check('they are waiting', !r.calm && r.queue === 3, r);
await ev(() => QCAT.UI.pause()); await wait(900); r = await toast(); const q = await ev(() => QCAT.UI.toastQ.length); check('nor over the pause menu, and a pause keeps them', r === '' && q === 3, [r, q]);
await ev(() => { QCAT.UI.resume(); QCAT.Game.countT = 0; QCAT.Game.enemies.length = 0; }); await page.waitForFunction(() => T.toast(), null, { timeout: 6000 }).catch(() => {});
r = await ev(() => ({ text: T.toast(), phase: QCAT.Director.phase, lines: document.querySelectorAll('#toast p').length })); check('after the wave they come, the publications in one line', r.phase !== 'fight' && r.lines === 2 && /^Published: .+ and .+\. \+\d+ citations/.test(r.text) && /A tip about holes/.test(r.text), r);
r = await ev(() => { const Q = QCAT, D = Q.Director, G = Q.Game, o = {}, was = [D.phase, D.t]; for (const [k, p, t] of [['clear', 'clear', 0.1], ['new wave', 'intro', 0.2], ['about to spawn', 'intro', 2], ['fight', 'fight', 5], ['before a boss', 'bossIntro', 0.2], ['boss', 'boss', 5], ['boss beaten', 'bossDead', 0.2]]) { D.phase = p; D.t = t; o[k] = G.calm(); } D.phase = 'clear'; Q.Player.dead = true; o['dead'] = G.calm(); Q.Player.dead = false; [D.phase, D.t] = was; return o; });
check('what counts as calm', JSON.stringify(Object.values(r)) === '[true,true,false,false,true,false,true,false]', r);
await ev(() => { T.fight(); QCAT.Director.phase = 'clear'; QCAT.Director.t = 0; QCAT.Save.d.ach = {}; QCAT.Ach.unlock('perfect1'); QCAT.Ach.unlock('coin'); }); await wait(250); r = await toast(); check('two in the same moment of calm share a line', /^Published: Clean collapse and Coin flip/.test(r), r);
await ev(() => { T.fight(); QCAT.UI.note('Progress is not being saved', 'x', 900, { now: true }); }); await wait(200); r = await toast(); check('a warning about the save does not wait', /not being saved/.test(r), r); await wait(900);
await ev(() => { T.fight(); QCAT.Ach.unlock('odds'); QCAT.Ach.unlock('phase5'); QCAT.Game.lives = 0; QCAT.Game.gameOver(); }); await wait(300);
r = await ev(() => { const d = [...document.querySelectorAll('#over-report div')].find(x => x.firstChild.textContent === 'Published'); return { row: d && d.lastChild.textContent, names: ['odds', 'phase5'].map(k => QCAT.ACH.find(a => (a.id || a[0]) === k)).map(a => a.name || a[1]) }; });
check('the final report names the ones that never got a calm moment', !!r.row && r.names.every(n => r.row.includes(n)), r);
await ev(() => { T.fight(); QCAT.Ach.unlock('tesseract'); QCAT.Game.toastOnce('hint-x', 'An old tip.'); QCAT.UI.toTitle(); }); await wait(900); r = await toast(); check('leaving a run: the publication is still told, the tip is dropped', /^Published/.test(r) && !/old tip/.test(r), r);

// ----- where a fold lands -----
r = await ev(() => { const Q = QCAT, P = Q.Player, bad = []; let n = 0; T.fight(); Q.Game.enemies.length = 0; Q.Director.phase = 'fight';
  for (const cats of [2, 4, 8, 16]) for (const s of [[1, 0], [0, -1], [-0.7, 0.7], [0, 0]]) for (const tele of [0, 90]) {
    P.reset(1500, 900); P.fridge = 9; while (P.n < cats) { P.splitCd = 0; P.split(); } Q.debug.ff(0.7, false); Q.EB.n = 0; Q.Mods.teleport = tele; P.steer = s; P.foldCd = 0;
    const to = P.landing(), at = [P.x + to.x, P.y + to.y], furthest = Math.max(...P.branches.map(b => b.ox * s[0] + b.oy * s[1]));
    if (!!to.cat !== !!(s[0] || s[1])) bad.push(['cat', cats, s]); if (to.cat && Math.abs(to.cat.ox * s[0] + to.cat.oy * s[1] - furthest) > 1e-6) bad.push(['furthest', cats, s]);
    if (!P.fold()) { P.dead = false; continue; } P.finishFold(); P.folding = 0; if (Math.hypot(P.x - at[0], P.y - at[1]) > 1e-6) bad.push(['lands', cats, s, tele]); n++; }
  Q.Mods.teleport = 0; return { n, bad }; });
check('the fold lands exactly where the mark says', r.n >= 24 && !r.bad.length, r);
r = await ev(() => { const Q = QCAT, P = Q.Player, G = Q.Game, o = {}; let k = 0; const ctx = Q.R.ctx, real = P.drawLanding; const strokes = f => { P.mark = null; f(); k = 0; const c = new Proxy(document.createElement('canvas').getContext('2d'), { get: (t, p) => p === 'stroke' ? () => k++ : typeof t[p] === 'function' ? t[p].bind(t) : t[p], set: (t, p, v) => (t[p] = v, true) }); P.drawLanding(c, 34); return k; };
  P.reset(1500, 900); o.one = strokes(() => {}); P.fridge = 9; P.splitCd = 0; P.split(); o.two = strokes(() => { P.foldCd = 0; }); o.recharging = strokes(() => { P.foldCd = 0.5; }); P.foldCd = 0; const m = G.mode; G.mode = 'attract'; o.title = strokes(() => {}); G.mode = m; return o; });
check('shown with two cats or more and a fold ready, not on the title', r.one === 0 && r.two === 1 && r.recharging === 0 && r.title === 0, r);

// ----- the hitbox dot -----
r = await ev(() => { const Q = QCAT, P = Q.Player, S = Q.Settings, was = S.bigDots, o = {}; Q.UI.start(6, 'arcade', { variant: 'endless', diff: 'graduate' }); P.fridge = 9; P.splitCd = 0; P.split(); Q.debug.ff(0.5, false); P.mark = null; P.shield = 0; for (const b of P.branches) b.grace = 0;
  const dots = () => { const real = document.createElement('canvas').getContext('2d'), hr = Q.Game.hitR(); let n = 0, al = 1; const c = new Proxy(real, { get: (t, p) => p === 'arc' ? (x, y, r) => { if (Math.abs(r - hr) < 1e-6 && t.globalAlpha > 0.9) n++; t.arc(x, y, r, 0, 6.3); } : typeof t[p] === 'function' ? t[p].bind(t) : t[p], set: (t, p, v) => (t[p] = v, true) }); P.draw(c); return n; };
  S.bigDots = false; P.focusK = 0; o.normal = dots(); P.focusK = 1; o.focusing = dots(); P.focusK = 0; S.bigDots = true; o.always = dots(); S.bigDots = was; o.cats = P.n; return o; });
check('the hitbox dot shows only while focusing, or always if you want', r.normal === 0 && r.focusing === r.cats && r.always === r.cats, r);

// ----- the Local Realist -----
r = await ev(() => { const Q = QCAT, G = Q.Game, P = Q.Player; Q.debug.start(0, 'lab'); G.removeBoss(); const b = G.spawnBoss('bell', 0), D = Q.BOSS_DEFS.bell; Q.Director.phase = 'boss'; b.x = 1100; b.y = 300; b.t = 20; const near = p => [0, 1].map(k => { const d = D.det(b, k); return Math.hypot(p.x - d[0], p.y - d[1]); }), aim = () => G.autoAimOf(b, P.x, P.y), o = {};
  P.x = 700; P.y = 700; b.hitT = [19, 18]; o.right = near(aim())[1]; b.hitT = [19, 19.5]; o.left = near(aim())[0]; P.x = 1500; o.leftFromTheRight = near(aim())[0]; b.violT = 3; const c = aim(); o.core = Math.hypot(c.x - b.x, c.y - b.y); return o; });
check('auto-aim takes the detector that waited longest, then the core', r.right < 60 && r.left < 60 && r.leftFromTheRight < 60 && r.core === 0, r);
r = await ev(() => { const Q = QCAT, G = Q.Game; G.noRender = true; Q.debug.start(0, 'lab'); Q.debug.bot(true); G.removeBoss(); const b = G.spawnBoss('bell', 0); Q.Director.phase = 'boss'; let t = 0, n = 0, was = false; while (!b.dead && t < 90) { G.lives = 9; G.frame(1 / 60); t += 1 / 60; if (b.violT > 0 && !was) n++; was = b.violT > 0; } Q.debug.bot(false); G.noRender = false; return { armourDown: n, seconds: Math.round(t) }; });
check('the autopilot breaks its armour within 90 seconds', r.armourDown >= 1, r);
check('no errors', !errors.length, errors.slice(0, 3));
await browser.close(); console.log(fails.length ? 'FAILED: ' + fails.join(' | ') : 'all passed'); process.exit(fails.length ? 1 : 0);
