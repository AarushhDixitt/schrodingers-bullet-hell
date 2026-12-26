// The mouse cursor over the menus. The pictures are small SVGs (data/looks/cursors.json) whose colours are names: they
// come from the palette the player wears. Each cursor has a second picture for when it is over something to click on.
#include "draw/soft.h"
#include "meta/cabinet.h"
#include "meta/settings.h"
#include "screens/screens.h"

namespace screens::cursors {
string trying; bool tryOver = false;
struct Info { Vec at, on; }; static std::unordered_map<string, Info> infos; static Json pictures; // at, on: the pixel that clicks, at rest and over a button
static double light(Rgb c) { return (c.r * 0.3 + c.g * 0.59 + c.b * 0.11) / 255; }
static double gap(Rgb a, Rgb b) { double m = (a.r + b.r) / 2, r = a.r - b.r, g = a.g - b.g, l = a.b - b.b; return std::sqrt((2 + m / 256) * r * r + 4 * g * g + (2 + (255 - m) / 256) * l * l); } // how different two colours look, up to about 765
static const Rgb EDGE = hex(0x0c0a18); static Rgb dark(Rgb c, double f) { return mix(EDGE, c, f); }

struct Colours { Rgb c, p, g, v; bool operator==(const Colours&) const = default; };
static Colours colours() { // the four of the palette in use. The first and third are opposites, so the second is whichever of the other two stands out more next to both
  const auto& own = cabinet::palette(cabinet::wearing(cabinet::Palettes)); bool cb = settings.cb != "off"; if (!cb && own.stops.empty()) return {hex(0x4cf2ff), hex(0xff3fb4), hex(0xffcf4a), hex(0x7d5cff)};
  Rgb s[4]; for (size_t i = 0; i < 4; i++) { Rgb c = cb ? PAL[i * PHASE_N / 4] : own.stops[i * own.stops.size() / 4]; double l = light(c); s[i] = l < 0.42 ? mix(c, WHITE, (0.42 - l) / (1 - l)) : c; } // a dark one is lifted: a cursor has to be found at once
  auto apart = [&](Rgb c) { return least(gap(c, s[0]), gap(c, s[2])); }; return apart(s[3]) > apart(s[1]) ? Colours{s[0], s[3], s[2], s[1]} : Colours{s[0], s[1], s[2], s[3]};
}
static string coloured(const string& svg, const Colours& C) { // {C} a colour, {dk C .3} a dark fill that goes with it, {hi C .7} at least that bright, {lo C .2} at most that bright
  string out; for (size_t i = 0; i < svg.size(); i++) {
    if (svg[i] != '{') { out += svg[i]; continue; } size_t e = svg.find('}', i); auto w = split(svg.substr(i + 1, e - i - 1), ' '); i = e; const string& name = w.size() > 1 ? w[1] : w[0]; Rgb c = name == "C" ? C.c : name == "P" ? C.p : name == "G" ? C.g : C.v; double k = w.size() > 2 ? atof(w[2].c_str()) : 0, l = light(c);
    if (w[0] == "dk") c = dark(c, k); else if (w[0] == "lo") c = dark(c, least(0.8, k / most(0.01, l))); else if (w[0] == "hi" && l < k) c = mix(c, WHITE, (k - l) / (1 - l)); else if (w[0] == "pale") c = mix(c, WHITE, 0.55); out += color(c);
  } return out;
}
void paint(Canvas& c, const string& id, bool over, double size) {
  static string known; static Made svg; static Colours was; Colours now = colours(); string key = id + (over ? "+" : "");
  if (key != known || !(now == was)) { svg = el("svg", "", coloured(std::as_const(pictures)[id][over ? 1 : 0].text(), now)); svg->set("viewBox", "0 0 32 32"); known = key; was = now; } page::svgPaint(c, *svg, size, size);
}

static SDL_Surface* surface(const string& id, bool over, int size) {
  SoftCanvas c(size, size); paint(c, id, over, size); SDL_Surface* s = SDL_CreateSurface(size, size, SDL_PIXELFORMAT_RGBA32); if (!s) return nullptr;
  for (int y = 0; y < size; y++) { const u8* from = reinterpret_cast<const u8*>(c.img.row(y)); u8* to = static_cast<u8*>(s->pixels) + y * s->pitch; for (int x = 0; x < size; x++, from += 4, to += 4) { int a = from[3]; for (int k = 0; k < 3; k++) to[k] = u8(a ? std::min(255, (from[k] * 255 + a / 2) / a) : 0); to[3] = u8(a); } } return s; // Windows wants colours that aren't multiplied with how solid they are
}
static SDL_Cursor* make(const string& id, bool over) {
  SDL_Surface* s = surface(id, over, 32); if (!s) return nullptr; for (int size : {40, 48, 64, 96}) if (SDL_Surface* large = surface(id, over, size)) { SDL_AddSurfaceAlternateImage(s, large); SDL_DestroySurface(large); } // for screens where Windows makes everything larger
  Vec at = over ? infos[id].on : infos[id].at; SDL_Cursor* c = SDL_CreateColorCursor(s, int(at.x), int(at.y)); SDL_DestroySurface(s); return c;
}
void tick() {
  static std::unordered_map<string, SDL_Cursor*> made; static Colours was; static string shown; string id = trying.empty() ? cabinet::wearing(cabinet::Cursors) : trying; bool over = trying.empty() ? page::overControl() : tryOver;
  static u32 age = ~0u; static string pal; string worn = cabinet::wearing(cabinet::Palettes) + settings.cb; if (age != paletteAge || pal != worn) { age = paletteAge; pal = worn; if (Colours now = colours(); !(now == was)) { was = now; SDL_SetCursor(SDL_GetDefaultCursor()); for (auto& m : made) SDL_DestroyCursor(m.second); made.clear(); shown.clear(); } } // other colours: paint them again
  string key = id + (over ? "+" : ""); if (key == shown) return; shown = key; auto it = made.find(key); if (it == made.end()) it = made.emplace(key, make(id, over)).first; SDL_SetCursor(it->second ? it->second : SDL_GetDefaultCursor());
}
void start() {
  pictures = files::json("looks/cursors.json"); const Json file = files::json("looks/cabinet.json"); const Json& all = file["cursors"]; auto spot = [](const Json& j) { return j.size() == 2 ? Vec{j[0].num(), j[1].num()} : Vec{j.num(), j.num()}; };
  for (auto& id : all.keys()) { Vec at = spot(all[id]["at"]); infos[id] = {at, all[id]["on"].isNull() ? at : spot(all[id]["on"])}; }
}
}
