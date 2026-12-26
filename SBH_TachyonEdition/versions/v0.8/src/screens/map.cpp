// The map of the Research programme: a drawing of the rooms and the ways between them, with a round button over every room
// that can be reached.
#include "game/boss.h"
#include "game/programme.h"
#include "game/hud/hud.h"
#include "meta/mods.h"
#include "meta/runsave.h"
#include "screens/screens.h"

namespace screens::map {
static vector<string> twoLines(const string& name) { // a boss's name can be long: it breaks where the halves are most alike
  auto w = split(name, ' '); if (name.size() <= 14 || w.size() < 2) return {name}; size_t cut = 1; int best = 999; for (size_t i = 1; i < w.size(); i++) { int a = int(join(vector<string>(w.begin(), w.begin() + long(i)), " ").size()), d = std::abs(int(name.size()) - 1 - 2 * a); if (d < best) { best = d; cut = i; } }
  return {join(vector<string>(w.begin(), w.begin() + long(cut)), " "), join(vector<string>(w.begin() + long(cut), w.end()), " ")};
}
void refresh() {
  using namespace programme; need("map-title").say(programme::title()); need("map-sub").say(atLayer == 0 ? "Choose your first experiment. Every path ends at the boss." : "Choose where to go next."); int found = 0; for (auto& f : run::found) found += f.second > 0;
  Node& stats = need("map-stats").clear(); for (auto& [i, t] : {std::pair<const char*, string>{"fund", fmtInt(fund) + " funding"}, {"gate", plural(game.lives, "life", "lives")}, {"notes", plural(found, "discovery", "discoveries")}, {"cite", fmtInt(game.score) + " points"}}) { Made s = el("span", "mstat", safe(t)); withIcon(*s, i); stats.add(std::move(s)); }
  Node& legend = need("map-legend").clear(); for (const char* id : {"exp", "risk", "anom", "shop", "review", "conf", "boss"}) { auto& k = kind(id); Made s = el("span", "mkey", string("<b>") + k.name + "</b><span>" + k.blurb + "</span>"); withIcon(*s, k.icon); legend.add(std::move(s)); }
  Node& box = need("map-box").clear(); page::layoutNow(); auto& L = programme::map; auto reach = reachable(); const Room* here = atLayer > 0 ? &L[size_t(atLayer - 1)][size_t(atRoom)] : nullptr; auto can = [&](const Room& r) { for (auto* x : reach) if (x == &r) return true; return false; };
  bool wide = box.w > box.h * 1.15 || screen.w > screen.h; double w = wide ? 1000 : 520, h = wide ? 420 : 900, k = least(box.w / w, box.h / h), ox = (box.w - w * k) / 2, oy = (box.h - h * k) / 2; auto at = [&](const Room& r) { double f = (r.i + 1.0) / (double(L[size_t(r.layer - 1)].size()) + 1), g = (r.layer - 1.0) / (double(L.size()) - 1); return wide ? Vec{100 + g * (w - 200), h * f} : Vec{w * f, h - 50 - g * (h - 100)}; };
  static const Json ICONS = files::json("pages/icons.json"); string s = str("<svg class=\"map-svg\" viewBox=\"0 0 %g %g\">", w, h);
  for (auto& row : L) for (auto& r : row) for (int j : r.to) { auto& to = L[size_t(r.layer)][size_t(j)]; Vec a = at(r), b = at(to); s += str("<line x1=\"%g\" y1=\"%g\" x2=\"%g\" y2=\"%g\" class=\"medge%s\"/>", a.x, a.y, b.x, b.y, here == &r && can(to) ? " on" : r.done && to.done ? " done" : ""); }
  for (auto& row : L) for (auto& r : row) {
    bool big = r.kind == "boss"; Vec p = at(r); auto& K = kind(r.kind); s += str("<g id=\"room-%d-%d\" class=\"mnode %s%s%s%s\" transform=\"translate(%g,%g)\"><circle r=\"%d\"/><g transform=\"translate(%d,%d) scale(%g)\" class=\"mico\">", r.layer, r.i, r.kind.c_str(), can(r) ? " can" : "", r.done ? " done" : "", here == &r ? " here" : "", p.x, p.y, big ? 30 : 23, big ? -14 : -11, big ? -14 : -11, big ? 1.17 : 0.92) + ICONS[K.icon].text() + "</g>";
    int y = big ? 48 : 40; for (auto& line : big ? twoLines(boss.empty() ? "Boss" : bosses::nameOf(boss)) : vector<string>{K.brief}) { s += str("<text y=\"%d\" class=\"mlab\">", y) + safe(line) + "</text>"; y += 14; } s += "</g>";
  }
  box.html(s + "</svg>"); Node* first = nullptr;
  for (auto* r : reach) { Vec p = at(*r); double R = (r->kind == "boss" ? 34 : 27) * k; string id = str("#room-%d-%d", r->layer, r->i); Made b = el("button", "map-spot"); b->look(str("left:%.1fpx;top:%.1fpx;width:%.1fpx;height:%.1fpx", ox + p.x * k - R, oy + p.y * k - R, R * 2, R * 2)); b->set("aria-label", kind(r->kind).name); b->on([r] { need("scr-map").hide(); page::focus(nullptr); game.state = State::Playing; input::playing = true; input::clear(); page::root.cls("playing"); enter(*r); }); b->hovered = [id](bool on) { if (Node* g = page::root.find(id)) g->cls("over", on); }; if (!first) first = b.get(); box.add(std::move(b)); } page::focus(first);
}
void open() { show("scr-map"); refresh(); }
void start() { click("b-map-quit", [] { sure("b-map-quit", toTitle, runsave::saved().isNull() ? "Press Quit again. This run is not saved." : "Press Quit again. You can continue this run later.", "map-sub"); }); }
}
