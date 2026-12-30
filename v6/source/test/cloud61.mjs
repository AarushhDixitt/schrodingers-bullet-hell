// The round of 29 December: a HUD layout for each way of holding the screen, grants that are settled when a run starts, fewer
// cosmic rays, and black holes drawn by the shader (or whole without it).
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path';
const root = path.dirname(new URL(import.meta.url).pathname), url = 'file://' + path.join(root, process.argv[2] || 'harness.html');
let bad = 0; const check = (name, ok, v) => { if (!ok) bad++; console.log((ok ? 'ok   ' : 'FAIL ') + name, ok ? '' : JSON.stringify(v)); };
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const open = async (o, init) => { const c = await browser.newContext(o), p = await c.newPage(); p.errs = []; p.on('pageerror', e => p.errs.push(e.message)); p.on('console', m => { if (m.type() === 'error') p.errs.push(m.text().slice(0, 200)); }); if (init) await p.addInitScript(init); await p.goto(url); await p.waitForTimeout(700); return p; };
const up = { width: 428, height: 926 }, side = { width: 926, height: 428 };

// ---- one layout upright, another sideways
{
  const p = await open({ viewport: up, hasTouch: true, isMobile: true, deviceScaleFactor: 3 });
  const S = () => p.evaluate(() => { const s = JSON.parse(localStorage.getItem('qcat:settings')); return { live: [s.hudPos, s.hudPsi, s.btnPos], L: s.layouts }; });
  await p.evaluate(() => { QCAT.Input.touchMode = true; QCAT.TouchLayout.open(); }); await p.waitForTimeout(300);
  const boxes = () => p.evaluate(() => { const T = QCAT.TouchLayout; return ['hudPsi', 'hudFeed'].map(k => { const a = T.proxies[k].getBoundingClientRect(), b = QCAT.HUDBOX[k]; return b ? Math.max(Math.abs(a.x + 6 - b.x), Math.abs(a.width - 12 - b.w)) : null; }); });
  check('the boxes lie on the parts on a sharp phone screen', (await boxes()).every(v => v !== null && v < 4), await boxes());
  const drag = async (k, dx, dy) => { const r = await p.evaluate(k => { const q = (QCAT.TouchLayout.proxies[k] || document.getElementById(k)).getBoundingClientRect(); return [q.x + q.width / 2, q.y + q.height / 2]; }, k); await p.mouse.move(...r); await p.mouse.down(); await p.mouse.move(r[0] + dx, r[1] + dy, { steps: 4 }); await p.mouse.up(); await p.waitForTimeout(120); };
  await drag('hudPsi', 60, -200); await drag('t-split', -40, -150); await p.evaluate(() => { QCAT.TouchLayout.setSize('hudPsi', 1.3); QCAT.TouchLayout.up({ pointerId: 1 }); QCAT.saveSettings(); });
  const a = await S();
  check('upright: moved and saved', a.L && a.L.portrait.hudPos.hudPsi[1] < -0.1 && a.L.portrait.hudPsi === 1.3 && a.L.portrait.btnPos && !a.L.landscape.hudPos && a.L.landscape.hudPsi === 1, a);
  await p.setViewportSize(side); await p.waitForTimeout(400); const b = await S();
  check('turned: sideways is still untouched', !b.live[0] && b.live[1] === 1 && !b.live[2], b.live);
  await drag('hudPsi', 200, -30); const c = await S();
  check('sideways: moved by itself', c.L.landscape.hudPos.hudPsi[0] > 0.1 && c.L.portrait.hudPos.hudPsi[1] === a.L.portrait.hudPos.hudPsi[1], c.L);
  await p.evaluate(() => QCAT.TouchLayout.close()); await p.reload(); await p.waitForTimeout(700); const d = await S();
  check('after a restart sideways', JSON.stringify(d.live[0]) === JSON.stringify(c.L.landscape.hudPos), d.live);
  await p.setViewportSize(up); await p.waitForTimeout(400); const e = await S();
  check('turned back: the upright one returns', JSON.stringify(e.live) === JSON.stringify([a.L.portrait.hudPos, 1.3, a.L.portrait.btnPos]), [e.live, a.L.portrait]);
  check('no errors', !p.errs.length, p.errs); await p.context().close();
}
{ // a layout from before counts for both
  const p = await open({ viewport: side }, () => { if (!localStorage.getItem('qcat:settings')) localStorage.setItem('qcat:settings', JSON.stringify({ sv: 52, hudPos: { hudPsi: [0.2, -0.1] }, hudFeed: 1.4, alpha: { hudPsi: 0.5 } })); });
  const L = await p.evaluate(() => JSON.parse(localStorage.getItem('qcat:settings')).layouts);
  check('an old layout counts for both', L && [L.portrait, L.landscape].every(o => o.hudPos.hudPsi[0] === 0.2 && o.hudFeed === 1.4 && o.alpha.hudPsi === 0.5), L); await p.context().close();
}
// ---- grants
{
  const p = await open({ viewport: { width: 1000, height: 640 } });
  const r = await p.evaluate(() => {
    const { Save, Mods, Game: G, debug, RunSave } = QCAT, o = {}; G.noRender = true;
    for (const u of QCAT.UPGRADES) Save.d.upg[u.id] = u.max; const now = () => [Mods.funded, +Mods.fire.toFixed(2), +Mods.dmg.toFixed(2), +Mods.drain.toFixed(2), Mods.immortal, G.lives];
    Save.d.useUpg = true; debug.start(1, 'arcade', { variant: 'campaign', diff: 'undergrad' }); o.on = now();
    Save.d.useUpg = false; Mods.compute(); o.kept = now(); G.toTitle && G.toTitle();
    debug.start(1, 'arcade', { variant: 'campaign', diff: 'undergrad' }); o.off = now(); Save.d.useUpg = true; Mods.compute(); o.offKept = now();
    // a run that waits to be continued: the switch is locked, and a refund doesn't reach into it
    debug.start(1, 'arcade', { variant: 'campaign', diff: 'undergrad' }); const lv = now(); for (let i = 0; i < 600 && !RunSave.sn; i++) G.frame(1 / 60);
    const box = document.getElementById('use-upg2'), t = document.getElementById('use-upg2-t'), look = () => { document.getElementById('b-grants').click(); return [box.disabled, t.textContent]; };
    QCAT.UI.toTitle(); const sn = RunSave.load(); o.waits = !!RunSave.load(); o.held = look(); box.click(); o.still = Save.d.useUpg; Save.d.upg = {}; if (sn) { QCAT.UI.continueRun(); o.back = [lv.slice(0, 5), now().slice(0, 5)]; }
    QCAT.UI.toTitle(); RunSave.clear(); o.free = look();
    return o;
  });
  check('on: grants count', r.on[0] && r.on[1] > 1 && r.on[2] > 1 && r.on[3] < 1 && r.on[4] > 0, r.on);
  check('off: nothing counts, not one of them', !r.off[0] && r.off[1] === 1 && r.off[2] === 1 && r.off[3] === 1 && !r.off[4] && r.off[5] < r.on[5], r.off);
  check('locked while a run waits', r.waits && r.held[0] && /locked/.test(r.held[1]) && r.still === true && !r.free[0] && r.free[1] === 'Use grants in runs', r); check('a refund leaves the saved run alone', r.back && JSON.stringify(r.back[0]) === JSON.stringify(r.back[1]), r.back);
  check('the switch only changes the next run', JSON.stringify(r.kept) === JSON.stringify(r.on) && JSON.stringify(r.offKept) === JSON.stringify(r.off), [r.kept, r.offKept]);
  check('no errors', !p.errs.length, p.errs); await p.context().close();
}
// ---- 256 cats: the cube they stand on must not turn inside out (it left cats without a place, and then the whole arena)
{
  const p = await open({ viewport: { width: 1000, height: 640 } });
  const r = await p.evaluate(() => { const { Game: G, Player: P, debug, Grid } = QCAT; G.noRender = true; debug.start(1, 'lab', {}); debug.god(true); let lost = 0, most = 0; for (let i = 0; i < 2400; i++) { P.coh = 100; P.splitCd = 0; P.boost = 99; P.boostQ = 4; if (P.nq < 8) P.split(); G.frame(1 / 60); most = Math.max(most, P.branches.length); if (P.branches.some(b => !isFinite(b.px + b.ox + b.oy))) lost++; } return { lost, most, grid: Grid.x.every(isFinite) }; });
  check('256 cats keep their places for 40 s', !r.lost && r.most === 256 && r.grid, r); check('no errors', !p.errs.length, p.errs); await p.context().close();
}
// ---- the Laboratory's cheats: each does what it says, lasts through a death there, and none leaves the room
{
  const p = await open({ viewport: { width: 1000, height: 640 } });
  const r = await p.evaluate(() => {
    const { Game: G, Player: P, UI, debug, EB } = QCAT, o = {}, B = Object.fromEntries([...document.querySelectorAll('#lab-cheats .chip')].map(b => [b.textContent, b])), lit = () => Object.keys(B).filter(k => B[k].getAttribute('aria-pressed') === 'true'), run = n => { for (let i = 0; i < n; i++) G.frame(1 / 60); };
    G.noRender = true; debug.start(1, 'lab', {}); G.enemies.length = 0; o.names = Object.keys(B);
    o.cats = ['32', '64', '256', '128'].map(n => { B[n + ' cats'].click(); return [P.n, lit().join()].join(':'); }); B['128 cats'].click(); o.back = [P.n, P.maxQ(), lit().length];
    B['32 cats'].click(); for (const k of ['Untouchable', 'Absolute zero', 'Piercing shots', 'Double fire', 'Slow enemies', 'Bullet time']) B[k].click(); run(5);
    P.invuln = 0; const n0 = P.n; o.safe = !P.hit([P.branches[0]], 'test') && P.n === n0; B['Untouchable'].click(); P.invuln = 0; P.folding = 0; o.hurt = P.hit([P.branches[0]], 'test'); B['Untouchable'].click();
    B['Every power-up'].click(); o.kinds = new Set(G.pickups.map(x => x.kind)).size; for (const x of G.pickups.slice()) G.collect(x); o.afterPicks = lit().length;
    G.pickups.length = 0; P.toCats(8); o.drain = (P.fridge = 0, P.coherence(0), P.drain); P.toCats(5); P.fridge = 1e9; P.die('test', P.x, P.y); run(400); o.afterDeath = [P.dead, lit().length, P.maxQ()]; UI.syncLab(); o.lit = lit().length;
    debug.start(1, 'arcade', { diff: 'graduate' }); o.gone = [!!G.god, G.debugSpeed, P.boost, P.kick, P.echo, P.fridge, P.pierce].join();
    debug.start(1, 'lab', {}); o.fresh = lit().length; return o;
  });
  check('eleven cheats', r.names.length === 11, r.names); check('cats at once, only one lit', r.cats.join() === '32:32 cats,64:64 cats,256:256 cats,128:128 cats', r.cats);
  check('pressed again: 16 at most', r.back[0] === 16 && r.back[1] === 4 && r.back[2] === 0, r.back); check('untouchable, and touchable again', r.safe && r.hurt, r);
  check('every power-up, and none of them ends a cheat', r.kinds === 7 && r.afterPicks === 7, r); check('they last through a death', !r.afterDeath[0] && r.lit === 7 && r.afterDeath[2] === 5, r);
  check('256 given cats drain like 16', r.drain > 15 && r.drain < 30, r.drain); check('none of them reaches a real run', r.gone === 'false,1,0,0,0,0,0' && r.fresh === 0, [r.gone, r.fresh]); check('no errors', !p.errs.length, p.errs); await p.context().close();
}
// ---- what the Programme's Grant office sells, and who died
{
  const p = await open({ viewport: { width: 1000, height: 640 } });
  const r = await p.evaluate(() => {
    const { Game: G, Player: P, Programme: R, Mods, debug } = QCAT, o = {}; G.noRender = true; debug.start(1, 'arcade', { variant: 'programme', diff: 'graduate' });
    const card = n => [...document.querySelectorAll('#room-cards .pcard')].find(b => b.querySelector('h4').textContent === n), see = n => [card(n).disabled, card(n).querySelector('small').textContent];
    document.querySelector('#scr-choice .pcard').click(); // a Research run asks for a specialisation first
    Mods.school = 'cph'; R.fund = 900; R.shop(); o.before = ['Dilution fridge', 'Ĥ⁺ voucher', 'Quantum insurance'].map(see); card('Dilution fridge').click(); card('Ĥ⁺ voucher').click(); o.paid = 900 - R.fund; card('Dilution fridge').click(); o.after = [see('Dilution fridge'), see('Ĥ⁺ voucher')]; o.paid2 = 900 - R.fund;
    Mods.school = 'sd'; R.shop(); o.sd = see('Quantum insurance'); Mods.school = null; R.closeRoom();
    debug.start(1, 'arcade', { variant: 'campaign', diff: 'graduate' }); let same = 0; const T = [];
    for (let k = 0; k < 6; k++) { debug.start(1, 'lab', {}); P.splitCd = 0; P.split(); P.splitCd = 0; P.split(); for (const b of P.branches) b.grace = 0; P.invuln = 0; const hit = P.branches.slice(1); P.fate = [0]; P.measureHit(hit, 'bullet'); const who = hit[0].name; T.push([P.dead, QCAT.Feed.L.some(i => JSON.stringify(i).includes(who + ' died')), QCAT.UI.obituary().startsWith(who + ' (timeline')]); }
    o.T = T; return o;
  });
  check('nothing is sold twice', r.before.every(b => !b[0]) && r.paid === 100 && r.paid2 === 100 && r.after.every(a => a[0] && a[1] === 'Booked'), r); check('no insurance with Superdeterminism', r.sd[0], r.sd);
  check('the feed and the final report name the cat that was hit', r.T.every(t => t[0] && t[1] && t[2]), r.T); check('no errors', !p.errs.length, p.errs); await p.context().close();
}
// ---- cosmic rays, and the hole in both ways of drawing it
{
  const p = await open({ viewport: { width: 1000, height: 640 } });
  const r = await p.evaluate(() => {
    const { Game: G, Holes, Events, Settings, Player: P, debug, R, Grid } = QCAT, o = {}; G.noRender = true;
    let n = 0; for (let k = 0; k < 12; k++) { debug.start(1, 'lab', {}); debug.god(true); G.enemies.length = 0; Events.start('rays'); const v = Events.list[0]; const push = v.warn.push.bind(v.warn); v.warn.push = (...a) => { n += a.length; return push(...a); }; for (let i = 0; i < 660; i++) G.frame(1 / 60); }
    o.rays = n / 12;
    debug.start(1, 'lab', {}); Holes.clear(); const h = Holes.add(P.x + 200, P.y, 400, { arrive: 0 }); h.born = 1; G.noRender = false; G.render(); o.shaded = h.shaded; Settings.bend = 'off'; G.render(); o.flat = !h.shaded; Settings.bend = 'all';
    for (let i = 0; i < 12; i++) Holes.add(P.x + i * 30, P.y + 200, 20, { arrive: 0 }).born = 1; G.render(); o.many = Holes.list.filter(h => h.shaded).length; G.noRender = true;
    // the sheet: deepest at the horizon, flat at the rim, never folding over itself
    const rs = 40, rim = 26 * rs, at = d => { Grid.bend(1100, 700 - 0.001, [[1100 - d, 700, rs, rs, rim, 1]]); return Grid.bx - (1100 - d); }; let last = -1, folds = 0; for (let d = rs; d < rim + 50; d += 4) { const x = at(d); if (x <= last) folds++; last = x; }
    o.sheet = [folds, Math.round(at(rim + 1) - rim - 1), at(3 * rs) / (3 * rs)];
    // the grid goes on past the border: a blast there moves it on both sides, lines pulled in from outside still cover the view, tunnelling repeats it
    Grid.reset(); Grid.impulse(2200, 700, 900, 400); for (let i = 0; i < 6; i++) Grid.update(1 / 60); const pe = (i, j) => { Grid.node(i, j); return Grid.pe; }; o.past = [pe(42, 14) > 1, pe(46, 14) > 1, pe(500, 14) === 0]; Grid.reset();
    const v = { x0: 1000, y0: 650, x1: 2290, y1: 1490 }, ws = [[2150, 1350, 57, 57, 26 * 57, 1], [1200, 700, 40, 40, 26 * 40, 1]], b = Grid.reach(v, ws); let gap = 0;
    for (let y = b.y0; y <= b.y1; y += 10) { Grid.bend(b.x0, y, ws); gap = Math.max(gap, Grid.bx - v.x0); Grid.bend(b.x1, y, ws); gap = Math.max(gap, v.x1 - Grid.bx); }
    for (let x = b.x0; x <= b.x1; x += 10) { Grid.bend(x, b.y0, ws); gap = Math.max(gap, Grid.by - v.y0); Grid.bend(x, b.y1, ws); gap = Math.max(gap, v.y1 - Grid.by); }
    o.gap = gap;
    QCAT.Anom.set(['tunnel']); Grid.impulse(2190, 700, 900, 400); for (let i = 0; i < 6; i++) Grid.update(1 / 60); Grid.node(0, 14); const s0 = [Grid.px, Grid.py]; Grid.node(44, 14); o.seam = [Math.abs(Grid.px - 2200 - s0[0]), Math.abs(Grid.py - s0[1]), Grid.pe > 1]; QCAT.Anom.clear();
    return o;
  });
  check('about half as many rays (22 before)', r.rays > 8 && r.rays < 14.5, r.rays);
  check('the shader draws the hole, and without it the flat one', r.shaded && r.flat, r); check('no more than six in the shader', r.many === 6, r.many);
  check('the grid carries on past the border', r.past.every(Boolean), r.past); check('no bare strip at the edge of the view', r.gap <= 0, r.gap); check('tunnelling: the grid meets itself at the seam', r.seam[0] < 1 && r.seam[1] < 1 && r.seam[2], r.seam);
  check('the grid never folds over and is flat at the rim', r.sheet[0] === 0 && r.sheet[1] === 0 && r.sheet[2] < 0.9, r.sheet);
  check('no errors', !p.errs.length, p.errs);
}
await browser.close(); console.log(bad ? bad + ' failed' : 'all passed'); process.exit(bad ? 1 : 0);
