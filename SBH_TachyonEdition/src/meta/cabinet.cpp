#include "meta/cabinet.h"
#include "core/files.h"
#include "game/game.h"
#include "game/waves.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "space/bullets.h"

namespace cabinet {
const char* const KEY[SHELVES] = {"skin", "trail", "pal", "cursor"};
static vector<Item> shelves[SHELVES]; static std::unordered_map<string, PaletteLook> palettes; static string lastBack;
static Rgb rgb(const Json& j) { return {j[0].num(), j[1].num(), j[2].num()}; }
void load() {
  const char* const LIST[SHELVES] = {"cats", "trails", "palettes", "cursors"}; const std::pair<const char*, int> JOBS[] = {{"fx", Hue::fx}, {"mark", Hue::mark}, {"focus", Hue::focus}, {"dot", Hue::dot}, {"hud", Hue::hud}, {"hud2", Hue::hud2}, {"power", Hue::power}};
  Json file = files::json("looks/cabinet.json"); for (int s = 0; s < SHELVES; s++) { const Json& all = file[LIST[s]]; shelves[s].clear(); for (auto& id : all.keys()) { const Json& j = all[id]; shelves[s].push_back({Shelf(s), id, j["name"].text(), j["desc"].text(), j["group"].text(), j["boss"].text(), j["cost"].whole()}); } }
  const Json& all = file["palettes"]; for (auto& id : all.keys()) { const Json& j = all[id]; PaletteLook p; p.id = id; p.name = j["name"].text(); p.group = j["group"].text(); p.cost = j["cost"].whole(); p.flat = j["flat"].yes(); for (auto& c : j["stops"]) p.stops.push_back(rgb(c)); for (auto& [k, hue] : JOBS) if (j[k].size() == 3) p.jobs.push_back({hue, rgb(j[k])}); if (j["back"].size() == 3) { p.hasBack = true; p.back = rgb(j["back"]); } p.raw = j; palettes[id] = std::move(p); }
}
const vector<Item>& shelf(Shelf s) { return shelves[s]; }
const Item* find(Shelf s, const string& id) { for (auto& i : shelves[s]) if (i.id == id) return &i; return nullptr; }
const PaletteLook& palette(const string& id) { return palettes[id]; }
string wearing(Shelf s) { const Json& cos = save::d["cos"]; string id = cos[KEY[s]].text(); return find(s, id) ? id : shelves[s].empty() ? "" : shelves[s][0].id; }
static string key(const Item& i) { return string(KEY[i.shelf]) + ":" + i.id; }
bool have(const Item& i) { return !i.boss.empty() ? progress::bossCat(i.boss) : i.cost == 0 || save::d["cos"]["own"][key(i)].yes(); }
bool worn(const Item& i) { return wearing(i.shelf) == i.id; }
bool buy(const Item& i) { double m = save::d["medals"].num(); if (have(i)) return true; if (!i.boss.empty() || m < i.cost) return false; save::d["medals"] = m - i.cost; save::d["cos"]["own"][key(i)] = true; save::write(); return true; }
void wear(const Item& i) { save::d["cos"][KEY[i.shelf]] = i.id; save::write(); apply(); }
void apply() {
  cats::skin = wearing(Cats); volley::trail = wearing(Trails); const PaletteLook& P = palettes[wearing(Palettes)]; bool own = settings.cb == "off"; // a colour-blind mode comes before a palette
  buildPalette(settings.cb, own ? &P : nullptr); theme::useBack(own ? &P : nullptr); string back = (own && P.hasBack ? P.id : "") + settings.theme; if (back == lastBack) return; lastBack = back;
  if (game.mode == Mode::Arcade && director.has) { if (game.variant == Variant::Endless) theme::endless(game.wave, 1); else theme::chapter(director.def.chapter - 1, 1); } else theme::chapter(0, 1); // the same place again, in the new colours
}
}
