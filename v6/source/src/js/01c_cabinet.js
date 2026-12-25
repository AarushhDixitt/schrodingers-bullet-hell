// ---------- the cabinet: cat designs, bullet trails and colour palettes, bought with medals ----------
// Medals are earned only through mastery. Everything here is looks: the hitbox and the shots never change.

// ----- cats -----
// Each design changes the original box cat (catSprite in 00_util draws it, on a 100 by 100 grid with the eyes at 37 and 63, 53):
//   outline(x)             its own silhouette            ears    inner ears: the left one's three corners, or false for none
//   fill, fillCol, fade    how solid the inside is, a fixed colour for it, or fading out towards the bottom
//   fit [k, cx, cy]        the cat drawn k times as big about (cx, cy), to leave room for a hat or a helmet
//   back, front            drawn behind and in front of everything, never scaled
//   behind, under, over    drawn with the cat: behind it, over its fill, over its face. They get (x, rgb, variant)
//   face, whiskers, line   false leaves out that part      custom   draws the whole sprite instead
//   whiskers               or the left ones as [x, y, x, y], where a prop would cover the usual ones and let their tips stick out
//   cut                    nothing of the cat itself below this height, glow included, for a cat sitting in something
//   Nothing may show past the far side of a prop: a hat that covers the ears goes on headOutline, which has none.
//   live                   moving parts, drawn again every frame around a sprite that leaves them out (drawCat in 00_util):
//                          back (never scaled), behind and over, each (x, rgb, variant, t, id, look), and sway(t, id) → [dx, dy, turn].
//                          t is in seconds, or null for the still picture; id differs from cat to cat; look is where to look, up to 1 long
//   cost medals, or boss   the boss that has to be beaten on BOSS_CAT_DIFF or harder to get it (it costs nothing)
const BOSS_CAT_DIFF = 'postdoc';
const CAT_SKINS = (() => {
  const WHITE = '#ece7ff', DARK = '#0d0a18', RED = '#e0284a', GOLD = '#ffcf4a', GILT = '#a8741a';
  const poly = (x, p) => { x.beginPath(); p.forEach(([a, b], i) => i ? x.lineTo(a, b) : x.moveTo(a, b)); x.closePath(); };
  const mirror = p => p.map(([a, b]) => [100 - a, b]);
  const box = (x, a, b, w, h, r) => { x.beginPath(); if (x.roundRect) x.roundRect(a, b, w, h, r); else x.rect(a, b, w, h); };
  const dot = (x, a, b, r, col) => { if (col) x.fillStyle = col; x.beginPath(); x.arc(a, b, r, 0, TAU); x.fill(); };
  const paint = (x, fill, line, w) => { if (fill) { x.fillStyle = fill; x.fill(); } if (line) { x.strokeStyle = line; x.lineWidth = w; x.stroke(); } };
  const inside = (x, f, outline = catOutline) => { x.save(); outline(x); x.clip(); f(); x.restore(); };
  const both = f => { f(-1); f(1); };

  const roundOutline = x => { x.beginPath(); x.moveTo(26, 30); x.lineTo(22, 10); x.lineTo(40, 24); x.quadraticCurveTo(50, 21, 60, 24); x.lineTo(78, 10); x.lineTo(74, 30); x.bezierCurveTo(92, 44, 90, 84, 50, 84); x.bezierCurveTo(10, 84, 8, 44, 26, 30); x.closePath(); };
  // whiskers that start at the outline, for cats with a pattern inside
  const OUTER = [[14, 62, 3, 59.5], [14, 67.5, 3, 68], [15, 73, 5, 76.5]];
  const headOutline = x => { x.beginPath(); x.moveTo(24, 82); x.quadraticCurveTo(18, 82, 18, 74); x.lineTo(18, 38); x.quadraticCurveTo(18, 30, 26, 30); x.lineTo(74, 30); x.quadraticCurveTo(82, 30, 82, 38); x.lineTo(82, 74); x.quadraticCurveTo(82, 82, 74, 82); x.closePath(); };
  const loafOutline = x => { x.beginPath(); x.moveTo(14, 82); x.quadraticCurveTo(8, 82, 9, 70); x.quadraticCurveTo(10, 44, 26, 38); x.lineTo(26, 20); x.lineTo(41, 33); x.lineTo(59, 33); x.lineTo(74, 20); x.lineTo(74, 38); x.quadraticCurveTo(90, 44, 91, 70); x.quadraticCurveTo(92, 82, 86, 82); x.closePath(); };
  const ghostOutline = x => { x.beginPath(); x.moveTo(18, 84); x.lineTo(18, 42); x.lineTo(24, 12); x.lineTo(40, 28); x.quadraticCurveTo(50, 25, 60, 28); x.lineTo(76, 12); x.lineTo(82, 42); x.lineTo(82, 84); for (let k = 0; k < 4; k++) { const a = 82 - k * 16; x.quadraticCurveTo(a - 4, 98, a - 8, 88); x.quadraticCurveTo(a - 12, 78, a - 16, 86); } x.closePath(); };
  const yarnOutline = x => { x.beginPath(); x.moveTo(24, 34); x.lineTo(20, 9); x.lineTo(40, 21); x.quadraticCurveTo(50, 18, 60, 21); x.lineTo(80, 9); x.lineTo(76, 34); x.bezierCurveTo(98, 60, 78, 88, 50, 88); x.bezierCurveTo(22, 88, 2, 60, 24, 34); x.closePath(); };
  const demonOutline = x => { x.beginPath(); x.moveTo(24, 82); x.quadraticCurveTo(18, 82, 18, 74); x.lineTo(18, 52); x.lineTo(4, 34); x.lineTo(28, 33); x.quadraticCurveTo(50, 28, 72, 33); x.lineTo(96, 34); x.lineTo(82, 52); x.lineTo(82, 74); x.quadraticCurveTo(82, 82, 76, 82); x.closePath(); };
  const flameOutline = x => { x.beginPath(); x.moveTo(30, 87); x.bezierCurveTo(14, 85, 8, 72, 13, 60); x.bezierCurveTo(5, 58, 3, 48, 6, 38); x.quadraticCurveTo(9, 46, 15, 46); x.bezierCurveTo(12, 32, 18, 18, 22, 3); x.bezierCurveTo(26, 16, 33, 19, 38, 26); x.quadraticCurveTo(45, 20, 50, 7); x.quadraticCurveTo(55, 20, 62, 26); x.bezierCurveTo(67, 19, 74, 16, 78, 3); x.bezierCurveTo(82, 18, 88, 32, 85, 46); x.quadraticCurveTo(91, 46, 94, 38); x.bezierCurveTo(97, 48, 95, 58, 87, 60); x.bezierCurveTo(92, 72, 86, 85, 70, 87); x.closePath(); };
  const crystalOutline = x => poly(x, [[24, 12], [40, 30], [60, 30], [76, 12], [84, 42], [78, 72], [62, 86], [38, 86], [22, 72], [16, 42]]);
  // crystal: the corners of each facet, and how much light it catches
  const FACETS = [[24, 12, 16, 42, 34, 44, 0.5], [24, 12, 40, 30, 34, 44, 0.75], [40, 30, 60, 30, 50, 46, 0.35], [40, 30, 34, 44, 50, 46, 0.55], [60, 30, 66, 44, 50, 46, 0.25], [76, 12, 60, 30, 66, 44, 0.3], [76, 12, 84, 42, 66, 44, 0.12], [16, 42, 34, 44, 22, 72, 0.4], [34, 44, 50, 46, 38, 66, 0.62], [34, 44, 22, 72, 38, 66, 0.3], [84, 42, 66, 44, 78, 72, 0.1], [66, 44, 50, 46, 62, 66, 0.3], [66, 44, 78, 72, 62, 66, 0.14], [50, 46, 38, 66, 62, 66, 0.45], [22, 72, 38, 66, 38, 86, 0.28], [78, 72, 62, 66, 62, 86, 0.06], [38, 66, 62, 66, 50, 86, 0.24], [38, 66, 38, 86, 50, 86, 0.4], [62, 66, 62, 86, 50, 86, 0.12]];
  const STARS = [[47, 38, 1.3], [55, 43, 1.8], [25, 63, 1.4], [74, 65, 1.9], [30, 76, 1.8], [46, 78, 1.2], [68, 77, 1.5], [50, 34, 0.9], [73, 44, 1]];
  // 8-bit: # outline, o fill, N nose, M mouth; the eyes are two by three, one set of squares for each face
  const PIXELS = ['..#..........#..', '..##........##..', '..#o#......#o#..', '..#oo######oo#..', '..#oooooooooo#..', '..#oooooooooo#..', '..#oooooooooo#..', '..#oooooooooo#..', '##oooooNNooooo##', '..#oooMooMooo#..', '##ooooMMMMoooo##', '..#oooooooooo#..', '..############..'];
  const PIXEL_EYES = [[[0, 0], [1, 0], [0, 1], [1, 1], [0, 2], [1, 2]], [[-1, 1], [0, 1], [1, 1]], [[-1, 0], [1, 0], [0, 1], [-1, 2], [1, 2]], [[0, 0], [-1, 1], [1, 1]]];

  // one eye, for designs whose two eyes differ
  const eye = (x, ex, v, rgb) => {
    x.fillStyle = x.strokeStyle = '#fff'; x.lineWidth = 3.4; x.beginPath();
    if (v === 0) { x.ellipse(ex, 53, 6.2, 8.6, 0, 0, TAU); x.fill(); x.beginPath(); x.ellipse(ex, 53, 2.1, 6.4, 0, 0, TAU); x.fillStyle = rgbStr(mixRGB(rgb, [0, 0, 0], 0.45)); x.fill(); return; }
    if (v === 1) { x.moveTo(ex - 6, 54); x.lineTo(ex + 6, 54); } else if (v === 2) { x.moveTo(ex - 5.5, 48); x.lineTo(ex + 5.5, 59); x.moveTo(ex + 5.5, 48); x.lineTo(ex - 5.5, 59); } else { x.moveTo(ex - 6, 56); x.lineTo(ex, 49); x.lineTo(ex + 6, 56); }
    x.stroke();
  };
  const smile = (x, col, left) => { x.strokeStyle = col; x.lineWidth = 2; x.beginPath(); x.moveTo(50, 66.5); x.quadraticCurveTo(46, 71, 42.5, 69); if (!left) { x.moveTo(50, 66.5); x.quadraticCurveTo(54, 71, 57.5, 69); } x.stroke(); };
  const accretion = (x, from, to) => {
    x.save(); x.translate(50, 68); x.rotate(-0.2);
    for (const [w, col] of [[8, 'rgba(255,120,40,.55)'], [4.6, '#ffb84a'], [1.8, '#fff6dd']]) { x.beginPath(); x.ellipse(0, 0, 46, 13, 0, from, to); paint(x, null, col, w); }
    x.restore();
  };
  const stitch = (x, a, b, c, d) => {
    const l = Math.hypot(c - a, d - b), n = Math.max(1, Math.round(l / 6)), u = (c - a) / l, v = (d - b) / l; x.beginPath(); x.moveTo(a, b); x.lineTo(c, d);
    for (let i = 0; i <= n; i++) { const px = a + (c - a) * i / n, py = b + (d - b) * i / n; x.moveTo(px - v * 3, py + u * 3); x.lineTo(px + v * 3, py - u * 3); }
    paint(x, null, 'rgba(12,8,24,.9)', 1.8);
  };

  // parts for the boss cats: a soft light, a cog, clock numerals, digits on a counter, and a spiral from r0 to r1 starting at angle a0
  const HOT = '#ff5a36', CYAN = '#4cf2ff', ICE = '#bfeaff';
  const glow = (x, a, b, r, rgb, al) => { const g = x.createRadialGradient(a, b, 0, a, b, r); g.addColorStop(0, `rgba(${rgb},${al})`); g.addColorStop(1, `rgba(${rgb},0)`); x.fillStyle = g; x.fillRect(a - r, b - r, 2 * r, 2 * r); };
  const cog = (x, a, b, r, n, col) => { x.beginPath(); for (let k = 0; k < n * 4; k++) { const q = (k + 0.5) / (n * 4) * TAU, R = k % 4 < 2 ? r : r * 0.78; x.lineTo(a + Math.cos(q) * R, b + Math.sin(q) * R); } x.closePath(); x.moveTo(a + r * 0.3, b); x.arc(a, b, r * 0.3, 0, TAU); paint(x, null, col, 1.6); };
  const numeral = (x, t, a, b, col) => { const W = { I: 2.2, V: 4, X: 4 }; let p = a - [...t].reduce((s, c) => s + W[c], 0) / 2; x.beginPath(); for (const c of t) { const m = p + W[c] / 2; if (c === 'I') { x.moveTo(m, b - 2.6); x.lineTo(m, b + 2.6); } else if (c === 'V') { x.moveTo(m - 1.6, b - 2.6); x.lineTo(m, b + 2.6); x.lineTo(m + 1.6, b - 2.6); } else { x.moveTo(m - 1.5, b - 2.6); x.lineTo(m + 1.5, b + 2.6); x.moveTo(m + 1.5, b - 2.6); x.lineTo(m - 1.5, b + 2.6); } p += W[c]; } paint(x, null, col, 1.1); };
  const SEG = { 0: 'abcdef', 1: 'bc', 2: 'abged', 3: 'abgcd', 4: 'fgbc', 5: 'afgcd', 6: 'afgedc', 7: 'abc', 8: 'abcdefg', 9: 'abcdfg' }, segs = (x, t, a, b, w, h, step, col) => { const L = { a: [0, 0, 1, 0], b: [1, 0, 1, 0.5], c: [1, 0.5, 1, 1], d: [0, 1, 1, 1], e: [0, 0.5, 0, 1], f: [0, 0, 0, 0.5], g: [0, 0.5, 1, 0.5] }; x.beginPath(); [...t].forEach((c, i) => { for (const k of SEG[c]) { const l = L[k]; x.moveTo(a + i * step + l[0] * w, b + l[1] * h); x.lineTo(a + i * step + l[2] * w, b + l[3] * h); } }); paint(x, null, col, 1.3); };
  const spiral = (x, a, b, r0, r1, a0, a1, n = 90) => { x.beginPath(); for (let k = 0; k <= n; k++) { const f = k / n, q = a0 + (a1 - a0) * f, r = r0 + (r1 - r0) * f; x.lineTo(a + Math.cos(q) * r, b + Math.sin(q) * r); } };

  // for the moving parts: an eased step from 0 to 1, a lamp, and other small pictures kept as sprites
  const step = (f, a, b) => { const q = clamp((f - a) / (b - a), 0, 1); return q * q * (3 - 2 * q); };
  const stamp = (x, key, a, b, size, turn, draw) => { const im = cached('part:' + key, 96, 96, c => { c.lineJoin = c.lineCap = 'round'; c.scale(96 / size, 96 / size); c.translate(size / 2, size / 2); draw(c); }); x.save(); x.translate(a, b); if (turn) x.rotate(turn); x.drawImage(im, -size / 2, -size / 2, size, size); x.restore(); };
  const SUNS = [['#f4fbff', '#6cb8ff', '108,184,255', 17, 25], ['#ffe0c0', '#ff5230', '255,82,48', 83, 25]]; // the two small ones: light, colour, glow, and where each waits in the still picture
  const lamp = (x, a, b, r, rgb) => stamp(x, 'lamp' + rgb, a, b, r * 2, 0, c => glow(c, 0, 0, r, rgb, 1));

  return {
    classic: { name: 'Box cat', desc: 'The original. Mostly box.', cost: 0 },
    round: {
      name: 'Round cat', desc: 'Smoothed by repeated measurement.', cost: 1, fill: 0.24, whiskers: [[11, 62, 1.5, 60], [11.5, 67.5, 1.5, 68], [13.5, 73, 4, 76]], outline: roundOutline, ears: [[26, 16.5], [28.5, 27.5], [36, 23.5]],
      over: x => { x.fillStyle = 'rgba(255,120,190,.6)'; both(s => { x.beginPath(); x.ellipse(50 + s * 24, 65, 5.6, 3.6, 0, 0, TAU); x.fill(); }); x.beginPath(); for (const [a, b] of [[44, 32], [50, 34], [56, 32]]) { x.moveTo(a, 25.5); x.lineTo(a + (50 - a) * 0.3, b); } paint(x, null, 'rgba(255,255,255,.75)', 2.4); },
    },
    loaf: {
      name: 'Loaf', desc: 'A cat in its lowest energy state.', cost: 1, fill: 0.26, whiskers: [[31, 63.5, 17, 61], [31, 66.5, 17, 67], [32, 69.5, 18, 73]], outline: loafOutline, ears: [[29, 26.5], [29, 36.5], [38, 34.5]],
      over: (x, rgb) => { for (const a of [38, 62]) { x.beginPath(); x.ellipse(a, 80, 8.5, 5.4, 0, 0, TAU); paint(x, WHITE, rgbStr(rgb), 2); x.beginPath(); for (const d of [-2.8, 2.8]) { x.moveTo(a + d, 78.5); x.lineTo(a + d, 83); } x.stroke(); } },
    },
    tabby: {
      name: 'Tabby', desc: 'Stripes. Possibly interference fringes.', cost: 2, fill: 0.24, whiskers: OUTER,
      under: (x, rgb) => inside(x, () => { x.fillStyle = rgba(rgb, 0.85); poly(x, [[46, 28], [54, 28], [50, 43]]); x.fill(); for (const s of [[[34, 22], [42, 30], [41.5, 40]], [[16, 41], [16, 47], [28, 45.5]], [[16, 50.5], [16, 56], [26, 53.5]], [[16, 72], [16, 78], [30, 74]]]) for (const p of [s, mirror(s)]) { poly(x, p); x.fill(); } }),
    },
    goggles: {
      name: 'Lab goggles', desc: 'Safety first. Mostly.', cost: 2, fill: 0.18, whiskers: [[30, 67, 4, 62], [30, 70, 4, 71], [31, 73, 7, 80]],
      over: x => {
        x.translate(0, -2.5);
        x.fillStyle = '#ff8a3d'; both(s => { poly(x, [[50 + s * 33, 47], [50 + s * 27, 45], [50 + s * 27, 60], [50 + s * 33, 57]]); x.fill(); });
        const lens = () => { x.beginPath(); x.moveTo(29, 41); x.lineTo(71, 41); x.quadraticCurveTo(78, 41, 78, 49); x.lineTo(77, 58); x.quadraticCurveTo(76, 65.5, 69, 65.5); x.lineTo(60, 65.5); x.quadraticCurveTo(54, 65.5, 53, 61); x.quadraticCurveTo(50, 57, 47, 61); x.quadraticCurveTo(46, 65.5, 40, 65.5); x.lineTo(31, 65.5); x.quadraticCurveTo(24, 65.5, 23, 58); x.lineTo(22, 49); x.quadraticCurveTo(22, 41, 29, 41); x.closePath(); };
        lens(); paint(x, 'rgba(120,235,255,.2)', '#ff8a3d', 5); lens(); paint(x, null, '#ffd9b0', 1.4);
        x.save(); lens(); x.clip(); x.fillStyle = 'rgba(255,255,255,.28)'; for (const a of [26, 66]) { poly(x, [[a, 66], [a + 5, 66], [a + 14, 40], [a + 9, 40]]); x.fill(); } x.restore();
      },
    },
    einstein: {
      name: 'Wild hair', desc: 'Relatively unkempt.', cost: 2, fit: [0.86, 50, 88],
      behind: x => {
        const tufts = [[10, 52, 9], [9, 38, 10], [15, 24, 11], [28, 12, 11], [43, 4, 10], [58, 4, 10], [72, 12, 11], [85, 24, 11], [91, 38, 10], [90, 52, 9]];
        for (const [a, b, r] of tufts) dot(x, a, b, r + 1.4, '#a59dcb'); for (const [a, b, r] of tufts) dot(x, a, b, r, '#f2efff'); x.fillStyle = '#f2efff'; x.beginPath(); x.ellipse(50, 34, 40, 27, 0, 0, TAU); x.fill();
        x.beginPath(); for (const [a, b, r] of tufts) { const q = Math.atan2(b - 42, a - 50), c = Math.cos(q), d = Math.sin(q); x.moveTo(a - c * 5 - d * 3, b - d * 5 + c * 3); x.quadraticCurveTo(a + c * 3, b + d * 3, a + c * (r - 2) + d * 2, b + d * (r - 2) - c * 2); } paint(x, null, '#b9b2dc', 1.6);
        catOutline(x); paint(x, '#100b20');
      },
      over: x => {
        for (const [a, b, r] of [[41, 31, 5], [50, 29.5, 6], [59, 31, 5]]) dot(x, a, b, r, '#f2efff');
        x.translate(0, 2); x.beginPath(); x.moveTo(50, 65.5); x.bezierCurveTo(44, 62, 33, 64, 30, 73); x.bezierCurveTo(37, 74.5, 46, 74, 50, 69.5); x.bezierCurveTo(54, 74, 63, 74.5, 70, 73); x.bezierCurveTo(67, 64, 56, 62, 50, 65.5); paint(x, '#f2efff', '#a59dcb', 1); x.translate(0, -2);
        x.beginPath(); both(s => { x.moveTo(50 + s * 6.5, 42); x.quadraticCurveTo(50 + s * 14, 37.5, 50 + s * 21, 42.5); }); paint(x, null, '#f2efff', 3.4);
      },
    },
    crown: {
      name: 'Nobel crown', desc: 'Awarded for services to probability.', cost: 5, fill: 0.22,
      over: x => { // between the ears, not over them
        x.translate(50, 34); x.scale(0.74, 0.74); x.translate(-50, -34);
        poly(x, [[33, 34], [30, 9], [41, 20], [50, 4], [59, 20], [70, 9], [67, 34]]); paint(x, GOLD, '#7a5410', 1.8);
        x.fillStyle = '#fff0b8'; poly(x, [[35.5, 26], [33.5, 15.5], [40, 23], [40, 26]]); x.fill(); box(x, 31.5, 28, 37, 7.5, 2.5); paint(x, '#ffb52e', '#7a5410', 1.8);
        for (const [a, b] of [[30, 8], [50, 3], [70, 8]]) { x.beginPath(); x.arc(a, b, 3, 0, TAU); paint(x, '#fff0b8', '#7a5410', 1.4); } dot(x, 50, 21, 3.4, '#ff3fb4'); dot(x, 49, 20, 1, '#fff'); for (const [a, col] of [[39, '#4cf2ff'], [50, '#ff3fb4'], [61, '#4cf2ff']]) dot(x, a, 31.8, 1.9, col);
      },
    },
    bowtie: {
      name: 'Bow tie', desc: 'For the award ceremony.', cost: 2, fill: 0.18,
      over: x => {
        both(s => { x.beginPath(); x.moveTo(50, 81); x.bezierCurveTo(50 + s * 8, 74, 50 + s * 17, 71, 50 + s * 22, 73); x.quadraticCurveTo(50 + s * 19.5, 82, 50 + s * 22, 91); x.bezierCurveTo(50 + s * 17, 93, 50 + s * 8, 90, 50, 83); x.closePath(); paint(x, '#ff3fb4', '#ffc4e6', 1.6); x.beginPath(); x.moveTo(50 + s * 6, 81); x.lineTo(50 + s * 14, 78.5); x.moveTo(50 + s * 6, 83.5); x.lineTo(50 + s * 14, 86); paint(x, null, '#a81a72', 1.8); });
        box(x, 45.5, 76.5, 9, 11, 3); paint(x, '#ff6cc8', '#ffc4e6', 1.6);
      },
    },
    tux: {
      name: 'Tuxedo', desc: 'Dressed for the Nobel dinner.', cost: 2, fill: 0.94, fillCol: 'rgba(16,11,30,.94)',
      under: x => inside(x, () => { x.fillStyle = '#f4f1ff'; x.beginPath(); x.moveTo(50, 38); x.bezierCurveTo(51, 50, 52, 58, 56, 61); x.bezierCurveTo(63, 62, 66, 65, 66, 69); x.bezierCurveTo(66, 74, 61, 76, 58, 76); x.lineTo(66, 90); x.lineTo(34, 90); x.lineTo(42, 76); x.bezierCurveTo(39, 76, 34, 74, 34, 69); x.bezierCurveTo(34, 65, 37, 62, 44, 61); x.bezierCurveTo(48, 58, 49, 50, 50, 38); x.fill(); }),
      over: (x, rgb) => { smile(x, '#2a2140'); poly(x, [[47, 63], [53, 63], [50, 66.5]]); paint(x, rgbStr(rgb), '#2a2140', 0.8); },
    },
    calico: {
      name: 'Calico', desc: 'Three colours, one cat, several places.', cost: 2, fillCol: '#77708f', ears: false, whiskers: OUTER,
      under: x => inside(x, () => {
        x.fillStyle = '#f08a3c'; x.beginPath(); x.moveTo(14, 6); x.lineTo(46, 26); x.bezierCurveTo(48, 38, 44, 44, 44, 52); x.bezierCurveTo(40, 66, 28, 62, 14, 60); x.closePath(); x.fill(); x.beginPath(); x.ellipse(78, 80, 17, 13, -0.3, 0, TAU); x.fill();
        x.fillStyle = '#191128'; x.beginPath(); x.moveTo(86, 6); x.lineTo(57, 27); x.bezierCurveTo(53, 36, 60, 42, 68, 42); x.bezierCurveTo(76, 44, 78, 50, 88, 50); x.closePath(); x.fill(); x.beginPath(); x.ellipse(25, 83, 13, 9, 0.2, 0, TAU); x.fill();
      }),
    },
    scarf: {
      name: 'Scarf', desc: 'It gets cold at absolute zero.', cost: 2, fill: 0.2, whiskers: [[30, 60, 4, 53], [30, 63, 4, 61.5], [30, 66, 5, 69]],
      over: x => {
        x.beginPath(); x.moveTo(63, 80); x.lineTo(80, 80); x.lineTo(82.5, 95); x.lineTo(66.5, 97); x.closePath(); paint(x, '#c42540', '#ffb0bd', 1.6); x.beginPath(); for (const a of [69.5, 73.5, 77.5, 81]) { x.moveTo(a, 93.5); x.lineTo(a + 0.4, 98.5); } paint(x, null, '#ffd9df', 2);
        const wrap = () => { x.beginPath(); x.moveTo(18, 71); x.quadraticCurveTo(50, 79, 82, 71); x.quadraticCurveTo(88, 72, 86.5, 80); x.quadraticCurveTo(86, 86, 81, 87); x.quadraticCurveTo(50, 95, 19, 87); x.quadraticCurveTo(14, 86, 13.5, 80); x.quadraticCurveTo(12, 72, 18, 71); x.closePath(); };
        wrap(); paint(x, '#ff3b55'); x.save(); wrap(); x.clip(); x.beginPath(); for (let a = 14; a < 90; a += 12) { x.moveTo(a, 66); x.lineTo(a - 3, 98); } paint(x, null, '#ffd9df', 4); x.beginPath(); x.moveTo(10, 80); x.quadraticCurveTo(50, 89, 90, 80); paint(x, null, 'rgba(120,10,40,.5)', 2); x.restore(); wrap(); paint(x, null, '#ffb0bd', 1.6);
      },
    },
    headphones: {
      name: 'Headphones', desc: 'Listening for gravitational waves.', cost: 2, fill: 0.18, fit: [0.92, 50, 84],
      behind: x => { const band = () => { x.beginPath(); x.moveTo(13, 42); x.bezierCurveTo(4, -10, 96, -10, 87, 42); }; band(); paint(x, null, '#5b5280', 8); band(); paint(x, null, WHITE, 4.6); catOutline(x); paint(x, '#100b20'); },
      over: x => both(s => { const a = s < 0 ? 7 : 81; box(x, s < 0 ? 16 : 76, 31, 8, 21, 4); paint(x, '#1c1430', '#8f86b8', 1.2); box(x, a, 28, 12, 27, 6); paint(x, '#4cf2ff', WHITE, 2.2); box(x, a + 3.6, 34.5, 4.8, 14, 2.4); paint(x, '#1b9fc0'); }),
    },
    robot: {
      name: 'Robot', desc: 'A cat-shaped measuring device.', cost: 3, fill: 0.26, face: false, whiskers: false,
      under: (x, rgb) => inside(x, () => { x.beginPath(); x.moveTo(18, 42); x.lineTo(82, 42); x.moveTo(50, 30); x.lineTo(50, 42); x.moveTo(18, 66); x.lineTo(33, 66); x.lineTo(37, 70); x.moveTo(82, 66); x.lineTo(67, 66); x.lineTo(63, 70); paint(x, null, rgba(rgb, 0.6), 1.6); }),
      over: (x, rgb, v) => {
        x.beginPath(); x.moveTo(50, 29); x.lineTo(50, 15); paint(x, null, WHITE, 2.6); dot(x, 50, 12.5, 4.4, v === 2 ? '#ff3b55' : GOLD);
        box(x, 24, 45, 52, 17, 6); paint(x, '#0d0a1a', WHITE, 2.4); const led = v === 2 ? '#ff3b55' : '#4cf2ff'; x.fillStyle = led; x.beginPath();
        for (const e of [37, 63]) if (v === 0) x.rect(e - 6, 50, 12, 7); else if (v === 1) x.rect(e - 6, 52.5, 12, 2.4); else if (v === 2) { x.moveTo(e - 5, 49.5); x.lineTo(e + 5, 57.5); x.moveTo(e + 5, 49.5); x.lineTo(e - 5, 57.5); } else { x.moveTo(e - 6, 57); x.lineTo(e, 50); x.lineTo(e + 6, 57); }
        if (v < 2) x.fill(); else paint(x, null, led, 2.8);
        box(x, 39, 69, 22, 8, 2); paint(x, '#0d0a1a', WHITE, 1.6); x.beginPath(); for (const a of [44.5, 50, 55.5]) { x.moveTo(a, 70); x.lineTo(a, 76); } paint(x, null, rgbStr(rgb), 1.8);
        for (const [a, b] of [[23, 37.5], [77, 37.5], [23.5, 76.5], [76.5, 76.5]]) dot(x, a, b, 1.9, WHITE);
        x.beginPath(); both(s => { for (const [a, b] of [[60, 58], [70, 72]]) { x.moveTo(50 + s * 34, a); x.lineTo(50 + s * 45, b); } }); paint(x, null, rgba(rgb, 0.8), 1.8);
      },
    },
    wizard: {
      name: 'Wizard', desc: 'Any sufficiently advanced physics.', cost: 3, fill: 0.2, fit: [0.84, 50, 88], outline: headOutline, ears: false,
      over: (x, rgb) => {
        x.beginPath(); x.ellipse(50, 33, 41, 7.4, 0, 0, TAU); paint(x, '#6d4bdc', '#c9b8ff', 2); // the brim first, so the hat hides its far side
        both(s => { const e = p => p.map(([a, b]) => [50 + s * a, b]); poly(x, e([[36, 31.5], [32, 9], [18, 31.5]])); paint(x, '#1c1430', rgbStr(rgb), 4.2); poly(x, e([[32, 27.5], [30.5, 18.5], [25, 27.5]])); paint(x, rgba(rgb, 0.55)); }); // the ears come up through the brim
        const hat = () => { x.beginPath(); x.moveTo(27, 32); x.bezierCurveTo(37, 22, 43, 4, 51, -7); x.quadraticCurveTo(62, -15, 76, -3); x.quadraticCurveTo(64, -4, 62, 5); x.bezierCurveTo(63, 16, 67, 24, 73, 32); x.quadraticCurveTo(50, 41, 27, 32); x.closePath(); };
        hat(); paint(x, '#5b3cc4'); x.save(); hat(); x.clip(); x.beginPath(); x.moveTo(24, 28.5); x.quadraticCurveTo(50, 38.5, 76, 28.5); paint(x, null, GOLD, 4.6); x.restore();
        x.beginPath(); x.moveTo(27, 32); x.bezierCurveTo(37, 22, 43, 4, 51, -7); x.quadraticCurveTo(62, -15, 76, -3); x.quadraticCurveTo(64, -4, 62, 5); x.bezierCurveTo(63, 16, 67, 24, 73, 32); paint(x, null, '#c9b8ff', 2);
        x.fillStyle = GOLD; for (const [a, b, r] of [[51, 16, 4.6], [58, 3, 2.8], [42, 23, 2.6], [63, 22, 2.4]]) { x.beginPath(); for (let k = 0; k < 10; k++) { const q = k * PI / 5 - PI / 2, rr = k % 2 ? r * 0.45 : r; x.lineTo(a + Math.cos(q) * rr, b + Math.sin(q) * rr); } x.closePath(); x.fill(); }
      },
    },
    astronaut: {
      name: 'Astronaut', desc: 'For the Apparatus, in orbit.', cost: 4, fill: 0.22, fit: [0.73, 50, 49],
      back: x => { x.beginPath(); x.arc(50, 49.5, 42, 0, TAU); paint(x, 'rgba(110,170,255,.16)'); },
      front: x => {
        x.beginPath(); x.arc(50, 49.5, 42, 0, TAU); paint(x, null, '#8f86b8', 6); x.beginPath(); x.arc(50, 49.5, 42, 0, TAU); paint(x, null, WHITE, 3.6);
        x.beginPath(); x.arc(50, 49.5, 34.5, -2.75, -1.95); paint(x, null, 'rgba(255,255,255,.8)', 4); x.beginPath(); x.arc(50, 49.5, 34.5, -1.78, -1.66); x.stroke(); both(s => { box(x, s < 0 ? 3 : 90, 41, 7, 17, 3.2); paint(x, '#ff8a3d', WHITE, 1.4); });
        box(x, 24, 87, 52, 12, 5); paint(x, WHITE, '#8f86b8', 1.6); box(x, 32, 90.5, 9, 5, 1.5); paint(x, '#ff3b55'); dot(x, 60, 93, 2.4, '#4cf2ff'); dot(x, 67, 93, 2.4, GOLD);
      },
    },
    ghost: {
      name: 'Ghost', desc: 'A cat from a neighbouring branch.', cost: 3, fill: 0.34, fade: true, outline: ghostOutline, whiskers: false,
      over: x => { x.fillStyle = 'rgba(255,255,255,.3)'; both(s => { x.beginPath(); x.ellipse(50 + s * 23, 65, 4.6, 2.8, 0, 0, TAU); x.fill(); }); x.beginPath(); x.moveTo(26, 44); x.quadraticCurveTo(26.5, 36, 30, 31); paint(x, null, 'rgba(255,255,255,.6)', 3); },
    },
    boxing: {
      name: 'Boxing Day', desc: 'Its favourite day of the year.', cost: 2, fill: 0.22, fit: [0.88, 48, 86], outline: headOutline, ears: false,
      over: x => { x.beginPath(); x.moveTo(20, 30); x.bezierCurveTo(26, 4, 50, -10, 74, 2); x.quadraticCurveTo(90, 11, 95, 31); x.quadraticCurveTo(84, 20, 75, 19); x.lineTo(80, 30); x.closePath(); paint(x, RED, '#ff9aa8', 1.6); x.beginPath(); x.moveTo(66, 9); x.quadraticCurveTo(76, 12, 75, 19); paint(x, null, '#9c1530', 2); dot(x, 95, 34, 7.4, '#f6f3ff'); box(x, 13, 24, 74, 13, 6.5); paint(x, '#f6f3ff', '#c9c0ea', 1.2); },
    },
    pixel: {
      name: '8-bit', desc: 'One byte of cat.', cost: 2,
      custom: (x, rgb, v) => {
        x.setTransform(1, 0, 0, 1, 0, 0); // in whole sprite pixels, or thin seams show between the squares
        const px = (i, j, col) => { x.fillStyle = col; x.fillRect(8 + i * 11, 21 + j * 11, 11, 11); }, inner = rgbStr(mixRGB(rgb, [14, 10, 28], 0.72));
        PIXELS.forEach((r, j) => [...r].forEach((ch, i) => { if (ch !== '.') px(i, j, ch === '#' || ch === 'N' ? rgbStr(rgb) : ch === 'M' ? rgbStr(mixRGB(rgb, [14, 10, 28], 0.2)) : inner); }));
        for (const [i, j] of PIXEL_EYES[v]) { px(5 + i, 5 + j, '#fff'); px(10 - i, 5 + j, '#fff'); }
      },
    },
    box: {
      name: 'Still in the box', desc: 'You never opened it properly.', cost: 2, fill: 0.26, cut: 76, whiskers: [[30, 59, 5, 47], [30, 62.5, 5, 52.5]],
      over: x => {
        const card = '#5a3a1c'; for (const p of [[[12, 75], [2, 65], [10, 60], [21, 73]], [[88, 75], [98, 65], [90, 60], [79, 73]]]) { poly(x, p); paint(x, '#8d5f33', card, 2); }
        poly(x, [[11, 74], [89, 74], [85, 99], [15, 99]]); paint(x, '#c48e55', card, 2); x.fillStyle = '#e8c48e'; x.fillRect(45, 75, 10, 23); for (const a of [27, 73]) { x.beginPath(); x.ellipse(a, 75, 7.5, 5.4, 0, 0, TAU); paint(x, WHITE, card, 1.8); }
        x.beginPath(); for (const a of [24, 34, 66, 76]) { x.moveTo(a, 95.5); x.lineTo(a, 86); x.moveTo(a - 3, 89.5); x.lineTo(a, 85.5); x.lineTo(a + 3, 89.5); } paint(x, null, card, 2.6);
      },
    },
    yarn: {
      name: 'String theory', desc: 'Ten dimensions, all of them tangled.', cost: 3, fill: 0.3, outline: yarnOutline, ears: false, whiskers: false,
      under: (x, rgb) => inside(x, () => {
        x.beginPath(); for (let i = -4; i < 7; i++) { x.moveTo(4, 14 + i * 13); x.quadraticCurveTo(48, 30 + i * 13, 98, 4 + i * 13); } paint(x, null, rgba(rgb, 0.7), 2.2);
        x.beginPath(); for (let i = -4; i < 6; i++) { x.moveTo(-4 + i * 15, 96); x.quadraticCurveTo(28 + i * 15, 62, 34 + i * 15, 18); } paint(x, null, rgba(mixRGB(rgb, [255, 255, 255], 0.4), 0.45), 2.2);
        x.beginPath(); x.ellipse(50, 58, 27, 17, 0, 0, TAU); paint(x, rgbStr(mixRGB(rgb, [10, 8, 20], 0.8)));
      }, yarnOutline),
      over: (x, rgb) => { x.beginPath(); x.moveTo(70, 83); x.bezierCurveTo(84, 96, 88, 84, 82, 86); x.bezierCurveTo(74, 90, 88, 101, 96, 93); paint(x, null, rgbStr(rgb), 3); },
    },
    toast: {
      name: 'Buttered cat', desc: 'Lands on both sides at once.', cost: 3, fillCol: '#22182c', fit: [0.82, 50, 68],
      back: x => { x.beginPath(); x.moveTo(17, 97); x.quadraticCurveTo(10, 97, 10, 90); x.lineTo(10, 45); x.bezierCurveTo(-3, 37, 2, 9, 25, 7); x.lineTo(75, 7); x.bezierCurveTo(98, 9, 103, 37, 90, 45); x.lineTo(90, 90); x.quadraticCurveTo(90, 97, 83, 97); x.closePath(); paint(x, '#f4d59b', '#a8642a', 5); },
      front: x => { x.save(); x.translate(50, 22); x.rotate(-0.1); box(x, -13, -9, 26, 16, 3); paint(x, '#ffe36a', '#d9a520', 1.6); x.restore(); x.beginPath(); x.moveTo(41, 27); x.quadraticCurveTo(41.5, 39, 44.5, 38); x.quadraticCurveTo(47, 35, 47.5, 27); paint(x, '#ffe36a'); box(x, 40, 16, 9, 3, 1.5); paint(x, '#fff6c0'); },
    },
    wave: {
      name: 'Standing wave', desc: 'Only exists at certain frequencies.', cost: 3, fill: 0.16, line: false, ears: false, whiskers: [[12, 62, 2, 59.5], [12, 67.5, 2, 68], [13, 73, 4, 76.5]],
      // a string pinned at every corner of the cat, drawn at both ends of its swing
      over: (x, rgb) => {
        const P = [[20, 82], [18, 40], [24, 12], [40, 30], [60, 30], [76, 12], [82, 40], [80, 82]], loops = [3, 2, 2, 2, 2, 2, 3, 4];
        for (const [s, a, w] of [[1, 1, 2.8], [-1, 1, 2.8], [0.4, 0.45, 1.3], [-0.4, 0.45, 1.3]]) {
          x.beginPath();
          P.forEach((A, i) => { const B = P[(i + 1) % P.length], dx = B[0] - A[0], dy = B[1] - A[1], l = Math.hypot(dx, dy); for (let k = 0; k <= 24; k++) { const f = k / 24, d = Math.sin(f * PI * loops[i]) * 4.4 * s; x.lineTo(A[0] + dx * f - dy / l * d, A[1] + dy * f + dx / l * d); } });
          x.closePath(); paint(x, null, rgba(rgb, a), w);
        }
        for (const [a, b] of P) dot(x, a, b, 2.4, '#fff');
      },
    },
    ninja: {
      name: 'Unobserved', desc: 'Nobody has ever measured this one.', cost: 3, fillCol: '#120d20', face: false,
      behind: x => { x.fillStyle = '#b01c39'; poly(x, [[78, 39], [98, 48], [89, 54]]); x.fill(); x.fillStyle = RED; poly(x, [[78, 37], [99, 26], [95, 38]]); x.fill(); },
      under: (x, rgb) => { box(x, 23, 44, 54, 18, 9); paint(x, rgba(rgb, 0.55)); },
      over: (x, rgb, v) => { eye(x, 37, v, rgb); eye(x, 63, v, rgb); if (v === 0) { x.beginPath(); both(s => { x.moveTo(50 + s * 23, 42.5); x.lineTo(50 + s * 5, 48); }); paint(x, null, '#120d20', 5); } x.fillStyle = RED; x.fillRect(16, 34, 68, 9.5); box(x, 38, 32.5, 24, 12, 2.5); paint(x, '#d9d3f3', '#8f86b8', 1.2); x.beginPath(); for (let i = 0; i <= 16; i++) x.lineTo(42 + i, 38.5 + Math.sin(i * 0.8) * 2.8); paint(x, null, '#2a2140', 1.9); },
    },
    patch: {
      name: 'Patchwork', desc: 'Every piece survived in some branch.', cost: 3, fill: 0.2, face: false, ears: false, whiskers: false,
      under: x => inside(x, () => { for (const [a, b, w, h, c] of [[0, 0, 52, 50, 0], [52, 0, 50, 44, 8], [0, 50, 40, 52, 16], [40, 44, 62, 60, 24]]) { x.fillStyle = rgbStr(mixRGB(PAL[c], [14, 10, 28], 0.3)); x.fillRect(a, b, w, h); } }),
      over: (x, rgb, v) => {
        stitch(x, 52, 33, 52, 44); stitch(x, 52, 44, 79, 44); stitch(x, 21, 50, 29, 50); stitch(x, 40, 70, 40, 79); eye(x, 37, v, rgb);
        if (v) eye(x, 63, v, rgb); else { x.beginPath(); x.arc(63, 53, 8, 0, TAU); paint(x, '#1a1230', '#fff', 2.2); for (const a of [-2.6, 2.6]) for (const b of [-2.6, 2.6]) dot(x, 63 + a, 53 + b, 1.3, '#fff'); }
        x.fillStyle = '#fff'; poly(x, [[47, 63], [53, 63], [50, 66.5]]); x.fill(); smile(x, '#fff'); x.beginPath(); both(s => { for (const [a, b, c, d] of OUTER) { x.moveTo(50 + s * (50 - a), b); x.lineTo(50 + s * (50 - c), d); } }); paint(x, null, 'rgba(255,255,255,.75)', 1.6);
      },
    },
    pirate: {
      name: 'Pirate', desc: 'Buried the hidden variables.', cost: 3, fill: 0.22, fit: [0.9, 50, 88], outline: headOutline, ears: false,
      over: x => {
        x.beginPath(); x.moveTo(21.5, 39.8); x.lineTo(78.5, 56.9); paint(x, null, DARK, 3); x.beginPath(); x.ellipse(63, 53, 10, 10.5, 0, 0, TAU); paint(x, DARK, '#c9b8ff', 1.3);
        x.beginPath(); x.moveTo(3, 35); x.bezierCurveTo(15, 28, 18, -4, 50, -4); x.bezierCurveTo(82, -4, 85, 28, 97, 35); x.quadraticCurveTo(50, 27, 3, 35); x.closePath(); paint(x, '#1c1430', GOLD, 2.8);
        x.beginPath(); x.moveTo(36, 5); x.lineTo(64, 23); x.moveTo(64, 5); x.lineTo(36, 23); paint(x, null, WHITE, 2.4); for (const [a, b] of [[36, 5], [64, 5], [36, 23], [64, 23]]) dot(x, a, b, 2.2, WHITE); dot(x, 50, 11.5, 7.2, WHITE); x.fillRect(46, 14, 8, 7); dot(x, 47.2, 12, 1.9, '#1c1430'); dot(x, 52.8, 12, 1.9, '#1c1430');
      },
    },
    crystal: {
      name: 'Crystal', desc: 'A solid state cat.', cost: 4, fill: 0.2, outline: crystalOutline, ears: false, whiskers: [[16, 61, 4, 58.5], [17, 66.5, 4.5, 67], [19, 72, 7, 75.5]],
      under: (x, rgb) => { const lo = mixRGB(rgb, [12, 10, 24], 0.72), hi = mixRGB(rgb, [255, 255, 255], 0.35), edge = rgba(mixRGB(rgb, [255, 255, 255], 0.5), 0.35); for (const f of FACETS) { poly(x, [[f[0], f[1]], [f[2], f[3]], [f[4], f[5]]]); paint(x, rgbStr(mixRGB(lo, hi, f[6])), edge, 0.8); } },
    },
    glitch: {
      name: 'Decohered', desc: 'Losing its phase information.', cost: 4,
      custom: (x, rgb, v, ci) => {
        x.setTransform(1, 0, 0, 1, 0, 0); // strips of the box cat, in sprite pixels: the face stays whole so it can be read
        const strips = [[0, 30, 0], [30, 15, 15], [45, 25, 0], [70, 7, -13], [77, 58, 0], [135, 11, 5], [146, 46, -9]], cat = (c, dx) => { const im = catSprite(c, v, 'classic'); for (const [y, h, d] of strips) x.drawImage(im, 0, y, 192, h, d + dx, y, 192, h); };
        x.globalCompositeOperation = 'lighter'; x.globalAlpha = 0.55; cat(PI_.magenta, -6); cat(PI_.cyan, 6); x.globalAlpha = 1;
        x.globalCompositeOperation = 'destination-out'; for (const [y, h, d] of strips) { x.save(); x.beginPath(); x.rect(0, y, 192, h); x.clip(); x.translate(d, -4); x.scale(1.92, 1.92); catOutline(x); x.fill(); x.restore(); } // the echoes stay outside, so there is one face
        x.globalCompositeOperation = 'source-over'; cat(ci, 0); x.fillStyle = rgbStr(rgb); for (const [a, b, w] of [[12, 38, 14], [158, 72, 22], [12, 138, 20], [162, 150, 16]]) x.fillRect(a, b, w, 5);
      },
    },
    plasma: {
      name: 'Plasma', desc: 'The fourth state of cat.', cost: 4, fill: 0.16, fit: [0.92, 50, 62], outline: flameOutline, ears: false, whiskers: false,
      under: (x, rgb) => inside(x, () => {
        const g = x.createRadialGradient(50, 92, 0, 50, 92, 86), hot = mixRGB(rgb, [255, 255, 255], 0.75); g.addColorStop(0, rgba(hot, 1)); g.addColorStop(0.22, rgba(hot, 0.8)); g.addColorStop(0.5, rgba(rgb, 0.6)); g.addColorStop(1, rgba(rgb, 0.12)); x.fillStyle = g; x.fillRect(0, 0, 100, 100);
        x.beginPath(); for (const [a, b, c, d, e, f] of [[23, 40, 20, 28, 25, 18], [77, 40, 74, 28, 75, 18], [50, 38, 46, 30, 50, 21]]) { x.moveTo(a - 4, b); x.quadraticCurveTo(c, d, e, f); x.quadraticCurveTo(a * 2 - c, d, a + 4, b); x.closePath(); } paint(x, rgba(hot, 0.7));
      }, flameOutline),
    },
    cosmos: {
      name: 'Cosmos', desc: 'Contains the universe. Wants to go out.', cost: 4, fillCol: '#0b0722', whiskers: OUTER,
      under: x => inside(x, () => { for (const [a, b, r, c] of [[30, 40, 34, '150,60,255'], [72, 70, 32, '255,63,150'], [66, 34, 24, '40,150,255'], [28, 78, 22, '60,220,220']]) { const g = x.createRadialGradient(a, b, 0, a, b, r); g.addColorStop(0, `rgba(${c},.75)`); g.addColorStop(1, `rgba(${c},0)`); x.fillStyle = g; x.fillRect(0, 0, 100, 100); } for (const [a, b, r] of STARS) dot(x, a, b, r, '#fff'); }),
    },
    sphinx: {
      name: 'Sphinx', desc: 'Answers every question with a probability.', cost: 4, fillCol: '#1c1520', ears: false, whiskers: false,
      behind: x => {
        const cloth = () => { x.beginPath(); x.moveTo(50, 4); x.bezierCurveTo(84, 4, 90, 30, 96, 74); x.lineTo(91, 92); x.lineTo(9, 92); x.lineTo(4, 74); x.bezierCurveTo(10, 30, 16, 4, 50, 4); x.closePath(); };
        cloth(); paint(x, GOLD); x.save(); cloth(); x.clip(); x.beginPath(); for (let i = 0; i < 7; i++) both(s => { x.moveTo(50 + s * 52, 34 + i * 10); x.lineTo(50 + s * 28, 22 + i * 10); }); paint(x, null, '#2b4fd0', 4.4); x.restore(); cloth(); paint(x, null, GILT, 2);
      },
      over: x => { x.beginPath(); x.moveTo(18, 38); x.quadraticCurveTo(50, 28, 82, 38); x.lineTo(82, 45); x.quadraticCurveTo(50, 35, 18, 45); x.closePath(); paint(x, GOLD, GILT, 1.6); x.beginPath(); x.arc(50, 35, 4, 0, TAU); paint(x, RED, GILT, 1.6); box(x, 45, 80, 10, 18, 4); paint(x, GOLD, GILT, 1.6); x.beginPath(); for (const b of [85, 89, 93]) { x.moveTo(46, b); x.lineTo(54, b); } paint(x, null, '#2b4fd0', 1.8); },
    },
    superpos: {
      name: 'Superposition', desc: 'Alive and dead, until someone looks.', cost: 5, fill: 0.36, face: false, whiskers: false,
      // the right half is a cat's skull: pointed ear, wide cheekbone, a huge eye socket, a short muzzle and a fang
      under: x => inside(x, () => {
        const HOLE = '#0a0716'; x.fillStyle = HOLE; x.fillRect(50, 0, 50, 100);
        x.beginPath(); x.moveTo(50, 30); x.lineTo(60, 30); x.lineTo(76, 12); x.lineTo(82, 40); x.lineTo(82, 55); x.bezierCurveTo(82, 64, 74, 63, 69.5, 65.5); x.quadraticCurveTo(66.5, 67.5, 66, 71); x.lineTo(50, 71); x.closePath(); paint(x, WHITE);
        poly(x, [[66, 31.5], [73.6, 22.5], [76, 35.5]]); paint(x, HOLE); // inside the ear
        x.beginPath(); x.ellipse(65.5, 50, 9, 9.8, 0.25, 0, TAU); x.fill(); // the socket
        x.beginPath(); x.moveTo(50, 60.5); x.lineTo(54.5, 60.5); x.quadraticCurveTo(54, 64.5, 50, 66.5); x.closePath(); x.fill(); // the nose
        x.fillStyle = WHITE; poly(x, [[58.4, 69.5], [65.6, 69.5], [62.2, 77]]); x.fill(); x.beginPath(); x.moveTo(50, 77.5); x.lineTo(57, 77.5); x.quadraticCurveTo(70, 78, 73, 69.5); x.lineTo(78.5, 66.5); x.quadraticCurveTo(80, 76, 78, 84); x.lineTo(50, 84); x.closePath(); x.fill(); x.fillRect(50, 70, 6.2, 3.6); // the lower jaw
        x.strokeStyle = HOLE; x.lineWidth = 1; x.beginPath(); x.moveTo(53, 69); x.lineTo(53, 75); x.stroke(); // one fang, small front teeth
        x.beginPath(); x.moveTo(57.5, 32); x.lineTo(55, 36); x.lineTo(57.5, 38.5); x.lineTo(56, 42); paint(x, null, '#6a5f92', 1.4); // a crack
      }),
      over: (x, rgb, v) => {
        eye(x, 37, v, rgb); dot(x, 65.5, 51, 2.6, '#ff3b55'); x.fillStyle = rgbStr(rgb); poly(x, [[46.5, 63], [50, 63], [50, 66.5]]); x.fill(); smile(x, rgbStr(rgb), true);
        x.beginPath(); for (const [a, b] of [[64, 59], [67, 68], [70, 77]]) { x.moveTo(30, a); x.lineTo(4, b); } paint(x, null, rgba(rgb, 0.7), 1.6); x.setLineDash([4, 4]); x.beginPath(); x.moveTo(50, 32); x.lineTo(50, 81); paint(x, null, '#fff', 1.8);
      },
    },
    horizon: { name: 'Event horizon', desc: 'What goes in does not come out. Mostly fish.', cost: 5, fillCol: '#000', whiskers: false, behind: x => accretion(x, PI, TAU), over: x => accretion(x, 0, PI) },

    // ----- one cat for each boss: beating it on Postdoc is the price. Each one wears what its boss is made of. -----
    observer: {
      name: 'The Observer', desc: 'Looking at it changes it. It looks back.', boss: 'observer', fill: 0.2, face: false, whiskers: [[28, 72, 4, 66], [28, 75, 4, 74.5], [29, 78, 7, 82]],
      over: (x, rgb, v) => {
        x.save(); x.translate(50, 48); x.scale(0.88, 0.88); x.translate(-50, -48); // clear of the outline
        const PINK = '#ff7ad0', lid = () => { x.beginPath(); x.ellipse(50, 50, 29, 19.5, 0, 0, TAU); };
        x.beginPath(); // lashes: they hang down when it blinks
        if (v !== 2) for (let k = 0; k < 7; k++) { const a = (k + 0.5) / 7 * PI, c = Math.cos(a), d = Math.sin(a); if (v === 1) { x.moveTo(50 + c * 28, 48 + d * 12); x.lineTo(50 + c * 33, 50 + d * 18); } else { x.moveTo(50 + c * 29, 50 - d * 19.5); x.quadraticCurveTo(50 + c * 33, 49 - d * 24, 50 + c * 37, 46 - d * 25.5); } }
        paint(x, null, PINK, 2.5);
        if (v === 0) {
          x.save(); lid(); x.clip(); const g = x.createRadialGradient(42, 41, 3, 50, 50, 33); g.addColorStop(0, '#f3eeff'); g.addColorStop(0.6, '#b0a4dc'); g.addColorStop(1, '#5a4c8e'); x.fillStyle = g; x.fillRect(10, 20, 80, 60);
          x.beginPath(); for (const [a, b, c, d, e, f] of [[21, 45, 27, 47, 32, 44], [22, 56, 28, 54, 31, 57], [79, 46, 73, 44, 69, 47], [78, 57, 73, 58, 69, 55]]) { x.moveTo(a, b); x.quadraticCurveTo(c, d, e, f); x.moveTo(c, d); x.lineTo((c + e) / 2, d + 3); } paint(x, null, 'rgba(224,40,100,.6)', 1.1);
          x.restore(); lid(); paint(x, null, PINK, 3.6);
        } else { x.beginPath(); if (v === 1) x.ellipse(50, 47, 28, 12.5, 0, 0, PI); else if (v === 2) { x.moveTo(35, 37); x.lineTo(65, 63); x.moveTo(65, 37); x.lineTo(35, 63); } else { x.ellipse(50, 50, 29, 19.5, 0, PI, TAU); x.moveTo(79, 50); x.quadraticCurveTo(50, 32, 21, 50); } paint(x, v === 3 ? 'rgba(255,122,208,.35)' : null, '#fff', 4.4); }
        x.restore(); x.translate(0, 8.5); x.fillStyle = rgbStr(rgb); poly(x, [[47, 63], [53, 63], [50, 66.5]]); x.fill(); smile(x, rgbStr(rgb));
      },
      live: { over: (x, rgb, v, t, id, look) => { // the eye follows your aim. With nothing to follow it glances about
        if (v) return; let dx = 0, dy = 0; x.translate(50, 48); x.scale(0.88, 0.88); x.translate(-50, -48);
        if (look) [dx, dy] = look; else if (t !== null) { const T = 1.7, k = Math.floor(t / T), at = j => { const a = luck(j, 1) * TAU, r = luck(j, 2) < 0.25 ? 0 : 1; return [Math.cos(a) * r, Math.sin(a) * r]; }, [p, q] = [at(k - 1), at(k)], f = step(t / T - k, 0, 0.12); dx = lerp(p[0], q[0], f); dy = lerp(p[1], q[1], f); }
        const lid = () => { x.beginPath(); x.ellipse(50, 50, 29, 19.5, 0, 0, TAU); };
        x.save(); lid(); x.clip(); x.save(); x.translate(dx * 11, dy * 5.5);
        stamp(x, 'iris', 50, 50, 37, t === null ? 0 : t * 0.7, c => {
          for (let k = 0; k < 32; k++) { c.beginPath(); c.moveTo(0, 0); c.arc(0, 0, 16.5, k / 32 * TAU, (k + 1.1) / 32 * TAU); c.closePath(); paint(c, PAL_CSS[k]); } // the iris holds every phase
          c.beginPath(); for (let k = 0; k < 28; k++) { const a = k / 28 * TAU, r = k % 2 ? 15 : 12; c.moveTo(Math.cos(a) * 6, Math.sin(a) * 6); c.lineTo(Math.cos(a) * r, Math.sin(a) * r); } paint(c, null, 'rgba(12,8,30,.32)', 1);
          c.beginPath(); c.arc(0, 0, 16.5, 0, TAU); paint(c, null, DARK, 2.6);
        });
        x.beginPath(); x.ellipse(50, 50, t === null ? 4.6 : 4.6 + 1.6 * Math.sin(t * 1.3), 13, 0, 0, TAU); paint(x, '#05040b'); dot(x, 43.5, 42.5, 3.4, '#fff'); dot(x, 56.5, 58, 1.7, 'rgba(255,255,255,.8)'); x.restore();
        x.fillStyle = 'rgba(20,8,40,.3)'; x.beginPath(); x.ellipse(50, 27, 34, 11, 0, 0, TAU); x.fill(); x.restore(); lid(); paint(x, null, '#ff7ad0', 3.6);
      } },
    },
    laplace: {
      name: 'Laplace’s Demon', desc: 'Already knew you would pick this one.', boss: 'laplace', fillCol: '#17120a', fit: [0.86, 50, 90], outline: roundOutline, ears: [[26, 16.5], [28.5, 27.5], [36, 23.5]], face: false, whiskers: false,
      behind: x => both(s => {
        const g = x.createLinearGradient(0, 48, 0, -4); g.addColorStop(0, '#4a3208'); g.addColorStop(0.6, '#b07a1c'); g.addColorStop(1, '#ffe9a8');
        x.beginPath(); x.moveTo(50 + s * 35, 50); x.bezierCurveTo(50 + s * 54, 44, 50 + s * 57, 20, 50 + s * 43, -5); x.bezierCurveTo(50 + s * 47, 14, 50 + s * 41, 27, 50 + s * 26, 33); x.closePath(); paint(x, g, GOLD, 2.2);
        x.beginPath(); for (const [a, b, c, d] of [[37, 28, 46, 38], [42.5, 20.5, 51, 28], [46, 12, 53, 17.5]]) { x.moveTo(50 + s * a, b); x.quadraticCurveTo(50 + s * (a + c) / 2, (b + d) / 2 + 3, 50 + s * c, d); } paint(x, null, '#5a3d0c', 1.8); // ridges
      }),
      over: (x, rgb, v) => {
        x.beginPath(); x.arc(50, 54, 29.5, 0, TAU); paint(x, null, GOLD, 2.6); x.beginPath(); for (let k = 0; k < 60; k++) if (k % 5) { const a = k / 60 * TAU; x.moveTo(50 + Math.cos(a) * 26.5, 54 + Math.sin(a) * 26.5); x.lineTo(50 + Math.cos(a) * 28, 54 + Math.sin(a) * 28); } paint(x, null, 'rgba(255,207,74,.7)', 0.9);
        x.beginPath(); for (let k = 0; k < 12; k++) if (k % 3) { const a = k / 12 * TAU; x.moveTo(50 + Math.cos(a) * 23.5, 54 + Math.sin(a) * 23.5); x.lineTo(50 + Math.cos(a) * 28, 54 + Math.sin(a) * 28); } paint(x, null, GOLD, 2.4); for (const [t, a, b] of [['XII', 50, 32.6], ['III', 72.4, 54.6], ['VI', 50, 76], ['IX', 27.6, 54.6]]) numeral(x, t, a, b, GOLD);
        x.save(); x.translate(0, -4); if (v === 0) both(s => { x.beginPath(); x.moveTo(50 + s * 18.5, 45); x.quadraticCurveTo(50 + s * 18.5, 57.5, 50 + s * 10.5, 56.5); x.quadraticCurveTo(50 + s * 4.5, 55.5, 50 + s * 4, 51.5); x.closePath(); paint(x, '#ffe9a8', '#ff9a3c', 1); x.beginPath(); x.ellipse(50 + s * 11.2, 52.4, 1.7, 4, 0, 0, TAU); paint(x, '#17120a'); }); else { x.translate(6, 7); x.scale(0.88, 0.88); eye(x, 37, v, rgb); eye(x, 63, v, rgb); } x.restore();
      },
      live: { over: (x, rgb, v, t) => {
        // the clock runs on, and now and then it takes a few seconds back, as its boss does. The still picture shows twenty past eight
        const k = Math.floor((t || 0) / 11), f = (t || 0) - k * 11, w = k * 4.5 + Math.min(f, 9.5) - 5 * step(f, 9.5, 11), tick = Math.floor(w * 2) + step(w * 2 - Math.floor(w * 2), 0, 0.3), hand = (a, r0, r1, col, wd) => { x.beginPath(); x.moveTo(50 + Math.cos(a) * r0, 61 + Math.sin(a) * r0); x.lineTo(50 + Math.cos(a) * r1, 61 + Math.sin(a) * r1); paint(x, null, col, wd); };
        for (const [a, b, r, n, d] of [[39.6, 68.2, 11, 10, 1], [65, 63, 8, 8, -1.25]]) stamp(x, 'cog' + r, a, b, r * 2 + 3, w * 0.8 * d, c => cog(c, 0, 0, r, n, 'rgba(255,207,74,.3)')); // the works, seen through the dial
        hand(2.473 + w * TAU / 60, 0, 12.1, '#fff', 3.6); hand(0.55 + w * TAU / 7, 0, 18.2, '#fff', 2.4); hand(1.28 + tick * TAU / 12, -4.6, 16.2, '#ff5a4a', 1.1); dot(x, 50, 61, 3.2, GOLD);
      } },
    },
    maxwell: {
      name: 'Maxwell’s Demon', desc: 'Sorts the mice by speed.', boss: 'maxwell', fit: [0.89, 50, 58], outline: demonOutline, ears: false, face: false, whiskers: false,
      behind: x => {
        for (const [a, h] of [[55, 9], [62, 14], [69, 11], [76, 7]]) { poly(x, [[a - 3.4, 82], [a + 3.4, 82], [a + 0.4, 83 + h]]); paint(x, '#d4f0ff', '#7cc4ff', 1); } // icicles on the cold side
      },
      under: x => inside(x, () => {
        const g = x.createLinearGradient(14, 0, 86, 0); g.addColorStop(0, '#ff5a36'); g.addColorStop(0.44, '#6a1a34'); g.addColorStop(0.5, '#2a1030'); g.addColorStop(0.56, '#1c2f66'); g.addColorStop(1, '#4ab0ff'); x.fillStyle = g; x.fillRect(0, 0, 100, 100); // half hot, half cold
      }, demonOutline),
      over: (x, rgb, v) => {
        both(s => { x.beginPath(); x.moveTo(50 + s * 8, 32); x.bezierCurveTo(50 + s * 10, 20, 50 + s * 26, 22, 50 + s * 27, 3); x.bezierCurveTo(50 + s * 37, 17, 50 + s * 32, 30, 50 + s * 21, 34); x.quadraticCurveTo(50 + s * 14, 36, 50 + s * 8, 32); const g = x.createLinearGradient(0, 34, 0, 3); g.addColorStop(0, s < 0 ? '#7a1420' : '#173a86'); g.addColorStop(1, s < 0 ? '#ff7a4a' : '#8fdcff'); paint(x, g, s < 0 ? '#ffc0a8' : '#d4f0ff', 1.6); x.beginPath(); for (const [a, b, c, d] of [[15, 25.5, 19, 32.5], [21, 21, 27.5, 27.5], [25.5, 13.5, 31.5, 17.5]]) { x.moveTo(50 + s * a, b); x.lineTo(50 + s * c, d); } paint(x, null, s < 0 ? 'rgba(255,192,168,.7)' : 'rgba(212,240,255,.7)', 1.4); });
        eye(x, 37, v, rgb); eye(x, 63, v, rgb); if (v !== 2) { x.beginPath(); both(s => { x.moveTo(50 + s * 22, 40); x.lineTo(50 + s * 6, 46); }); paint(x, null, '#12091a', 4.4); }
        x.beginPath(); x.moveTo(35.5, 65); x.quadraticCurveTo(50, 71, 64.5, 65); x.quadraticCurveTo(61, 79, 50, 79); x.quadraticCurveTo(39, 79, 35.5, 65); x.closePath(); paint(x, '#12091a', 'rgba(255,255,255,.85)', 1.3); x.fillStyle = '#fff'; for (const [a, b, h] of [[40.5, 67.3, 6], [45.2, 68.3, 4], [50, 68.6, 4], [54.8, 68.3, 4], [59.5, 67.3, 6]]) { poly(x, [[a - 2.2, b], [a + 2.2, b], [a, b + h]]); x.fill(); }
        poly(x, [[47, 60.5], [53, 60.5], [50, 64]]); x.fill();
      },
      live: {
        behind: (x, rgb, v, t) => { // the tail swishes
          const s = t === null ? 0 : Math.sin(t * 3.1) * 0.75 + Math.sin(t * 5.3) * 0.25, a = 7 + s * 6, b = 66 + s * 1.5;
          x.beginPath(); x.moveTo(26, 81); x.bezierCurveTo(1 - s * 5, 96, -1 - s * 7, 78, a, b); paint(x, null, HOT, 4); x.translate(a, b); x.rotate(s * 0.75); x.fillStyle = HOT; poly(x, [[3, -12], [-7, 1], [7, 3]]); x.fill();
        },
        over: (x, rgb, v, t) => { // fast molecules on the hot side, slow ones on the cold side
          [[25, 62, 33, 57, 4], [23.5, 75, 30, 79, 3], [31, 70.5, 25.5, 68.5, 3.6], [28.5, 43.5, 35.5, 38.5, 1.6]].forEach(([a, b, c, d, r], k) => { const at = q => [a + r * Math.sin(q * (9 + k * 1.7) + k * 2), b + r * Math.sin(q * (11.3 - k * 1.3) + k)]; if (t !== null) { [a, b, c, d] = [...at(t), ...at(t - 0.09)]; } x.beginPath(); x.moveTo(c, d); x.lineTo(a, b); paint(x, null, 'rgba(255,214,120,.6)', 2.2); dot(x, a, b, 2.3, '#fff3c4'); });
          [[76, 62], [70, 76], [77, 73], [67, 70]].forEach(([a, b], k) => { const q = (t || 0) * 0.8 + k * 1.9, r = t === null ? 0 : 2; dot(x, a + r * Math.sin(q), b + r * Math.cos(q * 1.3), 2.1, '#d4f0ff'); });
        },
      },
    },
    die: {
      name: 'The Celestial Die', desc: 'Always lands on six feet. Four, usually.', boss: 'die', fillCol: '#2c2158', face: false, whiskers: OUTER,
      under: x => inside(x, () => { const g = x.createLinearGradient(0, 14, 0, 84); g.addColorStop(0, '#5a45ad'); g.addColorStop(1, '#251b4c'); x.fillStyle = g; x.fillRect(0, 0, 100, 100); box(x, 23.5, 35.5, 53, 42, 7); paint(x, 'rgba(12,8,30,.32)'); }), // one face of the die, set into the cat
      over: x => smile(x, '#f1edff'),
      live: {
        sway: (t, id) => { const f = t % 2.6; if (f > 0.6) return null; const q = f / 0.6; return [0, -3 * Math.sin(q * PI), 0.2 * Math.sin(q * TAU) * (luck(id, Math.floor(t / 2.6)) < 0.5 ? -1 : 1)]; },
        over: (x, rgb, v, t, id) => { // it rolls, and every cat lands on its own number. The eyes are the middle row, shut for a one. The still picture shows a six
          const k = Math.floor(t / 2.6), f = t - k * 2.6, n = t === null ? 6 : 1 + Math.floor(6 * luck(id * 7 + 1, f < 0.55 ? k * 40 + 1000 + Math.floor(f / 0.075) : k)), e = n === 1 && !v ? 1 : v;
          for (const [a, b, m] of [[32, 40.5, 4], [68, 72.5, 4], [68, 40.5, 6], [32, 72.5, 6]]) if (n >= m) dot(x, a, b, 3.7, '#f1edff');
          eye(x, 36, e, rgb); eye(x, 64, e, rgb); dot(x, 50, 63.6, n % 2 ? 4 : t === null ? 3 : 2.2, '#ff3b55');
        },
      },
    },
    slit: {
      name: 'The Double Slit', desc: 'Goes through both doors to come back in.', boss: 'slit', fillCol: '#0c1524', fit: [0.82, 50, 90], face: false, whiskers: false,
      behind: x => both(s => { box(x, s < 0 ? -7 : 77, 46.5, 30, 11, 1.5); paint(x, '#22344a', CYAN, 1.8); x.beginPath(); for (const a of [2, 8, 14]) { x.moveTo(50 + s * (56 - a), 49); x.lineTo(50 + s * (53 - a), 55); } paint(x, null, 'rgba(76,242,255,.45)', 1.2); }), // the barrier
      under: x => inside(x, () => {
        const g = x.createLinearGradient(0, 28, 0, 62); g.addColorStop(0, 'rgba(76,242,255,.5)'); g.addColorStop(1, 'rgba(76,242,255,0)'); poly(x, [[48, 28], [52, 28], [68, 62], [32, 62]]); paint(x, g); // the beam, on its way to both
        x.globalCompositeOperation = 'lighter'; for (const e of [37, 63]) for (let j = -8; j <= 8; j++) { const a = j * 0.105, k = Math.cos(j * 1.05) ** 2 * (1 - Math.abs(j) / 10); x.beginPath(); x.moveTo(e, 60); x.lineTo(e + Math.sin(a) * 34, 60 + Math.cos(a) * 34); paint(x, null, rgba([76, 242, 255], 0.12 + 0.42 * k), 1.5); }
      }),
      over: (x, rgb, v) => {
        for (const e of [37, 63]) { if (v > 1) { eye(x, e, v, rgb); continue; } const h = v ? 3.4 : 25; box(x, e - 5, 50 - h / 2 - 2.4, 10, h + 4.8, 5); paint(x, 'rgba(76,242,255,.35)'); box(x, e - 3.6, 50 - h / 2 - 1, 7.2, h + 2, 3.6); paint(x, 'rgba(76,242,255,.6)'); box(x, e - 2.2, 50 - h / 2, 4.4, h, 2.2); paint(x, '#fff'); }
        x.save(); x.translate(0, -3.5); x.fillStyle = rgbStr(rgb); poly(x, [[47, 63], [53, 63], [50, 66.5]]); x.fill(); smile(x, '#fff'); x.restore();
        // the electron gun: a steel barrel in copper windings
        const g = x.createLinearGradient(33, 0, 67, 0); g.addColorStop(0, '#22344a'); g.addColorStop(0.45, '#7fa3c4'); g.addColorStop(1, '#1b2a3a'); poly(x, [[41, 17], [59, 17], [54.5, 26], [45.5, 26]]); paint(x, '#0b1220', CYAN, 1.6); box(x, 33, -14, 34, 32, 4); paint(x, g, CYAN, 2.2);
        x.beginPath(); for (let k = 0; k < 4; k++) { x.moveTo(31.5, -9 + k * 6.6); x.quadraticCurveTo(50, -3.5 + k * 6.6, 68.5, -9 + k * 6.6); } paint(x, null, '#7a4a12', 4.4); x.beginPath(); for (let k = 0; k < 4; k++) { x.moveTo(31.5, -9 + k * 6.6); x.quadraticCurveTo(50, -3.5 + k * 6.6, 68.5, -9 + k * 6.6); } paint(x, null, '#ffb84a', 2.8);
        glow(x, 50, 28, 9, '76,242,255', 0.9); dot(x, 50, 28, 2.8, '#fff');
      },
      live: { over: (x, rgb, v, t, id) => { // one electron at a time: out of the gun, through both slits, and one spot on the screen. The spots add up to fringes
        const T = 1.5, k = Math.floor(t / T), f = t === null ? 0 : t / T - k, P = j => Math.exp(-j * j / 7), hit = q => { let u = luck(id + 3, q) * 4.69, j = -4; while (j < 4 && (u -= P(j)) > 0) j++; return j; };
        for (let j = -4; j <= 4; j++) { const e = Math.abs(j) > 3 ? 1.9 : 2.4; x.fillStyle = rgba([190, 250, 255], 0.2 + 0.8 * P(j)); x.fillRect(50 + j * 7.4 - (j < 0 ? e : 2.4), 74.5, e + 2.4, 5.4); }
        if (t === null) return;
        const hits = f > 0.68 ? [[k, (f - 0.68) * T]] : []; hits.push([k - 1, (f + 0.32) * T]); for (const [q, age] of hits) { const g = 1 - age / 0.95, X = 50 + hit(q) * 7.4; if (g > 0) { x.globalAlpha *= g; lamp(x, X, 76.5, 8, '190,250,255'); dot(x, X, 76.8, 2.8, '#fff'); x.globalAlpha /= g; } }
        if (f < 0.2) { const y = lerp(28, 38, f / 0.2); lamp(x, 50, y, 9, '76,242,255'); dot(x, 50, y, 2.6, '#fff'); }
        else if (f < 0.42) { const q = (f - 0.2) / 0.22; for (const s of [-1, 1]) { const X = 50 + s * 13 * q, Y = lerp(38, 50, q); lamp(x, X, Y, 7, '76,242,255'); dot(x, X, Y, 1.9, 'rgba(255,255,255,.75)'); } }
        else if (f < 0.68) { const q = (f - 0.42) / 0.26; for (const e of [37, 63]) for (const d of [0, 5]) { const r = 3 + q * 16 - d; if (r > 1) { x.beginPath(); x.arc(e, 60, r, PI * 0.2, PI * 0.8); paint(x, null, `rgba(160,248,255,${0.9 * (1 - q * 0.6)})`, 1.6); } } }
      } },
    },
    threebody: {
      name: 'The Three-Body Problem', desc: 'One cat is a pet. Three have no closed form.', boss: 'threebody', fillCol: '#2a1a08', fit: [0.72, 50, 88], whiskers: false,
      live: {
        back: (x, rgb, v, t) => { // two suns chase each other round the figure-eight orbit, a third of a turn apart
          x.beginPath(); for (let k = 0; k <= 48; k++) { const a = k / 48 * TAU; x.lineTo(50 + 45 * Math.sin(a), 44 + 40 * Math.sin(a) * Math.cos(a)); } paint(x, null, 'rgba(236,231,255,.5)', 1.5);
          SUNS.forEach(([hot, col, c3, a0, b0], i) => {
            const q = (t || 0) * TAU / 6.5 + i * TAU / 3, a = t === null ? a0 : 50 + 45 * Math.sin(q), b = t === null ? b0 : 44 + 40 * Math.sin(q) * Math.cos(q);
            stamp(x, 'sun' + i, a, b, 40, 0, c => {
              glow(c, 0, 0, 17, c3, 0.75); c.beginPath(); for (let k = 0; k < 12; k++) { const u = (k + 0.5) / 12 * TAU, r = k % 2 ? 14 : 16; c.moveTo(Math.cos(u) * 10, Math.sin(u) * 10); c.lineTo(Math.cos(u) * r, Math.sin(u) * r); } paint(c, null, col, 1.5);
              const g = c.createRadialGradient(-3, -3, 0, 0, 0, 12); g.addColorStop(0, '#fff'); g.addColorStop(0.4, hot); g.addColorStop(1, col); c.beginPath(); c.moveTo(-9, -4); c.lineTo(-9.5, -15); c.lineTo(-2.5, -9.7); c.lineTo(2.5, -9.7); c.lineTo(9.5, -15); c.lineTo(9, -4); c.arc(0, 0, 10.4, -0.4, PI + 0.4); c.closePath(); paint(c, g);
              for (const e of [-3.8, 3.8]) { c.beginPath(); c.ellipse(e, 0, 1.6, 2.6, 0, 0, TAU); paint(c, '#1a0f1e'); } c.beginPath(); c.moveTo(-2, 4); c.quadraticCurveTo(0, 6, 2, 4); paint(c, null, '#1a0f1e', 1);
            });
          });
        },
        behind: (x, rgb, v, t) => { x.beginPath(); for (let k = 0; k < 22; k++) { const a = k / 22 * TAU + 0.07, r = Math.min(32 / Math.abs(Math.cos(a)), 25 / Math.abs(Math.sin(a))) + (k % 2 ? 11 : 18) + (t === null ? 0 : 3 * Math.sin(t * 4 + k * 2.4)); x.moveTo(50 + Math.cos(a - 0.09) * 34, 57 + Math.sin(a - 0.09) * 34); x.lineTo(50 + Math.cos(a) * r, 57 + Math.sin(a) * r); x.lineTo(50 + Math.cos(a + 0.09) * 34, 57 + Math.sin(a + 0.09) * 34); x.closePath(); } paint(x, '#ffb02e'); }, // the third sun is the cat
      },
      under: x => inside(x, () => {
        const g = x.createRadialGradient(44, 50, 4, 50, 58, 50); g.addColorStop(0, '#ffe07a'); g.addColorStop(0.45, '#ffab2e'); g.addColorStop(1, '#c2480e'); x.fillStyle = g; x.fillRect(0, 0, 100, 100);
        for (const [a, b, r, q] of [[27, 72, 4.5, 3], [71, 76, 6, 3], [74, 40, 3.6, 2.6], [30, 38, 3, 2], [50, 38, 2.6, 1.8]]) { x.beginPath(); x.ellipse(a, b, r, q, -0.3, 0, TAU); paint(x, 'rgba(150,44,6,.55)'); }
      }),
      over: (x, rgb, v) => { if (!v) for (const e of [37, 63]) { x.beginPath(); x.ellipse(e, 53, 7.2, 9.6, 0, 0, TAU); paint(x, null, '#5a1e04', 2.2); } smile(x, '#4a1804'); x.fillStyle = '#4a1804'; poly(x, [[47, 63], [53, 63], [50, 66.5]]); x.fill(); },
    },
    oscillator: {
      name: 'The Harmonic Oscillator', desc: 'Back and forth all night, at one frequency.', boss: 'oscillator', fit: [0.68, 50, 62], outline: roundOutline, ears: [[26, 16.5], [28.5, 27.5], [36, 23.5]], whiskers: false, fillCol: '#4a0a4e',
      under: x => inside(x, () => { const g = x.createRadialGradient(42, 44, 3, 50, 54, 46); g.addColorStop(0, '#ff8ae6'); g.addColorStop(0.45, '#d42ab4'); g.addColorStop(1, '#5a0a66'); x.fillStyle = g; x.fillRect(0, 0, 100, 100); }, roundOutline),
      over: x => smile(x, '#fff'),
      live: {
        // it swings between its springs, wider in a higher state, and it is never quite still in the lowest one
        state: t => [0, 1, 2, 3, 2, 1][Math.floor(t / 4) % 6], shift: t => { const w = n => Math.sqrt(2 * n + 1) * 3.1, L = CAT_SKINS.oscillator.live, a = w(L.state(t)), b = w(L.state(Math.max(0, t - 4))); return Math.sin(t * 3.6) * lerp(b, a, step(t % 4, 0, 0.6)); },
        sway: t => [CAT_SKINS.oscillator.live.shift(t), 0, 0],
        back: (x, rgb, v, t) => {
          const d = t === null ? 0 : CAT_SKINS.oscillator.live.shift(t), n = t === null ? 0 : CAT_SKINS.oscillator.live.state(t);
          [[31, 0.75], [36.5, 0.5], [42, 0.3]].forEach(([r, a], i) => { x.beginPath(); x.arc(50, 54, r, 0, TAU); paint(x, null, `rgba(228,90,255,${t === null ? a : i < n ? 0.85 : 0.22})`, 1.7); }); // its energy levels, lit up to the state it is in
          both(s => { const X = q => 50 + s * q, end = 23 + s * d, p = (42.6 - 2.8 - end) / 7; x.beginPath(); x.moveTo(X(46), 57); x.lineTo(X(44), 57); for (let k = 0; k < 8; k++) x.lineTo(X(42.6 - k * p), 57 + (k % 2 ? 4.4 : -4.4)); x.lineTo(X(end), 57); paint(x, null, '#2a0c34', 4.4); paint(x, null, WHITE, 1.9); box(x, s < 0 ? 1.5 : 95, 43, 3.5, 28, 1); paint(x, '#8f86b8', WHITE, 1); });
        },
        behind: (x, rgb, v, t) => { const L = CAT_SKINS.oscillator.live; for (const [d, a] of t === null ? [[-11, 0.4], [11, 0.4]] : [[(L.shift(t - 0.14) - L.shift(t)) * 1.5, 0.45], [(L.shift(t - 0.26) - L.shift(t)) * 1.5, 0.25]]) { x.save(); x.translate(d, 0); roundOutline(x); paint(x, null, `rgba(255,120,230,${a})`, 2.4); x.restore(); } }, // where it just was
        over: (x, rgb, v, t) => { // the state |n⟩, and which one
          x.beginPath(); x.moveTo(43.5, 28); x.lineTo(43.5, 38.5); x.moveTo(55, 28); x.lineTo(58, 33.2); x.lineTo(55, 38.5); if (t === null) { x.moveTo(47, 38); x.lineTo(47, 32); x.moveTo(47, 34); x.quadraticCurveTo(51.5, 29.5, 51.8, 34); x.lineTo(51.8, 38); } paint(x, null, '#fff', 1.9);
          if (t !== null) { const n = CAT_SKINS.oscillator.live.state(t); segs(x, String(n), n === 1 ? 45.8 : 47.2, 29.8, 4.2, 7.6, 0, '#fff'); }
        },
      },
    },
    cyclotron: {
      name: 'The Cyclotron', desc: 'Chases its tail at a constant frequency.', boss: 'cyclotron', fillCol: '#0b1222', fit: [0.84, 50, 54], outline: roundOutline, ears: false, face: false, whiskers: false,
      live: { behind: (x, rgb, v, t) => { // a proton spirals out from behind it, always at the same number of turns a second, and leaves. Then the next one
        const T = 2.6, f = t === null ? 1 : (t / T) % 1, a1 = t === null ? 5.62 : 5.62 + f * TAU * 3, r1 = t === null ? 52 : 34 + 18 * f, back = t === null ? 3.42 : Math.min(3.42, f * TAU * 3), r0 = t === null ? 40 : r1 - 18 * back / (TAU * 3), end = t === null ? 1 : 1 - step(f, 0.9, 1), X = 50 + Math.cos(a1) * r1, Y = 56 + Math.sin(a1) * r1;
        for (const [q, al] of t === null ? [[1, 1]] : [[1, 0.35], [0.6, 0.35], [0.3, 0.6]]) { const m = lerp(r1, r0, q); spiral(x, 50, 56, m, r1, a1 - back * q, a1, t === null ? 90 : 26); paint(x, null, `rgba(76,200,255,${0.35 * al * end})`, 4.5); paint(x, null, `rgba(191,234,255,${al * end})`, 2); }
        x.globalAlpha *= end; lamp(x, X, Y, 11, '143,220,255'); dot(x, X, Y, 4, '#fff');
      } },
      under: x => inside(x, () => {
        x.fillStyle = HOT; x.fillRect(10, 0, 36, 24.5); x.fillStyle = '#4a86ff'; x.fillRect(54, 0, 36, 24.5); // a pole on each ear
        x.save(); x.translate(50, 56); x.rotate(0.3); both(s => { const g = x.createLinearGradient(s * 34, -30, 0, 28); g.addColorStop(0, '#5d7499'); g.addColorStop(1, '#1a2438'); x.beginPath(); x.arc(s * 3.6, 0, 26.5, s < 0 ? PI / 2 : -PI / 2, s < 0 ? PI * 1.5 : PI / 2); x.closePath(); paint(x, g, s < 0 ? '#ff4a5e' : '#5a94ff', 3); }); // the two dees
        x.beginPath(); x.moveTo(0, -30); for (let k = 0; k < 6; k++) x.lineTo(k % 2 ? 1.7 : -1.7, -24 + k * 3.6); x.moveTo(0, 9); for (let k = 0; k < 5; k++) x.lineTo(k % 2 ? 1.7 : -1.7, 12 + k * 3.6); paint(x, null, '#bff3ff', 1.3); x.restore(); // sparks in the gap
        spiral(x, 50, 56, 4, 24, 0.6, 14.4); paint(x, null, 'rgba(190,236,255,.28)', 1.5);
      }, roundOutline),
      over: (x, rgb, v) => {
        x.save(); x.translate(0, -7); eye(x, 36, v, rgb); eye(x, 64, v, rgb); x.restore(); glow(x, 50, 57, 11, '143,220,255', 0.95); dot(x, 50, 57, 3.8, '#fff'); x.save(); x.translate(0, -4.5); smile(x, '#fff'); x.restore(); // the source is its nose
      },
    },
    bell: {
      name: 'The Local Realist', desc: 'Insists it was only ever in one place.', boss: 'bell', fillCol: '#1d1233', fit: [0.86, 50, 86], face: false, whiskers: false,
      behind: x => {
        x.setLineDash([4, 4]); x.beginPath(); x.moveTo(10, 88); x.quadraticCurveTo(50, 106, 90, 88); paint(x, null, 'rgba(255,96,200,.85)', 2);
      },
      over: (x, rgb, v) => {
        x.beginPath(); x.moveTo(43.5, 35); x.bezierCurveTo(38, 32, 36.5, 38.5, 40.5, 38.8); x.bezierCurveTo(45, 39.2, 43, 45.4, 37.6, 42.6); x.moveTo(53.5, 34.5); x.lineTo(47.5, 37.4); x.lineTo(53.5, 40.3); x.moveTo(47.5, 43.2); x.lineTo(53.5, 43.2); x.moveTo(57.8, 36.2); x.bezierCurveTo(59, 32.4, 64.5, 33.8, 63, 37.6); x.quadraticCurveTo(61, 40.6, 57.6, 43.3); x.lineTo(63.8, 43.3); paint(x, null, '#ffb0e6', 1.7); // S ≤ 2
        x.save(); x.translate(0, 4); eye(x, 36, v, rgb); eye(x, 64, v, rgb); x.restore(); dot(x, 50, 61, 3.9, '#ff60c8'); x.fillStyle = '#ff60c8'; poly(x, [[48.6, 61.5], [51.4, 61.5], [53.6, 69.5], [46.4, 69.5]]); x.fill(); // the keyhole
      },
      live: {
        T: 2.3, // seconds for one pair of particles
        behind: (x, rgb, v, t) => { // the shackle: once all four pairs of settings are tested it springs open, and the cat shuts it again
          const T = CAT_SKINS.bell.live.T, k = Math.floor((t || 0) / T), f = (t || 0) / T - k, up = t !== null && k % 4 === 3 ? step(f, 0.66, 0.74) * (1 - step(f, 0.93, 1)) : 0;
          x.translate(66, 30 - 7 * up); x.rotate(0.3 * up); x.translate(-66, -30); x.beginPath(); x.moveTo(34, 36); x.lineTo(34, 13); x.bezierCurveTo(34, -9, 66, -9, 66, 13); x.lineTo(66, 36); paint(x, null, '#ff60c8', 10); paint(x, null, '#4a2a6e', 6); paint(x, null, '#e9d4ff', 1.8);
        },
        over: (x, rgb, v, t, id) => { // the two detectors turn to new angles, a pair of particles flies out, and each one lights up + or -
          const T = CAT_SKINS.bell.live.T, k = Math.floor((t || 0) / T), f = (t || 0) / T - k, still = t === null, set = (j, s) => s ? [-0.95, -2.1][(j >> 1) & 1] : [-2.3, -1.2][j & 1], done = f > 0.6, n = k % 4;
          const q = [0, 1].map(s => still ? set(0, s) : lerp(set(k + 3, s), set(k, s), step(f, 0, 0.2))), plus = luck(id + 11, k) < 0.5, same = luck(id + 12, k) < Math.sin((set(k, 0) - set(k, 1)) / 2) ** 2; // a singlet: opposite results at equal angles
          for (let i = 0; i < 4; i++) { box(x, 30.5 + i * 10.3, 73.5, 7.8, 4.6, 1.4); paint(x, (still ? i !== 1 : i < n || (i === n && done)) ? '#ffd0ee' : 'rgba(255,255,255,.18)'); } // the pairs of settings tested so far
          [[9, CYAN], [91, '#ff60c8']].forEach(([a, col], s) => {
            const p = still || (s && !same ? !plus : plus), on = still || done; x.beginPath(); x.arc(a, 77, 14, 0, TAU); paint(x, '#140c24', col, 3); if (!still && f > 0.6 && f < 0.75) { x.beginPath(); x.arc(a, 77, 14, 0, TAU); paint(x, 'rgba(255,255,255,.28)'); }
            for (const m of [true, false]) { x.beginPath(); x.arc(a, 77, 9, PI * (m ? 1.05 : 1.55), PI * (m ? 1.5 : 1.95)); paint(x, null, on && p === m ? col : 'rgba(236,231,255,.3)', 3); }
            x.beginPath(); x.moveTo(a, 79); x.lineTo(a + Math.cos(q[s]) * 10, 79 + Math.sin(q[s]) * 10); paint(x, null, '#fff', 2.2); dot(x, a, 79, 2.4, '#fff');
            if (!still && f > 0.28 && f < 0.6) { const u = 0.5 + (s ? 1 : -1) * 0.5 * (f - 0.28) / 0.32, X = (1 - u) ** 2 * 10 + 2 * u * (1 - u) * 50 + u * u * 90, Y = (1 - u) ** 2 * 88 + 2 * u * (1 - u) * 106 + u * u * 88; lamp(x, X, Y, 8, '255,190,240'); dot(x, X, Y, 2.8, '#fff'); }
          });
        },
      },
    },
    apparatus: {
      name: 'The Apparatus', desc: 'This time the cat is holding the flask.', boss: 'apparatus', fillCol: '#2b2448', fit: [0.8, 51, 95], face: false, whiskers: false,
      behind: x => {
        box(x, 6, 66.5, 20, 10, 2); paint(x, '#b9bfd0', '#5b6278', 1.6); glow(x, -1, 71.5, 13, '140,255,90', 0.8); x.beginPath(); x.arc(-1, 71.5, 9, 0, TAU); paint(x, '#3d5a1e', '#b6ff7a', 2); // the Geiger tube, and the source it listens to
        for (let k = 0; k < 3; k++) { const a = -PI / 2 + k * TAU / 3; x.beginPath(); x.moveTo(-1, 71.5); x.arc(-1, 71.5, 7, a - 0.5, a + 0.5); x.closePath(); paint(x, '#e8ff8a'); } dot(x, -1, 71.5, 1.8, '#3d5a1e');
      },
      over: (x, rgb, v) => {
        x.beginPath(); x.arc(50, 46, 12, PI, TAU); x.closePath(); paint(x, '#efe8cc', '#9a93c4', 1.4); x.beginPath(); for (let k = 1; k < 6; k++) { const a = PI + k / 6 * PI; x.moveTo(50 + Math.cos(a) * 8.6, 46 + Math.sin(a) * 8.6); x.lineTo(50 + Math.cos(a) * 10.6, 46 + Math.sin(a) * 10.6); } paint(x, null, '#4a4260', 1); // the meter
        x.save(); x.translate(0, 3); eye(x, 34, v, rgb); eye(x, 66, v, rgb); x.translate(0, -7); x.fillStyle = rgbStr(rgb); poly(x, [[47, 63], [53, 63], [50, 66.5]]); x.fill(); smile(x, rgbStr(rgb)); x.restore();
        box(x, 35, 68.5, 30, 10.5, 2); paint(x, '#0b1a12', '#5b5280', 1.2);
        x.beginPath(); for (const s of [-1, 1]) for (const [b, d] of [[59, 52.5], [62, 58.5]]) { x.moveTo(50 + s * 25, b); x.lineTo(50 + s * 47, d); } paint(x, null, rgba(rgb, 0.7), 1.6);
        const flask = () => { x.beginPath(); x.moveTo(45, -14); x.lineTo(45, -2.5); x.arc(50, 12.5, 15.8, -PI / 2 - 0.33, -PI / 2 + 0.33, true); x.lineTo(55, -14); x.closePath(); }; // the flask of poison
        glow(x, 50, 14, 24, '93,255,122', 0.45); flask(); paint(x, 'rgba(30,60,50,.75)'); x.save(); flask(); x.clip(); x.beginPath(); x.moveTo(30, 9); x.quadraticCurveTo(42, 5, 50, 9); x.quadraticCurveTo(58, 13, 70, 9); x.lineTo(70, 32); x.lineTo(30, 32); x.closePath(); paint(x, '#4dff72'); x.restore();
        flask(); paint(x, null, WHITE, 2.4); x.beginPath(); x.arc(50, 12.5, 11.6, PI * 1.02, PI * 1.32); paint(x, null, 'rgba(255,255,255,.8)', 2); box(x, 43.5, -18, 13, 5.6, 1.6); paint(x, '#c48e55', '#5a3a1c', 1.4);
      },
      live: {
        T: 1.8,
        now: (t, id) => { // time comes in pairs of turns, and the atom decays in one of the two: which one is up to chance, and different for every cat
          const k = Math.floor(t / 1.8), b = k >> 1, w = luck(id + 5, b) < 0.5 ? 0 : 1, f = t / 1.8 - k, hit = (k & 1) === w; return { f, hit, n: 42 + b + ((k & 1) > w || (hit && f > 0.3) ? 1 : 0) };
        },
        behind: (x, rgb, v, t, id) => { // the hammer falls, and stops just short of the glass
          const { f, hit } = t === null ? { hit: false } : CAT_SKINS.apparatus.live.now(t, id), q = hit ? 0.24 * step(f, 0.3, 0.46) - 0.36 * step(f, 0.46, 0.53) + 0.12 * step(f, 0.78, 1) + (f > 0.53 && f < 0.7 ? 0.015 * Math.sin(f * 110) : 0) : 0;
          x.translate(90, 44); x.rotate(q); x.beginPath(); x.moveTo(0, 0); x.lineTo(-6, -47); paint(x, null, '#4a2f14', 7.5); paint(x, null, '#c48e55', 4.4); x.translate(-7.5, -50); x.rotate(-0.14); box(x, -15, -8, 28, 15, 2.5); paint(x, '#8f98b8', WHITE, 2); x.fillStyle = 'rgba(255,255,255,.35)'; x.fillRect(-12, -5.5, 22, 3);
        },
        over: (x, rgb, v, t, id) => {
          const s = t === null ? null : CAT_SKINS.apparatus.live.now(t, id), q = !s ? -0.7994 : -2.6 + 0.07 * Math.sin(t * 23) + (s.hit && s.f > 0.3 ? 2.1 * Math.exp(-(s.f - 0.3) * 4.5) : 0);
          x.beginPath(); x.moveTo(50, 45.4); x.lineTo(50 + Math.cos(q) * 10, 45.4 + Math.sin(q) * 10); paint(x, null, '#d0182a', 1.8); dot(x, 50, 45.4, 1.6, '#2a2140'); // the meter's needle jumps at every decay, and the counter counts it
          segs(x, String(s ? s.n % 10000 : 42).padStart(4, '0'), 38.4, 70.6, 3.8, 6.2, 6.4, '#8cffb0');
          if (s && s.hit && s.f > 0.14 && s.f < 0.32) { const X = lerp(-1, 22, (s.f - 0.14) / 0.18); lamp(x, X, 71.5, 9, '190,255,120'); dot(x, X, 71.5, 2.6, '#fff'); }
          [[43, 17, 2.6], [55, 21, 2], [51, 14, 1.4], [58, 15, 1.3], [47, 24, 1.5]].forEach(([a, b, r], j) => { if (t !== null) { const u = (t * (0.22 + j * 0.03) + j * 0.37) % 1; b = 25.5 - u * 14; a += Math.sin(t * 2.4 + j * 2) * 1.6 + (50 - a) * Math.max(0, (b - 18) / 9); r *= Math.min(1, (1 - u) * 6, u * 6); } dot(x, a, b, r, '#d4ffdc'); }); // it simmers
        },
      },
    },
  };
})();
const SKIN_COST = Object.fromEntries(Object.entries(CAT_SKINS).map(([k, v]) => [k, v.cost || 0]));

// ----- colour palettes -----
//   stops   the colours round the wavefunction's phase wheel, four of them (Newton's prism has its seven): the cats, their shots and the bonds between them
//           The order matters: a lone cat wears the first, two cats the first and third, four cats all of them. So the first stands out on the
//           background, and the third is clearly different from it, but not red if that can be helped (test/cabinet.mjs measures both)
//           a cat on its own wears the first one, so never start with a red: it would look like an enemy
//   flat    each colour keeps its own slice of the wheel instead of blending into the next   group the heading it sits under in the cabinet
//   fx superposition effects and coherence drops   mark halos and rings on special cats   focus the focus ring and hit dot
//   hud, hud2 the HUD's accents: all is well, and take care (red, for danger, never changes)   power power-ups   back the background's grid
// Enemies, their bullets and every warning keep their colours, so a palette never hides danger.
// No two may look alike: test/cabinet.mjs measures how far apart they are.
// a palette's icon, 192 across: a cat in each of its colours, side by side in front of its background. In a blended palette the cats melt together lower down
function palIcon(c, P) {
  const T = P.back ? backTheme(P) : THEMES[0], stops = P.stops || PHASE_DEFAULT, n = stops.length, w = 176 / n, fit = Math.sqrt(w / 44), tops = [84, 58, 96, 70, 88, 60, 78], faces = [0, 3, 0, 1, 0, 3, 0], ink = (col, k) => rgbStr(mixRGB(col, [14, 10, 26], k));
  c.save(); c.beginPath(); c.roundRect(8, 8, 176, 176, 26); c.clip(); c.fillStyle = rgbStr(mixRGB(T.bg, T.grid, 0.45)); c.fillRect(0, 0, 192, 192); c.lineJoin = c.lineCap = 'round';
  stops.forEach((col, j) => { // the box cat's head on a long body
    c.save(); c.translate(8 + j * w, tops[j]); c.beginPath(); for (const [x, y] of [[0, 9], [0, 0.16], [0.1, -0.27], [0.35, 0], [0.65, 0], [0.9, -0.27], [1.02, 0.16], [1.02, 9]]) c.lineTo(x * w, y * w); c.fillStyle = rgbStr(col); c.fill(); c.restore();
  });
  if (!P.flat) {
    const m = makeCanvas(192, 192), x = m.getContext('2d'), g = x.createLinearGradient(8 + w / 2, 0, 184 - w / 2, 0), f = x.createLinearGradient(0, 130, 0, 162);
    for (let i = 0; i <= 24; i++) g.addColorStop(i / 24, rgbStr(wheelRGB(stops, false, i / 24 * (n - 1) / n))); x.fillStyle = g; x.fillRect(0, 0, 192, 192);
    f.addColorStop(0, 'rgba(0,0,0,0)'); f.addColorStop(1, '#000'); x.globalCompositeOperation = 'destination-in'; x.fillStyle = f; x.fillRect(0, 0, 192, 192); c.drawImage(m, 0, 0);
  }
  stops.forEach((col, j) => { // ears, eyes (open with a sparkle, smiling or closed) and a mouth
    const v = faces[j], ey = 0.38 * w; c.save(); c.translate(8 + j * w, tops[j]);
    c.fillStyle = ink(col, 0.28); for (const q of [0, 1]) { c.beginPath(); for (const [x, y] of [[0.14, -0.11], [0.12, 0.07], [0.27, 0.01]]) c.lineTo((q ? 1 - x : x) * w, y * w); c.fill(); }
    c.fillStyle = c.strokeStyle = ink(col, 0.86);
    for (const e of [0.27, 0.73]) {
      const x = e * w, r = 0.116 * w / fit ** 0.5; c.beginPath();
      if (!v) { c.ellipse(x, ey, r, r * 1.24, 0, 0, TAU); c.fill(); c.fillStyle = '#fff'; c.beginPath(); c.arc(x + r * 0.29, ey - r * 0.37, r * 0.38, 0, TAU); c.fill(); c.fillStyle = c.strokeStyle; continue; }
      if (v === 3) { c.moveTo(x - 0.1 * w, ey + 0.05 * w); c.lineTo(x, ey - 0.07 * w); c.lineTo(x + 0.1 * w, ey + 0.05 * w); } else { c.moveTo(x - 0.1 * w, ey); c.quadraticCurveTo(x, ey + 0.1 * w, x + 0.1 * w, ey); }
      c.lineWidth = 3.4 * fit; c.stroke();
    }
    c.lineWidth = 2.2 * fit; c.beginPath(); c.moveTo(0.4 * w, 0.62 * w); c.quadraticCurveTo(0.45 * w, 0.69 * w, 0.5 * w, 0.62 * w); c.quadraticCurveTo(0.55 * w, 0.69 * w, 0.6 * w, 0.62 * w); c.stroke(); c.restore();
  });
  c.restore();
}
const PAL_GROUPS = { Festivals: ['Festivals', 'They are here all year.'], Flat: ['Flat colours', 'One colour jumps to the next instead of blending into it.'] };
const PALETTES = {
  default: { name: 'Domain colouring', stops: null, cost: 0 },
  mono: { name: 'Chalk', cost: 1, stops: [[246, 248, 238], [250, 226, 138], [82, 164, 110], [150, 204, 240]],
    fx: [190, 238, 202], mark: [255, 255, 255], focus: [250, 255, 236], hud: [220, 242, 224], hud2: [255, 228, 134], power: [170, 230, 180], back: [44, 158, 88] },
  grey: { name: 'Greyscale', cost: 1, stops: [[255, 255, 255], [212, 212, 212], [102, 102, 102], [156, 156, 156]],
    fx: [214, 214, 214], mark: [255, 255, 255], focus: [255, 255, 255], hud: [250, 250, 250], hud2: [170, 170, 170], power: [226, 226, 226], back: [40, 40, 40] },
  viridis: { name: 'Viridis', cost: 2, stops: [[50, 188, 128], [60, 122, 192], [142, 62, 164], [253, 231, 50]],
    fx: [120, 226, 130], mark: [253, 231, 60], focus: [244, 255, 120], hud: [112, 220, 112], hud2: [253, 231, 60], power: [190, 236, 80], back: [112, 50, 156] },
  sunset: { name: 'Sunset', cost: 2, stops: [[255, 198, 112], [246, 128, 150], [122, 112, 214], [255, 128, 84]],
    fx: [255, 188, 150], mark: [255, 214, 140], focus: [255, 240, 180], hud: [255, 166, 146], hud2: [255, 226, 120], power: [255, 200, 120], back: [140, 80, 150] },
  ice: { name: 'Ice', cost: 2, stops: [[214, 246, 255], [130, 214, 255], [110, 164, 255], [255, 255, 255]],
    fx: [170, 230, 255], mark: [255, 255, 255], focus: [255, 255, 255], hud: [120, 206, 255], hud2: [232, 250, 255], power: [190, 240, 255], back: [104, 164, 214] },
  phosphor: { name: 'Old terminal', cost: 2, stops: [[36, 206, 82], [14, 136, 58], [150, 224, 138], [14, 168, 84]],
    fx: [92, 212, 116], mark: [168, 230, 156], focus: [196, 238, 176], hud: [44, 208, 88], hud2: [184, 226, 104], power: [138, 218, 94], back: [12, 92, 40] },
  peppermint: { name: 'Peppermint', cost: 2, group: 'Flat', flat: true, stops: [[255, 250, 250], [255, 72, 92], [110, 236, 190], [206, 252, 232]],
    fx: [150, 246, 210], mark: [255, 255, 255], focus: [255, 255, 255], hud: [130, 244, 204], hud2: [255, 216, 224], power: [255, 184, 196], back: [186, 62, 84] },
  ember: { name: 'Ember', cost: 2, stops: [[255, 190, 84], [138, 126, 130], [196, 66, 44], [255, 104, 20]],
    fx: [255, 176, 90], mark: [255, 206, 120], focus: [255, 240, 170], hud: [255, 168, 72], hud2: [226, 218, 216], power: [255, 198, 100], back: [136, 66, 46] },
  ocean: { name: 'Deep sea', cost: 2, stops: [[140, 244, 206], [24, 196, 214], [28, 112, 232], [255, 138, 118]],
    fx: [100, 240, 226], mark: [255, 190, 170], focus: [214, 255, 246], hud: [60, 216, 226], hud2: [255, 184, 158], power: [130, 250, 206], back: [18, 92, 178] },
  candy: { name: 'Candy', cost: 2, stops: [[255, 140, 206], [150, 222, 255], [255, 240, 150], [196, 164, 255]],
    fx: [170, 230, 255], mark: [255, 240, 160], focus: [255, 250, 200], hud: [255, 164, 220], hud2: [255, 240, 150], power: [190, 255, 214], back: [168, 116, 224] },
  forest: { name: 'Forest', cost: 2, stops: [[92, 168, 66], [196, 216, 104], [186, 126, 76], [238, 228, 196]],
    fx: [196, 226, 120], mark: [240, 214, 150], focus: [250, 246, 196], hud: [188, 208, 104], hud2: [244, 186, 136], power: [226, 190, 120], back: [96, 86, 44] },
  starlight: { name: 'Starlight', cost: 2, stops: [[255, 168, 110], [255, 236, 200], [160, 196, 255], [255, 255, 255]],
    fx: [180, 210, 255], mark: [255, 228, 180], focus: [255, 255, 255], hud: [176, 204, 255], hud2: [255, 224, 176], power: [255, 238, 210], back: [44, 50, 112] },
  ultraviolet: { name: 'Ultraviolet', cost: 2, stops: [[226, 156, 255], [112, 76, 244], [150, 72, 255], [206, 84, 255]],
    fx: [214, 150, 255], mark: [240, 180, 255], focus: [246, 220, 255], hud: [186, 130, 255], hud2: [244, 196, 255], power: [226, 180, 255], back: [104, 44, 224] },
  sakura: { name: 'Sakura', cost: 2, stops: [[255, 176, 204], [255, 244, 248], [160, 206, 120], [176, 132, 116]],
    fx: [255, 200, 220], mark: [255, 236, 242], focus: [255, 246, 250], hud: [255, 188, 212], hud2: [196, 228, 150], power: [200, 234, 160], back: [150, 92, 104] },
  aurora: { name: 'Aurora', cost: 2, stops: [[56, 255, 146], [30, 206, 190], [186, 92, 255], [130, 255, 96]],
    fx: [90, 255, 196], mark: [206, 160, 255], focus: [214, 255, 220], hud: [70, 250, 160], hud2: [206, 160, 255], power: [150, 255, 130], back: [16, 112, 104] },
  neon: { name: 'Neon', cost: 2, stops: [[196, 255, 0], [255, 24, 160], [0, 246, 214], [70, 96, 255]],
    fx: [0, 246, 214], mark: [196, 255, 0], focus: [230, 255, 90], hud: [196, 255, 40], hud2: [255, 130, 222], power: [110, 255, 220], back: [170, 10, 140] },
  quark: { name: 'Colour charge', cost: 2, group: 'Flat', flat: true, stops: [[76, 120, 255], [255, 66, 66], [64, 226, 96], [245, 245, 255]],
    fx: [245, 245, 255], mark: [255, 255, 255], focus: [255, 255, 255], hud: [226, 230, 245], hud2: [255, 236, 130], power: [255, 255, 255], back: [104, 106, 128] },
  synth: { name: 'Synthwave', cost: 2, stops: [[255, 44, 176], [146, 54, 244], [52, 120, 255], [255, 132, 120]],
    fx: [255, 130, 220], mark: [255, 176, 90], focus: [255, 226, 130], hud: [255, 140, 226], hud2: [255, 184, 90], power: [130, 190, 255], back: [96, 30, 190] },
  infrared: { name: 'Infrared', cost: 3, stops: [[255, 146, 20], [236, 44, 112], [126, 50, 206], [255, 250, 180]],
    fx: [255, 170, 60], mark: [255, 250, 180], focus: [255, 255, 220], hud: [255, 162, 50], hud2: [255, 246, 170], power: [255, 220, 110], back: [116, 34, 160] },
  hubble: { name: 'Hubble', cost: 3, stops: [[22, 156, 170], [104, 214, 204], [255, 176, 56], [196, 104, 40]],
    fx: [80, 220, 214], mark: [255, 200, 110], focus: [255, 240, 200], hud: [72, 204, 204], hud2: [255, 190, 90], power: [255, 206, 124], back: [18, 92, 108] },
  cmb: { name: 'Microwave sky', cost: 3, stops: [[250, 206, 120], [130, 204, 250], [40, 84, 226], [226, 72, 36]],
    fx: [130, 200, 255], mark: [255, 230, 120], focus: [255, 244, 170], hud: [112, 180, 255], hud2: [255, 190, 90], power: [255, 206, 120], back: [40, 72, 214] },
  nobel: { name: 'Gold medal', cost: 4, stops: [[255, 210, 84], [204, 142, 40], [255, 246, 206], [255, 190, 50]],
    fx: [255, 224, 130], mark: [255, 246, 206], focus: [255, 252, 220], hud: [255, 204, 70], hud2: [255, 248, 206], power: [255, 232, 150], back: [168, 124, 36] },
  // festivals
  christmas: { name: 'Christmas', cost: 1, group: 'Festivals', stops: [[255, 206, 84], [232, 40, 48], [255, 250, 244], [36, 164, 78]],
    fx: [236, 248, 255], mark: [255, 214, 100], focus: [255, 250, 230], hud: [116, 226, 130], hud2: [255, 214, 100], power: [255, 220, 120], back: [22, 112, 58] },
  fairy: { name: 'Fairy lights', cost: 2, group: 'Festivals', flat: true, stops: [[255, 184, 44], [56, 214, 92], [64, 134, 255], [255, 84, 84]],
    fx: [255, 226, 160], mark: [255, 200, 80], focus: [255, 246, 200], hud: [255, 206, 110], hud2: [130, 240, 150], power: [255, 170, 226], back: [24, 70, 62] },
  newyear: { name: 'New Year’s Eve', cost: 2, group: 'Festivals', stops: [[248, 226, 164], [208, 214, 230], [84, 102, 210], [214, 176, 104]],
    fx: [226, 230, 246], mark: [250, 230, 170], focus: [255, 250, 224], hud: [248, 226, 164], hud2: [190, 204, 255], power: [240, 210, 140], back: [28, 38, 120] },
  holi: { name: 'Holi', cost: 2, group: 'Festivals', stops: [[255, 222, 20], [40, 210, 80], [140, 70, 240], [255, 40, 150]],
    fx: [255, 190, 224], mark: [255, 255, 255], focus: [255, 255, 236], hud: [255, 132, 200], hud2: [255, 224, 50], power: [130, 240, 140], back: [206, 40, 130] },
  diwali: { name: 'Diwali', cost: 2, group: 'Festivals', stops: [[255, 208, 88], [186, 72, 40], [128, 76, 206], [255, 128, 12]],
    fx: [255, 214, 130], mark: [255, 224, 140], focus: [255, 246, 206], hud: [255, 206, 92], hud2: [208, 182, 255], power: [255, 186, 90], back: [72, 44, 190] },
  eid: { name: 'Eid', cost: 2, group: 'Festivals', stops: [[18, 160, 108], [250, 244, 222], [226, 184, 88], [96, 200, 160]],
    fx: [150, 236, 196], mark: [244, 214, 130], focus: [255, 250, 224], hud: [236, 204, 116], hud2: [150, 236, 196], power: [250, 236, 190], back: [12, 96, 84] },
  lunar: { name: 'Lunar New Year', cost: 2, group: 'Festivals', stops: [[255, 204, 64], [232, 32, 36], [255, 238, 196], [255, 116, 36]],
    fx: [255, 214, 110], mark: [255, 220, 110], focus: [255, 246, 190], hud: [255, 206, 84], hud2: [130, 226, 170], power: [255, 226, 130], back: [176, 22, 28] },
  halloween: { name: 'Halloween', cost: 2, group: 'Festivals', stops: [[255, 124, 12], [136, 72, 214], [156, 240, 44], [216, 226, 250]],
    fx: [180, 250, 100], mark: [240, 232, 206], focus: [250, 250, 200], hud: [180, 250, 90], hud2: [255, 162, 44], power: [240, 232, 206], back: [76, 30, 116] },
  valentine: { name: 'Valentine', cost: 2, group: 'Festivals', stops: [[255, 190, 198], [255, 236, 232], [196, 34, 84], [255, 58, 108]],
    fx: [255, 176, 196], mark: [255, 226, 226], focus: [255, 240, 240], hud: [255, 160, 184], hud2: [255, 232, 206], power: [255, 200, 206], back: [168, 34, 78] },
  // more flat ones
  prism: { name: 'Newton’s prism', cost: 2, group: 'Flat', flat: true, stops: [[178, 84, 240], [92, 84, 230], [60, 150, 255], [70, 214, 80], [255, 232, 50], [255, 146, 30], [255, 60, 50]],
    fx: [255, 255, 255], mark: [255, 255, 255], focus: [255, 255, 255], hud: [150, 214, 255], hud2: [255, 232, 90], power: [255, 190, 110], back: [84, 84, 104] },
  hydrogen: { name: 'Hydrogen lines', cost: 2, group: 'Flat', flat: true, stops: [[60, 216, 255], [96, 92, 255], [150, 70, 236], [255, 48, 56]],
    fx: [130, 226, 255], mark: [255, 200, 200], focus: [220, 246, 255], hud: [96, 220, 255], hud2: [255, 176, 160], power: [170, 200, 255], back: [36, 30, 70] },
  handheld: { name: 'Pocket console', cost: 2, group: 'Flat', flat: true, stops: [[232, 236, 140], [186, 198, 52], [140, 154, 44], [96, 112, 50]],
    fx: [216, 228, 120], mark: [236, 244, 170], focus: [240, 248, 180], hud: [206, 212, 60], hud2: [246, 248, 190], power: [226, 232, 120], back: [128, 134, 20] },
  primary: { name: 'Primary colours', cost: 2, group: 'Flat', flat: true, stops: [[0, 206, 60], [24, 96, 255], [255, 226, 0], [255, 34, 34]],
    fx: [255, 244, 150], mark: [255, 255, 255], focus: [255, 255, 255], hud: [255, 226, 0], hud2: [110, 170, 255], power: [120, 240, 140], back: [24, 60, 190] },
  bauhaus: { name: 'Bauhaus', cost: 2, group: 'Flat', flat: true, stops: [[246, 196, 34], [48, 104, 200], [240, 230, 208], [224, 58, 44]],
    fx: [240, 230, 208], mark: [246, 206, 70], focus: [255, 246, 220], hud: [240, 226, 196], hud2: [246, 200, 50], power: [140, 190, 255], back: [122, 106, 84] },
  // more blended ones
  twilight: { name: 'Twilight', cost: 2, stops: [[226, 217, 226], [106, 136, 192], [104, 66, 140], [184, 92, 92]],
    fx: [190, 206, 230], mark: [236, 224, 232], focus: [246, 236, 246], hud: [156, 182, 222], hud2: [236, 190, 176], power: [226, 214, 230], back: [84, 60, 116] },
  starry: { name: 'Starry night', cost: 2, stops: [[130, 186, 206], [250, 206, 60], [42, 88, 196], [60, 110, 150]],
    fx: [160, 210, 230], mark: [250, 216, 90], focus: [255, 246, 180], hud: [130, 186, 226], hud2: [250, 212, 80], power: [250, 226, 130], back: [26, 60, 150] },
  soap: { name: 'Soap film', cost: 2, stops: [[226, 112, 186], [120, 214, 150], [240, 206, 110], [80, 160, 226]],
    fx: [170, 236, 210], mark: [250, 220, 140], focus: [240, 255, 230], hud: [150, 226, 190], hud2: [246, 170, 214], power: [244, 214, 130], back: [90, 110, 130] },
  cherenkov: { name: 'Cherenkov glow', cost: 2, stops: [[186, 228, 255], [60, 172, 255], [24, 92, 255], [70, 70, 255]],
    fx: [120, 200, 255], mark: [200, 236, 255], focus: [214, 240, 255], hud: [80, 170, 255], hud2: [190, 230, 255], power: [140, 210, 255], back: [8, 50, 214] },
};

// ----- bullet trails -----
// add(c, x, y, u, v, l, a, pass) adds one shot to a path shared by every shot of its colour: the bullet is at (x, y) flying along
// (u, v), its tail may reach back l, and it is a seconds old. Pass 0 is the coloured shape and pass 1 its bright core.
//   len how long it looks   w line widths, or fill   al alpha for each pass   core colour of pass 1
//   tones  the shape is drawn in parts (pass 0, part k) and this is each part's colour: 0 the cat's own, always on the bullet itself, 1 and 2 the
//          palette's colours that stand out most next to it (TONES in 00_util)   The core stays short, so it doesn't wash them out
//   paint(c, ci) instead of add: draws one whole shot flying right from 0 0, for colours that blend into each other
//   frames, period         the busier shapes are drawn once into sprites, this many over one period in seconds, and turned to fit
const TRAILS = (() => {
  const disc = (c, x, y, r) => { c.moveTo(x + r, y); c.arc(x, y, r, 0, TAU); };
  const drop = (c, x, y, u, v, r, L) => { const q = Math.atan2(v, u); c.moveTo(x - u * L, y - v * L); c.lineTo(x - v * r, y + u * r); c.arc(x, y, r, q + PI / 2, q - PI / 2, true); c.closePath(); };
  const fade = (c, x0, x1, stops) => { const g = c.createLinearGradient(x0, 0, x1, 0); for (const [f, col] of stops) g.addColorStop(f, col); return g; };
  const curve = (c, x, y, u, v, n, at) => { for (let k = 0; k <= n; k++) { const [d, s] = at(k / n), X = x - u * d - v * s, Y = y - v * d + u * s; if (k) c.lineTo(X, Y); else c.moveTo(X, Y); } }; // d back along the flight, s sideways
  const line = [3.6, 1.3];
  return {
    bolt: { name: 'Bolts', cost: 0, len: 20, w: line, al: [0.6, 0.95], tones: [0, 1], add(c, x, y, u, v, l, a, pass, part) { const L = Math.min(l, 23.6), [p, q] = pass ? [0, 0.45] : part ? [0.66, 1] : [0, 0.5]; c.moveTo(x - u * L * p, y - v * L * p); c.lineTo(x - u * L * q, y - v * L * q); } },
    photon: { name: 'Photons', cost: 1, len: 36, frames: 6, period: TAU / 30, w: [2.8, 1], tones: [0, 1], add(c, x, y, u, v, l, a, pass, part) { const L = Math.min(l, 36), p = part && !pass ? 0.54 : 0, n = pass ? 0.4 : 0.46; curve(c, x, y, u, v, 9, k => { const f = p + k * n; return [L * f, Math.sin(f * 15 + a * 30) * 4.2 * (1 - f * 0.35)]; }); } },
    pixel: { name: 'Pixels', cost: 1, len: 26, fill: true, tones: [0, 1, 2], add(c, x, y, u, v, l, a, pass, part) { const [d, r] = pass ? [0, 1.7] : [[0, 4], [12, 3], [22, 2.2]][part]; if (d <= l) c.rect(x - u * d - r, y - v * d - r, r * 2, r * 2); } },
    comet: {
      name: 'Comets', cost: 2, len: 54, frames: 1, paint(c, ci) { // one colour melts into the next, and the tail thins out
        const [a, b, d] = TONES[ci].map(i => PAL[i]); c.fillStyle = fade(c, 0, -54, [[0, rgba(a, 0.85)], [0.16, rgba(a, 0.85)], [0.44, rgba(b, 0.85)], [0.56, rgba(b, 0.8)], [0.84, rgba(d, 0.7)], [1, rgba(d, 0.3)]]);
        c.beginPath(); drop(c, 0, 0, 1, 0, 4.4, 54); c.fill(); c.fillStyle = fade(c, 0, -9, [[0, 'rgba(255,255,255,.95)'], [0.3, 'rgba(255,255,255,.85)'], [1, 'rgba(255,255,255,0)']]); c.beginPath(); drop(c, 0, 0, 1, 0, 1.7, 9); c.fill();
      },
    },
    vector: { name: 'Vectors', cost: 2, len: 26, w: [2.8, 1], tones: [0, 1], add(c, x, y, u, v, l, a, pass, part) { const L = Math.min(l, 24); if (part && !pass) { c.moveTo(x - u * L, y - v * L); c.lineTo(x - u * 2, y - v * 2); return; } c.moveTo(x - u * 3 - v * 6, y - v * 3 + u * 6); c.lineTo(x + u * 5, y + v * 5); c.lineTo(x - u * 3 + v * 6, y - v * 3 - u * 6); } },
    quill: { name: 'Ink', cost: 2, len: 38, fill: true, over: true, core: '#120d22', tones: [0, 1, 2], add(c, x, y, u, v, l, a, pass, part) { if (pass || !part) drop(c, x, y, u, v, pass ? 2.1 : 4.2, Math.min(l, pass ? 14 : 26)); else if (l > 33) { if (part === 1) disc(c, x - u * 31 - v * 2, y - v * 31 + u * 2, 2.2); else disc(c, x - u * 38 + v * 1.4, y - v * 38 - u * 1.4, 1.5); } } },
    heart: { name: 'Hearts', cost: 2, len: 32, fill: true, tones: [0, 1, 2], add(c, x, y, u, v, l, a, pass, part) { const [d, k] = pass ? [0, 0.42] : [[0, 1], [16, 0.62], [27, 0.42]][part], X = x - u * d, Y = y - v * d; if (d && l < d) return; c.moveTo(X, Y + 6.5 * k); c.bezierCurveTo(X - 11 * k, Y - k, X - 5 * k, Y - 9 * k, X, Y - 3 * k); c.bezierCurveTo(X + 5 * k, Y - 9 * k, X + 11 * k, Y - k, X, Y + 6.5 * k); } },
    star: {
      name: 'Stardust', cost: 2, len: 42, fill: true, tones: [0, 1, 2], add(c, x, y, u, v, l, a, pass, part) {
        if (part && !pass) { [[14, 3, 2.3], [21, -2.5, 1.9], [29, 1.5, 1.5], [37, -1, 1.1]].forEach(([d, s, r], i) => { if (d <= l && 1 + i % 2 === part) disc(c, x - u * d - v * s, y - v * d + u * s, r); }); return; }
        const R = pass ? 4 : 8.5; for (let k = 0; k < 8; k++) { const r = k % 2 ? R * 0.3 : R, q = a * 9 + k * PI / 4; if (k) c.lineTo(x + Math.cos(q) * r, y + Math.sin(q) * r); else c.moveTo(x + Math.cos(q) * r, y + Math.sin(q) * r); } c.closePath();
      },
    },
    bubble: { name: 'Bubble chamber', cost: 2, len: 34, frames: 1, w: [1.9, 1.2], tones: [0, 1, 2], add(c, x, y, u, v, l, a, pass, part) { if (pass) { c.moveTo(x - 3.2, y); c.arc(x, y, 3.2, PI, PI * 1.5); return; } [[0, 0, 5.8], [11, 1.5, 3.7], [19, -1.5, 2.5], [25.5, 0.5, 1.6], [31, 0, 1]].forEach(([d, s, r], i) => { if (d <= l && (i ? 2 - i % 2 : 0) === part) disc(c, x - u * d - v * s, y - v * d + u * s, r); }); } },
    lines: { name: 'Spectral lines', cost: 2, len: 32, w: [2.6, 1], cap: 'butt', tones: [0, 1, 2], add(c, x, y, u, v, l, a, pass, part) { [0, 13, 21, 26, 29.5, 32].forEach((d, i) => { if (d > l || (pass ? i : i % 3 !== part)) return; const h = (pass ? 4 : 7) * (1 - d / 70); c.moveTo(x - u * d - v * h, y - v * d + u * h); c.lineTo(x - u * d + v * h, y - v * d - u * h); }); } }, // spaced like the hydrogen series, closing up towards its limit
    paw: { name: 'Paw prints', cost: 2, len: 36, fill: true, tones: [0, 1, 2], add(c, x, y, u, v, l, a, pass, part) { if (pass) { disc(c, x + v * 2.5, y - u * 2.5, 1.8); return; } const [d, o, k] = [[0, -2.5, 1], [17, 3.5, 0.72], [31, -2, 0.5]][part], X = x - u * d - v * o, Y = y - v * d + u * o; if (d && l <= d) return; disc(c, X, Y, 3.9 * k); for (const [f, s] of [[3.8, -5.2], [6.8, -1.9], [6.8, 1.9], [3.8, 5.2]]) disc(c, X + (u * f - v * s) * k, Y + (v * f + u * s) * k, 1.8 * k); } },
    fish: { name: 'Fish', cost: 2, len: 8, fill: true, tones: [0, 1], add(c, x, y, u, v, l, a, pass, part) { if (pass) { disc(c, x + u * 4.5, y + v * 4.5 - 0.8, 1.5); return; } const w = Math.sin(a * 40) * 2.4, P = (f, s) => [x + u * f - v * s, y + v * f + u * s]; if (!part) { c.moveTo(...P(10, 0)); c.quadraticCurveTo(...P(3, 9), ...P(-6, 0)); c.quadraticCurveTo(...P(3, -9), ...P(10, 0)); return; } c.moveTo(...P(-5, 0)); c.lineTo(...P(-14, 5.5 + w)); c.lineTo(...P(-11.5, w * 0.6)); c.lineTo(...P(-14, -5.5 + w)); c.closePath(); } },
    zap: { name: 'Lightning', cost: 2, len: 38, w: [3, 1.2], tones: [0, 1], add(c, x, y, u, v, l, a, pass, part) { const t = a * 24 | 0, L = Math.min(l, 40), p = k => { const s = k ? (k % 2 ? 1 : -1) * (3.6 + 2.6 * Math.sin(t * 7.3 + k * 3.1)) * (k === 5 ? 0.2 : 1) : 0, d = k ? L * k / 5 : -4; return [x - u * d - v * s, y - v * d + u * s]; }, [i, j] = pass ? [0, 2] : part ? [3, 5] : [0, 3]; c.moveTo(...p(i)); for (let k = i + 1; k <= j; k++) c.lineTo(...p(k)); } },
    yarn: { name: 'Yarn', cost: 2, len: 38, frames: 1, w: [2.4, 0.9], tones: [0, 1], add(c, x, y, u, v, l, a, pass, part) { const L = Math.min(l, 40); if (pass || !part) disc(c, x, y, pass ? 2.2 : 4); else curve(c, x, y, u, v, 18, f => { const q = f * TAU * 2.5 + 2; return [8 + (L - 8) * f + Math.sin(q) * 4, Math.cos(q) * 3.6]; }); } },
    packet: { name: 'Wave packets', cost: 3, len: 36, frames: 6, period: TAU / 40, w: [2.4, 0.9], tones: [0, 1], add(c, x, y, u, v, l, a, pass, part) { const L = Math.min(l, 46), o = part && !pass ? PI / 2 : 0, [p, n] = pass ? [0.25, 0.4] : [0, 1]; curve(c, x, y, u, v, 20, k => { const f = p + k * n; return [L * f - 6, Math.sin(f * 26 - a * 40 + o) * 10 * Math.exp(-(((f - 0.45) / 0.22) ** 2))]; }); } }, // the real and the imaginary part
    rainbow: {
      name: 'Prism', cost: 3, len: 42, frames: 1, paint(c) { // a real rainbow, the same in every palette
        c.lineCap = 'round'; c.lineWidth = 4.4; c.strokeStyle = fade(c, 0, -44, ['#ff3c3c', '#ff9628', '#ffe63c', '#3ce15a', '#32beff', '#5a5aff', '#be50ff'].map((q, i) => [i / 6, q])); c.globalAlpha *= 0.9;
        c.beginPath(); c.moveTo(0, 0); c.lineTo(-44, 0); c.stroke(); c.lineWidth = 1.4; c.strokeStyle = 'rgba(255,255,255,.9)'; c.beginPath(); c.moveTo(0.5, 0); c.lineTo(-6, 0); c.stroke();
      },
    },
    pair: { name: 'Entangled pairs', cost: 3, len: 38, frames: 6, period: TAU / 26, w: [2.4, 0.9], tones: [0, 1], add(c, x, y, u, v, l, a, pass, part) { const L = Math.min(l, 40), q = a * 26 + 0.9; for (const g of pass ? [5.2, -5.2] : [part ? -5.2 : 5.2]) { const s = Math.sin(q) * g; if (!pass) curve(c, x, y, u, v, 10, f => [L * f, Math.sin(f * 8.5 + q) * g]); disc(c, x - v * s, y + u * s, pass ? 0.9 : 1.8); } } }, // each partner in its own colour
    glyph: { name: 'Equations', cost: 4, len: 0, sprite: true },
  };
})();
const TRAIL_GLYPHS = ['ψ', 'ħ', '∂', 'Δ', 'π', 'Σ', '∞', '∇'];
const trailGlyph = (ci, k) => cached('tg' + ci + ':' + k, 66, 66, (x, S) => { x.font = '600 50px Qmath, serif'; x.textAlign = 'center'; x.textBaseline = 'middle'; const g = x.createLinearGradient(0, S * 0.3, 0, S * 0.74); g.addColorStop(0.35, rgbStr(mixRGB(PAL[ci], [255, 255, 255], 0.35))); g.addColorStop(0.75, rgbStr(mixRGB(PAL[TONES[ci][1]], [255, 255, 255], 0.15))); x.fillStyle = g; x.fillText(TRAIL_GLYPHS[k % TRAIL_GLYPHS.length], S / 2, S / 2 + 2); });
// one shot flying right, drawn into a sprite: 58 units of room behind it, 12 ahead, 12 to each side
const TRAIL_BACK = 58, TRAIL_W = 70, TRAIL_H = 24;
const trailSprite = (T, ci, k) => cached('tr' + T.name + ci + ':' + k, TRAIL_W * 2.5, TRAIL_H * 2.5, x => { x.scale(2.5, 2.5); x.globalCompositeOperation = 'lighter'; trailPath(x, T, ci, 1, f => f(TRAIL_BACK, TRAIL_H / 2, 1, 0, 59, (k + 0.02) / T.frames * (T.period || 1), 0)); });
// draws every shot of one colour in one style. each(f) calls f(x, y, u, v, l, age, k) once a shot; k stays the same for the life of a shot
function drawTrail(ctx, T, ci, alpha, each) {
  if (T.sprite) { ctx.globalAlpha = Math.min(1, alpha * 1.4); each((x, y, u, v, l, a, k) => ctx.drawImage(trailGlyph(ci, k), x - 13, y - 13, 26, 26)); return; }
  if (!T.frames) { trailPath(ctx, T, ci, alpha, each); return; }
  const m = ctx.getTransform(); ctx.globalAlpha = alpha;
  each((x, y, u, v, l, a) => { // a new shot grows to its full size as it leaves the cat
    const s = clamp(l / 59, 0.3, 1), p = u * s, q = v * s; ctx.setTransform(m.a * p + m.c * q, m.b * p + m.d * q, m.c * p - m.a * q, m.d * p - m.b * q, m.a * x + m.c * y + m.e, m.b * x + m.d * y + m.f);
    ctx.drawImage(trailSprite(T, ci, T.period ? (a / T.period % 1) * T.frames | 0 : 0), -TRAIL_BACK, -TRAIL_H / 2, TRAIL_W, TRAIL_H);
  });
  ctx.setTransform(m);
}
function trailPath(ctx, T, ci, alpha, each) {
  if (T.paint) { each((x, y, u, v) => { ctx.save(); ctx.transform(u, v, -v, u, x, y); ctx.globalAlpha = alpha; T.paint(ctx, ci); ctx.restore(); }); return; }
  const parts = (T.tones || [0]).map(t => TONES[ci][t]), al = T.al || [0.8, 0.95]; ctx.lineCap = T.cap || 'round'; ctx.lineJoin = 'round';
  for (let p = 0; p <= parts.length; p++) {
    const core = p === parts.length ? 1 : 0; ctx.globalAlpha = al[core] * alpha; ctx.strokeStyle = ctx.fillStyle = core ? T.core || 'rgba(255,255,255,0.9)' : PAL_CSS[parts[p]]; if (T.w) ctx.lineWidth = T.w[core];
    ctx.beginPath(); each((x, y, u, v, l, a) => T.add(ctx, x, y, u, v, l, a, core, p)); if (T.fill) ctx.fill(); else ctx.stroke();
  }
}
