// ---------- gravity, from Einstein's equations ----------
// Schwarzschild found in 1916 what they give for a black hole, and nearly everything here follows from his answer.
// rs = 2GM/c² is the radius of the hole itself, r the distance from its middle, f = 1 - rs/r:
//   a thing that flies freely     a = -GM/r² (1 + 3h²/(c²r²)),  h = r × v. Newton's pull, and Einstein's part, which grows with the speed across
//   light                         only Einstein's part is left. So it is bent twice as far as Newton thought
//   a thing that holds against it a = GM / (r² √f). Cats and enemies push off from space and feel this one
//   clocks                        run at √f
//   a hole that turns             takes the space around it along, by ω = 2GJ/(c²r³) (Lense and Thirring, 1918)
//   news                          of a change in any of this travels at c
//   a merged hole                 rings like a bell, and its shape goes with e^(-t/τ) cos ωt (the numbers: Berti, Cardoso and Will, 2006)
// Several holes: their pulls don't simply add up, because gravity has weight itself. The full answer needs a supercomputer, but for holes that
// rest for a moment there is a short one (Brill and Lindquist, 1963). Every hole has a share s = m/2ρ (ρ: the distance, measured so that space
// looks the same in all directions), and the shares are what adds up: S = s1 + s2 + ... Then
//   clocks                        run at (1 - S)/(1 + S). With one hole that is √f again
//   what holds against it         feels the sum of all GM/r², divided by that. So each hole pulls harder because the others are there
//   close to each other           they weigh less than apart, m = M / (1 + the others' shares): what is missing is the energy that binds them
// Not in it: what their own movement adds. Bullets and light feel the lighter masses, and that is within 1% of the whole answer.
// What isn't real is how large and how fast it all is, see holeProps and Mass.
//
// What is known of a hole at one moment is a row of numbers: x, y, vx, vy, rs, walk (GM as those feel it who push against it),
// drag (ω r³), core (nothing comes closer than that) and M in suns.
const G_ROW = 9, G_LONG = 180, G_TICK = 1 / 60; // the past is kept for three seconds: light needs 2.2 from corner to corner
const Gravity = {
  C: 1180,                 // the speed of light, in units a second. Your shots are light, so it is their speed
  WAVE: 500,               // the speed of gravitational waves. Really it is C, but then one wave would be wider than the screen, and nobody would see the spiral
  LATE: 0.5,               // a thing that flies straight on is felt where it is by now, not where the news left it. Only that far ahead
  NOTICED: 40,             // for bullets, of which there are thousands: beyond that many rs a hole turns light by less than three degrees
  BEAT: 1 / 120, NEAR: 70, FROM: 300, // waves: how often one is written down, inside of NEAR it isn't a wave yet, and FROM is where it is as strong as told
  sources: [], waves: [], tick: 0,

  // how much harder than Newton's the pull is on a thing that holds against it
  factor: (rs, r) => 1 / Math.sqrt(Math.max(0.1, 1 - rs / r)),
  // a hole's share s at the distance r, and how fast a clock runs where all shares make S
  share: (rs, r) => { const k = Math.sqrt(Math.max(0.1, 1 - rs / r)); return (1 - k) / (1 + k); },
  pace: S => { S = Math.min(S, 0.6); return (1 - S) / (1 + S); },
  // ω r³ of a hole that turns at this share of the fastest possible (0 to 1): J = a GM²/c, and GM = rs c²/2
  spun: (rs, turns) => turns * rs * rs * Gravity.C / 2,

  clear() { this.sources.length = this.waves.length = 0; this.tick = 0; },
  any() { return this.sources.length > 0 || this.waves.length > 0; },
  // every step: first begin, then every hole that is there says where it is and how heavy, then end. Those that said nothing are
  // gone, and far away that shows later
  begin() { for (const s of this.sources) s.here = false; },
  tell(id, ...row) {
    let s = this.sources.find(q => q.id === id); if (!s) this.sources.push(s = { id, now: new Float64Array(G_ROW), past: Array.from({ length: G_LONG }, () => new Float64Array(G_ROW)), head: 0, known: 0, gone: 0, widest: 0 });
    s.now.set(row); s.here = true; s.widest = Math.max(s.widest, row[4]);
  },
  end(dt) {
    // close to each other they weigh less. Each one's share depends on the others', so the answer is put in again a few times
    const near = this.sources.filter(s => s.here), m = near.map(() => 1);
    if (near.length > 1) for (let n = 0; n < 4; n++) near.forEach(({ now: a }, i) => { let sum = 1; near.forEach(({ now: b }, j) => { if (j !== i) sum += m[j] * b[4] / (4 * Math.max(a[4], 1e-6, Math.hypot(wdx(b[0] - a[0]), wdy(b[1] - a[1])))); }); m[i] = 1 / sum; });
    near.forEach((s, i) => { s.now[4] *= m[i]; s.now[5] *= m[i]; });
    this.tick += dt; const write = this.tick >= G_TICK; if (write) this.tick %= G_TICK;
    for (const s of this.sources) { if (!s.here) { s.now[4] = 0; s.gone += dt; } if (write) { s.past[s.head].set(s.now); s.head = (s.head + 1) % G_LONG; s.known = Math.min(s.known + 1, G_LONG); } }
    this.sources = this.sources.filter(s => s.gone <= G_LONG * G_TICK);
    for (const w of this.waves) { w.t += dt; w.quiet += dt; }
    this.waves = this.waves.filter(w => w.quiet <= Math.hypot(W, H) / this.WAVE);
  },
  mirror() { // left and right change places
    for (const s of this.sources) for (const b of [s.now, ...s.past]) { b[0] = W - b[0]; b[2] = -b[2]; b[6] = -b[6]; }
    for (const w of this.waves) { w.x = W - w.x; for (let i = 1; i < w.past.length; i += 2) w.past[i] = -w.past[i]; }
  },

  // What a point (x, y) feels of the source s: its latest state that anyone there can have heard of (B), the direction from the
  // hole to the point (ux, uy) and the distance r. False if there is nothing yet, nothing any more, or it is more than `far` rs away
  B: null, ux: 0, uy: 0, r: 0,
  feel(s, x, y, far) {
    let dx = wdx(x - s.now[0]), dy = wdy(y - s.now[1]), d2 = dx * dx + dy * dy; if (d2 > (far * s.widest + 600) ** 2) return false;
    const late = Math.sqrt(d2) / this.C; let b = s.now;
    if (late > this.tick) { const k = Math.floor((late - this.tick) / G_TICK) + 1; if (k > s.known) return false; b = s.past[(s.head - k + G_LONG) % G_LONG]; }
    if (!(b[4] > 0)) return false;
    const on = Math.min(late, this.LATE); dx = wdx(x - b[0] - b[2] * on); dy = wdy(y - b[1] - b[3] * on); d2 = dx * dx + dy * dy; if (d2 > (far * b[4]) ** 2) return false;
    let r = Math.sqrt(d2); if (r < 1e-6) { dx = 1; dy = 0; r = 1; }
    this.B = b; this.ux = dx / r; this.uy = dy / r; this.r = Math.max(r, b[7]); return true;
  },
  // the pull on one that holds against it, times w, added into o. Holes of more than `heavy` suns count `times` as much
  walker(o, x, y, w = 1, heavy = Infinity, times = 1) {
    let S = 0, ax = 0, ay = 0;
    for (const s of this.sources) if (this.feel(s, x, y, 1e9)) { const b = this.B, a = b[5] / (this.r * this.r) * (b[8] > heavy ? times : 1); S += this.share(b[4], this.r); ax += this.ux * a; ay += this.uy * a; }
    w /= this.pace(S); o[0] -= ax * w; o[1] -= ay * w;
  },
  // v is [vx, vy] of one that flies freely; this changes it, and gives how fast its clock runs
  fly(x, y, v, weight, dt) {
    const C2 = this.C * this.C, vx = v[0], vy = v[1]; let pace = 1, ax = 0, ay = 0;
    for (const s of this.sources) if (this.feel(s, x, y, this.NOTICED)) {
      const { ux, uy, r } = this, rs = this.B[4], f = Math.max(0.1, 1 - rs / r), into = ux * vx + uy * vy, across = ux * vy - uy * vx, k = across * across / C2;
      const a = weight * rs * C2 / 2 / (r * r) * (1 + 3 * k); ax -= ux * a; ay -= uy * a;
      pace *= f * Math.sqrt((1 + (vx * vx + vy * vy) / C2) / (f * (1 + k) + into * into / C2)); // dτ/dt. Far away it is 1: speeds are meant as seen from there
    }
    v[0] += ax * dt * pace; v[1] += ay * dt * pace; return pace;
  },
  // the same for light: it turns, and seen from afar it slows down (Shapiro's delay). star: only past this one body, as [x, y, rs, core]
  shine(x, y, v, dt, star) {
    const vx = v[0], vy = v[1], sp = Math.hypot(vx, vy); if (!sp) return 1;
    x += vx * dt / 2; y += vy * dt / 2; let pace = 1, ax = 0, ay = 0; // looks half a step ahead, which makes the path much more exact
    const past = (rs, ux, uy, r) => {
      const f = Math.max(0.1, 1 - rs / r), across = ux * vy - uy * vx, in2 = ((ux * vx + uy * vy) / sp) ** 2, a = 1.5 * rs * across * across / (r * r); ax -= ux * a; ay -= uy * a;
      pace *= f / Math.sqrt(in2 + (1 - in2) * f);
    };
    if (star) { const dx = wdx(x - star[0]), dy = wdy(y - star[1]), r = Math.hypot(dx, dy); if (r < 1e-6) return 1; past(star[2], dx / r, dy / r, Math.max(r, star[3])); }
    else for (const s of this.sources) if (this.feel(s, x, y, this.NOTICED)) past(this.B[4], this.ux, this.uy, this.r);
    const nx = vx + ax * dt * pace, ny = vy + ay * dt * pace, n = sp / (Math.hypot(nx, ny) || 1); v[0] = nx * n; v[1] = ny * n; return pace; // turned, and as fast as before
  },
  // how fast the clock of one that stands there runs
  clock(x, y) { let S = 0; for (const s of this.sources) if (this.feel(s, x, y, 1e9)) S += this.share(this.B[4], this.r); return this.pace(S); },
  // how far space itself carries a thing along, in units a second: turning holes, and waves
  dragged(o, x, y) {
    for (const s of this.sources) if (this.feel(s, x, y, 20)) { const w = this.B[6] / (this.r * this.r); o[0] -= this.uy * w; o[1] += this.ux * w; }
    if (this.waves.length) { this.ripple(x, y); o[0] += this.wvx; o[1] += this.wvy; }
  },

  // ----- gravitational waves -----
  // Two holes that circle each other send out a wave with twice their frequency (the quadrupole formula, Einstein 1918). It moves things across its own way,
  // never along it: while it stretches space in one direction, it squeezes it in the other. The strain fades with 1/r.
  // past: strength × cosine and × sine of the phase, one pair a BEAT
  wave(x, y) { const w = { id: uid(), x, y, t: 0, past: [], quiet: 0 }; this.waves.push(w); return w.id; },
  // every step: where in its swing the source is, and how strong
  swing(id, phase, strong) {
    const w = this.waves.find(q => q.id === id); if (!w) return;
    const n = 2 * (Math.floor(w.t / this.BEAT) + 1), k = strong * Math.min(1, w.t * 4); while (w.past.length < n) w.past.push(k * Math.cos(phase), k * Math.sin(phase)); // it begins softly
    w.quiet = 0;
  },
  // how far a point is moved by all waves now (wx, wy) and how fast it moves (wvx, wvy)
  wx: 0, wy: 0, wvx: 0, wvy: 0,
  ripple(x, y) {
    this.wx = this.wy = this.wvx = this.wvy = 0;
    for (const w of this.waves) {
      const dx = wdx(x - w.x), dy = wdy(y - w.y), r2 = dx * dx + dy * dy, r = Math.sqrt(r2), t = (w.t - r / this.WAVE) / this.BEAT, i = 2 * Math.floor(t), p = w.past; if (t < 0 || r < 1 || i + 3 >= p.length) continue;
      const s2 = 2 * dx * dy / r2, c2 = (dx * dx - dy * dy) / r2, size = this.FROM / (r + this.NEAR) * r2 / (r2 + this.NEAR * this.NEAR) / r; // sin 2a and cos 2a of the direction a
      const now = s2 * p[i] - c2 * p[i + 1], next = s2 * p[i + 2] - c2 * p[i + 3], far = size * lerp(now, next, t - i / 2), fast = size * (next - now) / this.BEAT; // far = strength × sin(2a - phase)
      this.wx -= dy * far; this.wy += dx * far; this.wvx -= dy * fast; this.wvy += dx * fast;
    }
  },
  // the same wave as a landscape, the way it is usually drawn: 1 on a high crest, -1 in a deep valley. Strength × cos(2a - phase): highest where space is
  // stretched most. Further out it fades with √r instead of r, or the arms would be gone too soon to see
  LOUD: 10, // that strong is a crest of 1
  height(x, y) {
    let h = 0;
    for (const w of this.waves) {
      const dx = wdx(x - w.x), dy = wdy(y - w.y), r2 = dx * dx + dy * dy, r = Math.sqrt(r2), t = (w.t - r / this.WAVE) / this.BEAT, i = 2 * Math.floor(t), p = w.past, k = t - i / 2; if (t < 0 || r < 1 || i + 3 >= p.length) continue;
      h += ((dx * dx - dy * dy) * lerp(p[i], p[i + 2], k) + 2 * dx * dy * lerp(p[i + 1], p[i + 3], k)) / r2 / this.LOUD * Math.sqrt(this.FROM / (r + this.NEAR)) * r2 / (r2 + 4 * this.NEAR * this.NEAR);
    }
    return Math.tanh(h);
  },
  // how fast a new hole swings, and how soon that dies down: [ω, τ]
  ring(rs, turns) { const w = 2 * this.C / rs * (1.5251 - 1.1568 * (1 - turns) ** 0.1292), q = 0.7 + 1.4187 * (1 - turns) ** -0.499; return [w, 2 * q / w]; },
};
