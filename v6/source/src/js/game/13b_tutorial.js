// ---------- the tutorial: learn by doing ----------
// One situation per step, one short prompt with the key to press (a pulsing button on touch), and the step waits until you do it.
// No paragraphs. Every step lets you through after a minute anyway.
const moveCap = () => Input.touchMode ? '' : Input.padActive ? 'L stick' : ['up', 'left', 'down', 'right'].map(a => CAP((Input.binds[a] || [])[0] || '?')).join(' ');
const TUT = [
  { t: 'Move', cap: moveCap, say: () => Input.touchMode ? 'drag the left side · collect the dots' : 'move · collect the dots',
    setup(s) { s.dots = [0, 1, 2].map(k => { const a = k / 3 * TAU + rand(-0.4, 0.4); return { x: clamp(Player.x + Math.cos(a) * 300, 80, W - 80), y: clamp(Player.y + Math.sin(a) * 240, 80, H - 80) }; }); },
    tick(s) { for (let i = s.dots.length - 1; i >= 0; i--) if (Math.hypot(wdx(s.dots[i].x - Player.x), wdy(s.dots[i].y - Player.y)) < 44) { FX.ring(s.dots[i].x, s.dots[i].y, 6, 50, 0.4, PI_.gold, 3); s.dots.splice(i, 1); Audio2.sfx('pickup'); } },
    done: s => !s.dots.length },
  { t: 'Shoot', cap: () => Input.touchMode ? '' : Input.padActive ? 'R stick' : 'Mouse', say: () => Input.touchMode ? 'you fire on your own · clear the electrons' : 'aim · clear the electrons',
    setup: () => GROUPS.electrons.spawn(Game.farPoint(380, 200)), done: () => !Game.enemies.length && !Game.spawns.length },
  { t: 'Split', act: 'split', say: s => Player.n < 4 ? 'split · then split again' : 'let the wall touch one cat',
    setup(s) { s.wall = 1.5; s.ok = false; s.nPrev = 1; s.surv = Game.stats.survived; },
    tick(s, dt) {
      if (Game.stats.survived > s.surv) { s.surv = Game.stats.survived; if (s.nPrev >= 2) s.ok = true; }
      s.nPrev = Player.n; if (Player.n < 4) Player.coh = Math.max(Player.coh, CFG.coh.max * 0.8);
      if ((s.wall -= dt) <= 0) { s.wall = 6; for (let k = 0; k < 26; k++) Bullets.fire(Player.x - 650 + k * 52, Player.y - 460, 0, 115, { col: PI_.coral, r: 8, life: 12 }); }
    },
    done: s => s.ok, after: 'one cat gone · you lived' },
  { t: 'Fold', act: 'fold', say: () => Player.n < 2 ? 'split first' : 'coherence is running out · fold',
    setup(s) { s.folds = Game.stats.folds; s.ring = 0.8; },
    tick(s, dt) {
      if (Player.n < 2) { Player.splitCd = 0; Player.coh = CFG.coh.max; }
      else Player.coh = clamp(Player.coh, CFG.coh.max * 0.06, CFG.coh.max * 0.22); // low and draining, but never quite empty
      if ((s.ring -= dt) <= 0 && !Game.enemies.length && !Game.spawns.length) { s.ring = 1e9; for (let k = 0; k < 8; k++) { const a = k / 8 * TAU; Game.queueSpawn('electron', Player.x + Math.cos(a) * 170, Player.y + Math.sin(a) * 170, k * 0.04); } }
    },
    done: s => Game.stats.folds > s.folds, after: 'folding refills coherence' },
  { t: 'Fold to dodge', act: 'fold', say: () => Player.n < 2 ? 'split first' : 'fold just as the wall hits', sub: 'you land on the cat you steer toward, the one in the corners',
    setup(s) { s.wall = 1; s.perf = Game.stats.perfect; s.folds = Game.stats.folds; s.ok = false; },
    tick(s, dt) {
      if (Player.n < 2) { Player.splitCd = 0; Player.foldCd = 0; }
      Player.coh = Math.max(Player.coh, CFG.coh.max * 0.6);
      // a fold with bullets this close counts as a dodge, perfect or not
      if (Game.stats.folds > s.folds) { s.folds = Game.stats.folds; for (let i = 0; i < EB.n; i++) if (wdx(EB.x[i] - Player.x) ** 2 + wdy(EB.y[i] - Player.y) ** 2 < 120 * 120) { s.ok = true; break; } }
      if ((s.wall -= dt) <= 0) { s.wall = 4.2; for (let k = 0; k < 30; k++) Bullets.fire(Player.x - 750 + k * 52, Player.y - 430, 0, 150, { col: PI_.red, r: 8, life: 9 }); }
    },
    done: s => s.ok || Game.stats.perfect > s.perf, after: 'nothing can touch you mid-fold' },
  { t: 'Focus', act: 'focus', hold: true, say: () => actHow('focus') + ' · slip through the gap',
    setup(s) { s.wall = 0.8; s.passed = 0; },
    tick(s, dt) {
      if ((s.wall -= dt) <= 0) {
        s.wall = 2.6; s.passed++; const gx = Player.x + rand(-120, 120);
        for (let k = 0; k < 40; k++) { const x = Player.x - 800 + k * 40; if (Math.abs(x - gx) < 34) continue; Bullets.fire(x, Player.y - 480, 0, 190, { col: PI_.red, r: 7, life: 8 }); }
      }
    },
    done: s => s.focus > 1.5 && s.passed >= 2 },
  { t: 'Sprint', act: 'dash', hold: true, say: () => actHow('dash') + ' · outrun the wave',
    setup(s) { s.wave = 0.6; s.d0 = Game.stats.dashes || 0; s.spr = 0; },
    tick(s, dt) {
      if (Player.sprinting) s.spr += dt;
      if ((s.wave -= dt) <= 0) { s.wave = 5; const x0 = Player.x - 520; for (let k = 0; k < 30; k++) Bullets.fire(x0 - (k % 2) * 30, Player.y - 700 + k * 48, 120, 0, { col: PI_.violet, r: 9, life: 14 }); }
    },
    done: s => s.spr > 0.7 || (Game.stats.dashes || 0) > s.d0 + 1, get after() { return actHow('dash') === 'hold' ? 'a tap is a dash · hold to sprint' : 'press again to stop'; } },
  { t: 'Pause', cap: () => Input.touchMode ? 'Ⅱ' : Input.padActive ? PAD_NAMES[Input.pads.pause[0]] : 'Esc', say: () => 'pause · it shows what is happening', done: s => s.t > 4 },
];

const Tutorial = {
  k: 0, s: null,
  start() { this.k = -1; Game.lives = 99; this.next(); },
  next() {
    this.k++;
    const st = TUT[this.k];
    if (!st) { this.finish(); return; }
    if (this.k > 0) { Bullets.clear(); for (const e of Game.enemies) e.dead = true; Game.enemies = []; Game.spawns = []; }
    this.s = { t: 0, moved: 0, focus: 0, done: 0 };
    if (st.setup) st.setup(this.s);
    Audio2.sfx('choose');
  },
  finish() {
    Save.d.tut = true; Ach.unlock('tutorial', true); Save.write();
    this.pulse(null);
    Game.banner('ORIENTATION COMPLETE', 'Open the box when you are ready.', 3); Audio2.sfx('clear');
    Game.later(3600, () => { UI.toTitle(); UI.note('Tutorial done', 'Start with High School or Undergrad if you are new to bullet hells.'); });
    this.k = TUT.length;
  },
  // on touch, the button for this step pulses
  pulse(act) {
    for (const [a, id] of Object.entries(ACT_TOUCH_ID)) { const b = $(id); if (b) b.classList.toggle('t-pulse', a === act && Input.touchMode); }
  },
  update(dt) {
    const st = TUT[this.k], s = this.s; if (!st) return;
    Game.lives = 99; s.t += dt;
    s.moved += Math.hypot(Player.vx, Player.vy) * dt; if (Player.focusing && Math.hypot(Player.vx, Player.vy) > 30) s.focus += dt;
    if (st.tick) st.tick(s, dt);
    this.pulse(s.done > 0 ? null : st.act);
    if (s.done > 0) { if ((s.done -= dt) <= 0) this.next(); return; }
    if (st.done(s) || s.t > 60) { s.done = st.after ? 1.8 : 1; Audio2.sfx('pickup'); FX.text(Player.x, Player.y - 60, '✓', PI_.green, { size: 30, life: 1, imp: true }); }
  },
  draw(ctx) {
    const s = this.s; if (!s || !s.dots) return;
    for (const d of s.dots) { const r = 9 + 2 * Math.sin(Game.rt * 6); ctx.fillStyle = rgbStr(COL.gold); ctx.beginPath(); ctx.arc(ix(d.x), iy(d.y), r, 0, TAU); ctx.fill(); Tele.ring(ctx, ix(d.x), iy(d.y), r + 8, COL.gold, 0.5, [3, 4], 1.5); }
  },
  hud(c, Wc, Hc, B) {
    const st = TUT[this.k], s = this.s; if (!st) return;
    const ok = s.done > 0, y = Input.touchMode && Wc < 640 ? Hc * 0.6 : Math.min(Hc * 0.74, B - 120), cx = Wc / 2;
    const a = Math.min(1, s.t / 0.25);
    c.globalAlpha = a;
    // progress dots
    const n = TUT.length, dw = 14;
    for (let i = 0; i < n; i++) { c.fillStyle = i < this.k || (i === this.k && ok) ? COLS.green || '#60ff9c' : i === this.k ? COLS.cyan : 'rgba(236,231,255,.22)'; c.beginPath(); c.arc(cx - (n - 1) * dw / 2 + i * dw, y - 34, i === this.k ? 4 : 3, 0, TAU); c.fill(); }
    txt(c, st.t.toUpperCase(), cx, y - 46, fontHud(10, 700), ok ? '#60ff9c' : COLS.cyan, 'center', 1.8);
    // the key and a few words
    const words = ok && st.after ? st.after : ok ? 'done' : (typeof st.say === 'function' ? st.say(s) : st.say);
    const cap = ok ? '✓' : st.act ? actCap(st.act) : st.cap ? st.cap() : '';
    c.font = fontSerif(19); const ww = c.measureText(words).width;
    c.font = fontHud(14, 700); const cw = cap ? Math.max(34, c.measureText(cap).width + 24) + 12 : 0;
    const w = cw + ww + 36, h = 50, x0 = cx - w / 2;
    c.fillStyle = 'rgba(10,8,22,.84)'; c.beginPath(); if (c.roundRect) c.roundRect(x0, y - h / 2, w, h, 12); else c.rect(x0, y - h / 2, w, h); c.fill();
    c.strokeStyle = ok ? '#60ff9c' : 'rgba(76,242,255,.5)'; c.lineWidth = 1.5; c.stroke();
    if (cap) { const p = ok ? 1 : 1 + 0.06 * Math.sin(Game.rt * 8); c.save(); c.translate(x0 + 18 + (cw - 12) / 2, y); c.scale(p, p); drawCap(c, cap, 0, 0, 34, ok ? '#60ff9c' : COLS.gold); c.restore(); }
    txt(c, words, x0 + 18 + cw, y + 7, fontSerif(19), ok ? '#60ff9c' : COLS.chalk, 'left');
    if (st.hold && !ok && !Input.touchMode) txt(c, actHow(st.act) === 'hold' ? 'hold it down' : 'press it once', cx, y + h / 2 + 16, fontHud(9.5, 700), COLS.dim, 'center', 1.4);
    else if (st.sub && !ok && Player.n >= 2) txt(c, st.sub, cx, y + h / 2 + 16, fontHud(9.5, 700), COLS.dim, 'center', 1.4);
    if (s.t > 40 && !ok) txt(c, 'moving on in ' + Math.ceil(60 - s.t) + 's', cx, y + h / 2 + 30, fontHud(9.5, 700), COLS.dim, 'center', 1.4);
    c.globalAlpha = 1;
  },
};
