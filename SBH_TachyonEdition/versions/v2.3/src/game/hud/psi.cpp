// Bottom left: the state of the cat. How many there are and what a hit would cost, the amplitude of each one, coherence as a
// thick bar, and how heavy they are together.
#include "game/hud/hud.h"
#include "meta/mods.h"
#include "platform/input.h"
#include "space/holes.h"
#include "space/mass.h"

namespace hud {
bool fateOn() { return run::is("sd") && !player.fate.empty() && !player.dead; }
static void flat(Canvas& c, std::string_view s, double x, double y, Font f, Ink col, Align a) { c.font = f; c.align = a; c.fillStyle = col; c.fillText(s, x, y); c.align = Align::Left; } // without the dark edge of the other letters: these stand on a bright box
// Superdeterminism: the numbers of cats that survive the next hit are lit. A pointer stands above your own number, which is red while it isn't one of them.
// The boxes are what splitting gives you, and one more when a hit has left you with another number (3, 5, 6, 7 ...)
static void fateRow(Canvas& c, double x, double y, double w, double h) {
  const auto& f = Player::fateOf(player.fate[0]); const int mine = clamp(player.n(), 1, 16); vector<int> row = {1, 2, 4, 8, 16}; if (auto at = std::lower_bound(row.begin(), row.end(), mine); *at != mine) row.insert(at, mine);
  const double gap = 4, bw = (w - gap * double(row.size() - 1)) / double(row.size()); double bx = x;
  for (int cats : row) {
    bool lit = cats >= f.least && cats <= f.most, here = cats == mine; double size = least(h * 0.56, bw * (cats == 16 ? 0.4 : 0.46)), mid = bx + bw / 2; c.beginPath(); c.roundRect(bx, y, bw, h, 5);
    c.fillStyle = lit ? ink(risk::ok) : here ? ink(risk::bad) : ink(tint::chalk, 0.07); c.fill(); if (!lit && !here) { c.strokeStyle = ink(Rgb{154, 147, 196}, 0.4); c.lineWidth = 1; c.stroke(); }
    flat(c, cats == 16 ? string("16+") : str("%d", cats), mid - 0.5, y + h / 2 + size * 0.39, label(size, true), lit ? ink(tint::plate) : here ? ink(WHITE) : ink(Rgb{190, 184, 222}, 0.7), Align::Center);
    if (here) { c.beginPath(); c.poly({{mid, y - 2}, {mid - 6, y - 10}, {mid + 6, y - 10}}); c.fillStyle = WHITE; c.fill(); }
    bx += bw + gap;
  }
}

Box psi(Canvas& c, double L, double B) {
  if (game.mode == Mode::Attract && !arranging) return {};
  // from top to bottom with fixed gaps, so that nothing touches: band, header, amplitudes, coherence, mass
  Player& P = player; bool narrow = at.narrow, low = at.low, tight = low || (narrow && input::touch); double pw = narrow ? (input::touch ? 164 : 196) : low ? 214 : 276, pad = tight ? 10 : 12;
  bool fated = fateOn(), safe = fated && P.fated(); double band = tight ? 7 : 10, gHead = tight ? 8 : 11, headH = tight ? 31 : 34, gHist = fated ? (tight ? 15 : 13) : tight ? 7 : 10, histH = fated ? (tight ? 21 : 34) : low ? 12 : tight ? 16 : 30, gCoh = tight ? 11 : 15, labH = 10, gBar = tight ? 6 : 8, barH = tight ? 8 : 11, massH = tight ? 17 : 21;
  double cardH = band + gHead + headH + gHist + histH + gCoh + labH + gBar + barH + massH + pad, X = L - 6, Y = B - cardH, cw = pw + 2 * pad, x = X + pad, now = game.now; bool wide = pw >= 200;
  double f = clamp(P.coh / cfg.coh.max, 0, 1); bool blink = game.cohFlash > 0 && std::sin(now * 40) > 0, poor = f < 0.22 && P.fridge <= 0; Rgb cc = blink ? risk::bad : P.fridge > 0 ? hex(0xbfe9ff) : f > 0.5 ? risk::ok : f > 0.22 ? risk::low : risk::bad;
  auto card = [&](double inset) { c.beginPath(); c.roundRect(X + inset, Y + inset, cw - 2 * inset, cardH - 2 * inset, 10); };

  // dark glass, with a band across the top in the colour of the coherence: cyan is fine, gold means fold soon, red is about to collapse
  c.fillStyle = c.linear(0, Y, 0, B, {{0, ink(Rgb{22, 18, 44}, 0.92)}, {1, ink(Rgb{10, 8, 22}, 0.92)}}); card(0); c.fill();
  c.alpha = poor ? 0.75 + 0.25 * std::sin(now * 10) : 0.95; c.fillStyle = cc; c.beginPath(); c.roundRect(X, Y, cw, band, 10, 10, 0, 0); c.fill(); c.alpha = 1; c.strokeStyle = ink(Rgb{92, 80, 150}, 0.75); c.lineWidth = 1; card(0.5); c.stroke();

  int n = P.dead ? 0 : P.n(); double hy = Y + band + gHead; text(c, "|ψ⟩", x, hy + 22, serif(22), tint::chalk);
  text(c, P.dead ? string("|dead⟩") : n == 1 ? string("1 cat") : str("%d cats", n), x + 42, hy + 13, label(12.5, true), tint::chalk);
  if (wide) text(c, P.dead ? string("collapsed") : n == 1 ? string("classical") : str("%d qubit%s", P.splits, P.splits > 1 ? "s" : ""), x + 42, hy + 29, label(10), tint::dim);
  string odds = fated ? (safe ? "SAFE" : (wide ? "NEEDS " : "") + Player::fateShort(P.fate[0])) : n <= 1 ? "1" : fmtFrac(1.0 / n);
  if (fated) { // no odds, the next hit is decided already: a filled badge, so that it stands out from the odds of the other interpretations
    double y = wide ? hy + 4 : hy - 3; c.font = label(tight ? 15.5 : 17, true); double w = c.measureText(odds) + 14; c.beginPath(); c.roundRect(x + pw - w, y, w, 21, 5); c.fillStyle = safe ? risk::ok : risk::bad; c.fill(); flat(c, odds, x + pw - 7, y + 16.5, label(tight ? 15.5 : 17, true), safe ? ink(tint::plate) : ink(WHITE), Align::Right);
  } else text(c, odds, x + pw, hy + 15, label(low ? 16 : 19, true), n <= 1 ? risk::bad : n == 2 ? risk::low : risk::ok, Align::Right);
  if (!fated || !wide) text(c, fated ? (safe ? "next hit" : "cats needed") : wide ? "P(dead | hit)" : "P(dead|hit)", x + pw, hy + 31, serif(11.5), tint::dim, Align::Right);

  // one bar for every place the cat could be in. A decided hit has no use for them
  double ay = hy + headH + gHist, tall = 0; int slots = P.dead ? 1 : 1 << P.splits; double gap = slots > 64 ? 0 : slots > 16 ? 1 : 3, bw = (pw - gap * (slots - 1)) / slots; static vector<const Cat*> by; by.assign(size_t(slots), nullptr);
  for (auto& b : P.cats) { if (b.bits < slots) by[size_t(b.bits)] = &b; tall = most(tall, b.weight()); } if (!tall) tall = 1;
  if (fated) fateRow(c, x, ay, pw, histH); else for (int k = 0; k < slots; k++) {
    double bx = x + k * (bw + gap); const Cat* b = by[size_t(k)]; if (!b || P.dead) { c.fillStyle = ink(tint::chalk, 0.12); c.fillRect(bx, ay + histH - 2, bw, 2); continue; }
    double h = most(3, histH * std::sqrt(b->weight() / tall)); c.fillStyle = PAL[Player::hue(*b)]; if (bw < 3) c.fillRect(bx, ay + histH - h, most(bw, 0.6), h); else { c.beginPath(); c.roundRect(bx, ay + histH - h, bw, h, least(3, bw / 2)); c.fill(); }
  }
  c.fillStyle = ink(Rgb{92, 80, 150}, 0.5); c.fillRect(x, ay + histH + std::round(gCoh / 2) - 0.5, pw, 1);

  double ly = ay + histH + gCoh + labH, by0 = ly + gBar; text(c, "COHERENCE", x, ly, label(10.5, true), poor ? tint::red : tint::chalk, Align::Left, 1.4); // the bar, and how long it will last
  string left = P.fridge > 0 ? (wide ? "15 mK · " : "") + (P.fridge > 1e6 ? string("∞") : str("%.0fs", P.fridge)) : P.splits ? (wide ? "T₂ ≈ " : "") + str("%.1f s", P.drain > 0 ? P.coh / P.drain : 0) : P.coh < cfg.coh.max ? "cooling" : "ready"; text(c, left, x + pw, ly, label(11, true), cc, Align::Right);
  c.fillStyle = ink(tint::chalk, 0.1); c.beginPath(); c.roundRect(x, by0, pw, barH, barH / 2); c.fill();
  if (f > 0) { double w = most(barH, pw * f); c.shadowInk = cc; c.shadowBlur = poor ? 10 + 6 * std::sin(now * 10) : 7; c.fillStyle = cc; c.beginPath(); c.roundRect(x, by0, w, barH, barH / 2); c.fill(); c.shadowBlur = 0; }
  c.fillStyle = ink(tint::plate, 0.55); for (double q : {0.25, 0.5, 0.75}) c.fillRect(x + pw * q - 0.75, by0 + 2, 1.5, barH - 4);

  double my = by0 + barH + massH, most_ = mass::outruns(n); string kg = str("%.0f kg", std::max(1, n) * mass::KG); text(c, wide ? "MASS " + kg : kg, x, my, label(10, true), tint::chalk); // near a black hole: the heaviest one that you can still outrun
  if (n && !holes::list.empty()) text(c, (pw >= 250 ? "outruns " : "") + (std::isinf(most_) || most_ > 1e12 ? string("any hole") : most_ < 0.3 ? string("no hole") : "< " + holes::massText(most_) + " M☉"), x + pw, my, label(10, true), P.held ? tint::red : tint::dim, Align::Right);

  double py = Y - 12; auto line = [&](const string& s, Rgb col) { text(c, s, input::touch ? x + pw : x, py, label(10.5), col, input::touch ? Align::Right : Align::Left); py -= 16; }; // above the panel: what else is there
  if (run::immortal > 0 && game.mode == Mode::Arcade) { bool no = run::is("sd"); line(str("∞ quantum immortality × %d%s", run::immortal, no ? " · no use now" : ""), no ? tint::dim : tint::gold); }
  if (fated && P.fate.size() > 1) { string then; for (size_t i = 1; i < P.fate.size(); i++) then += (i > 1 ? ", then " : "then ") + Player::fateShort(P.fate[i]); line(then, tint::chalk); } // Initial conditions: the hits after the next one
  if (run::is("qb") && game.mode == Mode::Arcade) line(str("ℚ rerolls %d of %d", P.rerolls, mods.rerolls) + (P.rerolls < mods.rerolls ? str(" · evidence %d%%", int(P.evid)) : string()), hex(0x8cd4ff));
  if (P.shield) line("⊡ Zeno shield ready", tint::cyan);
  if (P.foldCd > 0 && P.splits) line("Ĥ† recharging", tint::dim);
  double top = py < Y - 12 ? py + 4 : Y; return {X, top, cw, B - top};
}
}
