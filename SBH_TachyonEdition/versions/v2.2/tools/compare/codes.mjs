// Do save codes from the web version survive a trip through this one?   node tools/compare/codes.mjs build/test-codes
import { openPage } from '../export/page.mjs'; import { spawnSync } from 'node:child_process';
const { b, p } = await openPage();
const codes = await p.evaluate(() => {
  const list = [['a new save', Save.exportCode()]], d = Save.d; Audio2.music = () => {};
  Object.assign(d, { cites: 4321, medals: 77, upg: Object.fromEntries(UPGRADES.map((u, i) => [u.id, i % (u.max + 1)])), unlock: { endless: true, rush: true, nobel: true }, cleared: { graduate: 1, postdoc: 1 }, reached: { graduate: 10, undergrad: 4 }, tut: 1 });
  Object.keys(d.life).forEach((k, i) => { if (typeof d.life[k] === 'number') d.life[k] = i * 137 + 0.25; }); for (const a of Object.keys(ACH_BY).slice(0, 40)) d.ach[a] = 1766700000000; d.hist = [{ when: 1766700000000, score: 123456, wave: 17, diff: 'graduate', variant: 'endless', name: 'Schrödinger “ħ” 🐱', time: 612.5 }]; d.rec['campaign:graduate'] = { score: 987654321, wave: 40, time: 3600.5, cats: 32 };
  list.push(['a full save', Save.exportCode()]); const full = list[1][1];
  list.push(['cut short', full.slice(0, 500)], ['empty', ''], ['something else', 'hello'], ['with line breaks', full.replace(/(.{76})/g, '$1 ')], ['another kind of data', 'QCAT4-' + btoa('[1,2]')], ['wrong numbers', 'QCAT4-' + btoa(JSON.stringify({ ...JSON.parse(JSON.stringify(Save.fresh())), cites: -5 }))], ['grant too high', 'QCAT4-' + btoa(JSON.stringify({ ...JSON.parse(JSON.stringify(Save.fresh())), upg: { coh: 99 } }))]);
  return list.map(([name, code]) => { const r = Save.decode(code); return { name, code, why: r.why || '' }; });
});
const out = spawnSync(process.argv[2] || 'build/test-codes', { input: codes.map(c => c.code).join('\n') + '\n', maxBuffer: 1e8 }).stdout.toString().split('\n').filter(l => l.startsWith('> ')).map(l => l.slice(2));
for (const [i, c] of codes.entries()) {
  if (c.why) { console.log(c.name.padEnd(22), out[i] === c.why ? 'same answer' : `web: ${c.why} | here: ${out[i]}`); continue; }
  const lost = await p.evaluate(([before, after]) => {
    const a = Save.decode(before).d, r = Save.decode(after); if (!r.d) return ['not readable: ' + r.why]; const bad = [];
    const walk = (x, y, at) => { if (x && typeof x === 'object') { for (const k of Object.keys(x)) walk(x[k], y && y[k], at + '.' + k); } else if (x !== y && at !== '.updated') bad.push(`${at}: ${x} became ${y}`); }; walk(a, r.d, ''); return bad; }, [c.code, out[i] || '']);
  console.log(c.name.padEnd(22), lost.length ? lost.join('\n   ') : 'everything came back');
}
await b.close();
