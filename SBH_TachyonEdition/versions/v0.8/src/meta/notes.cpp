#include "meta/notes.h"
#include "core/files.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/programme.h"
#include "game/weather.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "space/holes.h"
#include <set>

namespace notes {
namespace {
Json book; vector<string> order; double wait = 0; struct { int sight = 0, obs = 0, hyp = 0, concl = 0; } pending; // pending: what was written during a fight. It is reported once, when the wave ends
enum Kind { Sight, Obs, Hyp, Concl };
bool live() { return game.mode != Mode::Attract && !game.cheats; }
Json& entry(const string& id) { Json& r = save::d["obs"][id]; if (!r.isObject()) r = Json::parse(R"({"s":0,"o":{},"n":0,"c":0,"x":0})"); return r; }
string where() {
  if (game.mode == Mode::Lab) return "the Laboratory"; if (game.mode == Mode::Tutorial) return "orientation"; if (!director.has) return ""; auto& d = director.def; string n = std::to_string(d.n), s;
  switch (game.variant) { case Variant::Campaign: s = string("Experiment ") + roman(d.chapter) + ", wave " + n; break; case Variant::Endless: s = "Endless, wave " + n; break; case Variant::Programme: s = "Research programme, " + programme::label(); break; default: s = "Boss rush, round " + n; } return s + " · " + game.D.name;
}
void tell(Kind k, const string& id) {
  if (game.mode != Mode::Arcade) return; auto p = director.phase; if (p == Director::Intro || p == Director::Fight || p == Director::BossIntro || p == Director::BossFight || p == Director::BossDead) { (k == Sight ? pending.sight : k == Obs ? pending.obs : k == Hyp ? pending.hyp : pending.concl)++; return; }
  static const char *const HEAD[] = {"Lab notes: ", "Lab notes: ", "Hypothesis: ", "Conclusion: "}, *const COLOUR[] = {"cyan", "cyan", "violet", "gold"}, *const DETAIL[] = {"first sighting", "new observation", "Lab notes", "Lab notes"}; feed(HEAD[k] + titleOf(id), COLOUR[k], DETAIL[k]);
}
void check(const string& id);
bool see(const string& id) {
  const Json& D = subject(id); if (D.isNull() || !live()) return false; Json& r = entry(id); if (r["s"].yes()) return false; double now = save::nowMs(); r["s"] = now; r["at"] = where();
  int n = 0; for (auto& q : save::d["obs"]) n += q["s"].yes(); if (n >= 50) papers::unlock("notes50", true); const Json& all = D["obs"]; for (auto& k : all.keys()) if (all[k]["on"].text() == "seen") r["o"][k] = now; save::soon(); tell(Sight, id); check(id); return true;
}
bool observe(const string& id, const string& what) { // something it does, written down the first time it is seen
  const Json& D = subject(id); if (D["obs"][what].isNull() || !live()) return false; see(id); Json& r = entry(id); if (r["o"][what].yes()) return false; r["o"][what] = save::nowMs(); save::soon(); tell(Obs, id); check(id); return true;
}
void conclude(const string& id) {
  if (subject(id).isNull() || !live()) return; see(id); Json& r = entry(id); if (r["c"].yes()) return; r["c"] = save::nowMs(); save::soon(); bool all = true; for (auto& k : order) all &= seen(k)["c"].yes(); if (all) papers::unlock("notesall", true); tell(Concl, id);
}
void add(const string& id) {
  const Json& D = subject(id); if (D.isNull() || !live()) return; see(id); Json& r = entry(id); double n = r["n"].num() + 1; r["n"] = n; save::soon(); const Json& all = D["obs"]; for (auto& k : all.keys()) if (all[k]["on"].text() == "n" && n >= most(1, all[k]["at"].num())) observe(id, k); check(id);
}
void check(const string& id) { const Json& D = subject(id); Json& r = entry(id); if (!r["h"].yes() && hasHypothesis(id)) { r["h"] = save::nowMs(); tell(Hyp, id); } if (!r["c"].yes() && D["need"].num() > 0 && r["n"].num() >= D["need"].num()) conclude(id); }
bool possible(const Json& o) { string from = o["diff"].text(); return from.empty() || from == "opt" || game.mode == Mode::Lab || config::rank(game.difficulty) >= config::rank(from); } // some things only happen on harder difficulties
string summary() { // for the end of a wave
  auto& P = pending; vector<string> v; int n = P.sight + P.obs; if (n) v.push_back(str("+%d observation%s", n, n == 1 ? "" : "s")); if (P.hyp) v.push_back(str("%d hypothes%s", P.hyp, P.hyp == 1 ? "is" : "es")); if (P.concl) v.push_back(str("%d conclusion%s", P.concl, P.concl == 1 ? "" : "s"));
  bool gold = P.concl; P = {}; if (v.empty()) return ""; feed("Lab notes", gold ? "gold" : "cyan", join(v, " · ")); return " · " + join(v, " · ");
}
}
const Json& subject(const string& id) { return static_cast<const Json&>(book)[id]; }
const vector<string>& subjects() { return order; }
const Json& seen(const string& id) { return static_cast<const Json&>(save::d)["obs"][id]; }
string titleOf(const string& id) {
  size_t c = id.find(':'); if (c == string::npos) return id; string kind = id.substr(0, c), k = id.substr(c + 1); if (kind == "enemy") { auto* e = enemies::kind(k); return e ? e->name : k; } if (kind == "boss") return bosses::nameOf(k); if (kind == "law") { auto* l = laws::find(k); return l ? l->name : k; } if (kind == "event") return weather::nameOf(k);
  if (kind == "hole") { if (k == "merger") return "Black hole mergers"; string n = k; for (int i = 0; i < 4; i++) if (k == holes::classId(i)) n = holes::className(i); if (!n.empty()) n[0] = char(std::toupper(n[0])); return n + " black holes"; } return k;
}
int total(const string& id) { return int(subject(id)["obs"].size()); }
int seenCount(const string& id) { return int(seen(id)["o"].size()); }
bool hasHypothesis(const string& id) {
  const Json &D = subject(id), &r = seen(id); if (D.isNull() || !r["s"].yes()) return false; if (r["c"].yes() || r["h"].yes()) return true; const Json& all = D["obs"]; int base = 0, have = 0; for (auto& k : all.keys()) if (all[k]["diff"].text().empty()) { base++; have += r["o"][k].yes(); }
  int need = std::max(1, std::min(base, D["hypAt"].num() > 0 ? D["hypAt"].whole() : int(std::ceil(base * 0.6)))); return have >= need;
}
Count count(const vector<string>& kinds) { Count c; for (auto& id : order) { bool in = false; for (auto& k : kinds) in |= startsWith(id, k); if (!in) continue; c.all++; const Json& r = seen(id); c.seen += r["s"].yes(); c.done += r["c"].yes(); } return c; }
void tick(double dt) { // how long everything has been on the screen: some observations only come with time
  if (!live() || game.state != State::Playing || (wait += dt) < 0.5) return; double step = wait; wait = 0; std::set<string> on;
  for (Enemy* e : game.enemies.list()) if (!e->dead && !e->spawning && !e->zombie && game.inView(e->x, e->y, 40)) on.insert(e->boss ? "boss:" + e->boss->id : "enemy:" + e->kind->id);
  for (Law* l : laws::active) on.insert("law:" + l->id); for (auto& w : weather::list) on.insert("event:" + w->id); for (auto& h : holes::list) if (h->born > 0) on.insert(string("hole:") + holes::classId(h->f.cls));
  for (auto& id : on) { const Json& D = subject(id); if (D.isNull()) continue; see(id); double x = entry(id)["x"].num() + step; entry(id)["x"] = x; const Json& all = D["obs"]; for (auto& k : all.keys()) if (all[k]["on"].text() == "time" && x >= all[k]["at"].num() && possible(all[k])) observe(id, k); }
}
void start() {
  Json file = files::json("text/notes.json"); book = file["notes"]; order = book.keys(); events::on<Seen>([](const Seen& e) { see(e.subject); }); events::on<Learned>([](const Learned& e) { observe(e.subject, e.what); }); events::on<Counted>([](const Counted& e) { add(e.subject); });
  events::on<WaveSummary>([](const WaveSummary& e) { e.more += summary(); }); events::on<BossBeaten>([](const BossBeaten& e) { if (!game.counts()) return; observe("boss:" + e.boss.boss->id, "beaten"); conclude("boss:" + e.boss.boss->id); });
}
}
