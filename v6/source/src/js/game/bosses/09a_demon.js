// ===== What Maxwell's Demon looks like (the fight itself is in 09b_bosses.js) =====
// Whole: head, body, a hand and two hooves on the pole, tail, and a fork that is a Ψ. The head stays at (x, y), where it is hit.
// side: 1 when the cat is on the right. climb: how far along the pole. mode: '' at work, 'fire' the fork points at the cat (look), 'dizzy' it hangs while it erases
const DEMON = { hot: '#ff5a48', cold: '#56b8ff', hotD: '#5a1220', coldD: '#12305e', ink: '#0d0713' };
function demonJoint(ax, ay, bx, by, l1, l2, bend) { // where the elbow or knee is, between a shoulder and a hand
  const dx = bx - ax, dy = by - ay, d = Math.min(Math.hypot(dx, dy) || 1, l1 + l2 - 0.5), a = Math.atan2(dy, dx), c = Math.acos(clamp((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d), -1, 1));
  return [ax + Math.cos(a + bend * c) * l1, ay + Math.sin(a + bend * c) * l1];
}
function drawDemon(ctx, x, y, s, side, climb, mode, look, t) {
  const D = DEMON, d = side, diz = mode === 'dizzy', fire = mode === 'fire', cl = Math.sin(climb * 0.05), br = Math.sin(t * 2.4);
  const rim = k => (k < 0 ? D.hot : D.cold), skin = k => (k < 0 ? D.hotD : D.coldD);
  const poly = pts => { ctx.beginPath(); pts.forEach((p, i) => (i ? ctx.lineTo(p[0], p[1]) : ctx.moveTo(p[0], p[1]))); ctx.closePath(); };
  const part = (a, b, r0, r1) => { const an = Math.atan2(b[1] - a[1], b[0] - a[0]); ctx.beginPath(); ctx.arc(a[0], a[1], r0, an + PI / 2, an + PI * 1.5); ctx.arc(b[0], b[1], r1, an - PI / 2, an + PI / 2); ctx.closePath(); }; // a tapered piece of a limb
  const limb = (a, j, b, r, k) => { // both pieces outlined first, then filled, so the joint has no seam
    ctx.strokeStyle = rim(k); ctx.lineWidth = 4.4; for (const q of [0, 1]) { q ? part(j, b, r[1], r[2]) : part(a, j, r[0], r[1]); ctx.stroke(); }
    ctx.fillStyle = skin(k); for (const q of [0, 1]) { q ? part(j, b, r[1], r[2]) : part(a, j, r[0], r[1]); ctx.fill(); }
  };
  const fist = (hx, hy, k, a = 0) => { // four fingers round the pole or the fork, with claws
    ctx.save(); ctx.translate(hx, hy); ctx.rotate(a); ctx.fillStyle = skin(k); ctx.strokeStyle = rim(k); ctx.lineWidth = 2;
    for (let i = -1.5; i < 2; i++) { ctx.beginPath(); ctx.roundRect(-10, i * 5.6 - 3, 20, 6, 3); ctx.fill(); ctx.stroke(); }
    ctx.restore();
  };
  const hoof = (hx, hy, k) => { ctx.fillStyle = D.ink; ctx.strokeStyle = rim(k); ctx.lineWidth = 2.2; poly([[hx + k * 7, hy - 9], [hx - k * 5, hy - 5], [hx - k * 8, hy + 8], [hx + k * 4, hy + 11]]); ctx.fill(); ctx.stroke(); ctx.beginPath(); ctx.moveTo(hx - k * 1, hy + 9); ctx.lineTo(hx + k * 1, hy + 1); ctx.stroke(); };
  ctx.save(); ctx.translate(x, y); ctx.scale(s, s); ctx.lineCap = 'round'; ctx.lineJoin = 'round';
  const hand = [0, -70 + cl * 7], swing = diz ? Math.sin(t * 2.1) * 0.13 : 0;
  ctx.translate(hand[0], hand[1]); ctx.rotate(swing); ctx.translate(-hand[0], -hand[1]); // dizzy, it swings from one hand
  const hip = 106;
  // tail
  const wag = Math.sin(t * 2.3), T = diz ? [[-d * 6, hip], [-d * 34, hip + 26], [-d * 58, hip + 52], [-d * (50 + wag * 5), hip + 96]] : [[-d * 6, hip], [-d * 40, hip + 58], [-d * 104, hip + 34], [-d * (80 + wag * 7), 74 + wag * 5]];
  const at = u => [0, 1].map(i => (1 - u) ** 3 * T[0][i] + 3 * (1 - u) ** 2 * u * T[1][i] + 3 * (1 - u) * u * u * T[2][i] + u ** 3 * T[3][i]), L = [], R2 = [];
  for (let k = 0; k <= 20; k++) { const u = k / 20, p = at(u), q = at(Math.min(1, u + 0.02)), o = at(Math.max(0, u - 0.02)), a = Math.atan2(q[1] - o[1], q[0] - o[0]) + PI / 2, w = 6 * (1 - u) + 1.8; L.push([p[0] + Math.cos(a) * w, p[1] + Math.sin(a) * w]); R2.unshift([p[0] - Math.cos(a) * w, p[1] - Math.sin(a) * w]); }
  poly([...L, ...R2]); ctx.strokeStyle = rim(-d); ctx.lineWidth = 4.4; ctx.stroke(); ctx.fillStyle = skin(-d); ctx.fill();
  { const e = at(1), o = at(0.96); ctx.save(); ctx.translate(e[0], e[1]); ctx.rotate(Math.atan2(e[1] - o[1], e[0] - o[0]) + PI / 2); ctx.beginPath(); ctx.moveTo(0, -24); ctx.quadraticCurveTo(4, -8, 14, 3); ctx.quadraticCurveTo(5, 0, 0, 4); ctx.quadraticCurveTo(-5, 0, -14, 3); ctx.quadraticCurveTo(-4, -8, 0, -24); ctx.closePath(); ctx.fillStyle = rim(-d); ctx.fill(); ctx.restore(); }
  // legs: one hoof high, one low, both on the pole
  for (const k of [-d, d]) {
    const up = k === d ? 1 : -1, foot = diz ? [k * 15 - swing * 90, hip + 82 + up * -5] : [k * 15, hip + 60 - up * 11 + up * cl * 8], h = [k * 11, hip - 2], j = demonJoint(h[0], h[1], foot[0], foot[1], 43, 45, k > 0 ? -1 : 1);
    limb(h, j, foot, [13, 9.5, 5.5], k); hoof(foot[0] - k * 1, foot[1] + 5, k);
  }
  // the arm that holds the pole
  { const sh = [-d * 25, 47], j = demonJoint(sh[0], sh[1], hand[0] - d * 8, hand[1] + 2, 70, 76, -d); limb(sh, j, [hand[0] - d * 8, hand[1] + 2], [10, 7.5, 6], -d); fist(hand[0], hand[1], -d); }
  // trunk: wide shoulders, thin waist, hot on one side and cold on the other
  const b = br * 1.2, trunk = () => { ctx.beginPath(); ctx.moveTo(0, 30); ctx.quadraticCurveTo(24, 31, 35 + b, 42); ctx.quadraticCurveTo(39 + b, 56, 27, 70); ctx.quadraticCurveTo(16, 82, 17, 94); ctx.quadraticCurveTo(21, 108, 11, 116); ctx.quadraticCurveTo(0, 121, -11, 116); ctx.quadraticCurveTo(-21, 108, -17, 94); ctx.quadraticCurveTo(-16, 82, -27, 70); ctx.quadraticCurveTo(-39 - b, 56, -35 - b, 42); ctx.quadraticCurveTo(-24, 31, 0, 30); ctx.closePath(); };
  const two = (a, b2, w = 40) => { const g = ctx.createLinearGradient(-w, 0, w, 0); g.addColorStop(0, a); g.addColorStop(0.49, a); g.addColorStop(0.51, b2); g.addColorStop(1, b2); return g; };
  trunk(); ctx.strokeStyle = two(D.hot, D.cold); ctx.lineWidth = 4.4; ctx.stroke(); ctx.fillStyle = two(D.hotD, D.coldD); ctx.fill();
  ctx.lineWidth = 2; ctx.strokeStyle = two('rgba(255,140,120,.55)', 'rgba(150,210,255,.55)'); ctx.beginPath(); for (const k of [-1, 1]) { ctx.moveTo(k * 3, 66); ctx.quadraticCurveTo(k * 16, 70, k * 26, 60); for (const yy of [78, 88, 98]) { ctx.moveTo(k * 3, yy); ctx.lineTo(k * 10, yy - 2); } } ctx.stroke();
  // the fork and the hand that carries it
  const sh = [d * 27, 48], dir = Math.cos(look) * d > 0.25 ? look : Math.atan2(Math.sin(look), d * 0.35), jab = fire ? 50 + 7 * Math.sin(t * 16) : 0;
  const fh = diz ? [d * 48, 112] : fire ? [sh[0] + Math.cos(dir) * jab, sh[1] + 4 + Math.sin(dir) * jab] : [d * 70, 60 + br * 2], fa = diz ? d * 2.75 : fire ? dir + PI / 2 : d * (0.16 + br * 0.02);
  ctx.save(); ctx.translate(fh[0], fh[1]); ctx.rotate(fa);
  const F = fire ? '#fff0b8' : diz ? '#7f78a6' : '#ffc53d', fork = () => { ctx.beginPath(); ctx.moveTo(0, 74); ctx.lineTo(0, -92); ctx.moveTo(-19, -84); ctx.bezierCurveTo(-22, -58, -12, -50, 0, -50); ctx.bezierCurveTo(12, -50, 22, -58, 19, -84); };
  if (fire) halo(ctx, PI_.orange, 0, -76, 54, 0.45);
  fork(); ctx.strokeStyle = D.ink; ctx.lineWidth = 9; ctx.stroke(); fork(); ctx.strokeStyle = F; ctx.lineWidth = 4; ctx.stroke();
  ctx.fillStyle = F; for (const k of [-1, 0, 1]) { const tx = k * 19, ty = k ? -84 : -92; ctx.beginPath(); ctx.moveTo(tx + k * 1.5, ty - 20); ctx.quadraticCurveTo(tx + 3, ty - 6, tx + 8, ty + 3); ctx.lineTo(tx, ty - 1); ctx.lineTo(tx - 8, ty + 3); ctx.quadraticCurveTo(tx - 3, ty - 6, tx + k * 1.5, ty - 20); ctx.fill(); }
  ctx.beginPath(); ctx.roundRect(-5, -47, 10, 6, 2); ctx.fill(); ctx.restore();
  { const j = demonJoint(sh[0], sh[1], fh[0], fh[1], 36, 36, d); limb(sh, j, fh, [10, 7.5, 6], d); fist(fh[0], fh[1], d, fa); }
  drawDemonHead(ctx, look, diz, fire, t);
  ctx.restore();
}
// the head alone, 40 across like the old one
function drawDemonHead(ctx, look, diz, fire, t) {
  const D = DEMON, rim = k => (k < 0 ? D.hot : D.cold);
  for (const k of [-1, 1]) {
    ctx.fillStyle = k < 0 ? '#8a1f30' : '#1d4a8c'; ctx.strokeStyle = rim(k); ctx.lineWidth = 2.6; // ears
    ctx.beginPath(); ctx.moveTo(k * 33, -14); ctx.quadraticCurveTo(k * 50, -26, k * 64, -24); ctx.quadraticCurveTo(k * 56, -4, k * 34, 6); ctx.closePath(); ctx.fill(); ctx.stroke();
    const g = ctx.createLinearGradient(0, -28, 0, -78); g.addColorStop(0, '#2a1420'); g.addColorStop(1, '#d9a273'); ctx.fillStyle = g; ctx.strokeStyle = '#ffcfa6'; ctx.lineWidth = 2.2; // horns
    ctx.beginPath(); ctx.moveTo(k * 11, -33); ctx.bezierCurveTo(k * 16, -54, k * 44, -50, k * 36, -80); ctx.bezierCurveTo(k * 60, -58, k * 48, -32, k * 30, -22); ctx.closePath(); ctx.fill(); ctx.stroke();
  }
  const skull = () => { ctx.beginPath(); ctx.moveTo(0, -38); ctx.bezierCurveTo(24, -39, 41, -22, 40, -2); ctx.bezierCurveTo(39, 16, 27, 24, 17, 35); ctx.quadraticCurveTo(7, 46, 0, 47); ctx.quadraticCurveTo(-7, 46, -17, 35); ctx.bezierCurveTo(-27, 24, -39, 16, -40, -2); ctx.bezierCurveTo(-41, -22, -24, -39, 0, -38); ctx.closePath(); };
  const g = ctx.createLinearGradient(-40, 0, 40, 0); g.addColorStop(0, '#e8463a'); g.addColorStop(0.44, '#a8203a'); g.addColorStop(0.495, '#8a1c36'); g.addColorStop(0.505, '#1c3f8a'); g.addColorStop(0.56, '#2a62b8'); g.addColorStop(1, '#3c94e0');
  skull(); ctx.fillStyle = g; ctx.fill(); ctx.strokeStyle = 'rgba(255,240,230,.75)'; ctx.lineWidth = 2.4; ctx.stroke();
  for (const k of [-1, 1]) { // eyes under heavy brows
    const eye = () => { ctx.beginPath(); ctx.moveTo(k * 5, 2); ctx.quadraticCurveTo(k * 8, -10, k * 30, -19); ctx.quadraticCurveTo(k * 33, -2, k * 20, 5); ctx.quadraticCurveTo(k * 11, 8, k * 5, 2); ctx.closePath(); };
    if (diz) { ctx.fillStyle = '#fff'; ctx.beginPath(); ctx.arc(k * 17, -5, 12, 0, TAU); ctx.fill(); ctx.lineWidth = 2.2; ctx.strokeStyle = D.ink; ctx.beginPath(); for (let i = 0; i < 20; i++) { const a = i * 0.7 + t * 9 * k, r = i * 0.5; ctx.lineTo(k * 17 + Math.cos(a) * r, -5 + Math.sin(a) * r); } ctx.stroke(); continue; }
    eye(); ctx.fillStyle = fire ? '#ff9a2a' : '#ffc44a'; ctx.fill(); ctx.save(); eye(); ctx.clip(); const px = k * 18 + Math.cos(look) * 6, py = -5 + Math.sin(look) * 5; ctx.fillStyle = D.ink; ctx.beginPath(); ctx.ellipse(px, py, 4.6, 8, 0, 0, TAU); ctx.fill(); ctx.restore();
    ctx.strokeStyle = D.ink; ctx.lineWidth = 5; ctx.beginPath(); ctx.moveTo(k * 4, -2); ctx.quadraticCurveTo(k * 12, -15, k * 32, -23); ctx.stroke();
  }
  ctx.fillStyle = D.ink; ctx.beginPath(); // mouth
  if (diz) { ctx.ellipse(0, 24, 9, 7 + Math.sin(t * 6), 0, 0, TAU); ctx.fill(); ctx.fillStyle = '#ff2f62'; ctx.beginPath(); ctx.roundRect(-1, 25, 9, 15, 4.5); ctx.fill(); }
  else {
    const o = fire ? 5 : 0; ctx.moveTo(-26, 12); ctx.quadraticCurveTo(0, 22, 26, 12); ctx.quadraticCurveTo(20, 33 + o, 0, 34 + o); ctx.quadraticCurveTo(-20, 33 + o, -26, 12); ctx.fill();
    ctx.fillStyle = '#fff'; for (let i = -3; i <= 3; i++) { const fx = i * 6.4, fy = 17 - Math.abs(i) * 1.1, l = Math.abs(i) === 2 ? 10 : 5.5; ctx.beginPath(); ctx.moveTo(fx - 3, fy); ctx.lineTo(fx + 3, fy); ctx.lineTo(fx, fy + l); ctx.closePath(); ctx.fill(); }
  }
}
