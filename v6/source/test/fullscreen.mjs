// fullscreen asks the browser for Escape, and Escape closes whatever is open, one layer at a time, without leaving fullscreen.
// (a scripted key never reaches the browser's own "Escape leaves fullscreen", so that half needs a real key press in a real window)
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import http from 'node:http'; import fs from 'node:fs';
const root = path.dirname(new URL(import.meta.url).pathname);
const srv = http.createServer((q, r) => { r.setHeader('content-type', 'text/html; charset=utf-8'); r.end(fs.readFileSync(path.join(root, 'harness.html'))); }).listen(0);
await new Promise(r => srv.on('listening', r));
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
const errors = []; page.on('pageerror', e => errors.push(e.message)); page.on('console', m => { if (m.type() === 'error') errors.push('console: ' + m.text()); });
await page.addInitScript(() => {
  window.__ask = []; const K = Object.getPrototypeOf(navigator.keyboard), lock = K.lock, unlock = K.unlock, req = Element.prototype.requestFullscreen;
  K.lock = function (keys) { __ask.push('lock ' + keys); return lock.call(this, keys); }; K.unlock = function () { __ask.push('unlock'); return unlock.call(this); };
  Element.prototype.requestFullscreen = function (o) { __ask.push('option ' + (o && o.keyboardLock)); return req.call(this, o); };
  try { localStorage.setItem('qcat:quality', '"low"'); } catch (e) {}
});
const ev = (f, a) => page.evaluate(f, a), fails = [], check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + k).padEnd(48), JSON.stringify(v)); if (!ok) fails.push(k); };
const wait = ms => page.waitForTimeout(ms), see = () => ev(() => ({ full: !!document.fullscreenElement, state: QCAT.Game.state, open: [...document.querySelectorAll('.screen')].filter(s => !s.hidden).map(s => s.id).join() }));
const esc = async () => { await page.keyboard.press('Escape'); await wait(120); return see(); };
await page.goto('http://localhost:' + srv.address().port + '/'); await wait(700);
await ev(() => { QCAT.Save.d.tut = true; QCAT.Save.d.life.runs = 3; QCAT.Save.write(); });

await page.click('#s-full'); await wait(400);
let r = { ...await see(), ask: await ev(() => __ask) };
check('fullscreen asks for Escape', r.full && r.ask.join() === 'option browser,lock Escape', r);

// every menu that opens over the title or the pause menu
const open = { settings: from => QCAT.Screens.settings(from), grants: from => QCAT.Screens.grants(from), cabinet: from => QCAT.Screens.cabinet(from), guide: from => QCAT.Guide.show(from), notebook: from => QCAT.LabNotes.open(from) };
const menus = async (from, list) => { for (const k of list) { await ev(`(${open[k]})('${from}')`); await wait(80); const a = await see(), b = await esc(); check(`Escape closes ${k} over ${from}`, a.open.includes('scr-') && a.open !== from && b.open === from && b.full, [a.open, b.open]); } };
await menus('scr-title', Object.keys(open));
await ev(() => QCAT.UI.openSetup('campaign')); await wait(80); r = await esc(); check('Escape closes the setup', r.open === 'scr-title' && r.full, r);

// a run: pause, a menu over the pause, back to the pause, back to the run
await ev(() => { QCAT.UI.start(2, 'arcade', { variant: 'campaign', diff: 'graduate' }); document.getElementById('scr-choice').hidden = true; QCAT.Game.state = 'playing'; QCAT.Player.invuln = 999; QCAT.Game.card = null; }); await wait(200);
r = await esc(); check('Escape pauses', r.state === 'paused' && r.open === 'scr-pause' && r.full, r);
await menus('scr-pause', ['settings', 'guide', 'notebook']);
await page.click('#p-photo'); await wait(100); r = await esc(); check('Escape leaves photo mode', r.open === 'scr-pause' && r.full && !await ev(() => QCAT.Photo.on), r);
r = await esc(); await wait(300); check('Escape resumes, and stays resumed', r.state === 'playing' && r.open === '' && r.full && (await see()).state === 'playing', r);

await ev(() => QCAT.UI.toTitle()); await wait(200); await page.click('#s-full'); await wait(400);
r = { ...await see(), ask: await ev(() => __ask.slice(-1)) }; check('leaving gives the key back', !r.full && r.ask[0] === 'unlock', r);

await browser.close(); srv.close();
console.log(fails.length ? 'FAILED: ' + fails.join(', ') : 'ALL PASSED'); console.log('ERRORS:', errors.length ? errors.join('\n') : 'none');
if (fails.length || errors.length) process.exitCode = 1;
