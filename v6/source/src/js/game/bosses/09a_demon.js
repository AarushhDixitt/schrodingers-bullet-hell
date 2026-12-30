// ===== What Maxwell's Demon looks like (the fight itself is in 09b_bosses.js) =====
// A puppet: head, hips, hands and feet each hang on a spring, so arms, legs, fork and tail follow through by themselves. It scampers up the
// pole, slides down it like a firefighter, leans out on the cat's side and peeks round the other. x = 0 is the pole, y is the arena's.
const DEMON = { hot: '#c93027', cold: '#246fc4', hot2: '#8c1b2c', cold2: '#174689', line: '#d8b49e', ink: '#140a1c' };
class DemonPoint {
  constructor(x, y) { this.x = x; this.y = y; this.vx = this.vy = 0; }
  to(x, y, k, dt) { const c = 1.24 * Math.sqrt(k); this.vx += ((x - this.x) * k - this.vx * c) * dt; this.vy += ((y - this.y) * k - this.vy * c) * dt; this.x += this.vx * dt; this.y += this.vy * dt; }
}
class DemonPuppet {
  constructor(y) {
    Object.assign(this, { y, vy: 0, t: rand(0, 9), mode: '', side: 1, cyc: 0, look: [1, 0], whee: 0, roll: 0, sq: 0, blink: 1, blinkT: 1, recoil: 0, jab: 0.35, fa: 0.2, fav: 0, tail: 0, tailV: 0, lift: 0, twirl: 0, twirlT: 2.5 });
    this.p = {}; for (const [n, x, dy] of [['head', 26, 0], ['hip', 40, 74], ['hA', 0, -60], ['hB', 76, 34], ['fA', -6, 122], ['fB', 8, 138]]) this.p[n] = new DemonPoint(x, y + dy);
  }
  // y: where it hangs. cx, cy: the cat, seen from the pole. mode: '' at work, 'fire' the fork points at the cat, 'dizzy' it hangs from one hand while it erases. dx: how far the pole has moved
  step(dt, y, cx, cy, mode, dx = 0) {
    if (!(dt > 0)) return; if (Math.abs(y - this.y) > 300) for (const o of Object.values(this.p)) o.y += y - this.y; // carried off: don't stretch across the arena
    if (this.mode === 'dizzy' && mode !== 'dizzy') this.twirlT = 0.5; // awake again, and showing off
    for (const k of ['head', 'hip', 'hB', 'fA', 'fB']) this.p[k].x -= clamp(dx * 0.6, -4, 4); // a sliding wall drags it along
    this.mode = mode; const n = Math.min(12, Math.ceil(dt * 120)), y0 = this.y; for (let i = 1; i <= n; i++) this.tick(Math.min(dt / n, 1 / 60), y0 + (y - y0) * i / n, cx, cy);
  }
  tick(dt, y, cx, cy) {
    this.t += dt; const P = this.p, t = this.t, diz = this.mode === 'dizzy', fire = this.mode === 'fire', want = cx >= 0 ? 1 : -1;
    this.vy = lerp(this.vy, (y - this.y) / dt, damp(6, dt)); this.y = y; this.side = lerp(this.side, want, damp(7, dt)); const T = diz ? this.hang() : this.climb(dt, fire);
    this.roll = lerp(this.roll, T.roll, damp(12, dt)); this.whee = lerp(this.whee, T.whee || 0, damp(9, dt)); this.recoil = Math.max(0, this.recoil - dt * 5);
    if (fire) {
      const sx = P.head.x + want * 10, sy = P.head.y + 44, a = Math.atan2(cy - sy, cx - sx), r = 62 - this.recoil * 20; T.hB = [sx + Math.cos(a) * r, sy + Math.sin(a) * r]; T.fork = a + PI / 2;
      if ((this.jab -= dt) <= 0) { this.jab = 0.34; this.recoil = 1; }
    }
    if (this.twirl > 0) this.twirl = Math.max(0, this.twirl - dt * (fire || diz ? 2.4 : 0.85)); else if (!fire && !diz && (this.twirlT -= dt) <= 0) { this.twirl = 1; this.twirlT = rand(5, 9); }
    const K = { head: 340, hip: 230, hA: 2400, hB: fire ? 700 : 190, fA: 1500, fB: 1100 }; for (const k in K) P[k].to(T[k][0], T[k][1], T[k][2] || K[k], dt);
    this.fav += (angDiff(this.fa, T.fork) * (fire ? 420 : 130) - this.fav * (fire ? 28 : 12)) * dt; this.fa += this.fav * dt;
    this.tailV += ((clamp(-P.hip.vx * 0.0052, -1.5, 1.5) - this.tail) * 60 - this.tailV * 6) * dt; this.tail += this.tailV * dt; this.lift = lerp(this.lift, clamp(-P.hip.vy * 0.004, -0.9, 0.9), damp(3.6, dt));
    const l = Math.hypot(cx - P.head.x, cy - P.head.y) || 1, q = damp(7, dt); this.look[0] = lerp(this.look[0], (cx - P.head.x) / l, q); this.look[1] = lerp(this.look[1], (cy - P.head.y) / l, q);
    if ((this.blinkT -= dt) <= 0) this.blinkT = rand(1.4, 4.4); this.blink = this.blinkT < 0.13 ? Math.abs(this.blinkT / 0.065 - 1) : 1; this.sq = lerp(this.sq, clamp(P.head.vy * 0.0011, -0.2, 0.2), damp(15, dt));
  }
  hang() { // from one hand, swinging a little, every part a bit later than the one above it
    const A = 0.2, w = 2, d = this.side < 0 ? -1 : 1, gy = this.y - 60, at = (r, late) => { const a = A * Math.sin((this.t - late) * w) + this.side * 0.12; return [Math.sin(a) * r, gy + Math.cos(a) * r]; };
    const h = at(74, 0), hb = at(158, 0.3), f1 = at(212, 0.34), f2 = at(206, 0.42);
    return { hA: [0, gy], head: [h[0] + d * 6, h[1]], hip: at(150, 0.14), hB: [hb[0] + d * 34, hb[1]], fA: [f1[0] - 12, f1[1], 90], fB: [f2[0] + 13, f2[1], 80], fork: PI * 0.94 * d + A * Math.sin(this.t * w), roll: d * 0.18 - A * Math.sin(this.t * w) };
  }
  climb(dt, fire) {
    const v = clamp(this.vy / 130, -1.5, 1.5), run = clamp(-v, 0, 1), fall = clamp(v, 0, 1), idle = 1 - Math.max(run, fall), s = this.side, y = this.y; this.cyc += dt * (3 + run * 15);
    const st = Math.sin(this.cyc) * run, b = Math.sin(this.t * 2.6) * idle, peek = Math.sin(this.t * 0.9) > 0.55 && !fire ? idle : 0;
    return { head: [s * (26 + b * 5 - fall * 12) * (1 - peek * 1.9), y + b * 4 - run * 5 + Math.abs(st) * 7 + fall * 7], hip: [s * (40 + b * 4 - fall * 16) + st * 6 - s * peek * 34, y + 74 - run * 10 - fall * 14 + b * 2],
      hA: [0, y - 60 + st * 22 - fall * 26 + b * 2], hB: [s * (76 + fall * 12), y + 34 - fall * 52 + b * 6 + st * 8], fA: [-6, y + 122 - st * 17 - fall * 26], fB: [8, y + 138 + st * 17 - fall * 26],
      fork: s * (0.22 + fall * 0.6 + b * 0.07) + st * 0.25, roll: s * (0.1 + b * 0.05) - s * peek * 0.45 + st * 0.1, whee: fall };
  }
  // is (x, y) on it? The head, the trunk and the legs, as they are drawn
  on(x, y) {
    const { head: h, hip: b, fA, fB } = this.p, fx = (fA.x + fB.x) / 2, fy = (fA.y + fB.y) / 2, near = (x0, y0, x1, y1, r) => { const dx = x1 - x0, dy = y1 - y0, k = clamp(((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy || 1), 0, 1); return (x - x0 - dx * k) ** 2 + (y - y0 - dy * k) ** 2 < r * r; };
    return near(h.x, h.y, h.x, h.y, 46) || near(h.x, h.y, b.x, b.y, 29) || near(b.x, b.y, fx, fy, 22);
  }

  // ----- drawing: rubber arms and legs, a round head, half hot and half cold -----
  tube(x, w, c, path) { for (const [ww, col] of [[w + 5, DEMON.line], [w, c]]) { x.strokeStyle = col; x.lineWidth = ww; x.beginPath(); path(); x.stroke(); } }
  hose(x, a, b, len, bend, w, c) { // bends when there is slack, stretches when there is none
    const dx = b.x - a.x, dy = b.y - a.y, d = Math.hypot(dx, dy) || 1, h = Math.sqrt(Math.max(0, len * len - d * d)) * 0.62 * bend;
    this.tube(x, w * clamp(len / d, 0.72, 1), c, () => { x.moveTo(a.x, a.y); x.quadraticCurveTo((a.x + b.x) / 2 - dy / d * h, (a.y + b.y) / 2 + dx / d * h, b.x, b.y); });
  }
  fist(x, o, k, onPole) {
    x.fillStyle = k < 0 ? DEMON.hot2 : DEMON.cold2; x.strokeStyle = DEMON.line; x.lineWidth = 2.5; x.beginPath(); if (onPole) x.roundRect(o.x - 14, o.y - 9, 28, 18, 9); else x.arc(o.x, o.y, 9.5, 0, TAU); x.fill(); x.stroke();
    if (onPole) { x.lineWidth = 1.7; x.beginPath(); for (const q of [-5, 2]) { x.moveTo(o.x + q, o.y - 6); x.lineTo(o.x + q, o.y + 5); } x.stroke(); }
  }
  drawTail(x, d) {
    const c = d > 0 ? DEMON.cold2 : DEMON.hot2, diz = this.mode === 'dizzy', pts = [[this.p.hip.x, this.p.hip.y]]; let a = PI / 2 + d * (diz ? 0.3 : -0.95), [px, py] = pts[0];
    for (let k = 1; k <= 14; k++) { const u = k / 14; a += d * (diz ? 0.02 : 0.02 + u * 0.27) + Math.sin(this.t * 4.2 - k * 0.55) * (diz ? 0.035 : 0.075) + this.tail * 0.09 * (1 - u * 0.4) + this.lift * d * 0.09; px += Math.cos(a) * 10.5; py += Math.sin(a) * 10.5; pts.push([px, py]); }
    for (const [w, col] of [[5, DEMON.line], [0, c]]) { x.strokeStyle = col; for (let k = 1; k < pts.length; k++) { x.lineWidth = 8.5 - k * 0.32 + w; x.beginPath(); x.moveTo(pts[k - 1][0], pts[k - 1][1]); x.lineTo(pts[k][0], pts[k][1]); x.stroke(); } }
    x.save(); x.translate(px, py); x.rotate(a + PI / 2); x.fillStyle = c; x.strokeStyle = DEMON.line; x.lineWidth = 2.5; x.beginPath(); x.moveTo(0, -20); x.quadraticCurveTo(5, -6, 14, 5); x.quadraticCurveTo(0, 1, -14, 5); x.quadraticCurveTo(-5, -6, 0, -20); x.closePath(); x.fill(); x.stroke(); x.restore();
  }
  drawFork(x) { // a Ψ
    const fire = this.mode === 'fire', c = fire ? '#ffeab0' : this.mode === 'dizzy' ? '#7f78a0' : '#f2b832', o = this.p.hB; x.save(); x.translate(o.x, o.y); x.rotate(this.fa + (this.side < 0 ? -1 : 1) * TAU * 3 * (1 - this.twirl * this.twirl * (3 - 2 * this.twirl))); if (fire) halo(x, PI_.orange, 0, -74, 46 + this.recoil * 18, 0.4 + this.recoil * 0.3);
    for (const [w, col] of [[9, DEMON.ink], [4.8, c]]) { x.strokeStyle = col; x.lineWidth = w; x.beginPath(); x.moveTo(0, 60); x.lineTo(0, -80); x.moveTo(-18, -78); x.bezierCurveTo(-20, -54, -11, -48, 0, -48); x.bezierCurveTo(11, -48, 20, -54, 18, -78); x.stroke(); }
    x.fillStyle = c; for (const k of [-18, 0, 18]) { x.beginPath(); x.moveTo(k, k ? -97 : -101); x.lineTo(k + 7.5, -77); x.lineTo(k - 7.5, -77); x.closePath(); x.fill(); } x.restore();
  }
  draw(x) {
    const D = DEMON, P = this.p, h = P.head, b = P.hip, ang = Math.atan2(b.x - h.x, b.y - h.y), ax = Math.sin(ang), ay = Math.cos(ang), cat = this.side < 0 ? -1 : 1, col = k => (k < 0 ? D.hot2 : D.cold2);
    const sh = k => ({ x: h.x + ax * 44 + ay * k * 19, y: h.y + ay * 44 - ax * k * 19 }), hp = k => ({ x: b.x + ay * k * 12, y: b.y - ax * k * 12 }); x.save(); x.lineCap = x.lineJoin = 'round';
    this.drawTail(x, -cat);
    const kf = P.fA.x < P.fB.x ? -1 : 1; for (const [f, k] of [[P.fA, kf], [P.fB, -kf]]) { this.hose(x, hp(k), f, 74, -k, 11, col(k)); x.save(); x.translate(f.x, f.y); x.rotate((Math.atan2(f.y - b.y, f.x - b.x) - PI / 2) * 0.7); x.fillStyle = k < 0 ? '#4c1c2d' : '#1c2f5e'; x.strokeStyle = D.line; x.lineWidth = 2.5; x.beginPath(); x.ellipse(k * 5, 2, 15, 9, 0, 0, TAU); x.fill(); x.stroke(); x.restore(); }
    this.hose(x, sh(-cat), P.hA, 118, -cat, 10, col(-cat));
    const two = w => { const g = x.createLinearGradient(-w, 0, w, 0); g.addColorStop(0, D.hot); g.addColorStop(0.46, '#8f2036'); g.addColorStop(0.54, '#1d428c'); g.addColorStop(1, D.cold); return g; };
    x.save(); x.translate((h.x + b.x) / 2 + ax * 16, (h.y + b.y) / 2 + ay * 16); x.rotate(-ang); const len = Math.hypot(b.x - h.x, b.y - h.y), hl = len / 2 - 2, w = 25 * clamp(74 / len, 0.85, 1.2) + Math.sin(this.t * 2.6) * 0.8; // the trunk, a bean that breathes
    x.fillStyle = two(w); x.strokeStyle = D.line; x.lineWidth = 2.8; x.beginPath(); x.moveTo(-w * 0.72, -hl); x.bezierCurveTo(-w * 1.25, -hl * 0.2, -w * 1.05, hl + 4, 0, hl + 4); x.bezierCurveTo(w * 1.05, hl + 4, w * 1.25, -hl * 0.2, w * 0.72, -hl); x.closePath(); x.fill(); x.stroke();
    x.strokeStyle = 'rgba(255,255,255,.3)'; x.lineWidth = 2; x.beginPath(); for (const q of [0, 10, 20]) { x.moveTo(-8, q - 4); x.quadraticCurveTo(0, q + 1, 8, q - 4); } x.stroke(); x.restore();
    this.fist(x, P.hA, -cat, true); this.drawFork(x); this.hose(x, sh(cat), P.hB, 68, cat * (this.mode === 'fire' ? 0.6 : 1), 10, col(cat)); this.fist(x, P.hB, cat); this.drawHead(x, two(40)); x.restore();
  }
  drawHead(x, skin) {
    const D = DEMON, h = this.p.head, diz = this.mode === 'dizzy', fire = this.mode === 'fire', wh = this.whee, t = this.t, [lx, ly] = this.look, turn = lx * 5; x.save(); x.translate(h.x, h.y); x.rotate(this.roll + (diz ? 0 : Math.sin(t * 1.7) * 0.03)); x.scale(1 - this.sq * 0.6, 1 + this.sq);
    for (const d of [-1, 1]) { x.fillStyle = d < 0 ? '#4c1422' : '#142a54'; x.strokeStyle = D.line; x.lineWidth = 2.5; x.beginPath(); x.moveTo(d * 11, -35); x.quadraticCurveTo(d * 24, -52, d * 36 - h.vx * 0.006, -66); x.quadraticCurveTo(d * 40, -42, d * 30, -25); x.closePath(); x.fill(); x.stroke(); } // horns
    dot(x, 0, 0, 40, skin); x.strokeStyle = D.line; x.lineWidth = 2.8; x.stroke(); x.fillStyle = 'rgba(255,255,255,.13)'; x.beginPath(); x.ellipse(-15, -23, 13, 6, -0.6, 0, TAU); x.fill();
    for (const d of [-1, 1]) {
      const ex = d * 14.5 + turn, ey = -8 + ly * 3, op = diz ? 1 : this.blink, big = 1 + wh * 0.22; x.fillStyle = '#d9d3e6'; x.strokeStyle = D.ink; x.lineWidth = 1.6; x.beginPath(); x.ellipse(ex, ey, 10 * big, Math.max(1.2, 12 * op * big), 0, 0, TAU); x.fill(); x.stroke();
      if (diz) { x.lineWidth = 2; x.beginPath(); for (let k = 0; k < 18; k++) { const a = k * 0.7 + t * 9 * d, r = k * 0.47; x.lineTo(ex + Math.cos(a) * r, ey + Math.sin(a) * r); } x.stroke(); continue; }
      if (op > 0.35) { dot(x, ex + lx * 4.4, ey + ly * 5, 5.4 - wh * 1.2, D.ink); dot(x, ex + lx * 4.4 - 1.6, ey + ly * 5 - 1.8, 1.5, '#fff'); }
      const up = -20 - wh * 7 + (fire ? 4 : 0), sl = fire ? 7 : 2.5 - wh * 5; x.lineWidth = 4; x.beginPath(); x.moveTo(ex - d * 9, ey + up + 8 + sl * 0.6 - (fire ? 0 : 2)); x.quadraticCurveTo(ex, ey + up + 3, ex + d * 10, ey + up + 6 - sl); x.stroke(); // brow
    }
    const mx = turn * 0.8, my = 9; x.fillStyle = x.strokeStyle = D.ink; x.lineWidth = 2.6; x.beginPath(); // the grin opens on the way down
    if (diz) { x.moveTo(mx - 15, my + 9); for (let k = 0; k <= 10; k++) x.lineTo(mx - 15 + k * 3, my + 10 + Math.sin(k * 1.3 + t * 5) * 2.4); x.stroke(); x.fillStyle = '#e0567c'; x.beginPath(); x.roundRect(mx + 1, my + 9, 10, 15 + Math.sin(t * 3) * 1.5, 5); x.fill(); x.stroke(); }
    else {
      const o = 9 + wh * 13 + (fire ? 5 * this.recoil : 0); x.moveTo(mx - 20, my); x.quadraticCurveTo(mx, my + 8, mx + 20, my); x.bezierCurveTo(mx + 16, my + 8 + o, mx - 16, my + 8 + o, mx - 20, my); x.closePath(); x.fill(); x.stroke();
      if (wh > 0.3) { x.save(); x.clip(); x.fillStyle = '#e0567c'; x.beginPath(); x.ellipse(mx, my + 7 + o * 0.85, 10, 6, 0, 0, TAU); x.fill(); x.restore(); }
      x.fillStyle = '#efeaf6'; for (let k = -2; k <= 2; k++) { const tx = mx + k * 6.4, ty = my + 4.2 - Math.abs(k) * 1.2; x.beginPath(); x.moveTo(tx - 2.9, ty); x.lineTo(tx + 2.9, ty); x.lineTo(tx, ty + 5.6); x.closePath(); x.fill(); }
    }
    x.restore();
  }
}
