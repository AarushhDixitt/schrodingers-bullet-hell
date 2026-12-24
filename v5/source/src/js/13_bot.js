// ---------- attract mode & autopilot ----------
// Figure 1 on the title page: a real fight that the autopilot plays, with nothing on the record
const Attract = {
  lawT: 0, spawnT: 0, k: 0, want: 1, wantT: 0,
  list: ['blackhole', 'godel', 'zeno', 'planck', 'entangle', 'gravity', 'vacuum', 'superpos', 'duality', 'tunnel', 'zombie', 'coulomb', 'symmetry', 'hubble', 'perpetual'],
  mobs: ['electrons', 'electrons', 'protons', 'muons', 'tachyons', 'physicists', 'positrons', 'triad', 'turret', 'neutrinos', 'atom', 'alphas', 'neutrons', 'higgs'],
  reset() {
    this.lawT = 5; this.spawnT = 1.2; this.wantT = 0; this.k = pick([0, 0, 1, 2, 8]); // the first law is a dramatic one
    for (const g of ['electrons', 'protons', 'electrons']) this.spawn(g);
    Caption.reset();
  },
  // half the size of the figure's window in the arena, and its middle
  view() {
    const f = UI.figView(), z = cam.zoom || 1; if (!f) return { x: Player.x, y: Player.y, w: 420, h: 230 };
    const c = Math.cos(cam.rot), s = Math.sin(cam.rot);
    return { x: cam.x + (f.x * c + f.y * s) / z, y: cam.y + (f.y * c - f.x * s) / z, w: f.hw / z, h: f.hh / z };
  },
  // just inside the edge of the window, so the fight stays in the picture
  spawn(g) {
    const v = this.view(); let p = null;
    for (let i = 0; i < 24; i++) {
      const side = Math.random() < v.w / (v.w + v.h), a = pick([-1, 1]) * rand(0.75, 1), b = rand(-0.9, 0.9);
      const x = v.x + v.w * (side ? a : b), y = v.y + v.h * (side ? b : a), d = Math.hypot(wdx(x - Player.x), wdy(y - Player.y));
      if (x < 60 || y < 60 || x > W - 60 || y > H - 60 || d < 150) continue;
      p = { x, y }; break;
    }
    GROUPS[g].spawn(p || Game.farPoint(260, 80));
  },
  update(dt) {
    if ((this.lawT -= dt) <= 0) {
      const id = this.list[this.k++ % this.list.length]; this.lawT = 15; Anom.set([id]);
      if (!Settings.theme || Settings.theme === 'auto') Theme.chapter(this.k, 4);
      Caption.law(id);
    }
    // enough to fight, but no more than the window can hold
    const v = this.view(), room = clamp(Math.round(v.w * v.h / 6000), 8, 16);
    let near = Game.spawns.length; for (const e of Game.enemies) if (!e.dead && Math.abs(wdx(e.x - v.x)) < v.w + 120 && Math.abs(wdy(e.y - v.y)) < v.h + 120) near++;
    if ((this.spawnT -= dt) <= 0 && near < room && Game.enemies.length < 34) { this.spawnT = rand(0.5, 1.1); this.spawn(pick(this.mobs)); }
    // how many cats it plays with: it changes its mind every few seconds, like anyone
    if ((this.wantT -= dt) <= 0) { this.wantT = rand(4, 8); this.want = weightedPick([1, 2, 3, 4], q => [0, 1.5, 3, 3, v.w < 260 ? 0 : 1.5][q]); }
    Caption.tick();
  },
};

// the line under Figure 1 says what is happening in it
const Caption = {
  seen: null, prio: 0, until: 0, numT: 0, key: '',
  reset() { const S = Game.stats; this.seen = { deaths: S.deaths, survived: S.survived, folds: S.folds, decohered: S.decohered }; this.prio = 0; this.until = 0; this.key = ''; },
  // parts: strings, or [tag or class, text]
  put(key, parts) {
    const p = $('fig-txt'); if (!p || $('scr-title').hidden) return;
    p.replaceChildren(...parts.map(q => typeof q === 'string' ? q : el(q[0] === 'i' ? 'i' : 'b', q[0] === 'i' ? '' : q[0], q[1])));
    if (key !== this.key) { this.key = key; if (p.animate && !matchMedia('(prefers-reduced-motion: reduce)').matches) p.animate([{ opacity: 0 }, { opacity: 1 }], 220); }
  },
  // several ways to say it, longest first: the first one that fits its line (two lines on an upright phone) stays
  say(prio, secs, ...ways) {
    if (Game.rt < this.until && prio < this.prio) return;
    this.prio = prio; this.until = Game.rt + secs;
    for (const w of ways) { this.put(w.join(), w); const c = $('fig-txt').parentNode; if (c.scrollHeight <= c.clientHeight + 2) break; }
  },
  law(id) { const L = LAWS[id], first = s => s.split(/(?<=[.])\s/)[0]; this.say(2, 3.6, ...[L.short, first(L.short), first(L.line), ''].map(s => [L.name + '. ' + s])); },
  hit(who, odds, alive) {
    const end = [' The cat is ', alive ? ['alive', 'alive'] : ['dead', 'dead'], '.'];
    if (odds) this.say(alive ? 3 : 4, 2.8, [who + ' was hit, with ' + odds + ' odds of death.', ...end], ['Hit, with ' + odds + ' odds of death.', ...end]); else this.say(4, 2.8, ['Hit with no copies left.', ...end]);
  },
  tick() {
    const S = Game.stats, P = Player, o = this.seen; if (!o) return;
    const M = P.meas && P.meas.kind === 'hit' ? P.meas : null, who = M && M.b && M.b.name.length < 13 ? M.b.name : 'One cat', odds = M && M.p < 0.999 ? fmtFrac(M.p) : '';
    if (S.deaths > o.deaths) this.hit(who, odds, false);
    else if (S.survived > o.survived) this.hit(who, odds, true);
    else if (S.decohered > o.decohered) this.say(3, 2.6, ['It lost coherence and collapsed into one cat.']);
    else if (S.folds > o.folds) { const k = Game.foldKills; this.say(1, 2.2, [P.foldN + ' cats folded into one' + (k > 1 ? ', taking ' + k + ' enemies with them.' : k ? ', taking an enemy with them.' : '.')]); }
    for (const k in o) o[k] = S[k];
    if (Game.rt < this.until || Game.rt < this.numT) return;
    this.prio = 0; this.numT = Game.rt + 0.3;
    const n = P.dead ? 0 : P.n, m = Game.enemies.filter(e => !e.dead && !e.ghost).length;
    this.put('now', [n > 1 ? 'A cat in superposition, ' : 'A cat in one place, ', ['i', 'n'], '\u00a0=\u00a0' + (n || 1) + (m ? ', against ' + m + (m === 1 ? ' enemy.' : ' enemies.') : '. Nothing left to shoot.')]);
  },
};

const Bot = {
  on: false, mx: 0, my: 0, sawHit: false, dodge: false, wanderA: Math.random() * TAU,
  think(dt) {
    const P = Player, show = Game.mode === 'attract', bold = show ? 0.45 : 1; // on the title it stays in the thick of it
    let fx = 0, fy = 0;
    if (!P.dead) {
      for (let i = 0; i < EB.n; i++) {
        const dx = wdx(P.x - EB.x[i]), dy = wdy(P.y - EB.y[i]);
        const d2 = dx * dx + dy * dy; if (d2 > (300 * bold) ** 2) continue;
        const vx = EB.vx[i], vy = EB.vy[i];
        const approaching = dx * vx + dy * vy > 0;
        if (!approaching && d2 > 70 * 70) continue;
        const sp = Math.hypot(vx, vy) || 1, nx = -vy / sp, ny = vx / sp;
        const side = dx * nx + dy * ny >= 0 ? 1 : -1;
        const w = 9e4 / (d2 + 900), d = Math.sqrt(d2) || 1;
        fx += nx * side * w + dx / d * w * 0.35; fy += ny * side * w + dy / d * w * 0.35;
      }
      for (const e of Game.enemies) {
        if (e.dead || e.ghost) continue;
        const pts = e.bodies || [Game.aimOf(e, P.x, P.y)];
        for (const q of pts) {
          const dx = wdx(P.x - q.x), dy = wdy(P.y - q.y), d2 = dx * dx + dy * dy, Rr = e.boss ? 420 : 240 * bold;
          if (d2 > Rr * Rr) continue;
          const w = (e.boss ? 3.5 : 1.5) * 9e4 / (d2 + 900), d = Math.sqrt(d2) || 1;
          fx += dx / d * w; fy += dy / d * w;
        }
      }
      if (Game.boss && Game.boss.gas) for (const g of Game.boss.gas) { const dx = P.x - g.x, dy = P.y - g.y, d = Math.hypot(dx, dy) || 1; if (d < g.r + 160) { fx += dx / d * 4; fy += dy / d * 4; } }
      for (const h of Holes.list) { const dx = wdx(P.x - h.x), dy = wdy(P.y - h.y), d2 = dx * dx + dy * dy, d = Math.sqrt(d2) || 1, R = 260 + h.L.rh * 5; if (d < R) { const w = 4e5 * h.L.rh / 30 / (d2 + 100); fx += dx / d * w; fy += dy / d * w; } }
      if (!World.wrap) {
        const m = 260;
        if (P.x < m) fx += (m - P.x) * 0.05; if (P.x > W - m) fx -= (P.x - (W - m)) * 0.05;
        if (P.y < m) fy += (m - P.y) * 0.05; if (P.y > H - m) fy -= (P.y - (H - m)) * 0.05;
      }
      const g = Anom.on.gravity; if (g) { const d = LAWS.gravity.DIRS[g.dir]; fx -= d[0] * 3; fy -= d[1] * 3; }
      // stragglers: when a wave drags on with only a few enemies left, go and get them
      if (Game.mode === 'arcade' && Director.phase === 'fight' && Director.t > 25 && Game.enemies.length <= 6) {
        let best = null, bd = 1e12;
        for (const e of Game.enemies) { if (e.dead || e.ghost) continue; const d = (e.x - P.x) ** 2 + (e.y - P.y) ** 2; if (d < bd) { bd = d; best = e; } }
        if (best) { const dx = best.x - P.x, dy = best.y - P.y, d = Math.sqrt(bd) || 1, k = d > 230 ? 2.2 : -1; fx += dx / d * k; fy += dy / d * k; }
      }
      // on the title: circle whatever it is shooting at, close enough to keep it in the picture
      const T = show && Game.aimLock && !Game.aimLock.dead ? Game.aimLock : null;
      if (T) { const dx = wdx(T.x - P.x), dy = wdy(T.y - P.y), d = Math.hypot(dx, dy) || 1, k = clamp((d - 170) / 90, -1, 1.2), t = Math.sin(this.wanderA) > 0 ? 0.8 : -0.8; fx += dx / d * k - dy / d * t; fy += dy / d * k + dx / d * t; }
      const home = show ? 0.0006 : 0.0012; fx += (W / 2 - P.x) * home; fy += (H / 2 - P.y) * home;
      this.wanderA += (Math.random() - 0.5) * dt * 3;
      fx += Math.cos(this.wanderA) * 0.5; fy += Math.sin(this.wanderA) * 0.5;
    }
    const m = Math.hypot(fx, fy); let mx = 0, my = 0;
    if (m > 0.2) { mx = fx / m; my = fy / m; }
    this.mx += (mx - this.mx) * damp(9, dt); this.my += (my - this.my) * damp(9, dt);
    let ox = this.mx, oy = this.my;
    if (cam.rot) { const c = Math.cos(cam.rot), s = Math.sin(cam.rot); const x = ox * c - oy * s; oy = ox * s + oy * c; ox = x; }
    let near = 0;
    for (const e of Game.enemies) { if (e.dead) continue; const dx = wdx(e.x - P.x), dy = wdy(e.y - P.y); if (dx * dx + dy * dy < 270 * 270) near++; }
    const held = P.nq >= 1 && Holes.holding(P, CFG.player.speed * Mods.speed * 0.9);
    if (show) { // on the title it plays like a person: it splits to a plan, folds to hit back, and sees only some hits coming
      const hit = P.nq >= 1 && P.threatened(); if (hit && !this.sawHit) this.dodge = Math.random() < 0.5; this.sawHit = hit;
      const plan = P.nq >= Attract.want && near >= 4 && Math.random() < dt * 0.6;
      return { mx: ox, my: oy, aim: { mode: 'auto' }, split: P.nq < Attract.want && P.coh > 35 && P.splitCd <= 0 && Math.random() < dt * 2.2, fold: P.nq >= 1 && P.foldCd <= 0 && (held || hit && this.dodge || plan || P.coh < 10 && Math.random() < dt * 3), focus: false };
    }
    const split = P.nq < 3 && P.coh > 55 && P.splitCd <= 0 && Math.random() < dt * 1.6;
    const fold = P.nq >= 1 && P.foldCd <= 0 && (held || P.nq >= 2 && (near >= 6 || P.coh < 14) || P.threatened()); // fold-dodge when something is about to hit
    return { mx: ox, my: oy, aim: { mode: 'auto' }, split, fold, focus: false };
  },
};
