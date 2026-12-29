// ---------- continue a run: the run is written down at the start of every wave, so closing the page does not lose it ----------
// Kept in its own key ('qcat:run'), one run at a time. A programme is written down at the map instead, between rooms.
// Every cat lost after that is taken off the saved lives too, so closing the page in the middle of a wave cannot win one back.
// `now` is how the run stood when it was last paused or left: if it is never continued, that is what goes on the record.
const RunSave = {
  V: 1, sn: null, mine: false, // mine: the saved run is the one being played
  pack(st) { return Object.assign({}, st, { shapes: [...st.shapes] }); },
  unpack(o) { const st = Object.assign(Game.freshStats(), JSON.parse(JSON.stringify(o || {}))); st.shapes = new Set(st.shapes); return st; },
  cats() { return Lineage.run ? [...Lineage.run] : []; },
  // called as a wave starts (def: its definition, so the laws and the boss are the same ones afterwards) or as the map opens
  take(n, def) {
    if (!Game.runActive || !Game.counts()) return;
    const G = Game, P = Player, alive = !P.dead && P.branches.length;
    this.mine = true;
    this.sn = {
      v: this.V, at: Date.now(), n, def: def || null, variant: G.variant, diff: G.diffId, daily: G.daily,
      score: G.score, mult: G.mult, lives: G.lives, nextLife: isFinite(G.nextLife) ? G.nextLife : null, dropPity: G.dropPity, expCh: G.expCh, exp: G.exp, stats: this.pack(G.stats),
      mods: { perks: Mods.perks, school: Mods.school, spec: Mods.spec, immortal: Mods.immortal, funded: Mods.funded, grants: Mods.grants }, lastBoss: Director.lastBoss, cats: this.cats(), back: [...Lineage.returned], toasts: [...G.toasts], seeds: Seeded.counts(),
      cat: { name: P.name, coh: P.coh, nq: alive ? P.nq : 0, boost: P.boost, boostQ: P.boostQ, pierce: P.pierce, fridge: P.fridge, echo: P.echo, shield: P.shield, fate: P.fate, rerolls: P.rerolls, evid: P.evid,
        all: alive ? P.branches.map(b => [b.bits, b.re, b.im, b.name]) : [], drones: P.ghosts.filter(g => g.drone) },
      prog: G.variant === 'programme' ? Programme.pack() : null,
    };
    this.write();
  },
  write() { store('run', this.sn); this.sn = JSON.parse(JSON.stringify(this.sn)); },
  mark() { if (!this.mine || !this.sn || !Game.counts()) return; this.sn.now = { score: Game.score, wave: Game.wave, stats: this.pack(Game.stats), cats: this.cats() }; this.write(); },
  died() { if (!this.mine || !this.sn || !Game.counts()) return; if (Game.lives <= 0) this.clear(); else { this.sn.lives = Math.max(1, this.sn.lives - 1); this.sn.stats.deaths++; this.write(); } },
  clear() { this.sn = null; this.mine = false; store('run', null); },
  // leaving for the title: the run stays saved instead of ending
  suspend() { if (!this.mine || !this.sn) return false; this.mark(); this.mine = false; Notes.flush(); Lineage.run = null; return true; },
  // the saved run, if there is one this version can still play
  load() {
    let s = this.sn;
    try {
      if (!s) s = store('run');
      const d = s && s.def, num = x => typeof x === 'number' && isFinite(x);
      const ok = s && s.v === this.V && VARIANT_NAME[s.variant] && DIFFS[s.diff] && num(s.n) && num(s.score) && s.lives > 0 && s.stats && Array.isArray(s.stats.shapes) && s.cat && s.mods
        && (s.variant === 'programme' ? s.prog && Array.isArray(s.prog.map) : d && Array.isArray(d.anom) && d.anom.every(a => LAWS[a]) && (!d.boss || BOSS_DEFS[d.boss]));
      if (!ok) { if (s) this.clear(); return null; }
    } catch (e) { return null; }
    return this.sn = s;
  },
  where(s) { return s.variant === 'programme' ? (s.prog.act > PROG_ACTS ? 'tenure ' + (s.prog.act - PROG_ACTS) : 'cycle ' + ROMAN[s.prog.act]) : 'wave ' + s.n; },
  what(s) { return (s.daily ? 'Daily ' + Daily.short(s.daily) : s.variant === 'campaign' ? DIFFS[s.diff].name : VARIANT_NAME[s.variant]) + ' · ' + s.lives + (s.lives === 1 ? ' life' : ' lives'); },
  // put the run back as it was; Game.newRun has already cleared everything
  restore(s) {
    s = JSON.parse(JSON.stringify(s));
    const P = Player, c = s.cat;
    Object.assign(Game, { score: s.score, mult: s.mult, lives: s.lives, nextLife: s.nextLife === null ? Infinity : s.nextLife, dropPity: s.dropPity, expCh: s.expCh, exp: s.exp, stats: this.unpack(s.stats), toasts: new Set(s.toasts) });
    const perks = {}; for (const [k, n] of Object.entries(s.mods.perks || {})) if (PERK[k]) perks[k] = n;
    Object.assign(Mods, { perks, school: SCHOOLS[s.mods.school] ? s.mods.school : null, spec: SPECS[s.mods.spec] ? s.mods.spec : null, immortal: s.mods.immortal || 0, funded: s.mods.funded ?? Mods.funded, grants: s.mods.grants || Mods.grants }); Mods.compute();
    Seeded.replay(s.seeds); Director.lastBoss = s.lastBoss;
    Lineage.run = new Map(s.cats); Lineage.returned = new Set(s.back);
    P.name = c.name;
    for (const k of ['coh', 'boost', 'boostQ', 'pierce', 'fridge', 'echo', 'shield']) P[k] = c[k];
    P.nq = c.nq; P.branches = c.all.length ? c.all.map(([bits, re, im, name]) => P.mkBranch(bits, re, im, name)) : [P.mkBranch(0, 1, 0, P.name)];
    P.ghosts = (c.drones || []).map(g => ({ ...g, at: -9 })); P.rerolls = c.rerolls ?? (Mods.school === 'qb' ? 1 : 0); P.evid = c.evid || 0; P.fate = Array.isArray(c.fate) ? c.fate : [];
    if (s.prog) { Game.wave = s.n; Programme.unpack(s.prog); Programme.showMap(); } else Director.start(s.n, s.def);
  },
  // a new run is replacing it: the old one goes on the record as it was left, like any run that is quit
  abandon() {
    if (Bot.on || Calib.on) return;
    const s = this.load(); if (!s) return;
    const e = s.now || { score: s.score, wave: s.n, stats: s.stats, cats: s.cats };
    Object.assign(Game, { mode: 'arcade', runActive: true, variant: s.variant, diffId: s.diff, daily: s.daily || null, score: e.score, wave: e.wave, stats: this.unpack(e.stats) });
    Mods.school = s.mods.school; Lineage.run = new Map(e.cats || []);
    this.mine = true; Game.endRun('quit');
  },
};
