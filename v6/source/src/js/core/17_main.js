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
  if (Boot.quiet()) { lastFrame = now; requestAnimationFrame(loop); return; }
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
  t0: 0, ready: false, done: false, hurry: false, out: false, frames: 0, heard: {},
  init() {
    const b = $('boot'); this.poll = setInterval(() => this.sound(), 40);
    requestAnimationFrame(() => { if (!this.t0) this.t0 = performance.now(); });
    const skip = () => { this.hurry = true; if (this.ready) this.measure(); };
    b.addEventListener('pointerdown', skip); window.addEventListener('keydown', skip, { once: true });
  },
  go() {
    const b = $("boot"); this.ready = true; this.tGo = performance.now();
    // only the game's own tests skip it: an automated browser on a local file (some apps' built-in browsers report automation too)
    if (navigator.webdriver && location.protocol === 'file:' && !/[?&]boot\b/.test(location.search)) { b.hidden = true; this.done = this.out = true; clearInterval(this.poll); Save.settled(); return; }
    if (!this.t0) this.t0 = performance.now();
    const min = this.hurry ? 0 : /[?&]daily\b/.test(location.search) ? 1300 : 1700;
    setTimeout(() => this.measure(), Math.max(0, this.t0 + min - performance.now()));
  },
  // the cardboard box: a thud as it lands, a rustle as its flaps open. Only where the browser allows sound before a tap,
  // and only what the animation hasn't already passed
  sound() {
    const box = document.querySelector('#boot .bt-box'), A = Audio2; if (this.done || !box || !box.getAnimations || !A.ready || !Settings.sound || A.ctx.state !== 'running') return;
    const drop = box.getAnimations().find(a => a.animationName === 'btDrop'); if (!drop || drop.currentTime === null) return;
    for (const [name, at] of [['box-thud', 0.3], ['box-open', 0.7]]) {
      const wait = at - drop.currentTime / 1000; if (wait > -0.03 && !this.heard[name]) this.heard[name] = A.playClip(name, { rev: 0.15, at: Math.max(0.005, wait), dest: A.sfxBus });
    }
  },
  measure() {
    if (this.done) return; this.done = true; clearInterval(this.poll); this.tM = performance.now();
    const b = $('boot'), still = !!(window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches);
    b.classList.toggle('soft', !Settings.flashes || still);
    b.classList.toggle('early', this.tM - this.t0 < 1500); // a tap before the box had finished opening
    // glide each cat from wherever its wobble has got to, to the centre: eased in and out, no overshoot
    const cats = [...b.querySelectorAll('.bt-cat')];
    for (const c of cats) { const m = getComputedStyle(c).transform; c.style.animation = 'none'; c.style.transform = m && m !== 'none' ? m : ''; }
    void b.offsetWidth;
    for (const c of cats) { c.style.transition = still ? 'transform .3s ease-out' : 'transform .52s cubic-bezier(.65,0,.35,1)'; c.style.transform = 'translate(0,0)'; }
    b.classList.add('measured');
    // the buzz lands when the two meet (a phone only allows it after a tap)
    setTimeout(() => { if (this.hurry || (navigator.userActivation && navigator.userActivation.hasBeenActive)) Haptics.ui('confirm'); }, 480);
    setTimeout(() => b.classList.add('out'), 1000);
    setTimeout(() => { b.hidden = true; this.out = true; Save.settled(); }, 1700);
  },
  // while the overlay is up, the demo behind it pauses after a few warm-up frames, so the animation has the machine to
  // itself; it starts again once the overlay has gone
  quiet() { return !this.out && ++this.frames > 10; },
};

async function boot() {
  Save.load(); Audio2.loadFiles().then(() => { if (Audio2.custom.length && Audio2.trackId) Audio2.music(Audio2.mode, Audio2.wave); }); Boot.init(); Haptics.init();
  // Sound starts at once where the browser allows it: Chrome does for an installed app (or one added to a phone's home
  // screen) and for sites you often play sound on. Everywhere else the browser keeps the page silent until the first touch,
  // click or key press, and any one, anywhere, starts it.
  Audio2.init();
  { const unlock = () => { Audio2.init(); if (Audio2.ctx && Audio2.ctx.state === 'running') for (const ev of ['touchend', 'pointerup', 'click', 'keydown']) removeEventListener(ev, unlock, true); };
    for (const ev of ['touchend', 'pointerup', 'click', 'keydown']) addEventListener(ev, unlock, true); }
  setupRenderer();
  initInput($('stage'));
  Game.init();
  applyTextSize(); UI.init(); Photo.init(); Dropdowns.init(); try { document.fonts.ready.then(() => UI.fitScreens()); } catch (e) {}
  { // fit a menu when it opens (and on resize, below), never while its text changes under you
    let ft = 0; const mo = new MutationObserver(ms => { if (!ms.some(m => m.target.classList && m.target.classList.contains('screen') && !m.target.hidden)) return; cancelAnimationFrame(ft); ft = requestAnimationFrame(() => UI.fitScreens()); });
    for (const sc of document.querySelectorAll('.screen')) mo.observe(sc, { attributes: true, attributeFilter: ['hidden'] });
    for (const ms of [400, 1500]) setTimeout(() => UI.fitScreens(), ms); } try { document.fonts.ready.then(() => UI.fitTitle()); } catch (e) {}
  Calib.init(); applyLook();
  let rt = 0;
  window.addEventListener('resize', () => { clearTimeout(rt); const fit = () => { resizeRenderer(); applyTextSize(); UI.fitScreens(); if (LabNotes.isOpen) LabNotes.fit(); }; rt = setTimeout(() => { fit(); rt = setTimeout(fit, 500); }, 60); }); // again once a phone has finished turning
  // its own timer: an iPhone that is turned sends both events, and a shared one cancelled the fitting above, which left the other way up's sizes
  let vt; if (window.visualViewport) window.visualViewport.addEventListener('resize', () => { clearTimeout(vt); vt = setTimeout(resizeRenderer, 60); });
  try {
    if (document.fonts && document.fonts.load) {
      await Promise.race([
        Promise.all(['400 16px Qtext', 'italic 400 16px Qtext', '700 16px Qtext', 'italic 700 16px Qtext', '400 16px Qmath', '500 16px Qmono', '700 16px Qmono', '600 16px Qhud', '700 16px Qhud', 'italic 900 16px Qtitle', 'italic 500 16px Qtitle', '400 16px Qhand', '600 16px Qhand', '400 16px Qscrawl'].map(f => document.fonts.load(f, 'Aψ⟩'))),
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
  CAT_SKINS, TRAILS, PALETTES, CURSORS, catSprite, drawCat, applyLook, ACH_BY, COL, COLS, PAL, PI_, ROLES,
  RunSave, HUDBOX, saveSettings,
  Boot, NOTES, Haptics, Game, Player, Caption, Bullets, Anom, Director, Bot, FX, Grid, R, cam, Audio2, UI, Settings, ANOMS: LAWS, LAWS, BOSS_DEFS, SUNS, EB, PB, Fields, Gravity, Mass, ET, Input, Save, Mods, Theme, Screens, PERKS, UPGRADES, ACH, Ach, Medals, GROUPS, Holes, Events, ELITE_IDS, EVENT_IDS, Calib, Splits, SCHOOLS, SPECS, Tutorial, Guide, Feed, TouchLayout, NOTES, Notes, ATK_NAMES, HOLE_CLASS, holeProps, LabNotes, Programme, Lineage, Photo, Announce, Hints, Flavour, CAMPAIGN, Daily, Seeded, Paper, PAPER, LAB_IDS, writeLab, readLab,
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

boot(); // everything it needs is above; only the orchestra's recordings are still arriving below
