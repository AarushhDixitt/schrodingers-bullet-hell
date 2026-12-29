// The laboratory: a panel beside the arena with a button for everything the game knows. Suspend laws, call enemies, elites,
// black holes, weather and bosses. The lists come from the tables of the game itself, so whatever is new there shows up here.
#include "game/boss.h"
#include "game/enemy.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "meta/labcode.h"
#include "meta/settings.h"
#include "platform/phone.h"
#include "screens/screens.h"
#include "space/bullets.h"
#include "space/holes.h"
#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_stdinc.h>

namespace screens::laboratory {
struct Switch { Node* button; std::function<bool()> on; }; static vector<Switch> switches; // buttons that stay down while something is on

static vector<std::pair<string, int>> called;                     // what was called since the arena was empty, and how often, for the code of this setup
static std::unordered_map<string, std::function<void()>> things;  // how to call each of them
static string theBoss;

static void sync() { for (auto& s : switches) s.button->set("aria-pressed", s.on() ? "true" : "false"); page::touch(false); }
static void button(const char* where, const string& name, std::function<void()> does, std::function<bool()> on = nullptr) {
  Made b = el("button", on ? "chip" : "chip sel", safe(name)); if (on) { b->set("aria-pressed", "false"); switches.push_back({b.get(), std::move(on)}); } b->on([does = std::move(does)] { does(); sync(); page::focus(nullptr); }); need(where).add(std::move(b));
}
static void one(const string& id) { things[id](); auto it = std::find_if(called.begin(), called.end(), [&](auto& c) { return c.first == id; }); if (it == called.end()) called.push_back({id, 1}); else it->second++; }
static void thing(const char* where, const string& name, const string& id, std::function<void()> does) { things[id] = std::move(does); button(where, name, [id] { one(id); }); } // a button that calls something, under the name it has in a code
static void call(const char* what, int n) { for (int i = 0; i < n; i++) { Vec p = game.farPoint(300, 100); if (what[0] == '@') game.queue(what, p.x, p.y); else game.queue(what, p.x + rnd(-40, 40), p.y + rnd(-40, 40), i * 0.05); } }
static void pairOf(double a, double b, double gap) { Vec p = game.farPoint(500, 300); for (auto [M, side] : {std::pair{a, -1.0}, {b, 1.0}}) if (Hole* h = holes::add(p.x + side * gap, p.y, M, {.arrive = 0, .tag = "lab"})) h->born = 1; } // two holes that will find each other
static void forever(const char* name, double Player::* left) { button("lab-cheats", name, [left] { player.*left = player.*left > 1e6 ? 0 : 1e9; if (left == &Player::fridge) player.coh = cfg.coh.max; }, [left] { return player.*left > 1e6; }); }
static bool holds(int q) { return player.boost > 1e6 && player.maxSplits() == q; }
static void crowd(int q) { // 2 to the power of q cats at once, and room for that many from now on. Pressed again: back to what is usual
  Player& P = player; if (P.dead) return; bool off = holds(q); P.boost = 0; P.boostQ = 0; if (off) q = std::min(P.splits, P.maxSplits()); else { P.boostQ = std::max(0, q - P.maxSplits()); P.boost = 1e9; }
  if (P.splits > q) P.collapseTo({0}); while (P.splits < q) { P.splitCd = 0; P.coh = cfg.coh.max; if (!P.split()) break; }
}
static void everyPower() { int k = 0; for (auto what : {Pickup::Boost, Pickup::Pierce, Pickup::Fridge, Pickup::Eraser, Pickup::Echo, Pickup::Cool}) { double a = k++ * TAU / 6; game.spawnPickup(what, player.x + std::cos(a) * 150, player.y + std::sin(a) * 150); } }
static void clearAll() { game.removeBoss(); holes::clear(); weather::clear(); for (Enemy* e : game.enemies.list()) e->dead = true; game.triads.clear(); game.spawns.clear(); volley::clear(player.x, player.y, 1e5, 0); director.phase = Director::Idle; called.clear(); theBoss.clear(); }

static void summon(const string& id) { game.removeBoss(); game.spawnBoss(id); director.phase = Director::BossFight; theBoss = id; }

// ----- a setup as a code -----
struct Cheat { const char* id; std::function<bool()> on; std::function<void(bool)> set; };
static const vector<Cheat>& cheats() {
  auto power = [](const char* id, double Player::* left) { return Cheat{id, [left] { return player.*left > 1e6; }, [left](bool on) { player.*left = on ? 1e9 : 0; }}; };
  static const vector<Cheat> all{{"untouchable", [] { return game.unhurt; }, [](bool on) { game.unhurt = on; }}, power("fridge", &Player::fridge), power("pierce", &Player::pierce), power("kick", &Player::kick), power("echo", &Player::echo), {"slow", [] { return game.speedup < 1; }, [](bool on) { game.speedup = on ? 0.4 : 1; }}}; return all;
}
string code() {
  labcode::Setup s; for (Law* l : laws::active) if (std::none_of(weather::list.begin(), weather::list.end(), [&](auto& w) { return w->law == l->id; })) s.laws.push_back(l->id); /* a law that only the weather brought comes with it again */ s.boss = theBoss; for (int q = 5; q <= 8; q++) if (holds(q)) s.cats = q; for (auto& c : cheats()) if (c.on()) s.cheats.push_back(c.id); s.things = called; return labcode::write(s);
}
bool load(const string& text) { // everything that is there goes first
  labcode::Setup s; if (!labcode::read(text, s)) return false; clearAll(); auto was = laws::active; for (Law* l : was) laws::toggle(l->id); for (auto& id : s.laws) laws::toggle(id);
  for (auto& c : cheats()) if (bool on = std::find(s.cheats.begin(), s.cheats.end(), c.id) != s.cheats.end(); on != c.on()) c.set(on); for (int q = 5; q <= 8; q++) if (holds(q) != (q == s.cats)) crowd(q); if (!s.boss.empty()) summon(s.boss); for (auto& [id, n] : s.things) if (things.count(id)) for (int k = 0; k < n; k++) one(id); sync();
  vector<string> what; if (!s.laws.empty()) what.push_back(plural(int(s.laws.size()), "law") + " suspended"); if (!s.boss.empty()) what.push_back(bosses::nameOf(s.boss)); int n = 0; for (auto& t : s.things) n += t.second; if (n) what.push_back(plural(n, "thing") + " summoned"); if (int k = int(s.cheats.size()) + (s.cats > 0)) what.push_back(plural(k, "cheat")); toast(what.empty() ? "Loaded: an empty laboratory." : "Loaded: " + join(what, ", ") + "."); return true;
}
static void ask() {
  auto use = [](const string& t) { if (!load(t)) toast("No lab code there. Copy one first, it begins with LAB1, then press this again.", 4); }; if (phone::web) { phone::askCode("Load a lab setup", "Paste a lab code here. It begins with LAB1.", use); return; }
  char* t = SDL_GetClipboardText(); use(t ? t : ""); SDL_free(t);
}

// ----- the panel: it moves by its head, folds away, and remembers which of its sections are open -----
void place() {
  Node& L = need("lab"); const Json& q = std::as_const(settings.panels)["lab"]; bool own = q.size() == 2; L.cls("moved", own); if (!own) { L.look("left", ""); L.look("top", ""); return; }
  page::layoutNow(); L.look("left", str("%.0fpx", clamp(q[0].num() * page::view.w, 4, most(4, page::view.w - L.w - 4)))); L.look("top", str("%.0fpx", clamp(q[1].num() * page::view.h, 4, most(4, page::view.h - L.h - 4))));
}
static void fold(bool on) { need("lab").cls("min", on); need("lab-min").say(on ? "+" : "–"); place(); }
static void carry(double x, double y, int step) {
  static Vec grip; Node &L = need("lab"), &head = need("lab-top"); Vec h = page::corner(head), c = page::corner(L), at{h.x + x, h.y + y}; if (step == 0) { grip = {at.x - c.x, at.y - c.y}; return; } if (step == 2) { settings_file::save(); return; }
  Json j = Json::list(); j.add((at.x - grip.x) / page::view.w); j.add((at.y - grip.y) / page::view.h); settings.panels["lab"] = j; place();
}
void open(bool on) { need("lab").hide(!on); if (!game.trial) game.unhurt = false; if (!on) return; game.speedup = 1; called.clear(); theBoss.clear(); fold(page::view.w < 760 || page::view.h < 560); sync(); }

void start() {
  for (auto& id : laws::ids()) button("lab-anoms", laws::find(id)->name, [id] { laws::toggle(id); }, [id] { return std::find(laws::active.begin(), laws::active.end(), laws::find(id)) != laws::active.end(); });
  static constexpr struct { const char *name, *what; int n; } CREW[] = {{"Electrons ×8", "electron", 8}, {"Protons ×3", "proton", 3}, {"Muons ×4", "muon", 4}, {"Logical qubits ×2", "logical", 2}, {"Tachyons ×2", "tachyon", 2}, {"Quark triad", "@triad", 1}, {"Physicists ×2", "physicist", 2}, {"Positrons ×5", "positron", 5}, {"Spin turret", "turret", 1}, {"Magnetar", "magnetar", 1}, {"Neutrinos ×4", "", 1}, {"Neutrons ×2", "neutron", 2}, {"Alpha ×2", "alpha", 2}, {"Atom", "atom", 1}, {"Higgs boson", "higgs", 1}, {"Dark matter", "darkmatter", 1}, {"Bound pair", "@twins", 1}, {"Shade + Anchor", "@shade", 1}, {"Mirror pair", "@mirror", 1}, {"Bell pair", "@bell", 1}};
  for (auto& c : CREW) thing("lab-spawn", c.name, *c.what ? c.what : "neutrinos", [c] { if (*c.what) call(c.what, c.n); else waves::spawnGroup("neutrinos"); }); // neutrinos come as a stream
  for (auto& id : enemies::elites()) if (id != "assistant") thing("lab-elite", enemies::kind(id)->name, id, [id] { call(id.c_str(), 1); }); thing("lab-elite", "Lab assistant (needs an elite)", "assistant", [] { call("assistant", 1); });
  for (int c = 0; c < 4; c++) { string n = holes::classId(c); n[0] = char(std::toupper(n[0])); thing("lab-holes", n, string("hole:") + holes::classId(c), [c] { holes::spawn({.cls = c, .tag = "lab"}); }); }
  thing("lab-holes", "Equal pair (merge)", "holes:equal", [] { pairOf(30, 30, 70); }); thing("lab-holes", "Unequal pair (recoil)", "holes:unequal", [] { pairOf(60, 20, 75); }); thing("lab-holes", "Heavy pair (supermassive)", "holes:heavy", [] { pairOf(6e4, 5.5e4, 140); }); button("lab-holes", "Remove holes", [] { holes::clear(); std::erase_if(called, [](auto& c) { return startsWith(c.first, "hole"); }); });
  for (auto& id : weather::ids()) thing("lab-events", weather::nameOf(id), "sky:" + id, [id] { weather::start(id); });
  for (auto& id : bosses::ids()) button("lab-boss", bosses::nameOf(id), [id] { summon(id); });
  for (int q = 5; q <= 8; q++) button("lab-cheats", str("%d cats", 1 << q), [q] { crowd(q); }, [q] { return holds(q); });
  button("lab-cheats", "Untouchable", [] { game.unhurt = !game.unhurt; }, [] { return game.unhurt; }); forever("Absolute zero (no drain)", &Player::fridge); forever("Piercing shots", &Player::pierce); forever("Double fire", &Player::kick); forever("Slow enemies", &Player::echo);
  button("lab-cheats", "Bullet time", [] { game.speedup = game.speedup < 1 ? 1 : 0.4; }, [] { return game.speedup < 1; }); thing("lab-cheats", "Every power-up", "powers", everyPower);
  for (Node* d : need("lab").all(".lab-sec")) { string k = d->get("data-k"); if (std::as_const(settings.panels)["labOpen"][k].yes()) d->set("open"); d->input = [d, k] { settings.panels["labOpen"][k] = d->attr("open") != nullptr; settings_file::save(); place(); }; }
  click("lab-clear", clearAll); click("lab-copy", [] { clip(code(), "Copied. Send it to a friend: they press “Load a copied code” in their Laboratory."); }); click("lab-load", ask); click("lab-exit", toTitle); click("lab-min", [] { fold(!need("lab").has("min")); }); need("lab-top").drag = carry;
}
}
