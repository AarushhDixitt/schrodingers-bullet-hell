// Bottom right: a short list of news (lost cats, close calls, power-ups), newest at the bottom, and above the corner the split
// times: how long every wave took, against your best run.
#include "game/hud/hud.h"
#include "game/waves.h"
#include "meta/settings.h"

namespace hud {
struct Item { string text, detail; Rgb col; double t = 0, y = -1; int n = 1; }; static vector<Item> items;
static Rgb colourOf(const string& name) { if (name == "chalk") return tint::chalk; if (name == "dim") return tint::dim; if (name == "gold") return tint::gold; if (name == "cyan") return tint::cyan; if (name == "red") return tint::red; if (name[0] == '#') return parseHex(name); int h = hueByName(name); return h < 0 ? tint::chalk : PAL[h]; }
void addNews(const FeedLine& f) {
  if (game.mode == Mode::Attract) return; if (!items.empty() && items.back().text == f.text && items.back().t < 2.5) { items.back().n++; items.back().t = 0; return; } // the same again: "×2"
  items.push_back({f.text, f.detail, colourOf(f.colour)}); if (items.size() > 8) items.erase(items.begin());
}
void clearNews() { items.clear(); }
bool logEmpty() { return items.empty(); }

bool splitsShown() { return settings.splits && game.mode == Mode::Arcade && director.has; }
static double splitsTop(double b) { return splitsShown() ? b - (least(5, double(game.stats.waveTimes.size())) + 2) * 17 - 24 : b; }
Box log(Canvas& c, double r, double b, double ceiling) {
  double dt = game.real, line = 25; std::erase_if(items, [&](Item& i) { return (i.t += dt) > 6; }); static vector<Item> demo; if (items.empty() && !arranging) return {};
  if (items.empty() && demo.empty()) demo = {{"Superposition · 4 cats", "", tint::cyan, 1}, {"Measured · you survived", "", tint::chalk, 1}, {"Power-up · no drain", "", tint::gold, 1}}; auto& all = items.empty() ? demo : items;
  double base = splitsTop(b) - (splitsShown() ? 12 : 0); if (splitsShown() && base - ceiling < line * 3) { base = b; r -= 226; } // no room above the split times: beside them
  size_t n = std::min(all.size(), size_t(most(1, std::floor((base - ceiling) / line)))); Box box; c.base = Base::Middle;
  for (size_t i = 0; i < n; i++) {
    Item& e = all[all.size() - n + i]; double to = base - double(n - 1 - i) * line - 10; e.y = e.y < 0 ? to : e.y + (to - e.y) * damp(12, dt); double a = least(1, e.t / 0.2) * clamp(6 - e.t, 0, 1) * (0.55 + 0.45 * double(i + 1) / double(n)), x = r + (1 - easeOut(least(1, e.t / 0.25))) * 30;
    c.font = serif(14); string s = e.text + (e.n > 1 ? str("  ×%d", e.n) : ""); double dw = e.detail.empty() ? 0 : c.measureText(e.detail) + 12, w = c.measureText(s) + dw + 22; c.alpha = a * 0.8; c.fillStyle = ink(tint::glass, 0.82); c.fillRect(x - w, e.y - 11, w, 22); box = box.with({x - w, e.y - 11, w, 22});
    c.alpha = a; c.fillStyle = e.col; c.fillRect(x - w, e.y - 11, 2, 22); c.align = Align::Right; if (dw) { c.fillStyle = tint::dim; c.fillText(e.detail, x - 10, e.y + 1); } c.fillStyle = e.col; c.fillText(s, x - 10 - dw, e.y + 1);
  }
  c.alpha = 1; c.base = Base::Line; c.align = Align::Left; return box;
}
Box splits(Canvas& c, double r, double b) {
  if (!splitsShown()) return {}; auto& all = game.stats.waveTimes; size_t n = std::min<size_t>(5, all.size()); double line = 17, now = game.stats.time - director.t0; int rows = int(n) + 2; double y0 = b - rows * line - 10, x0 = r - 200, before = all.empty() ? 0 : all.back().cum;
  c.fillStyle = ink(tint::glass, 0.6); c.fillRect(x0 - 8, y0 - 14, 216, rows * line + 16); auto row = [&](int i, const string& name, double t, const string& d, Rgb col) { double y = y0 + i * line; text(c, name, x0, y, label(11), tint::dim); text(c, fmtSplit(t), x0 + 110, y, label(11), tint::chalk, Align::Right); if (!d.empty()) text(c, d, r, y, label(11, true), col, Align::Right); };
  auto diff = [](double d) { return string(d <= 0 ? "−" : "+") + str("%.1f", std::abs(d)); }; auto col = [](double d) { return d <= 0 ? tint::green : tint::red; };
  for (size_t i = 0; i < n; i++) { auto& w = all[all.size() - n + i]; string d = w.hasDiff ? diff(w.diff) : ""; row(int(i), str("WAVE %d", w.n), w.t, w.gold ? "★ " + (d.empty() ? "gold" : d) : d, w.gold ? tint::gold : col(w.diff)); }
  double pb = game.pace.wave ? game.pace.wave(director.def.n) : -1, d = before + now - pb; bool show = pb >= 0 && director.phase != Director::Clear; row(int(n), str("▸ WAVE %d", director.def.n), now, show ? diff(d) : "", col(d)); row(int(n) + 1, "TOTAL", game.stats.time, game.pace.total > 0 ? "PB " + fmtSplit(game.pace.total) : "", tint::dim);
  return {x0 - 8, y0 - 14, 216, rows * line + 16};
}
}
