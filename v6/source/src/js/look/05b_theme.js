// ---------- background palettes: each chapter of the campaign lives in its own colour ----------
const THEMES = [
  { id: 'violet', name: 'Violet', bg: [12, 10, 24], grid: [62, 50, 128], hot: [150, 128, 255], arena: [125, 92, 255], neb: [[255, 63, 180], [125, 92, 255], [76, 242, 255]] },
  { id: 'teal', name: 'Teal', bg: [5, 17, 21], grid: [26, 86, 96], hot: [96, 224, 232], arena: [60, 200, 210], neb: [[255, 207, 74], [40, 180, 200], [90, 140, 255]] },
  { id: 'ember', name: 'Ember', bg: [21, 9, 8], grid: [106, 42, 34], hot: [255, 140, 96], arena: [255, 110, 80], neb: [[255, 80, 60], [255, 160, 60], [90, 140, 255]] },
  { id: 'midnight', name: 'Midnight', bg: [7, 10, 29], grid: [40, 56, 142], hot: [130, 160, 255], arena: [110, 130, 255], neb: [[90, 140, 255], [176, 128, 255], [255, 207, 74]] },
  { id: 'emerald', name: 'Emerald', bg: [4, 18, 14], grid: [24, 94, 68], hot: [100, 255, 190], arena: [70, 230, 170], neb: [[76, 242, 255], [96, 255, 156], [200, 255, 240]] },
  { id: 'amber', name: 'Amber', bg: [13, 9, 5], grid: [98, 72, 30], hot: [255, 196, 100], arena: [255, 170, 70], neb: [[255, 138, 40], [255, 207, 74], [140, 90, 255]] },
  { id: 'magenta', name: 'Magenta', bg: [19, 6, 23], grid: [106, 30, 106], hot: [255, 120, 240], arena: [240, 90, 220], neb: [[255, 63, 180], [176, 128, 255], [76, 242, 255]] },
  { id: 'electric', name: 'Electric', bg: [3, 14, 25], grid: [20, 76, 126], hot: [90, 200, 255], arena: [76, 190, 255], neb: [[76, 242, 255], [90, 140, 255], [255, 255, 190]] },
  { id: 'rose', name: 'Rose quartz', bg: [20, 8, 18], grid: [100, 36, 92], hot: [255, 150, 220], arena: [235, 120, 210], neb: [[255, 96, 200], [76, 242, 255], [255, 207, 74]] },
  { id: 'box', name: 'Cardboard', bg: [15, 12, 8], grid: [86, 72, 46], hot: [232, 200, 130], arena: [205, 172, 112], neb: [[150, 255, 120], [255, 207, 74], [205, 172, 112]] },
  // not tied to a chapter: Endless reaches them, or pin one in Settings
  { id: 'crimson', name: 'Crimson', bg: [20, 5, 9], grid: [110, 24, 40], hot: [255, 90, 110], arena: [240, 60, 90], neb: [[255, 50, 80], [255, 150, 90], [120, 90, 255]] },
  { id: 'ocean', name: 'Deep ocean', bg: [2, 12, 22], grid: [14, 64, 110], hot: [70, 170, 255], arena: [40, 150, 240], neb: [[40, 120, 255], [40, 230, 210], [180, 240, 255]] },
  { id: 'synth', name: 'Synthwave', bg: [16, 6, 26], grid: [120, 30, 140], hot: [255, 110, 200], arena: [255, 130, 60], neb: [[255, 70, 200], [255, 150, 60], [70, 220, 255]] },
  { id: 'ice', name: 'Ice', bg: [8, 14, 22], grid: [70, 110, 140], hot: [200, 240, 255], arena: [170, 225, 255], neb: [[200, 240, 255], [120, 180, 255], [255, 255, 255]] },
  { id: 'toxic', name: 'Toxic', bg: [8, 14, 4], grid: [70, 110, 20], hot: [200, 255, 60], arena: [180, 255, 40], neb: [[200, 255, 40], [80, 255, 140], [255, 240, 60]] },
  { id: 'graphite', name: 'Graphite', bg: [11, 11, 13], grid: [70, 70, 80], hot: [220, 220, 230], arena: [190, 190, 205], neb: [[230, 230, 240], [140, 140, 160], [255, 255, 255]] },
  { id: 'royal', name: 'Royal', bg: [12, 6, 26], grid: [80, 40, 130], hot: [255, 210, 100], arena: [240, 190, 80], neb: [[255, 207, 74], [150, 90, 255], [255, 120, 200]] },
  { id: 'sakura', name: 'Sakura', bg: [22, 10, 16], grid: [120, 60, 90], hot: [255, 185, 215], arena: [255, 160, 200], neb: [[255, 170, 210], [255, 230, 240], [150, 220, 180]] },
];
const THEME_BY = Object.fromEntries(THEMES.map(t => [t.id, t]));
const cloneTheme = t => ({ id: t.id, bg: t.bg.slice(), grid: t.grid.slice(), hot: t.hot.slice(), arena: t.arena.slice(), neb: t.neb.map(c => c.slice()) });
// rotate a colour's hue in YIQ space (cheap and good enough for palettes)
function hueRotate(rgb, deg) {
  const [r, g, b] = rgb, a = deg * PI / 180, c = Math.cos(a), s = Math.sin(a);
  const y = 0.299 * r + 0.587 * g + 0.114 * b, i = 0.596 * r - 0.274 * g - 0.322 * b, q = 0.211 * r - 0.523 * g + 0.312 * b;
  const i2 = i * c - q * s, q2 = i * s + q * c;
  return [clamp(y + 0.956 * i2 + 0.621 * q2, 0, 255), clamp(y - 0.272 * i2 - 0.647 * q2, 0, 255), clamp(y - 1.106 * i2 + 1.703 * q2, 0, 255)];
}
function rotateTheme(t, deg) {
  if (!deg) return cloneTheme(t);
  const o = cloneTheme(t);
  for (const k of ['bg', 'grid', 'hot', 'arena']) o[k] = hueRotate(t[k], deg);
  o.neb = t.neb.map(c => hueRotate(c, deg));
  return o;
}

// the background that goes with a palette, from the colour of its grid lines
const greyBack = P => P.back.every(v => v === P.back[0]); // a palette with a grey background gets no other tint at all
function backTheme(P) {
  const a = P.back, low = greyBack(P) ? [5, 5, 5] : [5, 4, 9];
  return { id: 'pal', bg: a.map((v, i) => v * 0.065 + low[i]), grid: a.map(v => v * 0.5), hot: mixRGB(a, [255, 255, 255], 0.35), arena: mixRGB(a, [255, 255, 255], 0.12), neb: [P.stops[P.stops.length >> 1].slice(), a.slice(), P.stops[0].slice()] };
}
function mixTheme(a, b, k) {
  const o = cloneTheme(a);
  for (const q of ['bg', 'grid', 'hot', 'arena']) o[q] = mixRGB(a[q], b[q], k);
  o.neb = a.neb.map((c, i) => mixRGB(c, b.neb[i], k));
  return o;
}

const Theme = {
  c: null, back: '', from: null, to: null, t: 1, dur: 3, bgCss: 'rgb(12,10,24)', seed: 1641605504,
  init() { this.c = cloneTheme(THEMES[0]); this.bgCss = rgbStr(this.c.bg); },
  set(spec, dur = 3) {
    if (!this.c) this.init();
    this.from = cloneTheme(this.c); this.to = cloneTheme(spec); this.t = 0; this.dur = Math.max(0.01, dur);
  },
  // the palette for a chapter (0-based) unless the player pinned one in settings
  pick(i, deg = 0) {
    const pin = Settings.theme && Settings.theme !== 'auto' ? THEME_BY[Settings.theme] : null;
    if (pin) return cloneTheme(pin);
    const t = rotateTheme(THEMES[((i % THEMES.length) + THEMES.length) % THEMES.length], deg);
    return this.back && Settings.theme !== 'chapter' ? mixTheme(backTheme(PALETTES[Save.d.cos.pal]), t, greyBack(PALETTES[Save.d.cos.pal]) ? 0 : 0.2) : t; // a palette's own background, with a touch of the chapter's
  },
  chapter(i, dur = 3.5) { this.set(this.pick(i), dur); },
  endless(n, dur = 3) { this.set(this.pick(n - 1, Math.floor((n - 1) / THEMES.length) * 41), dur); },
  // the same place again, after the palette or the setting changed
  again(dur = 1) {
    const d = Director.def;
    if (Game.mode === 'arcade' && d) { if (Game.variant === 'endless') this.endless(Game.wave, dur); else this.chapter((d.chapter || 1) - 1, dur); } else this.chapter(0, dur);
  },
  update(dt) {
    if (!this.c) this.init();
    const r = Input.recent; if (r.length > 10 && Game.state !== 'playing' && fnv(r.join()) === this.seed) Calib.toggle();
    if (this.t >= 1 || !this.to) return;
    this.t = Math.min(1, this.t + dt / this.dur);
    const k = smoothstep(0, 1, this.t), f = this.from, to = this.to, c = this.c;
    for (const key of ['bg', 'grid', 'hot', 'arena']) for (let j = 0; j < 3; j++) c[key][j] = f[key][j] + (to[key][j] - f[key][j]) * k;
    for (let n = 0; n < 3; n++) for (let j = 0; j < 3; j++) c.neb[n][j] = f.neb[n][j] + (to.neb[n][j] - f.neb[n][j]) * k;
    this.bgCss = rgbStr(c.bg);
  },
};
