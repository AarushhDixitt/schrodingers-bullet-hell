// Bottom left: the state of the cat. How many there are and what a hit would cost, the amplitude of each one, coherence as a
// thick bar, and how heavy they are together.
#include "game/hud/hud.h"
#include "meta/mods.h"
#include "platform/input.h"
#include "space/holes.h"
#include "space/mass.h"

namespace hud {
static string brief(double u) { string s = Player::fateText(u); for (auto w : {" cats", "exactly "}) s = replaceAll(s, w, ""); return replaceAll(s, " to ", "–"); }

Box psi(Canvas& c, double L, double B) {
  if (game.mode == Mode::Attract && !arranging) return {};
  // from top to bottom with fixed gaps, so that nothing touches: band, header, amplitudes, coherence, mass
  Player& P = player; bool narrow = at.narrow, low = at.low, tight = low || (narrow && input::touch); double pw = narrow ? (input::touch ? 164 : 196) : low ? 214 : 276, pad = tight ? 10 : 12;
  double band = tight ? 7 : 10, gHead = tight ? 8 : 11, headH = tight ? 31 : 34, gHist = tight ? 7 : 10, histH = low ? 12 : tight ? 16 : 30, gCoh = tight ? 11 : 15, labH = 10, gBar = tight ? 6 : 8, barH = tight ? 8 : 11, massH = tight ? 17 : 21;
  double cardH = band + gHead + headH + gHist + histH + gCoh + labH + gBar + barH + massH + pad, X = L - 6, Y = B - cardH, cw = pw + 2 * pad, x = X + pad, now = game.now; bool wide = pw >= 200;
  double f = clamp(P.coh / cfg.coh.max, 0, 1); bool blink = game.cohFlash > 0 && std::sin(now * 40) > 0, poor = f < 0.22 && P.fridge <= 0; Rgb cc = blink ? risk::bad : P.fridge > 0 ? hex(0xbfe9ff) : f > 0.5 ? risk::ok : f > 0.22 ? risk::low : risk::bad;
  auto card = [&](double inset) { c.beginPath(); c.roundRect(X + inset, Y + inset, cw - 2 * inset, cardH - 2 * inset, 10); };

  // dark glass, with a band across the top in the colour of the coherence: cyan is fine, gold means fold soon, red is about to collapse
  c.fillStyle = c.linear(0, Y, 0, B, {{0, ink(Rgb{22, 18, 44}, 0.92)}, {1, ink(Rgb{10, 8, 22}, 0.92)}}); card(0); c.fill();
  c.alpha = poor ? 0.75 + 0.25 * std::sin(now * 10) : 0.95; c.fillStyle = cc; c.beginPath(); c.roundRect(X, Y, cw, band, 10, 10, 0, 0); c.fill(); c.alpha = 1; c.strokeStyle = ink(Rgb{92, 80, 150}, 0.75); c.lineWidth = 1; card(0.5); c.stroke();

  int n = P.dead ? 0 : P.n(); double hy = Y + band + gHead; text(c, "|ψ⟩", x, hy + 22, serif(22), tint::chalk);
  text(c, P.dead ? string("|dead⟩") : n == 1 ? string("1 cat") : str("%d cats", n), x + 42, hy + 13, label(12.5, true), tint::chalk);
  if (wide) text(c, P.dead ? string("collapsed") : n == 1 ? string("classical") : str("%d qubit%s", P.splits, P.splits > 1 ? "s" : ""), x + 42, hy + 29, label(10), tint::dim);
  bool fated = run::is("sd") && !P.fate.empty() && !P.dead, safe = fated && P.fated(); string odds = fated ? (safe ? "SAFE" : brief(P.fate[0])) : n <= 1 ? "1" : fmtFrac(1.0 / n); // Superdeterminism: no odds, the next hit is decided already
  text(c, odds, x + pw, hy + 15, label(low ? 16 : 19, true), fated ? (safe ? risk::ok : risk::bad) : n <= 1 ? risk::bad : n == 2 ? risk::low : risk::ok, Align::Right); text(c, fated ? (safe ? "next hit" : "cats needed") : wide ? "P(dead | hit)" : "P(dead|hit)", x + pw, hy + 31, serif(11.5), tint::dim, Align::Right);

  // one bar for every place the cat could be in
  double ay = hy + headH + gHist, tall = 0; int slots = P.dead ? 1 : 1 << P.splits; double gap = slots > 64 ? 0 : slots > 16 ? 1 : 3, bw = (pw - gap * (slots - 1)) / slots; static vector<const Cat*> by; by.assign(size_t(slots), nullptr);
  for (auto& b : P.cats) { if (b.bits < slots) by[size_t(b.bits)] = &b; tall = most(tall, b.weight()); } if (!tall) tall = 1;
  for (int k = 0; k < slots; k++) {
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
  if (fated) { bool many = P.fate.size() > 1; string need; if (many) { for (double u : P.fate) need += (need.empty() ? "" : ", ") + brief(u); need += " cats"; } else need = "needs " + Player::fateText(P.fate[0]); string full = string("λ next hit") + (many ? "s" : "") + " · " + need; c.font = label(10.5); line(c.measureText(full) > pw ? "λ " + need : full, safe ? risk::ok : risk::bad); }
  if (run::is("qb") && game.mode == Mode::Arcade) line(str("ℚ rerolls this wave · %d", P.rerolls), hex(0x8cd4ff));
  if (P.shield) line("⊡ Zeno shield ready", tint::cyan);
  if (P.foldCd > 0 && P.splits) line("Ĥ† recharging", tint::dim);
  double top = py < Y - 12 ? py + 4 : Y; return {X, top, cw, B - top};
}
}
