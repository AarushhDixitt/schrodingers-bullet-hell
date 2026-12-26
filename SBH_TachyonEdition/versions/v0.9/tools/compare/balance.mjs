// See tests/balance.cpp.   node tools/compare/balance.mjs web 2 1 40 > web.txt     node tools/compare/balance.mjs diff web.txt here.txt
import { openPage } from '../export/page.mjs'; import fs from 'node:fs';
const [what, ...arg] = process.argv.slice(2);
if (what === 'web') {
  const { b, p } = await openPage(), [times, from, to] = arg.map(Number);
  await p.evaluate(() => { window.requestAnimationFrame = () => 0; Audio2.music = () => {}; UI.hideAll(); Game.noRender = true; Bot.on = true; const f = Director.clear; Director.clear = function () { this.done = true; f.call(this); }; });
  for (let n = from; n <= to; n++) for (let k = 0; k < times; k++) console.log(await p.evaluate(n => {
    UI.hideAll(); Game.newRun('arcade', n, { diff: 'graduate', variant: 'campaign' }); if (Game.state !== 'playing') { UI.hideAll(); Game.state = 'playing'; Director.start(n); } Director.done = false; let t = 0, seen = 0, most = 0, frames = 0;
    while (!Director.done && t < 420) { Game.lives = 9; if (Game.card) Announce.clear(); Game.frame(1 / 60); if (Game.state !== 'playing') break; t += 1 / 60; frames++; seen += EB.n; most = Math.max(most, EB.n); }
    const S = Game.stats; return `wave ${n} ${S.time.toFixed(1)} ${S.measurements} ${S.deaths} ${S.kills} ${S.splits} ${(seen / Math.max(1, frames)).toFixed(1)} ${most} ${+Director.done} ${Math.round(Game.score)}`; }, n));
  await b.close();
} else {
  const read = f => { const m = new Map(); for (const l of fs.readFileSync(f, 'utf8').split('\n')) { const w = l.split(' '); if (w[0] !== 'wave') continue; const k = +w[1]; if (!m.has(k)) m.set(k, []); m.get(k).push(w.slice(2).map(Number)); } return m; }, A = read(arg[0]), B = read(arg[1]);
  const mean = (m, k, i) => { const r = m.get(k) || []; return r.reduce((s, x) => s + x[i], 0) / (r.length || 1); }, names = ['seconds', 'hits', 'deaths', 'kills', 'splits', 'bullets', 'most', 'cleared', 'score'], sum = [names.map(() => 0), names.map(() => 0)];
  console.log('wave'.padEnd(6) + names.map(x => x.padStart(16)).join(''));
  for (const k of [...A.keys()].sort((x, y) => x - y)) { if (!B.has(k)) continue; console.log(String(k).padEnd(6) + names.map((_, i) => { const a = mean(A, k, i), b = mean(B, k, i); sum[0][i] += a; sum[1][i] += b; return (a.toFixed(1) + ' | ' + b.toFixed(1)).padStart(16); }).join('')); }
  console.log('all'.padEnd(6) + names.map((_, i) => (sum[0][i].toFixed(0) + ' | ' + sum[1][i].toFixed(0)).padStart(16)).join(''));
}
