// The cabinet: cats, bullet trails, colour palettes and mouse cursors for medals. What there is and what is owned is
// meta/cabinet.cpp; here are the cards, and the pictures on them.
#include "game/boss.h"
#include "game/config.h"
#include "look/art.h"
#include "look/cats.h"
#include "meta/cabinet.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "screens/screens.h"
#include "sound/sound.h"

namespace screens::cabinet_page {
using namespace cabinet; static int tab = Cats; static bool earning = false; static void refresh(); // earning: the table of what pays medals

// ---- pictures, on a square of 192 ----
static void paletteIcon(Canvas& c, const PaletteLook& P) { // a cat in each of its colours, side by side in front of its background. In a blended palette they melt together lower down
  static const vector<Rgb> USUAL = {{76, 242, 255}, {255, 207, 74}, {255, 63, 180}, {125, 92, 255}}; const auto& stops = P.stops.empty() ? USUAL : P.stops; int n = int(stops.size()); double w = 176.0 / n, fit = std::sqrt(w / 44); static constexpr double TOPS[7] = {84, 58, 96, 70, 88, 60, 78}; static constexpr int FACES[7] = {0, 3, 0, 1, 0, 3, 0};
  Rgb bg = theme::all()[0].bg, grid = theme::all()[0].grid; if (P.hasBack) { Rgb a = P.back; bool grey = a.r == a.g && a.g == a.b; Rgb low = grey ? Rgb{5, 5, 5} : Rgb{5, 4, 9}; bg = {a.r * 0.065 + low.r, a.g * 0.065 + low.g, a.b * 0.065 + low.b}; grid = scale(a, 0.5); }
  c.save(); c.beginPath(); c.roundRect(8, 8, 176, 176, 26); c.clip(); c.fillStyle = mix(bg, grid, 0.45); c.fillRect(0, 0, 192, 192); c.join = Join::Round; c.cap = Cap::Round;
  for (int j = 0; j < n; j++) { double x = 8 + j * w, y = TOPS[j % 7]; auto at = [&](double u, double v) { return Vec{x + u * w, y + v * w}; }; c.beginPath(); c.poly({at(0, 9), at(0, 0.16), at(0.1, -0.27), at(0.35, 0), at(0.65, 0), at(0.9, -0.27), at(1.02, 0.16), at(1.02, 9)}); c.fillStyle = stops[size_t(j)]; c.fill(); } // the box cat's head on a long body
  if (!P.flat) c.drawImage(sprites::make("blend " + P.id, 192, 192, [&](Canvas& m) {
    Gradient across, down; across.x0 = 8 + w / 2; across.x1 = 184 - w / 2; for (int i = 0; i <= 24; i++) { double at = i / 24.0 * (n - 1), k = std::floor(least(at, n - 1.001)); across.stops.push_back({i / 24.0, ink(mix(stops[size_t(k)], stops[size_t(least(k + 1, n - 1))], at - k))}); } m.fillStyle = m.gradient(across); m.fillRect(0, 0, 192, 192);
    down.y0 = 130; down.y1 = 162; down.stops = {{0, ink(BLACK, 0)}, {1, ink(BLACK)}}; m.blend = Blend::Keep; m.fillStyle = m.gradient(down); m.fillRect(0, 0, 192, 192); }), 0, 0, 192, 192);
  for (int j = 0; j < n; j++) { // ears, eyes (open with a sparkle, smiling or closed) and a mouth
    Rgb col = stops[size_t(j)], deep = mix(col, {14, 10, 26}, 0.86); int v = FACES[j % 7]; double ey = 0.38 * w; c.save(); c.translate(8 + j * w, TOPS[j % 7]); c.fillStyle = mix(col, {14, 10, 26}, 0.28); for (bool q : {false, true}) { auto at = [&](double x, double y) { return Vec{(q ? 1 - x : x) * w, y * w}; }; c.beginPath(); c.poly({at(0.14, -0.11), at(0.12, 0.07), at(0.27, 0.01)}); c.fill(); }
    for (double e : {0.27, 0.73}) {
      double x = e * w, r = 0.116 * w / std::sqrt(fit); c.fillStyle = c.strokeStyle = deep; c.beginPath(); if (!v) { c.ellipse(x, ey, r, r * 1.24); c.fill(); c.fillStyle = WHITE; c.dot(x + r * 0.29, ey - r * 0.37, r * 0.38); continue; }
      if (v == 3) { c.moveTo(x - 0.1 * w, ey + 0.05 * w); c.lineTo(x, ey - 0.07 * w); c.lineTo(x + 0.1 * w, ey + 0.05 * w); } else { c.moveTo(x - 0.1 * w, ey); c.quadraticCurveTo(x, ey + 0.1 * w, x + 0.1 * w, ey); } c.lineWidth = 3.4 * fit; c.stroke();
    }
    c.strokeStyle = deep; c.lineWidth = 2.2 * fit; c.beginPath(); c.moveTo(0.4 * w, 0.62 * w); c.quadraticCurveTo(0.45 * w, 0.69 * w, 0.5 * w, 0.62 * w); c.quadraticCurveTo(0.55 * w, 0.69 * w, 0.6 * w, 0.62 * w); c.stroke(); c.restore();
  } c.restore();
}
static void trailIcon(Canvas& c, const string& id, double length) { // three shots, the way they really look, enlarged
  bool glyph = id == "glyph"; int frames = 0; while (art::find(str("trail:%s %d", id.c_str(), frames))) frames++; double period = 0; if (auto* d = art::find("trail:" + id + " 0")) period = d->extra; c.scale(2.7); double mid = 35.5 + length / 2; const double AT[3][2] = {{mid - 3, 13}, {mid + 4, 35.5}, {mid - 1, 58}};
  for (int i = 0; i < 3; i++) { int k = glyph ? i : period > 0 ? int(fract((0.31 + i * 0.07) / period) * frames) : 0; auto* d = art::find(str("trail:%s %d", id.c_str(), k)); if (!d) continue; c.save(); c.translate(AT[i][0] - (glyph ? 13 : 58), AT[i][1] - (glyph ? 13 : 12)); c.scale(glyph ? 26.0 / 66 : 0.4); d->draw(c, TONES[i * 8]); c.restore(); }
}
static std::function<void(Canvas&, double, double)> picture(const Item& it, size_t place, Node* card) {
  if (it.shelf == Cats) return [id = it.id, place, card](Canvas& c, double w, double) { // the cats move on their cards too: they smile under the mouse, and an eye follows it
    Vec m, look; bool mouse = page::pointer(m) && card->hover; if (page::pointer(m)) { Vec at = page::corner(*card); double dx = m.x - at.x - card->w / 2, dy = m.y - at.y - 60, d = most(1, len(dx, dy)), f = least(1, d / 60) / d; look = {dx * f, dy * f}; }
    double was = sprites::zoom; sprites::zoom = c.m.scale(); cats::draw(c, 0, mouse && !cats::live(id) ? cats::Happy : cats::Open, w / 2, w * 0.5153, w * 0.7667, cats::calm ? -1 : page::now, double(place), page::pointer(m) ? &look : nullptr, id); sprites::zoom = was; };
  if (it.shelf == Cursors) return [id = it.id](Canvas& c, double w, double h) { for (int on = 0; on < 2; on++) c.drawImage(sprites::make("cursor " + id + (on ? "+" : ""), 128, 128, [&](Canvas& p) { cursors::paint(p, id, on, 128); }), on ? w / 2 + 3 : 1, 2, h - 4, h - 4); };
  return [it](Canvas& c, double w, double h) { c.drawImage(sprites::make("card " + string(KEY[it.shelf]) + it.id, 192, 192, [&](Canvas& p) { if (it.shelf == Palettes) paletteIcon(p, palette(it.id)); else { static const Json file = files::json("looks/cabinet.json"); trailIcon(p, it.id, file["trails"][it.id]["len"].num()); } }), 0, 0, w, h); };
}

// ---- what is on the shelves, in the order it is shown ----
static Json groups; static const vector<string>& groupNames() { static vector<string> names = [] { vector<string> v = {""}; for (auto& k : std::as_const(groups).keys()) v.push_back(k); return v; }(); return names; }
static vector<Item> sorted(int s) {
  vector<Item> v = shelf(Shelf(s)); auto place = [&](const Item& i) { if (!i.boss.empty()) for (size_t k = 0; k < bosses::ids().size(); k++) if (bosses::ids()[k] == i.boss) return 1000 + int(k); auto& g = groupNames(); int at = 0; for (size_t k = 0; k < g.size(); k++) if (g[k] == i.group) at = int(k); return at * 100 + i.cost; };
  std::stable_sort(v.begin(), v.end(), [&](const Item& a, const Item& b) { return place(a) < place(b); }); return v;
}
static void take(const Item& it, size_t place) {
  if (!have(it)) {
    auto& hard = config::difficulties[size_t(config::rank(progress::BOSS_CAT))]; if (!it.boss.empty()) { size_t k = 0; while (k < bosses::ids().size() && bosses::ids()[k] != it.boss) k++; toast("Beat " + bosses::nameOf(it.boss) + " on " + hard.name + " or harder to get its cat. It waits at the end of experiment " + roman(int(k) + 1) + "."); return; }
    int missing = it.cost - save::d["medals"].whole(); if (missing > 0) { toast(str("You need %s. “How to earn more”, above, shows what pays.", plural(missing, "more medal", "more medals").c_str())); return; } buy(it); sfx("medal");
  }
  wear(it); refresh(); if (auto all = need("cab-body").all(".cos"); place < all.size()) page::focus(all[place]); // the cards were made again: stay on this one
}
static void earnTable(Node& box) { // the numbers come from the medals themselves, so this page can't be wrong about them
  static constexpr const char* SHORT[6] = {"High", "Under", "Grad", "Post", "Rev 2", "Nobel"}; string t = "<table class=\"ctable earn\"><thead><tr><th>Medals for</th>"; for (size_t i = 0; i < config::difficulties.size(); i++) { string n = config::difficulties[i].name; if (size_t c = n.find(" Committee"); c != string::npos) n = n.substr(0, c); t += "<th><span class=\"full\">" + safe(n) + "</span><span class=\"short\">" + SHORT[i] + "</span></th>"; } t += "</tr></thead><tbody>";
  struct Row { const char *name, *what; char kind; }; static constexpr Row ROWS[] = {{"Each boss beaten", "boss", 'b'}, {"Boss untouched", "flawless", 'b'}, {"Campaign finished", "clear", '1'}, {"Boss rush, all 10", "rush", '1'}, {"10 Endless waves", "endless", 'n'}, {"Research cycle", "cycle", 'n'}, {"Research published", "programme", '1'}}; const Json& keys = std::as_const(save::d)["medalKeys"];
  for (auto& r : ROWS) { t += string("<tr><td>") + r.name + "</td>"; for (auto& D : config::difficulties) { vector<string> k; string start = string(r.what) + ":"; if (r.kind == 'b') for (auto& b : bosses::ids()) k.push_back(start + b + ":" + D.id); else if (r.kind == '1') k = {start + D.id}; else { start += D.id + ":"; for (auto& q : keys.keys()) if (startsWith(q, start)) k.push_back(q); if (k.empty()) k = {start + "1"}; }
      int n = medals::worth(k[0]), got = 0; for (auto& q : k) got += medals::paid(q); t += string("<td class=\"") + (got ? "got" : n ? "" : "no") + "\">" + (n ? std::to_string(n) : "–") + (got > 1 ? str("<small>×%d</small>", got) : "") + "</td>"; } t += "</tr>"; }
  box.html(t + "</tbody></table><p class=\"cab-note\">Each pays the first time on each difficulty. Gold is what you have earned. Publications pay 1 to 4 (the lab notes list them), and a new best score pays 1.</p>");
}
static void refresh() {
  struct Tab { const char *name, *colour, *note; }; static constexpr Tab TABS[SHELVES] = {{"Cats", "#4cf2ff", ""}, {"Trails", "#ffcf4a", ""}, {"Palettes", "#7dff8a", "A palette colours your cats and shots, superposition effects, the background, the HUD and power-ups. Enemies, warnings, the coherence bar and its snowflakes never change."}, {"Cursors", "#ff7fd0", "For playing with a mouse. Point at a card to try its cursor, and at the picture to see it over a button. The colours come from your palette."}};
  need("medal-bal").say(fmtInt(save::d["medals"].num())); Node& tabs = need("cab-tabs").clear(); cursors::trying.clear();
  for (int s = 0; s < SHELVES; s++) { int got = 0; for (auto& i : shelf(Shelf(s))) got += have(i); Made b = el("button", "tab", string(TABS[s].name) + str("<span class=\"tc\">%d/%d</span>", got, int(shelf(Shelf(s)).size()))); b->set("role", "tab").set("aria-selected", !earning && s == tab ? "true" : "false").look("--tc", TABS[s].colour); b->id = str("cab-tab-%d", s);
    b->on([s] { if (!earning && s == tab) return; tab = s; earning = false; need("cab-body").scrollY = 0; refresh(); page::focus(&need(str("cab-tab-%d", s))); }); b->key = [s](const string& k) { int d = k == "ArrowRight" ? 1 : k == "ArrowLeft" ? -1 : 0; if (d) page::press(&need(str("cab-tab-%d", (s + d + SHELVES) % SHELVES))); return d != 0; }; tabs.add(std::move(b)); }
  need("b-cab-earn").set("aria-pressed", earning ? "true" : "false"); Node& box = need("cab-body").clear(); if (earning) { earnTable(box); return; }
  string note = tab == Palettes && settings.cb != "off" ? "A colour-blind mode is on, so palettes are paused until you switch it off in Settings." : TABS[tab].note; if (!note.empty()) box.add(el("p", "cab-note", safe(note))); box.add(el("div", "cosm")); Node* row = box.kids.back().get(); string title; auto list = sorted(tab); string hard = config::difficulties[size_t(config::rank(progress::BOSS_CAT))].name;
  for (size_t i = 0; i < list.size(); i++) {
    const Item& it = list[i]; string head = !it.boss.empty() ? "Boss cats" : std::as_const(groups)[it.group][0].text(), about = !it.boss.empty() ? "Beat a boss on " + hard + " or harder and its cat is yours. No medals needed." : std::as_const(groups)[it.group][1].text();
    if (!head.empty() && head != title) { title = head; box.add(el("div", "cab-line", "<h3>" + safe(head) + "</h3><p>" + safe(about) + "</p>")); box.add(el("div", "cosm")); row = box.kids.back().get(); }
    bool own = have(it), used = worn(it); Made b = el("button", own ? "cos" : "cos locked", string("<canvas") + (tab == Cats ? " class=\"mv\"" : "") + "></canvas><span>" + safe(it.name) + "</span><small></small>"); if (tab == Cursors) b->cls("cu"); if (!it.desc.empty()) b->set("title", it.desc); b->set("aria-pressed", used ? "true" : "false");
    Node& small = *b->find("small"); small.say(own ? used ? "In use" : "Owned" : !it.boss.empty() ? "Beat on " + hard : plural(it.cost, "medal")); if (!own && it.boss.empty()) withIcon(small, "medal"); Node& art = *b->find("canvas"); art.paint = picture(it, i, b.get()); art.alive = tab == Cats;
    if (tab == Cursors) { b->hovered = [id = it.id](bool on) { if (on) cursors::trying = id; else if (cursors::trying == id) cursors::trying.clear(); }; art.hovered = [](bool on) { cursors::tryOver = on; }; } b->on([it, i] { take(it, i); }); row->add(std::move(b));
  }
}
void open(const string& from) { earning = false; show("scr-cabinet", from); refresh(); page::focus(&need("b-cab-back")); }
void start() {
  const Json file = files::json("looks/cabinet.json"); groups = file["paletteGroups"]; click("b-cabinet", [] { open("scr-title"); }); click("b-cab-back", [] { cursors::trying.clear(); hide("scr-cabinet"); }); click("b-cab-earn", [] { earning = !earning; need("cab-body").scrollY = 0; refresh(); page::focus(&need("b-cab-earn")); });
}
}
