// ---------- mass: every rule for how heavy a thing is and what its weight does ----------
// Every enemy has a mass (def.mass, an electron is 0.6 and a neutron star 30), your cats weigh more the more of them there
// are, and a bullet weighs what its size suggests. Weight decides five things, and all five are here: how hard gravity
// holds a thing, what a black hole gains by swallowing it, how much it stretches near one, how far it bends space, and how
// hard a neutron star, a quasar or a magnetar pulls.
// (In empty space heavy and light fall equally fast. Things here move through drag, where heavier does fall faster.)
const Mass = {
  PULL: [0.42, 0.25],     // an enemy drifts into a hole at PULL[0] · mass ^ PULL[1] of the hole's pull
  CATS: [0.8, 0.35, 2.2], // the cats together: CATS[0] · n ^ CATS[1], at most CATS[2]
  HOLDS: [16, 20, 0.244],  // a hole of 20 suns holds 16 cats: up close they cannot outrun it and have to fold. Bigger holes hold fewer: 8 at 340 suns, 4 at 6000, 2 at 100,000. One cat always gets away
  HELD: [2.2, 1.08, 400, 0.4], // cats it can hold are pulled HELD[0] times as hard, dragged in at up to HELD[1] + (its radius / HELD[2]) times their
                               // running speed, and dash only HELD[3] times as far: enough near the edge, not from deep inside
  KG: 4,                  // what one cat weighs on the wavefunction panel
  HIGGS: 1.6,             // everything with mass is held this much harder inside a Higgs field
  MEAL: 1.2,              // suns a black hole gains per unit of mass it swallows
  BITE: 0.4, LOOSE: 2.5,  // an elite loses this share of its health to a hole, then no hole can hold it for this many seconds
  BENDS: 6,               // from this mass on, a thing visibly bends the space around it
  TUG: [8e5, 1.5e5],      // what a dense star pulls with per unit of its mass: on cats, on enemies. Your shots are light, and bend as light does
  TURN: 2e4, NEAR: 240,   // ... and how hard it turns enemy bullets, which only happens this close to it

  // pull on an enemy. Things that are slow to change course (low drag) would fall much faster under the same force,
  // so drag is divided out: how fast something falls is decided by its mass and nothing else
  enemy: (e, drag = e.drag || 1.5) => e.loose > 0 ? 0 : Mass.PULL[0] * e.mass ** Mass.PULL[1] * drag / 1.5,
  cats: n => Math.min(Mass.CATS[2], Mass.CATS[0] * n ** Mass.CATS[1]),
  holds: M => Math.max(2, Mass.HOLDS[0] * (Mass.HOLDS[1] / M) ** Mass.HOLDS[2]), // the number of cats this hole can hold
  outruns: n => (n < 2 ? Infinity : Mass.HOLDS[1] * (Mass.HOLDS[0] / n) ** (1 / Mass.HOLDS[2])), // ... and the other way round: n cats can outrun any hole lighter than this
  bullet: r => clamp(0.4 + 0.6 * r / 7, 0.7, 1.8),

  // neutron stars, quasars and magnetars (def.dense) pull too, by their mass, but they hold and swallow nothing: a cat always runs
  // faster than it is dragged (see Player.move). Enemy bullets keep their speed and only turn, so their patterns stay readable
  far: m => 139 * Math.sqrt(m), // how far the pull reaches
  girth: m => 13 * m ** 0.4,    // how large a thing of that mass is in the grid,
  schwarz: m => 0.36 * Mass.girth(m), // and its 2GM/c²: as compact as a neutron star, far more than it should be, or you would see nothing
  star: {
    acc(s, x, y, k, o, w) { const g = Mass.TUG[k]; if (g) pullTo(o, x, y, s.x, s.y, w * g * s.mass * Gravity.factor(Mass.schwarz(s.mass), Math.max(s.r, Math.hypot(wdx(x - s.x), wdy(y - s.y)))), 2500, Mass.far(s.mass)); },
    fly(s, x, y, k, v, w, dt) { return k === K_PB ? Gravity.shine(x, y, v, dt, [s.x, s.y, Mass.schwarz(s.mass), s.r]) : 1; },
    bend(s, x, y, o) { pullTo(o, x, y, s.x, s.y, Mass.TURN * s.mass, 2500, Mass.NEAR); },
  },

  // how much a thing at (x, y) is stretched toward the nearest hole: 1 far away, up to 1.9 at the horizon
  tide(x, y) {
    let s = 0, a = 0;
    for (const h of Holes.list) {
      if (h.arrive > 0) continue;
      const dx = wdx(h.x - x), dy = wdy(h.y - y), f = 12 * (h.L.rh / Math.sqrt(dx * dx + dy * dy + 1)) ** 3 * h.born * (1 - h.fade); // tides grow as 1 / r³
      if (f > s) { s = f; a = Math.atan2(dy, dx); }
    }
    return s > 0.04 ? [1 + Math.min(0.9, s), a] : null;
  },
  // draw something at (x, y) stretched by the tide there: longer toward the hole, thinner across
  stretched(ctx, x, y, wx, wy, draw) {
    const t = Holes.list.length && this.shows('holes') ? this.tide(wx, wy) : null; if (!t) { draw(); return; }
    ctx.save(); ctx.translate(x, y); ctx.rotate(t[1]); ctx.scale(t[0], 1 / Math.sqrt(t[0])); ctx.rotate(-t[1]); ctx.translate(-x, -y); draw(); ctx.restore();
  },

  // ----- bending space: a dent in the grid, and a lens over the picture -----
  // the setting picks how much of it you see: 'off' nothing, 'holes' black holes, 'dense' also neutron stars and the like (def.dense),
  // 'all' everything heavy. Dark matter (def.lens) always bends what is around it, since that is the only way to find it
  SHOWS: { off: 0, holes: 1, dense: 2, all: 3 },
  shows: what => (Mass.SHOWS[Settings.bend] ?? 3) >= Mass.SHOWS[what],
  bends: e => e.mass >= Mass.BENDS && Mass.shows(e.def.dense ? 'dense' : 'all'),
  // [x, y, Schwarzschild radius, radius of the body, rim, how much of it there is yet, how far out of round (two numbers)] for the grid (see Grid.bend)
  wells(out) {
    if (Settings.gridWarp === false || !this.shows('holes')) return out;
    for (const h of Holes.list) { const k = h.arrive > 0 ? 0 : h.born * (1 - h.fade), rs = h.L.rh * Holes.RS; if (k > 0.01) out.push([h.x, h.y, rs, rs, 26 * rs, k, h.wobX, h.wobY]); }
    const dent = (x, y, m, k) => { const r = this.girth(m); out.push([x, y, this.schwarz(m), r, 10 * r, k, 0, 0]); };
    for (const e of Game.enemies) if (!e.dead && this.bends(e)) for (const o of e.bodies || [e]) dent(o.x, o.y, e.bodies ? e.mass * 0.6 : e.mass, Math.min(1, e.t * 1.5)); // three suns, three dents
    if (!Player.dead && Player.n >= this.BENDS && this.shows('all')) dent(Player.x, Player.y, Player.n, 1);
    return out;
  },
  // lenses for the picture, the heaviest things in view (black holes have their own: see Holes.post). Bosses and cats only dent the grid: a lens
  // moves what you see behind it, and the bullets around those two have to be drawn where they really are
  lenses(list) {
    if (!this.shows('dense')) list = []; // wormholes and the like come with the stars
    const heavy = [];
    for (const e of Game.enemies) {
      const own = e.def.lens; if (e.dead || e.boss || !(own || this.bends(e))) continue;
      const [x, y] = worldToScene(ix(e.x), iy(e.y)), z = cam.zoom * Math.min(1, e.t * 1.5), pad = 200 * cam.zoom;
      if (x > -pad && y > -pad && x < R.sw + pad && y < R.sh + pad) heavy.push({ x, y, e: (own || Math.min(e.r * 0.85, 9 * e.mass ** 0.4)) * z, hz: own ? 0 : -e.r * z });
    }
    return list.concat(heavy.sort((a, b) => b.e - a.e)).slice(0, LENSES);
  },
};
