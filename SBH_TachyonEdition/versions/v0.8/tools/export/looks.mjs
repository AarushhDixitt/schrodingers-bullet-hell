// Cats and bullet trails as lists of drawing commands (data/looks/*.art, read by src/look/art.cpp).
//
// v6 draws its cats into a recorder instead of a canvas. It does so several times with different colours, and from what
// changes and what doesn't, every colour is worked out as  k x (one of the cat's three colours) + rest.  So one drawing
// serves every colour and every palette, now and later.
import { save } from './page.mjs';

// ---- runs inside the page ----
function recorder() {
  const css = c => { const x = recorder.x ||= document.createElement('canvas').getContext('2d'); x.fillStyle = '#000'; x.fillStyle = c; const s = x.fillStyle; if (s[0] === '#') return [parseInt(s.slice(1, 3), 16), parseInt(s.slice(3, 5), 16), parseInt(s.slice(5, 7), 16), 1]; return s.match(/[\d.e-]+/g).map(Number); };
  const make = (w, h) => {
    const ops = [], n = v => +(+v).toFixed(3), S = { fillStyle: '#000', strokeStyle: '#000', lineWidth: 1, globalAlpha: 1, globalCompositeOperation: 'source-over', lineCap: 'butt', lineJoin: 'miter', font: '', textAlign: 'start', textBaseline: 'alphabetic', shadowBlur: 0, shadowColor: '#000' }, stack = [];
    const paint = v => v && v.grad ? { grad: v.grad, stops: v.stops.map(([o, c]) => [n(o), css(c)]) } : { ink: css(v) };
    const c = { canvas: { width: w, height: h }, ops };
    for (const [m, k] of Object.entries({ beginPath: 'b', closePath: 'z', moveTo: 'm', lineTo: 'l', quadraticCurveTo: 'q', bezierCurveTo: 'c', rect: 'k', translate: 'T', rotate: 'R', scale: 'S', transform: 'X', setTransform: 'Y', fillRect: 'h' })) c[m] = (...a) => { ops.push([k, ...a.map(n)]); };
    c.arc = (x, y, r, a, b, ccw) => { ops.push(['a', n(x), n(y), n(r), n(a), n(b), ccw ? 1 : 0]); };
    c.ellipse = (x, y, r, q, t, a, b, ccw) => { ops.push(['e', n(x), n(y), n(r), n(q), n(t), n(a), n(b), ccw ? 1 : 0]); };
    c.roundRect = (x, y, w, h, r) => { const q = Array.isArray(r) ? r : [r]; ops.push(['K', n(x), n(y), n(w), n(h), ...[q[0], q[1] ?? q[0], q[2] ?? q[0], q[3] ?? q[1] ?? q[0]].map(n)]); };
    c.save = () => { stack.push({ ...S }); ops.push(['s']); }; c.restore = () => { if (stack.length) { Object.assign(S, stack.pop()); ops.push(['r']); } };
    c.fill = r => { ops.push(['f', r === 'evenodd' ? 1 : 0]); }; c.stroke = () => { ops.push(['o']); }; c.clip = r => { ops.push(['p', r === 'evenodd' ? 1 : 0]); };
    c.setLineDash = d => { ops.push(['D', ...d.map(n)]); };
    c.fillText = (t, x, y) => { ops.push(['t', n(x), n(y), t]); };
    c.createLinearGradient = (...a) => ({ grad: ['L', ...a.map(n)], stops: [], addColorStop(o, q) { this.stops.push([o, q]); } });
    c.createRadialGradient = (...a) => ({ grad: ['R', ...a.map(n)], stops: [], addColorStop(o, q) { this.stops.push([o, q]); } });
    c.getTransform = () => { throw new Error('getTransform'); };
    c.drawImage = (im, ...a) => { if (!im.ops) throw new Error('picture without a recording'); ops.push(['i', a.map(n), im.canvas.width, im.canvas.height, im.ops]); };
    const key = { fillStyle: 'F', strokeStyle: 'G', lineWidth: 'w', globalAlpha: 'A', globalCompositeOperation: 'B', lineCap: 'C', lineJoin: 'J', font: 'N', textAlign: 'H', textBaseline: 'V', shadowBlur: 'U', shadowColor: 'W' };
    for (const k in key) Object.defineProperty(c, k, { get: () => S[k], set: v => { const q = k === 'fillStyle' || k === 'strokeStyle' || k === 'shadowColor'; if (S[k] === v && !q) return; S[k] = v; ops.push([key[k], q ? paint(v) : typeof v === 'number' ? n(v) : v]); } });
    c.getContext = () => c; Object.defineProperty(c, 'width', { get: () => w }); Object.defineProperty(c, 'height', { get: () => h });
    return c;
  };
  return make;
}
function recordAll(src) {
  const make = new Function('return ' + src)()();
  // every drawing v6 keeps goes through cached(), and scratch pictures through makeCanvas(): both hand out recorders now
  const keepCached = cached, keepMake = makeCanvas; cached = (key, w, h, f) => { const c = make(Math.max(1, w | 0), Math.max(1, h | 0)); f(c, w, h); return c; }; makeCanvas = (w, h) => make(Math.max(1, w | 0), Math.max(1, h | 0));
  const RUNS = 7, out = { cats: {}, trails: {}, glyphs: [] }, pals = []; let s = 7; const rnd = () => (s = s * 16807 % 2147483647) / 2147483647;
  const keepPal = PAL.map(c => c.slice()), keepTones = TONES.map(t => t.slice()), keepFlat = PAL_CSS.slice();
  for (let r = 0; r < RUNS; r++) pals.push(keepPal.map(() => [0, 0, 0].map(() => Math.round(30 + rnd() * 200))));
  const under = (r, f) => { pals[r].forEach((c, i) => { PAL[i] = c.slice(); PAL_CSS[i] = rgbStr(c); }); TONES[0] = [0, 1, 2]; const c = f(); return JSON.parse(JSON.stringify(c.ops)); };
  const runs = f => pals.map((_, r) => under(r, f));
  for (const id in CAT_SKINS) { const v = {}; for (let k = 0; k < 4; k++) { v[k] = runs(() => catSprite(0, k, id)); if (CAT_SKINS[id].live) v['bare' + k] = runs(() => catSprite(0, k, id, true)); } out.cats[id] = v; }
  const FR = { bolt: [1, 1], star: [8, Math.PI / 4 / 9], fish: [8, 2 * Math.PI / 40], zap: [12, 0.5], pixel: [1, 1] };
  for (const [id, T] of Object.entries(TRAILS)) { if (T.sprite) continue; const [n, per] = T.frames ? [T.frames, T.period || 1] : FR[id] || [1, 1]; const f = []; for (let k = 0; k < n; k++) f.push(runs(() => { const c = make(175, 60); c.scale(2.5, 2.5); if (!T.over) c.globalCompositeOperation = 'lighter'; trailPath(c, T, 0, 1, g => g(TRAIL_BACK, TRAIL_H / 2, 1, 0, 59, (k + 0.02) / n * per, 0)); return c; })); out.trails[id] = { frames: f, period: n > 1 ? per : 0 }; }
  for (let k = 0; k < TRAIL_GLYPHS.length; k++) out.glyphs.push(runs(() => trailGlyph(0, k)));
  keepPal.forEach((c, i) => { PAL[i] = c; }); keepTones.forEach((t, i) => { TONES[i] = t; }); keepFlat.forEach((c, i) => { PAL_CSS[i] = c; }); cached = keepCached; makeCanvas = keepMake;
  return { out, pals, named: PI_ };
}
// ---- back here ----
const F = v => String(+(+v).toFixed(3)).replace(/^(-?)0\./, '$1.');
export async function looks(p) {
  // cached and makeCanvas are function declarations in v6, so they can be swapped
  const { out, pals, named } = await p.evaluate(([rec, all]) => (0, eval)('(' + all + ')')(rec), [recorder.toString(), recordAll.toString()]);
  let odd = 0, where = ''; const cands = [...new Set([0, 1, 2, ...Object.values(named), ...pals[0].keys()])];
  // a colour as "j k r g b alpha": k x colour j + (r, g, b). j -1: always the same
  const solve = list => {
    const al = list.map(c => c[3]); if (Math.max(...al) - Math.min(...al) > 0.002) odd++;
    const same = [0, 1, 2].every(i => list.every(c => Math.abs(c[i] - list[0][i]) < 0.5)); if (same) return [-1, 0, ...list[0].slice(0, 3).map(Math.round), al[0]];
    let best = [1e9];
    for (const j of cands) {
      const xs = [], ys = []; for (let r = 0; r < list.length; r++) for (let i = 0; i < 3; i++) { xs.push([i, pals[r][j][i]]); ys.push(list[r][i] + 0.5); }
      // the same k for red, green and blue, and a rest for each
      const mx = [0, 0, 0], my = [0, 0, 0], n = list.length; xs.forEach(([i, x], q) => { mx[i] += x / n; my[i] += ys[q] / n; }); let a = 0, b = 0; xs.forEach(([i, x], q) => { a += (x - mx[i]) * (ys[q] - my[i]); b += (x - mx[i]) ** 2; });
      const k = a / b, rest = [0, 1, 2].map(i => my[i] - k * mx[i]), err = Math.max(...xs.map(([i, x], q) => Math.abs(k * x + rest[i] - ys[q]))); if (err < best[0]) best = [err, j, k, ...rest.map(v => Math.abs(v) < 1.2 ? 0 : v)];
    }
    if (best[0] > 2.2) { odd++; console.log('a colour that does not fit:', JSON.stringify([where, best, list.slice(0, 2)])); }
    const [, j, k, ...rest] = best; return [j, Math.abs(k - 1) < 0.02 ? 1 : k, ...rest, al[0]];
  };
  const colour = list => solve(list).map(F).join(' ');
  const lines = rs => { const a = rs[0], o = [];
    for (let i = 0; i < a.length; i++) { const q = a[i], k = q[0];
      if ('FGW'.includes(k)) { if (q[1].grad) o.push(k + ' ' + q[1].grad[0] + ' ' + q[1].grad.slice(1).map(F).join(' ') + ' ' + q[1].stops.length + ' ' + q[1].stops.map((s, z) => F(s[0]) + ' ' + colour(rs.map(r => r[i][1].stops[z][1]))).join(' ')); else o.push(k + ' ' + colour(rs.map(r => r[i][1].ink))); }
      else if (k === 'i') { o.push('i ' + q[1].length + ' ' + q[1].map(F).join(' ') + ' ' + q[2] + ' ' + q[3]); o.push(...lines(rs.map(r => r[i][4]))); o.push('.'); }
      else if (k === 'D') o.push('D ' + (q.length - 1) + ' ' + q.slice(1).map(F).join(' ')); else if (k === 't') o.push('t ' + F(q[1]) + ' ' + F(q[2]) + ' ' + q[3]);
      else if (k === 'B') o.push('B ' + { 'source-over': 0, lighter: 1, 'destination-out': 2, 'destination-in': 3 }[q[1]]); else if (k === 'C') o.push('C ' + { butt: 0, round: 1, square: 2 }[q[1]]); else if (k === 'J') o.push('J ' + { miter: 0, round: 1, bevel: 2 }[q[1]]);
      else if (k === 'N') { const m = /(\d+) ([\d.]+)px (\w+)/.exec(q[1]); o.push('N ' + m[2] + ' ' + m[3]); } else if (k === 'H') o.push('H ' + { left: 0, start: 0, center: 1, right: 2 }[q[1]]); else if (k === 'V') o.push('V ' + { alphabetic: 0, middle: 1, top: 2, bottom: 3 }[q[1]]);
      else o.push(k + (q.length > 1 ? ' ' + q.slice(1).map(F).join(' ') : ''));
    } return o; };
  // drop what has no effect: a path that is begun twice, colours that are set twice
  const tidy = o => o.filter((l, i) => !(l === 'b' && o[i + 1] === 'b') && !(/^[FG] /.test(l) && o[i + 1] && o[i + 1][0] === l[0] && o[i + 1][1] === ' ' && !l.startsWith('F L')));
  let t = '# Every cat, as drawing commands on a 192 x 192 sprite. Made by tools/export-v6.mjs from the web version.\n';
  for (const [id, v] of Object.entries(out.cats)) for (const [k, rs] of Object.entries(v)) { where = id + ' ' + k; t += `= ${id} ${k}\n` + tidy(lines(rs)).join('\n') + '\n'; }
  save('looks/cats.art', t);
  t = '# Every bullet trail: one shot flying right, 58 units behind it and 12 ahead, 2.5 pixels per unit. Period: seconds for all its pictures.\n';
  for (const [id, v] of Object.entries(out.trails)) v.frames.forEach((rs, k) => { t += `= ${id} ${k}${k ? '' : ' ' + F(v.period)}\n` + tidy(lines(rs)).join('\n') + '\n'; });
  out.glyphs.forEach((rs, k) => { t += `= glyph ${k}\n` + tidy(lines(rs)).join('\n') + '\n'; });
  save('looks/trails.art', t); if (odd) console.log(odd, 'colours do not fit exactly');
}
