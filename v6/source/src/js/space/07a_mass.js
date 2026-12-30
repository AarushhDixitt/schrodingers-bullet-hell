// ---------- mass: every rule for how heavy a thing is and what its weight does ----------
// Every enemy and boss has a mass (def.mass, an electron is 0.6 and a neutron star 20), your cats weigh more the more of them
// there are, and a bullet weighs what its size suggests. Weight decides five things, and all five are here: how hard gravity
// holds a thing, what a black hole gains by swallowing it, how much it stretches near one, how far it bends space, and how
// hard a neutron star, a quasar or a magnetar pulls.
// (In empty space heavy and light fall equally fast. Things here move through drag, where heavier does fall faster.)
//
// Where those masses come from: Mass.of, and nowhere else. The real numbers are too far apart to play with: a neutron star
// is 10^60 electrons. So they are squeezed, by the same rule for all of them, and whatever is heavier in reality is heavier here.
// Up to the heaviest nucleus, 10 times the weight counts for 1.45 times: electron 0.6, muon 1.41, proton 2, lead 4.69. After that comes a
// long way with almost nothing on it, so there it is 1.027 times: a person 9.4, a neutron star 20.
const ME = 9.109e-31, DALTON = 1.6605e-27, SUN = 1.989e30; // what an electron, a twelfth of a carbon atom and the Sun weigh, in kg
const Mass = {
  WEIGHS: { // in kg
    // particles, as measured. No neutrino has ever been weighed: 0.45 eV is the most it can be (KATRIN, 2025)
    neutrino: 8e-37, electron: ME, positron: ME, virtual: ME, quark: 5.9 * ME, muon: 1.884e-28, proton: 1.6726e-27, neutron: 1.6749e-27, alpha: 6.645e-27,
    atom: 7.016 * DALTON, higgs: 2.23e-25, lead: 207.98 * DALTON, // the atom has three electrons, so it is lithium
    twin: 1.6726e-27, mirror: 1.6726e-27, bellpair: 86.91 * DALTON, // entangled pairs, one of the two: a proton each, and for the Bell test rubidium atoms, as in Munich
    logical: 7 * 39.96 * DALTON, // seven calcium ions, the smallest code of its kind that was built
    // people and what stands in a laboratory
    physicist: 70, assistant: 70, friend: 70, postdoc: 70, professor: 70, cooper: 0.01, turret: 200, decoherer: 1000, // a chip of superconductor; a ton of hot gas
    oscillator: 1, slit: 5, apparatus: 300, bell: 500, cyclotron: 4e6, // the cyclotron in Vancouver weighs 4000 tons
    maxwell: 2.4e-22, // a demon that opens a door for single molecules. The pumps that do it in every cell weigh this much
    // the sky. The first four of these are made up, and as heavy as what they are named after or act like: the Moon, the Earth, Jupiter, Saturn's moon Titan
    observer: 7.35e22, die: 5.97e24, laplace: 1.9e27, titan: 1.345e23, darkmatter: 2e24, // the smallest clump of dark matter there should be
    threebody: SUN, magnetar: 1.4 * SUN, neutronstar: 1.4 * SUN, quasar: 1e8 * SUN, // each of the three suns
  },
  UNREAL: { tachyon: 0.8, anchor: 0.8, shade: 6 }, // nobody knows what these would weigh, so this is already what they weigh here
  SMALL: [0.6, 0.16], LARGE: 0.0115, // the powers on both sides of a lead nucleus
  of(id) {
    if (this.UNREAL[id]) return this.UNREAL[id]; const { lead, [id]: kg } = this.WEIGHS;
    return +(this.SMALL[0] * (Math.min(kg, lead) / ME) ** this.SMALL[1] * Math.max(1, kg / lead) ** this.LARGE).toFixed(2);
  },

  PULL: [0.42, 0.25],     // an enemy drifts into a hole at PULL[0] · mass ^ PULL[1] of the hole's pull
  CATS: [0.8, 0.35, 2.2], // the cats together: CATS[0] · n ^ CATS[1], at most CATS[2]
  HOLDS: [16, 20, 0.244],  // a hole of 20 suns holds 16 cats: up close they cannot outrun it and have to fold. Bigger holes hold fewer: 8 at 340 suns, 4 at 6000, 2 at 100,000. One cat always gets away
  HELD: [2.2, 1.08, 400, 0.4], // cats it can hold are pulled HELD[0] times as hard, dragged in at up to HELD[1] + (its radius / HELD[2]) times their
                               // running speed, and dash only HELD[3] times as far: enough near the edge, not from deep inside
  KG: 4,                  // what one cat weighs on the wavefunction panel
  HIGGS: 1.6,             // everything with mass is held this much harder inside a Higgs field
  MEAL: 0.8,              // suns a black hole gains per unit of mass it swallows
  LIGHT: 0.5,             // a fold or a touch throws everything lighter than this only as far as this, or a neutrino would leave the arena
  BITE: 0.4, LOOSE: 2.5,  // an elite loses this share of its health to a hole, then no hole can hold it for this many seconds
  BENDS: 9.5, CROWD: 6,   // from this mass on, a thing visibly bends the space around it, and so do all elites and bosses, whatever they weigh, and this many cats. In reality you would only ever see it near a star, but it is fun
  DEEP: 2.4, GLOW: 0.4,   // a boss's dent is this much wider. And a dent lights up the lines this much, next to a black hole: enough to see them, not enough to hide a bullet
  EACH: 1.5,              // the same for a boss of several bodies. Wider, and the dents of three suns meet in one deep hole in the empty middle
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
  bends: e => (e.mass >= Mass.BENDS || e.boss || e.elite) && Mass.shows(e.def.dense ? 'dense' : 'all'),
  // [x, y, Schwarzschild radius, radius of the body, rim, how much of it there is yet, how far out of round (two numbers), how much it glows] for the grid (see Grid.bend)
  wells(out) {
    if (Settings.gridWarp === false || !this.shows('holes')) return out;
    for (const h of Holes.list) { const k = h.arrive > 0 ? 0 : h.born * (1 - h.fade), rs = h.L.rh * Holes.RS; if (k > 0.01) out.push([h.x, h.y, rs, rs, 26 * rs, k, h.wobX, h.wobY, 1]); }
    const dent = (x, y, m, k, deep = 1) => { const r = this.girth(m) * deep; out.push([x, y, this.schwarz(m) * deep, r, 10 * r, k, 0, 0, this.GLOW * Math.min(1, 60 / r) ** 2]); }; // wide ones move the lines further, which would make them brighter
    for (const e of Game.enemies) if (!e.dead && this.bends(e)) for (const o of e.bodies || [e]) dent(o.x, o.y, e.mass, Math.min(1, e.t * 1.5), e.bodies ? this.EACH : e.boss ? this.DEEP : 1); // three suns, three dents
    if (!Player.dead && Player.n >= this.CROWD && this.shows('all')) dent(Player.x, Player.y, Player.n, 1);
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
