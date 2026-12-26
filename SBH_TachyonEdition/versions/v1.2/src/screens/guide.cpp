// The field guide: how the game works, in six chapters. Most of it is in data/pages/guide.html; the moving pictures, the
// power-ups, the interpretations and the tips are added here.
#include "look/cats.h"
#include "look/pen.h"
#include "meta/mods.h"
#include "meta/save.h"
#include "screens/screens.h"

namespace screens::guide {
static constexpr const char* TABS[] = {"idea", "screen", "controls", "pickups", "modes", "tips"}; static int tab = 0; static bool built = false;
static void diagram(Canvas& c, double w, double h) { // 1, 2, 4, 8 cats, turning like they do in the game: corners of a line, a square, a cube
  int groups = w < 430 ? 3 : 4; double gw = w / groups, t = page::now; struct Turn { int a, b; double speed; }; static const vector<Turn> TURNS[4] = {{}, {}, {{0, 1, 0.55}}, {{0, 2, 0.7}, {1, 2, 0.43}}};
  for (int n = 0; n < groups; n++) {
    double cx = gw * (n + 0.5), cy = h * 0.42, kx = gw * (n >= 3 ? 0.13 : 0.16), ky = h * (n >= 3 ? 0.15 : 0.2); struct Spot { double x, y, size, depth; int hue; }; vector<Spot> at;
    for (int b = 0; b < 1 << n; b++) {
      double v[4] = {0, 0, 0, 0}, phase = 0, size = 1, depth = 0; for (int q = 0; q < n; q++) { bool bit = b >> q & 1; v[q] = bit ? 1 : -1; if (bit) phase += PI / (1 << q); } for (auto& r : TURNS[n]) { double s = std::sin(t * r.speed), k = std::cos(t * r.speed), i = v[r.a], j = v[r.b]; v[r.a] = i * k - j * s; v[r.b] = i * s + j * k; }
      if (n == 3) { double k = 3.2 / (3.2 - v[2] * 0.5); size = k; depth = v[2]; v[0] *= k; v[1] *= k; } double x = v[0], y = n >= 2 ? v[1] : 0; if (n == 1) { y = x * std::sin(t * 0.35); x *= std::cos(t * 0.35); } at.push_back({cx + x * kx, cy + y * ky, size, depth, phaseIndex(phase)});
    }
    pen::fainter(c, 0.3, [&] { for (int i = 0; i < int(at.size()); i++) for (int j = i + 1; j < int(at.size()); j++) if (int x = i ^ j; !(x & (x - 1))) pen::line(c, at[size_t(i)].x, at[size_t(i)].y, at[size_t(j)].x, at[size_t(j)].y, PAL[at[size_t(i)].hue], 1); }); // neighbours differ in one qubit
    std::stable_sort(at.begin(), at.end(), [](auto& a, auto& b) { return a.depth < b.depth; }); double base = least(30, h * 0.24) * (n >= 3 ? 0.85 : 1); for (auto& p : at) cats::draw(c, p.hue, cats::Open, p.x, p.y, base * p.size, -1, 0, nullptr, "classic");
    pen::word(c, plural(1 << n, "cat"), cx, h - 6, Font{Type::HudBold, 10.5}, hex(0x9a93c4)); if (n == groups - 1) continue; double ax = gw * (n + 1); c.strokeStyle = ink(WHITE, 0.45); c.lineWidth = 1.5; c.beginPath(); c.moveTo(ax - 12, cy); c.lineTo(ax + 10, cy); c.lineTo(ax + 4, cy - 5); c.moveTo(ax + 10, cy); c.lineTo(ax + 4, cy + 5); c.stroke(); pen::word(c, "Ĥ", ax, cy - 11, Font{Type::Text, 15}, hex(0x4cf2ff));
  }
}
static void build() {
  built = true; Node& g = need("g-diagram"); g.paint = diagram; g.alive = true; const Json& W = words(); const Json& P = W["pickups"];
  for (auto& k : P.keys()) { Made c = el("div", "card", "<canvas></canvas><div style=\"min-width:0\"><h4>" + safe(P[k]["name"].text()) + "</h4><p>" + safe(P[k]["desc"].text()) + "</p></div>"); Node& art = *c->find("canvas"); art.paint = sketch::of("pickup:" + k); art.alive = true; need("g-pickups").add(std::move(c)); }
  for (auto& s : run::schools()) { string only; for (auto& d : run::discoveries()) if (d.school == s.id) only += (only.empty() ? "" : ", ") + d.name; Made c = el("div", "card", "<div style=\"min-width:0\"><h4>" + safe(s.icon + " " + s.name) + "</h4><p class=\"eq\">" + safe(s.motto) + "</p><p>" + safe(s.sig) + "</p><p>" + safe("Cost: " + s.cost) + "</p><p>" + safe("Only offered to this school: " + only + ".") + "</p></div>"); c->look("grid-template-columns", "1fr"); need("g-schools").add(std::move(c)); }
  for (auto& t : W["tips"]) need("g-tips").add(el("li", "", "<span>" + safe(t.text()) + "</span>")); Node& page = need("scr-guide"); handwrite(page.all(".manual h3,.manual .lede"), true); handwrite(page.all(".manual .card h4,.manual dt,.manual th"));
}
static void select(int k) {
  tab = k; for (int i = 0; i < 6; i++) { need(string("tab-") + TABS[i]).set("aria-selected", i == k ? "true" : "false"); need(string("tp-") + TABS[i]).hide(i != k); } need(string("tp-") + TABS[k]).scrollY = 0; page::scrollTo(need(string("tab-") + TABS[k])); if (k == 3) grid(need("g-pickups"), 260, false); if (k == 4) grid(need("g-schools"), 260, true);
}
void open(const string& from) { if (!built) build(); show("scr-guide", from); select(tab); page::focus(&need("b-guide-close")); }
void start() {
  click("b-guide", [] { open("scr-title"); }); click("p-guide", [] { open("scr-pause"); }); click("b-guide-close", [] { hide("scr-guide"); }); for (int i = 0; i < 6; i++) { click(string("tab-") + TABS[i], [i] { select(i); }); need(string("tab-") + TABS[i]).key = [i](const string& k) { int d = k == "ArrowRight" ? 1 : k == "ArrowLeft" ? 5 : 0; if (!d) return false; int n = (i + d) % 6; select(n); page::focus(&need(string("tab-") + TABS[n]), true); return true; }; }
  click("b-hints-reset", [] { save::d["seen"] = Json::object(); save::write(); hushToasts(); toast("First-time hints will show again."); });
}
}
