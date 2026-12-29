// The laboratory: a panel beside the arena with a button for everything the game knows. Suspend laws, call enemies, elites,
// black holes, weather and bosses. The lists come from the tables of the game itself, so whatever is new there shows up here.
#include "game/boss.h"
#include "game/enemy.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "meta/settings.h"
#include "screens/screens.h"
#include "space/bullets.h"
#include "space/holes.h"

namespace screens::laboratory {
struct Switch { Node* button; std::function<bool()> on; }; static vector<Switch> switches; // buttons that stay down while something is on

static void sync() { for (auto& s : switches) s.button->set("aria-pressed", s.on() ? "true" : "false"); page::touch(false); }
static void button(const char* where, const string& name, std::function<void()> does, std::function<bool()> on = nullptr) {
  Made b = el("button", on ? "chip" : "chip sel", safe(name)); if (on) { b->set("aria-pressed", "false"); switches.push_back({b.get(), std::move(on)}); } b->on([does = std::move(does)] { does(); sync(); page::focus(nullptr); }); need(where).add(std::move(b));
}
static void call(const char* what, int n) { for (int i = 0; i < n; i++) { Vec p = game.farPoint(300, 100); if (what[0] == '@') game.queue(what, p.x, p.y); else game.queue(what, p.x + rnd(-40, 40), p.y + rnd(-40, 40), i * 0.05); } }
static void pairOf(double a, double b, double gap) { Vec p = game.farPoint(500, 300); for (auto [M, side] : {std::pair{a, -1.0}, {b, 1.0}}) if (Hole* h = holes::add(p.x + side * gap, p.y, M, {.arrive = 0, .tag = "lab"})) h->born = 1; } // two holes that will find each other
static void forever(const char* name, double Player::* left) { button("lab-cheats", name, [left] { player.*left = player.*left > 1e6 ? 0 : 1e9; if (left == &Player::fridge) player.coh = cfg.coh.max; }, [left] { return player.*left > 1e6; }); }
static bool holds(int q) { return player.boost > 1e6 && player.maxSplits() == q; }
static void crowd(int q) { // 2 to the power of q cats at once, and room for that many from now on. Pressed again: back to what is usual
  Player& P = player; if (P.dead) return; bool off = holds(q); P.boost = 0; P.boostQ = 0; if (off) q = std::min(P.splits, P.maxSplits()); else { P.boostQ = std::max(0, q - P.maxSplits()); P.boost = 1e9; }
  if (P.splits > q) P.collapseTo({0}); while (P.splits < q) { P.splitCd = 0; P.coh = cfg.coh.max; if (!P.split()) break; }
}
static void everyPower() { int k = 0; for (auto what : {Pickup::Boost, Pickup::Pierce, Pickup::Fridge, Pickup::Eraser, Pickup::Echo, Pickup::Cool}) { double a = k++ * TAU / 6; game.spawnPickup(what, player.x + std::cos(a) * 150, player.y + std::sin(a) * 150); } }
static void clearAll() { game.removeBoss(); holes::clear(); weather::clear(); for (Enemy* e : game.enemies.list()) e->dead = true; game.triads.clear(); game.spawns.clear(); volley::clear(player.x, player.y, 1e5, 0); director.phase = Director::Idle; }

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
void open(bool on) { need("lab").hide(!on); if (!game.trial) game.unhurt = false; if (!on) return; game.speedup = 1; fold(page::view.w < 760 || page::view.h < 560); sync(); }

void start() {
  for (auto& id : laws::ids()) button("lab-anoms", laws::find(id)->name, [id] { laws::toggle(id); }, [id] { return std::find(laws::active.begin(), laws::active.end(), laws::find(id)) != laws::active.end(); });
  static constexpr struct { const char *name, *what; int n; } CREW[] = {{"Electrons ×8", "electron", 8}, {"Protons ×3", "proton", 3}, {"Muons ×4", "muon", 4}, {"Tachyons ×2", "tachyon", 2}, {"Quark triad", "@triad", 1}, {"Physicists ×2", "physicist", 2}, {"Positrons ×5", "positron", 5}, {"Spin turret", "turret", 1}, {"Magnetar", "magnetar", 1}, {"Neutrinos ×4", "", 1}, {"Neutrons ×2", "neutron", 2}, {"Alpha ×2", "alpha", 2}, {"Atom", "atom", 1}, {"Higgs boson", "higgs", 1}, {"Dark matter", "darkmatter", 1}, {"Bound pair", "@twins", 1}, {"Shade + Anchor", "@shade", 1}, {"Mirror pair", "@mirror", 1}, {"Bell pair", "@bell", 1}};
  for (auto& c : CREW) button("lab-spawn", c.name, [c] { if (*c.what) call(c.what, c.n); else waves::spawnGroup("neutrinos"); }); // neutrinos come as a stream
  for (auto& id : enemies::elites()) if (id != "assistant") button("lab-elite", enemies::kind(id)->name, [id] { call(id.c_str(), 1); }); button("lab-elite", "Lab assistant (needs an elite)", [] { call("assistant", 1); });
  for (int c = 0; c < 4; c++) { string n = holes::classId(c); n[0] = char(std::toupper(n[0])); button("lab-holes", n, [c] { holes::spawn({.cls = c, .tag = "lab"}); }); }
  button("lab-holes", "Equal pair (merge)", [] { pairOf(30, 30, 70); }); button("lab-holes", "Unequal pair (recoil)", [] { pairOf(60, 20, 75); }); button("lab-holes", "Heavy pair (supermassive)", [] { pairOf(6e4, 5.5e4, 140); }); button("lab-holes", "Remove holes", holes::clear);
  for (auto& id : weather::ids()) button("lab-events", weather::nameOf(id), [id] { weather::start(id); });
  for (auto& id : bosses::ids()) button("lab-boss", bosses::nameOf(id), [id] { game.removeBoss(); game.spawnBoss(id); director.phase = Director::BossFight; });
  for (int q = 5; q <= 8; q++) button("lab-cheats", str("%d cats", 1 << q), [q] { crowd(q); }, [q] { return holds(q); });
  button("lab-cheats", "Untouchable", [] { game.unhurt = !game.unhurt; }, [] { return game.unhurt; }); forever("Absolute zero (no drain)", &Player::fridge); forever("Piercing shots", &Player::pierce); forever("Double fire", &Player::kick); forever("Slow enemies", &Player::echo);
  button("lab-cheats", "Bullet time", [] { game.speedup = game.speedup < 1 ? 1 : 0.4; }, [] { return game.speedup < 1; }); button("lab-cheats", "Every power-up", everyPower);
  for (Node* d : need("lab").all(".lab-sec")) { string k = d->get("data-k"); if (std::as_const(settings.panels)["labOpen"][k].yes()) d->set("open"); d->input = [d, k] { settings.panels["labOpen"][k] = d->attr("open") != nullptr; settings_file::save(); place(); }; }
  click("lab-clear", clearAll); click("lab-exit", toTitle); click("lab-min", [] { fold(!need("lab").has("min")); }); need("lab-top").drag = carry;
}
}
