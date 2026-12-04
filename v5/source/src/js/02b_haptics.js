// ---------- haptics: a feel under the finger, for the menus and for the run ----------
// Phones with the Vibration API (Android browsers) get real pulses of different lengths. iPhone Safari has no Vibration API;
// since iOS 18 a native switch control ticks the Taptic Engine when it flips, so a hidden one is flipped once per tick (it has
// one strength, so heavier feedback is two or three ticks). iPads and most tablets have no vibration motor at all, so there
// nothing happens. Two channels: 'ui' (buttons, switches, tabs, sliders; the Button feedback setting) and the run (hits, folds,
// power-ups, bosses; the Vibration setting). Vibration strength scales both.
const HAP_UI = { tick: 0.12, back: 0.18, light: 0.22, select: 0.3, toggle: 0.34, confirm: 0.5 };
// what each sound in a run feels like: a strength, a pattern [on, off, on…] in ms, 'nope', or a function of the sound's argument.
// Sounds that already rumble through Input.rumble (dash, measurement, death, gravity, mergers, boss deaths) are left out.
const HAP_SFX = {
  deny: 'nope', split: 0.25, foldStart: 0.22, fold: n => 0.34 + Math.min(0.4, (n || 1) * 0.04),
  pickup: 0.3, power: 0.3, life: [25, 60, 45], medal: [15, 50, 25], ach: [15, 50, 25],
  decohere: 0.45, respawn: 0.3, glass: 0.5, graze: 0.1, shutter: 0.2,
  bossIntro: [60, 90, 140], bossPhase: 0.6, clear: [18, 60, 30], event: 0.4,
  boom: 0.5, thud: 0.35, pop: 0.4, rewind: 0.5, roll: 0.3, gate: 0.3, erase: 0.3,
};
const Haptics = {
  ios: false, busy: false, lastUi: 0, lastRun: 0, lastGraze: 0,
  init() {
    const ua = navigator.userAgent || '';
    this.ios = !navigator.vibrate && (/iP(hone|od|ad)/.test(ua) || (/Macintosh/.test(ua) && navigator.maxTouchPoints > 1));
    // every button, switch and tab in every menu, without wiring each one
    document.addEventListener('click', e => this.onClick(e), true);
    document.addEventListener('input', e => this.onSlide(e), true);
    document.addEventListener('pointerdown', e => { const t = e.target; if (t && t.matches && t.matches('input[type=range]')) t._hs = this.step(t); }, true);
    document.addEventListener('change', e => { if (e.isTrusted && e.target && e.target.tagName === 'SELECT' && this.coarse()) this.ui('select'); }, true);
  },
  can() { return !!navigator.vibrate || this.ios; },
  coarse() { return !!(window.matchMedia && matchMedia('(pointer: coarse)').matches) || Input.touchMode; },
  amt() { return clamp(Settings.vibAmt ?? 1, 0, 1); },
  // the low level: a strength 0..1 (already scaled), or a pattern
  fire(a, pattern) {
    if (navigator.vibrate) {
      try { navigator.vibrate(pattern ? pattern.map((v, i) => i % 2 ? v : Math.round(v * (0.4 + 0.6 * this.amt()))) : Math.round(7 + 30 * a)); } catch (e) { /* blocked until the first tap */ }
      return;
    }
    if (!this.ios) return;
    const n = pattern ? Math.min(3, Math.ceil(pattern.length / 2)) : a > 0.8 ? 3 : a > 0.45 ? 2 : 1;
    for (let i = 0; i < n; i++) i ? setTimeout(() => this.tick(), i * 85) : this.tick();
  },
  // iPhone: flip a hidden native switch (the same trick as the open-source ios-haptics)
  tick() {
    this.busy = true;
    try {
      const l = document.createElement('label'), i = document.createElement('input');
      l.setAttribute('aria-hidden', 'true'); l.style.display = 'none';
      i.type = 'checkbox'; i.setAttribute('switch', ''); l.append(i);
      document.head.append(l); l.click(); l.remove();
    } catch (e) { /* no haptics */ }
    this.busy = false;
  },
  // the menus: a kind from HAP_UI, or 'nope'
  ui(kind) {
    if (Settings.uiHaptics === false || !this.can()) return;
    const now = performance.now(); if (now - this.lastUi < 40) return; this.lastUi = now;
    if (kind === 'nope') return this.fire(0, [12, 45, 12]);
    const a = (HAP_UI[kind] || 0.22) * this.amt(); if (a > 0.01) this.fire(a);
  },
  // the run: only while playing with touch, never in the title's demo
  live() { return Settings.vibrate !== false && this.can() && Input.touchMode && Game.mode !== 'attract' && Game.state !== 'title'; },
  run(k) {
    if (!this.live()) return;
    const now = performance.now(); if (now - this.lastRun < 50) return; this.lastRun = now;
    const a = clamp(k, 0, 1) * this.amt(); if (a > 0.01) this.fire(a);
  },
  pattern(p) {
    if (!this.live()) return;
    this.lastRun = performance.now(); this.fire(0, Array.isArray(p) ? p : [p]);
  },
  // Input.rumble's phone half: a strength and a length
  rumble(strong, ms) {
    if (!this.live()) return;
    const now = performance.now(); if (now - this.lastRun < 50) return; this.lastRun = now;
    const a = clamp(strong * this.amt(), 0, 1); if (a <= 0.01) return;
    if (navigator.vibrate) { try { navigator.vibrate(Math.round(ms * Math.min(1, a + 0.2))); } catch (e) { /* blocked */ } }
    else this.fire(a);
  },
  // every sound in a run passes through here first (so it is felt even with the sound off)
  sfx(name, arg) {
    let h = HAP_SFX[name]; if (h === undefined) return;
    if (name === 'graze') { const now = performance.now(); if (now - this.lastGraze < 140) return; this.lastGraze = now; }
    if (typeof h === 'function') h = h(arg);
    if (h === 'nope') { if (this.live()) { this.lastRun = performance.now(); this.fire(0, [12, 45, 12]); } return; }
    if (Array.isArray(h)) this.pattern(h); else this.run(h);
  },
  onClick(e) {
    if (this.busy || !e.isTrusted) return;
    const pt = e.pointerType;
    if (pt === 'mouse' || pt === '' || (pt === undefined && !this.coarse())) return;
    const t = e.target && e.target.closest ? e.target : null; if (!t) return;
    if (t.closest('#touch .tbtn, #b-pausebtn') || t.matches('input[type=range]')) return; // those buzz on touch-down
    const b = t.closest('button, a[href], [role=tab], [role=option], [role=switch], [role=menuitem], summary, input[type=checkbox], input[type=radio], .chip');
    if (!b) return;
    let kind = 'light';
    if (b.matches(':disabled, [aria-disabled=true], .locked')) kind = 'nope';
    else if (b.matches('[role=switch], .tog, input[type=checkbox], input[type=radio]')) kind = 'toggle';
    else if (b.matches('.btn-primary, .be-ok, #b-daily-go, [data-hap=confirm]')) kind = 'confirm';
    else if (b.matches('[role=tab], .tab, .seg button, .chip, [role=option]')) kind = 'select';
    else if (/(^|-)(back|close|exit|cancel)$/i.test(b.id || '') || /^(back|close|cancel|done)$/i.test((b.textContent || '').trim())) kind = 'back';
    this.ui(kind);
  },
  // sliders click into place every tenth, a little firmer at the ends
  step(t) { const lo = +t.min || 0, hi = t.max === '' ? 100 : +t.max, v = (+t.value - lo) / ((hi - lo) || 1); return Math.round(v * 10); },
  onSlide(e) {
    const t = e.target; if (!e.isTrusted || !t || !t.matches || !t.matches('input[type=range]') || !this.coarse()) return;
    const s = this.step(t); if (t._hs !== undefined && s !== t._hs) this.ui(s === 0 || s === 10 ? 'select' : 'tick'); t._hs = s;
  },
};
