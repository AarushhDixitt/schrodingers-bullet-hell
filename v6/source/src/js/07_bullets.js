// ---------- fields: everything that pushes, bends, slows or swallows things ----------
// Laws of physics, black holes, dark matter, magnetars, the Higgs field and boss fields all plug in here,
// and act on cats, enemies and both kinds of bullet through the same few optional methods:
//   acc(s, x, y, k, o, w) add an acceleration into o (gravity multiplies its pull by the weight w, see Mass)
//   rot(s, x, y, k)       turn the velocity (rad/s)
//   bend(s, x, y, o)      pull on an enemy bullet that turns it but never changes its speed
//   slow(s, x, y, k, e)   time multiplier (0 freezes)
//   sink(s, x, y, k)      what swallows the thing, if anything does
//   heft(s, x, y)         weight multiplier
//   fly(s, x, y, k, v, w, dt)  for bullets: a pull that depends on how they fly. Changes the velocity v, gives how fast time runs there
//   drag(s, x, y, o)      space itself moves: that many units a second into o, whatever the thing does
const K_CAT = 0, K_EN = 1, K_PB = 2, K_EB = 3, K_PICK = 4;
const FIELD_KINDS = ['acc', 'rot', 'bend', 'slow', 'sink', 'heft', 'fly', 'drag'];
const Fields = {
  acc: [], rot: [], bend: [], slow: [], sink: [], heft: [], fly: [], drag: [], o: [0, 0], v: [0, 0],
  begin() {
    for (const k of FIELD_KINDS) this[k].length = 0;
    for (const id in Anom.on) this.add(LAWS[id], Anom.on[id]);
    for (const e of Game.enemies) if (!e.dead && !e.spawning && e.def.field) this.add(e.def.field, e, e.boss);
    if (Holes.list.length || Gravity.any()) this.add(Holes, Holes); // a hole that is gone still pulls where the news hasn't arrived
    for (const v of Events.list) if (v.def.field) this.add(v.def.field, v);
    if (Mods.nonlocal && !Player.dead) this.add(NONLOCAL, Player);
  },
  add(d, s, boss) { for (const k of FIELD_KINDS) if (d[k]) this[k].push(d, s, boss); },
  // w is the thing's weight. Neutral bullets (photons) ignore boss fields, and light has no mass for the Higgs field to add to
  accel(x, y, k, w = 1, neutral) {
    const o = this.o, A = this.acc, F = this.heft; o[0] = o[1] = 0;
    if (!neutral && k !== K_PB) for (let i = 0; i < F.length; i += 3) w *= F[i].heft(F[i + 1], x, y);
    for (let i = 0; i < A.length; i += 3) if (!(neutral && A[i + 2])) A[i].acc(A[i + 1], x, y, k, o, w);
    return o;
  },
  spin(x, y, k, neutral) { let w = 0; const A = this.rot; for (let i = 0; i < A.length; i += 3) if (!(neutral && A[i + 2])) w += A[i].rot(A[i + 1], x, y, k); return w; },
  // how fast an enemy bullet at (x, y) with velocity (vx, vy) turns (rad/s)
  turn(x, y, vx, vy) { const o = this.o, A = this.bend; o[0] = o[1] = 0; for (let i = 0; i < A.length; i += 3) A[i].bend(A[i + 1], x, y, o); return (vx * o[1] - vy * o[0]) / (vx * vx + vy * vy || 1); },
  time(x, y, k, e) { let m = 1; const A = this.slow; for (let i = 0; i < A.length; i += 3) m *= A[i].slow(A[i + 1], x, y, k, e); return m; },
  swallow(x, y, k) { const A = this.sink; for (let i = 0; i < A.length; i += 3) { const by = A[i].sink(A[i + 1], x, y, k); if (by) return by; } return null; },
  // a bullet with velocity (vx, vy): its new velocity is in v, the answer is how fast its clock runs
  flown(x, y, k, vx, vy, w, dt, neutral) {
    const v = this.v, F = this.heft, A = this.fly; v[0] = vx; v[1] = vy; let m = 1;
    if (!neutral && k !== K_PB) for (let i = 0; i < F.length; i += 3) w *= F[i].heft(F[i + 1], x, y);
    for (let i = 0; i < A.length; i += 3) m *= A[i].fly(A[i + 1], x, y, k, v, w, dt);
    return m;
  },
  dragged(x, y) { const o = this.o, A = this.drag; o[0] = o[1] = 0; for (let i = 0; i < A.length; i += 3) A[i].drag(A[i + 1], x, y, o); return o; },
  // a plain moving body (enemy, cat, pick-up): velocity in place, returns the time multiplier
  push(b, k, dt) {
    if (this.acc.length) { const o = this.accel(b.x, b.y, k); b.vx += o[0] * dt; b.vy += o[1] * dt; }
    if (this.rot.length) { const w = this.spin(b.x, b.y, k) * dt; if (w) rotV(b, w); }
    return this.slow.length ? this.time(b.x, b.y, k, b) : 1;
  },
};
// Pilot-Wave's nonlocal potential: enemy bullets near the cats are slowed
const NONLOCAL = { slow: (P, x, y, k) => k === K_EB && wdx(x - P.x) ** 2 + wdy(y - P.y) ** 2 < 140 * 140 ? 0.7 : 1 };
function rotV(b, w) { const c = Math.cos(w), s = Math.sin(w), vx = b.vx; b.vx = vx * c - b.vy * s; b.vy = vx * s + b.vy * c; }
// a simple inverse-square pull toward (cx, cy) with softening, added into o
function pullTo(o, x, y, cx, cy, GM, soft, rmax) {
  const dx = wdx(cx - x), dy = wdy(cy - y), r2 = dx * dx + dy * dy;
  if (rmax && r2 > rmax * rmax) return;
  const r = Math.sqrt(r2) || 1, a = GM / (r2 + soft);
  o[0] += dx / r * a; o[1] += dy / r * a;
}

// ---------- bullets: two struct-of-arrays pools (see Pool) ----------
// your photons. flag: 1 ghost, 2 pierce, 4 ricochet, 8 came through a slit
const PB = Pool(3000, 'x y vx vy life dmg col:u flag:u last:i kind:u age w');
// enemy bullets. flag: 1 grazed, 2 superposed, 4 marked, 8 mine, 32 spring, 64 neutral, 128 molecule
const EB = Pool(4000, 'x y vx vy r life col:u kind:u acc turn flag:u delay max min age gx gy cx cy k bn:u q:s dop warp'); // warp: seconds it stays harmless after coming out of a wormhole

const Bullets = {
  clear() { PB.n = EB.n = 0; },
  firePlayer(x, y, vx, vy, dmg, ci, ghost) {
    if (PB.n >= PB.max) return;
    const i = PB.n++;
    PB.x[i] = x; PB.y[i] = y; PB.vx[i] = vx; PB.vy[i] = vy; PB.age[i] = 0; PB.w[i] = 0; PB.last[i] = 0;
    PB.life[i] = CFG.player.bulletLife * Anom.mul('bulletLife'); PB.dmg[i] = dmg * (ghost ? 0.6 : 1); PB.col[i] = ci;
    PB.flag[i] = (ghost ? 1 : 0) | (Player.pierce > 0 || (Mods.pierce && Math.random() < Mods.pierce) ? 2 : 0) | (Mods.ricochet ? 4 : 0);
    PB.kind[i] = Anom.active('duality') ? 1 : 0;
  },
  ringPlayer(x, y, n, ci) { for (let k = 0; k < n; k++) { const a = k / n * TAU, sp = CFG.player.bulletSpeed * 0.7; this.firePlayer(x, y, Math.cos(a) * sp, Math.sin(a) * sp, CFG.player.bulletDmg * Mods.dmg * 0.8, ci); } },
  // o: {r, col, kind, acc, turn, life, delay, max, min, gx, gy, spring:{x,y,k}, bounce, q, neutral, mol, mine}
  fire(x, y, vx, vy, o = {}) {
    if (EB.n >= EB.max) return -1;
    const i = EB.n++, sm = Game.bulletSpeedMul;
    EB.x[i] = x; EB.y[i] = y; EB.vx[i] = vx * sm; EB.vy[i] = vy * sm;
    EB.r[i] = o.r || 7; EB.life[i] = o.life || 9; EB.col[i] = o.col ?? PI_.red; EB.kind[i] = o.kind || 0;
    EB.acc[i] = (o.acc || 0) * sm; EB.turn[i] = o.turn || 0; EB.delay[i] = o.delay || 0;
    EB.max[i] = (o.max || 1e9) * sm; EB.min[i] = (o.min || 0) * sm; EB.age[i] = 0;
    EB.gx[i] = o.gx || 0; EB.gy[i] = o.gy || 0; EB.bn[i] = o.bounce || 0; EB.q[i] = o.q || 0; EB.dop[i] = 0; EB.warp[i] = 0;
    EB.flag[i] = (o.spring ? 32 : 0) | (o.neutral ? 64 : 0) | (o.mol ? 128 : 0) | (o.mine ? 8 : 0) | (o.pop ? 16 : 0);
    if (o.spring) { EB.cx[i] = o.spring.x; EB.cy[i] = o.spring.y; EB.k[i] = o.spring.k; }
    Anom.each('onFire', EB, i);
    return i;
  },
  ring(x, y, n, speed, o, a0 = 0) { for (let k = 0; k < n; k++) { const a = a0 + (k / n) * TAU; this.fire(x, y, Math.cos(a) * speed, Math.sin(a) * speed, o); } },
  fan(x, y, angle, n, spread, speed, o) { for (let k = 0; k < n; k++) { const a = n === 1 ? angle : angle - spread / 2 + (k / (n - 1)) * spread; this.fire(x, y, Math.cos(a) * speed, Math.sin(a) * speed, o); } },
  aimAt(x, y, tx, ty, speed, o, n = 1, spread = 0) { this.fan(x, y, Math.atan2(wdy(ty - y), wdx(tx - x)), n, spread, speed, o); },
  // biggest live bullet (the die's orb)
  biggest(minR) { let best = -1, br = minR; for (let i = 0; i < EB.n; i++) if (EB.r[i] > br) { br = EB.r[i]; best = i; } return best; },

  // one motion routine for both pools
  move(P, dt) {
    const en = P === EB, k = en ? K_EB : K_PB, wrap = World.wrap, Wl = Game.wall, bx = Game.box;
    const x0 = bx ? bx.x0 : 0, y0 = bx ? bx.y0 : 0, x1 = bx ? bx.x1 : W, y1 = bx ? bx.y1 : H, edge = en ? 60 : 20;
    const fa = Fields.acc.length, fr = Fields.rot.length, fb = en && Fields.bend.length, fs = Fields.slow.length, fk = Fields.sink.length, ff = Fields.fly.length, fd = Fields.drag.length, hooks = Anom.hooks.bullet;
    let i = 0;
    while (i < P.n) {
      if (en && P.delay[i] > 0) { P.delay[i] -= dt; i++; continue; }
      P.age[i] += dt;
      if ((P.life[i] -= dt) <= 0) { this.expire(P, i); continue; }
      let ox = P.x[i], oy = P.y[i]; if (en && P.warp[i] > 0) P.warp[i] -= dt;
      const fl = en ? P.flag[i] : 0, neutral = !!(fl & 64);
      let m = fs ? Fields.time(ox, oy, k) : 1;
      let vx = P.vx[i], vy = P.vy[i];
      if (m > 0) {
        if (en) {
          if (fl & 8) { // homing mine: steer toward ⟨x⟩
            const cur = Math.atan2(vy, vx), na = cur + clamp(angDiff(cur, Math.atan2(wdy(Game.ty - oy), wdx(Game.tx - ox))), -1.6 * dt, 1.6 * dt), sp = Math.hypot(vx, vy);
            vx = Math.cos(na) * sp; vy = Math.sin(na) * sp;
          }
          if (fl & 32) { vx -= P.k[i] * (ox - P.cx[i]) * dt; vy -= P.k[i] * (oy - P.cy[i]) * dt; }
          if (P.turn[i]) { const a = P.turn[i] * dt, c = Math.cos(a), s = Math.sin(a), nx = vx * c - vy * s; vy = vx * s + vy * c; vx = nx; }
          if (P.acc[i]) { const sp = Math.hypot(vx, vy) || 1, ns = clamp(sp + P.acc[i] * dt, P.min[i], P.max[i]); vx *= ns / sp; vy *= ns / sp; }
          vx += P.gx[i] * dt; vy += P.gy[i] * dt;
        } else if (Mods.homing && P.age[i] > 0.04) [vx, vy] = this.home(ox, oy, vx, vy, dt);
        if (ff) { m *= Fields.flown(ox, oy, k, vx, vy, en ? Mass.bullet(P.r[i]) : 1, dt * m, neutral); vx = Fields.v[0]; vy = Fields.v[1]; }
        if (fa) { const o = Fields.accel(ox, oy, k, en ? Mass.bullet(P.r[i]) : 1, neutral); vx += o[0] * dt; vy += o[1] * dt; }
        if (fr || fb) { const a = ((fr && Fields.spin(ox, oy, k, neutral)) + (fb && Fields.turn(ox, oy, vx, vy))) * dt; if (a) { const c = Math.cos(a), s = Math.sin(a), nx = vx * c - vy * s; vy = vx * s + vy * c; vx = nx; } }
        P.vx[i] = vx; P.vy[i] = vy;
        for (let h = 0; h < hooks.length; h += 2) hooks[h].bullet(hooks[h + 1], P, i, dt, k);
        vx = P.vx[i]; vy = P.vy[i]; ox = P.x[i]; oy = P.y[i]; // a wormhole moves it
      }
      let x = ox + vx * dt * m, y = oy + vy * dt * m; if (fd && m > 0) { const o = Fields.dragged(x, y); x += o[0] * dt; y += o[1] * dt; } // where space itself moves
      if (fk && Fields.swallow(x, y, k)) { P.kill(i); continue; }
      if (Wl && !wrap && ((ox - Wl.x) * (x - Wl.x) <= 0 || Math.abs(x - Wl.x) < Wl.hw) && !(Wl.open && y > Wl.d0 && y < Wl.d1)) { // Maxwell's membrane
        if (!en) { FX.sparks(Wl.x, y, 2, 140, P.col[i], ox < Wl.x ? PI : 0, 1.4, 0.2); P.kill(i); continue; }
        const side = ox < Wl.x ? -1 : 1; x = Wl.x + side * (Wl.hw + 1); P.vx[i] = Math.abs(P.vx[i]) * side;
      }
      if (wrap) { x = wrapX(x); y = wrapY(y); }
      else if (x < x0 || x > x1 || y < y0 || y > y1) {
        if (en ? P.bn[i] > 0 : P.flag[i] & 4) { // bounce / ricochet
          if (x < x0) { x = 2 * x0 - x; P.vx[i] = Math.abs(P.vx[i]); } else if (x > x1) { x = 2 * x1 - x; P.vx[i] = -Math.abs(P.vx[i]); }
          if (y < y0) { y = 2 * y0 - y; P.vy[i] = Math.abs(P.vy[i]); } else if (y > y1) { y = 2 * y1 - y; P.vy[i] = -Math.abs(P.vy[i]); }
          if (en) P.bn[i]--; else { P.flag[i] &= ~4; P.life[i] = Math.max(P.life[i], 0.45); }
        } else if (x < x0 - edge || x > x1 + edge || y < y0 - edge || y > y1 + edge) {
          if (!en) FX.spawn(clamp(x, x0, x1), clamp(y, y0, y1), 0, 0, 0.15, 4, P.col[i]);
          P.kill(i); continue;
        }
      }
      P.x[i] = x; P.y[i] = y;
      if (!en && P.kind[i] === 1) P.w[i] = Math.min(46, P.w[i] + dt * 120);
      i++;
    }
  },
  expire(P, i) {
    const x = P.x[i], y = P.y[i], c = P.col[i], en = P === EB, mine = en && P.flag[i] & 8, pop = en && P.flag[i] & 16, r = en ? P.r[i] : 0;
    P.kill(i);
    if (!en) return;
    if (mine) { this.ring(x, y, 9, 170, { col: c === PI_.gold ? PI_.gold : PI_.orange, r: 6.5 }, Math.random() * TAU); FX.ring(x, y, 6, 70, 0.3, PI_.orange, 3); }
    else if (pop) { this.ring(x, y, 6, 160, { col: c, r: 6 }, Math.random() * TAU); FX.ring(x, y, 6, 60, 0.3, c, 3); }
    else FX.spawn(x, y, 0, 0, 0.25, r * 0.9, c);
  },
  // guided photons: turn toward the nearest enemy in range
  home(x, y, vx, vy, dt) {
    const best = Game.nearestEnemy(x, y, 320); if (!best) return [vx, vy];
    const e = Game.nearE, lead = Mods.lead && e && !e.boss ? Math.hypot(wdx(best.x - x), wdy(best.y - y)) / (Math.hypot(vx, vy) || 1) : 0; // the guiding equation: aim where it is going
    const tx = best.x + (e.vx || 0) * lead, ty = best.y + (e.vy || 0) * lead;
    const cur = Math.atan2(vy, vx), lim = 3.4 * Mods.homing * dt, t = clamp(angDiff(cur, Math.atan2(wdy(ty - y), wdx(tx - x))), -lim, lim), c = Math.cos(t), s = Math.sin(t);
    return [vx * c - vy * s, vx * s + vy * c];
  },
  // kill enemy bullets inside a circle; returns how many
  clearNear(x, y, r, fx = 0.5) {
    let n = 0;
    for (let i = EB.n - 1; i >= 0; i--) {
      const dx = wdx(EB.x[i] - x), dy = wdy(EB.y[i] - y);
      if (dx * dx + dy * dy < r * r) { if (Math.random() < fx) FX.spawn(EB.x[i], EB.y[i], dx * 1.5 * fx, dy * 1.5 * fx - 40, 0.45, 4, EB.col[i]); EB.kill(i); n++; }
    }
    return n;
  },

  drawPlayer(ctx, vr, planck) {
    if (!PB.n) return;
    ctx.globalCompositeOperation = 'lighter'; ctx.lineCap = planck ? 'butt' : 'round';
    ctx.lineWidth = 3;
    for (let i = 0; i < PB.n; i++) { // wave arcs (duality)
      if (PB.kind[i] !== 1) continue;
      const x = ix(PB.x[i]), y = iy(PB.y[i]), a = Math.atan2(PB.vy[i], PB.vx[i]), w = 6 + PB.w[i];
      ctx.strokeStyle = PAL_CSS[PB.col[i]]; ctx.globalAlpha = 0.85 * Math.min(1, PB.life[i] * 4) * clamp(Settings.shots ?? 0.55, 0.15, 1);
      ctx.beginPath(); ctx.arc(x - Math.cos(a) * w, y - Math.sin(a) * w, w, a - 0.75, a + 0.75); ctx.stroke();
    }
    // the rest one colour at a time, so each colour is one path (the trail style is a cosmetic: TRAILS in 01c_cabinet)
    const style = planck ? 'pixel' : (Save.d && Save.d.cos.trail) || 'bolt', T = TRAILS[style] || TRAILS.bolt, seen = new Uint8Array(PAL.length), sa = clamp(Settings.shots ?? 0.55, 0.15, 1);
    for (let i = 0; i < PB.n; i++) if (PB.kind[i] === 0) seen[PB.col[i]] = 1;
    if (T.over) ctx.globalCompositeOperation = 'source-over';
    for (let c = 0; c < seen.length; c++) if (seen[c]) drawTrail(ctx, T, c, sa, f => {
      for (let i = 0; i < PB.n; i++) {
        if (PB.col[i] !== c || PB.kind[i] !== 0) continue;
        const x = ix(PB.x[i]), y = iy(PB.y[i]);
        if (x < vr.x0 || x > vr.x1 || y < vr.y0 || y > vr.y1) continue;
        const v = Math.hypot(PB.vx[i], PB.vy[i]) || 1;
        f(x, y, PB.vx[i] / v, PB.vy[i] / v, v * Math.min(0.05, PB.age[i]) * (PB.flag[i] & 1 ? 0.6 : 1), PB.age[i], v * 3 | 0);
      }
    });
    ctx.globalAlpha = 1; ctx.globalCompositeOperation = 'source-over';
  },
  drawEnemy(ctx, vr, planck) {
    if (!EB.n) return;
    const m = ctx.getTransform(), t = Game.rt;
    for (let i = 0; i < EB.n; i++) {
      const x = ix(EB.x[i]), y = iy(EB.y[i]);
      if (x < vr.x0 - 30 || x > vr.x1 + 30 || y < vr.y0 - 30 || y > vr.y1 + 30) continue;
      const r = EB.r[i], kind = EB.kind[i];
      let s = r / EB_RING, alpha = 1;
      if (EB.delay[i] > 0) alpha = 0.35 + 0.3 * Math.sin(t * 30);
      if (EB.warp[i] > 0) alpha = 0.3; // just out of a wormhole: harmless
      if (EB.flag[i] & 2) alpha *= 0.55; // superposed bullet
      if (EB.life[i] < 0.3) alpha *= EB.life[i] / 0.3;
      ctx.globalAlpha = alpha;
      if (planck) {
        ctx.fillStyle = PAL_CSS[EB.col[i]]; ctx.fillRect(x - r * 1.2, y - r * 1.2, r * 2.4, r * 2.4);
        ctx.fillStyle = '#fff'; ctx.fillRect(x - r * 0.6, y - r * 0.6, r * 1.2, r * 1.2);
        continue;
      }
      const spr = bulletSprite(EB.col[i], kind);
      if (kind === 1 || kind === 3) {
        ctx.setTransform(m); ctx.translate(x, y); ctx.rotate(kind === 1 ? Math.atan2(EB.vy[i], EB.vx[i]) : t * 4 + i);
        ctx.drawImage(spr, -s / 2, -s / 2, s, s);
      } else {
        if (kind === 2) s *= 1 + 0.06 * Math.sin(t * 14 + i);
        ctx.drawImage(spr, x - s / 2, y - s / 2, s, s);
      }
    }
    ctx.setTransform(m); ctx.globalAlpha = 1;
  },
};
