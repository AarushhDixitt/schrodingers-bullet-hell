// ---------- the tutorial: learn by doing ----------
// One new idea per step. It says what to do and why in one line each, waits until you have done it (what needs practice, twice: first with nothing
// at stake, then for real), then says what just happened. That stays on screen, with nothing flying around, until you press Next.
// Nobody is pushed along: there is no clock, only a Skip button that appears when a step takes long.
const moveCap = () => Input.touchMode ? '' : Input.padActive ? 'L stick' : ['up', 'left', 'down', 'right'].map(a => CAP((Input.binds[a] || [])[0] || '?')).join(' ');
const NUM = ['zero', 'one', 'two', 'three', 'four'];
const again4 = () => { Player.splitCd = 0; Player.foldCd = 0; Player.coh = CFG.coh.max; }; // you need cats first: make that easy
const missed = () => Game.stats.survived;
const TUT = [
  { t: 'Move', cap: moveCap, say: () => Input.touchMode ? 'Drag on the left side to move.' : 'Move.', why: () => 'Collect the ' + (NUM[Tutorial.s.dots.length] || 'last') + (Tutorial.s.dots.length === 1 ? ' gold dot that is left.' : ' gold dots.'),
    setup(s) { s.dots = [0, 1, 2].map(k => { const a = k / 3 * TAU + rand(-0.4, 0.4); return { x: clamp(Player.x + Math.cos(a) * 300, 80, W - 80), y: clamp(Player.y + Math.sin(a) * 240, 80, H - 80) }; }); },
    tick(s) { for (let i = s.dots.length - 1; i >= 0; i--) if (Math.hypot(wdx(s.dots[i].x - Player.x), wdy(s.dots[i].y - Player.y)) < 44) { FX.ring(s.dots[i].x, s.dots[i].y, 6, 50, 0.4, PI_.gold, 3); s.dots.splice(i, 1); Audio2.sfx('pickup'); } },
    done: s => !s.dots.length, after: 'That’s you.', more: 'Not being where the bullets are is most of the game.' },
  { t: 'Shoot', cap: () => Input.touchMode ? '' : Input.padActive ? 'R stick' : 'Mouse', say: () => Input.touchMode ? 'You aim and fire on your own.' : 'Aim. You fire on your own.', why: () => 'Clear the electrons.',
    setup: () => GROUPS.electrons.spawn(Game.farPoint(380, 200)), done: s => s.t > 1 && !Game.enemies.length && !Game.spawns.length,
    after: 'Gone.', more: () => Input.touchMode ? 'You never have to press anything to shoot. To aim yourself, drag on the right side.' : 'You never have to press anything to shoot, so you can think about moving.' },
  { t: 'Split', act: 'split', say: () => Player.n < 2 ? 'Split into two cats.' : 'And again: four cats.', why: () => Player.n < 2 ? 'You are a quantum cat. You can be in more than one place.' : 'Every split doubles you.',
    tick() { Player.coh = Math.max(Player.coh, CFG.coh.max * 0.8); }, done: () => Player.n >= 4, after: 'All four are you.', more: 'They move together, and every one of them shoots.' },
  { t: 'Get hit', act: () => Player.n < 2 && 'split', say: s => s.hurt ? 'Wait and see…' : Player.n < 2 ? 'Split first.' : 'Let the red bullet touch a cat.', why: s => s.hurt ? 'The dice decide if it was you.' : Player.n < 2 ? 'You need more than one cat for this.' : 'On purpose, just this once. Stand still.', look: 'hudPsi',
    setup(s) { s.shot = 3; s.surv = missed(); },
    tick(s, dt) {
      Player.coh = Math.max(Player.coh, CFG.coh.max * 0.8); if (Player.n < 2) Player.splitCd = 0;
      const M = Player.meas; if (missed() > s.surv) { s.surv = missed(); if (M && M.n >= 2) { s.hurt = true; s.n = M.n; } }
      if (s.hurt || Player.n < 2) return;
      for (let i = 0; i < EB.n; i++) { // it finds a cat even if you walk away
        let c = null, d = 1e9; for (const b of Player.branches) { const e = Math.hypot(b.px - EB.x[i], b.py - EB.y[i]); if (e < d) { d = e; c = b; } }
        EB.vx[i] = (c.px - EB.x[i]) / d * 120; EB.vy[i] = (c.py - EB.y[i]) / d * 120;
      }
      if (!EB.n && (s.shot -= dt) <= 0) { const b = Player.branches[0], a = Math.atan2(b.py - Player.y, b.px - Player.x), x = b.px + Math.cos(a) * 300, y = b.py + Math.sin(a) * 300; Bullets.fire(x, y, -Math.cos(a) * 110, -Math.sin(a) * 110, { col: PI_.red, r: 11, life: 8 }); }
    },
    done: s => s.hurt && !Player.meas, after: s => `With ${s.n} cats, the chance to die was 1 in ${s.n}.`, more: 'You lived, and lost only that cat. The panel in the corner always shows your odds. Alone, every hit kills.' },
  { t: 'Coherence', act: () => Tutorial.s.full ? null : 'split', say: s => s.full ? 'Now watch the bar in the corner.' : 'Split into four again.', why: s => s.full ? 'Being many cats uses up coherence. Let it run out this time.' : 'More cats, better odds. So why not stay split forever?', look: 'hudPsi',
    setup(s) { s.full = false; s.d0 = Game.stats.decohered; },
    tick(s, dt) {
      if (Game.stats.decohered > s.d0) return;
      if (!s.full) { if (Player.n < 2) Player.splitCd = 0; Player.coh = CFG.coh.max; s.full = Player.n >= 4; } else if (Player.n < 2) s.full = false; else Player.coh -= 7 * dt; // a little faster than in a run, so you don't wait
    },
    done: s => Game.stats.decohered > s.d0 && !Player.meas, after: 'Empty: you are pushed back to one cat, picked at random.', more: 'It comes back by itself while you are one cat.' },
  { t: 'Fold', act: () => Player.n < 2 ? 'split' : 'fold', say: s => Player.n < 2 ? (s.n ? 'Split once more.' : 'Split.') : s.n ? 'Fold with enemies close.' : 'Fold before the bar is empty.', why: s => Player.n < 2 ? (s.n ? 'This time you get company.' : 'Now you will do it better than the empty bar does.') : s.n ? 'Let them come to you.' : 'All your cats come back together into one, when you want it.', look: 'hudPsi',
    setup(s) { s.folds = Game.stats.folds; s.n = 0; s.ring = false; },
    tick(s) {
      if (Game.stats.folds > s.folds) { s.folds = Game.stats.folds; s.n++; }
      if (Player.n < 2) again4(); else Player.coh = clamp(Player.coh, CFG.coh.max * 0.08, CFG.coh.max * 0.3); // low and draining, but never quite empty
      if (s.n === 1 && !s.ring && Player.n >= 2) { s.ring = true; for (let k = 0; k < 8; k++) { const a = k / 8 * TAU; Game.queueSpawn('electron', Player.x + Math.cos(a) * 190, Player.y + Math.sin(a) * 190, k * 0.04); } }
    },
    done: s => s.n >= 2, after: 'A fold blasts what is close and gives some coherence back.', more: 'Split, shoot, fold, split again. The more cats you fold, the bigger the blast.' },
  { t: 'Choose where you land', act: () => Player.n < 4 ? 'split' : 'fold', mark: 2, say: s => Player.n < 4 ? 'Split into four.' : 'Steer ' + (s.dir > 0 ? 'right' : 'left') + ' and fold.', why: s => Player.n < 4 ? 'There are four places you could end up.' : s.bad ? 'That was the middle. Keep steering while you press fold.' : 'You become the cat you steer toward. Four small corners mark it.',
    setup(s) { s.folds = Game.stats.folds; s.dir = 1; s.n = 0; },
    tick(s) {
      if (Player.n < 4) again4(); else Player.coh = Math.max(Player.coh, CFG.coh.max * 0.6);
      if (Game.stats.folds > s.folds) { s.folds = Game.stats.folds; if (Player.foldTo.x * s.dir > 8) { s.n++; s.dir = -s.dir; s.bad = false; FX.text(Player.x, Player.y - 40, '✓', PI_.green, { size: 24, life: 0.8, imp: true }); } else s.bad = true; }
    },
    done: s => s.n >= 2, after: 'You always land on the cat in the corners.', more: 'If you don’t steer, you land in the middle. So a fold is also a small jump.' },
  { t: 'Fold to dodge', act: () => Player.n < 2 ? 'split' : 'fold', mark: 2, say: s => Player.n < 2 ? 'Split first.' : s.near ? 'Fold now!' : 'Wait for the wall to come close…', why: s => Player.n < 2 ? 'You can only fold when you are more than one.' : s.bad || (s.n ? 'Once more, at full speed.' : 'Nothing can touch you while you fold.'),
    setup(s) { s.wall = 3; s.folds = Game.stats.folds; s.surv = missed(); s.n = 0; s.bad = ''; },
    tick(s, dt) {
      if (Player.n < 2) again4(); Player.coh = Math.max(Player.coh, CFG.coh.max * 0.6);
      const sp = s.n ? 170 : 130; let gap = 1e9; for (let i = 0; i < EB.n; i++) for (const b of Player.branches) { const d = b.py - EB.y[i]; if (d > -10 && Math.abs(EB.x[i] - b.px) < 60) gap = Math.min(gap, d); }
      s.near = gap < sp * 0.55; if (s.near && !s.n && Player.n > 1 && Player.folding <= 0) Game.slowmo(0.06, 0.4); // the first one comes in slow motion
      if (Game.stats.folds > s.folds) { s.folds = Game.stats.folds; if (s.at < 110) { s.n++; s.bad = ''; s.wall = Math.min(s.wall, 2.5); FX.text(Player.x, Player.y - 40, '✓', PI_.green, { size: 24, life: 0.8, imp: true }); } else s.bad = 'Too early. Let it come closer.'; }
      if (Player.folding <= 0) s.at = gap; // how close it was when you pressed
      if (missed() > s.surv) { s.surv = missed(); s.bad = 'Too late. Fold a bit sooner.'; }
      if (Player.n < 2) s.wall = Math.max(s.wall, 1.2); else if ((s.wall -= dt) <= 0) { s.wall = 5; for (let k = 0; k < 30; k++) Bullets.fire(Player.x - 750 + k * 52, Player.y - 430, 0, sp, { col: PI_.red, r: 8, life: 9 }); }
    },
    done: s => s.n >= 2, after: 'Right through it.', more: 'Fold at the very last moment and it is a perfect fold. The later you dare, the harder it hits.' },
  { t: 'Focus', act: 'focus', hold: true, say: s => s.focus < 1 ? 'Move slowly.' : 'Slip through the gap.', why: s => s.bad || (s.focus < 1 ? 'Your cats pull together, and a dot shows the only part of you that can be hit.' : 'Only the dot has to fit, not the whole cat.'),
    setup(s) { s.wall = 1; s.n = 0; s.w = null; s.bad = ''; },
    tick(s, dt) {
      Player.coh = Math.max(Player.coh, CFG.coh.max * 0.6); if (s.focus < 1) return;
      if (s.w && Player.y < s.w.y0 + 190 * (s.t - s.w.t) - 60) { if (missed() === s.w.surv) { s.n++; s.bad = ''; } else s.bad = 'It hit you. Line the dot up with the gap first.'; s.w = null; s.wall = 0.8; }
      if (!s.w && (s.wall -= dt) <= 0) {
        s.w = { t: s.t, y0: Player.y - 480, surv: missed() }; const gx = Player.x + (rand() < 0.5 ? -1 : 1) * rand(40, 110), half = Player.n > 1 ? 70 : 40;
        for (let k = 0; k < 40; k++) { const x = Player.x - 800 + k * 40; if (Math.abs(x - gx) < half) continue; Bullets.fire(x, s.w.y0, 0, 190, { col: PI_.red, r: 7, life: 8 }); }
      }
    },
    done: s => s.n >= 2, after: 'Bullets may brush your ears. Only the dot counts.', more: 'Focus when it gets tight, let go when you need to get away.' },
  { t: 'Sprint', act: 'dash', hold: true, say: () => 'Outrun the wave.', why: () => 'You run faster, but it uses coherence.',
    setup(s) { s.wave = 2.5; s.d0 = Game.stats.dashes || 0; s.spr = 0; },
    tick(s, dt) {
      if (Player.sprinting) s.spr += dt; Player.coh = Math.max(Player.coh, CFG.coh.max * 0.3);
      if ((s.wave -= dt) <= 0) { s.wave = 6; const d = Player.x > W / 2 ? -1 : 1, x0 = Player.x - 520 * d; for (let k = 0; k < 30; k++) Bullets.fire(x0 - (k % 2) * 30 * d, Player.y - 700 + k * 48, 120 * d, 0, { col: PI_.violet, r: 9, life: 14 }); }
    },
    done: s => s.spr > 0.9 || (Game.stats.dashes || 0) > s.d0 + 2, after: () => actHow('dash') === 'hold' ? 'Hold to sprint. A quick tap is a dash.' : 'Press again to stop sprinting.', more: 'It does not protect you. Only a fold does.' },
  { t: 'All together', say: () => 'Clear them any way you like.', why: s => s.t < s.sad ? 'That hit you while you were alone. In a real run you would be dead.' : 'Split to shoot more, fold when the bar is low or something is about to hit.', mark: 1,
    setup(s) { s.sad = 0; s.surv = missed(); s.wait = 2; },
    tick(s, dt) {
      if (missed() > s.surv) { s.surv = missed(); if (Player.meas && Player.meas.n < 2) s.sad = s.t + 5; }
      if (s.wait > 0 && (s.wait -= dt) <= 0) { GROUPS.electrons.spawn(Game.farPoint(380, 200)); GROUPS.protons.spawn(Game.farPoint(380, 200)); }
    },
    done: s => s.wait <= 0 && !Game.enemies.length && !Game.spawns.length, after: 'That’s all you need.',
    more: () => (Input.touchMode ? 'The pause button' : Input.padActive ? PAD_NAMES[Input.pads.pause[0]] : CAP((Input.binds.pause || [])[0] || 'Escape')) + ' pauses, and tells you what is going on at any moment.' },
];

const Tutorial = {
  k: 0, s: null, key: '', top: 0, // top: where the box begins on the screen, for the camera
  start() { this.k = -1; Game.lives = 99; this.next(); },
  next(again) {
    if (!again) this.k++;
    const st = TUT[this.k];
    if (!st) { this.finish(); return; }
    if (this.k > 0) this.clear();
    this.s = { t: 0, focus: 0, done: false };
    if (st.setup) st.setup(this.s);
    Audio2.sfx('choose');
  },
  clear() { Bullets.clear(); for (const e of Game.enemies) e.dead = true; Game.enemies = []; Game.spawns = []; },
  finish() {
    Save.d.tut = true; Ach.unlock('tutorial', true); Save.write();
    this.pulse(null);
    Game.banner('ORIENTATION COMPLETE', 'Open the box when you are ready.', 3); Audio2.sfx('clear');
    Game.later(3600, () => { UI.toTitle(); UI.note('Tutorial done', 'Start with High School or Undergrad if you are new to bullet hells.'); });
    this.k = TUT.length;
  },
  // Next (or Skip, once a step takes long): Enter, Y on a controller, or the button
  slow() { return this.s.t > 45; },
  press() { if (TUT[this.k] && Game.mode === 'tutorial' && Game.state === 'playing' && (this.s.done || this.slow())) this.next(); },
  repeat() { if (TUT[this.k] && Game.mode === 'tutorial' && Game.state === 'playing' && this.s.done) this.next(true); },
  act() { const st = TUT[this.k], a = st && !this.s.done && st.act; return typeof a === 'function' ? a() || null : a || null; },
  // the corners on the cat you would land on: not before the step that explains them (0), then clear (2) or as in a run (1)
  marks() { const st = TUT[this.k]; return st ? st.mark || (this.k > TUT.findIndex(x => x.mark) ? 1 : 0) : 1; },
  // on touch, the button for this step pulses
  pulse(act) {
    for (const [a, id] of Object.entries(ACT_TOUCH_ID)) { const b = $(id); if (b) b.classList.toggle('t-pulse', a === act && Input.touchMode); }
  },
  update(dt) {
    const st = TUT[this.k], s = this.s; if (!st) return;
    Game.lives = 99; s.t += dt; this.pulse(this.act());
    if (Input.edges.has('padY')) { Input.edges.delete('padY'); this.press(); return; }
    if (s.done) return; // nothing happens until you press Next
    if (Player.focusing && Math.hypot(Player.vx, Player.vy) > 30) s.focus += dt;
    if (st.tick) st.tick(s, dt);
    if (st.done(s)) { s.done = true; this.clear(); Audio2.sfx('pickup'); FX.text(Player.x, Player.y - 60, '✓', PI_.green, { size: 30, life: 1, imp: true }); }
  },
  draw(ctx) {
    const s = this.s, st = TUT[this.k]; if (!s || !st) return;
    for (const d of s.dots || []) { const r = 9 + 2 * Math.sin(Game.rt * 6); ctx.fillStyle = rgbStr(COL.gold); ctx.beginPath(); ctx.arc(ix(d.x), iy(d.y), r, 0, TAU); ctx.fill(); Tele.ring(ctx, ix(d.x), iy(d.y), r + 8, COL.gold, 0.5, [3, 4], 1.5); }
    if (s.dir && !s.done && Player.n >= 4) { // which way to steer
      const x = ix(Player.x) + s.dir * (135 + 8 * Math.sin(Game.rt * 5)), y = iy(Player.y), k = s.dir * 13;
      ctx.strokeStyle = rgbStr(COL.gold); ctx.lineWidth = 3; ctx.lineCap = ctx.lineJoin = 'round'; ctx.beginPath(); ctx.moveTo(x - k * 2.2, y); ctx.lineTo(x, y); ctx.moveTo(x - k, y - 12); ctx.lineTo(x, y); ctx.lineTo(x - k, y + 12); ctx.stroke(); ctx.lineCap = 'butt'; ctx.lineJoin = 'miter';
    }
  },
  // a slow ring around the part of the HUD this step is about
  hud(c) {
    const st = TUT[this.k], b = st && st.look && HUDBOX[st.look]; if (!b) return;
    const S = HUD_S, p = 5 + 2 * Math.sin(Game.rt * 4); c.strokeStyle = COLS.gold; c.lineWidth = 2; c.globalAlpha = 0.65 + 0.25 * Math.sin(Game.rt * 4);
    c.beginPath(); if (c.roundRect) c.roundRect(b.x / S - p, b.y / S - p, b.w / S + 2 * p, b.h / S + 2 * p, 10); else c.rect(b.x / S - p, b.y / S - p, b.w / S + 2 * p, b.h / S + 2 * p); c.stroke(); c.globalAlpha = 1;
  },
  // the box with the words: real page text, so it wraps, follows the text size and has real buttons
  box() {
    const st = TUT[this.k], s = this.s, on = Game.mode === 'tutorial' && Game.state === 'playing' && !!st, el = $('tut');
    if (el.hidden === on) { el.hidden = !on; this.key = ''; }
    if (!on) return;
    const T = f => typeof f === 'function' ? f(s) : f || '', act = this.act(), ok = s.done;
    const say = T(ok ? st.after : st.say), why = T(ok ? st.more : st.why), cap = ok ? '' : act ? actCap(act) : st.cap ? st.cap() : '', nextCap = Input.touchMode ? '' : Input.padActive ? 'Y' : 'Enter';
    const how = st.hold && !ok && cap ? (actHow(act) === 'hold' ? 'hold' : 'press') : '', skip = !ok && this.slow();
    const key = [this.k, ok, say, why, cap, nextCap, skip].join('|'); if (key === this.key) return; this.key = key;
    el.classList.toggle('ok', ok); $('tut-name').textContent = st.t;
    $('tut-dots').replaceChildren(...TUT.map((_, i) => { const d = document.createElement('i'); d.className = i < this.k || (i === this.k && ok) ? 'ok' : i === this.k ? 'on' : ''; return d; }));
    $('tut-cap').hidden = !cap; $('tut-cap').textContent = cap; $('tut-how').textContent = how; $('tut-say').textContent = say; $('tut-why').textContent = why;
    $('tut-b').hidden = !ok && !skip; $('tut-again').hidden = !ok; $('tut-nt').textContent = skip ? 'Skip this one' : this.k === TUT.length - 1 ? 'Finish' : 'Next';
    $('tut-nk').hidden = !nextCap; $('tut-nk').textContent = nextCap; this.top = el.getBoundingClientRect().top;
  },
};
