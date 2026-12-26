// Which laws are suspended right now, and what several of them do together.
#include "core/files.h"
#include "game/laws/kit.h"

namespace laws {
vector<Law*> active;
static constexpr size_t COUNT = size_t(LawId::COUNT); static std::unique_ptr<Law> book[COUNT]; static bool lit[COUNT]; static vector<string> order, deck; static bool unwind = false; // unwind: the camera is turning back upright

void put(LawId id, std::unique_ptr<Law> law) { book[size_t(id)] = std::move(law); }
void load() {
  quantum(); spacetime(); matter(); Json file = files::json("laws.json"); const Json& f = file; order.clear(); deck = f["laws"].keys();
  for (size_t k = 0; k < COUNT; k++) {
    const string& id = f["order"][k].text(); order.push_back(id); Law& L = *book[k]; const Json& j = f["laws"][id];
    L.id = id; L.name = j["name"].text(); L.equation = j["eq"].text(); L.line = j["line"].text(); L.how = j["how"].text(); L.brief = j["short"].text(); L.glyph = f["glyphs"][id].text();
    L.noBoss = j["noBoss"].yes(); L.grip = j["grip"].num(1); L.drain = j["drain"].num(1); L.bulletLife = j["bulletLife"].num(1);
  }
}
Law& get(LawId id) { return *book[size_t(id)]; }
static int number(std::string_view id) { for (size_t k = 0; k < order.size(); k++) if (order[k] == id) return int(k); return -1; }
Law* find(std::string_view id) { int k = number(id); return k < 0 ? nullptr : book[k].get(); }
const vector<string>& ids() { return order; }
const vector<string>& toShuffle() { return deck; }
bool on(LawId id) { return lit[size_t(id)]; }

void start(LawId id) { if (on(id)) return; Law& L = get(id); lit[size_t(id)] = true; active.push_back(&L); L.start(); saw("law:" + L.id); }
void stop(LawId id) { if (!on(id)) return; Law& L = get(id); L.stop(); lit[size_t(id)] = false; std::erase(active, &L); if (id == LawId::godel) unwind = true; }
void set(const vector<string>& want) {
  for (size_t k = 0; k < COUNT; k++) if (lit[k] && std::find(want.begin(), want.end(), order[k]) == want.end()) stop(LawId(k));
  for (auto& id : want) if (int k = number(id); k >= 0) start(LawId(k));
}
void clear() { set({}); }
void toggle(const string& id) { int k = number(id); if (k >= 0) lit[size_t(k)] ? stop(LawId(k)) : start(LawId(k)); }
void update(double dt) {
  for (size_t k = 0; k < active.size(); k++) active[k]->update(dt);
  if (!unwind || on(LawId::godel)) return;
  double to = std::round(cam.rot / TAU) * TAU; cam.rot += (to - cam.rot) * damp(2.5, dt); if (std::abs(to - cam.rot) < 0.002) { cam.rot = 0; unwind = cam.free = false; sound::pan(0); }
}
double mul(double Law::* what) { double m = 1; for (Law* l : active) m *= l->*what; return m; }
double worldTime() { double m = 1; for (Law* l : active) m *= l->worldTime(); return m; }
void hud(Canvas& c, double x, double y) { for (Law* l : active) if (l->hasHud()) { l->hud(c, x, y); y += 24; } }
int hudLines() { int n = 0; for (Law* l : active) n += l->hasHud(); return n; }
}
