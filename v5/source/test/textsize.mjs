// The Text size setting: phones start a little bigger, every size follows it, the one-page screens still fit and nothing runs off the side.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), url = 'file://' + path.join(here, 'harness.html');
const VIEWS = { upright: [428, 768, 1], small: [375, 600, 1], sideways: [926, 428, 1], desktop: [1440, 815, 0] };
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + (info ? '  ' + info : '')); };
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
await Promise.all(Object.entries(VIEWS).map(async ([name, [width, height, touch]]) => {
  const c = await b.newContext({ viewport: { width, height }, hasTouch: !!touch, isMobile: !!touch }), p = await c.newPage(), errs = [];
  p.on('pageerror', e => errs.push(e.message));
  await p.addInitScript(() => localStorage.setItem('qcat:quality', '"low"'));
  await p.goto(url); await p.waitForTimeout(900);
  const r = await p.evaluate(async () => {
    const { UI, Settings, Screens } = QCAT, $ = id => document.getElementById(id), wait = ms => new Promise(f => setTimeout(f, ms)), px = s => parseFloat(getComputedStyle(document.querySelector(s)).fontSize);
    // text of an open screen that is cut off at the side of the window, and whether a one-page screen scrolls
    const look = id => { const s = $(id), q = s.firstElementChild, out = [], w = document.createTreeWalker(s, NodeFilter.SHOW_TEXT);
      while (w.nextNode()) { const e = w.currentNode.parentElement; if (!w.currentNode.textContent.trim() || !e.checkVisibility()) continue; const g = document.createRange(); g.selectNodeContents(w.currentNode); const R = g.getBoundingClientRect(); if (R.width && (R.right > innerWidth + 1 || R.left < -1)) out.push(w.currentNode.textContent.trim().slice(0, 24)); }
      return { out, scrolls: q.scrollHeight > q.clientHeight + 2 }; };
    const o = { sizes: {}, bad: [] };
    for (const t of [1, 0.9, 1.15, 1.3]) {
      $('b-settings').click(); Screens.setTab = 'Display'; Screens.renderSettings();
      const i = [0.9, 1, 1.15, 1.3].indexOf(t); document.querySelectorAll('[aria-label="Text size"] button')[i].click(); await wait(60);
      if (Settings.textSize !== t || JSON.parse(localStorage.getItem('qcat:settings')).textSize !== t) o.bad.push(t + ' not saved');
      o.sizes[t] = [px('.set-page .srow .lab'), px('.set-page .now')]; o.tabs = px('#set-tabs .tab');
      for (const x of look('scr-settings').out) o.bad.push(t + ' settings: ' + x);
      $('b-set-back').click(); await wait(60);
      let k = look('scr-title'); if (k.out.length || k.scrolls) o.bad.push(t + ' title ' + k.out + k.scrolls);
      $('b-refs').click(); await wait(60); k = look('scr-refs'); if (k.out.length || k.scrolls) o.bad.push(t + ' references ' + k.out + k.scrolls); $('b-refs-back').click();
      UI.openSetup('campaign'); await wait(60); k = look('scr-setup'); if (k.out.length || k.scrolls) o.bad.push(t + ' setup ' + k.out + k.scrolls); $('b-setup-back').click(); await wait(30);
    }
    return o;
  });
  const z = r.sizes, base = touch ? 1.1 : 1;
  ok(name + ': Normal is ' + (touch ? 'a little bigger than on a computer' : 'the size in the stylesheet'), Math.abs(z[1][0] - 15.5 * base) < 0.1, z[1].join(' '));
  ok(name + ': the text follows the setting', z[0.9][0] < z[1][0] && z[1][0] < z[1.15][0] && Math.abs(z[1.3][0] - 15.5 * base * 1.3) < 0.1, Object.entries(z).map(e => e[0] + ':' + e[1][0].toFixed(1)).join(' '));
  if (touch) ok(name + ': the settings tabs are at least 11 px', r.tabs >= 11, r.tabs.toFixed(1));
  ok(name + ': every size fits', !r.bad.length, r.bad.join(' | ')); ok(name + ': no errors', !errs.length, errs.join());
}));
await b.close(); console.log(bad ? 'textsize: ' + bad + ' FAILED' : 'textsize: all passed'); process.exit(bad ? 1 : 0);
