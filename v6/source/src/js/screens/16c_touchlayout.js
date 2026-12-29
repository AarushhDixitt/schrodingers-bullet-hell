// ---------- the experimental setup: players arrange the touch buttons and the HUD ----------
// Touch buttons are DOM elements: their centres are stored as fractions of the screen, mirrored for left-handed play,
// and clamped on screen so a rotated phone never loses one. The HUD parts (the wavefunction panel, the strip and tray,
// the feed) are drawn on the canvas: while arranging, a dashed box over each one takes the drags and pinches, and its
// offset is stored as a fraction of the screen (Settings.hudPos). Tap anything to select it, drag to move it, pinch to
// size it; the panel's sliders size it and set its opacity. Tapping empty space selects every button at once.
// Upright and sideways each have a layout of their own (Settings.layouts). The one in use is copied into the plain settings
// (btnPos, hudPos and so on), which is where everything else reads it, and copied back whenever settings are saved.
const TB_IDS = ['t-split', 't-fold', 't-focus', 't-dash'], SMIN = 0.6, SMAX = 1.8, AMIN = 0.15;
const HUD_KEYS = ['hudPsi', 'hudStrip', 'hudFeed'];
// the canvas reports where each part was drawn last frame (CSS px): HUDBOX with its offset, HUDBASE without
const HUDBOX = {}, HUDBASE = {};
const SETUP_NAME = {
  all: ['fig. 0', 'Every button'], 't-split': ['fig. 1', 'Split · Ĥ'], 't-fold': ['fig. 2', 'Fold · Ĥ†'], 't-focus': ['fig. 3', 'Focus · ◎'], 't-dash': ['fig. 4', 'Run · »'],
  hudPsi: ['fig. A', 'Wavefunction panel'], hudStrip: ['fig. B', 'Control strip'], hudFeed: ['fig. C', 'Feed'],
};
const LAYOUT_KEYS = ['btnPos', 'btnSize', 'btnSizes', 'hudPos', ...HUD_KEYS, 'alpha', 'bePanel'];
const setupName = id => id === 'hudStrip' ? ['fig. B', Input.touchMode ? 'Power-up tray' : 'Control strip and tray'] : SETUP_NAME[id] || SETUP_NAME.all;
const TouchLayout = {
  editing: false, btns: true, drag: null, wasHidden: true, from: null, sel: 'all', pts: new Map(), pinch: null, raf: 0, proxies: {}, pdrag: null, side: null,
  way: () => innerHeight > innerWidth ? 'portrait' : 'landscape',
  copy() { const o = {}; for (const k of LAYOUT_KEYS) o[k] = Settings[k] === undefined ? null : JSON.parse(JSON.stringify(Settings[k])); return o; },
  keep() { if (this.side && Settings.layouts) Settings.layouts[this.side] = this.copy(); },
  // the screen was turned (or the game starts): put the other layout in. A layout from before there were two counts for both
  turn() {
    const to = this.way(), L = Settings.layouts; if (to === this.side) return;
    if (!L || typeof L !== 'object' || !L.portrait || !L.landscape) Settings.layouts = { portrait: this.copy(), landscape: this.copy() }; else this.keep();
    this.drag = this.pinch = this.pdrag = null; this.side = to;
    for (const k of LAYOUT_KEYS) { const v = Settings.layouts[to][k]; Settings[k] = v === undefined || v === null ? (k === 'btnSize' || HUD_KEYS.includes(k) ? 1 : null) : JSON.parse(JSON.stringify(v)); }
    for (const k of HUD_KEYS) delete HUDBASE[k]; // measured the other way round
    store('settings', Settings);
    if (this.editing) this.pick(this.sel);
    if (!$('scr-settings').hidden && !/^(TEXTAREA|INPUT)$/.test((document.activeElement || {}).tagName)) Screens.renderSettings(); // its size sliders
  },
  init() {
    this.turn();
    window.addEventListener('resize', () => { this.turn(); this.apply(); this.placePanel(); });
    if (window.visualViewport) window.visualViewport.addEventListener('resize', () => this.apply());
    for (const id of TB_IDS) {
      const b = $(id);
      b.addEventListener('pointerdown', e => this.down(e, id, b), true);
      b.addEventListener('pointermove', e => this.move(e));
      b.addEventListener('pointerup', e => this.up(e));
      b.addEventListener('pointercancel', e => this.up(e));
    }
    // a box over each HUD part, used only while arranging
    for (const k of HUD_KEYS) {
      const p = el('div', 'be-hp'); p.dataset.k = k; p.append(el('span', '', ''));
      p.addEventListener('pointerdown', e => this.down(e, k, p));
      p.addEventListener('pointermove', e => this.move(e));
      p.addEventListener('pointerup', e => this.up(e));
      p.addEventListener('pointercancel', e => this.up(e));
      $('be-hud').append(p); this.proxies[k] = p;
    }
    $('be-bg').addEventListener('pointerdown', () => { if (this.pts.size < 2 && this.btns) { if (this.sel !== 'all') Haptics.feel('select'); this.pick('all'); } });
    $('be-done').addEventListener('click', () => this.close());
    $('be-reset').addEventListener('click', () => this.reset('everything'));
    $('be-reset1').addEventListener('click', () => this.reset(this.sel));
    $('be-size').addEventListener('input', e => { this.setSize(this.sel, SMIN + (SMAX - SMIN) * e.target.value / 100); this.apply(); this.readout(); });
    $('be-alpha').addEventListener('input', e => { this.setAlpha(this.sel, AMIN + (1 - AMIN) * e.target.value / 100); this.apply(); this.readout(); });
    for (const id of ['be-size', 'be-alpha']) $(id).addEventListener('change', () => saveSettings());
    $('be-min').addEventListener('click', () => this.collapse(!$('be-panel').classList.contains('collapsed')));
    // the panel moves by its head (it never scales)
    const head = $('be-head');
    head.addEventListener('pointerdown', e => {
      if (e.target.closest('button')) return;
      const r = $('be-panel').getBoundingClientRect();
      this.pdrag = { id: e.pointerId, dx: e.clientX - r.left, dy: e.clientY - r.top };
      try { head.setPointerCapture(e.pointerId); } catch (_) {}
      e.preventDefault();
    });
    head.addEventListener('pointermove', e => {
      const d = this.pdrag; if (!d || d.id !== e.pointerId) return;
      Settings.bePanel = [(e.clientX - d.dx) / innerWidth, (e.clientY - d.dy) / innerHeight]; this.placePanel();
    });
    const endP = e => { if (this.pdrag && this.pdrag.id === e.pointerId) { this.pdrag = null; saveSettings(); } };
    head.addEventListener('pointerup', endP); head.addEventListener('pointercancel', endP);
    // pinch: two fingers resize what the first one holds (or the selection, if neither is on a part)
    window.addEventListener('pointerdown', e => { if (this.editing && !e.target.closest('.be-panel')) { this.pts.set(e.pointerId, [e.clientX, e.clientY]); this.startPinch(); } }, true);
    window.addEventListener('pointermove', e => { if (!this.editing || !this.pts.has(e.pointerId)) return; this.pts.set(e.pointerId, [e.clientX, e.clientY]); this.doPinch(); }, true);
    for (const ev of ['pointerup', 'pointercancel']) window.addEventListener(ev, e => { this.pts.delete(e.pointerId); if (this.pts.size < 2 && this.pinch) { this.pinch = null; saveSettings(); } }, true);
    this.apply();
  },
  isHud(id) { return HUD_KEYS.includes(id); },
  size(id) {
    if (this.isHud(id)) return clamp(Settings[id] || 1, SMIN, SMAX);
    const own = id && id !== 'all' && Settings.btnSizes && Settings.btnSizes[id]; return clamp(own || Settings.btnSize || 1, SMIN, SMAX);
  },
  setSize(id, v) {
    v = clamp(v, SMIN, SMAX);
    if (this.isHud(id)) Settings[id] = v;
    else if (id === 'all') { Settings.btnSize = v; Settings.btnSizes = null; }
    else { Settings.btnSizes = Object.assign({}, Settings.btnSizes); Settings.btnSizes[id] = v; }
  },
  alpha(id) {
    const A = Settings.alpha || {};
    return clamp(A[id] ?? (this.isHud(id) ? 1 : A.all ?? 1), AMIN, 1);
  },
  setAlpha(id, v) {
    const A = Settings.alpha = Object.assign({}, Settings.alpha); v = clamp(v, AMIN, 1);
    if (id === 'all') for (const b of TB_IDS) delete A[b];
    A[id] = v;
  },
  reset(id) {
    const A = Settings.alpha = Object.assign({}, Settings.alpha);
    if (id === 'everything') { Settings.btnPos = null; Settings.btnSize = 1; Settings.btnSizes = null; Settings.hudPos = null; Settings.alpha = null; for (const k of HUD_KEYS) Settings[k] = 1; }
    else if (id === 'all') { Settings.btnPos = null; Settings.btnSize = 1; Settings.btnSizes = null; for (const b of TB_IDS) delete A[b]; delete A.all; }
    else if (this.isHud(id)) { Settings[id] = 1; delete A[id]; if (Settings.hudPos) { Settings.hudPos = Object.assign({}, Settings.hudPos); delete Settings.hudPos[id]; } }
    else { if (Settings.btnSizes) delete Settings.btnSizes[id]; delete A[id]; if (Settings.btnPos) { Settings.btnPos = Object.assign({}, Settings.btnPos); delete Settings.btnPos[id]; if (!TB_IDS.some(b => Settings.btnPos[b])) Settings.btnPos = null; } }
    saveSettings(); this.apply(); this.pick(id === 'everything' ? 'all' : id);
  },
  // the selection: a button, a HUD part, or every button ('all')
  pick(id) {
    this.sel = id;
    for (const b of TB_IDS) $(b).classList.toggle('be-sel', this.editing && b === id);
    for (const k of HUD_KEYS) this.proxies[k].classList.toggle('be-sel', this.editing && k === id);
    const [fig, name] = setupName(id);
    $('be-fig').textContent = fig; $('be-name').textContent = name;
    $('be-size').value = Math.round((this.size(id) - SMIN) / (SMAX - SMIN) * 100);
    $('be-alpha').value = Math.round((this.alpha(id) - AMIN) / (1 - AMIN) * 100);
    $('be-size').setAttribute('aria-label', 'Size of ' + name); $('be-alpha').setAttribute('aria-label', 'Opacity of ' + name);
    $('be-reset1').textContent = id === 'all' ? 'Reset buttons' : 'Reset this';
    $('be-kick2').textContent = fig + ' · ' + name;
    this.readout();
  },
  readout() {
    $('be-sv').textContent = '×' + this.size(this.sel).toFixed(2);
    $('be-av').textContent = Math.round(this.alpha(this.sel) * 100) + '%';
  },
  startPinch() {
    if (this.pts.size !== 2) return;
    const [a, b] = [...this.pts.values()], id = this.drag ? this.drag.key : this.sel;
    this.pinch = { id, d0: Math.hypot(a[0] - b[0], a[1] - b[1]) || 1, s0: this.size(id) };
    if (this.sel !== id) this.pick(id);
  },
  doPinch() {
    const P = this.pinch; if (!P || this.pts.size < 2) return;
    const [a, b] = [...this.pts.values()];
    const was = Math.round(this.size(P.id) * 10);
    this.setSize(P.id, P.s0 * Math.hypot(a[0] - b[0], a[1] - b[1]) / P.d0); this.apply(); this.readout();
    const now = Math.round(this.size(P.id) * 10); if (now !== was) Haptics.feel(now <= SMIN * 10 || now >= SMAX * 10 ? 'select' : 'tick'); // a detent every 0.1
    $('be-size').value = Math.round((this.size(P.id) - SMIN) / (SMAX - SMIN) * 100);
  },
  apply() {
    const W = innerWidth, H = innerHeight;
    document.body.classList.toggle('blabels', !!Settings.btnLabels);
    for (const id of TB_IDS) {
      const b = $(id), p = Settings.btnPos && Settings.btnPos[id], s = this.size(id), a = this.alpha(id);
      if (a < 0.999) b.style.setProperty('--ba', a.toFixed(2)); else b.style.removeProperty('--ba');
      if (!p) { b.style.left = b.style.top = b.style.right = b.style.bottom = ''; b.style.transform = s !== 1 ? 'scale(' + s + ')' : ''; continue; }
      const r = (id === 't-focus' || id === 't-dash' ? 29 : 38) * s + 6, fx = Settings.lefty ? 1 - p[0] : p[0];
      const x = clamp(fx * W, r, W - r), y = clamp(p[1] * H, r + 50, H - r - 14); // keep clear of the pause button row and the edges
      Object.assign(b.style, { left: x + 'px', top: y + 'px', right: 'auto', bottom: 'auto', transform: 'translate(-50%,-50%) scale(' + s + ')' });
    }
  },
  // a HUD part's offset (HUD units), kept on screen, a little inside the edge, using where it was drawn last frame
  hudOffset(key, Wc, Hc, S) {
    const p = Settings.hudPos && Settings.hudPos[key]; if (!p) return [0, 0];
    let ox = p[0] * Wc, oy = p[1] * Hc; const b = HUDBASE[key];
    if (b) { const m = 8; ox = clamp(ox, (m - b.x) / S, Math.max(m - b.x, R.cssW - m - b.x - b.w) / S); oy = clamp(oy, (m - b.y) / S, Math.max(m - b.y, R.cssH - m - b.y - b.h) / S); }
    return [ox, oy];
  },
  collapse(on) {
    $('be-panel').classList.toggle('collapsed', on); $('be-min').textContent = on ? '+' : '–';
    $('be-min').setAttribute('aria-expanded', String(!on)); $('be-min').setAttribute('aria-label', on ? 'Open the panel' : 'Fold the panel away');
    Settings.beCollapsed = on; saveSettings(); this.placePanel();
  },
  placePanel() {
    const P = $('be-panel'), q = Settings.bePanel; if (!this.editing) return;
    // by default: along the top, or a third of the way down a tall phone, where no part of the HUD sits
    if (!q) { P.classList.remove('moved'); P.classList.toggle('mid', innerHeight > innerWidth * 1.25); P.style.left = P.style.top = ''; return; }
    P.classList.remove('mid');
    const r = P.getBoundingClientRect();
    P.classList.add('moved');
    P.style.left = clamp(q[0] * innerWidth, 4, Math.max(4, innerWidth - r.width - 4)) + 'px';
    P.style.top = clamp(q[1] * innerHeight, 4, Math.max(4, innerHeight - r.height - 4)) + 'px';
  },
  open(from) {
    this.editing = true; this.from = from || null;
    if (from) $(from).hidden = true;
    this.wasHidden = $('touch').hidden;
    // the touch buttons only join in on a touch screen
    this.btns = Input.touchMode || !!(window.matchMedia && matchMedia('(any-pointer:coarse)').matches);
    $('touch').hidden = !this.btns;
    $('be-tip').textContent = this.btns ? 'Tap a part to select it. Drag to move it, pinch to size it. Tap empty space for every button at once.' : 'Click a part to select it, drag it to move it, and size it with the slider.';
    document.body.classList.add('btnedit'); $('btn-edit').hidden = false;
    this.collapse(!!Settings.beCollapsed);
    this.pick(this.btns ? 'all' : 'hudPsi'); this.apply(); this.placePanel();
    const loop = () => { if (!this.editing) return; this.tick(); this.raf = requestAnimationFrame(loop); }; loop();
    $('be-done').focus();
  },
  close() {
    this.editing = false; this.drag = null; this.pinch = null; this.pdrag = null; this.pts.clear(); cancelAnimationFrame(this.raf);
    for (const b of TB_IDS) $(b).classList.remove('be-sel');
    document.body.classList.remove('btnedit'); $('btn-edit').hidden = true;
    $('touch').hidden = this.wasHidden; saveSettings(); clearEdges(); Input.touchFocus = false;
    if (this.from) { $(this.from).hidden = false; this.from = null; }
  },
  // follow the canvas: each box sits over its part as it was drawn last frame
  tick() {
    for (const k of HUD_KEYS) {
      const p = this.proxies[k], b = HUDBOX[k];
      if (!b || b.w < 2) { p.hidden = true; continue; }
      p.hidden = false; const m = 6;
      Object.assign(p.style, { left: (b.x - m) + 'px', top: (b.y - m) + 'px', width: (b.w + 2 * m) + 'px', height: (b.h + 2 * m) + 'px' });
      p.classList.toggle('top', b.y < 40);
      const t = setupName(k), s = p.firstChild, want = t[0] + ' · ' + t[1];
      if (s.textContent !== want) s.textContent = want;
    }
  },
  down(e, key, node) {
    if (!this.editing) return;
    e.preventDefault(); e.stopImmediatePropagation();
    if (this.pts.size >= 2) return; // a second finger pinches; it does not grab
    try { node.setPointerCapture(e.pointerId); } catch (_) {}
    Haptics.feel(this.sel !== key ? 'select' : 'tick');
    if (this.sel !== key) this.pick(key);
    if (this.isHud(key)) {
      const o = Settings.hudPos && Settings.hudPos[key] || [0, 0];
      this.drag = { key, id: e.pointerId, x0: e.clientX, y0: e.clientY, o0: o.slice() };
      return;
    }
    const rc = node.getBoundingClientRect();
    this.drag = { key, b: node, id: e.pointerId, dx: e.clientX - (rc.left + rc.width / 2), dy: e.clientY - (rc.top + rc.height / 2) };
    // the first drag turns the default layout into a custom one, so every button keeps its place
    if (!Settings.btnPos) Settings.btnPos = {};
    for (const id of TB_IDS) if (!Settings.btnPos[id]) { const q = $(id).getBoundingClientRect(), cx = (q.left + q.width / 2) / innerWidth; Settings.btnPos[id] = [Settings.lefty ? 1 - cx : cx, (q.top + q.height / 2) / innerHeight]; }
  },
  move(e) {
    const d = this.drag; if (!d || d.id !== e.pointerId || this.pinch) return;
    if (this.isHud(d.key)) {
      const b = HUDBASE[d.key], W = R.cssW || innerWidth, H = R.cssH || innerHeight;
      let ox = d.o0[0] * W + e.clientX - d.x0, oy = d.o0[1] * H + e.clientY - d.y0;
      if (b) { ox = clamp(ox, -b.x, W - b.x - b.w); oy = clamp(oy, -b.y, H - b.y - b.h); }
      Settings.hudPos = Object.assign({}, Settings.hudPos); Settings.hudPos[d.key] = [ox / W, oy / H];
      return;
    }
    const cx = (e.clientX - d.dx) / innerWidth, cy = (e.clientY - d.dy) / innerHeight;
    Settings.btnPos[d.key] = [Settings.lefty ? 1 - cx : cx, cy];
    this.apply();
  },
  up(e) {
    const d = this.drag; if (!d || d.id !== e.pointerId) return;
    this.drag = null; saveSettings();
  },
  // top edge (CSS px) of the highest button that reaches into the strip right of x — the feed stacks above it
  topRightOf(x) {
    let top = Infinity;
    if (!$('touch').hidden) for (const id of TB_IDS) { const q = $(id).getBoundingClientRect(); if (q.width && q.right > x && q.top < top) top = q.top; }
    const t = $('toast'); // a hint card on a narrow screen spans the corner too
    if (t.classList.contains('on')) { const q = t.getBoundingClientRect(); if (q.right > x && q.top < top) top = q.top; }
    return top;
  },
};
