// medals: what pays, that each reason pays once, that old saves are paid for what they prove, and that the cabinet can be bought
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path';
const root = path.dirname(new URL(import.meta.url).pathname);
const browser = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
const page = await (await browser.newContext({ viewport: { width: 1280, height: 720 } })).newPage();
const errors = []; page.on('pageerror', e => errors.push(e.message + ' ' + (e.stack || '').split('\n')[1]));
await page.goto('file://' + path.join(root, 'harness.html')); await page.waitForTimeout(800);
const ev = (f, a) => page.evaluate(f, a), fails = [], check = (k, ok, v) => { console.log(((ok ? 'ok   ' : 'FAIL ') + k).padEnd(48), JSON.stringify(v)); if (!ok) fails.push(k); };

// someone good, not perfect: Undergrad to Postdoc finished, five bosses on Reviewer 2, nothing on Nobel Committee, and none of the hardest publications
let r = await ev(() => {
  const Q = QCAT, B = Object.keys(Q.BOSS_DEFS), D = ['highschool', 'undergrad', 'graduate', 'postdoc', 'reviewer2'], keys = [];
  const some = (n, f) => B.slice(0, n).map(f);
  [[1, 10], [2, 10], [3, 10], [4, 5]].forEach(([k, n]) => keys.push(...some(n, b => 'boss:' + b + ':' + D[k])));
  [[1, 6], [2, 5], [3, 3], [4, 1]].forEach(([k, n]) => keys.push(...some(n, b => 'flawless:' + b + ':' + D[k])));
  keys.push('clear:undergrad', 'clear:graduate', 'clear:postdoc', 'rush:graduate', 'rush:postdoc');
  for (const [d, n] of [['graduate', 3], ['postdoc', 2], ['reviewer2', 1]]) for (let i = 1; i <= n; i++) keys.push('endless:' + d + ':' + i * 10);
  for (const [d, n] of [['graduate', 3], ['postdoc', 3], ['reviewer2', 1]]) for (let i = 1; i <= n; i++) keys.push(i === 3 ? 'programme:' + d : 'cycle:' + d + ':' + i);
  const hard = ['hepteract', 'octeract', 'reviewer', 'laureate', 'endless40', 's_qb', 's_sd', 's_pw', 'tenured', 'notesall', 'astro',
    'allrev', 'allnobel', 'cleanall', 'streak3', 'fold64', 'cleanexp', 'nolife', 'unfunded', 'endless50', 'rushlife', 'lawless', 'price3', 'graze300'];
  keys.push(...Q.ACH.filter(a => !a.id.startsWith('b_') && !hard.includes(a.id)).map(a => 'ach:' + a.id));
  for (let i = 0; i < 10; i++) keys.push('pb:campaign:graduate:' + i); // new best scores, a few in each mode
  const by = {}; for (const k of keys) { const w = k.split(':')[0]; by[w] = (by[w] || 0) + Q.Medals.worth(k); }
  const price = T => Object.values(T).reduce((n, v) => n + (v.cost || 0), 0);
  return { earns: Object.values(by).reduce((a, b) => a + b, 0), costs: [Q.CAT_SKINS, Q.TRAILS, Q.PALETTES, Q.CURSORS].reduce((n, T) => n + price(T), 0), by };
});
check('a good player can buy the whole cabinet', r.earns >= r.costs, r);
r = await ev(() => { const M = QCAT.Medals, big = Object.values(M.PAY).flat(), a = QCAT.ACH.map(a => M.worth('ach:' + a.id)); return { most: Math.max(...big), boss: M.PAY.boss, campaign: M.PAY.clear, pubs: [Math.min(...a), Math.max(...a)], n: a.length, ids: new Set(QCAT.ACH.map(a => a.id)).size }; });
check('no single thing pays much', r.most <= 7 && Math.max(...r.boss) <= 4 && r.pubs[1] <= 4 && r.n === r.ids, r);

// won in a run: each pays once, on each difficulty
r = await ev(() => {
  const Q = QCAT, G = Q.Game, S = () => Q.Save.d, got = f => { const n = S().medals; f(); return S().medals - n; }, out = {}; Q.Save.reset();
  const run = (variant, diff, o = {}) => { Q.debug.start(1, 'arcade', { variant, diff, ...o }); if (G.variant !== variant || G.diffId !== diff) throw Error('wrong run ' + G.variant + ' ' + G.diffId); };
  const clear = n => { Q.Director.def.n = n; Q.Director.def.boss = null; G.waveSplits = 1; Q.Director.clear(); };
  for (const a of Q.ACH) if (!a.id.startsWith('b_')) S().ach[a.id] = 1; // only what is being measured
  const beat = (hits = 1) => { G.spawnBoss('die', 0); G.bossHits = hits; G.bossDeath(G.boss); };
  run('campaign', 'graduate'); out.boss = [got(beat), got(beat)]; out.clean = [got(() => beat(0)), got(() => beat(0))]; out.papers = ['b_die', 'b_die_2', 'b_die_3', 'b_die_4'].map(k => !!S().ach[k]); out.run = G.stats.medals;
  run('campaign', 'postdoc'); out.harder = got(beat);
  run('endless', 'graduate'); out.endless = [9, 10, 10, 15, 20, 30, 50, 60, 70].map(n => got(() => clear(n)));
  run('endless', 'nobel'); out.nobel = [10, 20].map(n => got(() => clear(n)));
  run('endless', 'graduate', { daily: Q.Daily.today() }); out.daily = [got(() => clear(5)), got(() => clear(10)), got(() => clear(40)), got(() => clear(40))]; // wave 40 was still open on Graduate
  run('rush', 'postdoc'); out.rush = [0, 1].map(() => got(() => { Q.Director.def.n = 10; Q.Director.afterBoss(); }));
  run('programme', 'graduate'); Q.Mods.on = false; Q.Director.def = { n: 7, boss: 'die' }; const cycle = n => got(() => { Q.Programme.act = n; Q.Programme.published = n > 3; Q.Programme.afterBoss(); }); out.cycles = [1, 2, 3, 4, 5, 5].map(cycle);
  run('campaign', 'reviewer2'); out.clear = got(() => G.victory());
  run('campaign', 'graduate'); G.waveSplits = 0; delete S().ach.classical; out.ach = got(() => G.onWaveClear({ n: 3 }));
  Q.debug.bot(true); run('endless', 'postdoc'); out.bot = got(() => clear(10)); Q.debug.bot(false);
  return out;
});
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
check('a boss pays, once on each difficulty', same(r.boss, [2, 0]) && same(r.papers, [true, true, true, false]) && r.harder === 2, [r.boss, r.harder]);
check('an untouched boss pays, once', same(r.clean, [2, 0]) && r.run === 4, [r.clean, r.run]);
check('every tenth Endless wave pays', same(r.endless, [0, 1, 0, 0, 1, 1, 1, 1, 1]) && same(r.nobel, [4, 4]), [r.endless, r.nobel]);
check('the daily pays nothing but Endless firsts', same(r.daily, [0, 0, 1, 0]), r.daily);
check('Boss rush pays when all ten are beaten', same(r.rush, [4, 0]), r.rush);
check('every grant cycle pays', same(r.cycles, [1, 1, 2, 1, 1, 0]), r.cycles);
check('the campaign and a publication pay', r.clear === 6 && r.ach === 1, [r.clear, r.ach]);
check('the autopilot earns nothing', r.bot === 0, r.bot);

// a save from version 5: paid for what it proves, once, and version 5 can go on using it
r = await ev(() => {
  const Q = QCAT, S = Q.Save; S.reset(); const d = S.d, now = Date.now();
  Object.assign(d, { medals: 3, ach: { first: now, b_die: now, b_die_2: now, gone: now }, cleared: { undergrad: true } }); d.life.medalsEarned = 3;
  d.medalKeys = { 'flawless:die:undergrad': now, 'clear:undergrad': now, 'pb:campaign:undergrad:9': now };
  d.rec = { 'endless:graduate': { score: 9, wave: 21, runs: 1, clears: 0 }, 'daily:graduate': { score: 9, wave: 11, runs: 1, clears: 0 }, 'endless:postdoc': { score: 9, wave: 10, runs: 1, clears: 0 }, 'rush:graduate': { score: 1, wave: 11, runs: 1, clears: 0 }, 'programme:graduate': { score: 1, wave: 20, runs: 1, clears: 1 } };
  S.write(); S.load(); const paid = S.d.medals - 3, owed = S.owed; S.write(); S.load(); const again = S.owed;
  S.d.medalKeys['flawless:bell:nobel'] = now; S.d.medals++; S.write(); S.load(); const later = S.owed; // won in version 5 afterwards
  S.d.rec['endless:nobel'] = { score: 1, wave: 1e12, runs: 1, clears: 0 }; S.write(); const t = performance.now(); S.load(); const ms = performance.now() - t;
  return { paid, owed, again, later, ms: Math.round(ms), left: S.d.medalKeys['clear:undergrad'] === now, code: S.decode(S.exportCode()).d.medals === S.d.medals };
});
// first 1, boss 1 (Undergrad, the hardest its papers show), untouched 1 - 1, campaign 3 - 1, waves 10 and 20 1 + 1, rush 3, cycles 1 + 1 + 2
check('an old save is paid for what it proves, once', r.paid === 13 && r.owed === 13 && r.again === 0 && r.left && r.code, r);
check('a win in version 5 is topped up', r.later === 7, r.later); check('a silly record does not hang the game', r.ms < 200, r.ms);

// the looks used to cost more: whoever paid that gets the difference back, once, and nobody loses medals
r = await ev(() => {
  const Q = QCAT, S = Q.Save; S.reset(); Object.assign(S.d, { medals: 1 }); S.d.life.medalsEarned = 13; S.d.cos.own = { 'skin:tux': true, 'skin:gone': true }; const cost = Q.CAT_SKINS.tux.cost; S.write(); S.load(); const one = [S.d.medals, S.owed]; S.write(); S.load(); const two = [S.d.medals, S.owed];
  S.d.medals = 500; S.write(); S.load(); return { cost, one, two, rich: S.d.medals };
});
check('looks bought at the old price', r.cost > 0 && r.one[0] === 13 - r.cost && r.two[0] === r.one[0] && r.two[1] === 0 && r.rich === 500, r);

// the new publications, each by doing (or faking) the thing
r = await ev(() => {
  const Q = QCAT, G = Q.Game, P = Q.Player, out = {}, has = id => !!Q.Save.d.ach[id], fresh = (v = 'campaign', d = 'graduate', o = {}) => { Q.Save.reset(); Q.debug.start(1, 'arcade', { variant: v, diff: d, ...o }); };
  const test = (id, no, yes, setup = fresh) => { setup(); no(); const early = has(id); setup(); yes(); out[id] = !early && has(id); };
  const boss = (o = {}) => { G.spawnBoss(o.k || 'die', 0); if (o.t) G.stats.time += o.t; if (o.splits) G.stats.splits++; G.bossHits = o.hits || 0; G.inFold = !!o.fold; G.bossDeath(G.boss); G.inFold = false; }, slow = o => boss({ t: 60, splits: 1, hits: 1, ...o });
  test('quick', () => boss({ t: 31 }), () => boss({ t: 29 })); test('lone', () => slow(), () => slow({ splits: 0 })); test('bossfold', () => slow(), () => slow({ fold: 1 }));
  test('lastlife', () => slow(), () => { G.lives = 1; slow(); }); test('crowd', () => slow(), () => { for (let i = 0; i < 4; i++) { P.splitCd = 0; P.coh = 99; P.split(); } slow(); });
  test('streak3', () => { boss(); boss(); slow(); boss(); }, () => { boss(); boss(); boss(); });
  test('cleanexp', () => { G.exp = { ch: 1, t: 0, surv: 0, meas: 0, lost: 0, log: 0 }; G.stats.measurements = 1; boss(); }, () => { G.exp = { ch: 1, t: 0, surv: 0, meas: 0, lost: 0, log: 0 }; boss(); });
  const every = (k, d) => { G.diffId = d; boss({ k }); }, B = Object.keys(Q.BOSS_DEFS);
  test('allpost', () => B.slice(1).forEach(k => every(k, 'postdoc')), () => B.forEach(k => every(k, 'postdoc'))); out.allgrad = has('allgrad') && !has('allrev'); out.cleanall = has('cleanall');
  test('schools', () => { Q.Mods.school = 'mw'; boss(); }, () => Object.keys(Q.SCHOOLS).forEach(k => { Q.Mods.school = k; boss(); }));
  const fold = (n, perfect) => { P.foldN = n; P.perfect = perfect; P.foldTo = { x: 0, y: 0 }; P.finishFold(); };
  test('phase5', () => { [1, 1, 1, 1, 0, 1].forEach(p => fold(2, !!p)); }, () => { for (let i = 0; i < 5; i++) fold(2, true); }); test('perfect50', () => { G.stats.perfect = 48; fold(2, true); }, () => { G.stats.perfect = 49; fold(2, true); }); test('fold64', () => fold(32, false), () => fold(64, false));
  const herd = n => { G.enemies.length = 0; for (let i = 0; i < n; i++) G.addEnemy('electron', P.x + 60, P.y).hp = 0.1; G.foldBlast(P.x, P.y, 16); };
  test('chain16', () => herd(15), () => herd(16));
  const trait = Q.Lineage.trait, vets = n => { let k = 0; Q.Lineage.trait = () => k++ % 4 < n ? 'x' : null; P.splitCd = 0; P.split(); k = 0; P.splitCd = 0; P.split(); Q.Lineage.trait = trait; }; test('vets3', () => vets(1), () => vets(4));
  test('lucky90', () => G.onSurvive(0.8), () => G.onSurvive(0.9)); test('steady', () => { for (let i = 0; i < 9; i++) G.onSurvive(0.1); G.onPlayerDeath('bullet', 0, 0); G.onSurvive(0.1); }, () => { for (let i = 0; i < 10; i++) G.onSurvive(0.1); });
  const wave = hit => { G.onWaveStart({ n: 4, chapter: 1 }); if (hit) G.stats.measurements++; G.onWaveClear({ n: 4 }); };
  test('clean5', () => [0, 0, 0, 0, 1, 0].forEach(wave), () => [0, 0, 0, 0, 0].forEach(wave));
  const end = o => { G.stats.time = 60; Object.assign(G, o.g || {}); Object.assign(G.stats, o.s || {}); G.endRun('death'); }, endless = d => () => fresh('endless', 'graduate', d);
  test('graze300', () => end({ s: { grazes: 299 } }), () => end({ s: { grazes: 300 } })); test('tenmillion', () => end({ g: { score: 9e6 } }), () => end({ g: { score: 1e7 } }));
  test('endless30', () => end({ g: { wave: 29 } }), () => end({ g: { wave: 30 } }), endless()); test('endless50', () => end({ g: { wave: 49 } }), () => end({ g: { wave: 50 } }), endless()); test('daily15', () => end({ g: { wave: 14 } }), () => end({ g: { wave: 15 } }), endless({ daily: Q.Daily.today() }));
  test('lawless', () => end({ s: { lawWaves: { planck: 1 } } }), () => end({ s: { lawWaves: Object.fromEntries(Object.keys(Q.LAWS).map(k => [k, 1])) } })); test('forecast', () => end({}), () => end({ s: { eventsBy: Object.fromEntries(Q.EVENT_IDS.map(k => [k, 1])) } }));
  test('nolife', () => { G.stats.deaths = 1; G.victory(); }, () => G.victory()); test('unfunded', () => G.victory(), () => { Q.Save.d.useUpg = false; Q.Mods.funded = false; G.victory(); });
  test('elite10', () => { G.stats.eliteKills = 8; }, () => { G.stats.eliteKills = 9; G.eliteDown({ def: { info: ['x'] }, type: 'professor', x: 0, y: 0 }); });
  const rush = d => { G.stats.deaths = d; Q.Director.def = { n: 10, boss: 'die' }; Q.Director.afterBoss(); }; test('rushlife', () => rush(1), () => rush(0), () => fresh('rush'));
  test('proghard', () => { G.diffId = 'graduate'; Q.Programme.publish(); }, () => Q.Programme.publish(), () => fresh('programme', 'postdoc')); test('rival', () => Q.Programme.afterRoom(), () => { Q.Programme.race = true; Q.Programme.afterRoom(); }, () => { fresh('programme'); Q.Programme.room = 'exp'; });
  test('price3', () => ['deloc', 'decay'].forEach(k => Q.Mods.take(k)), () => ['deloc', 'decay', 'purity'].forEach(k => Q.Mods.take(k)));
  test('holes20', () => { G.stats.holeKills = 18; G.killEnemy({ def: {}, type: 'electron', x: 0, y: 0, r: 5, score: 1, col: 0 }, 'blackhole', true); }, () => { G.stats.holeKills = 19; G.killEnemy({ def: {}, type: 'electron', x: 0, y: 0, r: 5, score: 1, col: 0 }, 'blackhole', true); });
  const fails = Object.keys(out).filter(k => !out[k]), known = new Set(Q.ACH.map(a => a.id)); return { n: Object.keys(out).length, fails, odd: Object.keys(out).filter(k => !known.has(k)) };
});
check('the new publications unlock when they should, and not before', !r.fails.length && !r.odd.length && r.n >= 34, r);

// the page in the cabinet
r = await ev(async () => {
  const Q = QCAT, $ = id => document.getElementById(id); Q.Save.reset(); Q.Save.d.medalKeys = { 'clear:undergrad': 1, 'clear:undergrad+': 1, 'clear:graduate': 1, 'endless:graduate:10': 1, 'endless:graduate:20': 1 }; Q.Screens.cabinet('scr-title');
  $('b-cab-earn').click(); const rows = [...document.querySelectorAll('.earn tbody tr')].map(t => [...t.children].map(c => c.textContent)), gold = [...document.querySelectorAll('.earn .got')].map(c => c.textContent), sel = document.querySelectorAll('#cab-tabs [aria-selected="true"]').length;
  document.querySelectorAll('#cab-tabs .tab')[1].click(); const trails = document.querySelectorAll('#cab-body .cos').length, off = $('b-cab-earn').getAttribute('aria-pressed'); $('b-cab-earn').click(); $('b-cab-earn').click(); const back = document.querySelectorAll('#cab-body .cos').length;
  return { rows: rows.length, clear: rows[2], gold, sel, off, trails, back };
});
check('the cabinet lists what pays, and what is yours', r.rows === 7 && same(r.clear, ['Campaign finished', '2', '3', '4', '5', '6', '7']) && same(r.gold, ['3', '1×2']) && r.sel === 0 && r.off === 'false' && r.trails > 9 && r.back === r.trails, r);
console.log(fails.length ? 'FAILED: ' + fails.join(', ') : 'ALL PASSED'); console.log('ERRORS:', errors.length ? '\n' + [...new Set(errors)].slice(0, 8).join('\n') : 'none');
await browser.close();
