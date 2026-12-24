// The recordings of real things: each effect plays its recording, at a sensible loudness next to an explosion, still heard at
// ħ = 1, with the synthesised version standing in; the Celestial Die's sounds follow its tumble and landing; and the box in the
// opening animation is heard as it lands and opens.
import { createRequire } from 'node:module';
const require = createRequire(import.meta.url);
const { chromium } = require('playwright');
import path from 'node:path'; import { fileURLToPath } from 'node:url';
const url = 'file://' + path.join(path.dirname(fileURLToPath(import.meta.url)), 'harness.html');
let bad = 0; const ok = (name, pass, info = '') => { if (!pass) bad++; console.log((pass ? 'ok   ' : 'FAIL ') + name + (info ? '  ' + info : '')); };
const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--autoplay-policy=no-user-gesture-required'] }), errs = [];
const open = async (q = '') => { const p = await b.newPage(); p.on('pageerror', e => errs.push(e.message)); await p.goto(url + q); return p; };
{
  const p = await open(); await p.waitForTimeout(1200);
  const r = await p.evaluate(async () => {
    const A = QCAT.Audio2, G = QCAT.Game, out = {}; QCAT.Settings.sound = true; A.init();
    for (let i = 0; i < 40 && Object.values(A.clips).some(t => !t.length); i++) await new Promise(f => setTimeout(f, 100));
    const C = A.clips; out.takes = Object.fromEntries(Object.entries(C).map(([k, v]) => [k, v.length]));
    // the loudest 100 ms of an effect through the whole mix
    const level = async (play, clips, crush) => {
      const oc = new OfflineAudioContext(1, 44100 * 1.5, 44100), was = G.mode; A.ctx = null; A.ready = false; A.last = {}; A.init(oc); G.mode = 'arcade'; A.crush(crush); A.clips = clips;
      play(); A.ready = false; G.mode = was; A.clips = C;
      const d = (await oc.startRendering()).getChannelData(0), n = 4410; let q = 0, top = 0; for (let i = 0; i < d.length; i++) { q += d[i] ** 2 - (i >= n ? d[i - n] ** 2 : 0); top = Math.max(top, q); }
      return +(10 * Math.log10(top / n + 1e-12)).toFixed(1);
    };
    out.boom = await level(() => A.explode(30), C, false); out.fx = {};
    for (const [k, file] of [['shutter', 'shutter'], ['glass', 'glass-small'], ['glassBig', 'glass-big'], ['dice', 'dice'], ['diceSwell', 'dice-swell'], ['diceLand', 'dice-land']]) {
      const one = { [file]: C[file].slice(0, 1) }; A.lastTake = {}; const real = await level(() => A.sfx(k), one, false); out.fx[k] = { real, played: !!A.lastTake[file], planck: await level(() => A.sfx(k), one, true), standIn: await level(() => A.sfx(k), {}, false) };
    }
    return out;
  });
  ok('every recording loads', JSON.stringify(r.takes) === JSON.stringify({ 'box-open': 1, 'box-thud': 1, dice: 3, 'dice-land': 2, 'dice-swell': 1, 'glass-big': 1, 'glass-small': 2, 'meow-big': 2, 'meow-happy': 3, 'meow-sad': 2, shutter: 2 }), JSON.stringify(r.takes));
  for (const [k, v] of Object.entries(r.fx)) ok(k + ': the recording plays, ' + (k === 'diceLand' ? 'far louder than an explosion' : /^dice/.test(k) ? 'a little louder than an explosion' : 'about as loud as an explosion or quieter') + ', heard at ħ = 1, and has a stand-in', v.played && (k === 'diceLand' ? v.real > r.boom + 8 && v.real < r.boom + 18 : v.real < r.boom + (/^dice/.test(k) ? 9 : 3)) && v.real > r.boom - 20 && Math.abs(v.planck - v.real) < 4 && v.standIn > -50, JSON.stringify(v) + ' explosion ' + r.boom);
  await p.close();
}
{ // the Celestial Die: a knock for each face while it tumbles, a swell, three slower knocks, the landing and its number
  const p = await open(); await p.waitForTimeout(800);
  const r = await p.evaluate(() => {
    const Q = QCAT, G = Q.Game, A = Q.Audio2, sfx = A.sfx, ev = []; Q.debug.start(1, 'arcade'); Q.debug.god(true); Q.debug.boss('die'); const b = G.boss;
    let t = 0; A.sfx = function (n, a) { if (/^dice|^roll$/.test(n)) ev.push([n, +t.toFixed(3), b.state, a]); return sfx.call(this, n, a); };
    while (t < 14 && !ev.some(e => e[0] === 'roll')) { b.hp = b.maxHp; G.frame(1 / 60); t += 1 / 60; }
    A.sfx = sfx; return { ev, result: b.result };
  });
  const n = r.ev.map(e => e[0]), sw = n.indexOf('diceSwell'), end = r.ev.slice(sw), gaps = end.slice(1, -1).map((e, i) => e[1] - end[i][1]);
  ok('the die knocks while it tumbles', sw >= 5 && n.slice(0, sw).every(x => x === 'dice'), sw + ' knocks');
  ok('slows down, then lands and rings its number', end.map(e => e[0]).join() === 'diceSwell,dice,dice,dice,diceLand,roll' && gaps[1] < gaps[2] && gaps[2] < gaps[3] && end[5][3] === r.result, JSON.stringify(end));
  await p.close();
}
const watch = p => p.waitForFunction(() => window.QCAT && QCAT.Boot.done, null, { timeout: 15000 }).then(() => p.evaluate(() => ({ heard: QCAT.Boot.heard, state: QCAT.Audio2.ctx.state })));
{ const p = await open('?boot'), r = await watch(p); ok('the box is heard opening', r.heard['box-open'], JSON.stringify(r)); await p.close(); }
{ // a browser that wants a tap first
  const p = await b.newPage(); p.on('pageerror', e => errs.push(e.message)); await p.addInitScript(() => Object.defineProperty(BaseAudioContext.prototype, 'state', { get: () => 'suspended' }));
  await p.goto(url + '?boot'); const r = await watch(p); ok('and stays quiet where the browser asks for a tap first', !Object.keys(r.heard).length, JSON.stringify(r)); await p.close();
}
ok('no errors', !errs.length, errs.join());
await b.close(); console.log(bad ? 'clips: ' + bad + ' FAILED' : 'clips: all passed'); process.exit(bad ? 1 : 0);
