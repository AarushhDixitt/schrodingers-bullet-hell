// ---------- show, don't tell: everything that teaches by pointing at the cat instead of writing a paragraph ----------
// · labels: a few words next to the cat for a moment (a pick-up, why a split or fold did not happen)
// · tips: a pulsing key and two words, shown the first few times a move would help, until you have used it enough
// · the control strip (keyboard and pad): the four moves with their keys, lit when ready
// · the power-up tray: what is active, with a draining bar
// · law chips: an icon for every suspended law, on the left edge
const CAP = c => ({ Space: 'Space', ShiftLeft: 'Shift', ShiftRight: 'Shift', AltLeft: 'Alt', AltRight: 'Alt', ControlLeft: 'Ctrl', ControlRight: 'Ctrl', Escape: 'Esc', Enter: 'Enter' }[c] || keyName(c).replace(' arrow', ''));
const ACT_TOUCH = { split: 'Ĥ', fold: 'Ĥ†', focus: '◎', dash: '»' };
const actHow = act => Settings[act === 'focus' ? 'focusMode' : 'sprintMode'] === 'toggle' ? 'press once' : 'hold';
const ACT_VERB = { split: 'split', fold: 'fold', focus: 'focus', dash: 'sprint' };
const ACT_TOUCH_ID = { split: 't-split', fold: 't-fold', focus: 't-focus', dash: 't-dash' };
function actCap(act) { return Input.touchMode ? ACT_TOUCH[act] : Input.padActive ? PAD_NAMES[Input.pads[act][0]] : CAP((Input.binds[act] || [])[0] || ''); }
// a key drawn as a keycap; returns its width
function drawCap(c, label, x, y, h = 22, col = COLS.chalk, align = 'center') {
  c.font = fontHud(h * 0.5, 700); const w = Math.max(h, c.measureText(label).width + h * 0.7);
  const x0 = align === 'left' ? x : align === 'right' ? x - w : x - w / 2;
  c.fillStyle = 'rgba(12,10,24,.9)'; c.strokeStyle = col; c.lineWidth = 1.5;
  c.beginPath(); if (c.roundRect) c.roundRect(x0, y - h / 2, w, h, 5); else c.rect(x0, y - h / 2, w, h); c.fill(); c.stroke();
  c.fillStyle = col; c.textAlign = 'center'; c.textBaseline = 'middle'; c.fillText(label, x0 + w / 2, y + 1); c.textBaseline = 'alphabetic';
  return w;
}
const TRAY = [
  { k: 'boost', glyph: 'Ĥ⁺', col: () => COLS.gold, name: () => (1 << Player.maxQ()) + ' cats' },
  { k: 'pierce', glyph: 'T', col: () => COLS.cyan, name: () => 'piercing' },
  { k: 'fridge', glyph: '❄', col: () => '#bfe9ff', name: () => 'no drain' },
  { k: 'echo', glyph: 'π', col: () => '#c9a2ff', name: () => 'slow-mo' },
];
const Hints = {
  label: null, tip: null, tipCd: 0, shown: {}, focusT: 0, farT: 0, flash: {}, trayMax: {},
  on() { return Settings.hints !== false && Game.mode === 'arcade' && !Bot.on && Game.state === 'playing'; },
  reset() { this.label = null; this.tip = null; this.tipCd = 1.5; this.shown = {}; this.focusT = 0; this.farT = 0; this.flash = {}; this.trayMax = {}; },
  used(act) { if (!Save.d) return; const U = Save.d.used || (Save.d.used = {}); U[act] = (U[act] || 0) + 1; if (this.tip && this.tip.act === act) this.tip = null; },
  usedN(act) { return Save.d && Save.d.used ? Save.d.used[act] || 0 : 0; },
  // a few words beside the cat (latest wins)
  say(text, col = COLS.chalk, dur = 1.2) { if (Game.mode === 'attract') return; this.label = { text, col, t: 0, dur }; },
  // why a move did not happen
  fail(act, why) {
    this.flash[act] = 0.5;
    const T = { max: 'max cats · fold first', coh: 'not enough coherence', one: 'one cat · split first', cool: 'recharging' }[why];
    if (T && !(act === 'split' && why === 'cool')) this.say(T, COLS.red, 1);
  },
  // the move this situation calls for, the first few times
  offer(act, why) {
    if (this.tip || this.tipCd > 0 || !this.on() || Game.card) return;
    if (fateOn() && (act === 'split' || act === 'fold' && why !== 'coh')) return; // what the next hit needs decides that
    const key = act + ':' + why;
    if ((this.shown[key] || 0) >= 2 || this.usedN(act) >= (act === 'focus' ? 4 : 6)) return;
    this.shown[key] = (this.shown[key] || 0) + 1;
    this.tip = { act, t: 0, dur: 3.2 }; this.tipCd = 9;
  },
  tick(dt) {
    if (this.label && (this.label.t += dt) > this.label.dur) this.label = null;
    if (this.tip && (this.tip.t += dt) > this.tip.dur) this.tip = null;
    for (const k in this.flash) if ((this.flash[k] -= dt) <= 0) delete this.flash[k];
    if (Game.state !== 'playing' || Player.dead) return;
    if (Player.focusing && Math.hypot(Player.vx, Player.vy) > 30) { if ((this.focusT += dt) > 1.5) { this.focusT = -1e9; this.used('focus'); } }
    this.tipCd -= dt;
    if (!this.on() || Game.card) return;
    const P = Player;
    if (P.nq === 0 && Director.phase === 'fight' && Director.t > 1.2 && Game.stats.splits === 0) return this.offer('split', 'start');
    if (P.nq > 0 && P.coh < 30 && P.fridge <= 0) return this.offer('fold', 'coh');
    let near = 0; for (let i = 0; i < EB.n && near < 8; i++) if (EB.delay[i] <= 0 && EB.warp[i] <= 0 && wdx(EB.x[i] - P.x) ** 2 + wdy(EB.y[i] - P.y) ** 2 < 230 * 230) near++;
    if (near >= 7) return this.offer(P.nq === 0 && this.usedN('split') < 6 ? 'split' : 'focus', 'crowd');
    let close = 1e9; for (const e of Game.enemies) if (!e.dead && !e.harmless) close = Math.min(close, wdx(e.x - P.x) ** 2 + wdy(e.y - P.y) ** 2);
    this.farT = Game.enemies.length && !Game.boss && close > 760 * 760 ? this.farT + dt : 0;
    if (this.farT > 3) { this.farT = 0; this.offer('dash', 'far'); }
  },
  // the touch buttons dim when their move is not available
  touchState() {
    if (!Input.touchMode) return;
    const r = this.ready();
    for (const a in ACT_TOUCH_ID) { const b = $(ACT_TOUCH_ID[a]); if (b && b.classList.contains('t-off') === r[a]) b.classList.toggle('t-off', !r[a]); }
    const need = fateOn() && Player.fateMove(); // Superdeterminism: a gold ring on the move the next hit asks for
    for (const a of ['split', 'fold']) { const b = $(ACT_TOUCH_ID[a]), on = !!need && need[0] === a; if (b && b.classList.contains('t-need') !== on) b.classList.toggle('t-need', on); }
    for (const [id, on] of [['t-focus', Input.focusOn], ['t-dash', Input.sprintOn]]) { const b = $(id); if (b && b.classList.contains('t-on') !== on) b.classList.toggle('t-on', on); }
  },
  ready() {
    const P = Player, D = CFG.dash;
    return {
      split: !P.dead && P.nq < P.maxQ() && (P.fridge > 0 || P.coh >= CFG.coh.minToSplit * Mods.splitCost),
      fold: !P.dead && P.nq > 0 && P.foldCd <= 0 && !(P.folding > 0),
      focus: !P.dead,
      dash: !P.dead && (P.dashCd || 0) <= 0 && (P.fridge > 0 || P.coh >= P.dashCost(0.4)),
    };
  },
  // near the cat: the label, or the pulsing tip
  draw(c) {
    if (Player.dead || Game.mode === 'attract' || Game.countT > 0) return;
    const S = HUD_S, [cx, py] = worldToCss(ix(Player.x), iy(Player.y)).map(v => v / S), F = fateOn() && Settings.odds !== false && fateAt(); // everything here is drawn at the HUD's own size
    const y = F && F.up ? (F.y - 40 * F.k) / S + 46 : py; // above what a decided hit needs
    const L = this.label;
    if (L) {
      const a = L.t < 0.12 ? L.t / 0.12 : L.t > L.dur - 0.3 ? Math.max(0, (L.dur - L.t) / 0.3) : 1;
      c.globalAlpha = a; c.font = fontHud(11.5, 700); const w = c.measureText(L.text).width + 16, x = holdIn(cx, w / 2, R.cssW / S);
      c.fillStyle = 'rgba(10,8,22,.85)'; c.fillRect(x - w / 2, y - 66, w, 20); c.fillStyle = L.col; c.fillRect(x - w / 2, y - 66, 2, 20);
      txt(c, L.text, x, y - 52, fontHud(11.5, 700), L.col, 'center'); c.globalAlpha = 1;
    } else if (this.tip) {
      const T = this.tip, a = Math.min(1, T.t / 0.2, (T.dur - T.t) / 0.3), pulse = 1 + 0.08 * Math.sin(Game.rt * 9);
      c.globalAlpha = a; c.save(); c.translate(cx, F && !F.up ? (F.y + 18 * F.k) / S + 26 : py + 62); c.scale(pulse, pulse);
      const w = drawCap(c, actCap(T.act), 0, 0, 24, COLS.gold, 'right');
      txt(c, ' ' + ACT_VERB[T.act], 6, 5, fontHud(13, 700), COLS.gold, 'left'); c.restore(); c.globalAlpha = 1;
      if (Input.touchMode) { const b = $(ACT_TOUCH_ID[T.act]); if (b) b.classList.add('t-pulse'); }
    }
    if (!this.tip && Input.touchMode && Game.mode !== 'tutorial') for (const id of Object.values(ACT_TOUCH_ID)) { const b = $(id); if (b && b.classList.contains('t-pulse')) b.classList.remove('t-pulse'); }
  },
  // bottom middle: the four moves (keyboard and pad), with the active power-ups just above
  drawStrip(c, Wc, B, at) {
    if (Game.mode === 'attract' && !TouchLayout.editing) return null;
    let top = B; const box = { x0: Infinity, y0: Infinity, x1: -Infinity, y1: -Infinity }, grow = (x0, y0, x1, y1) => { box.x0 = Math.min(box.x0, x0); box.y0 = Math.min(box.y0, y0); box.x1 = Math.max(box.x1, x1); box.y1 = Math.max(box.y1, y1); };
    if (!Input.touchMode && Settings.strip !== false) {
      const r = this.ready(), need = fateOn() && Player.fateMove(), acts = ['split', 'fold', 'focus', 'dash'], h = 22, gap = 14;
      c.font = fontHud(10.5, 700);
      const widths = acts.map(a => { c.font = fontHud(11, 700); const kw = Math.max(h, c.measureText(actCap(a)).width + h * 0.7); c.font = fontHud(10.5, 700); return kw + 6 + c.measureText(ACT_VERB[a].toUpperCase()).width; });
      const total = widths.reduce((s, w) => s + w, 0) + gap * (acts.length - 1);
      let x = Wc / 2 - total / 2;
      const y = B - h / 2;
      grow(x, B - h, x + total, B);
      acts.forEach((a, i) => {
        const on = a === 'focus' ? true : r[a], bad = this.flash[a] > 0, act = a === 'focus' ? Player.focusing : a === 'dash' ? Player.sprinting : false;
        const col = bad ? COLS.red : act ? COLS.cyan : on && need && need[0] === a ? COLS.gold : on ? COLS.chalk : 'rgba(154,147,196,.45)';
        c.globalAlpha = on || bad ? 1 : 0.7;
        const kw = drawCap(c, actCap(a), x, y, h, col, 'left');
        txt(c, ACT_VERB[a].toUpperCase(), x + kw + 6, y + 4, fontHud(10.5, 700), col, 'left', 1.2);
        x += widths[i] + gap;
      });
      c.globalAlpha = 1; top = B - h - 10;
    }
    // power-up tray (while arranging an empty one, three stand-ins)
    const P = Player; let act = TRAY.filter(T => P[T.k] > 0 && P[T.k] < 1e6);
    const demo = !act.length && TouchLayout.editing; if (demo) act = TRAY.slice(0, 3);
    if (act.length) {
      const s = 34, g = 10; let x = at ? at[0] : Wc / 2 - (act.length * s + (act.length - 1) * g) / 2;
      if (at) top = at[1];
      grow(x, top - s, x + act.length * s + (act.length - 1) * g, top + 6);
      for (const T of act) {
        const max = this.trayMax[T.k] || P[T.k], f = demo ? 0.65 : clamp(P[T.k] / max, 0, 1), col = T.col(), low = !demo && P[T.k] < 2.5;
        c.globalAlpha = low && Math.sin(Game.rt * 14) < 0 ? 0.45 : 1;
        c.fillStyle = 'rgba(12,10,24,.85)'; c.fillRect(x, top - s, s, s); c.strokeStyle = col; c.lineWidth = 1.5; c.strokeRect(x + 0.5, top - s + 0.5, s - 1, s - 1);
        txt(c, T.glyph, x + s / 2, top - s / 2 + 6, fontSerif(17, 700), col, 'center');
        c.fillStyle = 'rgba(236,231,255,.15)'; c.fillRect(x, top + 3, s, 3); c.fillStyle = col; c.fillRect(x, top + 3, s * f, 3);
        x += s + g;
      }
      c.globalAlpha = 1; if (!at) top -= s + 12;
    }
    return box.x1 > box.x0 ? { x: box.x0, y: box.y0, w: box.x1 - box.x0, h: box.y1 - box.y0 } : null;
  },
  // a power-up was picked up: remember its full length for the bar
  grant(k) { this.trayMax[k] = Player[k]; },
  // left edge: one chip per suspended law. On a phone on its side the names cover too much of the play area, so they leave after a few seconds and
  // the icons stay, a little smaller
  lawKey: '', lawT: 0,
  drawLaws(c, L, Hc, narrow, T) {
    const ids = Anom.ids(); if (!ids.length || Game.mode === 'attract') return;
    const low = !narrow && Hc < 520, y0 = low ? T + 80 : Hc * (narrow ? 0.3 : 0.36); // sideways, right under the score: three of them end above the focus button
    const key = ids.join(); if (key !== this.lawKey) { this.lawKey = key; this.lawT = Game.rt; }
    const names = narrow ? 0 : low ? clamp((5.5 + this.lawT - Game.rt) / 0.6, 0, 1) : 1, q = low ? 11 : 13;
    ids.forEach((id, i) => {
      const y = y0 + i * (low ? 28 : 32), g = (typeof LAW_GLYPH !== 'undefined' && LAW_GLYPH[id]) || '∅';
      c.fillStyle = 'rgba(12,10,24,.72)'; c.beginPath(); c.arc(L + q, y, q, 0, TAU); c.fill();
      c.strokeStyle = COLS.gold; c.lineWidth = 1.4; c.stroke();
      txt(c, g, L + q, y + (low ? 4 : 5), fontSerif(g.length > 2 ? 10 : 13, 700), COLS.gold, 'center');
      if (names > 0.01) withAlpha(c, names, () => { const nm = LAWS[id].name.toUpperCase(); c.font = fontHud(9.5, 700); setLS(c, 1.2); const w = c.measureText(nm).width; setLS(c, 0); c.fillStyle = 'rgba(10,8,22,.72)'; c.fillRect(L + 2 * q + 1, y - 9, w + 12, 18); txt(c, nm, L + 2 * q + 6, y + 4, fontHud(9.5, 700), COLS.gold, 'left', 1.2); });
    });
  },
};
