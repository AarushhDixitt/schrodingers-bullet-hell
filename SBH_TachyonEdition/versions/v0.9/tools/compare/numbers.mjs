// Where do the web version and this one differ? Runs both and compares line by line.   node tools/compare/numbers.mjs build/test-numbers
import { openPage } from '../export/page.mjs'; import { execFileSync } from 'node:child_process';
const { b, p } = await openPage();
const web = await p.evaluate(() => {
  const out = [], put = (k, v) => out.push(k + ' ' + v.map(x => Number(x)).join(' ')), daily = '2026-12-26'; Audio2.music = () => {}; UI.hideAll();
  const begin = (diff, variant, wave = 1, day) => { Game.newRun('arcade', wave, { diff, variant, daily: day }); Game.state = 'playing'; };
  const wave = (key, n) => { const D = Director; D.start(n); const d = D.def, G = Game.D; out.push(`${key} ${d.anom.join('+') || '-'} ${d.boss || '-'}`); out[out.length - 1] += ' ' + [d.cycle, d.hpMul || 1, d.chapter || 1, d.level, D.budget, Game.enemySpeedMul, Game.fireRateMul, Game.hpMul, Game.bulletSpeedMul, G.tele, G.gap, G.drain, G.boss, G.hitR].join(' '); };
  const NUM = 'speed fire dmg drain splitCost splitCd foldR foldDmg foldCd perfectW grace magnet drops powerDur graze grazeR score hitR pierce anti emission teleport eliteDrops spread homing chain ghostMax rerolls choices fateN foldMin ricochet autoFold subspace zeno perCat dense echoFold kickback cascade observe complement harvest merge lead nonlocal dutch conspire doomed noCool purity decay'.split(' ');
  const mods = k => put(k, NUM.map(n => Number(Mods[n])));
  for (const diff of Object.keys(DIFFS)) { begin(diff, 'campaign'); put('lives ' + diff, [Game.lives, Game.scoreMul]); for (let n = 1; n <= CAMPAIGN.length; n++) wave(`campaign ${diff} ${n}`, n); }
  begin('graduate', 'endless', 1, daily); for (let n = 1; n <= 100; n++) { wave('daily ' + n, n); put('elites ' + n, [Director.def.elites]); }
  begin('graduate', 'rush'); for (let n = 1; n <= 30; n++) { Director.start(n); const d = Director.def; out.push(`rush ${n} ${d.boss} ${[d.cycle, d.chapter, d.level, d.anom.length, Game.hpMul].join(' ')}`); }
  begin('graduate', 'campaign'); Anom.set([]);
  for (const L of [1, 20, 60]) { Game.setDifficulty(L); for (const k of Object.keys(ET).sort()) { const e = Game.addEnemy(k, 600, 400); if (e) { put(`enemy ${k} ${L}`, [e.hp, e.r, e.score, e.mass, e.gridR]); e.dead = true; } } }
  for (const k of BOSS_ORDER) for (const c of [0, 2]) { const e = Game.spawnBoss(k, c, 1); put(`boss ${k} ${c}`, [e.hp, e.r, e.score, e.mass]); e.dead = true; if (BOSS_DEFS[k].cleanup) BOSS_DEFS[k].cleanup(e); Game.boss = null; }
  for (const M of [0.3, 1, 3, 20, 99, 100, 4000, 1e5, 3e6]) { const f = holeProps(M); put('hole ' + M, [f.rh, f.GM, f.drift, f.every[0], f.every[1], f.grip, f.kick, f.hawk, f.jetW, f.jets, f.cls]); }
  for (const s of Object.keys(SCHOOLS)) { begin('graduate', 'campaign'); Mods.choose(s); mods('school ' + s); }
  for (const d of PERKS) { begin('graduate', 'campaign'); Mods.choose(d.school || 'cph'); const l = Game.lives, c = Player.coh; Mods.take(d.id); if (d.max > 1) Mods.take(d.id); mods('discovery ' + d.id); put('after ' + d.id, [Game.lives - l, Player.coh - c, Mods.immortal, Player.maxQ()]); }
  Save.d.useUpg = true; for (const g of UPGRADES) { Save.d.upg = { [g.id]: 2 }; begin('graduate', 'campaign'); mods('grant ' + g.id); put('granted ' + g.id, [Game.lives, Mods.immortal]); } Save.d.upg = {};
  begin('graduate', 'campaign', 9); Anom.set([]); Game.enemies.length = 0; const P = Player, still = { mx: 0, my: 0, aim: { auto: true } };
  for (let k = 0; k <= 5; k++) { if (k) { P.coh = 100; P.splitCd = 0; put('split ' + k, [P.split(), P.coh, P.splitCd]); } const s = { ...still, mx: 1 }; P.vx = P.vy = 0; P.x = 500; P.y = 700; P.coh = 100; for (let i = 0; i < 120; i++) { P.invuln = 1; P.update(1 / 120, s); } put('run ' + k, [P.x, P.vx, P.coh, P.drain, P.n, P.dashCost()]); s.focus = true; for (let i = 0; i < 120; i++) P.update(1 / 120, s); put('focus ' + k, [P.x, P.vx, P.coh]); }
  P.coh = 100; P.foldCd = 0; put('fold', [P.fold()]); for (let i = 0; i < 120; i++) { P.invuln = 1; P.update(1 / 120, still); } put('folded', [P.n, P.coh, P.foldCd]);
  begin('graduate', 'endless', 1, daily); for (let i = 0; i < 40; i++) { P.reset(); P.meas = null; for (let k = 0; k <= i % 3; k++) { P.coh = 100; P.splitCd = 0; P.split(); } P.invuln = 0; Game.lives = 9; const hit = P.branches.slice(0, 1 + i % 2), had = P.n; P.measureHit(hit, 'test'); put('dice ' + i, [had, P.dead, P.n, Game.stats.log10p]); }
  return out;
}); await b.close();
const ours = execFileSync(process.argv[2] || 'build/test-numbers', { maxBuffer: 1e8 }).toString().split('\n').filter(l => /^[a-z]+ /.test(l));
const table = lines => new Map(lines.map(l => { const w = l.split(' '), keys = { campaign: 3, enemy: 3, boss: 3, fold: 1, folded: 1 }[w[0]] || 2; return [w.slice(0, keys).join(' '), w.slice(keys).filter(Boolean)]; }));
const A = table(web), B = table(ours); let same = 0, bad = 0; const close = (x, y) => x === y || Math.abs(x - y) <= 2e-4 * Math.max(1e-3, Math.abs(x), Math.abs(y));
for (const [k, v] of A) { const w = B.get(k); if (!w) { bad++; console.log('missing here:', k); continue; } const at = v.findIndex((x, i) => !close(isNaN(x) ? x : +x, isNaN(w[i]) ? w[i] : +w[i])); if (at < 0 && v.length === w.length) same++; else { bad++; console.log(`${k}\n   web  ${v.join(' ')}\n   here ${w.join(' ')}`); } }
for (const k of B.keys()) if (!A.has(k)) { bad++; console.log('only here:', k); }
console.log(`${same} lines are the same, ${bad} differ`);
