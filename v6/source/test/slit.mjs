// The Double Slit's barrier: shots are stopped by it, and reach the gun only through the slits. Maxwell's wall stops them too.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path';
const root = path.dirname(new URL(import.meta.url).pathname);
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const page = await browser.newPage({ viewport: { width: 640, height: 400 } });
const errs = []; page.on('pageerror', e => errs.push(e.message)); page.on('console', m => { if (m.type() === 'error') errs.push(m.text().slice(0, 200)); });
await page.goto('file://' + path.join(root, 'harness.html')); await page.waitForTimeout(700);
const r = await page.evaluate(() => {
  const Q = QCAT, G = Q.Game, P = Q.Player, D = Q.BOSS_DEFS.slit, B = Q.PB, out = {}; G.noRender = true; Q.debug.start(0, 'lab'); Q.debug.god();
  const frame = () => { P.x = 60; P.y = 1390; P.fireCd = 9; Q.EB.n = 0; G.frame(1 / 60); };
  for (const [name, phase, flag] of [['two slits', 1, 0], ['three slits', 2, 0], ['last phase', 3, 0], ['piercing shots', 1, 2], ['waves', 1, 0]]) {
    Q.debug.boss('slit'); const b = G.boss; b.phase = phase; for (let i = 0; i < 150; i++) frame();
    Q.Anom.set(name === 'waves' ? ['duality'] : []);
    const o = out[name] = { solid: 0, through: 0, slit: 0, hurt: 0 };
    for (let n = 0; n < 60; n++) for (const lean of [-500, 0, 500]) { // from one side to the other, straight up and slanted
      B.n = 0; b.hp = 1e6; G.enemies = G.enemies.filter(e => e.boss); const x = 250 + n * 29, S = D.slits(b), d = Math.min(...S.map(s => Math.abs(s - x))), open = d < 28; if (!open && d < 60) continue;
      const y0 = b.by + 60; Q.Bullets.firePlayer(x - lean / 1080 * 60, y0, lean, -1080, 1, 0); B.flag[0] |= flag; const dmg = G.stats.bossDmg; let over = false; const single = b.single;
      for (let f = 0; f < 16; f++) { frame(); for (let i = 0; i < B.n; i++) if (B.life[i] > 0 && B.y[i] < b.by - 1 && B.vy[i] < 0 && Math.abs(Math.hypot(B.vx[i], B.vy[i]) - Math.hypot(lean, 1080)) < 2) over = true; }
      if (b.single !== single) continue; // the slits changed while it was in the air
      if (open) { o.slit++; if (G.stats.bossDmg > dmg) o.hurt++; } else { o.solid++; if (over || G.stats.bossDmg > dmg) o.through++; }
    }
  }
  // automatic aim leads the moving slits
  Q.Anom.set([]); Q.debug.boss('slit'); const b = G.boss; let hits = 0; for (let i = 0; i < 60; i++) frame();
  for (let n = 0; n < 40; n++) { for (let i = 0; i < 20; i++) frame(); B.n = 0; b.hp = 1e6; const x = Math.max(60, Math.min(2140, b.cx - 600 + n * 30)), y = 1000, p = D.aimPoint(b, x, y), a = Math.atan2(p.y - y, p.x - x); Q.Bullets.firePlayer(x, y, Math.cos(a) * 1180, Math.sin(a) * 1180, 1, 0); for (let f = 0; f < 70; f++) frame(); if (b.hp < 1e6) hits++; }
  out.auto = { shots: 40, hits };
  return out;
});
let bad = 0; const check = (name, ok, v) => { if (!ok) bad++; console.log((ok ? 'ok   ' : 'FAIL ') + name, JSON.stringify(v)); };
for (const [k, v] of Object.entries(r)) if (k !== 'auto') check(k + ': the wall stops every shot, the slits none', v.solid > 40 && v.through === 0 && v.slit > 0 && v.hurt === v.slit, v);
check('automatic aim gets its shots through', r.auto.hits >= 32, r.auto);
console.log(bad ? bad + ' FAILED' : 'ALL PASSED'); console.log('ERRORS:', errs.length ? errs.join('\n') : 'none');
await browser.close(); process.exit(bad || errs.length ? 1 : 0);
