#include "look/theme.h"
#include "core/files.h"
#include "core/events.h"
#include "core/rng.h"
#include "core/text.h"
#include "meta/settings.h"
#include "platform/input.h"

namespace theme {
ThemeColours now;
namespace {
vector<ThemeColours> list; ThemeColours from, to; double t = 1, length = 1; bool hasBack = false, grey = false; ThemeColours backTheme; string varnish;
Rgb rgb(const Json& j) { return {j[0].num(), j[1].num(), j[2].num()}; }
// all five kinds of colour of two themes, blended or changed the same way
template <class F> void each(ThemeColours& out, const ThemeColours& a, const ThemeColours& b, F f) { out.bg = f(a.bg, b.bg); out.grid = f(a.grid, b.grid); out.hot = f(a.hot, b.hot); out.arena = f(a.arena, b.arena); for (int i = 0; i < 3; i++) out.clouds[i] = f(a.clouds[i], b.clouds[i]); }
ThemeColours blend(const ThemeColours& a, const ThemeColours& b, double k) { ThemeColours o; each(o, a, b, [&](Rgb x, Rgb y) { return mix(x, y, k); }); return o; }
ThemeColours pick(int i, double degrees = 0) {
  if (settings.theme != "auto") for (auto& th : list) if (th.id == settings.theme) return th; // the player chose one for good
  int n = int(list.size()); ThemeColours a = list[size_t(((i % n) + n) % n)]; if (degrees) each(a, a, a, [&](Rgb x, Rgb) { return turnHue(x, degrees); });
  return hasBack && settings.theme != "chapter" ? blend(backTheme, a, grey ? 0 : 0.2) : a; // a palette's own background, with a touch of the chapter's
}
}
const vector<ThemeColours>& all() { return list; }
void load() {
  Json file = files::json("looks/cabinet.json"); list.clear(); for (const Json& j : file["themes"]) { ThemeColours a; a.id = j["id"].text(); a.name = j["name"].text(); a.bg = rgb(j["bg"]); a.grid = rgb(j["grid"]); a.hot = rgb(j["hot"]); a.arena = rgb(j["arena"]); for (int i = 0; i < 3; i++) a.clouds[i] = rgb(j["neb"][i]); list.push_back(a); }
  varnish = file["varnish"].text(); if (list.empty()) list.push_back({"violet", "Violet", {12, 10, 24}, {62, 50, 128}, {150, 128, 255}, {125, 92, 255}, {{255, 63, 180}, {125, 92, 255}, {76, 242, 255}}});
  now = from = to = list[0];
}
void useBack(const PaletteLook* p) {
  hasBack = p && p->hasBack && !p->stops.empty(); if (!hasBack) return;
  Rgb a = p->back; grey = a.r == a.g && a.g == a.b; Rgb low = grey ? Rgb{5, 5, 5} : Rgb{5, 4, 9};
  backTheme.bg = {a.r * 0.065 + low.r, a.g * 0.065 + low.g, a.b * 0.065 + low.b}; backTheme.grid = scale(a, 0.5); backTheme.hot = mix(a, WHITE, 0.35); backTheme.arena = mix(a, WHITE, 0.12);
  backTheme.clouds[0] = p->stops[p->stops.size() / 2]; backTheme.clouds[1] = a; backTheme.clouds[2] = p->stops[0];
}
void set(const ThemeColours& c, double seconds) { from = now; to = c; t = 0; length = most(0.01, seconds); }
void chapter(int n, double seconds) { set(pick(n), seconds); }
void endless(int wave, double seconds) { set(pick(wave - 1, (wave - 1) / int(list.size()) * 41), seconds); }
bool gloss() { static string last; auto& r = input::recent; if (r.size() < 11 || input::playing) return false; string by; for (auto& k : r) by += (by.empty() ? "" : ",") + k; if (by == last) return false; last = by; if (string coat = layered(varnish, by); startsWith(coat, "{\"t")) { r.clear(); last.clear(); events::send(Varnished{coat}); return true; } return false; }
void update(double dt) { gloss(); if (t >= 1) return; t = least(1, t + dt / length); now = blend(from, to, smoothstep(0, 1, t)); }
}
