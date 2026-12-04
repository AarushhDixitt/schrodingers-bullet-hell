// ---------- boot & main loop ----------
let lastFrame = 0, errorShown = false;
// keep the phone's screen on while a run is being played (and let it sleep in menus and while paused)
const Wake = {
  lock: null, want: false,
  async set(on) {
    this.want = on;
    try {
      if (on && !this.lock && navigator.wakeLock && document.visibilityState === 'visible') { const l = await navigator.wakeLock.request('screen'); if (!this.want) { l.release(); return; } this.lock = l; l.addEventListener('release', () => { if (this.lock === l) this.lock = null; }); }
      else if (!on && this.lock) { const l = this.lock; this.lock = null; await l.release(); }
    } catch (e) { this.lock = null; }
  },
};
document.addEventListener('visibilitychange', () => { if (document.visibilityState === 'visible' && Wake.want && !Wake.lock) Wake.set(true); });
function loop(now) {
  { const w = Game.state === 'playing' && Game.mode !== 'attract'; if (w !== Wake.want) Wake.set(w); }
  const dt = lastFrame ? Math.min(0.1, (now - lastFrame) / 1000) : 1 / 60;
  lastFrame = now;
  try { Game.frame(dt); }
  catch (e) {
    console.error(e);
    if (!errorShown) { errorShown = true; UI.toast('Something broke: ' + (e && e.message ? e.message : e)); }
  }
  adaptQuality(dt * 1000);
  requestAnimationFrame(loop);
}

// ---------- the boot animation ----------
// The overlay is part of the page, so the box draws and the two cats jitter (all in CSS) from the first frame, for as long as
// loading takes. Once the game is ready, and the box has had a moment to draw, the cats are measured: they snap into one, a
// ring and a flash, and the title. A tap or a key skips the wait. The game's tests skip it (add ?boot to see it there).
const Boot = {
  t0: 0, ready: false, done: false, hurry: false,
  init() {
    const b = $('boot');
    requestAnimationFrame(() => { if (!this.t0) this.t0 = performance.now(); });
    const skip = () => { this.hurry = true; if (this.ready) this.measure(); };
    b.addEventListener('pointerdown', skip); window.addEventListener('keydown', skip, { once: true });
  },
  go() {
    const b = $("boot"); this.ready = true; this.tGo = performance.now();
    // only the game's own tests skip it: an automated browser on a local file (some apps' built-in browsers report automation too)
    if (navigator.webdriver && location.protocol === 'file:' && !/[?&]boot\b/.test(location.search)) { b.hidden = true; this.done = true; return; }
    if (!this.t0) this.t0 = performance.now();
    const min = this.hurry ? 0 : /[?&]daily\b/.test(location.search) ? 1400 : 1850;
    setTimeout(() => this.measure(), Math.max(0, this.t0 + min - performance.now()));
  },
  measure() {
    if (this.done) return; this.done = true; this.tM = performance.now();
    const b = $('boot'), still = !!(window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches);
    b.classList.toggle('soft', !Settings.flashes || still);
    // take each cat from wherever its wobble has got to, and ease it to the centre (a slight overshoot, then still)
    const cats = [...b.querySelectorAll('.bt-cat')];
    for (const c of cats) { const m = getComputedStyle(c).transform; c.style.animation = 'none'; c.style.transform = m && m !== 'none' ? m : ''; }
    void b.offsetWidth;
    for (const c of cats) { c.style.transition = still ? 'transform .2s ease-out' : 'transform .26s cubic-bezier(.22,.9,.3,1.18)'; c.style.transform = 'translate(0,0)'; }
    b.classList.add('measured');
    if (this.hurry) Haptics.ui('confirm'); // a tap has happened, so the phone lets it buzz
    setTimeout(() => b.classList.add('out'), 460);
    setTimeout(() => { b.hidden = true; }, 980);
  },
};

async function boot() {
  Save.load(); Audio2.loadFiles(); Boot.init(); Haptics.init();
  setupRenderer();
  initInput($('stage'));
  Game.init();
  UI.init(); Photo.init(); Dropdowns.init(); try { document.fonts.ready.then(() => UI.fitScreens()); } catch (e) {}
  { // fit a menu when it opens (and on resize, below), never while its text changes under you
    let ft = 0; const mo = new MutationObserver(ms => { if (!ms.some(m => m.target.classList && m.target.classList.contains('screen') && !m.target.hidden)) return; cancelAnimationFrame(ft); ft = requestAnimationFrame(() => UI.fitScreens()); });
    for (const sc of document.querySelectorAll('.screen')) mo.observe(sc, { attributes: true, attributeFilter: ['hidden'] });
    for (const ms of [400, 1500]) setTimeout(() => UI.fitScreens(), ms); } try { document.fonts.ready.then(() => UI.fitTitle()); } catch (e) {}
  { const t = $('scr-title'), r = document.querySelector('#scr-title .refs'); if (t) t.addEventListener('scroll', () => UI.placeCaption(), { passive: true }); if (r) r.addEventListener('toggle', () => UI.placeCaption()); }
  Calib.init(); applyLook();
  let rt = 0;
  window.addEventListener('resize', () => { clearTimeout(rt); rt = setTimeout(() => { resizeRenderer(); UI.fitScreens(); if (LabNotes.isOpen) LabNotes.fit(); }, 60); });
  if (window.visualViewport) window.visualViewport.addEventListener('resize', () => { clearTimeout(rt); rt = setTimeout(resizeRenderer, 60); });
  try {
    if (document.fonts && document.fonts.load) {
      await Promise.race([
        Promise.all(['400 16px Qtext', 'italic 400 16px Qtext', '700 16px Qtext', 'italic 700 16px Qtext', '400 16px Qmath', '500 16px Qmono', '700 16px Qmono'].map(f => document.fonts.load(f, 'Aψ⟩'))),
        new Promise(r => setTimeout(r, 1500)),
      ]);
    }
  } catch (e) { /* fonts optional */ }
  Game.newRun('attract');
  Boot.go();
  Daily.fromUrl();
  requestAnimationFrame(loop);
}

// test & debug handle
window.QCAT = {
  Boot, Haptics, Game, Player, Bullets, Anom, Director, Bot, FX, Grid, R, cam, Audio2, UI, Settings, ANOMS: LAWS, LAWS, BOSS_DEFS, EB, PB, Fields, ET, Input, Save, Mods, Theme, Screens, PERKS, UPGRADES, ACH, GROUPS, Holes, Events, ELITE_IDS, EVENT_IDS, Calib, Splits, SCHOOLS, Tutorial, Guide, Feed, TouchLayout, NOTES, Notes, ATK_NAMES, HOLE_CLASS, holeProps, LabNotes, Programme, Lineage, Photo, Announce, Hints, Flavour, CAMPAIGN, Daily, Seeded,
  debug: {
    start(n = 1, mode = 'arcade', opts) { UI.start(n, mode, opts); },
    bot(on = true) { Bot.on = on; },
    god(on = true) { Game._god = on; if (on) Player.invuln = 1e9; else Player.invuln = 0; },
    speed(x = 1) { Game.debugSpeed = x; },
    fps(on = true) { Game.showFps = on; },
    anom(ids) { Anom.set(ids); },
    boss(k) { Game.removeBoss(); Game.spawnBoss(k, 0); Director.phase = 'boss'; },
    // simulate without rendering (for tests)
    ff(sec, renderLast = true) {
      Game.noRender = true;
      const t0 = performance.now();
      const n = Math.round(sec * 60);
      for (let i = 0; i < n; i++) { if (Game.state !== 'playing' && Game.state !== 'title') break; Game.frame(1 / 60); }
      Game.noRender = false;
      if (renderLast) Game.render();
      return { ms: Math.round(performance.now() - t0), t: +Game.t.toFixed(2), wave: Game.wave, phase: Director.phase, score: Game.score, lives: Game.lives, state: Game.state, en: Game.enemies.length, eb: EB.n, n: Player.n };
    },
  },
};

if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', boot); else boot();
