// The References page: every page of papers and of credits fits its window, the pager works, the links are sound, and every sound is credited.
// (2 px over is allowed, as in UI.fitPaper: that much is empty space under the last line)
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import fs from 'node:fs'; import path from 'node:path'; import { fileURLToPath } from 'node:url';
const here = path.dirname(fileURLToPath(import.meta.url)), url = 'file://' + path.join(here, 'harness.html');
const SIZES = { desktop: [1440, 815], laptop: [1280, 640], upright: [428, 768], small: [375, 553], sideways: [926, 428], 'small sideways': [667, 331], tablet: [820, 1180] };
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + (info ? '  ' + info : '')); };
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
await Promise.all(Object.entries(SIZES).map(async ([name, [width, height]]) => {
  const touch = width < 1000, c = await b.newContext({ viewport: { width, height }, hasTouch: touch, isMobile: touch }), p = await c.newPage(), errs = [];
  p.on('pageerror', e => errs.push(e.message));
  await p.goto(url); await p.waitForTimeout(600);
  await p.evaluate(async () => { await document.fonts.ready; QCAT.Screens.refs('scr-title'); }); await p.waitForTimeout(300);
  const turn = async id => { const pages = [];
  for (let i = 0; i < 20; i++) {
    pages.push(await p.evaluate(id => {
      const on = [...document.querySelectorAll('#' + id + '-list .rp-refs.on')], o = on[0], P = document.querySelector('.rp').getBoundingClientRect(), foot = document.querySelector('.rp-foot').getBoundingClientRect();
      const li = [...o.children].map(l => l.getBoundingClientRect()), low = foot.height ? foot.top : P.bottom;
      const hit = li.some((a, i) => li.some((c, j) => j > i && a.left < c.right - 1 && c.left < a.right - 1 && a.top < c.bottom - 1 && c.top < a.bottom - 1));
      return { one: on.length === 1, fits: li.every(r => r.bottom <= low + 2 && r.right <= P.right + 1 && r.left >= P.left), hit, px: parseFloat(getComputedStyle(o).fontSize), topic: document.getElementById(id + '-topic').textContent };
    }, id));
    if (await p.isDisabled('#' + id + '-next')) break;
    await p.click('#' + id + '-next');
  } return pages; };
  const fine = l => l.every(x => x.one && x.fits && !x.hit), wrong = l => l[0].px.toFixed(1) + 'px' + l.filter(x => !x.fits || x.hit).map(x => ' ' + x.topic).join();
  const pages = await turn('rp');
  ok(name + ': ' + pages.length + ' pages fit, nothing overlaps', pages.length === 8 && fine(pages), wrong(pages));
  ok(name + ': no scrolling, no errors', !errs.length && await p.evaluate(() => { const r = document.querySelector('.rp'); return r.scrollHeight <= r.clientHeight + 1; }), errs.join());
  if (name === 'desktop') {
    const at = () => p.textContent('#rp-page');
    await p.keyboard.press('ArrowLeft'); ok('left arrow key turns back', await at() === '7 of 8');
    await p.keyboard.press('ArrowRight'); ok('right arrow key turns on', await at() === '8 of 8');
    const links = await p.$$eval('#rp-list a', a => a.map(x => [x.href, x.target, x.rel]));
    ok('64 papers, each with its own https link in a new tab', links.length === 64 && new Set(links.map(l => l[0])).size === 64 && links.every(l => l[0].startsWith('https://') && l[1] === '_blank' && l[2] === 'noopener'), links.length + '');
    await p.evaluate(() => QCAT.Screens.refs('scr-title')); ok('opens on the first page again', await at() === '1 of 8');
  }
  if (name === 'upright') {
    await p.click('#rt-hist'); ok('history tab hides the papers', await p.isHidden('.rp-body') && await p.isVisible('#rp-hist'));
    await p.click('#rt-refs'); ok('references tab brings them back', await p.isVisible('#rp-list .on') && await p.isHidden('#rp-hist'));
  }
  // the credits
  await p.click('#rt-cred'); const cr = await turn('rc');
  ok(name + ': ' + cr.length + ' pages of credits fit, nothing overlaps', cr.length > 1 && fine(cr), wrong(cr));
  ok(name + ': credits replace the history' + (touch ? ' and the papers' : ', the papers stay'), await p.isHidden('#rp-hist') && await p.isVisible('#rp-list') === !touch && !errs.length && await p.evaluate(() => { const r = document.querySelector('.rp'); return r.scrollHeight <= r.clientHeight + 1; }));
  if (name === 'desktop') {
    const both = () => p.evaluate(() => document.getElementById('rp-page').textContent + ', ' + document.getElementById('rc-page').textContent), was = await both();
    await p.keyboard.press('ArrowLeft'); const now = await both(); ok('the arrow keys turn only the credits', now.split(', ')[0] === was.split(', ')[0] && now !== was, was + ' > ' + now);
    // every recording in sounds/ is named with its author and licence
    const rows = fs.readFileSync(path.join(here, '../sounds/README.md'), 'utf8').split('\n').filter(l => l.startsWith('| `')).map(l => /\]\((\S+?\/people\/([^/]+)\/\S+?)\).*\]\((\S+?)\) \|$/.exec(l));
    const shown = await p.$$eval('#rc-list li', l => l.map(x => [x.textContent, [...x.querySelectorAll('a')].map(a => a.href)]));
    ok('every sound is credited with a link and a licence', rows.length > 6 && rows.every(m => m && shown.some(([t, a]) => t.includes(' by ' + m[2]) && a[0] === m[1] && a[1] === m[3])), rows.length + '');
  }
}));
await b.close(); console.log(bad ? bad + ' failed' : 'all passed'); process.exit(bad ? 1 : 0);
