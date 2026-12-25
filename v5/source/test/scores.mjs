// the orchestra: every score compiles, every recording decodes, the old track covers the wait, bosses jump ahead with their phases
import { createRequire } from 'node:module'; const require = createRequire(import.meta.url); const { chromium } = require('playwright'); import path from 'node:path'; import fs from 'node:fs';
const root = path.dirname(new URL(import.meta.url).pathname), b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const errors = [], bad = [], ok = (v, m) => { if (!v) bad.push(m); };
const open = async (file = 'harness.html') => { const p = await b.newPage({ viewport: { width: 640, height: 360 } }); p.on('pageerror', e => errors.push(e.message)); await p.goto('file://' + path.join(root, file)); await p.waitForFunction("typeof QCAT !== 'undefined'"); return p; };
const setup = () => {
  const A = QCAT.Audio2, S = QCAT.Save.d, G = QCAT.Game; for (const k of Object.keys(S.reached)) S.reached[k] = 9; S.reached.graduate = 99; for (const t of ['bell', 'observer', 'laplace', 'die', 'maxwell', 'slit', 'threebody', 'oscillator', 'cyclotron', 'apparatus']) S.tracks[t] = true;
  QCAT.Settings.sound = QCAT.Settings.music = true; clearInterval(A.seqTimer); G.update = () => {}; G.mode = 'arcade'; G.state = 'playing'; QCAT.Player.nq = 3;
  window.fresh = (id, secs = 1) => { A.ctx = null; A.ready = false; A.init(new OfflineAudioContext(2, 22050 * secs, 22050)); clearInterval(A.seqTimer); QCAT.Settings.musicPick = id === 'over' ? 'auto' : id; A.trackId = null; A.music(id === 'over' ? 'over' : 'wave', 1, true); };
};
const p = await open(); await p.evaluate(setup);
const r = await p.evaluate(async () => {
  const A = QCAT.Audio2, G = QCAT.Game, out = [];
  for (const id of [...A.tracks().map(t => t.id), 'over']) {
    fresh(id); const S = A.score; if (!S) continue;
    const o = { id, insts: S.insts.length, waits: false, ready: false, broken: false, pass: 0, seen: [], notes: 0, late: 0 };
    const tune = A.tuneUp; A.tuneUp = () => false; A.playStep(0, 0.1); o.waits = !A.place; A.tuneUp = tune; // nothing is decoded yet: the old track plays
    for (let i = 0; i < 200 && !(o.ready = A.tuneUp(S)); i++) await new Promise(f => setTimeout(f, 25)); o.broken = !!S.broken;
    A.playStep(7, 0.1); o.late = A.place ? 1 : 0; // not in the middle of a bar
    const voice = A.voice, level = A.scoreLevel; A.voice = (n, m) => { o.notes++; if (!isFinite(m)) o.nan = n; };
    const boss = id.startsWith('boss:'); if (boss) { G.boss = { phase: 1, dead: false }; A.isBoss = true; } else A.scoreLevel = () => 3;
    A.playStep(16, 0.1); o.takesOver = !!A.place; const steps = S.form.reduce((s, f) => s + S.sec[f].len, 0);
    if (A.place) {
      for (let i = 0; i < steps + 1; i++) { const n = S.form[A.place.i]; if (!o.seen.includes(n)) o.seen.push(n); A.playStep(1, 0.1); } o.pass = A.place.pass; o.all = o.seen.length === S.form.length;
      if (boss) for (const ph of [2, 3]) { G.boss.phase = ph; for (let i = 0; i < S.bar; i++) A.playStep(1, 0.1); o['ph' + ph] = S.form[A.place.i]; o['want' + ph] = S.jump && S.jump[ph] || o['ph' + ph]; }
    }
    A.voice = voice; G.boss = null; A.scoreLevel = level; out.push(o);
  }
  return out;
});
for (const o of r) { ok(o.waits, o.id + ': did not wait for its instruments'); ok(o.ready && !o.broken, o.id + ': a recording failed to decode'); ok(!o.late && o.takesOver, o.id + ': took over at the wrong moment'); ok(o.all && o.pass >= 1, o.id + ': did not play its whole form: ' + o.seen); ok(!o.nan, o.id + ': a note without a pitch'); ok(o.ph2 === o.want2 && o.ph3 === o.want3, o.id + ': phases ' + o.ph2 + ' ' + o.ph3); console.log(o.id.padEnd(12), o.insts + ' instruments, ' + o.notes + ' notes, ' + o.seen.join(' ')); }
ok(r.length, 'no scores');
// slow motion and the title's demo dying don't muffle the music; dying in a run does, for a moment
const lp = await p.evaluate(async () => { const A = QCAT.Audio2, G = QCAT.Game, out = []; for (const [mode, slow, what] of [['attract', 0.2, 'death'], ['arcade', 0.2, ''], ['arcade', 1, 'death']]) { const oc = new OfflineAudioContext(1, 22050, 22050); A.ctx = null; A.ready = false; A.init(oc); clearInterval(A.seqTimer); G.mode = mode; G.state = 'playing'; G.timeScale = slow; A.update(0.016); if (what) A.sfx(what); let f = 0; oc.suspend(0.2).then(() => { f = A.musicLP.frequency.value; oc.resume(); }); await oc.startRendering(); out.push(Math.round(f)); } G.timeScale = 1; return out; });
ok(lp[0] > 10000 && lp[1] > 10000 && lp[2] < 5000, 'music filter: ' + lp); await p.close();
// a page whose recordings never arrive keeps its old music
const cut = path.join(root, 'noorch.html'); fs.writeFileSync(cut, fs.readFileSync(path.join(root, 'harness.html'), 'utf8').replace(/<script type="text\/plain" id="orch">[\s\S]*?<\/script>/, ''));
const q = await open('noorch.html'); await q.evaluate(setup); const old = await q.evaluate(async () => { const A = QCAT.Audio2; fresh('menu', 3); let t = 0.05; for (let s = 0; t < 2.5; s++) { A.playStep(s, t); t += 60 / A.bpm / 4; } const d = (await A.ctx.startRendering()).getChannelData(0); let pk = 0; for (const v of d) pk = Math.max(pk, Math.abs(v)); return { pk, place: !!A.place }; });
fs.unlinkSync(cut); ok(old.pk > 0.01 && !old.place, 'without recordings: ' + JSON.stringify(old));
console.log(bad.length ? 'FAIL\n' + bad.join('\n') : 'all scores ok'); console.log('ERRORS', errors.length ? errors : 'none'); await b.close(); process.exit(bad.length || errors.length ? 1 : 0);
