// ---------- mass: every rule for how heavy a thing is and what its weight does ----------
// Every enemy has a mass (def.mass, an electron is 0.6 and a neutron star 30), your cats weigh more the more of them there
// are, and a bullet weighs what its size suggests. Weight decides four things, and all four are here: how hard gravity
// holds a thing, what a black hole gains by swallowing it, how much it stretches near one, and how far it bends space.
// (In empty space heavy and light fall equally fast. Things here move through drag, where heavier does fall faster.)
const Mass = {
  PULL: [0.42, 0.25],     // an enemy drifts into a hole at PULL[0] · mass ^ PULL[1] of the hole's pull
  CATS: [0.8, 0.35, 2.2], // the cats together: CATS[0] · n ^ CATS[1], at most CATS[2]
  HIGGS: 1.6,             // everything with mass is held this much harder inside a Higgs field
  MEAL: 1.2,              // suns a black hole gains per unit of mass it swallows
  BITE: 0.4, LOOSE: 2.5,  // an elite loses this share of its health to a hole, then no hole can hold it for this many seconds
  BENDS: 6,               // from this mass on, a thing visibly bends the space around it

  // pull on an enemy. Things that are slow to change course (low drag) would fall much faster under the same force,
  // so drag is divided out: how fast something falls is decided by its mass and nothing else
  enemy: (e, drag = e.drag || 1.5) => e.loose > 0 ? 0 : Mass.PULL[0] * e.mass ** Mass.PULL[1] * drag / 1.5,
  cats: n => Math.min(Mass.CATS[2], Mass.CATS[0] * n ** Mass.CATS[1]),
  bullet: r => clamp(0.4 + 0.6 * r / 7, 0.7, 1.8),

  // how much a thing at (x, y) is stretched toward the nearest hole: 1 far away, up to 1.9 at the horizon
  tide(x, y) {
    let s = 0, a = 0;
    for (const h of Holes.list) {
      if (h.arrive > 0) continue;
      const dx = wdx(h.x - x), dy = wdy(h.y - y), f = (4 * h.L.rh) ** 2 / (dx * dx + dy * dy + 1) * 0.3 * h.born * (1 - h.fade);
      if (f > s) { s = f; a = Math.atan2(dy, dx); }
    }
    return s > 0.04 ? [1 + Math.min(0.9, s), a] : null;
  },
  // draw something at (x, y) stretched by the tide there: longer toward the hole, thinner across
  stretched(ctx, x, y, wx, wy, draw) {
    const t = Holes.list.length ? this.tide(wx, wy) : null; if (!t) { draw(); return; }
    ctx.save(); ctx.translate(x, y); ctx.rotate(t[1]); ctx.scale(t[0], 1 / Math.sqrt(t[0])); ctx.rotate(-t[1]); ctx.translate(-x, -y); draw(); ctx.restore();
  },

  // ----- bending space: a dent in the grid, and a lens over the picture -----
  // the setting: 'all' everything heavy, 'holes' black holes only, 'off' nothing
  wells(out) { // [x, y, radius, depth] for the grid
    if (Settings.gridWarp === false || Settings.bend === 'off') return out;
    for (const h of Holes.list) { const k = h.arrive > 0 ? 0 : h.born * (1 - h.fade); if (k > 0.01) out.push([h.x, h.y, h.L.rh * (4.2 + 0.9 * h.L.cls), 0.82 * k]); }
    if (Settings.bend === 'holes') return out;
    const dent = (x, y, m, k) => { if (m >= this.BENDS) out.push([x, y, 26 * m ** 0.4, 0.62 * k]); };
    for (const e of Game.enemies) if (!e.dead) dent(e.x, e.y, e.mass, Math.min(1, e.t * 1.5));
    if (!Player.dead) dent(Player.x, Player.y, Player.n, 1);
    return out;
  },
  // lenses for the picture: black holes first, then the heaviest things in view. Bosses and cats only dent the grid: a lens
  // moves what you see behind it, and the bullets around those two have to be drawn where they really are
  lenses(list) {
    if (Settings.bend === 'off') list = [];
    else if (Settings.bend === 'holes') list = list.filter(l => l.hz > 0);
    const heavy = [];
    for (const e of Game.enemies) {
      const own = e.def.lens; if (e.dead || e.boss || !(own || e.mass >= this.BENDS && Settings.bend === 'all')) continue;
      const [x, y] = worldToScene(ix(e.x), iy(e.y)), z = cam.zoom * Math.min(1, e.t * 1.5), pad = 200 * cam.zoom;
      if (x > -pad && y > -pad && x < R.sw + pad && y < R.sh + pad) heavy.push({ x, y, e: (own || Math.min(e.r * 0.85, 9 * e.mass ** 0.4)) * z, hz: own ? 0 : -e.r * z });
    }
    return list.concat(heavy.sort((a, b) => b.e - a.e)).slice(0, LENSES);
  },
};
