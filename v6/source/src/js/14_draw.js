// ---------- scene rendering ----------
const STARS = Array.from({ length: 190 }, () => ({ x: Math.random(), y: Math.random(), z: rand(0.04, 0.5), s: rand(0.6, 2.2), ci: Math.random() < 0.25 ? randi(0, PHASE_N - 1) : PI_.chalk, tw: Math.random() * TAU }));
const NEBULA = [{ x: 0.2, y: 0.3, s: 0.9 }, { x: 0.75, y: 0.65, s: 1.1 }, { x: 0.55, y: 0.15, s: 0.7 }];
// while the HUD is drawn with the high-contrast setting: no text smaller than 11 px (13 px for the serif), dim text brighter,
// and every line gets a dark outline so it reads over the grid and the nebula
const HUDX = { on: false, dim: '#9a93c4', tint: null }, dimHud = hex => HUDX.tint ? rgbStr(mixRGB([1, 3, 5].map(i => parseInt(hex.slice(i, i + 2), 16)), HUDX.tint, 0.3)) : hex; // labels lean towards the palette
// Chakra Petch, for labels and numbers during a run. It is narrower than Martian Mono, so the same size asks for a bit more of it.
const fontHud = (s, w = 600) => `${w < 700 ? 600 : 700} ${+((HUDX.on ? Math.max(s, 11) : s) * 1.14).toFixed(2)}px Qhud, Qmono, Qmath, ui-monospace, monospace`;
// the name of a wave or a boss, written by hand as on a blackboard; Caveat is small for its size, so it asks for more
const fontName = s => `600 ${+(s * 1.26).toFixed(2)}px Qhand, Qtext, Qmath, cursive`;
const fontSerif = (s, w = 400, it = true) => `${it ? 'italic ' : ''}${w} ${HUDX.on ? Math.max(s, 13) : s}px Qtext, Qmath, "Times New Roman", serif`;
function hudStroke(c, s, x, y) { if (!HUDX.on) return; c.lineJoin = 'round'; c.lineWidth = 3.2; c.strokeStyle = 'rgba(8,6,18,.82)'; c.strokeText(s, x, y); }
function setLS(ctx, px) { if ('letterSpacing' in ctx) ctx.letterSpacing = px + 'px'; }
// one call for the HUD's most common thing: a line of text in a font, a colour, an alignment and letter-spacing
function txt(c, s, x, y, font, col, align = 'left', ls = 0) { if (ls) setLS(c, ls); c.font = font; c.fillStyle = col; c.textAlign = align; hudStroke(c, s, x, y); c.fillText(s, x, y); if (ls) setLS(c, 0); }
// words over something in the arena: at the edge of the screen they move in just far enough to be read, and they leave together with their owner
const holdIn = (p, half, size, own = p) => { const g = half + 4; return 2 * g > size ? p : clamp(p, g + Math.min(0, own), size - g + Math.max(0, own - size)); };
function arenaTxt(c, s, x, y, own, font, col, ls = 0) { // the owner is at (x, own)
  if (Game.mode === 'attract') return txt(c, s, x, y, font, col, 'center', ls);
  if (ls) setLS(c, ls); c.font = font; const half = c.measureText(s).width / 2, size = parseFloat(font.match(/([\d.]+)px/)[1]), z = cam.zoom / R.rs; if (ls) setLS(c, 0);
  const [a, b] = worldToCss(x, y - size * 0.35), [ox, oy] = worldToCss(x, own), [dx, dy] = screenDirToWorld(holdIn(a, half * z, R.cssW, ox) - a, holdIn(b, size * 0.5 * z, R.cssH, oy) - b);
  txt(c, s, x + dx / z, y + dy / z, font, col, 'center', ls);
}
function wrapText(ctx, text, maxW) {
  const lines = []; let cur = '';
  for (const w of text.split(' ')) { const t = cur ? cur + ' ' + w : w; if (ctx.measureText(t).width > maxW && cur) { lines.push(cur); cur = w; } else cur = t; }
  if (cur) lines.push(cur); return lines;
}
// a tag such as 'GRANT CYCLE I · EXPERIMENT · ROOM 1' breaks at its dots, so no number is left alone on a line
// (only a part too long by itself wraps by words). Set the font and letter-spacing first.
function wrapTag(ctx, text, maxW) {
  const lines = []; let cur = '';
  for (const p of text.split(' · ')) {
    const t = cur ? cur + ' · ' + p : p;
    if (ctx.measureText(t).width <= maxW) { cur = t; continue; }
    if (cur) lines.push(cur);
    const w = wrapText(ctx, p, maxW); cur = w.pop() || ''; lines.push(...w);
  }
  if (cur) lines.push(cur); return lines;
}
// several wrapped lines, top line at y; returns the lines
function para(c, s, x, y, maxW, lh, font, col, align = 'center') { c.font = font; c.fillStyle = col; c.textAlign = align; const L = wrapText(c, s, maxW); L.forEach((l, i) => { hudStroke(c, l, x, y + i * lh); c.fillText(l, x, y + i * lh); }); return L; }

const Calm = { k: 0 };
function drawBackdrop(ctx) {
  const A0 = ctx.globalAlpha;
  // laid out in CSS pixels (not render pixels) with parallax from the camera's position only, so a change of
  // resolution, quality or zoom never shuffles the stars; they wrap well outside the screen
  ctx.save(); ctx.translate(R.sw / 2, R.sh / 2); if (cam.rot) ctx.rotate(cam.rot); ctx.scale(R.rs, R.rs);
  const span = Math.hypot(R.cssW, R.cssH) * 1.25, wrapc = v => ((v % span) + span) % span - span / 2, px = cam.x * 0.9, py = cam.y * 0.9;
  ctx.globalCompositeOperation = 'lighter';
  NEBULA.forEach((n, k) => { // cached soft sprites tinted by the theme (no per-frame gradients)
    const x = wrapc(n.x * span - px * 0.05), y = wrapc(n.y * span - py * 0.05), s = span * 0.5 * n.s;
    ctx.globalAlpha = A0; ctx.drawImage(rgbSprite(Theme.c.neb[k % 3], 0.065, 0.018), x - s / 2, y - s / 2, s, s);
  });
  for (const st of STARS) {
    const s = st.s * 2.2;
    ctx.globalAlpha = A0 * clamp(0.25 + 0.3 * Math.sin(Game.rt * 1.3 + st.tw) * Math.sin(Game.rt * 0.7 + st.tw * 2) + st.z * 0.6, 0, 1);
    ctx.drawImage(glowSprite(st.ci, 16), wrapc(st.x * span - px * st.z) - s, wrapc(st.y * span - py * st.z) - s, s * 2, s * 2);
  }
  ctx.restore(); ctx.globalAlpha = 1; ctx.globalCompositeOperation = 'source-over';
}

function drawArena(ctx) {
  const lw = 2.2 * R.rs / cam.zoom, ac = Theme.c.arena;
  ctx.lineWidth = lw;
  if (World.wrap) { ctx.setLineDash([14, 14]); ctx.strokeStyle = rgba(ac, 0.45); for (const ox of [-W, 0, W]) for (const oy of [-H, 0, H]) ctx.strokeRect(ox, oy, W, H); ctx.setLineDash([]); return; }
  ctx.strokeStyle = rgba(ac, 0.75); ctx.strokeRect(0, 0, W, H);
  ctx.strokeStyle = 'rgba(236,231,255,0.8)'; ctx.lineWidth = lw * 1.8; ctx.beginPath(); // corner brackets
  for (const [x, y, sx, sy] of [[0, 0, 1, 1], [W, 0, -1, 1], [0, H, 1, -1], [W, H, -1, -1]]) { ctx.moveTo(x + sx * 60, y); ctx.lineTo(x, y); ctx.lineTo(x, y + sy * 60); }
  ctx.stroke();
  ctx.strokeStyle = rgba(ac, 0.5); ctx.lineWidth = lw * 0.7; ctx.beginPath(); // a ruler every 100 units
  for (let x = 100; x < W; x += 100) { const l = x % 500 ? 8 : 18; ctx.moveTo(x, 0); ctx.lineTo(x, l); ctx.moveTo(x, H); ctx.lineTo(x, H - l); }
  for (let y = 100; y < H; y += 100) { const l = y % 500 ? 8 : 18; ctx.moveTo(0, y); ctx.lineTo(l, y); ctx.moveTo(W, y); ctx.lineTo(W - l, y); }
  ctx.stroke();
}

function drawSpawns(ctx) {
  ctx.lineWidth = 2;
  for (const s of Game.spawns) {
    if (s.t < s.delay) continue;
    const f = clamp((s.t - s.delay) / s.dur, 0, 1), x = ix(s.x), y = iy(s.y), r = lerp(46, 10, easeInCubic(f)), dark = s.type === 'darkmatter';
    ctx.strokeStyle = rgba(dark ? COL.blue : COL.white, (dark ? 0.08 : 0.25) + (dark ? 0.2 : 0.6) * f);
    ctx.beginPath(); ctx.arc(x, y, r, 0, TAU);
    for (let k = 0; k < 4; k++) { const a = k * PI / 2 + f * 3; ctx.moveTo(x + Math.cos(a) * (r + 4), y + Math.sin(a) * (r + 4)); ctx.lineTo(x + Math.cos(a) * (r + 12), y + Math.sin(a) * (r + 12)); }
    ctx.stroke();
  }
}

const PICKUP_GLYPH = { H: 'Ĥ⁺', T: 'T', F: 'mK', E: '∅', S: 'π', C: '+1' };
function drawPickupGlyph(ctx, kind, x, y, t) {
  if (kind === 'cool') {
    ctx.save(); ctx.translate(x, y); ctx.rotate(t * 0.8); ctx.strokeStyle = PAL_CSS[PI_.ice]; ctx.lineWidth = 2; ctx.lineCap = 'round'; ctx.beginPath();
    for (let k = 0; k < 6; k++) { const a = k * TAU / 6, bx = Math.cos(a) * 6, by = Math.sin(a) * 6; ctx.moveTo(0, 0); ctx.lineTo(Math.cos(a) * 10, Math.sin(a) * 10); for (const d of [0.9, -0.9]) { ctx.moveTo(bx, by); ctx.lineTo(bx + Math.cos(a + d) * 4, by + Math.sin(a + d) * 4); } }
    ctx.stroke(); ctx.restore(); return;
  }
  const s = 15 + Math.sin(t * 6) * 1.5, plain = kind === 'F' || kind === 'C';
  halo(ctx, PI_.power, x, y, 32);
  ctx.fillStyle = 'rgba(21,17,40,.92)'; ctx.strokeStyle = PAL_CSS[PI_.power]; ctx.lineWidth = 2;
  ctx.beginPath(); if (ctx.roundRect) ctx.roundRect(x - s, y - s, s * 2, s * 2, 6); else ctx.rect(x - s, y - s, s * 2, s * 2); ctx.fill(); ctx.stroke();
  ctx.textBaseline = 'middle'; txt(ctx, PICKUP_GLYPH[kind] || '?', x, y + 1, fontSerif(plain ? 15 : 19, 700, !plain), PAL_CSS[PI_.power], 'center'); ctx.textBaseline = 'alphabetic';
}
function drawPickups(ctx) { for (const p of Game.pickups) if (!(p.life - p.t < 3 && Math.sin(Game.rt * (p.life - p.t < 1.2 ? 26 : 12)) > 0)) drawPickupGlyph(ctx, p.kind, ix(p.x), iy(p.y), Game.rt); }

function drawEnemies(ctx, vr) {
  const unc = Anom.on.uncertainty, sl = Anom.on.slowlight, t = Game.rt;
  for (const T of Game.triads) drawTriad(T, ctx);
  drawLinks(ctx);
  for (const e of Game.enemies) {
    if (e.dead) continue;
    if (e.boss) {
      e.bossDef.draw(e, ctx);
      if (e.flash > 0 && !e.bodies && !e.bossDef.iconDraw) halo(ctx, PI_.white, e.x, e.y, e.r * 1.4, 0.5);
      continue;
    }
    let x = ix(e.x), y = iy(e.y);
    if (sl) { // slow light: draw where the light left it; a faint outline marks the truth
      Tele.ring(ctx, x, y, e.r + 3, COL.chalk, 0.18, [2, 4], 1);
      const p = LAWS.slowlight.seen(sl, e); if (!p) continue;
      x = ix(p[0]); y = iy(p[1]);
    }
    if (x < vr.x0 - 140 || x > vr.x1 + 140 || y < vr.y0 - 140 || y > vr.y1 + 140) continue;
    if (e.sp) {
      for (const p of e.sp) { ctx.globalAlpha = 0.55; e.def.draw(e, ctx, x + p.dx, y + p.dy); ctx.globalAlpha = 0.8; txt(ctx, '1/' + e.sp.length, x + p.dx, y + p.dy - e.r - 8, fontSerif(11), PAL_CSS[PI_.chalk], 'center'); }
      ctx.globalAlpha = 1;
    } else if (unc && unc.dx > 6) {
      const seed = e.id * 7.13 + Math.floor(t * 10), j = (k, a, m) => (Math.sin(seed * (k + a) * 12.9898) * m % 1) * unc.dx * 1.6;
      ctx.globalAlpha = 0.32;
      for (let k = 0; k < 4; k++) e.def.draw(e, ctx, x + (k ? j(k, 1, 43758.5453) : 0), y + (k ? j(k, 3, 12543.123) : 0));
      ctx.globalAlpha = 1;
    } else Mass.stretched(ctx, x, y, e.x, e.y, () => e.def.draw(e, ctx, x, y));
    if (e.flash > 0) halo(ctx, PI_.white, x, y, e.r * 1.6, Math.min(1, e.flash * 14), glowSprite);
    const mark = (c, w, r, dash) => { ctx.strokeStyle = c; ctx.lineWidth = w; if (dash) ctx.setLineDash(dash); ctx.beginPath(); ctx.arc(x, y, r, 0, TAU); ctx.stroke(); if (dash) ctx.setLineDash([]); };
    if (e.frozen) mark('rgba(76,242,255,.75)', 1.5, e.r + 7, [3, 4]);
    if (e.zombie) mark('rgba(96,255,156,.6)', 1.2, e.r + 4);
    if (e.heavy) mark('rgba(255,232,110,.75)', 2.2, e.r + 5);
    if (e.firstT > 0 && !e.spawning) { // never seen before: a ring and its name, for a moment
      e.firstT -= Game.realDt; const k = clamp(e.firstT / 1.6, 0, 1), rr = e.r + 10 + (1 - k) * 8;
      ctx.globalAlpha = Math.min(1, k * 2.5); mark('rgba(255,207,74,.95)', 2.2, rr, [5, 4]);
      arenaTxt(ctx, (ET[e.type] ? ET[e.type].info[0] : e.type).toUpperCase(), x, y - rr - 9, y, fontHud(12, 700), COLS.gold, 1.6); ctx.globalAlpha = 1;
    }
  }
  if (Game.zaps.length) {
    ctx.globalCompositeOperation = 'lighter'; ctx.strokeStyle = 'rgba(200,230,255,.9)'; ctx.lineWidth = 2.5;
    for (const z of Game.zaps) { ctx.globalAlpha = 1 - z.t / 0.22; lightning(ctx, ix(z.x0), iy(z.y0), ix(z.x0) + wdx(z.x1 - z.x0), iy(z.y0) + wdy(z.y1 - z.y0), z.seed, 0.5); }
    ctx.globalAlpha = 1; ctx.globalCompositeOperation = 'source-over';
  }
}

function drawSpeech(ctx) {
  for (const s of Game.speech) {
    if (s.e && !s.e.dead) { s.x = s.e.x; s.y = s.e.y; }
    const f = s.t / s.dur, [sx, sy] = worldToCss(ix(s.x), iy(s.y));
    ctx.font = fontSerif(15); const w = ctx.measureText(s.text).width + 18, x = holdIn(sx, w / 2, R.cssW), y = holdIn(sy - 34 * Math.max(0.8, cam.zoom / R.rs) + 3.5, 18, R.cssH, sy) - 3.5, tip = clamp(sx, x - w / 2 + 14, x + w / 2 - 14);
    ctx.globalAlpha = f < 0.1 ? f / 0.1 : f > 0.85 ? (1 - f) / 0.15 : 1;
    ctx.fillStyle = 'rgba(244,240,255,.95)'; ctx.beginPath(); if (ctx.roundRect) ctx.roundRect(x - w / 2, y - 14, w, 26, 9); else ctx.rect(x - w / 2, y - 14, w, 26);
    ctx.moveTo(tip - 6, y + 11); ctx.lineTo(tip + 2, y + 21); ctx.lineTo(tip + 6, y + 11); ctx.fill();
    ctx.textBaseline = 'middle'; txt(ctx, s.text, x, y, fontSerif(15), '#1e1838', 'center'); ctx.textBaseline = 'alphabetic';
  }
  ctx.globalAlpha = 1;
}

function buildPost() {
  const P = Game.post, fx = Settings.fx ?? 1;
  const out = { time: Game.rt, thresh: 0.3, bloom: 1.35, ca: 0.0012 + P.ca, glitch: P.glitch, pixel: 0, posterize: 0, invert: P.invert, vignette: 0.6, grain: 0.03, scan: 0.035, sat: 1, rewind: P.rewind, flash: P.flash, lenses: [], ripples: [] };
  for (const r of P.ripples) { const [sx, sy] = worldToScene(ix(r.x), iy(r.y)); out.ripples.push({ x: sx, y: sy, r: r.r * cam.zoom, a: r.a * (1 - r.t / r.life) }); }
  Anom.each('post', out); Holes.post(out); Events.post(out);
  out.lenses = Mass.lenses(out.lenses);
  out.bloom *= 0.35 + 0.65 * fx; out.ca *= fx; out.grain *= fx; out.scan *= fx; out.vignette *= 0.5 + 0.5 * fx;
  if (!Settings.flashes) { out.flash = [P.flash[0], P.flash[1], P.flash[2], Math.min(0.18, P.flash[3])]; out.glitch = Math.min(out.glitch, 0.2); out.invert = Math.min(out.invert, 0.25); }
  out.sat = Game.state === 'over' || Game.dyingT > 0 ? 0.35 : Game.state === 'paused' ? 0.45 : Player.meas && Player.meas.kind !== 'region' ? 0.7 : 1;
  if (Game.state === 'title') { out.vignette = 0.45; out.flash = [out.flash[0], out.flash[1], out.flash[2], Math.min(0.16, out.flash[3])]; out.glitch = Math.min(out.glitch, 0.2); } // Figure 1 is off to one side: keep its corners bright, and its flashes low beside text
  return out;
}

Game.render = function () {
  const ctx = R.ctx;
  ctx.setTransform(1, 0, 0, 1, 0, 0); ctx.globalAlpha = 1; ctx.globalCompositeOperation = 'source-over';
  ctx.fillStyle = Theme.bgCss; ctx.fillRect(0, 0, R.sw, R.sh);
  // calm the background while there are bullets to read (eases in and out)
  { const want = Settings.calmBg !== false && Game.state === 'playing' && Game.mode !== 'attract' && (EB.n > 24 || (Game.boss && !Game.boss.dead)) ? 1 : 0;
    Calm.k += (want - Calm.k) * Math.min(1, (Game.realDt || 0.016) * 2.5); }
  ctx.globalAlpha = 1 - 0.7 * Calm.k; drawBackdrop(ctx); ctx.globalAlpha = 1;
  camApply(ctx);
  const vr = viewRect(60), planck = Anom.planck() && Settings.pixelate !== false;
  if (World.wrap) {
    for (const ox of [-W, 0, W]) for (const oy of [-H, 0, H]) {
      if (vr.x1 < ox || vr.x0 > ox + W || vr.y1 < oy || vr.y0 > oy + H) continue;
      ctx.translate(ox, oy); Grid.draw(ctx, { x0: vr.x0 - ox, y0: vr.y0 - oy, x1: vr.x1 - ox, y1: vr.y1 - oy }); ctx.translate(-ox, -oy);
    }
  } else Grid.draw(ctx, vr);
  drawArena(ctx);
  Anom.each('drawUnder', ctx); Events.drawUnder(ctx); Holes.drawUnder(ctx); drawBlasts(ctx);
  drawPickups(ctx); drawSpawns(ctx);
  Bullets.drawPlayer(ctx, vr, planck);
  drawEnemies(ctx, vr);
  FX.draw(ctx, vr, planck);
  Events.drawMid(ctx);
  if (Mods.school === 'pw' && !Player.dead) drawPilot(ctx);
  if (Game.mode === 'tutorial') Tutorial.draw(ctx);
  Player.draw(ctx);
  Bullets.drawEnemy(ctx, vr, planck);
  Calib.drawHits(ctx);
  ctx.setTransform(1, 0, 0, 1, 0, 0);
  if (R.post) R.post.render(R.scene, buildPost());
  if (Photo.snap) Photo.capture();
  else { const f = Game.post.flash; if (f[3] > 0) { ctx.fillStyle = `rgba(${f[0] * 255 | 0},${f[1] * 255 | 0},${f[2] * 255 | 0},${f[3] * 0.6})`; ctx.fillRect(0, 0, R.sw, R.sh); } }
  drawHUD();
};

// ---------- HUD ----------
const COLS = { chalk: '#ece7ff', dim: '#9a93c4', gold: '#ffcf4a', cyan: '#4cf2ff', red: '#ff3b55', soft: '#d9d3f3' };
const RISK = { ok: '#4cf2ff', low: '#ffcf4a', bad: '#ff3b55' }; // coherence and the odds of dying: a warning, so a palette never changes these
const waveLabel = d => Game.mode === 'tutorial' ? 'ORIENTATION' : Game.variant === 'programme' ? (Programme.act > PROG_ACTS ? 'TENURE ' + (Programme.act - PROG_ACTS) : 'CYCLE ' + ROMAN[Programme.act]) + ' · ROOM ' + d.n : Game.variant === 'endless' ? (Game.daily ? 'DAILY · ' + Daily.short(Game.daily).toUpperCase() : 'ENDLESS') + ' · WAVE ' + d.n : Game.variant === 'rush' ? 'BOSS RUSH · ' + ((d.n - 1) % BOSS_ORDER.length + 1) + ' OF ' + BOSS_ORDER.length + (d.cycle ? ' · CYCLE ' + (d.cycle + 1) : '') : 'CH. ' + ROMAN[d.chapter || 1] + ' · WAVE ' + d.n + ' OF ' + CAMPAIGN.length;
// one part of the HUD drawn at its own size, opacity and place (the experimental setup), scaled about the corner it is
// anchored to. The part's draw function returns the rectangle it covered, so the setup can put a box over it.
let HUD_S = 1;
function hudPart(c, key, ax, ay, fn, base = 1) {
  const k = clamp(Settings[key] || 1, 0.6, 1.8) * base, S = HUD_S, a = TouchLayout.alpha(key);
  const [ox, oy] = TouchLayout.hudOffset(key, R.cssW / S, R.cssH / S, S);
  c.save(); c.translate(ax + ox, ay + oy); c.scale(k, k); c.translate(-ax, -ay);
  const r = withAlpha(c, a, () => fn(k));
  c.restore();
  if (r && r.w > 0) {
    const bx = (ax + (r.x - ax) * k) * S, by = (ay + (r.y - ay) * k) * S;
    HUDBASE[key] = { x: bx, y: by, w: r.w * k * S, h: r.h * k * S };
    HUDBOX[key] = { x: bx + ox * S, y: by + oy * S, w: r.w * k * S, h: r.h * k * S };
  } else HUDBOX[key] = null;
  return r;
}
// draw with every alpha multiplied by a (the code inside sets globalAlpha freely, so the property is wrapped)
const ALPHA_D = Object.getOwnPropertyDescriptor(CanvasRenderingContext2D.prototype, 'globalAlpha');
let ALPHA_K = 1; // one inside another multiplies
function withAlpha(c, a, fn) {
  if (a >= 0.999 || !ALPHA_D) return fn();
  const k = ALPHA_K, was = ALPHA_D.get.call(c); ALPHA_K = k * a;
  if (k === 1) Object.defineProperty(c, 'globalAlpha', { configurable: true, get() { return ALPHA_D.get.call(this) / ALPHA_K; }, set(v) { ALPHA_D.set.call(this, v * ALPHA_K); } });
  ALPHA_D.set.call(c, was * a);
  try { return fn(); } finally { ALPHA_K = k; if (k === 1) delete c.globalAlpha; ALPHA_D.set.call(c, was); }
}
// the setup on the title screen: only the parts being arranged, with stand-in contents
function drawSetupParts(c) {
  const S = hudSize(); HUD_S = S; c.setTransform(R.hs * S, 0, 0, R.hs * S, 0, 0);
  HUDX.on = Settings.highVis !== false;
  const Wc = R.cssW / S, Hc = R.cssH / S, I = R.insets, narrow = Wc < 640, short = !narrow && Hc < 520;
  const L = Math.max(16, I.l + 8) / S, Rr = Wc - Math.max(16, I.r + 8) / S, T = Math.max(14, I.t + 8) / S, B = Hc - Math.max(14, I.b + 8) / S;
  hudPart(c, 'hudPsi', L, B, () => drawPsiPanel(c, L, B, narrow, short), !Input.touchMode && !narrow ? 0.85 : 1);
  const at = narrow && Input.touchMode ? [L, T + 104] : null;
  hudPart(c, 'hudStrip', at ? at[0] : Wc / 2, at ? at[1] : B, () => Hints.drawStrip(c, Wc, B, at));
  const BR = Math.min(B, (TouchLayout.topRightOf((Rr - 250) * S) - 14) / S);
  hudPart(c, 'hudFeed', Rr, BR, k => Feed.draw(c, Rr, BR, BR - (BR - T - 116) / k));
}
// 3, 2, 1 after a pause, by the cat: a ring closes on it, so you find it again, with the number just clear of the ring
function drawCountdown(c, Wc, Hc) {
  const k = Game.countT / COUNT_BEAT, n = Math.ceil(k), f = n - k, a = Math.min(1, f * 8, (1 - f) * 5), R0 = Hc < 520 ? 66 : 92, size = Hc < 520 ? 56 : 84;
  let [x, y] = worldToCss(ix(Player.x), iy(Player.y)); x = clamp(x / HUD_S, 60, Wc - 60); y /= HUD_S;
  const low = y + R0 + size * 0.8, ny = low < Hc - 16 ? low : y - R0 - 8; // under the ring if it fits: the boss bar and banners are at the top
  c.save(); c.strokeStyle = COLS.gold; c.lineWidth = 2; c.globalAlpha = 0.75; c.beginPath(); c.arc(x, y, 34 + (R0 - 34) * (Game.countT / (3 * COUNT_BEAT)), 0, TAU); c.stroke();
  c.globalAlpha = a; c.translate(x, ny); const z = Settings.flashes ? 1.2 - 0.2 * easeOutCubic(Math.min(1, f * 2.2)) : 1; c.scale(z, z);
  c.font = '700 ' + size + 'px Qhand, cursive'; c.textAlign = 'center'; c.lineJoin = 'round'; c.lineWidth = 10; c.strokeStyle = 'rgba(12,10,24,.85)'; c.strokeText(n, 0, 0);
  c.shadowColor = COLS.gold; c.shadowBlur = 18; c.fillStyle = COLS.gold; c.fillText(n, 0, 0); c.restore();
}
function drawHUD() {
  const c = R.hctx;
  c.setTransform(1, 0, 0, 1, 0, 0); c.clearRect(0, 0, R.hw, R.hh); c.setTransform(R.hs, 0, 0, R.hs, 0, 0);
  if (Photo.on) return; // photo mode: nothing but the picture
  if (Game.mode !== 'attract') { FX.drawTexts(c); drawSpeech(c); } // world-anchored text first (the title-screen demo stays wordless) (crisp, under the HUD chrome)
  for (const k of HUD_KEYS) HUDBOX[k] = null;
  if (Game.state === 'title') { drawTouch(c); if (TouchLayout.editing) drawSetupParts(c); return; }
  drawEliteBars(c); Holes.labels(c);
  if (Game.state === 'playing' && Settings.odds !== false) drawDanger(c);
  if (Player.meas) drawMeasurement(c, R.cssW, R.cssH);
  drawTouch(c);
  if (Game.state === 'playing' && Input.mouse.has && !Input.touchMode && !Settings.autoAim) drawReticle(c, Input.mouse.x, Input.mouse.y);
  // the chrome scales with the HUD-size setting
  const S = hudSize(); HUD_S = S; c.setTransform(R.hs * S, 0, 0, R.hs * S, 0, 0);
  HUDX.on = Settings.highVis !== false; COLS.dim = dimHud(HUDX.on ? '#c4bde8' : HUDX.dim);
  const Wc = R.cssW / S, Hc = R.cssH / S, I = R.insets;
  // high visibility: dark scrims along the top and bottom edges, so the HUD never sits on bright grid or nebula
  if (HUDX.on && (Game.state === 'playing' || Game.state === 'paused')) {
    const th = Wc < 640 ? 150 : 104, bh = 86;
    let g = c.createLinearGradient(0, 0, 0, th); g.addColorStop(0, 'rgba(8,6,18,.78)'); g.addColorStop(0.6, 'rgba(8,6,18,.42)'); g.addColorStop(1, 'rgba(8,6,18,0)'); c.fillStyle = g; c.fillRect(0, 0, Wc, th);
    g = c.createLinearGradient(0, Hc - bh, 0, Hc); g.addColorStop(0, 'rgba(8,6,18,0)'); g.addColorStop(1, 'rgba(8,6,18,.7)'); c.fillStyle = g; c.fillRect(0, Hc - bh, Wc, bh);
  }
  const L = Math.max(16, I.l + 8) / S, Rr = Wc - Math.max(16, I.r + 8) / S, T = Math.max(14, I.t + 8) / S, B = Hc - Math.max(14, I.b + 8) / S;
  c.textBaseline = 'alphabetic';
  const narrow = Wc < 640, short = !narrow && Hc < 520, small = narrow || short, mini = Settings.hudMinimal;
  const RrTop = narrow && !document.body.classList.contains('touchplay') ? Rr : Rr - 50 / S; // the pause button owns the top-right corner
  const arcade = Game.mode === 'arcade', D = Game.D;
  if (Game.countT > 0) drawCountdown(c, Wc, Hc);

  // score
  txt(c, 'SCORE', L, T + 10, fontHud(10, 500), COLS.dim, 'left', 1.8);
  const sc = fmtInt(Game.score), sy = T + (small ? 34 : 40);
  txt(c, sc, L, sy, fontHud(small ? 20 : 26, 700), COLS.chalk);
  const mx = L + c.measureText(sc).width + 10, mt = '×' + Game.mult.toFixed(2); txt(c, mt, mx, sy, fontHud(small ? 12 : 15, 600), COLS.gold);
  const scoreR = mx + c.measureText(mt).width; let subR = L; // where the score and the line under it end: the texts in the middle keep clear of them
  if (Game.mode === 'lab') txt(c, 'Laboratory · infinite lives', L, T + (small ? 54 : 62), fontSerif(14), COLS.dim);
  else if (Game.mode === 'tutorial') txt(c, 'Orientation', L, T + (small ? 54 : 62), fontSerif(14), COLS.dim);
  else if (arcade && Game.variant === 'programme') { const yy = T + (narrow ? 76 : small ? 54 : 62); canvasIcon(c, 'fund', L, yy - 12, 15, COLS.gold); txt(c, Programme.hudLine(), L + 20, yy, fontHud(11, 600), COLS.gold); } // on a phone, below the lives
  else if (arcade && !narrow && !mini && !(short && (Game.boss || Game.card))) { const S = Mods.school && SCHOOLS[Mods.school], run = D.name.toUpperCase() + (Game.daily ? ' · DAILY' : Game.variant === 'endless' ? ' · ENDLESS' : Game.variant === 'rush' ? ' · BOSS RUSH' : ''), end = s => { c.font = fontHud(9.5, 600); return L + c.measureText(s).width + s.length * 1.4; }; let s = run + (S ? ' · ' + S.name.toUpperCase() : ''); if (S && (short || end(s) > Wc / 2 - (Wc >= 1100 ? 294 : 194))) s = run + ' · ' + S.icon; txt(c, s, L, T + (short ? 52 : 60), fontHud(9.5, 600), PAL_CSS[PI_[D.col]], 'left', 1.4); subR = L + c.measureText(s).width + s.length * 1.4; } // sideways, a wave card reaches up to this line

  // lives
  if (arcade) {
    const n = Game.lives, s = narrow ? 13 : short ? 15 : 19;
    for (let k = 0; k < 9; k++) { c.globalAlpha = k < n ? 1 : 0.28; c.drawImage(catSprite(k < n ? 0 : PI_.dim, k < n ? 0 : 2), narrow ? L + k * (s + 2) : RrTop - (k + 1) * (s + 3) + 3, narrow ? T + 44 : T, s, s); }
    c.globalAlpha = 1;
    if (n > 9) { if (narrow) txt(c, '+' + (n - 9), L + 9 * (s + 2) + 4, T + 44 + s - 2, fontHud(11, 600), COLS.chalk); else txt(c, '+' + (n - 9), RrTop - 9 * (s + 3) - 6, T + s - 3, fontHud(11, 600), COLS.chalk, 'right'); }
    if (!small && !mini) txt(c, Game.stats.survived + ' MEASUREMENTS SURVIVED' + (Input.padActive ? ' · 🎮' : ''), RrTop, T + s + 16, fontHud(9.5, 500), COLS.dim, 'right', 1.2);
  }
  if (Game.mode === 'lab') Calib.hud(c, L, T + (small ? 74 : 84), 'left'); // the lab panel sits top right
  else Calib.hud(c, RrTop, T + (arcade ? 56 : 14));

  // wave label
  const d = Director.def, boss = Game.boss && !Game.boss.dead ? Game.boss : null;
  let nameB = 0;
  if (d && arcade && !Game.card) {
    if (narrow) { txt(c, waveLabel(d), Rr, T + 66, fontHud(10, 600), COLS.gold, 'right', 1.6); if (!d.boss) nameB = T + 82 + 15 * para(c, d.name, Rr, T + 82, Wc * 0.5, 15, fontSerif(12.5), COLS.chalk, 'right').length; }
    else { txt(c, waveLabel(d), Wc / 2, T + 10, fontHud(10.5, 600), COLS.gold, 'center', 2); if (!d.boss) {
      // several laws make a long name. If it would run into the score or the lives it is left out: the chips on the left name each law anyway
      c.font = fontSerif(short ? 15 : 17); const half = c.measureText(d.name).width / 2 + 16, livesL = RrTop - 9 * 22 - 40;
      if (Wc / 2 - half > Math.max(scoreR, small ? 0 : subR) && Wc / 2 + half < (small ? RrTop : livesL)) txt(c, d.name, Wc / 2, T + (short ? 29 : 32), c.font, COLS.chalk, 'center');
    } }
    if (Game.variant === 'rush' && !narrow) drawRushStrip(c, Wc / 2, T + 18, d);
  }
  if (Game.mode === 'lab' && !boss) {
    const ids = Anom.ids(), label = ids.length ? ids.map(a => LAWS[a].name).join(' + ') : 'All laws in force';
    if (narrow) para(c, label, L, T + 78, Wc - 2 * L - 60, 16, fontSerif(13), COLS.chalk, 'left'); else txt(c, label, Wc / 2 - 120, T + 22, fontSerif(15), COLS.chalk, 'center');
  }

  // boss bar, its weak window and the attack it is doing
  const bossY = narrow ? T + 122 : T + 48;
  let readY = narrow ? T + 140 : short ? T + 52 : T + 58;
  if (boss && Director.phase !== 'bossIntro') {
    const bw = Math.min(560, Wc - 2 * L - (narrow ? 0 : 260)), bx = Wc / 2 - bw / 2, by = bossY, win = Game.bossWindow(boss);
    txt(c, boss.bossDef.name, Wc / 2, by - 8, fontName(narrow ? 14.5 : 20), COLS.chalk, 'center');
    c.fillStyle = 'rgba(236,231,255,.12)'; c.fillRect(bx, by, bw, 7);
    const g = c.createLinearGradient(bx, 0, bx + bw, 0); g.addColorStop(0, rgbStr(PHASE_STOPS[PHASE_STOPS.length >> 1])); g.addColorStop(0.5, COLS.gold); g.addColorStop(1, COLS.cyan);
    c.fillStyle = g; c.fillRect(bx, by, bw * clamp(boss.hp / boss.maxHp, 0, 1), 7);
    c.fillStyle = '#0c0a18'; for (const tk of boss.bossDef.phases || [0.5, 0.25]) c.fillRect(bx + bw * tk - 1, by - 2, 2, 11);
    if (win) { c.strokeStyle = `rgba(96,255,156,${0.6 + 0.4 * Math.sin(Game.rt * 12)})`; c.lineWidth = 2; c.strokeRect(bx - 3, by - 3, bw + 6, 13); }
    txt(c, win ? '◆ WEAK · ' + win : 'ARMOURED', bx, by + 21, fontHud(10, 700), win ? '#60ff9c' : COLS.dim, 'left', 1.4);
    if (boss.atkName) { boss.atkNameT = (boss.atkNameT || 0) + Game.realDt; c.globalAlpha = boss.atkNameT < 2.5 ? 1 : 0.55; txt(c, boss.atkName.toUpperCase(), bx + bw, by + 21, fontHud(10, 700), boss.atkNameT < 2.5 ? COLS.gold : COLS.dim, 'right', 1.4); c.globalAlpha = 1; }
    let subOn = false;
    if (Game.bossSub && !mini) { const a = clamp(3 - (Game.bossSub.t += Game.realDt), 0, 1); if (a > 0) { subOn = true; c.globalAlpha = a; const ls = para(c, Game.bossSub.text, Wc / 2, by + 40, Wc - 2 * L, narrow ? 15 : 17, fontSerif(narrow ? 12 : 15), COLS.dim, 'center'); c.globalAlpha = 1; Game.bossSub.lines = ls.length; } }
    readY = by + (subOn ? 45 + 17 * (Game.bossSub.lines || 1) : 42);
  }
  // what the suspended law does, in plain words
  if (arcade && d && !Game.card && Director.how && !mini) {
    const fade = clamp(13 - (Game.howT || 0), 0, 1), keep = !small && !boss, alpha = keep ? 0.5 + 0.5 * fade : fade;
    if (alpha > 0.01) {
      const w = boss ? Math.min(560, Wc - 2 * L) : narrow ? Wc - 2 * L : short ? Math.min(520, Math.max(260, Wc - 2 * (Math.max(L + 190, subR) + 22))) : Wc >= 1100 ? 560 : Math.min(620, Math.max(360, Wc - 2 * (subR + 22)));
      const y0 = boss ? readY : narrow ? Math.max(T + 132, nameB + 8) : short ? T + (Wc / 2 - w / 2 - 14 < subR ? 74 : 48) : Wc >= 1100 ? T + 54 : T + 72;
      c.font = fontSerif(narrow ? 12 : small ? 13 : 14);
      const lines = wrapText(c, Director.how, w);
      c.globalAlpha = alpha * 0.85; c.fillStyle = 'rgba(12,10,24,.55)'; c.fillRect(Wc / 2 - w / 2 - 8, y0 - 14, w + 16, lines.length * 17 + 8);
      c.globalAlpha = alpha; c.fillStyle = '#d4ccf2'; c.textAlign = 'center'; lines.forEach((l, i) => c.fillText(l, Wc / 2, y0 + i * 17)); c.globalAlpha = 1;
      readY = y0 + lines.length * 17 + 18;
    }
  }
  // law readouts (γ, Δx·Δp, gate countdown, gravity), then the boss's own instruments
  Anom.hud(c, Wc / 2, readY);
  if (boss && boss.bossDef.hud && Director.phase !== 'bossIntro' && !short) boss.bossDef.hud(boss, c, Wc / 2, readY + Anom.ids().filter(id => LAWS[id].hud).length * 24 + (narrow ? 4 : 0));

  // a card lies over the play area: what it would cover fades out while it is up (the law chips, whose names are on the card, and the feed)
  const cd = TouchLayout.editing ? null : Game.card, free = cd ? 1 - cardAlpha(cd) : 1, under = cd && cd.t < cd.dur / 2 ? 0 : free, low = cd && cd.exp && Hc < 640 ? free : 1; // in a low window, a new experiment's sheet reaches the bottom row
  if (low > 0.01) withAlpha(c, low, () => hudPart(c, 'hudPsi', L, B, () => drawPsiPanel(c, L, B, narrow, short), !Input.touchMode && !narrow ? 0.85 : 1)); // a little smaller on a computer
  if (Game.state === 'playing' || Game.state === 'paused' || TouchLayout.editing) {
    const at = narrow && Input.touchMode ? [L, T + 104] : null;
    if (low > 0.01) withAlpha(c, low, () => hudPart(c, 'hudStrip', at ? at[0] : Wc / 2, at ? at[1] : B, () => Hints.drawStrip(c, Wc, B, at)));
    if (under > 0.01) withAlpha(c, under, () => Hints.drawLaws(c, L, Hc, narrow, T)); else Hints.lawKey = ''; Hints.draw(c);
  }
  // bottom-right stack: splits, then the feed, both lifted above any touch button parked in that corner
  const BR = Feed.L.length || Splits.shown() || TouchLayout.editing ? Math.min(B, (TouchLayout.topRightOf((Rr - 250) * S) - 14) / S) : B;
  hudPart(c, 'hudFeed', Rr, BR, k => { const sp = Splits.draw(c, Rr, BR), f = under < 1 ? null : Feed.draw(c, Rr, BR, BR - (BR - T - (small ? 96 : 116)) / k); return unionRect(sp, f); });
  if (Game.state === 'playing') drawOffscreen(c, Wc, Hc);
  if (document.body.classList.contains('touchplay') && Game.touchHintT > 0 && Game.state === 'playing' && !Game.card) drawTouchHint(c, Wc, Hc, L, Rr, short);
  if (Announce.cur && Announce.cur.kind === 'banner' && !TouchLayout.editing) drawBanner(c, Announce.cur, Wc, Hc);
  if (Game.card && !TouchLayout.editing) drawCard(c, Game.card, Wc, Hc);
  if (Game.mode === 'tutorial') Tutorial.hud(c, Wc, Hc, B);
  if (Player.dead && Game.state === 'playing' && Game.dyingT <= 0 && Game.mode !== 'attract') txt(c, 'RE-ENTERING SUPERPOSITION…', Wc / 2, Hc * 0.62, fontHud(12, 600), COLS.chalk, 'center', 2.5);
  HUDX.on = false; COLS.dim = HUDX.dim;
  if (Game.showFps || Settings.fps) txt(c, (1000 / R.frameMs).toFixed(0) + ' fps · ' + R.sw + '×' + R.sh + ' · ' + EB.n + '/' + PB.n + ' · ' + FX.n, Settings.splits ? L + 260 : Rr, B, fontHud(10), COLS.dim, Settings.splits ? 'left' : 'right');
  c.textAlign = 'left';
}

// Pilot-Wave: you can see where every nearby bullet is going
function drawPilot(ctx) {
  ctx.strokeStyle = 'rgba(140,212,255,.28)'; ctx.lineWidth = 1.2; ctx.setLineDash([3, 5]); ctx.beginPath();
  for (let i = 0; i < EB.n; i++) { const dx = wdx(EB.x[i] - Player.x), dy = wdy(EB.y[i] - Player.y); if (dx * dx + dy * dy > 480 * 480) continue; const x = ix(EB.x[i]), y = iy(EB.y[i]); ctx.moveTo(x, y); ctx.lineTo(x + EB.vx[i] * 0.8, y + EB.vy[i] * 0.8); }
  ctx.stroke(); ctx.setLineDash([]);
}
// the feed: a running log in the bottom-right corner (lost cats, close calls, pick-ups). Newest at the bottom; older lines rise and fade.
const Feed = {
  L: [],
  clear() { this.L.length = 0; },
  add(text, col = 'chalk', sub) {
    if (Game.mode === 'attract') return;
    const last = this.L[this.L.length - 1];
    if (last && last.text === text && last.t < 2.5) { last.n++; last.t = 0; return; } // repeats stack as ×2, ×3…
    this.L.push({ text, sub, col: COLS[col] || PAL_CSS[PI_[col]] || col, t: 0, n: 1, y: null });
    if (this.L.length > 8) this.L.shift();
  },
  draw(c, Rr, B, ceil) {
    const dt = Game.realDt, lh = 25;
    for (let i = this.L.length - 1; i >= 0; i--) if ((this.L[i].t += dt) > 6) this.L.splice(i, 1);
    const src = this.L.length ? this.L : TouchLayout.editing ? this.demo() : null;
    if (!src) return null;
    // stack over the splits panel; if that leaves no room under the top HUD, sit beside the panel instead
    let base = Splits.top(B) - (Splits.shown() ? 12 : 0);
    if (Splits.shown() && base - ceil < lh * 3) { base = B; Rr -= 226; }
    const fit = Math.max(1, Math.floor((base - ceil) / lh)), L = src.slice(-fit), box = { x0: Infinity, y0: Infinity, x1: -Infinity, y1: -Infinity }; // only what fits under the top HUD
    c.font = fontSerif(14); c.textBaseline = 'middle';
    L.forEach((e, i) => {
      const target = base - (L.length - 1 - i) * lh - 10; e.y = e.y === null ? target : e.y + (target - e.y) * damp(12, dt);
      const a = Math.min(1, e.t / 0.2) * clamp((6 - e.t) / 1, 0, 1) * (0.55 + 0.45 * (i + 1) / L.length), slide = (1 - easeOutCubic(Math.min(1, e.t / 0.25))) * 30;
      const s = e.text + (e.n > 1 ? '  ×' + e.n : ''), w = c.measureText(s).width + (e.sub ? c.measureText(e.sub).width + 12 : 0) + 22, x = Rr + slide;
      c.globalAlpha = a * 0.8; c.fillStyle = 'rgba(12,10,24,.82)'; c.fillRect(x - w, e.y - 11, w, 22);
      box.x0 = Math.min(box.x0, x - w); box.x1 = Math.max(box.x1, x); box.y0 = Math.min(box.y0, e.y - 11); box.y1 = Math.max(box.y1, e.y + 11);
      c.globalAlpha = a; c.fillStyle = e.col; c.fillRect(x - w, e.y - 11, 2, 22);
      if (e.sub) { c.fillStyle = COLS.dim; c.textAlign = 'right'; c.fillText(e.sub, x - 10, e.y + 1); }
      c.fillStyle = e.col; c.textAlign = 'right'; c.fillText(s, x - 10 - (e.sub ? c.measureText(e.sub).width + 12 : 0), e.y + 1);
    });
    c.globalAlpha = 1; c.textBaseline = 'alphabetic'; c.textAlign = 'left';
    return { x: box.x0, y: box.y0, w: box.x1 - box.x0, h: box.y1 - box.y0 };
  },
  // stand-in messages while the feed is being arranged
  demo() {
    if (!this.D) this.D = [['Superposition · 4 cats', 'cyan'], ['Measured · you survived', 'chalk'], ['Power-up · no drain', 'gold']].map(([text, col]) => ({ text, col: COLS[col], n: 1, y: null, t: 1 }));
    for (const e of this.D) e.t = 1;
    return this.D;
  },
};
function unionRect(a, b) {
  if (!a || !(a.w > 0)) return b; if (!b || !(b.w > 0)) return a;
  const x = Math.min(a.x, b.x), y = Math.min(a.y, b.y);
  return { x, y, w: Math.max(a.x + a.w, b.x + b.w) - x, h: Math.max(a.y + a.h, b.y + b.h) - y };
}
// Boss rush: one pip per boss, the beaten ones filled
function drawRushStrip(c, x, y, d) {
  const N = BOSS_ORDER.length, k = (d.n - 1) % N, w = 15;
  for (let i = 0; i < N; i++) { const px = x + (i - (N - 1) / 2) * w; c.fillStyle = i < k ? COLS.gold : i === k ? (Math.sin(Game.rt * 6) > 0 ? '#ff3fb4' : '#ece7ff') : 'rgba(236,231,255,.2)'; c.fillRect(px - 5, y, 10, 4); }
}

// Vacuum decay: the ring marks exactly what the explosion will reach, and fills up until it goes off
function drawBlasts(ctx) {
  for (const b of Game.blasts) {
    const k = clamp(b.t / CFG.decay.fuse, 0, 1), x = ix(b.x), y = iy(b.y);
    ctx.globalAlpha = 0.1 + 0.16 * k; ctx.fillStyle = PAL_CSS[PI_.red]; ctx.beginPath(); ctx.arc(x, y, b.r * k, 0, TAU); ctx.fill(); ctx.globalAlpha = 1;
    Tele.ring(ctx, x, y, b.r, PAL[PI_.red], 0.55 + 0.35 * k, [8, 7], 2);
  }
}
// Superdeterminism: what the next hit needs, by your cats all the time. In large letters the next move, or SAFE; under it the numbers of cats,
// where the ones that survive are lit and a pointer shows how many you are now
const FATE_STEPS = ['1', '2', '4', '8', '16+'], FATE_X = [-61, -38, -15, 8, 31], FATE_W = [20, 20, 20, 20, 30];
let fateSeen = -1, fateT0 = 0;
const fateOn = () => Mods.school === 'sd' && Player.fate.length > 0 && !Player.dead;
let plate = null; // where the banner or the wave's card was drawn last, as [left, top, right, bottom]: the numbers keep clear of it
const fateSize = () => hudSize() * clamp(Math.min(R.cssW / 1.6, R.cssH) / 620, 1, 1.6); // grows with the HUD-size setting and on a big screen
function fateAt() { // the middle of the row of numbers: above the cats, or below them near the top of the screen or under a message
  const k = fateSize(), [cx, y] = worldToCss(ix(Player.x), iy(Player.y)), x = holdIn(cx, 62 * k, R.cssW), lift = Player.branches.reduce((m, b) => Math.max(m, Math.hypot(b.ox, b.oy)), 0) * cam.zoom / R.rs + 20, up = y - lift - 18 * k, down = y + lift + 6 + 36 * k;
  const p = Game.card || Announce.cur && Announce.cur.kind === 'banner' ? plate : null, hit = v => p && x + 66 * k > p[0] && x - 66 * k < p[2] && v + 22 * k > p[1] && v - 40 * k < p[3];
  return up > 96 && !hit(up) ? { x, y: up, k, up: true } : { x, y: hit(down) ? p[3] + 44 * k : down, k };
}
function drawFate(c, near) {
  const P = Player, [, lo, hi] = P.needs(P.fate[0]), m = P.fateMove(), F = fateAt();
  if (fateSeen !== P.fate[0]) { fateSeen = P.fate[0]; fateT0 = Game.rt; }
  const pop = 1 + 0.45 * (1 - easeOutCubic(clamp((Game.rt - fateT0) / 0.35, 0, 1))); // a new one jumps out
  const seen = Game.card && Game.card.exp ? 1 - cardAlpha(Game.card) : 1; // a new experiment's sheet covers the whole arena
  c.save(); c.translate(F.x, F.y); c.scale(F.k * pop, F.k * pop); c.globalAlpha = seen * (m ? 1 : Math.max(0.9, near)); c.textBaseline = 'middle';
  FATE_STEPS.forEach((s, i) => {
    const ok = 1 << i >= lo && 1 << i <= hi; rrect(c, FATE_X[i], -9, FATE_W[i], 18, 4);
    c.fillStyle = ok ? RISK.ok : 'rgba(10,8,22,.72)'; c.fill(); if (!ok) { c.strokeStyle = 'rgba(154,147,196,.55)'; c.lineWidth = 1; c.stroke(); }
    c.font = fontHud(12, 700); c.textAlign = 'center'; c.fillStyle = ok ? '#0a0816' : 'rgba(190,184,222,.75)'; c.fillText(s, FATE_X[i] + FATE_W[i] / 2 - 0.5, 0.5);
  });
  const k = Math.min(4, Math.log2(P.n)), i = Math.floor(k), mid = j => FATE_X[j] + FATE_W[j] / 2, px = i < 4 ? lerp(mid(i), mid(i + 1), k - i) : mid(4); // three cats: between 2 and 4
  c.beginPath(); c.moveTo(px, 10); c.lineTo(px - 6, 18); c.lineTo(px + 6, 18); c.closePath(); c.fillStyle = '#fff'; c.strokeStyle = '#0a0816'; c.lineWidth = 2.5; c.stroke(); c.fill();
  if (m) {
    const s = m[0] === 'fold' ? 'FOLD' : 'SPLIT ' + (['', 'ONCE', 'TWICE'][m[1]] || m[1] + ' TIMES');
    c.font = fontHud(14.5, 700); setLS(c, 1.2); const w = c.measureText(s).width + 16; rrect(c, -w / 2, -35, w, 21, 5); c.fillStyle = RISK.bad; c.fill(); c.fillStyle = '#fff'; c.textAlign = 'center'; c.fillText(s, 0.6, -24); setLS(c, 0);
  } else txt(c, 'SAFE', 0, -21, fontHud(14.5, 700), RISK.ok, 'center', 1.2);
  c.textBaseline = 'alphabetic'; c.restore(); c.globalAlpha = 1;
}

// the odds by your cats when a bullet is close: what a hit right now would cost
function drawDanger(c) {
  const P = Player, near = clamp(P.danger * 1.6, 0, 1); if (P.dead || P.meas) return;
  if (fateOn()) return drawFate(c, near);
  if (near < 0.08) return;
  const [x, y] = worldToCss(ix(P.x), iy(P.y)), n = P.n, lift = (SPREAD[P.nq] || 0) * cam.zoom / R.rs + 34;
  const p = n === 1 ? 1 : 1 / n, col = p >= 0.5 ? RISK.bad : p >= 0.2 ? RISK.low : RISK.ok;
  c.globalAlpha = near;
  c.textBaseline = 'middle'; txt(c, n === 1 ? 'HIT = DEAD' : 'P(dead) ' + fmtFrac(p), holdIn(x, 56, R.cssW), holdIn(y - lift, 8, R.cssH, y), fontHud(n === 1 ? 12 : 13, 700), col, 'center', 1.2); c.textBaseline = 'alphabetic';
  c.globalAlpha = 1;
}
function drawTouchHint(c, Wc, Hc, L, Rr, short) {
  const a = clamp(Game.touchHintT, 0, 1), top = Hc * (short ? 0.28 : 0.36), bot = Hc * (short ? 0.74 : 0.72);
  const zone = (x0, x1, title, sub) => {
    c.globalAlpha = a * 0.9; c.fillStyle = 'rgba(12,10,24,.35)'; c.fillRect(x0, top, x1 - x0, bot - top);
    c.setLineDash([6, 8]); c.strokeStyle = 'rgba(236,231,255,.45)'; c.lineWidth = 1.5; c.strokeRect(x0 + 0.5, top + 0.5, x1 - x0 - 1, bot - top - 1); c.setLineDash([]);
    setLS(c, 1.6); const n = para(c, title, (x0 + x1) / 2, (top + bot) / 2 - 6, x1 - x0 - 20, 16, fontHud(11.5, 700), COLS.chalk).length; setLS(c, 0);
    para(c, sub, (x0 + x1) / 2, (top + bot) / 2 + 14 + (n - 1) * 16, x1 - x0 - 20, 16, fontSerif(13), '#b9b1de');
  };
  zone(L, Wc / 2 - 8, 'DRAG HERE TO MOVE', 'Your thumb is the joystick.');
  zone(Wc / 2 + 8, Rr, 'TAP TO SPLIT', 'Drag to aim by hand. Let go and it aims for you.');
  c.globalAlpha = 1;
}

function rrect(c, x, y, w, h, r) { c.beginPath(); if (c.roundRect) c.roundRect(x, y, w, h, r); else c.rect(x, y, w, h); }
// bottom left: the state of the cat. Header (|ψ⟩, cats, the odds a hit kills you), the amplitudes, coherence as a thick bar, and mass
function drawPsiPanel(c, L, B, narrow, short) {
  if (Game.mode === 'attract' && !TouchLayout.editing) return null;
  // laid out top to bottom with fixed gaps, so nothing touches: band · header · amplitudes · coherence · mass
  const P = Player, cmp = short || (narrow && Input.touchMode), pw = narrow ? (Input.touchMode ? 164 : 196) : short ? 214 : 276, pad = cmp ? 10 : 12;
  const band = cmp ? 7 : 10, gHead = cmp ? 8 : 11, headH = cmp ? 31 : 34, gHist = cmp ? 7 : 10, histH = short ? 12 : cmp ? 16 : 30, gCoh = cmp ? 11 : 15, labH = 10, gBar = cmp ? 6 : 8, barH = cmp ? 8 : 11, massH = cmp ? 17 : 21;
  const cardH = band + gHead + headH + gHist + histH + gCoh + labH + gBar + barH + massH + pad, X0 = L - 6, Y0 = B - cardH, cw = pw + 2 * pad, x = X0 + pad;
  const f = clamp(P.coh / CFG.coh.max, 0, 1), flash = Game.cohFlash > 0 && Math.sin(Game.rt * 40) > 0, low = f < 0.22 && P.fridge <= 0;
  const cc = flash ? RISK.bad : P.fridge > 0 ? '#bfe9ff' : f > 0.5 ? RISK.ok : f > 0.22 ? RISK.low : RISK.bad;
  // card: dark glass with a thick band across the top in the coherence colour (cyan fine, gold fold soon, red about to collapse)
  const g = c.createLinearGradient(0, Y0, 0, B); g.addColorStop(0, 'rgba(22,18,44,.92)'); g.addColorStop(1, 'rgba(10,8,22,.92)');
  c.fillStyle = g; rrect(c, X0, Y0, cw, cardH, 10); c.fill();
  c.save(); rrect(c, X0, Y0, cw, cardH, 10); c.clip();
  c.globalAlpha = low ? 0.75 + 0.25 * Math.sin(Game.rt * 10) : 0.95; c.fillStyle = cc; c.fillRect(X0, Y0, cw, band);
  c.restore(); c.globalAlpha = 1;
  c.strokeStyle = 'rgba(92,80,150,.75)'; c.lineWidth = 1; rrect(c, X0 + 0.5, Y0 + 0.5, cw - 1, cardH - 1, 10); c.stroke();
  // header: |ψ⟩ and the cats on the left, the odds a hit kills you on the right
  const hy = Y0 + band + gHead, n = P.dead ? 0 : P.n;
  txt(c, '|ψ⟩', x, hy + 22, fontSerif(22), COLS.chalk);
  txt(c, P.dead ? '|dead⟩' : n === 1 ? '1 cat' : n + ' cats', x + 42, hy + 13, fontHud(12.5, 700), COLS.chalk);
  if (pw >= 200) txt(c, P.dead ? 'collapsed' : n === 1 ? 'classical' : P.nq + ' qubit' + (P.nq > 1 ? 's' : ''), x + 42, hy + 29, fontHud(10, 600), COLS.dim);
  const sd = fateOn(), safe = sd && P.safe();
  const odds = sd ? (safe ? 'SAFE' : P.fateShort(P.fate[0])) : P.dead || P.n === 1 ? '1' : fmtFrac(1 / P.n), oc = sd ? (safe ? RISK.ok : RISK.bad) : P.dead || P.n === 1 ? RISK.bad : P.n <= 2 ? RISK.low : RISK.ok;
  if (sd) { // dark on bright, so it stands out from the odds of the other interpretations
    c.font = fontHud(16, 700); const w = c.measureText(odds).width + 14; rrect(c, x + pw - w, hy - 3, w, 21, 5); c.fillStyle = oc; c.fill(); c.fillStyle = safe ? '#0a0816' : '#fff'; c.textAlign = 'right'; c.fillText(odds, x + pw - 7, hy + 13.5);
  } else txt(c, odds, x + pw, hy + 15, fontHud(short ? 16 : 19, 700), oc, 'right');
  txt(c, sd ? P.fateText(P.fate[0]) : pw >= 200 ? 'P(dead | hit)' : 'P(dead|hit)', x + pw, hy + 31, fontSerif(11.5), COLS.dim, 'right');
  // amplitudes: one bar per basis state (a solid strip once there are too many to draw one by one)
  const ay = hy + headH + gHist, slots = P.dead ? 1 : 1 << P.nq, gap = slots > 16 ? 1 : 3, bw = (pw - gap * (slots - 1)) / slots;
  const byBits = new Map(); let maxA = 0; for (const br of P.branches) { byBits.set(br.bits, br); maxA = Math.max(maxA, Math.hypot(br.re, br.im)); }
  for (let k = 0; k < slots; k++) {
    const br = byBits.get(k), bx = x + k * (bw + gap);
    if (!br || P.dead) { c.fillStyle = 'rgba(236,231,255,.12)'; c.fillRect(bx, ay + histH - 2, bw, 2); continue; }
    const h = Math.max(3, histH * Math.hypot(br.re, br.im) / (maxA || 1));
    c.fillStyle = PAL_CSS[P.ci(br)]; rrect(c, bx, ay + histH - h, Math.max(bw, 0.6), h, Math.min(3, bw / 2)); c.fill();
  }
  // a hairline between the amplitudes and coherence
  c.fillStyle = 'rgba(92,80,150,.5)'; c.fillRect(x, ay + histH + Math.round(gCoh / 2) - 0.5, pw, 1);
  // coherence: label and time left on one line, then the bar
  const ly = ay + histH + gCoh + labH, by = ly + gBar;
  txt(c, 'COHERENCE', x, ly, fontHud(10.5, 700), low ? COLS.red : COLS.chalk, 'left', 1.4);
  txt(c, P.fridge > 0 ? (pw >= 200 ? '15 mK · ' : '') + (P.fridge > 1e6 ? '∞' : P.fridge.toFixed(0) + 's') : P.nq > 0 ? (pw >= 200 ? 'T₂ ≈ ' : '') + (P.drain > 0 ? P.coh / P.drain : 0).toFixed(1) + ' s' : P.coh < CFG.coh.max ? 'cooling' : 'ready', x + pw, ly, fontHud(11, 700), cc, 'right');
  c.fillStyle = 'rgba(236,231,255,.1)'; rrect(c, x, by, pw, barH, barH / 2); c.fill();
  if (f > 0) { c.save(); c.shadowColor = cc; c.shadowBlur = low ? 10 + 6 * Math.sin(Game.rt * 10) : 7; c.fillStyle = cc; rrect(c, x, by, Math.max(barH, pw * f), barH, barH / 2); c.fill(); c.restore(); }
  c.fillStyle = 'rgba(10,8,22,.55)'; for (const q of [0.25, 0.5, 0.75]) c.fillRect(x + pw * q - 0.75, by + 2, 1.5, barH - 4);
  // mass, and while a black hole is about, how heavy a hole you can still outrun
  const my = by + barH + massH, lim = Mass.outruns(n), kg = Math.max(1, n) * Mass.KG + ' kg';
  txt(c, pw >= 200 ? 'MASS ' + kg : kg, x, my, fontHud(10, 700), COLS.chalk);
  if (n && Holes.list.length) txt(c, (pw >= 250 ? 'outruns ' : '') + (lim === Infinity ? 'any hole' : lim < 0.3 ? 'no hole' : '< ' + fmtMass(+lim.toPrecision(2)) + ' M☉'), x + pw, my, fontHud(10, 700), P.held ? COLS.red : COLS.dim, 'right');
  const y = Y0;
  let py = y - 12; // power-ups (and insurance left)
  const side = Input.touchMode, line = (s, col) => { txt(c, s, side ? x + pw : x, py, fontHud(10.5, 600), col, side ? 'right' : 'left'); py -= 16; }; // on a touch screen the focus button is above the left end
  if (Mods.immortal > 0 && Game.mode === 'arcade') line('∞ quantum immortality × ' + Mods.immortal + (Mods.school === 'sd' ? ' · no use now' : ''), Mods.school === 'sd' ? COLS.dim : COLS.gold);
  if (sd && P.fate.length > 1) line('then ' + P.fate.slice(1).map(u => P.fateShort(u)).join(', then '), COLS.chalk); // Initial conditions: the hits after the next one
  if (Mods.school === 'qb' && Game.mode === 'arcade') line('ℚ rerolls this wave · ' + P.rerolls, '#8cd4ff');
  if (P.shield) line('⊡ Zeno shield ready', COLS.cyan);
  if (P.foldCd > 0 && P.nq > 0) line('Ĥ† recharging', COLS.dim);
  // the power-ups themselves are in the tray (bottom middle), with their timers
  const top = py < y - 12 ? py + 4 : Y0;
  return { x: X0, y: top, w: cw, h: B - top };
}

function drawOffscreen(c, Wc, Hc) {
  const m = 22, cx = Wc / 2, cy = Hc / 2;
  for (const e of Game.enemies) {
    if (e.dead || e.hideArrow) continue;
    const [sx, sy] = worldToCss(ix(e.x), iy(e.y));
    if (sx > -10 && sx < Wc + 10 && sy > -10 && sy < Hc + 10) continue;
    const ar = e.def.arrow, dx = sx - cx, dy = sy - cy, k = Math.min((cx - m - (e.boss ? 18 : 0)) / Math.abs(dx || 1e-6), (cy - m - (e.boss ? 18 : 0)) / Math.abs(dy || 1e-6)), s = e.boss ? 20 + 3 * Math.sin(Game.rt * 7) : ar ? 9 + 2 * Math.sin(Game.rt * 6) : 6;
    if (e.boss) { // the boss gets a proper marker: a big arrow, and its name and health on a plate beside it
      const ex = cx + dx * k, ey = cy + dy * k, a = Math.atan2(dy, dx);
      c.save(); c.translate(ex, ey); c.rotate(a); c.fillStyle = COLS.red; c.strokeStyle = '#0c0a18'; c.lineWidth = 3;
      c.beginPath(); c.moveTo(s, 0); c.lineTo(-s * 0.8, -s * 0.75); c.lineTo(-s * 0.35, 0); c.lineTo(-s * 0.8, s * 0.75); c.closePath(); c.stroke(); c.fill(); c.restore();
      const lab = e.bossDef.name + ' · ' + Math.ceil(100 * clamp(e.hp / e.maxHp, 0, 1)) + '%';
      c.font = fontHud(11, 700); const w = c.measureText(lab).width + 14, lx = clamp(ex - Math.cos(a) * 34 - w / 2, 8, Wc - w - 8), ly = clamp(ey - Math.sin(a) * 30 - 10, 8, Hc - 28);
      c.fillStyle = 'rgba(10,8,22,.88)'; c.fillRect(lx, ly, w, 20); c.fillStyle = COLS.red; c.fillRect(lx, ly, 2, 20);
      txt(c, lab, lx + 8, ly + 14, fontHud(11, 700), COLS.chalk, 'left');
      continue;
    }
    c.save(); c.translate(cx + dx * k, cy + dy * k); c.rotate(Math.atan2(dy, dx));
    c.globalAlpha = e.boss || ar ? 0.95 : 0.6; c.fillStyle = ar ? PAL_CSS[PI_[ar]] : PAL_CSS[e.col];
    c.beginPath(); c.moveTo(s, 0); c.lineTo(-s * 0.8, -s * 0.7); c.lineTo(-s * 0.8, s * 0.7); c.closePath(); c.fill(); c.restore();
  }
  c.globalAlpha = 1;
}

// the measurement: the world nearly stops, and the odds appear right next to the cat that was touched
function drawMeasurement(c, Wc, Hc) {
  const m = Player.meas, f = clamp(m.t / m.dur, 0, 1);
  if (m.u === undefined) m.u = m.kind === 'full' ? (randi(0, m.n - 1) + rand(0.25, 0.75)) / m.n : m.out ? 1 - m.p + m.p * rand(0.2, 0.8) : (1 - m.p) * rand(0.15, 0.85);
  const k = m.fixed ? 1 : clamp(m.t / (m.dur * 0.55), 0, 1), u = clamp(m.u + Math.cos(k * PI * 5.5) * (1 - easeOutCubic(k)) * 0.45, 0, 1); // the needle wobbles, then settles
  const [cx, cy] = worldToCss(ix(m.x), iy(m.y)), bw = Math.min(220, Wc - 40), bh = 10, bad = m.kind === 'hit' && m.p >= 0.5;
  const x = clamp(cx - bw / 2, 16, Wc - bw - 16), y = clamp(cy - 92, 70, Hc - 120);
  c.globalAlpha = f < 0.06 ? f / 0.06 : f > 0.86 ? (1 - f) / 0.14 : 1;
  c.fillStyle = 'rgba(12,10,24,.82)'; c.fillRect(x - 12, y - 44, bw + 24, bh + 78);
  c.strokeStyle = bad ? 'rgba(255,59,85,.9)' : 'rgba(58,49,102,1)'; c.lineWidth = bad ? 2 : 1; c.strokeRect(x - 11.5, y - 43.5, bw + 23, bh + 77);
  const big = m.kind === 'hit' ? fmtFrac(m.p) : m.kind === 'region' ? fmtFrac(m.p) : '1 of ' + m.n;
  txt(c, { hit: m.fixed ? 'ALREADY DECIDED' : 'P(DEAD)', region: 'OBSERVED · P(' + (m.labelYes || 'HERE') + ')', full: 'DECOHERENCE' }[m.kind], x, y - 28, fontHud(9.5, 700), COLS.dim, 'left', 1.6);
  if (m.fixed) txt(c, 'needed ' + m.fixed, m.out ? x : x + bw, y - 13, fontHud(12, 700), m.out ? RISK.bad : RISK.ok, m.out ? 'left' : 'right'); // on the side where the needle isn't
  else txt(c, big, x + bw, y - 10, fontHud(24, 800), m.kind === 'hit' && bad ? RISK.bad : m.kind !== 'hit' || m.p >= 0.2 ? RISK.low : RISK.ok, 'right');
  if (m.kind === 'full') for (let i = 0; i < m.n; i++) { c.fillStyle = PAL_CSS[Math.floor(i / m.n * PHASE_N) % PHASE_N]; c.fillRect(x + i * bw / m.n + 0.5, y, bw / m.n - 1, bh); }
  else { const w0 = bw * (1 - m.p); c.fillStyle = RISK.ok; c.fillRect(x, y, w0, bh); c.fillStyle = m.kind === 'hit' ? RISK.bad : RISK.low; c.fillRect(x + w0, y, bw - w0, bh); }
  const nx = x + u * bw;
  c.fillStyle = '#fff'; c.beginPath(); c.moveTo(nx, y - 2); c.lineTo(nx - 6, y - 9); c.lineTo(nx + 6, y - 9); c.closePath(); c.fill(); c.fillRect(nx - 1, y - 2, 2, bh + 5);
  if (k >= 1) {
    const [s, col] = m.kind === 'hit' ? [m.out ? 'DEAD' : 'ALIVE', m.out ? RISK.bad : RISK.ok] : m.kind === 'region' ? [(m.out ? 'Found ' : 'Not ') + (m.labelYes || '').toLowerCase(), RISK.low] : ['One cat left', PAL_CSS[m.ci] || COLS.chalk];
    txt(c, s, x + bw / 2, y + bh + 24, fontSerif(20, 700), col, 'center');
  }
  c.strokeStyle = 'rgba(236,231,255,.35)'; c.lineWidth = 1; c.beginPath(); c.moveTo(clamp(cx, x, x + bw), y + bh + 34); c.lineTo(cx, cy - 12); c.stroke(); // a leader line to the cat
  c.globalAlpha = 1;
}

// one message, held still on a dark plate so the bullets behind it never make it hard to read
function drawBanner(c, bn, Wc, Hc) {
  // 'narrow' here means any phone, upright (narrow) or on its side (short)
  const narrow = Wc < 640 || Hc < 520, tf = fontHud(narrow ? 14.5 : 27, 700), sf = fontSerif(narrow ? 13 : 17.5), mw = Math.min(600, Wc - 48), lh = narrow ? 18 : 23;
  const a = bn.t < 0.15 ? bn.t / 0.15 : bn.t > bn.dur - 0.35 ? Math.max(0, (bn.dur - bn.t) / 0.35) : 1;
  c.font = sf; const lines = bn.sub ? wrapText(c, bn.sub, mw).slice(0, narrow ? 2 : 3) : [];
  setLS(c, narrow ? 2 : 3); c.font = tf; const tw = c.measureText(bn.title).width; setLS(c, 0);
  c.font = sf; const sw = lines.reduce((m, l) => Math.max(m, c.measureText(l).width), 0);
  const w = Math.min(Wc - 24, Math.max(tw, sw) + (narrow ? 32 : 48)), h = (narrow ? 44 : 54) + lines.length * lh, y = Hc * (Hc < 520 ? 0.4 : 0.34), x = Wc / 2 - w / 2, top = narrow ? 28 : 34;
  plate = [x, y - top, x + w, y - top + h].map(v => v * HUD_S);
  const col = bn.prio >= 5 ? 'rgba(255,59,85,' : bn.prio >= 4 ? 'rgba(255,63,180,' : rgba(COL.hud, '').slice(0, -1);
  c.globalAlpha = a * 0.9; c.fillStyle = 'rgba(10,8,22,.86)'; c.fillRect(x, y - top, w, h);
  c.globalAlpha = a; c.fillStyle = col + '.9)'; c.fillRect(x, y - top, w, 2);
  c.shadowColor = col + '.55)'; c.shadowBlur = 14; txt(c, bn.title, Wc / 2, y, tf, COLS.chalk, 'center', narrow ? 2 : 3); c.shadowBlur = 0;
  c.textAlign = 'center'; c.font = sf; c.fillStyle = '#d6cff4'; lines.forEach((l, i) => c.fillText(l, Wc / 2, y + (narrow ? 22 : 28) + i * lh));
  c.globalAlpha = 1;
}

const cardAlpha = cd => { const f = cd.t / cd.dur; return f < 0.08 ? f / 0.08 : cd.t > cd.dur - CARD_FADE ? Math.max(0, (cd.dur - cd.t) / CARD_FADE) : 1; };
// a long name (several laws at once) gets smaller until it takes no more than n lines
function fitName(c, s, size, mw, n) { for (c.font = fontName(size); size > 17 && wrapText(c, s, mw).length > n; c.font = fontName(size)) size *= 0.94; return size; }
function drawCard(c, cd, Wc, Hc) {
  const a = cardAlpha(cd), narrow = Wc < 640 || Hc < 520, mw = Wc - 48;
  if (!cd.exp) { // a wave: three short lines on a plate, then out of the way (sideways, the plate stays clear of the score and the pause button)
    const y0 = Hc * (Hc < 520 ? 0.22 : 0.3), size = fitName(c, cd.name, Math.min(narrow ? 22 : 46, Wc / 15, Hc / 10), mw, 2), room = Wc - (Hc < 520 ? 256 : 80), lf = fontSerif(narrow ? 13.5 : 18), gf = fontHud(narrow ? 10.5 : 12, 700);
    c.font = gf; setLS(c, 3); const gl = wrapTag(c, cd.tag || 'WAVE ' + cd.n, room), gw = Math.max(...gl.map(l => c.measureText(l).width)); setLS(c, 0);
    const y = y0 + (gl.length - 1) * 16; // the name's place: extra tag lines push it down, and the plate grows with them
    c.font = fontName(size); const nl = wrapText(c, cd.name, mw).slice(0, 2);
    c.font = lf; const ll = cd.line ? wrapText(c, cd.line, Math.min(620, room)).slice(0, 4) : [];
    const w = Math.min(Wc - 24, Math.max(...nl.map(l => { c.font = fontName(size); return c.measureText(l).width; }), ...ll.map(l => { c.font = lf; return c.measureText(l).width; }), gw, 260) + 56);
    const h = 40 + (gl.length - 1) * 16 + nl.length * size * 1.05 + ll.length * 24 + 17;
    plate = [Wc / 2 - w / 2, y0 - 30, Wc / 2 + w / 2, y0 - 30 + h].map(v => v * HUD_S);
    c.globalAlpha = a * 0.88; c.fillStyle = 'rgba(10,8,22,.86)'; c.fillRect(Wc / 2 - w / 2, y0 - 30, w, h);
    c.globalAlpha = a; c.fillStyle = cd.boss ? '#ff3fb4' : COLS.gold; c.fillRect(Wc / 2 - w / 2, y0 - 30, w, 2);
    gl.forEach((l, i) => txt(c, l, Wc / 2, y0 - 6 + i * 16, gf, cd.boss ? '#ff3fb4' : COLS.gold, 'center', 3));
    c.shadowColor = cd.boss ? 'rgba(255,63,180,.55)' : rgba(COL.hud, 0.45); c.shadowBlur = 20;
    c.textAlign = 'center'; c.font = fontName(size); c.fillStyle = COLS.chalk; nl.forEach((l, i) => c.fillText(l, Wc / 2, y + size * 0.95 + 5 + i * size * 1.05)); c.shadowBlur = 0;
    const ly = y + size * 0.95 + 5 + (nl.length - 1) * size * 1.05 + 30;
    c.font = lf; c.fillStyle = '#d6cff4'; ll.forEach((l, i) => c.fillText(l, Wc / 2, ly + i * 24));
    c.globalAlpha = 1; return;
  }
  // a new experiment, between waves: aim and method, set out like a lab sheet, with its epigraph
  const y = Hc * (Hc < 520 ? 0.16 : 0.24);
  c.globalAlpha = a; c.textAlign = 'center';
  setLS(c, 5); c.font = fontHud(narrow ? 11 : 13, 700); c.fillStyle = COLS.gold;
  const tl = wrapTag(c, cd.tag || 'WAVE ' + cd.n, Wc - 40); tl.forEach((l, i) => c.fillText(l, Wc / 2, y - (tl.length - 1 - i) * 16)); setLS(c, 0);
  const size = fitName(c, cd.name, Math.min(narrow ? 24 : 56, Wc / 15, Hc / 9), mw, Hc < 520 ? 1 : 2);
  c.shadowColor = rgba(COL.hud, 0.45); c.shadowBlur = 24;
  const nl = para(c, cd.name, Wc / 2, y + size + 12, mw, size * 1.05, fontName(size), COLS.chalk); c.shadowBlur = 0;
  let yy = y + size + 12 + (nl.length - 1) * size * 1.05;
  const gap = narrow ? 28 : 34; if (cd.line) yy += gap + (para(c, cd.line, Wc / 2, yy + gap, Math.min(640, mw), narrow ? 19 : 23, fontSerif(narrow ? 13.5 : 17.5), COLS.soft).length - 1) * (narrow ? 19 : 23);
  const w = Math.min(620, Hc < 520 ? Wc - 256 : mw), lab = (k, txtS, yy0) => { txt(c, k, Wc / 2 - w / 2, yy0, fontHud(10.5, 700), COLS.gold, 'left', 1.6); return para(c, txtS, Wc / 2 - w / 2 + 78, yy0, w - 78, 21, fontSerif(narrow ? 13 : 16.5), COLS.chalk, 'left').length; };
  c.font = fontSerif(narrow ? 13 : 16.5); const n1 = wrapText(c, cd.exp.aim, w - 78).length, n2 = wrapText(c, cd.exp.method, w - 78).length, hgt = (n1 + n2) * 21 + 34;
  c.globalAlpha = a * 0.9; c.fillStyle = 'rgba(12,10,24,.78)'; c.fillRect(Wc / 2 - w / 2 - 14, yy + 14, w + 28, hgt); c.strokeStyle = rgba(COL.hud2, 0.35); c.lineWidth = 1; c.strokeRect(Wc / 2 - w / 2 - 13.5, yy + 14.5, w + 27, hgt - 1);
  c.globalAlpha = a; const k1 = lab('AIM', cd.exp.aim, yy + 36); lab('METHOD', cd.exp.method, yy + 36 + k1 * 21 + 6);
  let ey = yy + 14 + hgt + 30;
  if (cd.exp.epi && Hc >= 420) {
    const [q, who] = cd.exp.epi, ew = Math.min(560, mw), qf = fontSerif(narrow ? 12.5 : 16, 400, true); c.font = qf; const nq = wrapText(c, '“' + q + '”', ew).length;
    if (ey + nq * 21 + 34 < Hc - 24) { // no room for the quotation: leave it out
      c.globalAlpha = a * 0.92; para(c, '“' + q + '”', Wc / 2, ey, ew, 21, qf, COLS.soft);
      txt(c, '— ' + who, Wc / 2 + ew / 2, ey + nq * 21 + 4, fontSerif(narrow ? 12.5 : 14, 400, true), COLS.dim, 'right');
      ey += nq * 21 + 34;
    }
  }
  if (cd.t > 0.8) { c.globalAlpha = a * (0.55 + 0.3 * Math.sin(Game.rt * 4)); txt(c, Input.touchMode ? 'TAP TO BEGIN' : 'PRESS ANY KEY TO BEGIN', Wc / 2, Math.min(Hc - 30, ey), fontHud(10.5, 700), COLS.dim, 'center', 2.4); }
  c.textAlign = 'center'; c.globalAlpha = 1;
}

function drawReticle(c, x, y) {
  const n = Player.n, t = Game.rt;
  c.lineWidth = 2;
  for (let k = 0; k < Math.min(n, 64); k++) { c.strokeStyle = PAL_CSS[Player.ci(Player.branches[k])]; c.beginPath(); c.arc(x, y, 11, k / n * TAU + t, (k + 1) / n * TAU + t - (n > 1 ? 0.12 : 0)); c.stroke(); }
  c.strokeStyle = 'rgba(236,231,255,.9)'; c.lineWidth = 1.5; c.beginPath();
  for (let k = 0; k < 4; k++) { const a = k * PI / 2; c.moveTo(x + Math.cos(a) * 15, y + Math.sin(a) * 15); c.lineTo(x + Math.cos(a) * 21, y + Math.sin(a) * 21); }
  c.stroke(); c.fillStyle = '#fff'; c.fillRect(x - 1, y - 1, 2, 2);
}

function drawTouch(c) {
  for (const k of ['move', 'aim']) {
    const s = Input.sticks[k]; if (!s) continue;
    c.strokeStyle = 'rgba(236,231,255,.3)'; c.lineWidth = 1.5; c.beginPath(); c.arc(s.ox, s.oy, 58, 0, TAU); c.stroke();
    const dx = s.x - s.ox, dy = s.y - s.oy, d = Math.hypot(dx, dy), m = Math.min(d, 58);
    dot(c, s.ox + (d ? dx / d * m : 0), s.oy + (d ? dy / d * m : 0), 24, rgba(k === 'aim' ? COL.hud2 : COL.hud, 0.45));
  }
}
