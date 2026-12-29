// ---------- math & random ----------
const TAU = Math.PI * 2;
const PI = Math.PI;
const SQRT1_2 = Math.SQRT1_2;
const clamp = (v, a, b) => (v < a ? a : v > b ? b : v);
const lerp = (a, b, t) => a + (b - a) * t;
const smoothstep = (a, b, v) => { const t = clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const damp = (rate, dt) => 1 - Math.exp(-rate * dt);
const easeOutCubic = t => 1 - (1 - t) * (1 - t) * (1 - t);
const easeInCubic = t => t * t * t;
const easeInOutCubic = t => (t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2);
const easeOutBack = t => { const c1 = 1.70158, c3 = c1 + 1; return 1 + c3 * Math.pow(t - 1, 3) + c1 * Math.pow(t - 1, 2); };
function angDiff(a, b) { let d = (b - a) % TAU; if (d > PI) d -= TAU; else if (d < -PI) d += TAU; return d; }
const rand = (a, b, r = Math.random) => (b === undefined ? r() * (a === undefined ? 1 : a) : a + r() * (b - a));
const randi = (a, b) => a + Math.floor(Math.random() * (b - a + 1));
const chance = (p, r = Math.random) => r() < p;
const pick = (arr, r = Math.random) => arr[Math.floor(r() * arr.length)];
function gauss() { let u = 0, v = 0; while (u === 0) u = Math.random(); while (v === 0) v = Math.random(); return Math.sqrt(-2 * Math.log(u)) * Math.cos(TAU * v); }
function shuffle(a, r = Math.random) { for (let i = a.length - 1; i > 0; i--) { const j = Math.floor(r() * (i + 1)); const t = a[i]; a[i] = a[j]; a[j] = t; } return a; }
function weightedPick(items, w, rng = Math.random) {
  let total = 0; for (const it of items) total += Math.max(0, w(it));
  let r = rng() * total;
  for (const it of items) { r -= Math.max(0, w(it)); if (r <= 0) return it; }
  return items[items.length - 1];
}
const len = (x, y) => Math.sqrt(x * x + y * y);
let _uid = 1;
const uid = () => _uid++;
// ---------- seeded randomness (the daily experiment) ----------
// Each part of the game that decides the outcome draws from its own named sequence, seeded from the day, so one player
// killing an enemy a second earlier cannot shift anyone else's luck: the 5th power-up, the 12th measurement, the 3rd boss
// attack and the laws of wave 7 are the same for everyone. Cosmetic randomness (particles, shake, names) stays truly random.
function sfc32(a, b, c, d) { return () => { a |= 0; b |= 0; c |= 0; d |= 0; const t = (((a + b) | 0) + d) | 0; d = (d + 1) | 0; a = b ^ (b >>> 9); b = (c + (c << 3)) | 0; c = (c << 21) | (c >>> 11); c = (c + t) | 0; return (t >>> 0) / 4294967296; }; }
function seedGen(str) { const g = sfc32(fnv(str), fnv(str + '#1'), fnv(str + '#2'), fnv(str + '#3')); for (let i = 0; i < 15; i++) g(); return g; }
const Seeded = {
  on: false, seed: '', s: {},
  start(seed) { this.on = true; this.seed = seed; this.s = {}; },
  stop() { this.on = false; this.seed = ''; this.s = {}; },
  // a running sequence (the k-th draw of 'meas' is the same for everyone)
  g(name) {
    if (!this.on) return Math.random; if (this.s[name]) return this.s[name];
    const g = seedGen(this.seed + '|' + name), f = () => { f.n++; return g(); }; f.n = 0;
    return this.s[name] = f;
  },
  // how far along each sequence is, and getting back there (a continued daily run)
  counts() { return Object.fromEntries(Object.entries(this.s).map(([k, f]) => [k, f.n])); },
  replay(c) { if (this.on) for (const [k, n] of Object.entries(c || {})) { const f = this.g(k); while (f.n < n) f(); } },
  // a sequence that starts over every time (a wave's contents, however often it is looked at)
  fresh(name) { return this.on ? seedGen(this.seed + '|' + name) : Math.random; },
  r(name) { return this.g(name)(); },
};
// FNV-1a: small stable string hash (timeline ids, name seeds, save tags)
function fnv(s) { let h = 0x811c9dc5; for (let i = 0; i < s.length; i++) { h ^= s.charCodeAt(i); h = Math.imul(h, 0x01000193) >>> 0; } return h >>> 0; }
// seeded generator for things that must repeat (lead motifs, names)
function seeded(seed) { let s = seed >>> 0 || 1; return () => { s ^= s << 13; s >>>= 0; s ^= s >> 17; s ^= s << 5; s >>>= 0; return s / 4294967296; }; }

// Value noise for camera shake etc.
function noise1(x) {
  const i = Math.floor(x), f = x - i;
  const h = n => { const s = Math.sin(n * 127.1 + 311.7) * 43758.5453; return s - Math.floor(s); };
  const u = f * f * (3 - 2 * f);
  return lerp(h(i), h(i + 1), u) * 2 - 1;
}

// struct-of-arrays pool built from one field list ('x y vx flag:u id:i q:s'); kill() swaps the last one in
function Pool(max, spec) {
  const p = { n: 0, max, A: [] }, T = { u: Uint8Array, i: Int32Array, s: Int8Array };
  for (const f of spec.split(' ')) { const [name, t] = f.split(':'); p[name] = new (T[t] || Float32Array)(max); p.A.push(p[name]); }
  p.kill = i => { const n = --p.n; if (i < n) for (const a of p.A) a[i] = a[n]; };
  return p;
}

// ---------- formatting ----------
const SUP = { '0': '⁰', '1': '¹', '2': '²', '3': '³', '4': '⁴', '5': '⁵', '6': '⁶', '7': '⁷', '8': '⁸', '9': '⁹', '-': '⁻', '+': '⁺' };
const supNum = n => String(n).split('').map(c => SUP[c] || c).join('');
const fmtInt = n => Math.floor(n).toLocaleString('en-US');
// odds from log10(probability) (<= 0)
function fmtOddsLog(log10p) {
  const e = -log10p;
  if (e < 0.0001) return 'certain';
  if (e < 6) { const v = Math.pow(10, e); return '1 in ' + (v < 10 ? v.toFixed(1) : fmtInt(Math.round(v))); }
  const ex = Math.floor(e); const m = Math.pow(10, e - ex);
  return '1 in ' + m.toFixed(1) + '×10' + supNum(ex);
}
function fmtPct(p) {
  if (p >= 0.995) return (p * 100).toFixed(0) + '%';
  if (p >= 0.1) return (p * 100).toFixed(1) + '%';
  if (p >= 0.001) return (p * 100).toFixed(2) + '%';
  return (p * 100).toExponential(1) + '%';
}
function gcd(a, b) { while (b) { const t = b; b = a % b; a = t; } return a; }
function fmtFrac(p) { // nice fraction for powers of 2 etc.
  for (const d of [2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 32, 64, 128, 256]) {
    const n = Math.round(p * d);
    if (n > 0 && Math.abs(n / d - p) < 1e-6) { const g = gcd(n, d); return (n / g) + '/' + (d / g); }
  }
  return fmtPct(p);
}
function fmtTime(s) { s = Math.max(0, Math.floor(s)); const m = Math.floor(s / 60); const r = s % 60; return m + ':' + String(r).padStart(2, '0'); }
function fmtSplit(s, sign) { // 1:23.4 / +0.8 / −1:02.3
  const neg = s < 0; s = Math.abs(s);
  const m = Math.floor(s / 60), r = s - m * 60;
  const body = m ? m + ':' + r.toFixed(1).padStart(4, '0') : r.toFixed(1);
  return (sign ? (neg ? '−' : '+') : neg ? '−' : '') + body;
}
const ketBits = (b, n) => n <= 0 ? '|0⟩' : '|' + b.toString(2).padStart(n, '0').split('').reverse().join('') + '⟩';

// ---------- colour ----------
// Domain colouring of the wavefunction phase: arg ψ → hue. Palettes can be swapped (colour-blind modes, cosmetics).
const PHASE_DEFAULT = [[76, 242, 255], [255, 207, 74], [255, 63, 180], [125, 92, 255]];
let PHASE_STOPS = PHASE_DEFAULT.map(c => c.slice()), PHASE_FLAT = false;
// the colour a fraction u of the way round a wheel of colours, blended or flat
function wheelRGB(stops, flat, u) {
  const n = stops.length, t = u * n, i = Math.floor(t + 1e-9) % n, f = flat ? 0 : t - Math.floor(t);
  const a = stops[i], b = stops[(i + 1) % n];
  const s = f * f * (3 - 2 * f);
  return [a[0] + (b[0] - a[0]) * s, a[1] + (b[1] - a[1]) * s, a[2] + (b[2] - a[2]) * s];
}
const phaseRGB = phi => wheelRGB(PHASE_STOPS, PHASE_FLAT, (((phi % TAU) + TAU) % TAU) / TAU);
const PHASE_N = 32;
const phaseIndex = phi => Math.round(((((phi % TAU) + TAU) % TAU) / TAU) * PHASE_N) % PHASE_N;
const rgbStr = c => `rgb(${c[0] | 0},${c[1] | 0},${c[2] | 0})`;
const hex3 = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16)); // '#4cf2ff' to [76, 242, 255]
const hexStr = c => '#' + c.map(v => clamp(Math.round(v), 0, 255).toString(16).padStart(2, '0')).join('');
const rgba = (c, a) => `rgba(${c[0] | 0},${c[1] | 0},${c[2] | 0},${a})`;
const colourGap = (a, b) => { const m = (a[0] + b[0]) / 2, [r, g, l] = a.map((v, i) => (v - b[i]) ** 2); return Math.sqrt((2 + m / 256) * r + 4 * g + (2 + (255 - m) / 256) * l); }; // how different two colours look, 0 to about 765
const mixRGB = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];

// Named colours (classical matter is warm; the wavefunction owns the rainbow).
const COL_DEFAULT = {
  white: [255, 255, 255], chalk: [236, 231, 255], dim: [154, 147, 196],
  red: [255, 59, 85], orange: [255, 138, 40], amber: [255, 186, 72], yellow: [255, 232, 110],
  pink: [255, 96, 200], ice: [140, 212, 255], violet: [176, 128, 255], green: [96, 255, 156],
  coral: [255, 112, 92], blue: [90, 140, 255], gold: [255, 207, 74], cyan: [76, 242, 255],
  magenta: [255, 63, 180], grid: [62, 50, 128], gridHot: [150, 128, 255], void: [12, 10, 24],
  black: [0, 0, 0], blood: [200, 20, 50],
};
// Jobs that a palette from the cabinet may recolour. Without one, each is the named colour it always was:
//   fx superposition effects (perfect fold, respawn, shield)   mark halos and rings on special cats   focus, dot the focus ring and hit dot
//   hud, hud2 the HUD's two accents (fine, careful; red stays red)   power     power-ups (the coherence snowflake is always ice)
const ROLES = { fx: 'cyan', mark: 'gold', focus: 'cyan', dot: [255, 243, 107], hud: COL_DEFAULT.cyan, hud2: COL_DEFAULT.gold, power: 'gold' };
const roleRGB = (look, k, named = COL_DEFAULT) => (look && (look[k] || k === 'dot' && look.focus)) || (typeof ROLES[k] === 'string' ? named[ROLES[k]] : ROLES[k]);
const COL = {}; for (const k in COL_DEFAULT) COL[k] = COL_DEFAULT[k].slice();
// Colour-vision modes remap the named hazards and the phase wheel. Shapes and outlines carry meaning too.
const CB_MODES = {
  off: null,
  deutan: { phase: [[86, 180, 233], [240, 228, 66], [230, 120, 20], [204, 121, 167]], col: { red: [255, 110, 20], coral: [255, 140, 60], green: [60, 200, 255], orange: [255, 190, 40], pink: [220, 130, 200], magenta: [204, 121, 167], cyan: [86, 180, 233], blood: [230, 90, 0] } },
  protan: { phase: [[86, 180, 233], [240, 228, 66], [255, 150, 30], [180, 140, 255]], col: { red: [255, 170, 0], coral: [255, 200, 80], green: [70, 170, 255], orange: [255, 220, 90], pink: [200, 160, 255], magenta: [180, 140, 255], blood: [255, 150, 0] } },
  tritan: { phase: [[0, 220, 200], [255, 90, 140], [230, 60, 60], [150, 150, 255]], col: { gold: [255, 120, 160], yellow: [255, 150, 170], amber: [255, 110, 120], ice: [0, 210, 190], blue: [0, 170, 160], cyan: [0, 220, 200], violet: [255, 140, 220] } },
  contrast: { phase: [[120, 255, 255], [255, 240, 120], [255, 110, 220], [180, 160, 255]], col: { red: [255, 40, 40], grid: [40, 34, 80], chalk: [255, 255, 255], dim: [200, 196, 230] } },
};
// Palette: [0..PHASE_N) phase hues, then named colours. Rebuilt in place when the palette changes.
const PAL = [], PAL_CSS = [], PI_ = {};
// TONES[ci]: what goes with colour ci in a drawing of several colours: itself, then the palette's own colour that stands out most next to
// it, then the one that stands out most next to both. A dark one counts for less, because it is hard to see on the background
const TONES = [];
function buildTones() {
  const n = PHASE_STOPS.length, at = PHASE_STOPS.map((_, i) => Math.ceil(i * PHASE_N / n)), lit = c => clamp((c[0] * 0.3 + c[1] * 0.59 + c[2] * 0.11) / 100, 0.4, 1);
  const best = used => at.reduce((b, i) => { const g = Math.min(...used.map(j => colourGap(PAL[i], PAL[j]))) * lit(PAL[i]); return g > b[0] ? [g, i] : b; }, [-1, 0])[1];
  TONES.length = 0; PAL.forEach((_, ci) => { const a = best([ci]); TONES.push([ci, a, best([ci, a])]); });
}
function buildPalette(mode, look) { // look: a palette from the cabinet
  const m = CB_MODES[mode] || null;
  PHASE_STOPS = ((look && look.stops) || (m && m.phase) || PHASE_DEFAULT).map(c => c.slice());
  PHASE_FLAT = !!(look && look.flat);
  for (const k in COL_DEFAULT) COL[k] = ((m && m.col && m.col[k]) || COL_DEFAULT[k]).slice();
  for (const k in ROLES) COL[k] = roleRGB(look, k, COL).slice();
  PAL.length = 0;
  for (let i = 0; i < PHASE_N; i++) PAL.push(phaseRGB((i / PHASE_N) * TAU));
  for (const k of Object.keys(COL)) { PI_[k] = PAL.length; PAL.push(COL[k]); }
  PAL_CSS.length = 0; for (const c of PAL) PAL_CSS.push(rgbStr(c)); buildTones();
  spriteCache.clear();
}

// ---------- sprites ----------
const spriteCache = new Map();
buildPalette('off');
function makeCanvas(w, h) { const c = document.createElement('canvas'); c.width = Math.max(1, w | 0); c.height = Math.max(1, h | 0); return c; }
function cached(key, w, h, paint) { let c = spriteCache.get(key); if (c) return c; c = makeCanvas(w, h); paint(c.getContext('2d'), w, h); spriteCache.set(key, c); return c; }
function radial(x, r, stops) { const g = x.createRadialGradient(r, r, 0, r, r, r); for (const [o, c] of stops) g.addColorStop(o, c); x.fillStyle = g; x.fillRect(0, 0, r * 2, r * 2); }
const glowSprite = (ci, size = 64) => cached('g' + ci + ':' + size, size, size, (x, s) => { const rgb = PAL[ci]; radial(x, s / 2, [[0, 'rgba(255,255,255,1)'], [0.16, rgba(rgb, 1)], [0.42, rgba(rgb, 0.32)], [1, rgba(rgb, 0)]]); });
const softSprite = (ci, size = 64) => cached('s' + ci + ':' + size, size, size, (x, s) => { const rgb = PAL[ci]; radial(x, s / 2, [[0, rgba(rgb, 0.9)], [0.5, rgba(rgb, 0.25)], [1, rgba(rgb, 0)]]); });
// soft sprite for an arbitrary colour (quantised so slowly changing theme colours do not flood the cache)
function rgbSprite(rgb, a0 = 0.9, a1 = 0.25) {
  const q = rgb.map(v => Math.round(v / 12) * 12);
  return cached('r' + q.join(',') + ':' + a0, 64, 64, (x, s) => radial(x, s / 2, [[0, rgba(q, a0)], [0.5, rgba(q, a1)], [1, rgba(q, 0)]]));
}
// additive glow: the single most repeated drawing pattern in the game
function halo(ctx, ci, x, y, r, a = 1, sprite = softSprite) {
  const op = ctx.globalCompositeOperation, ga = ctx.globalAlpha;
  ctx.globalCompositeOperation = 'lighter'; ctx.globalAlpha = ga * a;
  ctx.drawImage(sprite(ci, r > 60 ? 128 : 64), x - r, y - r, r * 2, r * 2);
  ctx.globalAlpha = ga; ctx.globalCompositeOperation = op;
}
// Enemy bullet: halo + coloured ring + white core. Ring radius = 0.23*size. Outline modes for readability.
const EB_RING = 0.23;
function bulletSprite(ci, kind) {
  const ol = (typeof Settings !== 'undefined' && Settings.bulletOutline) || 'off';
  return cached('b' + ci + ':' + kind + ':' + ol, 96, 96, (x, size) => {
    const rgb = PAL[ci], r = size / 2, R0 = size * EB_RING;
    radial(x, r, [[0.15, rgba(rgb, 0.65)], [0.45, rgba(rgb, 0.22)], [1, rgba(rgb, 0)]]);
    x.translate(r, r);
    const body = () => {
      x.beginPath();
      if (kind === 1) x.ellipse(0, 0, R0 * 1.7, R0 * 0.75, 0, 0, TAU);
      else if (kind === 3) { for (let i = 0; i < 16; i++) { const a = (i / 16) * TAU, rr = (i % 2 ? 0.72 : 1) * R0 * 1.15; x.lineTo(Math.cos(a) * rr, Math.sin(a) * rr); } x.closePath(); }
      else x.arc(0, 0, R0, 0, TAU);
    };
    if (ol !== 'off') { body(); x.lineWidth = size * 0.07; x.strokeStyle = ol === 'dark' ? 'rgba(0,0,0,.95)' : 'rgba(255,255,255,.95)'; x.stroke(); }
    body(); x.fillStyle = rgbStr(rgb); x.fill();
    if (!kind || kind === 2) { x.lineWidth = size * 0.02; x.strokeStyle = 'rgba(255,255,255,.7)'; x.stroke(); }
    x.beginPath();
    if (kind === 1) x.ellipse(0, 0, R0 * 1.7 * 0.58, R0 * 0.75 * 0.58, 0, 0, TAU);
    else x.arc(0, 0, R0 * (kind === 2 ? 0.62 : kind === 3 ? 0.5 : 0.55), 0, TAU);
    x.fillStyle = '#fff'; x.fill();
  });
}

// ---------- the cat (original design: a box-headed cat) ----------
// variant: 0 open eyes, 1 blink, 2 dead (×× eyes), 3 happy (^^). The designs are in 01c_cabinet, with what each of their parts means.
let CAT_SKIN = 'classic';
function catSprite(ci, variant, skin = CAT_SKIN, bare = false) { // bare: without the parts that drawCat moves
  return cached('cat' + ci + ':' + variant + ':' + skin + (bare ? ':bare' : ''), 192, 192, (x, S) => {
    const rgb = PAL[ci], K = CAT_SKINS[skin] || CAT_SKINS.classic, L = !bare && K.live || {}, part = f => { if (f) { x.save(); f(x, rgb, variant, null, 0, null); x.restore(); } };
    x.translate(S / 2, S / 2); x.scale(S / 100, S / 100); x.translate(-50, -52);
    x.lineJoin = 'round'; x.lineCap = 'round';
    if (K.custom) { K.custom(x, rgb, variant, ci); return; }
    part(L.back); part(K.back);
    x.save(); if (K.fit) { const [k, cx, cy] = K.fit; x.translate(cx, cy); x.scale(k, k); x.translate(-cx, -cy); }
    part(L.behind); part(K.behind);
    const outline = K.outline || catOutline;
    if (K.cut) { x.save(); x.beginPath(); x.rect(-40, -40, 180, 40 + K.cut); x.clip(); }
    // the glow stays outside the outline, so the inside is one clean shape
    x.save(); outline(x); x.rect(-40, -40, 180, 190); x.clip('evenodd'); for (const [w, a] of [[19, 0.06], [13, 0.09], [8, 0.12]]) { outline(x); x.strokeStyle = rgba(rgb, a); x.lineWidth = w; x.stroke(); } x.restore();
    const f = K.fill ?? 0.18, g = x.createLinearGradient(0, 14, 0, 84); g.addColorStop(0, rgba(rgb, f * (K.fade ? 1.5 : 0.7))); g.addColorStop(1, rgba(rgb, f * (K.fade ? 0.1 : 1.5)));
    outline(x); x.fillStyle = K.fillCol || g; x.fill();
    part(K.under);
    if (K.line !== false) { outline(x); x.strokeStyle = rgbStr(rgb); x.lineWidth = 4.2; x.stroke(); }
    if (K.ears !== false) { x.beginPath(); for (const m of [0, 1]) { (K.ears || [[25, 21], [23.5, 34], [34, 31]]).forEach(([a, b], i) => x[i ? 'lineTo' : 'moveTo'](m ? 100 - a : a, b)); x.closePath(); } x.fillStyle = rgba(rgb, 0.55); x.fill(); }
    if (K.face !== false) catFace(x, rgb, variant);
    if (K.whiskers !== false) {
      x.beginPath(); for (const [a, b, c, d] of K.whiskers || [[30, 64, 4, 59], [30, 67, 4, 68], [31, 70, 7, 77]]) { x.moveTo(a, b); x.lineTo(c, d); x.moveTo(100 - a, b); x.lineTo(100 - c, d); }
      x.strokeStyle = rgba(rgb, 0.7); x.lineWidth = 1.6; x.stroke();
    }
    if (K.cut) x.restore();
    part(K.over); part(L.over); x.restore(); part(K.front);
  });
}
const luck = (a, b) => { const s = Math.sin(a * 127.1 + b * 311.7 + 7.3) * 43758.5453; return s - Math.floor(s); }; // chance, but the same for the same two numbers
// the small things every cat does, each in its own time: [does it blink, how far its head tilts, how deep it breathes]
function catIdle(t, id) {
  const T = 3.6 + luck(id, 1) * 1.8, u = t + luck(id, 2) * T, k = Math.floor(u / T), f = u - k * T, l = luck(id + 9, k), q = (f - 1.5) / 0.9;
  return [f < 0.13 || (l < 0.3 && f > 0.27 && f < 0.4), l > 0.6 && q > 0 && q < 1 ? (l > 0.8 ? 0.17 : -0.17) * Math.min(1, 4 * q, 4 * (1 - q)) : 0, 0.022 * Math.sin(t * 2.4 + id * 1.7)];
}
// a cat, s across, centred on (cx, cy). At time t it blinks, breathes and tilts its head, and the boss cats' moving parts move. Without a time it is the still picture.
// id tells the cats apart, so that chance falls differently for each one. look: where its eye turns, if it follows anything
const CALM = !!(window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches);
function drawCat(x, ci, variant, cx, cy, s, t = null, id = 0, look = null, skin = CAT_SKIN) {
  const K = CAT_SKINS[skin] || CAT_SKINS.classic, L = K.live;
  if (t === null || CALM) { x.drawImage(catSprite(ci, variant, skin), cx - s / 2, cy - s * 0.52, s, s); return; }
  const [blink, tilt, breath] = catIdle(t, id); if (blink && !variant) variant = 1;
  if (!L) { x.save(); x.translate(cx, cy + s * 0.3); x.rotate(tilt); x.scale(1 - breath * 0.6, 1 + breath); x.drawImage(catSprite(ci, variant, skin), -s / 2, -s * 0.82, s, s); x.restore(); return; } // it stands on its feet
  const rgb = PAL[ci], part = f => { if (f) { x.save(); if (K.fit) fit(); f(x, rgb, variant, t, id, look); x.restore(); } }, fit = () => { const [k, a, b] = K.fit; x.translate(a, b); x.scale(k, k); x.translate(-a, -b); };
  x.save(); x.translate(cx, cy - s * 0.02); x.scale(s / 100, s / 100); x.translate(-50, -52); x.lineJoin = x.lineCap = 'round';
  if (L.back) { x.save(); L.back(x, rgb, variant, t, id, look); x.restore(); }
  const w = L.sway && L.sway(t, id); if (w) { x.translate(50 + w[0], 54 + w[1]); x.rotate(w[2]); x.translate(-50, -54); }
  part(L.behind); x.drawImage(catSprite(ci, variant, skin, true), 0, 2, 100, 100); part(L.over); x.restore();
}
function catFace(x, rgb, variant) {
  x.fillStyle = '#fff'; x.strokeStyle = '#fff'; x.lineWidth = 3.4;
  if (variant === 0) {
    for (const ex of [37, 63]) {
      x.beginPath(); x.ellipse(ex, 53, 6.2, 8.6, 0, 0, TAU); x.fill();
      x.beginPath(); x.ellipse(ex, 53, 2.1, 6.4, 0, 0, TAU); x.fillStyle = rgbStr(mixRGB(rgb, [0, 0, 0], 0.45)); x.fill(); x.fillStyle = '#fff';
    }
  } else if (variant === 1) { x.beginPath(); x.moveTo(31, 54); x.lineTo(43, 54); x.moveTo(57, 54); x.lineTo(69, 54); x.stroke(); }
  else if (variant === 2) { x.beginPath(); for (const ex of [37, 63]) { x.moveTo(ex - 5.5, 48); x.lineTo(ex + 5.5, 59); x.moveTo(ex + 5.5, 48); x.lineTo(ex - 5.5, 59); } x.stroke(); }
  else { x.beginPath(); for (const ex of [37, 63]) { x.moveTo(ex - 6, 56); x.lineTo(ex, 49); x.lineTo(ex + 6, 56); } x.stroke(); }
  x.beginPath(); x.moveTo(47, 63); x.lineTo(53, 63); x.lineTo(50, 66.5); x.closePath(); x.fillStyle = rgbStr(rgb); x.fill();
  x.beginPath(); x.moveTo(50, 66.5); x.quadraticCurveTo(46, 71, 42.5, 69); x.moveTo(50, 66.5); x.quadraticCurveTo(54, 71, 57.5, 69);
  x.strokeStyle = rgba(rgb, 0.9); x.lineWidth = 2; x.stroke();
}
function catOutline(x) {
  x.beginPath(); x.moveTo(24, 82); x.quadraticCurveTo(18, 82, 18, 74); x.lineTo(18, 40); x.lineTo(24, 12); x.lineTo(40, 30); x.lineTo(60, 30);
  x.lineTo(76, 12); x.lineTo(82, 40); x.lineTo(82, 74); x.quadraticCurveTo(82, 82, 74, 82); x.closePath();
}

// ---------- tiny DOM helpers ----------
const $ = id => document.getElementById(id);
const STORE = { ok: null };
function store(key, val) {
  try {
    if (val === undefined) { const v = localStorage.getItem('qcat:' + key); return v == null ? null : JSON.parse(v); }
    if (val === null) localStorage.removeItem('qcat:' + key); else localStorage.setItem('qcat:' + key, JSON.stringify(val));
    STORE.ok = true;
  } catch (e) {
    // storage may be blocked (a private window, blocked site data) or full: say so, once
    if (val !== undefined && STORE.ok !== false) { STORE.ok = false; setTimeout(() => { if (typeof UI !== 'undefined' && UI.note) UI.note('Progress is not being saved', 'This browser is blocking storage (a private window, or site data turned off). Your run still works; use Settings › Export save to keep it.', 10000, { now: true }); }, 600); }
  }
  return null;
}
