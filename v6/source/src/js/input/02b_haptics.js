// ---------- feel and sound under the finger: haptics, and a click for every control ----------
// Haptics. Phones with the Vibration API (Android browsers) get real pulses of different lengths. iPhone Safari has no
// Vibration API; from iOS 17.4/18 to 26.4 a native switch control ticks the Taptic Engine when it flips, so a hidden one is
// flipped per tick (one strength only: heavier feedback is two or three ticks). Apple closed that in iOS 26.5, and iPads and
// most tablets have no vibration motor, so there only the sounds remain. A phone allows a buzz only straight after a tap,
// which is why the touch buttons buzz in their own touch handler, not later when the game reacts.
// Sounds. Every button, switch, tab, slider and menu choice clicks, on every device, with a different sound for each broad
// kind of control (the Menu clicks setting; Effects volume). Buzz channels: 'ui' (Button feedback) and the run (Vibration).
// Vibration strength scales both.
const HAP_UI = { tick: 0.14, back: 0.24, light: 0.3, select: 0.38, toggle: 0.42, confirm: 0.62 };
// what each sound in a run feels like: a strength, a pattern [on, off, on…] in ms, 'nope', or a function of the sound's argument.
// Sounds that already rumble through Input.rumble (dash, measurement, death, gravity, mergers, boss deaths) are left out.
const HAP_SFX = {
  deny: 'nope', split: 0.35, foldStart: 0.3, fold: n => 0.45 + Math.min(0.4, (n || 1) * 0.04),
  pickup: 0.35, power: 0.35, life: [30, 60, 50], medal: [20, 50, 30], ach: [20, 50, 30],
  decohere: 0.55, respawn: 0.35, glass: 0.6, glassBig: 0.6, graze: 0.14, shutter: 0.25,
  bossIntro: [70, 90, 150], bossPhase: 0.7, clear: [22, 60, 35], event: 0.5,
  boom: 0.6, thud: 0.45, pop: 0.5, rewind: 0.6, roll: 0.4, gate: 0.4, erase: 0.4,
};
// the touch buttons: how hard a press feels (the game's own reaction follows, unless the press has only just buzzed)
const HAP_PRESS = { split: 0.5, fold: 0.62, dash: 0.36, focus: 0.26 };
const Haptics = {
  ios: false, busy: false, lastUi: 0, lastRun: 0, lastGraze: 0, lastPress: 0, lastTouch: -1e9, pad: false,
  init() {
    const ua = navigator.userAgent || '';
    this.ios = !navigator.vibrate && (/iP(hone|od|ad)/.test(ua) || (/Macintosh/.test(ua) && navigator.maxTouchPoints > 1));
    // a click is a finger's if a finger came down just before it (some browsers report every click as a mouse click)
    const touched = () => { this.lastTouch = performance.now(); };
    document.addEventListener('touchstart', touched, { capture: true, passive: true });
    document.addEventListener('pointerdown', e => {
      if (e.pointerType && e.pointerType !== 'mouse') touched();
      const t = e.target; if (t && t.matches && t.matches('input[type=range]')) t._hs = this.step(t);
    }, true);
    // every button, switch and tab in every menu, without wiring each one
    document.addEventListener('click', e => this.onClick(e), true);
    document.addEventListener('input', e => this.onSlide(e), true);
    document.addEventListener('change', e => { if (e.isTrusted && e.target && e.target.tagName === 'SELECT') this.feel('select'); }, true);
  },
  can() { return !!navigator.vibrate || this.ios; },
  touching() { return performance.now() - this.lastTouch < 900; },
  amt() { return clamp(Settings.vibAmt ?? 1, 0, 1); },
  // the low level: a strength 0..1 (already scaled), or a pattern
  fire(a, pattern) {
    if (navigator.vibrate) {
      try { navigator.vibrate(pattern ? pattern.map((v, i) => i % 2 ? v : Math.round(v * (0.4 + 0.6 * this.amt()))) : Math.round(10 + 45 * a)); } catch (e) { /* blocked until the first tap */ }
      return;
    }
    if (!this.ios) return;
    const n = pattern ? Math.min(3, Math.ceil(pattern.length / 2)) : a > 0.75 ? 3 : a > 0.42 ? 2 : 1;
    for (let i = 0; i < n; i++) i ? setTimeout(() => this.tick(), i * 85) : this.tick();
  },
  // iPhone: flip a hidden native switch (the trick the open-source ios-haptics uses)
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
  // the menus' buzz: a kind from HAP_UI, or 'nope'
  ui(kind) {
    if (Settings.uiHaptics === false || !this.can()) return;
    const now = performance.now(); if (now - this.lastUi < 40) return; this.lastUi = now;
    if (kind === 'nope') return this.fire(0, [14, 45, 14]);
    const a = (HAP_UI[kind] || 0.3) * this.amt(); if (a > 0.01) this.fire(a);
  },
  // a control was used: its sound on every device, and its buzz if a finger did it
  feel(kind) { Audio2.ui(kind); if (this.touching()) this.ui(kind); },
  // the run: only while playing with touch, never in the title's demo
  live() { return Settings.vibrate !== false && this.can() && Input.touchMode && Game.mode !== 'attract' && Game.state !== 'title'; },
  quietAfterPress() { return performance.now() - this.lastPress < 140; },
  run(k) {
    if (!this.live() || this.quietAfterPress()) return;
    const now = performance.now(); if (now - this.lastRun < 50) return; this.lastRun = now;
    const a = clamp(k, 0, 1) * this.amt(); if (a > 0.01) this.fire(a);
  },
  pattern(p) {
    if (!this.live()) return;
    this.lastRun = performance.now(); this.fire(0, Array.isArray(p) ? p : [p]);
  },
  // a touch button, from inside its own touch handler (the moment a phone allows it): a firm buzz, or a double one when the
  // move is not available. Focus and run have no sound of their own, so they click too
  press(edge, btn) {
    if (edge === 'pause') return this.feel('light');
    if (edge === 'focus' || edge === 'dash') Audio2.ui('press');
    if (Settings.vibrate === false || !this.can()) return;
    this.lastPress = this.lastRun = performance.now();
    if (btn && btn.classList.contains('t-off')) return this.fire(0, [16, 50, 16]);
    const a = (HAP_PRESS[edge] || 0.4) * this.amt(); if (a > 0.01) this.fire(a);
  },
  // Input.rumble's phone half: a strength and a length
  rumble(strong, ms) {
    if (!this.live() || this.quietAfterPress()) return;
    const now = performance.now(); if (now - this.lastRun < 50) return; this.lastRun = now;
    const a = clamp(strong * this.amt(), 0, 1); if (a <= 0.01) return;
    if (navigator.vibrate) { try { navigator.vibrate(Math.round(ms * Math.min(1, a + 0.25))); } catch (e) { /* blocked */ } }
    else this.fire(a);
  },
  // every sound in a run passes through here first (so it is felt even with the sound off)
  sfx(name, arg) {
    let h = HAP_SFX[name]; if (h === undefined) return;
    if (name === 'graze') { const now = performance.now(); if (now - this.lastGraze < 140) return; this.lastGraze = now; }
    if (typeof h === 'function') h = h(arg);
    if (h === 'nope') { if (this.live() && !this.quietAfterPress()) { this.lastRun = performance.now(); this.fire(0, [14, 45, 14]); } return; }
    if (Array.isArray(h)) this.pattern(h); else this.run(h);
  },
  onClick(e) {
    if (this.busy || (!e.isTrusted && !this.pad)) return;
    const t = e.target && e.target.closest ? e.target : null; if (!t) return;
    if (t.closest('#touch .tbtn, #b-pausebtn') || t.matches('input[type=range]')) return; // those are felt on touch-down
    const b = t.closest('button, a[href], [role=tab], [role=option], [role=switch], [role=menuitem], summary, input[type=checkbox], input[type=radio], .chip');
    if (!b) return;
    let kind = 'light';
    if (b.matches(':disabled, [aria-disabled=true], .locked')) kind = 'nope';
    else if (b.matches('[role=switch], .tog, input[type=checkbox], input[type=radio]')) kind = 'toggle';
    else if (b.matches('.btn-primary, .be-ok, #b-daily-go, [data-hap=confirm]')) kind = 'confirm';
    else if (b.matches('[role=tab], .tab, .seg button, .chip, [role=option]')) kind = 'select';
    else if (/(^|-)(back|close|exit|cancel)$/i.test(b.id || '') || /^(back|close|cancel|done)$/i.test((b.textContent || '').trim())) kind = 'back';
    if (kind === 'toggle') { // the switch flips in its own handler, just after this one: sound its new state
      Audio2.init(); // inside the tap, so the phone lets sound start
      if (this.touching()) this.ui('toggle');
      setTimeout(() => Audio2.ui(b.getAttribute('aria-checked') === 'true' || b.checked ? 'on' : 'off'), 0);
      return;
    }
    this.feel(kind);
  },
  // sliders click into place every tenth, a little firmer at the ends
  step(t) { const lo = +t.min || 0, hi = t.max === '' ? 100 : +t.max, v = (+t.value - lo) / ((hi - lo) || 1); return Math.round(v * 10); },
  onSlide(e) {
    const t = e.target; if (!e.isTrusted || !t || !t.matches || !t.matches('input[type=range]')) return;
    const s = this.step(t); if (t._hs !== undefined && s !== t._hs) this.feel(s === 0 || s === 10 ? 'select' : 'tick'); t._hs = s;
  },
};
