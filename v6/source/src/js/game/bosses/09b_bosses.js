// ---------- bosses II: thermodynamics, interference, gravitation ----------

// ===== Maxwell's Demon: a membrane splits the arena; the demon works the door and heats your side =====
const MEMORY = 64, LIGHTS = 16; // bits, and the lights around it that show them
BOSS_DEFS.maxwell = {
  name: 'Maxwell’s Demon', sub: 'Sorts fast molecules from slow ones, and never pays for the information.', hp: 2700, r: 46, mass: Mass.of('maxwell'), col: 'red', score: 80000,
  short: 'Shoot its molecules to fill its memory. When it stops to erase, that is your window.',
  how: 'A membrane splits the arena. The demon rides it, firing fast (red) molecules into your chamber and slow (blue) ones into the other. Molecules bounce off every wall. The door opens every few seconds: slip through to the cooler side. It can slide the wall into your chamber to squeeze it. It is armoured while it works. Every molecule it sorts fills a bit of its memory, and every molecule you shoot down is a bit it has to record too. When the memory is full it must stop for four seconds to erase it (Landauer’s principle), and that is when it is weak.',
  init(b) { Object.assign(b, { wx: W / 2, x: W / 2, y: 420, doorH: 220, open: 0, doorWant: false, doorT: 3.2, bits: 0, lit: [], tape: '', erase: 0, T: [300, 300], tT: 0, pside: 0, wxT: W / 2, dy: 640 }); },
  pool: [['effuse', 'blackbody', 'piston', 'shutter'], ['effuse', 'blackbody', 'piston', 'shutter', 'convect']],
  side: () => (Player.x >= Game.wall.x ? 1 : -1),
  fy: b => clamp(b.y + rand(-220, 220), 30, H - 30),
  atk: {
    effuse: { dur: 3.4, every: 0.11, line: 'Fast ones to your side.', fire(b) { const D = BOSS_DEFS.maxwell, s = D.side(); D.molecule(b, s, true, D.fy(b)); if (Math.random() < 0.3) D.molecule(b, -s, false, D.fy(b)); } },
    blackbody: {
      dur: 3.2, every: 0.85, line: 'Thermal radiation.',
      fire(b) { for (let k = 0; k < 22; k++) { const a = k / 22 * TAU + b.t, s = rand(120, 270); Bullets.fire(b.x + Math.cos(a) * 44, b.y + Math.sin(a) * 44, Math.cos(a) * s, Math.sin(a) * s, { col: s > 240 ? PI_.white : s > 200 ? PI_.orange : PI_.red, r: 6.5, bounce: 1, life: 7 }); } BOSS_DEFS.maxwell.count(b, 4); Audio2.sfx('bossShot'); },
    },
    piston: { dur: 5.5, every: 0.2, line: 'Adiabatic compression.', tick(b) { b.wxT = b.at < 3.8 ? W / 2 + BOSS_DEFS.maxwell.side() * (b.phase >= 3 ? 400 : 330) : W / 2; }, fire(b) { const D = BOSS_DEFS.maxwell; D.molecule(b, D.side(), true, D.fy(b), 0.85); }, end(b) { b.wxT = W / 2; } },
    shutter: {
      dur: 3.4, every: 0.12, line: 'Open. Shut. Open.',
      fire(b) {
        if (b.open <= 0.6) { b.fire = 0; return; }
        const s = BOSS_DEFS.maxwell.side(), a = (s > 0 ? 0 : PI) + rand(-0.7, 0.7), v = rand(250, 310);
        Bullets.fire(b.wx + s * 14, rand(Game.wall.d0 + 10, Game.wall.d1 - 10), Math.cos(a) * v, Math.sin(a) * v, { col: PI_.red, r: 6, bounce: 3, life: 7, mol: true }); BOSS_DEFS.maxwell.count(b);
      },
    },
    convect: {
      dur: 4.2, every: 0.22, line: 'Convection currents.',
      fire(b) { const cx = b.wx + BOSS_DEFS.maxwell.side() * 380, cy = H / 2 + Math.sin(b.at * 1.3) * 300; for (let k = 0; k < 4; k++) { const a = b.at * 3 + k * PI / 2; Bullets.fire(cx + Math.cos(a) * 60, cy + Math.sin(a) * 60, -Math.sin(a) * 210, Math.cos(a) * 210, { col: PI_.orange, r: 6, turn: 1.3, bounce: 3, life: 6.5, mol: true }); } BOSS_DEFS.maxwell.count(b, 2); },
    },
  },
  syncWall(b) {
    const Wl = Game.wall; if (!Wl) return;
    b.dy = clamp(b.y < H / 2 ? b.y + 200 : b.y - 200, b.doorH / 2 + 30, H - b.doorH / 2 - 30);
    Object.assign(Wl, { x: b.wx, open: b.open > 0.55, d0: b.dy - b.doorH / 2 * b.open, d1: b.dy + b.doorH / 2 * b.open });
  },
  molecule(b, side, hot, y, spMul = 1) {
    const a = (side > 0 ? 0 : PI) + rand(-1.05, 1.05), sp = (hot ? rand(235, 295) : rand(100, 135)) * spMul * (b.phase >= 3 ? 1.12 : 1);
    Bullets.fire(b.wx + side * 16, y, Math.cos(a) * sp, Math.sin(a) * sp, { col: hot ? PI_.red : PI_.ice, r: hot ? 6 : 7, bounce: 4, life: hot ? 7.5 : 9, mol: true });
    this.count(b, 1, hot ? PI_.red : PI_.ice); b.tape = (b.tape + (hot ? '1' : '0')).slice(-40);
  },
  // bits it has to remember. Every fourth one lights the next of the lights around it, in that bit's colour
  count(b, n = 1, col = PI_.red) { const per = MEMORY / LIGHTS; for (; n > 0; n--) { if (b.bits % per === 0 && b.bits < MEMORY) b.lit[b.bits / per] = col; b.bits++; } },
  // its memory, from its left ear around to the right one. Forgetting puts the lights out again, the last one first
  lights(b, ctx) {
    const weak = b.erase > 0, full = weak ? b.erase / 4 * LIGHTS : b.bits * LIGHTS / MEMORY, nearly = !weak && full >= LIGHTS * 0.75;
    for (let k = 0; k < LIGHTS; k++) {
      const a = (150 + 240 * k / (LIGHTS - 1)) * PI / 180, x = b.x + Math.cos(a) * 96, y = b.y + Math.sin(a) * 96, on = clamp(full - k, 0, 1), col = weak ? PI_.cyan : b.lit[k] ?? PI_.red;
      dot(ctx, x, y, 5.5, '#12091a'); ctx.strokeStyle = 'rgba(236,231,255,.35)'; ctx.lineWidth = 1.2; ctx.stroke();
      if (on > 0) { halo(ctx, col, x, y, 15, on * (nearly ? 0.55 + 0.35 * Math.sin(b.t * 9) : 0.5)); dot(ctx, x, y, 1.5 + 2.7 * on, PAL_CSS[col]); }
    }
  },
  move(b, dt) {
    if (!Game.wall) Game.wall = { x: b.wx, hw: 8, open: false, d0: 0, d1: 0 };
    b.lookA = Math.atan2(Game.ty - b.y, Game.tx - b.x);
    if ((b.tT -= dt) <= 0) { // temperatures of the two chambers (for the HUD and the tint)
      b.tT = 0.35; const s2 = [0, 0], n = [0, 0];
      for (let i = 0; i < EB.n; i++) if (EB.flag[i] & 128) { const k = EB.x[i] < b.wx ? 0 : 1; s2[k] += EB.vx[i] ** 2 + EB.vy[i] ** 2; n[k]++; }
      for (const k of [0, 1]) b.T[k] += ((n[k] ? 40 + s2[k] / n[k] * 0.0042 : 40) - b.T[k]) * 0.5;
    }
    this.absorb(b);
    if (b.erase > 0) { // Landauer: forgetting costs energy, so it cannot fight while it pays
      b.erase -= dt; b.open += (1 - b.open) * damp(6, dt); this.syncWall(b);
      if (b.erase <= 0) { b.bits = 0; b.tape = ''; Game.bossLine(b, 'Memory clear. Back to work.'); }
      return false;
    }
    b.y += (clamp(Player.y + (b.phase >= 2 ? Math.sin(b.t * 0.9) * 170 : 0), 160, H - 215) - b.y) * damp(b.phase >= 3 ? 1.5 : 1, dt); // ride the wall, following the cat
    if ((b.doorT -= dt) <= 0) { b.doorWant = !b.doorWant; b.doorT = b.doorWant ? 2.6 : rand(3.4, 4.8); if (b.doorWant) Audio2.sfx('door'); }
    b.open += ((b.doorWant || b.atk === 'shutter' && Math.sin(b.at * 8) > 0 ? 1 : 0) - b.open) * damp(9, dt);
    const ox = b.wx; b.wx += (b.wxT - b.wx) * damp(1.6, dt); b.x = b.wx;
    const dx = b.wx - ox;
    if (Math.abs(dx) > 0.01) for (let i = 0; i < EB.n; i++) { // a moving piston shoves molecules ahead of it, and they come off faster
      const x = EB.x[i];
      if ((dx > 0 && x > ox - 10 && x < b.wx + 9) || (dx < 0 && x < ox + 10 && x > b.wx - 9)) { EB.x[i] = b.wx + Math.sign(dx) * 10; EB.vx[i] = Math.sign(dx) * Math.abs(EB.vx[i]) + dx / dt * 1.6; }
    }
    this.syncWall(b);
    if (b.bits >= MEMORY) {
      Object.assign(b, { erase: 4, atk: null, wxT: W / 2 });
      Game.banner('ERASING MEMORY', `Forgetting ${MEMORY} bits costs ${MEMORY} kT ln 2. It cannot fight or defend itself while it pays.`, 2); Audio2.sfx('window');
      FX.text(b.x, b.y - 80, 'kT ln 2', PI_.ice, { size: 22, font: 'serif', life: 1.6 }); Audio2.sfx('erase');
      return false;
    }
  },
  // your shots knock molecules out of the air, and the demon has to write each one down (molecules binned on a grid)
  absorb(b) {
    if (!PB.n) return;
    const cs = 24, bins = b.bins || (b.bins = new Map()); bins.clear(); let n = 0;
    for (let i = 0; i < EB.n; i++) if (EB.flag[i] & 128) { const k = Math.floor(EB.x[i] / cs) * 1000 + Math.floor(EB.y[i] / cs); const a = bins.get(k); if (a) a.push(i); else bins.set(k, [i]); n++; }
    if (!n) return;
    const dead = new Set();
    for (let j = 0; j < PB.n; j++) {
      const cx = Math.floor(PB.x[j] / cs), cy = Math.floor(PB.y[j] / cs);
      for (let ox = -1; ox <= 1 && PB.life[j] > 0; ox++) for (let oy = -1; oy <= 1; oy++) {
        const a = bins.get((cx + ox) * 1000 + cy + oy); if (!a) continue;
        const i = a.find(i => !dead.has(i) && (EB.x[i] - PB.x[j]) ** 2 + (EB.y[i] - PB.y[j]) ** 2 < (EB.r[i] + 4) ** 2);
        if (i === undefined) continue;
        dead.add(i); PB.life[j] = 0; FX.spawn(EB.x[i], EB.y[i], 0, 0, 0.3, 6, EB.col[i]); if (b.erase <= 0) { this.count(b); b.tape = (b.tape + '1').slice(-40); }
        break;
      }
    }
    for (const i of [...dead].sort((x, y) => y - x)) EB.kill(i);
  },
  constrain(b, P) {
    const Wl = Game.wall; if (!Wl) return;
    const m = Wl.hw + 16;
    if (Wl.open && P.y > Wl.d0 + 12 && P.y < Wl.d1 - 12) { b.pside = P.x >= Wl.x ? 1 : -1; return; }
    const sd = b.pside || (P.x >= Wl.x ? 1 : -1);
    if ((P.x - Wl.x) * sd < m) { P.x = Wl.x + sd * m; P.vx = sd > 0 ? Math.max(0, P.vx) : Math.min(0, P.vx); }
    b.pside = sd;
  },
  // the puppet, brought up to now: what is drawn is what your shots hit
  demon(b) {
    const D = b.demon ||= new DemonPuppet(b.y), dt = b.demonT === undefined ? 0.4 : Math.min(0.1, b.t - b.demonT);
    if (dt > 0) { D.step(dt, b.y, Player.x - b.wx, Player.y, b.erase > 0 ? 'dizzy' : b.atk === 'effuse' || b.atk === 'shutter' ? 'fire' : '', b.wx - (b.demonX ?? b.wx)); b.demonT = b.t; b.demonX = b.wx; }
    return D;
  },
  hit(b, x, y) { return this.demon(b).on(x - b.wx, y) ? 1 : 0; },
  window: b => b.erase > 0 && 'ERASING',
  touch(b, x, y, hr) { const h = this.demon(b).p.head; return (x - b.wx - h.x) ** 2 + (y - h.y) ** 2 < (38 + hr) ** 2; },
  hud(b, c, x, y) {
    const mine = Player.x < b.wx ? 0 : 1;
    c.font = fontSerif(16); c.textAlign = 'center'; c.fillStyle = '#ece7ff';
    c.fillText(`your side ${Math.round(b.T[mine])} K   ·   other side ${Math.round(b.T[1 - mine])} K`, x, y);
    c.font = fontHud(10, 600); c.fillStyle = b.erase > 0 ? '#4cf2ff' : '#9a93c4';
    c.fillText(b.erase > 0 ? 'ERASING MEMORY · WEAK' : `DEMON MEMORY ${Math.min(MEMORY, b.bits)} / ${MEMORY} BITS · SHOOT MOLECULES TO FILL IT`, x, y + 18);
    const w = 260; c.fillStyle = 'rgba(236,231,255,.12)'; c.fillRect(x - w / 2, y + 26, w, 4); c.fillStyle = b.erase > 0 ? '#4cf2ff' : '#ff3b55'; c.fillRect(x - w / 2, y + 26, w * Math.min(1, b.erase > 0 ? b.erase / 4 : b.bits / MEMORY), 4);
  },
  draw(b, ctx) {
    const tL = clamp((b.T[0] - 60) / 500, 0, 1), tR = clamp((b.T[1] - 60) / 500, 0, 1), tc = t => mixRGB(COL.ice, COL.red, t);
    ctx.globalCompositeOperation = 'lighter'; // chamber tints
    for (const [x0, x1, t] of [[0, b.wx, tL], [b.wx, W, tR]]) { const g = ctx.createLinearGradient(b.wx, 0, x0 === 0 ? 0 : W, 0); g.addColorStop(0, rgba(tc(t), 0.06)); g.addColorStop(1, rgba(tc(t), 0.02)); ctx.fillStyle = g; ctx.fillRect(x0, 0, x1 - x0, H); }
    ctx.globalCompositeOperation = 'source-over';
    const seg = (y0, y1) => { // the membrane, with its door
      if (y1 <= y0) return;
      const g = ctx.createLinearGradient(b.wx - 9, 0, b.wx + 9, 0); g.addColorStop(0, rgbStr(tc(tL))); g.addColorStop(0.3, '#1b1428'); g.addColorStop(0.7, '#1b1428'); g.addColorStop(1, rgbStr(tc(tR)));
      ctx.fillStyle = g; ctx.fillRect(b.wx - 9, y0, 18, y1 - y0);
      ctx.strokeStyle = 'rgba(236,231,255,.25)'; ctx.lineWidth = 1; ctx.beginPath(); for (let y = y0 + 12; y < y1; y += 24) { ctx.moveTo(b.wx - 7, y); ctx.lineTo(b.wx + 7, y - 8); } ctx.stroke();
    };
    const half = b.doorH / 2, op = clamp(b.open, 0, 1), ph = half * (1 - op);
    seg(-20, b.dy - half); seg(b.dy + half, H + 20);
    ctx.fillStyle = '#2b2140'; ctx.strokeStyle = PAL_CSS[PI_.gold]; ctx.lineWidth = 2;
    if (ph > 1) for (const y0 of [b.dy - half, b.dy + half - ph]) { ctx.fillRect(b.wx - 7, y0, 14, ph); ctx.strokeRect(b.wx - 7, y0, 14, ph); } // sliding panels
    if (op > 0.5) { ctx.globalCompositeOperation = 'lighter'; ctx.globalAlpha = 0.3 * op; ctx.drawImage(softSprite(PI_.gold, 64), b.wx - 50, b.dy - half, 100, b.doorH); ctx.globalAlpha = 1; ctx.globalCompositeOperation = 'source-over'; }
    ctx.strokeStyle = '#8f88b8'; ctx.lineWidth = 3; ctx.beginPath(); ctx.moveTo(b.wx, b.y); ctx.lineTo(b.wx + 30 * (Player.x >= b.wx ? 1 : -1), (b.y + b.dy) / 2); ctx.lineTo(b.wx, b.dy + (b.dy > b.y ? -half : half)); ctx.stroke(); // lever
    ctx.font = fontHud(12, 600); ctx.textAlign = 'center'; // memory tape
    ctx.fillStyle = b.erase > 0 ? (Math.sin(b.t * 30) > 0 ? '#4cf2ff' : 'rgba(76,242,255,.3)') : 'rgba(236,231,255,.35)';
    ctx.fillText(b.erase > 0 ? 'kT ln 2 · kT ln 2 · kT ln 2' : b.tape.slice(-22).padStart(22, '·'), b.x, b.y - 118);
    halo(ctx, b.erase > 0 ? PI_.ice : PI_.red, b.x, b.y, 110, 0.12); this.lights(b, ctx);
    ctx.save(); ctx.translate(b.wx, 0); this.demon(b).draw(ctx); ctx.restore();
  },
  iconDraw(b, ctx, t) {
    const D = b.demon ||= new DemonPuppet(0), n = (t * 0.12) % 1; ctx.fillStyle = '#4a4266'; ctx.fillRect(-23, -120, 10, 240); ctx.save(); ctx.translate(-18, -32); ctx.scale(0.66, 0.66);
    D.step(Math.min(0.05, t - (b.demonT ?? t - 0.05)), Math.sin(t * 1.3) * 26, 200, Math.sin(t) * 120, n > 0.8 ? 'dizzy' : n > 0.55 && n < 0.7 ? 'fire' : ''); b.demonT = t; D.draw(ctx); ctx.restore();
  },
  cleanup() { Game.wall = null; },
  onDeath(b) {
    Game.wall = null;
    for (let k = 0; k < 50; k++) { const a = Math.random() * TAU, s = rand(100, 480); FX.text(b.x, b.y, Math.random() < 0.5 ? '0' : '1', k % 2 ? PI_.red : PI_.ice, { vx: Math.cos(a) * s, vy: Math.sin(a) * s, size: rand(14, 26), life: rand(1, 2), drag: 1.4 }); }
    FX.text(b.x, b.y - 120, '“Information is physical.”', PI_.ice, { size: 22, font: 'serif', life: 2.6, vy: -14 });
  },
};

// ===== The Double Slit: everything below the barrier is an interference pattern =====
function slitIntensity(th, d, lam, n, a) {
  const s = Math.sin(th), ph = PI * d * s / lam, sn = Math.sin(ph), be = PI * a * s / lam;
  return (Math.abs(sn) < 1e-4 ? 1 : (Math.sin(n * ph) / (n * sn)) ** 2) * (Math.abs(be) < 1e-4 ? 1 : (Math.sin(be) / be) ** 2);
}
function drawGun(ctx, x, y, s, t, hurt) {
  ctx.save(); ctx.translate(x, y); ctx.scale(s, s);
  halo(ctx, PI_.cyan, 0, 20, 110, 0.25);
  const g = ctx.createLinearGradient(-50, 0, 50, 0); g.addColorStop(0, '#1b2a3a'); g.addColorStop(0.5, '#4d6b86'); g.addColorStop(1, '#1b2a3a');
  ctx.fillStyle = g; ctx.beginPath(); if (ctx.roundRect) ctx.roundRect(-46, -60, 92, 96, 10); else ctx.rect(-46, -60, 92, 96); ctx.fill();
  ctx.strokeStyle = hurt ? '#ff3b55' : '#4cf2ff'; ctx.lineWidth = 2.5; ctx.stroke();
  ctx.strokeStyle = 'rgba(255,207,74,.75)'; ctx.lineWidth = 3; for (let k = 0; k < 5; k++) { ctx.beginPath(); ctx.ellipse(0, -44 + k * 15, 50, 5, 0, 0, PI); ctx.stroke(); }
  ctx.fillStyle = '#0b1220'; ctx.beginPath(); ctx.moveTo(-24, 36); ctx.lineTo(24, 36); ctx.lineTo(12, 58); ctx.lineTo(-12, 58); ctx.closePath(); ctx.fill();
  ctx.globalAlpha = 0.6 + 0.4 * Math.sin(t * 12); dot(ctx, 0, 58, 7, '#fff'); ctx.globalAlpha = 1;
  ctx.font = fontSerif(15, 700); ctx.textAlign = 'center'; ctx.fillStyle = '#d6f6ff'; ctx.fillText('e⁻', 0, -8);
  ctx.restore();
}
BOSS_DEFS.slit = {
  name: 'The Double Slit', sub: 'Every bullet goes through both slits. Look straight at a slit and the pattern changes.', hp: 3000, r: 64, mass: Mass.of('slit'), col: 'cyan', score: 100000,
  short: 'Stand in the dark lanes. Aim straight at a slit: the pattern collapses and your shots get through to the gun.',
  how: 'A barrier with slits closes off the top of the arena, with an electron gun behind it. Bullets come through as an interference pattern: bright lanes full of bullets and dark lanes that are safe. Aim straight at a slit and you gain which-path information, so the pattern collapses into two simple clumps. The barrier is solid: only shots that pass through a slit can reach the gun (the slit bends them toward it), and they hurt most while you are watching a slit. It later becomes a three-slit grating, and in its last phase watching no longer collapses the pattern, but its single-slit attack leaves the way wide open.',
  init(b) { Object.assign(b, { by: 270, byT: 270, cx: W / 2, d: 170, ns: 2, single: false, x: W / 2, y: 130, lam: 64, dots: [], obs: -1, cv: 0 }); },
  pool: [['fringes', 'huygens', 'diffract', 'photons'], ['fringes', 'huygens', 'diffract', 'fringes', 'photons']],
  slits(b) { if (b.single) return [b.cx]; const out = []; for (let k = 0; k < b.ns; k++) out.push(b.cx + (k - (b.ns - 1) / 2) * b.d); return out; },
  mid(b) { const S = this.slits(b); return S.reduce((a, c) => a + c, 0) / S.length; },
  watched(b) { // which slit is the cat aiming straight at?
    if (Player.dead || b.phase >= 3) return -1;
    return this.slits(b).findIndex(sx => Math.abs(angDiff(Player.aimA, Math.atan2(b.by - Player.y, sx - Player.x))) < 0.075);
  },
  atk: {
    fringes: {
      dur: 5.2, every: 0.78, line: 'I = I₀ cos²(πd sinθ / λ)',
      fire(b) {
        const D = BOSS_DEFS.slit, y0 = b.by + 18;
        if (b.obs >= 0) for (const sx of D.slits(b)) for (let k = 0; k < 7; k++) { const a = PI / 2 + gauss() * 0.11; Bullets.fire(sx, y0, Math.cos(a) * 230, Math.sin(a) * 230, { col: PI_.white, r: 6.5, kind: 1, life: 8 }); }
        else for (let j = 0; j < 96; j++) { const th = -1.25 + 2.5 * j / 95; if (slitIntensity(th, b.d, b.lam, b.ns, 46) > 0.55) Bullets.fire(D.mid(b), y0, Math.cos(PI / 2 + th) * 240, Math.sin(PI / 2 + th) * 240, { col: PI_.cyan, r: 6, life: 8 }); }
        Audio2.sfx('bossShot');
      },
    },
    huygens: { dur: 3.8, every: 0.5, line: 'Every point of a wavefront is a new source.', fire(b) { for (const sx of BOSS_DEFS.slit.slits(b)) for (let k = 0; k <= 16; k++) { const a = PI * 0.06 + k / 16 * PI * 0.88; Bullets.fire(sx, b.by + 18, Math.cos(a) * 170, Math.sin(a) * 170, { col: PI_.ice, r: 6.5, life: 8 }); } } },
    diffract: {
      dur: 3.8, every: 0.1, line: 'One slit. Watch the central maximum.', start(b) { b.single = true; }, end(b) { b.single = false; },
      fire(b) { for (let k = 0; k < 3; k++) { let th = 0; for (let n = 0; n < 30; n++) { th = rand(-1.2, 1.2); if (Math.random() < slitIntensity(th, 1, b.lam, 1, 120)) break; } Bullets.fire(b.cx, b.by + 18, Math.cos(PI / 2 + th) * 260, Math.sin(PI / 2 + th) * 260, { col: PI_.cyan, r: 6, life: 8 }); } },
    },
    photons: { dur: 3, every: 0.45, line: 'One photon at a time.', fire(b) { const S = BOSS_DEFS.slit.slits(b), best = S.reduce((a, c) => Math.abs(c - Game.tx) < Math.abs(a - Game.tx) ? c : a); Bullets.aimAt(best, b.by + 18, Game.tx, Game.ty, 330, { col: PI_.white, r: 6.5, kind: 1 }, 3, 0.16); Audio2.sfx('eshot'); } },
  },
  move(b, dt) {
    if (b.phase >= 2 && b.ns === 2) { b.ns = 3; b.d = 150; Game.banner('DIFFRACTION GRATING', 'Three slits now. Narrower bright lanes, and fainter ones in between.', 1.8); }
    if (b.phase >= 3) b.byT = 400;
    b.by += (b.byT - b.by) * damp(0.8, dt);
    const w = b.phase >= 3 ? 0.42 : 0.28; b.cx = W / 2 + Math.sin(b.t * w) * 520; b.cv = Math.cos(b.t * w) * w * 520; b.x = b.cx; b.y = b.by - 140;
    b.lam = 64 + 18 * Math.sin(b.t * 0.55);
    const obs = this.watched(b);
    if (obs >= 0 && b.obs < 0) { Audio2.sfx('window'); if (!b.toldObs) { b.toldObs = true; Game.bossLine(b, 'You are watching a slit. Which-path information destroys the pattern, and your shots get through.'); } }
    b.obs = obs;
    for (let i = 0; i < EB.n; i++) if (EB.y[i] > H - 30 && !(EB.flag[i] & 4)) { EB.flag[i] |= 4; if (b.dots.length < 900) b.dots.push(EB.x[i], rand(2, 26)); } // the detector screen fills in
  },
  constrain(b, P) { const lim = b.by + 42; if (P.y < lim) { P.y = lim; P.vy = Math.max(0, P.vy); } },
  // The barrier stops every shot of yours, piercing ones too, except in the slits. Called once a step for each shot: the first time
  // one is past the barrier's edge, follow it back to where it crossed. A shot that came through is marked (flag 8) and never checked again.
  blocks(b, B, i) {
    const edge = b.by + 16; if (B.flag[i] & 8 || B.y[i] >= edge || B.vy[i] >= 0) return false;
    const x = B.x[i] + (edge - B.y[i]) * B.vx[i] / B.vy[i];
    if (this.slits(b).some(sx => Math.abs(x - sx) < 42)) { // wider than it looks, and the slit bends the shot toward the gun. Same numbers as in the C++ version
      const a = Math.atan2(b.y - B.y[i], b.x - B.x[i]), v = Math.hypot(B.vx[i], B.vy[i]);
      B.vx[i] = Math.cos(a) * v; B.vy[i] = Math.sin(a) * v; B.flag[i] |= 8; return false;
    }
    FX.sparks(x, b.by + 18, 2, 140, B.col[i], PI / 2, 1.4, 0.2);
    if (Math.random() < 0.05) FX.text(x, b.by + 36, 'blocked', PI_.dim, { size: 10, life: 0.4 });
    return true;
  },
  hit: (b, x, y) => (y < b.by - 16 && BK.circle(b, x, y, 66) ? 1 : 0),
  window: b => b.obs >= 0 ? 'WATCHED' : b.atk === 'diffract' && b.phase >= 3 && 'SINGLE SLIT',
  touch: () => false,
  camTop: b => b.y - 75,
  // automatic aim: the nearest slit, or rather where it will be when the shots arrive
  aimPoint(b, x, y) { const S = this.slits(b), sx = S.reduce((a, c) => Math.abs(c - x) < Math.abs(a - x) ? c : a); return { x: sx + b.cv * Math.hypot(sx - x, b.by - y) / CFG.player.bulletSpeed, y: b.by }; },
  draw(b, ctx) {
    const S = this.slits(b), mid = this.mid(b), y0 = b.by + 18;
    if (b.atk === 'fringes' || b.atk === 'diffract') { // faint rays: the pattern about to be fired
      ctx.globalCompositeOperation = 'lighter'; ctx.lineWidth = 3;
      for (let j = 0; j < 72; j++) {
        const th = -1.25 + 2.5 * j / 71, I = b.atk === 'diffract' ? slitIntensity(th, 1, b.lam, 1, 120) : b.obs >= 0 ? 0 : slitIntensity(th, b.d, b.lam, b.ns, 46);
        if (I < 0.2) continue;
        ctx.strokeStyle = rgba(COL.cyan, 0.07 * I); ctx.beginPath(); ctx.moveTo(b.atk === 'diffract' ? b.cx : mid, y0); ctx.lineTo(mid + Math.cos(PI / 2 + th) * 1500, y0 + Math.sin(PI / 2 + th) * 1500); ctx.stroke();
      }
      ctx.globalCompositeOperation = 'source-over';
    }
    ctx.fillStyle = 'rgba(76,242,255,.06)'; ctx.fillRect(0, H - 30, W, 30); // detector screen
    ctx.fillStyle = 'rgba(160,240,255,.35)'; for (let k = 0; k < b.dots.length; k += 2) ctx.fillRect(b.dots[k] - 1.5, H - b.dots[k + 1] - 1.5, 3, 3);
    ctx.globalCompositeOperation = 'lighter';
    const g = ctx.createLinearGradient(0, b.y, 0, b.by); g.addColorStop(0, 'rgba(76,242,255,.08)'); g.addColorStop(1, 'rgba(76,242,255,.02)');
    ctx.fillStyle = g; ctx.beginPath(); ctx.moveTo(b.x - 14, b.y + 56); ctx.lineTo(b.x + 14, b.y + 56); ctx.lineTo(b.cx + 420, b.by); ctx.lineTo(b.cx - 420, b.by); ctx.closePath(); ctx.fill();
    ctx.globalCompositeOperation = 'source-over';
    drawGun(ctx, b.x, b.y, 1, b.t, b.flash > 0);
    const edges = [-60]; for (const sx of S) edges.push(sx - 19, sx + 19); edges.push(W + 60); // the barrier, cut by the slits
    for (let k = 0; k < edges.length; k += 2) {
      const x0 = edges[k], x1 = edges[k + 1]; if (x1 <= x0) continue;
      const gg = ctx.createLinearGradient(0, b.by - 16, 0, b.by + 16); gg.addColorStop(0, '#2a3a50'); gg.addColorStop(0.5, '#101826'); gg.addColorStop(1, '#2a3a50');
      ctx.fillStyle = gg; ctx.fillRect(x0, b.by - 16, x1 - x0, 32);
      ctx.strokeStyle = 'rgba(120,170,200,.6)'; ctx.lineWidth = 2; ctx.beginPath(); for (const yy of [b.by + 16, b.by - 16]) { ctx.moveTo(x0, yy); ctx.lineTo(x1, yy); } ctx.stroke();
    }
    S.forEach((sx, k) => {
      halo(ctx, PI_.cyan, sx, b.by, 30, 0.8, glowSprite);
      if (k === b.obs && !b.single) { ctx.strokeStyle = '#ffcf4a'; ctx.lineWidth = 2.5; ctx.beginPath(); ctx.ellipse(sx, b.by, 34, 18, 0, 0, TAU); ctx.stroke(); arenaTxt(ctx, 'WATCHED', sx, b.by + 40, b.by, fontHud(10, 700), '#ffcf4a'); }
    });
  },
  iconDraw(b, ctx, t) {
    drawGun(ctx, 0, -34, 0.62, t, false);
    for (const [x, w] of [[-110, 82], [-12, 24], [28, 82]]) { ctx.fillStyle = '#1a2636'; ctx.fillRect(x, 16, w, 16); ctx.strokeStyle = '#4cf2ff'; ctx.lineWidth = 1.5; ctx.strokeRect(x, 16, w, 16); }
    ctx.globalCompositeOperation = 'lighter'; ctx.lineWidth = 2;
    for (let j = 0; j < 40; j++) { const th = -1.1 + 2.2 * j / 39; ctx.strokeStyle = rgba(COL.cyan, 0.5 * slitIntensity(th, 3, 1, 2, 1)); ctx.beginPath(); ctx.moveTo(0, 32); ctx.lineTo(Math.cos(PI / 2 + th) * 110, 32 + Math.sin(PI / 2 + th) * 110); ctx.stroke(); }
    ctx.globalCompositeOperation = 'source-over';
  },
  onDeath(b) {
    for (let k = 0; k < 70; k++) { const a = PI / 2 + rand(-1.3, 1.3), s = rand(200, 700); FX.spawn(b.cx, b.by + 20, Math.cos(a) * s, Math.sin(a) * s, rand(0.8, 1.6), rand(3, 7), pick([PI_.cyan, PI_.white, PI_.ice]), 1, 1.2); }
    FX.text(b.x, b.by + 90, 'It went through both slits. And neither.', PI_.cyan, { size: 22, font: 'serif', life: 2.8, vy: -14 });
  },
};

// ===== The Three-Body Problem: three suns, real Newtonian gravity, no closed-form solution =====
// Everything they do in flight is Newton's: each pulls the others by GM / r², nothing holds them in the middle, and nothing limits their speed. Two
// things are not: the walls send them back (they lose a tenth of their speed), and before a set piece they glide to where it begins (stage).
const SUNS = {
  GM: 2.4e7,               // of each sun. They weigh the same, or there would be no figure-eight
  CORE: 40,                // a sun's radius. Inside of it the pull falls to nothing, as it does inside a real one, so two that meet pass through each other
  STEP: 1 / 480,
  pull(B, a) { // the accelerations [x1, y1, x2, y2, x3, y3]
    a.fill(0);
    for (let i = 0; i < 3; i++) for (let j = i + 1; j < 3; j++) { const dx = B[j].x - B[i].x, dy = B[j].y - B[i].y, r = Math.max(this.CORE, Math.hypot(dx, dy)), g = this.GM / (r * r * r); a[2 * i] += dx * g; a[2 * i + 1] += dy * g; a[2 * j] -= dx * g; a[2 * j + 1] -= dy * g; }
    return a;
  },
  a: new Float64Array(6),
  fly(B, dt, wall) { // leapfrog: it keeps the energy, so an orbit stays an orbit
    const n = Math.max(1, Math.ceil(dt / this.STEP - 1e-6)), h = dt / n;
    for (let k = 0; k < n; k++) {
      this.pull(B, this.a); B.forEach((o, i) => { o.vx += this.a[2 * i] * h / 2; o.vy += this.a[2 * i + 1] * h / 2; o.x += o.vx * h; o.y += o.vy * h; });
      this.pull(B, this.a); B.forEach((o, i) => { o.vx += this.a[2 * i] * h / 2; o.vy += this.a[2 * i + 1] * h / 2; if (wall) wall(o); });
    }
  },
  // Set pieces, as [x, y, vx, vy] of each sun round (0, 0). From there gravity does the rest
  // the figure-eight (Moore 1993, Chenciner and Montgomery 2000), a new start for every moment of it: where all three are after a share u of its period
  EIGHT: 350, // half its width. One round takes 6.326 √(EIGHT³ / GM) = 8.5 s
  eights: null,
  eight() {
    if (this.eights) return this.eights;
    const L = this.EIGHT, V = Math.sqrt(this.GM / L), N = 24, B = [[0.97000436, -0.24308753, 0.466203685, 0.43236573], [-0.97000436, 0.24308753, 0.466203685, 0.43236573], [0, 0, -0.93240737, -0.86473146]].map(q => ({ x: q[0] * L, y: q[1] * L, vx: q[2] * V, vy: q[3] * V })), T = 6.32591398 * L / V;
    this.eights = Array.from({ length: N }, () => { const at = B.map(o => [o.x, o.y, o.vx, o.vy]); this.fly(B, T / N); return at; }); return this.eights;
  },
  // Euler's line (1767): all three in a row, the outer ones circling the middle one with ω² = 5/4 GM / r³. It never lasts, but it lasts long enough
  LINE: 560,
  line(a) { const r = this.LINE, v = Math.sqrt(1.25 * this.GM / r), c = Math.cos(a), n = Math.sin(a); return [-1, 0, 1].map(k => [k * r * c, k * r * n, -k * v * n, k * v * c]); },
  // a real slingshot, found by trying half a million starts: after 1.15 s two suns pass 70 apart and the third one there takes their energy along.
  // It leaves at nearly 500 a second. `path` is its way out, from the close pass on
  SLING: [[351.6, -124.3, -164.1, 226.8], [-235.9, 336.5, 49.8, -270.0], [-115.7, -212.2, 114.3, 43.2]], THROWN: 2, PASS: 1.15,
  path: null,
  way() {
    if (this.path) return this.path;
    const B = this.SLING.map(q => ({ x: q[0], y: q[1], vx: q[2], vy: q[3] })), o = B[this.THROWN]; this.fly(B, this.PASS); this.path = [];
    for (let k = 0; k < 90; k++) { this.path.push([o.x, o.y]); this.fly(B, 1 / 40); } return this.path;
  },
  turned: (S, a) => { const c = Math.cos(a), n = Math.sin(a); return S.map(q => [q[0] * c - q[1] * n, q[0] * n + q[1] * c, q[2] * c - q[3] * n, q[2] * n + q[3] * c]); },
  // of all these starts, and all ways to share out the places, the one that is nearest to where the suns are now: [start, who goes where]
  nearest(B, starts, keep) {
    let best = null, far = Infinity;
    for (const S of starts) for (const q of [[0, 1, 2], [1, 2, 0], [2, 0, 1], [0, 2, 1], [2, 1, 0], [1, 0, 2]]) { const d = Math.max(...B.map((o, i) => Math.hypot(W / 2 + S[q[i]][0] - o.x, TB_Y + S[q[i]][1] - o.y))); if (d < far) { far = d; best = [S, q]; } }
    return [...best, far];
  },
  // glide there, no faster than about 700 a second, and arrive with the speed the set piece begins with
  stage(b, S, who, far, least) { b.stage = { t: 0, T: Math.max(least, Math.min(2, far / 460)), S, who, from: b.bodies.map(o => [o.x, o.y, o.vx, o.vy]) }; },
  glide(b, dt) {
    const g = b.stage, f = Math.min(1, (g.t += dt) / g.T), f2 = f * f, f3 = f2 * f, T = g.T;
    b.bodies.forEach((o, i) => { // a curve with the right place and speed at both ends (Hermite)
      const p = g.from[i], q = g.S[g.who[i]];
      for (const [k, w, mid] of [['x', 0, W / 2], ['y', 1, TB_Y]]) {
        const p0 = p[w], v0 = p[w + 2] * T, p1 = mid + q[w], v1 = q[w + 2] * T;
        const at = (2 * f3 - 3 * f2 + 1) * p0 + (f3 - 2 * f2 + f) * v0 + (3 * f2 - 2 * f3) * p1 + (f3 - f2) * v1; o[k] = clamp(at, 90, (w ? H : W) - 90); o['v' + k] = ((6 * f2 - 6 * f) * (p0 - p1) + (3 * f2 - 4 * f + 1) * v0 + (3 * f2 - 2 * f) * v1) / T;
      }
    });
    if (f >= 1) b.stage = null;
  },
  // back to chaos: each sun gets a push, all of them together none
  stir(B, v) { const a = Math.random() * TAU; B.forEach((o, k) => { o.vx += Math.cos(a + k * TAU / 3) * v; o.vy += Math.sin(a + k * TAU / 3) * v; }); },
  // The slingshot, for the attack of that name and for the ejection. at(): where the thrown sun should go, as an angle seen from the middle and a distance
  throwOut(b, dt, sp, least, at) {
    if (!b.sling) { const [S, who, far] = this.nearest(b.bodies, Array.from({ length: 24 }, (_, k) => this.turned(this.SLING, k / 24 * TAU))); b.sling = { a: null, t: -this.PASS, who, n: 0 }; this.stage(b, S, who, far, least); Audio2.sfx('charge'); }
    const s = b.sling;
    if (b.stage) { // they still glide, and the whole scene turns with the one it aims at
      const [a, d] = at(), way = this.way(), p = way.reduce((m, q) => (Math.abs(Math.hypot(...q) - d) < Math.abs(Math.hypot(...m) - d) ? q : m)), want = a - Math.atan2(p[1], p[0]);
      s.a = s.a === null ? want : s.a + angDiff(s.a, want) * damp(4, dt); b.stage.S = this.turned(this.SLING, s.a); return null;
    }
    const was = s.t; s.t += dt * sp; const o = b.bodies[s.who.indexOf(this.THROWN)];
    if (was < 0 && s.t >= 0) { addTrauma(0.3); Audio2.sfx('tachyonDash'); }
    return s.t >= 0 ? o : null;
  },
  drawWay(b, ctx) { // the way it will be thrown, until it is
    const s = b.sling; if (!s || s.a === null || s.t >= 0) return; const c = Math.cos(s.a), n = Math.sin(s.a), o = b.bodies[s.who.indexOf(this.THROWN)];
    ctx.setLineDash([10, 10]); ctx.lineWidth = 2; ctx.strokeStyle = rgba(PAL[o.ci], 0.6); ctx.beginPath();
    for (const [x, y] of this.way()) { const X = W / 2 + x * c - y * n, Y = TB_Y + x * n + y * c; ctx.lineTo(X, Y); if (X < 90 || X > W - 90 || Y < 90 || Y > H - 90) break; } ctx.stroke(); ctx.setLineDash([]);
  },
};
const TB_COLS = () => [PI_.gold, PI_.coral, PI_.ice];
const TB_Y = H / 2 - 50;
function drawStar(ctx, x, y, ci, t, s = 1) {
  halo(ctx, ci, x, y, 95 * s, 0.35);
  ctx.globalCompositeOperation = 'lighter'; ctx.strokeStyle = rgba(PAL[ci], 0.5); ctx.lineWidth = 2 * s; ctx.beginPath();
  for (let k = 0; k < 14; k++) { const a = k / 14 * TAU + t * 0.4, l = (52 + 10 * Math.sin(t * 3 + k * 1.7)) * s; ctx.moveTo(x + Math.cos(a) * 40 * s, y + Math.sin(a) * 40 * s); ctx.lineTo(x + Math.cos(a) * l, y + Math.sin(a) * l); }
  ctx.stroke(); ctx.globalCompositeOperation = 'source-over';
  const g = ctx.createRadialGradient(x - 10 * s, y - 10 * s, 4 * s, x, y, 40 * s); g.addColorStop(0, '#fff'); g.addColorStop(0.45, PAL_CSS[ci]); g.addColorStop(1, rgbStr(mixRGB(PAL[ci], [0, 0, 0], 0.5)));
  dot(ctx, x, y, 40 * s, g);
}
BOSS_DEFS.threebody = {
  name: 'The Three-Body Problem', sub: 'Three suns, real Newtonian gravity, and no closed-form solution.', hp: 3000, r: 46, mass: Mass.of('threebody'), col: 'gold', score: 120000,
  short: 'Hit them when two suns pass close together: tidal stress makes them weak.',
  how: 'Three equally heavy stars under real Newtonian gravity, sharing one health bar. Their gravity bends every bullet, yours included. They orbit chaotically, trace the famous figure-eight solution while dropping bullets, pass so close that one is thrown out along a dashed line (slingshot), and later line up into a rotating beam (syzygy). They are armoured, except when two of them pass close together: tidal stress weakens both, and a dotted line joins them.',
  init(b) {
    Object.assign(b, { x: W / 2, y: TB_Y, stage: null, sling: null });
    b.bodies = [0, 1, 2].map(k => { const a = k * TAU / 3 - PI / 2, v = 220 * rand(0.7, 1.3); return { x: W / 2 + Math.cos(a) * 300, y: TB_Y + Math.sin(a) * 300, vx: -Math.sin(a) * v, vy: Math.cos(a) * v, ci: TB_COLS()[k], trail: [], trT: 0, fire: k * 0.5 }; });
  },
  pool: [['orbit', 'eight', 'sling', 'orbit'], ['orbit', 'eight', 'sling', 'syzygy']],
  atk: {
    orbit: { dur: 5, line: 'F = Gm₁m₂ / r²', tick(b, dt, sp) { for (const o of b.bodies) if ((o.fire -= dt) <= 0) { o.fire = 1.25 / sp; Bullets.ring(o.x, o.y, b.phase >= 3 ? 17 : 14, 160, { col: o.ci, r: 6.5, life: 8 }, Math.random() * TAU); Audio2.sfx('bossShot'); } } },
    eight: {
      dur: 9.5, every: 0.11, line: 'The figure-eight. A rare stable solution.',
      start(b) { SUNS.stage(b, ...SUNS.nearest(b.bodies, SUNS.eight()), 0.9); }, end(b) { b.stage = null; SUNS.stir(b.bodies, 90); },
      fire(b) { for (const o of b.bodies) { const vx = o.x - o.px, vy = o.y - o.py, l = Math.hypot(vx, vy) || 1, s = chance(0.5) ? 1 : -1; Bullets.fire(o.x, o.y, -vy / l * 55 * s, vx / l * 55 * s, { col: o.ci, r: 6, life: 6 }); } },
      tick(b) { const k = Math.floor(b.at / 1.1); if (k !== b.aimK) { b.aimK = k; for (const o of b.bodies) Bullets.aimAt(o.x, o.y, Game.tx, Game.ty, 260, { col: PI_.white, r: 6.5, kind: 1 }); } },
    },
    sling: {
      dur: 5, line: 'Gravitational slingshot.', end(b) { b.stage = b.sling = null; },
      tick(b, dt, sp) {
        const o = SUNS.throwOut(b, dt, sp, 0.9 * Game.tele(true), () => [Math.atan2(Game.ty - TB_Y, Game.tx - W / 2), Math.max(250, Math.hypot(Game.tx - W / 2, Game.ty - TB_Y))]); if (!o || b.sling.n) return;
        if ((b.fire -= dt) <= 0) { b.fire = 0.045; const l = Math.hypot(o.vx, o.vy) || 1; for (const s of [-1, 1]) Bullets.fire(o.x, o.y, -o.vy / l * 95 * s, o.vx / l * 95 * s, { col: o.ci, r: 6, life: 7 }); }
        if (o.wall) b.sling.n = 1; // it leaves a trail of bullets until it meets a wall
      },
      draw(b, ctx) { SUNS.drawWay(b, ctx); },
    },
    syzygy: {
      dur: 6.4, every: 1.3, line: 'Syzygy: all three in a line.',
      start(b) { const sd = chance(0.5) ? 1 : -1; SUNS.stage(b, ...SUNS.nearest(b.bodies, Array.from({ length: 24 }, (_, k) => SUNS.line(k / 24 * TAU).map(q => [q[0], q[1], q[2] * sd, q[3] * sd]))), 1.1 * Game.tele(true)); b.mid = b.stage.who.indexOf(1); },
      end(b) { b.stage = null; SUNS.stir(b.bodies, 90); },
      on: b => !b.stage && b.at < b.dur - 0.4,
      // the beam goes through where the three really are
      ray(b) { const o = b.bodies.filter((_, k) => k !== b.mid), q = b.stage && b.stage.S; return q ? [W / 2, TB_Y, Math.atan2(q[2][1], q[2][0])] : [b.bodies[b.mid].x, b.bodies[b.mid].y, Math.atan2(o[1].y - o[0].y, o[1].x - o[0].x)]; },
      tick(b) { if (this.on(b)) { const [x, y, a] = this.ray(b); for (const s of [0, PI]) Game.beamHit(x, y, a + s, 1500, 11, b); } },
      fire(b) { for (const o of b.bodies) Bullets.ring(o.x, o.y, 10, 130, { col: o.ci, r: 6.5 }, b.t); },
      draw(b, ctx) { const [x, y, a] = this.ray(b); for (const s of [0, PI]) Tele.beam(ctx, x, y, a + s, 1500, 11, COL.gold, this.on(b) ? 2 : b.at < b.dur - 0.4 ? 1 : 0, b.t); },
    },
  },
  move(b, dt) {
    const sp = BK.sp(b), B3 = b.bodies; // in later phases their time runs faster, which leaves every orbit as it is
    for (const o of B3) { o.px = o.x; o.py = o.y; o.wall = false; }
    if (b.stage) SUNS.glide(b, dt * sp); else SUNS.fly(B3, dt * sp, o => { if (contain(o, 90, true)) { o.wall = true; o.vx *= 0.9; o.vy *= 0.9; } });
    b.x = (B3[0].x + B3[1].x + B3[2].x) / 3; b.y = (B3[0].y + B3[1].y + B3[2].y) / 3;
    const was = b.tidal; b.tidal = null; // two suns closer than 260: tidal stress
    for (let i = 0; i < 3; i++) for (let j = i + 1; j < 3; j++) if (Math.hypot(B3[i].x - B3[j].x, B3[i].y - B3[j].y) < 260) b.tidal = [i, j];
    if (b.tidal && !was) Audio2.sfx('window');
    for (const o of B3) { if (Mass.shows('dense')) Grid.attract(o.x, o.y, 6000, 300, dt); if ((o.trT -= dt) <= 0) { o.trT = 0.05; o.trail.push(o.x, o.y); if (o.trail.length > 80) o.trail.splice(0, 2); } }
  },
  // the suns bend every bullet, yours more gently
  field: { acc(b, x, y, k, o) { if (k < K_PB) return; const G = k === K_PB ? 1.4e6 : b.phase >= 2 ? 3.6e6 : 3e6; for (const s of b.bodies) { const r2 = (s.x - x) ** 2 + (s.y - y) ** 2 + 4900; if (r2 < 490000) { const a = G / (r2 * Math.sqrt(r2)); o[0] += (s.x - x) * a; o[1] += (s.y - y) * a; } } } },
  hit: (b, x, y) => (b.bodies.some(o => (x - o.x) ** 2 + (y - o.y) ** 2 < 44 * 44) ? 1 : 0),
  window: b => !!b.tidal && 'TIDAL STRESS',
  touch: (b, x, y, hr) => b.bodies.some(o => (x - o.x) ** 2 + (y - o.y) ** 2 < (36 + hr) ** 2),
  aimPoint: (b, x, y) => b.bodies.reduce((a, o) => ((o.x - x) ** 2 + (o.y - y) ** 2 < (a.x - x) ** 2 + (a.y - y) ** 2 ? o : a)),
  draw(b, ctx) {
    ctx.lineWidth = 3; ctx.lineCap = 'round';
    for (const o of b.bodies) { const tr = o.trail; for (let k = 2; k < tr.length; k += 2) { ctx.strokeStyle = rgba(PAL[o.ci], 0.18 * k / tr.length); ctx.beginPath(); ctx.moveTo(tr[k - 2], tr[k - 1]); ctx.lineTo(tr[k], tr[k + 1]); ctx.stroke(); } }
    BK.drawAtk(b, ctx, this);
    if (b.tidal) { const [p, q] = b.tidal.map(i => b.bodies[i]); Tele.line(ctx, p.x, p.y, q.x, q.y, COL.white, 0.8, 3, [4, 6]); }
    for (const o of b.bodies) drawStar(ctx, o.x, o.y, o.ci, b.t);
  },
  iconDraw(b, ctx, t) { const E = SUNS.eight(), n = E.length, u = t / 7 % 1 * n, i = Math.floor(u), f = u - i, z = 92 / SUNS.EIGHT; for (let k = 0; k < 3; k++) { const p = E[i % n][k], q = E[(i + 1) % n][k]; drawStar(ctx, lerp(p[0], q[0], f) * z, lerp(p[1], q[1], f) * z, TB_COLS()[k], t, 0.42); } },
  onDeath(b) {
    for (const o of b.bodies) { FX.burst(o.x, o.y, 50, 520, [o.ci, PI_.white], { life: 1, size: 5 }); FX.ring(o.x, o.y, 20, 360, 0.9, o.ci, 6); }
    FX.text(b.x, b.y - 130, 'No closed-form solution exists.', PI_.gold, { size: 22, font: 'serif', life: 2.6, vy: -14 });
  },
};
