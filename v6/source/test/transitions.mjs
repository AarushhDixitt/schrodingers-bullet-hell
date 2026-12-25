// one song fades into the next: the level never drops out, nothing jumps, and changing quickly breaks nothing
import { createRequire } from 'node:module'; const require = createRequire(import.meta.url); const { chromium } = require('playwright'); import path from 'node:path'; import fs from 'node:fs';
const root = path.dirname(new URL(import.meta.url).pathname), b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const errors = [], bad = [], ok = (v, m) => { if (!v) bad.push(m); }, out = process.argv[2]; // a folder to keep the sound in, if given
const run = async (name, secs, changes, cold) => {
  const p = await b.newPage({ viewport: { width: 640, height: 360 } }); p.on('pageerror', e => errors.push(name + ': ' + e.message)); await p.goto('file://' + path.join(root, 'harness.html')); await p.waitForFunction("typeof QCAT !== 'undefined' && QCAT.Audio2");
  const r = await p.evaluate(async ([secs, changes, cold, keep]) => {
    const A = QCAT.Audio2, S = QCAT.Save.d, G = QCAT.Game, SR = 22050; for (const k of Object.keys(S.reached)) S.reached[k] = 9; S.reached.graduate = 99; for (const t of QCAT.BOSS_ORDER || ['observer', 'laplace', 'maxwell', 'die', 'slit', 'threebody', 'oscillator', 'cyclotron', 'bell', 'apparatus']) S.tracks[t] = true;
    QCAT.Settings.sound = QCAT.Settings.music = true; G.update = () => {}; G.mode = 'arcade'; G.state = 'playing'; QCAT.Player.nq = 3; clearInterval(A.seqTimer); const voice = A.voice, rolls = []; A.voice = function (n, m, t, ...a) { if (/Roll|crash/.test(n)) rolls.push([n, +t.toFixed(2), +a[0].toFixed(2)]); return voice.call(this, n, m, t, ...a); }; if (!changes.some(c => c[1] > 0)) A.scoreLevel = () => 2;
    const oc = new OfflineAudioContext(1, SR * secs, SR); Object.defineProperty(oc, 'state', { value: 'running' }); A.ctx = null; A.ready = false; A.trackId = null; A.init(oc); clearInterval(A.seqTimer); A.sfxMix.disconnect(); A.revSend.disconnect(); /* only the music */
    const go = id => { QCAT.Settings.musicPick = id; A.music('wave', 1); const L = []; if (A.score) L.push(A.score); return L; };
    const real = A.tuneUp.bind(A); if (!cold) for (const [, id] of changes) { if (id > 0) continue; go(id); for (let i = 0; i < 400 && !real(A.score); i++) await new Promise(f => setTimeout(f, 20)); }
    A.trackId = null; A.step = 0; A.band = null; A.place = null; A.nextT = 0.1; let ready = !cold; A.tuneUp = s => real(s) && ready;
    const at = [], q = 128 / SR; let todo = changes.slice(), heard = [];
    for (let t = 0; t < secs - 0.1; t += 0.1) { const T = Math.round(t / q) * q; at.push(oc.suspend(T).then(() => { while (todo.length && todo[0][0] <= T + 1e-6) { const [, id] = todo.shift(); if (id === 'ready') ready = true; else if (id > 0) { G.boss = { phase: id, dead: false }; } else go(id); heard.push([+T.toFixed(2), A.trackId, +A.nextT.toFixed(2)]); } A.schedule(); oc.resume(); })); }
    if (cold) for (let i = 0; i < 400 && !real(A.score || QCAT.Audio2.score || { insts: [] }); i++) { if (!A.score) go(changes[0][1]); await new Promise(f => setTimeout(f, 20)); }
    const d = (await oc.startRendering()).getChannelData(0), W = SR / 10 | 0, lv = []; for (let i = 0; i + W <= d.length; i += W) { let s = 0; for (let j = i; j < i + W; j++) s += d[j] * d[j]; lv.push(Math.round(100 * Math.log10(s / W + 1e-12)) / 10); }
    let pk = 0; for (const x of d) pk = Math.max(pk, Math.abs(x)); return { lv, pk, heard, rolls, pcm: keep ? Array.from(d, x => Math.round(x * 32767)) : null };
  }, [secs, changes, cold, !!out]);
  if (out) fs.writeFileSync(path.join(out, name + '.raw'), Buffer.from(Int16Array.from(r.pcm).buffer)); await p.close();
  const half = (from, to) => { const x = r.lv.slice(from * 10, to * 10).sort((a, b) => a - b); return x[x.length >> 1]; }, soft = i => 10 * Math.log10(r.lv.slice(i, i + 5).reduce((s, x) => s + 10 ** (x / 10), 0) / 5); // half a second at a time
  let line = name + ':'; for (const [t] of changes.filter(c => c[0] > 0 && !cold)) { const around = Math.min(half(t - 2.5, t), half(Math.min(t + 2.5, secs - 1), Math.min(t + 5, secs))); let low = 99; for (let i = t * 10; i < t * 10 + 25; i++) low = Math.min(low, soft(i)); line += ` ${t}s dip ${(low - around).toFixed(1)} dB`; ok(low > around - (changes.length > 3 ? 10 : 7), `${name}: drops ${(around - low).toFixed(1)} dB after ${t} s`); }
  if (cold) ok(half(6, 9) > half(2, 4) && Math.min(...r.lv.slice(65, 130)) > half(6, 9) - 8, name + ': the orchestra should come in over the stand-in and stay'); ok(isFinite(r.pk) && r.pk > 0.03 && r.pk < 1, name + ': peak ' + r.pk); console.log(line, 'peak', r.pk.toFixed(2), JSON.stringify(r.heard)); return r;
};
const jobs = [
  ['title-to-run', 14, [[0, 'menu'], [6, 'ch1']]], ['chapter-to-boss', 14, [[0, 'ch3'], [6, 'boss:maxwell']]], ['boss-to-over', 14, [[0, 'boss:die'], [6, 'over']]], ['chapters', 14, [[0, 'ch6'], [6, 'ch7']]],
  ['stand-in-to-orchestra', 14, [[0, 'menu'], [4, 'ready']], true], ['quick-changes', 12, [[0, 'menu'], [3, 'ch2'], [3.4, 'boss:bell'], [3.8, 'ch5'], [5.2, 'menu']]], ['boss-phase', 12, [[0, 'boss:observer'], [0, 1], [6.3, 2]]],
];
const seen = {}; for (let i = 0; i < jobs.length; i += 4) await Promise.all(jobs.slice(i, i + 4).map(async j => { seen[j[0]] = await run(...j); }));
const R = seen['boss-phase'].rolls.filter(x => x[1] > 6.3), up = R.find(x => x[0] === 'timpaniRoll'), hit = R.find(x => x[0] === 'cymbal.crash'); ok(up && hit && Math.abs(up[1] + up[2] - hit[1]) < 0.1, 'an angrier boss: the roll should lead up to the crash: ' + JSON.stringify(R.slice(0, 4)));
console.log(bad.length ? 'FAIL\n' + bad.join('\n') : 'all changes ok'); console.log('ERRORS', errors.length ? errors : 'none'); await b.close(); process.exit(bad.length || errors.length ? 1 : 0);
