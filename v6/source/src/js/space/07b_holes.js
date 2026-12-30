// ---------- black holes: one continuous mass; size, pull, speed, temperature, jets and mergers all follow from it ----------
// Masses are in solar masses (M☉) on a log scale. Classes are just labels over ranges:
//   primordial < 3 (hot, and they evaporate) · stellar · intermediate ≥ 100 (polar jets) · supermassive ≥ 100,000 (never spawns: built by mergers)
const HOLE_CLASS = [
  { id: 'primordial', name: 'primordial', min: 0 },
  { id: 'stellar', name: 'stellar', min: 3 },
  { id: 'intermediate', name: 'intermediate-mass', min: 100 },
  { id: 'supermassive', name: 'supermassive', min: 1e5 },
];
const HOLE_MAX = 4.3e6; // as heavy as Sagittarius A*, the one at the centre of our galaxy
const HAWKING_K = 0.2;  // evaporation: dM/dt = −k / M², so a hole of mass M lasts M³ / 3k seconds (only primordial ones run out)
const holeClass = M => (M >= 1e5 ? 3 : M >= 100 ? 2 : M >= 3 ? 1 : 0);
function fmtMass(M) {
  if (M < 10) return M.toFixed(1);
  if (M < 1e4) return String(Math.round(M));
  const e = Math.floor(Math.log10(M)), m = M / 10 ** e;
  return m.toFixed(1) + '×10' + String(e).split('').map(c => '⁰¹²³⁴⁵⁶⁷⁸⁹'[c]).join('');
}
// everything about a hole follows from its mass. The radius is softened (real horizons grow linearly with M).
function holeProps(M) {
  const lm = Math.log10(Math.max(0.1, M)), rh = clamp(12 + 10 * lm, 8, 74), f = rh / 14;
  return {
    rh, GM: 2.2e5 * rh ** 1.6,
    drift: 130 * f ** -1.4 * clamp(1 - (lm - 3) / 2.6, 0.04, 1), every: [0.6 * f ** 1.1, 1.4 * f ** 1.1], grip: clamp(1.6 * f ** -1.3, 0.15, 1.8), kick: M < 3 ? 1.5 : M < 30 ? 0.8 : 0,
    hawk: 0.45 * f ** 1.8, // Hawking temperature ∝ 1/M: small holes are hot and radiate fast
    jets: M >= 100, jetW: 9 + Math.max(0, rh - 38) * 0.4,
    cls: holeClass(M),
  };
}
// a log-uniform mass in a class, the heavier end opening up as the game goes on
function sampleMass(level = Game.level, cls) {
  const L = level, top = 2 + Math.min(2.95, 0.6 + L / 36 * 2.6);
  if (cls === undefined) cls = weightedPick([0, 1, 2], c => [2.2, 3, L > 10 ? 2 : 0.6][c]);
  const [lo, hi] = [[0.17, 0.46], [0.5, 1.98], [2, top], [5, 6.3]][cls];
  return 10 ** rand(lo, hi);
}
const Holes = {
  list: [], waves: [], pairs: [],
  RIPPLE: 26,             // how far the strongest wave moves things, 300 units from the merger. The real ones LIGO measures move them by less than a thousandth of a proton
  WIDE: 0.24, SLOWLY: 3,  // how far out of round a new hole is, and how much slower than in the equation it swings, or nobody would see it
  HOLD: 10,               // how firmly the inside of a hole stops an elite that falls in, per second
  // Two holes near each other. Distances are in units of both radii (rh) added up
  WIDEST: 7, NEAR: 3.4,    // inside WIDEST the gas they gather circles them both, and takes them along. Inside NEAR a merger is certain and gets announced
  TOUCH: 0.8,              // so close they are one hole
  AHEAD: 1.6, SOFT: 20,    // some come straight at each other and never circle. The gas between them catches those, this firmly per second, so that a merger comes at least AHEAD seconds after you were told: time to fold
  GAS: 0.7, RAM: 5, LAG: [0.045, 0.25],    // how fast that gas turns their fall into a circle, per radian of it, and how much slower than they it circles
  LOSS: 5,                 // how much more energy the waves carry off than in Peters' formula, or 30 + 30 suns would take 20 seconds from NEAR on
  TOP: 0.6,                // no faster than this part of the speed of light. The first pair LIGO heard met at about that
  sense: 1,                // which way round. The same way as every hole turns here
  // Sizes, in units of the radius that swallows (rh). A real hole's shadow is √27/2 ≈ 2.6 Schwarzschild radii wide, because light
  // passing closer than that falls in. Around it a thing at rh is seen at 2.2 rh, right where the disc begins: what you see is where you die.
  SHADOW: 1.5, RS: 1.5 / Math.sqrt(6.75),
  clear() { this.list.length = this.waves.length = this.pairs.length = 0; this.sense = 1; Gravity.clear(); Audio2.drone(false); },
  add(x, y, M = 20, o = {}) {
    M = clamp(M, 0.3, HOLE_MAX);
    const h = { x, y, vx: 0, vy: 0, tvx: 0, tvy: 0, M, L: holeProps(M), disk: [], hawk: 1, born: 0, arrive: o.arrive ?? 1.6, life: o.life ?? Infinity, tag: o.tag, kickT: 0, jetT: rand(4, 8), jetA: Math.random() * PI, lean: rand(-0.4, 0.4), jet: 0, id: uid(), fade: 0, pair: null, gx: 0, gy: 0, alone: 1, // pair: the merger it is in. gx, gy: how fast the group it circles in goes, alone: 1, or 0 in a group
      turns: rand(0.4, 0.95), ring: null, wobX: 0, wobY: 0 }; // turns: its spin, as a share of the fastest a hole can have. wob: how far it is out of round while it still swings from the merger that made it
    this.list.push(h); Audio2.drone(true);
    Game.toastOnce('hint-hole', 'Bigger hole, fewer cats can outrun it. One always can.');
    return h;
  },
  setMass(h, M) { const c0 = h.L.cls; h.M = clamp(M, 0.05, HOLE_MAX); h.L = holeProps(h.M); return h.L.cls !== c0; },
  // somewhere far from the cat
  spawn(o = {}) {
    let p; for (let k = 0; k < 20; k++) { p = Game.farPoint(460, 280); if (this.list.every(h => Math.hypot(wdx(h.x - p.x), wdy(h.y - p.y)) > this.WIDEST * h.L.rh + 150)) break; } // and not right beside another one
    return this.add(p.x, p.y, o.M || sampleMass(Game.level, o.cls), o);
  },
  evaporate(tag) { for (const h of this.list) if (!tag || h.tag === tag) h.life = Math.min(h.life, 0.8); },
  there: h => h.arrive > 0 ? 0 : h.born * (1 - h.fade), // 0 to 1: how much of it is here already, or still
  // how much of a hole's pull cats and enemies feel. Bullets fly freely, see Gravity
  share: k => k === K_CAT ? (Game.mode === 'arcade' ? clamp(0.55 + 0.45 * Game.D.bspd, 0.8, 1.1) : 1) : k === K_EN ? 1.6 : 0,
  acc(s, x, y, k, o, w) { w *= this.share(k); if (w) k === K_CAT ? Gravity.walker(o, x, y, w, Mass.outruns(Player.n), Mass.HELD[0]) : Gravity.walker(o, x, y, w); },
  fly: (s, x, y, k, v, w, dt) => k === K_PB ? Gravity.shine(x, y, v, dt) : Gravity.fly(x, y, v, w, dt),
  slow: (s, x, y, k) => k === K_EN ? Gravity.clock(x, y) : 1, // bullets: in fly
  drag(s, x, y, o) { Gravity.dragged(o, x, y); },
  // how far out a hole holds n cats that run at this speed: closer than that they lose ground however they run, until they fold.
  // 0 if it can't hold that many. r² √(1 - rs/r) = k, solved by putting the answer in again
  reach(h, n, run) {
    if (h.arrive > 0 || n < Mass.holds(h.M)) return 0;
    const k = Mass.HELD[0] * Mass.cats(n) * this.share(K_CAT) * h.L.GM * this.there(h) / (CFG.player.grip * run), rh = h.L.rh; let r = Math.sqrt(k); if (!(r > 0)) return 0;
    for (let i = 0; i < 6; i++) r = Math.sqrt(k * Gravity.factor(rh * this.RS, Math.max(r, rh)));
    return r > rh ? r : 0;
  },
  holding(P, run) { for (const h of this.list) { const r = this.reach(h, P.n, run); if (r && wdx(h.x - P.x) ** 2 + wdy(h.y - P.y) ** 2 < r * r) return h; } return null; },
  // the hole that swallows whatever is at (x, y). Bullets feed it a little right away; an enemy does when it dies in there (feed)
  sink(s, x, y, k) {
    const extra = k === K_CAT ? 6 : k === K_EN ? 4 : 0;
    for (const h of this.list) {
      if (h.born <= 0.5 || h.fade > 0.3 || wdx(h.x - x) ** 2 + wdy(h.y - y) ** 2 >= (h.L.rh + extra) ** 2) continue;
      if (k === K_EB || k === K_PB) h.fed = (h.fed || 0) + (k === K_EB ? 0.025 : 0.01);
      return h;
    }
    return null;
  },
  // an enemy torn apart in a hole adds its mass to it
  feed(h, e, share = 1) {
    const dm = e.mass * share * Mass.MEAL; h.fed = (h.fed || 0) + dm; Notes.obs('hole:' + HOLE_CLASS[h.L.cls].id, 'feed');
    FX.ring(h.x, h.y, h.L.rh * (e.elite ? 5 : 2.6), h.L.rh, 0.4, PI_.orange, e.elite ? 5 : 2.5);
    if (e.elite) FX.text(h.x, h.y - h.L.rh * 1.6, '+' + Math.round(dm) + ' M☉', PI_.gold, { size: 16, font: 'serif', life: 1.4 });
  },
  // an elite is heavy enough to fight it: the tide tears off a good part of its health (Mass.BITE), then it wrenches itself free for a few seconds
  tear(h, e, dt) {
    const bite = (e.maxHp || 100) * 0.28 * dt; e.hp -= bite; e.torn = (e.torn || 0) + bite; e.flash = Math.max(e.flash || 0, 0.06);
    const stop = Math.exp(-this.HOLD * dt); e.vx *= stop; e.vy *= stop; // from in there nothing just flies out on the other side
    if (Math.random() < dt * 6) FX.spawn(e.x + rand(-e.r, e.r), e.y + rand(-e.r, e.r), 0, 0, 0.4, 4, PI_.orange);
    if ((e.tideT = (e.tideT || 0) - dt) <= 0) { e.tideT = 1.2; FX.text(e.x, e.y - e.r - 12, 'tidal stress', PI_.orange, { size: 12, font: 'serif' }); }
    const dead = e.hp <= 0; if (!dead && e.torn < e.maxHp * Mass.BITE) return;
    this.feed(h, e, Mass.BITE); e.torn = 0;
    if (dead) { FX.text(e.x, e.y - 14, 'spaghettified', PI_.orange, { size: 14, font: 'serif' }); Game.killEnemy(e, 'blackhole'); return; }
    const [ux, uy] = toCat(e), side = chance(0.5) ? 340 : -340; e.loose = Mass.LOOSE; e.vx = -uy * side; e.vy = ux * side; // sideways, never at the cats
    Notes.obs('hole:' + HOLE_CLASS[h.L.cls].id, 'tear'); FX.text(e.x, e.y + e.r + 24, 'tore free', PI_.white, { size: 14, font: 'serif' });
  },
  threat(P, pad) { // for perfect folds: a wave front or a horizon right on top of a cat
    return this.waves.some(w => w.hurts && P.branches.some(b => Math.abs(Math.hypot(wdx(b.px - w.x), wdy(b.py - w.y)) - w.r) < w.w + w.speed * 0.15 + pad)) || this.list.some(h => P.branches.some(b => Math.hypot(wdx(b.px - h.x), wdy(b.py - h.y)) < h.L.rh + pad + 10));
  },
  update(dt) {
    const L = this.list;
    for (let i = L.length - 1; i >= 0; i--) {
      const h = L[i];
      if (h.arrive > 0) { h.arrive -= dt; if (h.arrive <= 0) { Grid.impulse(h.x, h.y, -900, 400); FX.ring(h.x, h.y, 300, 10, 0.5, PI_.orange, 4); Audio2.sfx('boom'); Notes.see('hole:' + HOLE_CLASS[h.L.cls].id); if (h.L.cls > 0) Notes.count('hole:' + HOLE_CLASS[h.L.cls].id); } continue; }
      h.born = Math.min(1, h.born + dt * 0.8);
      if (h.fed) { const grew = this.setMass(h, h.M + h.fed); h.fed = 0; if (grew) this.classUp(h); }
      // Hawking evaporation: only primordial holes lose mass fast enough to notice, and they speed up as they shrink
      if (h.M < 3 && !h.pair) {
        this.setMass(h, h.M - HAWKING_K / (h.M * h.M) * dt);
        if (h.M < 0.6) Notes.obs('hole:primordial', 'shrink');
        if (h.M <= 0.25) { this.pop(h, true); L.splice(i, 1); if (!L.length) Audio2.drone(false); continue; }
      }
      if ((h.life -= dt) <= 0 && !h.fade && !h.pair) h.fade = 0.001; // an event hole that has outstayed its welcome drifts away, but not out of a merger you were told about
      if (h.fade) { h.fade += dt / 1.2; if (h.fade >= 1) { L.splice(i, 1); if (!L.length) Audio2.drone(false); Feed.add('A black hole drifted away'); continue; } }
      if (h.ring) { // just merged: it wobbles until it is round, and that sends out the last of the waves
        const q = h.ring, e = Math.exp(-(q.t += dt) / q.tau), a = q.phase + q.w * q.t; h.wobX = q.wide * e * Math.cos(a); h.wobY = q.wide * e * Math.sin(a); Gravity.swing(q.wave, a, q.strong * e);
        if (e < 0.01) { h.ring = null; h.wobX = h.wobY = 0; }
      }
      const D = h.L;
      if (h.disk.length < 50 + D.rh * 2 && Math.random() < 0.9) h.disk.push({ r: rand(D.rh * 1.5, D.rh * 4.2), a: Math.random() * TAU, life: rand(1.5, 4), t: 0, c: pick(h.M < 3 ? [PI_.white, PI_.ice, PI_.cyan] : [PI_.pink, PI_.orange, PI_.violet, PI_.gold]) }); // accretion disk, only drawn without WebGL. It turns by Kepler's third law: Ω ∝ r^-1.5
      for (let j = h.disk.length - 1; j >= 0; j--) { const d = h.disk[j]; d.t += dt; d.a += dt * 1.9 * (D.rh * 3 / d.r) ** 1.5 * Math.sqrt(30 / D.rh); d.r -= dt * 9; if (d.t > d.life || d.r < D.rh) h.disk.splice(j, 1); }
      if ((h.hawk -= dt) <= 0) {
        h.hawk = D.hawk * rand(0.8, 1.25);
        if (Game.mode !== 'lab' && h.fade <= 0) { const a = Math.random() * TAU; Bullets.fire(h.x + Math.cos(a) * (D.rh + 22), h.y + Math.sin(a) * (D.rh + 22), Math.cos(a) * 90, Math.sin(a) * 90, { col: h.M < 3 ? PI_.ice : PI_.white, r: 5.5, life: 7 }); }
        if (h.M < 3) Notes.obs('hole:primordial', 'hawking');
      }
      if (D.jets && h.fade <= 0 && (h.jet || !h.pair)) this.jets(h, dt); // no new jets once two of them close in
    }
    this.wander(dt);
    this.fall(dt);
    this.watch(dt);
    for (let i = this.waves.length - 1; i >= 0; i--) if (this.wave(this.waves[i], dt)) this.waves.splice(i, 1);
    this.tell(dt);
  },
  // what the rest of the world gets to know. Of one that circles, how fast its group goes: straight on is not where it will be
  tell(dt) {
    Gravity.begin();
    for (const h of this.list) { const k = this.there(h), rs = h.L.rh * this.RS * k, on = h.alone; if (k > 0) Gravity.tell(h.id, h.x, h.y, lerp(h.gx, h.vx, on), lerp(h.gy, h.vy, on), rs, h.L.GM * k, Gravity.spun(rs, h.turns), h.L.rh, h.M); }
    Gravity.end(dt);
  },
  // the last of a primordial hole: one bright flash of Hawking radiation
  pop(h, evap) {
    Bullets.ring(h.x, h.y, 14, 150, { col: PI_.ice, r: 5.5, life: 5 }, Math.random() * TAU);
    FX.ring(h.x, h.y, h.L.rh, 160, 0.6, PI_.white, 5); FX.burst(h.x, h.y, 40, 380, [PI_.white, PI_.ice, PI_.cyan], { life: 0.7, size: 4 });
    Game.post.flash = [0.85, 0.95, 1, 0.35]; Audio2.sfx('pop');
    if (evap) { Feed.add('A black hole evaporated', 'ice', 'Hawking radiation'); Notes.obs('hole:primordial', 'evaporate'); Notes.count('hole:primordial'); }
  },
  classUp(h) {
    const c = HOLE_CLASS[h.L.cls];
    Feed.add('Now ' + (c.id === 'intermediate' ? 'an ' : 'a ') + c.name + ' black hole', 'gold', fmtMass(h.M) + ' M☉');
    Notes.see('hole:' + c.id); if (c.id === 'supermassive') Notes.obs('hole:supermassive', 'formed');
  },
  // relativistic jets out of both poles: a dashed warning, then two sweeping beams, stronger for heavier holes
  jets(h, dt) {
    const warn = 1.2 * Game.tele(true), sweep = 0.45 * (h.L.cls >= 3 ? 1.3 : 1);
    h.jetA += dt * 0.05;
    if (h.jet === 0 && (h.jetT -= dt) <= 0) { h.jet = 1; h.jetT = warn; Audio2.sfx('charge'); }
    else if (h.jet === 1 && (h.jetT -= dt) <= 0) { h.jet = 2; h.jetT = 1.4 + h.L.rh * 0.012; Audio2.sfx('zap'); addTrauma(0.25); Notes.obs('hole:' + HOLE_CLASS[h.L.cls].id, 'jets'); }
    else if (h.jet === 2) {
      h.jetA += dt * sweep;
      for (const s of [0, PI]) Game.beamHit(h.x, h.y, h.jetA + s, 1800, h.L.jetW, null, 'polar jet');
      if ((h.jetT -= dt) <= 0) { h.jet = 0; h.jetT = rand(6, 10) * clamp(1.4 - h.L.rh / 100, 0.7, 1.2); }
    }
  },
  // ----- holes among themselves -----
  // Nothing here follows a script. Every hole pulls on every other, and what comes of it, comes of it:
  //   pull        a = GM/r² (1 + 3h²/(c²r²)), as in Gravity, with GM = c²/2 · (both rs) and h = r × v of one as seen from the other. The lighter one does
  //               most of the moving, so that both together keep their momentum. Einstein's part leaves no circle closer than 3 rs: from there they plunge
  //   waves       carry off the energy P = 8/15 · G³m₁²m₂²/(c⁵r⁴) · (12v² - 11ṙ²) (Peters and Mathews, 1963), LOSS times as much here. So they come closer,
  //               circle faster (Kepler), and lose still more: the chirp
  //   gas         they gather circles both of them, a little slower than they do. It takes holes that fly past along into a circle, and brakes them there.
  //               Around 3 rs it ends, as every disc does. Real pairs need it too: waves alone would take longer than the universe is old
  // With more than two, the closest two count as one for the third, and so on (Jacobi's way of taking such a dance apart): waves and gas act between those.
  groups: [],
  // two things (holes, or groups of them) as one
  join(p, q, dx, dy) {
    const M = p.M + q.M, w = q.M / M;
    return { M, s: p.s + q.s, x: p.x + dx * w, y: p.y + dy * w, vx: lerp(p.vx, q.vx, w), vy: lerp(p.vy, q.vy, w), hs: p.hs.concat(q.hs) };
  },
  push(g, dvx, dvy) { for (const h of g.hs) { h.vx += dvx; h.vy += dvy; } g.vx += dvx; g.vy += dvy; },
  // one short step of the dance
  dance(dt) {
    const L = this.list.filter(h => h.arrive <= 0), C2 = Gravity.C ** 2;
    for (const h of L) h.ax = h.ay = 0; for (const p of this.pairs) p.here = false;
    for (let i = 0; i < L.length; i++) for (let j = i + 1; j < L.length; j++) {
      const a = L[i], b = L[j], dx = wdx(b.x - a.x), dy = wdy(b.y - a.y), s = a.L.rh + b.L.rh, d = Math.hypot(dx, dy) || 1, r = Math.max(d, this.TOUCH * s), h = dx * (b.vy - a.vy) - dy * (b.vx - a.vx);
      const pull = C2 / 2 * this.RS * s / (r * r) * (1 + 3 * h * h / (C2 * r * r)) * this.there(a) * this.there(b) / d, M = a.M + b.M;
      a.ax += dx * pull * b.M / M; a.ay += dy * pull * b.M / M; b.ax -= dx * pull * a.M / M; b.ay -= dy * pull * a.M / M;
      if (!a.fade && !b.fade && (d < this.TOUCH * s || d < this.NEAR * s && Math.abs(h) < 2 * this.RS * s * Gravity.C && dx * (b.vx - a.vx) + dy * (b.vy - a.vy) < 0)) this.pairUp(a, b, d, s); // they can't miss any more, whoever else is near
      if (d < 520 && !a.toldPull) { a.toldPull = b.toldPull = true; Notes.obs('hole:merger', 'attract'); }
    }
    for (const h of L) { h.vx += h.ax * dt; h.vy += h.ay * dt; const fast = Math.hypot(h.vx, h.vy) / (this.TOP * Gravity.C); if (fast > 1) { h.vx /= fast; h.vy /= fast; } }
    let G = L.map(h => ({ M: h.M, s: h.L.rh, x: h.x, y: h.y, vx: h.vx, vy: h.vy, hs: [h] }));
    for (;;) { // the closest two that hold each other, again and again
      let best = null, near = this.WIDEST;
      for (let i = 0; i < G.length; i++) for (let j = i + 1; j < G.length; j++) {
        const p = G[i], q = G[j], dx = wdx(q.x - p.x), dy = wdy(q.y - p.y), d = Math.hypot(dx, dy) || 1, s = p.s + q.s; if (d >= near * s || p.hs.concat(q.hs).some(h => h.fade)) continue;
        const vx = q.vx - p.vx, vy = q.vy - p.vy; if (vx * vx + vy * vy > C2 * this.RS * s / d * (1 + (dx * vy - dy * vx) ** 2 / (C2 * d * d))) continue; // too fast: it flies on
        near = d / s; best = [p, q, dx, dy, d, s];
      }
      if (!best) break;
      const [p, q, dx, dy, d, s] = best, M = p.M + q.M, ux = dx / d, uy = dy / d, vx = q.vx - p.vx, vy = q.vy - p.vy, k = this.brake(p.M * q.M / (M * M), d, s, Math.min(1, ((vx * ux + vy * uy) ** 2) / (vx * vx + vy * vy || 1)));
      const round = k.speed * this.sense * Math.sqrt(p.hs.concat(q.hs).reduce((m, h) => Math.min(m, h.born), 1)), waves = Math.exp(-k.waves * dt), gas = damp(k.gas * (1 + this.RAM * Math.hypot(vx + uy * round, vy - ux * round) / k.speed), dt);
      let nx = vx * waves, ny = vy * waves; nx += (-uy * round - nx) * gas; ny += (ux * round - ny) * gas;
      const fast = Math.hypot(nx, ny) / (this.TOP * Gravity.C); if (fast > 1) { nx /= fast; ny /= fast; }
      this.push(p, (vx - nx) * q.M / M, (vy - ny) * q.M / M); this.push(q, (nx - vx) * p.M / M, (ny - vy) * p.M / M);
      if (p.hs.length + q.hs.length === 2) this.pairUp(p.hs[0], q.hs[0], d, s);
      G = G.filter(g => g !== p && g !== q); G.push(this.join(p, q, dx, dy));
    }
    for (const p of this.pairs) if (p.here && p.age < this.AHEAD) {
      const { a, b } = p, dx = wdx(b.x - a.x), dy = wdy(b.y - a.y), d = Math.hypot(dx, dy) || 1, closer = -((b.vx - a.vx) * dx + (b.vy - a.vy) * dy) / d;
      const most = Math.max(0, d - this.TOUCH * (a.L.rh + b.L.rh)) / (this.AHEAD - p.age + 0.05), k = closer > most ? (closer - most) * damp(this.SOFT + 1 / (this.AHEAD - p.age + 0.02), dt) / (d * (a.M + b.M)) : 0;
      a.vx -= dx * k * b.M; a.vy -= dy * k * b.M; b.vx += dx * k * a.M; b.vy += dy * k * a.M; p.age += dt;
    }
    this.groups = G;
    for (const h of L) { h.x += h.vx * dt; h.y += h.vy * dt; }
    for (const g of G) { g.x += g.vx * dt; g.y += g.vy * dt; }
    for (let i = 0; i < L.length; i++) for (let j = i + 1; j < L.length; j++) {
      const a = L[i], b = L[j]; if (a.born < 1 || b.born < 1 || a.fade || b.fade || Math.hypot(wdx(b.x - a.x), wdy(b.y - a.y)) > this.TOUCH * (a.L.rh + b.L.rh)) continue;
      const p = this.pairUp(a, b, this.TOUCH * (a.L.rh + b.L.rh), a.L.rh + b.L.rh); if (p.age < this.AHEAD * 0.7) continue; // so sudden that nobody had time to fold: they hold on to each other a moment longer
      this.coalesce(p); return true;
    }
  },
  // what slows two of them down at the distance d, per second, and how fast the gas there circles. nu = m₁m₂/M², s = both rh, in2 = how much of the speed is towards each other, squared
  brake(nu, d, s, in2 = 0) {
    const C = Gravity.C, rs = this.RS * s, GM = rs * C * C / 2, far = clamp((d / s - this.NEAR) / 1.5, 0, 1), lag = lerp(...this.LAG, far);
    return { lag, waves: this.LOSS * 8 / 15 * nu * GM ** 3 / (C ** 5 * Math.max(d, this.TOUCH * s) ** 4) * (12 - 11 * in2), speed: (1 - lag) * this.circle(d, s),
      gas: this.GAS * Math.sqrt(GM / d ** 3) * clamp((this.WIDEST - d / s) / 1.5, 0, 1) * clamp((d / rs - 2.5) / 0.7, 0, 1) };
  },
  // the speed that keeps two of them on a circle
  circle(d, s) { const rs = this.RS * s; return Math.sqrt(rs * Gravity.C ** 2 / 2 / d / (1 - 1.5 * rs / Math.max(d, 2.2 * rs))); },
  // how long two of them still have, on circles that shrink. Per radian they lose the part 2 (waves + gas · lag) of their distance, times Einstein's
  // (1 - 1.5rs/r) / (1 - 3rs/r), and less because the gas also holds up their fall. That decides how hard the gas blows, so it is worked out a few times. Then the plunge
  left(a, b, d) {
    const s = a.L.rh + b.L.rh, rs = this.RS * s, nu = a.M * b.M / (a.M + b.M) ** 2, to = 3 * rs, N = 12; let t = this.PLUNGE * clamp((d / s - this.TOUCH) / (3 * this.RS - this.TOUCH), 0, 1) * rs / Gravity.C;
    if (d > to) for (let i = 0, fall = 0.1; i < N; i++) {
      const r = to + (d - to) * (i + 0.5) / N, k = this.brake(nu, r, s), v = this.circle(r, s), turn = v / r, bend = (1 - to / 2 / r) / (1 - to / r);
      for (let n = 0; n < 6; n++) { const q = k.gas / turn * (1 + this.RAM * Math.hypot(k.lag, fall)); fall = lerp(fall, Math.min(0.5, 2 * (k.waves / turn + q * k.lag) * bend / (1 + q * q / (1 - to / r))), 0.6); } // fall: how fast they come closer, as a part of how fast they circle
      t += (d - to) / N / (fall * v);
    }
    return t;
  },
  PLUNGE: 22,              // how long the last bit takes, in the time light needs for rs
  // two holes that will be one. This keeps what goes with it: the wave, the countdown, the sound
  pairUp(a, b, d, s) {
    let p = this.pairs.find(q => q.a === a && q.b === b); if (!p) { if (d > this.NEAR * s) return; this.pairs.push(p = { a, b, on: 0, age: 0, left: Math.max(this.AHEAD, this.left(a, b, d)), told: false, chirped: false, turn: 0 }); }
    const dx = wdx(b.x - a.x), dy = wdy(b.y - a.y), M = a.M + b.M; p.here = true; p.ang = Math.atan2(dy, dx); p.turn = (dx * (b.vy - a.vy) - dy * (b.vx - a.vx)) / (d * d);
    p.cx = a.x + dx * b.M / M; p.cy = a.y + dy * b.M / M; p.d = d; p.f = clamp((this.NEAR - d / s) / (this.NEAR - this.TOUCH), 0, 1); p.now = this.left(a, b, d);
    p.strong = this.RIPPLE * 4 * a.M * b.M / (M * M) * clamp(Math.log10(M) / 3, 0.3, 1.2) * Math.min(1, this.TOUCH * s / d); // stronger the closer they are
    if (!p.wave) p.wave = Gravity.wave(p.cx, p.cy);
    return p;
  },
  fall(dt) {
    let fast = 0; const L = this.list; // close together they need shorter steps
    for (let i = 0; i < L.length; i++) for (let j = i + 1; j < L.length; j++) { const s = L[i].L.rh + L[j].L.rh, d = Math.max(this.TOUCH * s, Math.hypot(wdx(L[j].x - L[i].x), wdy(L[j].y - L[i].y))); fast = Math.max(fast, this.circle(d, s) / d); }
    const n = clamp(Math.ceil(fast * dt / 0.05), 1, 24);
    for (let k = 0; k < n; k++) this.dance(dt / n);
  },
  // the drift of every hole, or of every group as a whole, which leaves the circling inside alone: a new heading every so often, and sudden kicks; walls turn it round
  wander(dt) {
    for (const g of this.groups) {
      g.hs = g.hs.filter(h => this.list.includes(h)); if (!g.hs.length) continue;
      const h = g.hs.reduce((a, b) => b.M > a.M ? b : a), D = h.L, out = (k, i) => g.hs.reduce((m, q) => Math.max(m, i * (k === 'x' ? wdx(q.x - g.x) : wdy(q.y - g.y))), 0), l = out('x', -1), r = out('x', 1), t = out('y', -1), b = out('y', 1);
      let vx = g.vx, vy = g.vy;
      for (const q of g.hs) { h.tvx += q.ax * q.M / g.M * dt * 0.5; h.tvy += q.ay * q.M / g.M * dt * 0.5; } // steer toward the others too, so it doesn't just bounce back to its old heading. What pulls inside the group cancels out
      if ((h.kickT -= dt) <= 0) {
        h.kickT = rand(...D.every); const a = Math.random() * TAU, s = D.drift * rand(0.4, 1.2); h.tvx = Math.cos(a) * s; h.tvy = Math.sin(a) * s;
        if (D.kick && chance(0.3)) { vx += Math.cos(a) * D.drift * D.kick; vy += Math.sin(a) * D.drift * D.kick; }
      }
      const m = 120 + D.rh * 3, turn = D.drift * 0.3;
      if (g.x - l < m) h.tvx = Math.max(Math.abs(h.tvx), turn); if (g.x + r > W - m) h.tvx = -Math.max(Math.abs(h.tvx), turn);
      if (g.y - t < m) h.tvy = Math.max(Math.abs(h.tvy), turn); if (g.y + b > H - m) h.tvy = -Math.max(Math.abs(h.tvy), turn);
      const grip = h.recoilT > 0 ? D.grip * 0.25 : D.grip; if (h.recoilT > 0) h.recoilT -= dt;
      vx += (h.tvx - vx) * damp(grip, dt); vy += (h.tvy - vy) * damp(grip, dt); // heavy holes are slow to change course
      if (!World.wrap) {
        const x = Math.max(0, 60 - g.x + l) || Math.min(0, W - 60 - g.x - r), y = Math.max(0, 60 - g.y + t) || Math.min(0, H - 60 - g.y - b); if (x * vx < 0) vx *= -0.5; if (y * vy < 0) vy *= -0.5;
        if (x || y) { const most = 350 * dt; for (const q of g.hs) { q.x += clamp(x, -most, most); q.y += clamp(y, -most, most); } }
      }
      this.push(g, vx - g.vx, vy - g.vy);
      for (const q of g.hs) { q.gx = g.vx; q.gy = g.vy; q.alone = clamp(q.alone + (g.hs.length > 1 ? -2 : 2) * dt, 0, 1); }
    }
  },
  // the mergers that are on their way: tell the player, count down, shake space
  watch(dt) {
    for (const h of this.list) h.pair = null;
    for (let i = this.pairs.length - 1; i >= 0; i--) {
      const p = this.pairs[i], { a, b } = p, w = Gravity.waves.find(q => q.id === p.wave);
      if (p.here) { a.pair = b.pair = p; p.on = Math.min(1, p.on + dt * 4); } else { p.on -= dt * 4; p.ang += p.turn * dt; if (p.on <= 0) { this.pairs.splice(i, 1); continue; } } // something came between them
      if (w) { w.x = p.cx; w.y = p.cy; } Gravity.swing(p.wave, 2 * p.ang, p.strong * Math.max(0, p.on)); // the wave swings twice as fast as they circle
      p.left = Math.max(0, p.left - dt); p.left += (p.now - p.left) * damp(3, dt); // an estimate, because anything can still pull on them
      if (Math.random() < (0.3 + p.f) * p.on) Grid.impulse(p.cx, p.cy, 200 + 900 * p.f, 300 + 300 * p.f);
      if (!p.told) {
        p.told = true; const big = Math.max(a.M, b.M), small = Math.min(a.M, b.M);
        Game.banner('INSPIRAL · ' + fmtMass(big) + ' + ' + fmtMass(small) + ' M☉', small / big > 0.08 ? 'Two black holes are about to merge. A gravitational wave is coming: fold as it reaches you.' : 'A small black hole is falling into a much bigger one. The wave will be weak.', 2.2);
      }
      if (!p.chirped && p.left < 2.6) { p.chirped = true; Audio2.sfx('chirp'); Notes.obs('hole:merger', 'inspiral'); } // the sound is that long
    }
  },
  // two holes on a circle, at the distance where a merger begins
  twins(x, y, m1, m2, o = {}) {
    const a = this.add(x, y, m1, { arrive: 0, ...o }), b = this.add(x, y, m2, { arrive: 0, ...o }), s = a.L.rh + b.L.rh, d = s * (this.NEAR + 0.2), v = this.circle(d, s) * this.sense, M = m1 + m2; a.born = b.born = 1;
    a.x -= d * m2 / M; b.x += d * m1 / M; a.vy = -v * m2 / M; b.vy = v * m1 / M; return [a, b];
  },
  mirror() { this.sense = -this.sense; for (const h of this.list) { h.tvx = -h.tvx; h.gx = -h.gx; } for (const g of this.groups) { g.x = W - g.x; g.vx = -g.vx; } for (const p of this.pairs) { p.cx = W - p.cx; p.ang = PI - p.ang; p.turn = -p.turn; } }, // left and right change places
  // The result is what real mergers give: a hole slightly lighter than the two together (the rest leaves as gravitational waves), a wave
  // as strong as the masses make it, and a recoil kick when the masses are unequal.
  coalesce(p) {
    const L = this.list, m1 = Math.max(p.a.M, p.b.M), m2 = Math.min(p.a.M, p.b.M), Mt = m1 + m2, nu = m1 * m2 / (Mt * Mt);
    const frac = 0.0572 * nu + 0.498 * nu * nu;          // fraction of the mass radiated as gravitational waves (≈4.8% for equal masses)
    const Mf = Math.min(HOLE_MAX, Mt * (1 - frac)), Erad = Mt * frac;
    const Mc = (m1 * m2) ** 0.6 / Mt ** 0.2;               // chirp mass: what sets how loud the wave is
    const vk = 12000 * nu * nu * Math.sqrt(Math.max(0, 1 - 4 * nu)) * (1 - 0.93 * nu); // recoil, km/s (zero for equal masses, ≈175 at most)
    const c0 = Math.max(p.a.L.cls, p.b.L.cls), life = Math.max(p.a.life, p.b.life), tag = p.a.tag;
    L.splice(L.indexOf(p.a), 1); L.splice(L.indexOf(p.b), 1); this.pairs = this.pairs.filter(q => q !== p);
    // the merged hole forms at the centre of mass and goes on as both together did
    const w = p.b.M / Mt, wave = Gravity.waves.find(q => q.id === p.wave), cx = World.wrap ? wrapX(p.cx) : p.cx, cy = World.wrap ? wrapY(p.cy) : p.cy, vx = lerp(p.a.vx, p.b.vx, w), vy = lerp(p.a.vy, p.b.vy, w), old = p.a.M > p.b.M ? p.a : p.b; if (wave) { wave.x = cx; wave.y = cy; }
    const h = this.add(cx, cy, Mf, { arrive: 0, life, tag }); h.born = 1; Object.assign(h, { vx, vy, tvx: vx, tvy: vy, jetA: old.jetA, lean: old.lean, disk: old.disk });
    h.turns = clamp(3.4641 * nu - 3.5171 * nu * nu + 2.5763 * nu ** 3 + (p.a.M ** 2 * p.a.turns + p.b.M ** 2 * p.b.turns) / (Mt * Mt) * 0.4, 0, 0.98); // the circling becomes spin: 0.69 for equal masses (Barausse and Rezzolla, 2009)
    const [w0, tau] = Gravity.ring(h.L.rh * this.RS, h.turns); h.ring = { t: 0, w: w0 / this.SLOWLY, tau: tau * this.SLOWLY, phase: 2 * p.ang, wide: this.WIDE * 4 * nu, strong: p.strong, wave: p.wave };
    if (vk > 8) { const a = Math.random() * TAU, v = 560 * vk / 175; h.vx += Math.cos(a) * v; h.vy += Math.sin(a) * v; h.tvx += Math.cos(a) * v * 0.2; h.tvy += Math.sin(a) * v * 0.2; h.recoilT = 1.6; h.kickT = 1.6; FX.text(cx, cy + 70, 'recoil ' + Math.round(vk) + ' km/s', PI_.ice, { size: 13, font: 'serif', life: 1.6 }); Notes.obs('hole:merger', 'recoil'); }
    const s = clamp(Math.log10(Mc) / 4, 0.04, 1.2), loud = s >= 0.2;
    this.waves.push({ x: cx, y: cy, r: 30, speed: Gravity.WAVE, w: 12 + 22 * s, s, hurts: loud, dmg: 6 + 26 * s, hit: new Set(), shook: false });
    Game.post.ripples.push({ x: cx, y: cy, r: 0, speed: Gravity.WAVE, t: 0, life: 2 + 2 * s, a: 0.008 + 0.025 * s });
    Grid.impulse(cx, cy, 600 + 2000 * s, 600 + 800 * s); addTrauma(0.2 + 0.6 * Math.min(1, s)); if (loud) Game.post.flash = [0.8, 0.9, 1, 0.2 + 0.3 * Math.min(1, s)];
    FX.text(cx, cy - 70, 'GW' + new Date().toISOString().slice(2, 10).replace(/-/g, ''), PI_.white, { size: 14 + 8 * Math.min(1, s), life: 2, vy: -20 });
    Audio2.sfx('merger'); Input.rumble(0.3 + 0.5 * Math.min(1, s), 400);
    Feed.add(fmtMass(m1) + ' + ' + fmtMass(m2) + ' → ' + fmtMass(Mf) + ' M☉', 'ice', fmtMass(Erad) + ' M☉ radiated');
    Game.stats.mergers = (Game.stats.mergers || 0) + 1; Ach.unlock('merger');
    Notes.obs('hole:merger', 'merger'); Notes.obs('hole:merger', 'massloss'); if (!loud) Notes.obs('hole:merger', 'quiet'); Notes.count('hole:merger');
    if (h.L.cls > c0) { const c = HOLE_CLASS[h.L.cls]; Game.banner(c.name.toUpperCase() + ' BLACK HOLE', 'Two lighter holes merged into a ' + c.name + ' one: ' + fmtMass(Mf) + ' suns.', 2.2); Notes.see('hole:' + c.id); if (c.id === 'supermassive') Notes.obs('hole:supermassive', 'formed'); }
  },
  // The front of the wave, where it is strongest: a growing ring that hurts enemies (not real, and neither is that it hurts anyone; the rest of the wave
  // is in Gravity and only moves things). It erases bullets, and measures cats it crosses if it is loud enough
  wave(w, dt) {
    w.r += w.speed * dt;
    const inBand = (x, y) => Math.abs(Math.hypot(wdx(x - w.x), wdy(y - w.y)) - w.r) < w.w;
    for (const e of Game.enemies) {
      if (e.dead || e.boss || w.hit.has(e) || !inBand(e.x, e.y)) continue;
      w.hit.add(e); if (w.hurts) Game.damageEnemy(e, w.dmg, e.x, e.y);
    }
    for (let i = EB.n - 1; i >= 0; i--) if (inBand(EB.x[i], EB.y[i]) && Math.random() < 0.6 * Math.min(1, w.s * 2)) { FX.spawn(EB.x[i], EB.y[i], 0, 0, 0.3, 4, EB.col[i]); EB.kill(i); }
    if (w.hurts && !w.hitCat && !Player.dead) {
      const set = Player.branches.filter(b => b.grace <= 0 && inBand(b.px, b.py));
      if (set.length) { w.hitCat = true; if (Player.protected()) { FX.text(Player.x, Player.y - 50, 'surfed the wave', PI_.cyan, { size: 15, font: 'serif' }); Ach.unlock('ripple'); Notes.obs('hole:merger', 'surf'); } else Player.measureHit(set, 'gravitational wave'); }
    }
    return w.r > Math.hypot(W, H) + 200;
  },
  // the disc without the shader (also in the field guide): two arms in the colours of heat, pink and violet between them, round (0, 0)
  arms(ctx, R, hot, turn) {
    const heat = hot ? [[60, 90, 255], [90, 175, 255], [220, 242, 255]] : [[245, 60, 35], [255, 145, 50], [255, 240, 205]], gap = hot ? [[80, 64, 255], [80, 105, 255], [80, 150, 255]] : [[130, 60, 255], [195, 68, 205], [255, 75, 155]], N = 18;
    const at = (a0, r) => { const a = turn + a0 - 3.75 * Math.log(r / 1.6); return [Math.cos(a) * r * R, Math.sin(a) * r * R]; };
    const arm = (a0, r0, r1, cs, al, w) => { for (let j = 0; j < N; j++) { // a spiral that trails behind the turn, fading in from outside
      const f = j / (N - 1) * 1.999, q = Math.floor(f); ctx.strokeStyle = rgba(cs[q].map((v, i) => Math.round(lerp(v, cs[q + 1][i], f - q))), al * Math.min(1, (j + 1) / 5)); ctx.lineWidth = w * (1.15 - j / N * 0.4) * R;
      ctx.beginPath(); ctx.moveTo(...at(a0, lerp(r0, r1, j / N))); ctx.lineTo(...at(a0, lerp(r0, r1, (j + 0.5) / N))); ctx.lineTo(...at(a0, lerp(r0, r1, (j + 1) / N))); ctx.stroke();
    } };
    const cap = ctx.lineCap; ctx.lineCap = 'butt';
    for (const a0 of [0, PI]) { arm(a0 + 1.57, 3.8, 1.75, gap, 0.35, 0.34); arm(a0, 4.1, 1.7, heat, 0.18, 0.75); arm(a0, 4.1, 1.7, heat, 0.6, 0.36); }
    ctx.lineCap = cap;
  },
  drawUnder(ctx) {
    const tilt = 0.86; this.shade(cam.zoom);
    for (const w of this.waves) { // the wave front
      ctx.globalCompositeOperation = 'lighter';
      const k = clamp(0.25 + w.s, 0.25, 1);
      for (const [d, a, lw] of [[0, 0.75, 4], [-w.w, 0.25, 2], [w.w, 0.25, 2]]) { ctx.strokeStyle = rgba(COL.ice, a * k); ctx.lineWidth = lw * (0.5 + 0.5 * k); ring(ctx, ix(w.x), iy(w.y), Math.max(1, w.r + d)); ctx.stroke(); }
      ctx.globalCompositeOperation = 'source-over';
    }
    for (const p of this.pairs) { const f = p.f; for (let k = 0; k < 3; k++) Tele.ring(ctx, ix(p.cx), iy(p.cy), ((Game.rt * 300 + k * 120) % 360) + 40, COL.ice, (0.3 + 0.4 * f) * clamp(p.on, 0, 1), [6, 10]); }
    for (const h of this.list) {
      const x = ix(h.x), y = iy(h.y), R = h.L.rh, hot = h.M < 3;
      if (h.arrive > 0) { const f = 1 - h.arrive / 1.6; Tele.ring(ctx, x, y, 260 * (1 - f) + R, COL.orange, 0.3 + 0.5 * f); arenaTxt(ctx, 'SOMETHING HEAVY', x, y - 40, y, fontHud(11, 700), 'rgba(255,170,90,.8)', 2); continue; }
      const k = h.born * (1 - h.fade), s = R / 30;
      if (h.jet) for (const sd of [0, PI]) Tele.beam(ctx, x, y, h.jetA + sd, 1800, h.L.jetW, [170, 210, 255], h.jet, Game.rt);
      halo(ctx, hot ? PI_.ice : PI_.violet, x, y, 150 * s, (hot ? 0.6 : 0.3) * k);
      if (hot) halo(ctx, PI_.white, x, y, 70 * s, clamp(0.9 / h.M, 0.2, 1) * k); // Hawking glow: hotter as it shrinks
      if (h.shaded) { dot(ctx, x, y, R * 0.45 * k, '#000'); continue; } // the shadow, the disc and the bent light are done in the shader (FS_COMP)
      // without the shader, or with space bending off: the same hole, drawn flat
      ctx.save(); ctx.translate(x, y); const e = Math.hypot(h.wobX, h.wobY); if (e > 0.002) { const a = Math.atan2(h.wobY, h.wobX) / 2; ctx.rotate(a); ctx.scale(1 + e, 1 - e); ctx.rotate(-a); } ctx.rotate(this.roll(h));
      ctx.scale(1, tilt); ctx.globalCompositeOperation = 'lighter';
      this.arms(ctx, R * k, hot, Game.rt * 0.6 * Math.sqrt(30 / R));
      for (const d of h.disk) { ctx.globalAlpha = Math.min(1, d.t * 3) * (1 - d.t / d.life) * k; ctx.drawImage(glowSprite(d.c, 32), Math.cos(d.a) * d.r - 5, Math.sin(d.a) * d.r - 5, 10, 10); }
      ctx.globalAlpha = 1; ctx.scale(1, 1 / tilt);
      ctx.globalCompositeOperation = 'source-over'; dot(ctx, 0, 0, R * 1.3 * k, '#000'); ctx.globalCompositeOperation = 'lighter';
      ctx.strokeStyle = 'rgba(200,190,255,.95)'; ctx.lineWidth = 1.8; ring(ctx, 0, 0, R * 1.38 * k); ctx.stroke();
      ctx.restore(); ctx.globalCompositeOperation = 'source-over';
    }
  },
  // the mass under each hole, on the HUD so the lensing never bends it
  labels(c) {
    const P = Player, run = CFG.player.speed * Mods.speed * Anom.mul('grip');
    for (const p of this.pairs) if (p.here) { const [x, y] = worldToCss(ix(p.cx), iy(p.cy)); if (x > -200 && y > -200 && x < R.cssW + 200 && y < R.cssH + 200) txt(c, 'MERGER IN ~' + p.left.toFixed(1), holdIn(x, 70, R.cssW, x), holdIn(y - Math.max(150, p.d / 2 + Math.max(p.a.L.rh, p.b.L.rh) * 4.4) * cam.zoom / R.rs, 10, R.cssH, y), fontHud(13, 700), '#cfe9ff', 'center', 2); }
    for (const h of this.list) {
      const k = h.born * (1 - h.fade); if (h.arrive > 0 || k < 0.4) continue;
      const [x, y] = worldToCss(ix(h.x), iy(h.y)), dy = h.L.rh * 4.6 * cam.zoom / R.rs + 16;
      if (x < -60 || x > R.cssW + 60 || y < -60 || y > R.cssH + 60) continue;
      c.globalAlpha = 0.7 * k; txt(c, fmtMass(h.M) + ' M☉', x, y + dy, fontHud(10, 600), h.M < 3 ? '#cfe9ff' : '#ffd9a8', 'center', 1); c.globalAlpha = 1;
      // as many cats as you are now can't outrun the hole inside this circle. It shows as you get near, and turns red once it holds you
      const r = P.dead ? 0 : this.reach(h, P.n, run), d = r && Math.hypot(wdx(h.x - P.x), wdy(h.y - P.y)), near = r && clamp(2 - d / (r + 160), 0, 1) * k;
      if (near <= 0) continue;
      const held = d < r; c.strokeStyle = held ? `rgba(255,80,110,${0.9 * k})` : `rgba(255,190,110,${0.5 * near})`; c.lineWidth = held ? 2 : 1.4; c.setLineDash([5, 7]); ring(c, x, y, r * cam.zoom / R.rs); c.stroke(); c.setLineDash([]);
    }
  },
  // how the disc lies: jets leave along its axis, so it is square to them; a hole too light for jets just leans a little
  roll: h => h.L.jets ? h.jetA + PI / 2 : h.lean,
  // which holes the shader draws this frame: the heaviest ones in view, as [x, y, shadow radius] on the picture and [roll, speed, blue or not, light]
  shade(z) {
    const on = R.post && !R.post.lost && Mass.shows('holes'), L = [];
    for (const h of this.list) { h.shaded = false; if (on && h.arrive <= 0 && h.born > 0) { const [sx, sy] = worldToScene(ix(h.x), iy(h.y)), r = h.L.rh * this.SHADOW * z * h.born * (1 - h.fade), pad = r * 16; if (r > 0.5 && sx > -pad && sy > -pad && sx < R.sw + pad && sy < R.sh + pad) L.push([h, sx, sy, r]); } }
    L.sort((a, b) => b[3] - a[3]); L.length = Math.min(L.length, HOLES); for (const l of L) l[0].shaded = true;
    return L;
  },
  post(P) { const c = Math.cos(2 * cam.rot), s = Math.sin(2 * cam.rot); P.holes = this.shade(cam.zoom).map(([h, x, y, r]) => ({ x, y, r, roll: this.roll(h) + cam.rot, spin: 2 * Math.sqrt(30 / h.L.rh), hot: h.M < 3 ? 1 : 0, light: 1 - 0.25 * Calm.k, wx: h.wobX * c - h.wobY * s, wy: h.wobX * s + h.wobY * c })); },
};
