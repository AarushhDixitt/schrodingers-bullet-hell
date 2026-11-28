// the daily experiment: two runs of the same day with different play get the same waves, laws, power-ups (by order) and rolls
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path';
const root = path.dirname(new URL(import.meta.url).pathname);
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const errors = [];
async function run(day, seedBot) {
  const page = await browser.newPage({ viewport: { width: 1280, height: 800 } });
  page.on('pageerror', e => errors.push(e.message));
  await page.addInitScript(() => { window.__QCAT_PRESERVE = true; try { localStorage.setItem('qcat:quality', '"low"'); } catch (e) {} });
  await page.goto('file://' + path.join(root, 'harness.html')); await page.waitForTimeout(800);
  const r = await page.evaluate(([day, seedBot]) => {
    const Q = QCAT, log = { waves: [], powers: [], rolls: [], events: [] };
    const sp = Q.Game.spawnPickup.bind(Q.Game); Q.Game.spawnPickup = (k, x, y) => { if (k !== 'cool') log.powers.push(k); return sp(k, x, y); };
    const ev = Q.Events.start.bind(Q.Events); Q.Events.start = id => { log.events.push(Q.Game.wave + ':' + id); return ev(id); };
    const mr = Q.Seeded.r.bind(Q.Seeded); Q.Seeded.r = n => { const v = mr(n); if (n === 'meas' && log.rolls.length < 40) log.rolls.push(v.toFixed(4)); return v; };
    const ds = Q.Director.start.bind(Q.Director); Q.Director.start = n => { const r = ds(n); const d = Q.Director.def; log.waves.push(d.n + ':' + (d.boss || '') + '/' + d.anom.join('+')); return r; };
    Q.debug.start(1, 'arcade', { daily: day }); Q.debug.bot(true); Q.debug.god(true);
    // play differently: the second run moves the bot's random choices
    if (seedBot) for (let i = 0; i < 1000; i++) Math.random();
    for (let k = 0; k < 14; k++) Q.debug.ff(20, false);
    return { ...log, variant: Q.Game.variant, diff: Q.Game.diffId, daily: Q.Game.daily, wave: Q.Game.wave, kills: Q.Game.stats.kills };
  }, [day, seedBot]);
  await page.close(); return r;
}
const a = await run('2026-11-28', 0), b = await run('2026-11-28', 1), c = await run('2026-11-29', 0);
const n = Math.min(a.waves.length, b.waves.length), np = Math.min(a.powers.length, b.powers.length), nr = Math.min(a.rolls.length, b.rolls.length);
const same = (x, y, k) => JSON.stringify(x.slice(0, k)) === JSON.stringify(y.slice(0, k));
console.log('run A', a.variant, a.diff, a.daily, 'wave', a.wave, 'kills', a.kills); console.log('run B wave', b.wave, 'kills', b.kills);
console.log('waves A', a.waves.join(' ')); console.log('waves B', b.waves.join(' ')); console.log('waves other day', c.waves.join(' '));
console.log('powers A', a.powers.join('')); console.log('powers B', b.powers.join(''));
console.log('rolls A', a.rolls.join(' ')); console.log('rolls B', b.rolls.join(' '));
console.log('events A', a.events.join(' ')); console.log('events B', b.events.join(' '));
const ok = [['same waves', same(a.waves, b.waves, n) && n >= 4], ['same power-ups in order', same(a.powers, b.powers, np) && np >= 2], ['same measurement rolls', same(a.rolls, b.rolls, nr) && nr >= 1], ['different day differs', !same(a.waves, c.waves, Math.min(n, c.waves.length))], ['settings: endless/graduate', a.variant === 'endless' && a.diff === 'graduate']];
for (const [k, v] of ok) console.log((v ? 'ok   ' : 'FAIL ') + k);
console.log('ERRORS:', errors.length ? errors.slice(0, 10).join('\n') : 'none');
await browser.close();
