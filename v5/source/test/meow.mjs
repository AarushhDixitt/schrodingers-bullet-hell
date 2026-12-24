// The meows: every recording loads, each mood has its own, none repeats straight away, they are about equally loud,
// they survive ħ = 1, and the synthesised one stands in if a browser can't read them.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const url = 'file://' + path.join(path.dirname(fileURLToPath(import.meta.url)), 'harness.html');
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + (info ? '  ' + info : '')); };
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--autoplay-policy=no-user-gesture-required'] }), p = await b.newPage(), errs = [];
p.on('pageerror', e => errs.push(e.message)); await p.goto(url); await p.waitForTimeout(1200);
const r = await p.evaluate(async () => {
  const A = QCAT.Audio2, G = QCAT.Game, out = { rows: [] }; QCAT.Settings.sound = true; A.init(); A.last = {};
  for (let i = 0; i < 40 && ['happy', 'big', 'sad'].flatMap(k => A.clips['meow-' + k]).length < 7; i++) await new Promise(f => setTimeout(f, 100));
  const C = A.clips, M = { happy: C['meow-happy'], big: C['meow-big'], sad: C['meow-sad'] }; out.n = Object.fromEntries(Object.entries(M).map(([k, v]) => [k, v.length]));
  const seen = []; for (let i = 0; i < 40; i++) { A.last = {}; A.meow('happy'); seen.push(M.happy.indexOf(A.lastTake['meow-happy'])); }
  out.repeats = seen.filter((v, i) => i && v === seen[i - 1]).length; out.used = new Set(seen).size;
  // one meow through the whole mix: the loudest 300 ms
  const play = async (kind, buf, crush) => {
    const oc = new OfflineAudioContext(1, 44100 * 2, 44100), was = G.mode; A.ctx = null; A.ready = false; A.last = {}; A.init(oc); G.mode = 'arcade'; A.crush(crush);
    A.clips = buf ? { ['meow-' + kind]: [buf] } : {}; A.meow(kind); A.ready = false; G.mode = was; A.clips = C;
    const d = (await oc.startRendering()).getChannelData(0), n = 13230; let q = 0, top = 0;
    for (let i = 0; i < d.length; i++) { q += d[i] ** 2 - (i >= n ? d[i - n] ** 2 : 0); top = Math.max(top, q); }
    return 10 * Math.log10(top / n);
  };
  for (const kind in M) { for (const [i, buf] of M[kind].entries()) out.rows.push([kind + ' ' + (i + 1), buf.duration, await play(kind, buf, false), await play(kind, buf, true)]); out[kind] = await play(kind, null, false); }
  return out;
});
ok('all seven load, by mood', r.n.happy === 3 && r.n.big === 2 && r.n.sad === 2, JSON.stringify(r.n));
ok('never the same one twice in a row, and all get used', !r.repeats && r.used === 3);
const db = r.rows.map(q => q[2]); ok('about equally loud', Math.max(...db) - Math.min(...db) < 7, r.rows.map(q => q[0] + ': ' + q[1].toFixed(2) + ' s, ' + q[2].toFixed(1) + ' dB').join(' · '));
ok('as loud at ħ = 1', r.rows.every(q => Math.abs(q[3] - q[2]) < 2));
ok('the stand-in still works', ['happy', 'big', 'sad'].every(k => r[k] > -40), ['happy', 'big', 'sad'].map(k => k + ' ' + r[k].toFixed(1) + ' dB').join(', '));
ok('no errors', !errs.length, errs.join());
await b.close(); console.log(bad ? 'meow: ' + bad + ' FAILED' : 'meow: all passed'); process.exit(bad ? 1 : 0);
