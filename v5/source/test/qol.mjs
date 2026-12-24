// quality of life: continuing a saved run, the countdown after a pause, second presses, hold or toggle, controller buttons
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import http from 'node:http'; import fs from 'node:fs';
const root = path.dirname(new URL(import.meta.url).pathname);
// served over http: headless Chromium often drops a file:// page's storage when it is opened again, and this test is about storage
const srv = http.createServer((q, r) => { r.setHeader('content-type', 'text/html; charset=utf-8'); r.end(fs.readFileSync(path.join(root, 'harness.html'))); }).listen(0);
await new Promise(r => srv.on('listening', r)); const url = 'http://localhost:' + srv.address().port + '/';
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
const errors = []; page.on('pageerror', e => errors.push(e.message + ' ' + (e.stack || '').split('\n')[1])); page.on('console', m => { if (m.type() === 'error') errors.push('console: ' + m.text()); });
await page.addInitScript(() => { // a stand-in controller the test can press
  window.__pad = null; const real = navigator.getGamepads.bind(navigator); navigator.getGamepads = () => window.__pad ? [window.__pad] : real();
  window.__mk = () => window.__pad = { connected: true, index: 0, id: 'Test pad', axes: [0, 0, 0, 0], buttons: Array.from({ length: 16 }, () => ({ pressed: false, value: 0 })) };
  window.__btn = (i, on) => { window.__pad.buttons[i] = { pressed: on, value: on ? 1 : 0 }; };
  try { localStorage.setItem('qcat:quality', '"low"'); } catch (e) {}
});
const ev = (f, a) => page.evaluate(f, a), fails = [], check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + k).padEnd(48), JSON.stringify(v)); if (!ok) fails.push(k); };
const open = async () => { await page.goto(url); await page.waitForTimeout(700); }, frames = ms => page.waitForTimeout(ms);
await open();
await ev(() => { const d = QCAT.Save.d; d.tut = true; d.life.runs = 3; d.reached.graduate = 3; d.unlock.endless = d.unlock.programme = true; QCAT.Save.write(); });

// ----- a campaign run, closed in the middle of wave 6 -----
let r = await ev(() => {
  const Q = QCAT; Q.UI.start(5, 'arcade', { variant: 'campaign', diff: 'graduate' }); Q.Mods.choose('qb'); Q.Mods.take('rate'); document.getElementById('scr-choice').hidden = true; Q.Game.state = 'playing';
  Q.Game.score = 12345; Q.Player.coh = 100; Q.Player.split(); Q.debug.ff(0.5); Q.Player.splitCd = 0; Q.Player.coh = 80; Q.Player.split(); Q.Game.stats.shapes.add(4); Q.Game.stats.time = 60;
  Q.Director.start(6); const G = Q.Game, snap = { wave: G.wave, score: G.score, lives: G.lives, n: Q.Player.n, name: Q.Player.name, names: Q.Player.branches.map(b => b.name).join(), school: Q.Mods.school, perks: { ...Q.Mods.perks }, anom: Q.Director.def.anom.join(), time: G.stats.time };
  Q.Game.score += 999; Q.Game.onPlayerDeath('laser', 0, 0); return snap;
});
await open();
let t = await ev(() => ({ label: document.getElementById('b-continue').innerText, hidden: document.getElementById('b-continue').hidden, start: document.getElementById('b-start').innerText.trim() }));
check('Continue on the title', !t.hidden && /wave 6/i.test(t.label) && /new run/i.test(t.start), t);
await page.click('#b-continue'); await frames(300);
let u = await ev(() => { const Q = QCAT, G = Q.Game; return { wave: G.wave, score: G.score, lives: G.lives, n: Q.Player.n, name: Q.Player.name, names: Q.Player.branches.map(b => b.name).join(), school: Q.Mods.school, perks: { ...Q.Mods.perks }, anom: Q.Director.def.anom.join(), time: G.stats.time, shapes: G.stats.shapes instanceof Set, state: G.state, diff: G.diffId, start: Q.UI.lastCfg.wave }; });
check('the run came back as it was', ['wave', 'score', 'n', 'name', 'names', 'school', 'anom'].every(k => u[k] === r[k]) && u.perks.rate === 1 && u.shapes && u.state === 'playing' && u.diff === 'graduate' && u.start === 5, u);
check('a life lost mid-wave stays lost', u.lives === r.lives - 1, [r.lives, u.lives]);
await ev(() => { QCAT.Player.invuln = 99; QCAT.debug.ff(6); }); check('it plays on', await ev(() => QCAT.Game.state === 'playing' && QCAT.Game.t > 4), await ev(() => QCAT.Game.enemies.length + QCAT.Game.spawns.length));

// ----- second presses, and quitting keeps the run -----
await ev(() => { QCAT.Game.card = null; QCAT.UI.pause(); }); await page.click('#b-quit'); await frames(80);
r = await ev(() => ({ st: QCAT.Game.state, btn: document.getElementById('b-quit').innerText, sub: document.getElementById('pause-sub').innerText }));
check('one press of Quit only asks', r.st === 'paused' && /again/i.test(r.btn) && /wave 6/.test(r.sub), r);
await page.click('#b-restart'); r = await ev(() => [QCAT.Game.state, document.getElementById('b-quit').innerText, document.getElementById('b-restart').innerText]); check('asking moves to the other button', r[0] === 'paused' && /quit/i.test(r[1]) && /again/i.test(r[2]), r);
await page.click('#b-quit'); await frames(300); const h0 = await ev(() => QCAT.Save.d.hist.length); await page.click('#b-quit'); await frames(200);
r = await ev(() => ({ st: QCAT.Game.state, cont: !document.getElementById('b-continue').hidden, hist: QCAT.Save.d.hist.length })); check('Quit keeps the run', r.st === 'title' && r.cont && r.hist === h0, r);
await ev(() => QCAT.UI.start(1, 'tutorial')); await frames(100); await ev(() => QCAT.UI.toTitle()); check('the tutorial leaves it alone', await ev(() => !!QCAT.RunSave.load()), true);
// a new run asks first, then the old one goes on the record
await page.click('#b-start'); await frames(200); await page.click('#b-begin'); await frames(300);
r = await ev(() => ({ st: QCAT.Game.state, btn: document.getElementById('b-begin').innerText })); check('Begin asks before ending it', r.st === 'title' && /again/i.test(r.btn), r);
await page.click('#b-begin'); await frames(200);
r = await ev(() => ({ st: QCAT.Game.state, hist: QCAT.Save.d.hist.length, o: QCAT.Save.d.hist[0], n: QCAT.RunSave.sn && QCAT.RunSave.sn.n })); check('the old run is on the record', r.hist === h0 + 1 && r.o.o === 'quit' && r.o.w === 6 && r.o.s >= 12345, r);

// ----- dying for good clears it -----
await ev(() => { document.getElementById('scr-choice').hidden = true; QCAT.Game.state = 'playing'; QCAT.Game.lives = 1; QCAT.Player.die('laser', 0, 0); QCAT.debug.ff(4); }); check('a finished run is not offered', await ev(() => !QCAT.RunSave.load() && localStorage.getItem('qcat:run') === null), await ev(() => QCAT.Game.state));

// ----- the countdown -----
await ev(() => { QCAT.UI.start(2, 'arcade', { variant: 'campaign', diff: 'graduate' }); QCAT.debug.ff(5); QCAT.Player.invuln = 99; QCAT.Game.card = null; QCAT.UI.pause(); QCAT.UI.resume(); });
const t0 = await ev(() => QCAT.Game.t); await frames(500); r = await ev(() => [QCAT.Game.countT, QCAT.Game.t]); check('it holds still while counting', r[0] > 0 && r[1] === t0, r);
await ev(() => QCAT.UI.pause()); r = await ev(() => [QCAT.Game.state, QCAT.Game.countT]); check('it can be paused again', r[0] === 'paused' && r[1] === 0, r);
await ev(() => QCAT.UI.resume()); await page.waitForFunction(x => QCAT.Game.t > x, t0, { timeout: 15000 }); check('then the run moves', true, await ev(() => QCAT.Game.t));
await ev(() => { QCAT.Settings.countdown = false; QCAT.UI.pause(); QCAT.UI.resume(); }); check('it can be turned off', await ev(() => QCAT.Game.countT === 0), true);

// ----- hold or toggle -----
const tap = async k => { await page.keyboard.down(k); await frames(90); await page.keyboard.up(k); await frames(120); };
await tap('ShiftLeft'); check('hold: focus ends with the key', await ev(() => !QCAT.Player.focusing), true);
await ev(() => { QCAT.Settings.focusMode = QCAT.Settings.sprintMode = 'toggle'; QCAT.Player.coh = 100; });
await tap('ShiftLeft'); const f1 = await ev(() => QCAT.Player.focusing); await tap('ShiftLeft'); const f2 = await ev(() => QCAT.Player.focusing); check('toggle: focus on, then off', f1 && !f2, [f1, f2]);
await ev(() => { QCAT.Player.fridge = 20; }); await tap('AltLeft'); await frames(500); const s1 = await ev(() => QCAT.Player.sprinting); await tap('AltLeft'); const s2 = await ev(() => QCAT.Player.sprinting || QCAT.Input.sprintOn); check('toggle: sprint on, then off', s1 && !s2, [s1, s2]);
await ev(() => { QCAT.Settings.focusMode = QCAT.Settings.sprintMode = 'hold'; });

// ----- controller -----
await ev(() => { __mk(); __pad.axes[0] = 1; }); await frames(200); check('the stick is seen', await ev(() => QCAT.Input.padActive), true);
await ev(() => { __pad = null; }); await frames(200);
r = await ev(() => ({ st: QCAT.Game.state, sub: document.getElementById('pause-sub').innerText })); check('unplugging pauses', r.st === 'paused' && /disconnected/.test(r.sub), r);
await ev(() => { QCAT.UI.resume(); }); await frames(200); check('and does not pause twice', await ev(() => QCAT.Game.state === 'playing'), true);
// settings: whatever you pick, the row says in one line what that choice does, and picking another moves nothing
r = await ev(() => {
  const S = QCAT.Screens, keep = JSON.stringify(QCAT.Settings), bad = []; let picks = 0; S.settings('scr-title');
  for (let i = 0; i < document.querySelectorAll('#set-tabs .tab').length; i++) {
    document.querySelectorAll('#set-tabs .tab')[i].click();
    for (const row of document.querySelectorAll('#set-body .srow')) {
      const name = row.querySelector('.lab').firstChild.textContent, now = row.querySelector('.now'), said = new Set(), h = row.offsetHeight; if (!now) { if (row.querySelector('.tog, .seg')) bad.push(name + ': says nothing'); continue; }
      const look = () => { picks++; const on = now.querySelectorAll('.on'); if (on.length !== 1) bad.push(name + ': ' + on.length + ' lines'); else said.add(on[0].textContent); if (row.offsetHeight !== h) bad.push(name + ': moves'); };
      const tog = row.querySelector('.tog'), seg = row.querySelectorAll('.seg button'), sel = row.querySelector('select');
      if (tog) { look(); tog.click(); look(); tog.click(); if (said.size !== 2) bad.push(name + ': same line twice'); }
      else if (seg.length) { const was = [...seg].find(b => b.getAttribute('aria-pressed') === 'true'); for (const b of seg) { b.click(); look(); } was.click(); if (said.size !== seg.length) bad.push(name + ': same line twice'); }
      else if (sel) { const was = sel.value; for (const o of sel.options) if (!o.disabled) { sel.value = o.value; sel.dispatchEvent(new Event('change')); look(); } sel.value = was; sel.dispatchEvent(new Event('change')); }
    }
  }
  Object.assign(QCAT.Settings, JSON.parse(keep)); S.close('scr-settings'); return { picks, bad };
}); check('every setting says what its choice does', r.picks > 60 && !r.bad.length, r);
await ev(() => { __mk(); QCAT.UI.pause(); QCAT.Screens.setTab = 'Controls'; QCAT.Screens.settings('scr-pause'); }); await frames(200);
const pads = () => ev(() => QCAT.Input.pads), press = async i => { await ev(i => __btn(i, true), i); await frames(120); await ev(i => __btn(i, false), i); await frames(120); };
const pb = n => page.locator('#set-body .keys').nth(1).locator('.kb').nth(n); // split 0 1 · fold 2 3 · focus 4 5 · dash 6 7 · pause 8 9
await pb(0).click(); await press(3); r = await pads(); check('split moves to Y', r.split[0] === 3, r);
await pb(0).click(); await press(1); r = await pads(); check('taking B swaps with fold', r.split[0] === 1 && r.fold[0] === 3, r);
await pb(1).click(); await press(9); r = await pads(); check('taking Start swaps with pause', r.split[1] === 9 && r.pause[0] === 7, r);
await pb(9).click(); await press(2); r = await pads(); check('the only sprint button is refused', r.dash[0] === 2 && r.pause.length === 1, r);
await open(); r = await pads(); check('it is remembered', r.split[0] === 1, r);

// ----- elites and QBism's reroll, planned at the start of each wave -----
r = await ev(() => {
  const Q = QCAT, D = Q.Director, out = {}, plan = (variant, diff, waves) => { Q.UI.start(1, 'arcade', { variant, diff }); return waves.map(n => { D.start(n); return D.def.boss ? 'boss' : D.def.elites; }); };
  out.endless = plan('endless', 'graduate', [1, 2, 3, 16, 31]); out.easy = plan('campaign', 'undergrad', [6, 10]); out.campaign = plan('campaign', 'graduate', [2, 6]);
  out.rolls = ['campaign', 'endless', 'programme'].map(variant => { Q.UI.start(1, 'arcade', { variant, diff: 'graduate' }); Q.Mods.rerolls = 1; Q.Player.rerolls = 0; D.start(2, variant === 'programme' ? { n: 2, anom: [], name: '', chapter: 1, level: 2, elites: 0 } : undefined); return Q.Player.rerolls; });
  Q.UI.toTitle(); return out;
});
check('Endless plans its elites', r.endless[0] === 0 && r.endless[1] === 0 && r.endless[2] === 1 && r.endless[3] === 2 && r.endless[4] === 3, r.endless);
check('the campaign keeps its own, none below Graduate', r.campaign[0] === 0 && r.campaign[1] >= 1 && r.easy.every(e => e === 0), [r.campaign, r.easy]);
check('the reroll comes back every wave', r.rolls.every(x => x === 1), r.rolls);

// ----- a daily run and a programme come back too -----
r = await ev(() => { const Q = QCAT, day = Q.Daily ? Q.Daily.today() : '2026-12-24'; Q.UI.start(1, 'arcade', { variant: 'endless', diff: 'graduate', daily: day }); for (let k = 0; k < 7; k++) Q.Seeded.r('meas'); Q.Director.start(2); const a = Q.Director.def.anom.join(), next = []; Q.UI.toTitle(); Q.UI.continueRun(); for (let k = 0; k < 1; k++) next.push(Q.Seeded.r('meas')); Q.Seeded.start('qcat-daily-' + day); for (let k = 0; k < 7; k++) Q.Seeded.r('meas'); return { wave: Q.Game.wave, daily: Q.Game.daily === day, same: Q.Director.def.anom.join() === a, roll: next[0] === Q.Seeded.r('meas') }; });
check('daily: same wave, same luck', r.wave === 2 && r.daily && r.same && r.roll, r);
r = await ev(() => { const Q = QCAT; Q.UI.start(1, 'arcade', { variant: 'programme', diff: 'graduate' }); Q.Programme.fund = 77; Q.Programme.node = Q.Programme.map[0][1]; Q.Programme.node.done = true; Q.Programme.layer = 1; Q.Programme.rooms = 1; Q.Programme.showMap(); return { map: JSON.stringify(Q.Programme.map), boss: Q.Programme.nextBoss }; });
await open(); await page.click('#b-continue'); await frames(200);
u = await ev(() => { const P = QCAT.Programme; return { map: JSON.stringify(P.map), boss: P.nextBoss, fund: P.fund, st: QCAT.Game.state, here: P.node === P.map[0][1], shown: !document.getElementById('scr-map').hidden, reach: P.reachable().length }; });
check('programme: back at the map', u.map === r.map && u.boss === r.boss && u.fund === 77 && u.st === 'map' && u.here && u.shown && u.reach > 0, { ...u, map: '…' });
await ev(() => { localStorage.setItem('qcat:run', '{"v":1,"variant":"campaign"'); }); await open(); check('a damaged save is ignored', await ev(() => document.getElementById('b-continue').hidden), true);

console.log(fails.length ? 'FAILED: ' + fails.join(', ') : 'ALL PASSED'); console.log('ERRORS:', errors.length ? '\n' + [...new Set(errors)].slice(0, 8).join('\n') : 'none');
await browser.close(); srv.close();
