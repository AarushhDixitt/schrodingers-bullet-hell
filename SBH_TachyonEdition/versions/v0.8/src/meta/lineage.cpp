#include "meta/lineage.h"
#include "core/files.h"
#include "game/game.h"
#include "meta/save.h"
#include "space/bullets.h"
#include "space/particles.h"
#include "sound/sound.h"
#include <ctime>
#include <map>
#include <set>

namespace lineage {
namespace {
vector<string> firsts, titles, surnames; vector<Trait> traits; constexpr int VETS_MAX = 3; // veterans with you at a time
struct Rec { int meas = 0, coin = 0, bestW = 0; double best = 0; bool dead = false; Json died; };
std::map<string, Rec> run; std::set<string> vets, back, given; bool giving = false;
bool live() { return game.mode == Mode::Arcade && game.counts(); }
Json& book() { return save::d["cats"]; }
double nowMs() { return double(std::time(nullptr)) * 1000; }
int numeral(const string& n) { size_t i = n.rfind(' '); if (i != string::npos) for (int k = 2; k <= 12; k++) if (n.compare(i + 1, string::npos, roman(k)) == 0) return k; return 1; }
bool gone(const string& n) { auto i = run.find(n); return i != run.end() && i->second.dead; }
bool taken(const string& n) { if (n == player.name || (giving && given.count(n))) return true; for (auto& c : player.cats) if (c.name == n) return true; return false; }
string give(string n) { if (giving) given.insert(n); return n; }
}
void load() {
  Json w = files::json("text/words.json"); for (auto& v : w["catFirst"]) firsts.push_back(v.text()); for (auto& v : w["catTitle"]) titles.push_back(v.text()); for (auto& v : w["catSurname"]) surnames.push_back(v.text());
  Json meta = files::json("meta.json"); for (auto& t : meta["traits"]) traits.push_back({t["id"].text(), t["name"].text(), t["desc"].text()});
}
string core(const string& n) { string b = baseOf(n); for (auto& w : split(b, ' ')) if (std::find(firsts.begin(), firsts.end(), w) != firsts.end()) return w; return b; }
string baseOf(const string& n) { return numeral(n) > 1 ? n.substr(0, n.rfind(' ')) : n; }
void newRun() { run.clear(); back.clear(); vets.clear(); const Json& b = book(); for (auto& n : b.keys()) if (b[n]["alive"].yes()) vets.insert(n); }
void splitting(bool on) { giving = on; given.clear(); }
const Trait& traitOf(const string& name) { return traits[size_t(Rng("trait|" + name)() * double(traits.size()))]; } // it follows from the name, so nothing about it has to be saved
bool isVet(const string& n) { return vets.count(n) && !gone(n); }
const char* trait(const string& n) { return live() && game.daily.empty() && isVet(n) ? traitOf(n).id.c_str() : ""; }
bool lost(const Cat& c) {
  if (!live() || !isVet(c.name)) return false;
  int n = book()[c.name]["meas"].whole() + run[c.name].meas; feed(c.name + " is gone", "gold", str("survived %d measurement%s", n, n == 1 ? "" : "s")); sound::meow("sad");
  if (c.trait == "sore") { volley::clear(c.x, c.y, 260); fx::ring(c.x, c.y, 10, 260, 0.6, Hue::gold, 4); }
  return true;
}
string name(bool full) {
  const Json& b = book();
  if (live()) {
    int here = 0; const string* near = nullptr; for (auto& n : back) if (isVet(n)) { here++; if (!near && !taken(n)) near = &n; }
    if (near) return give(*near); // those that turned up in this run come back at every split, until they are lost
    vector<string> alive; for (auto& n : b.keys()) if (b[n]["alive"].yes() && !gone(n) && !taken(n)) alive.push_back(n);
    if (!alive.empty() && here < VETS_MAX && chance(least(0.2, 0.04 + 0.02 * double(alive.size())))) {
      string n = weightedPick(alive, [&](const string& v) { return 1 + b[v]["meas"].num() * 0.1 + b[v]["runs"].num(); }); const Trait& t = traitOf(n); int runs = b[n]["runs"].whole();
      back.insert(n); feed(n + " returns", "gold", !game.daily.empty() ? str("%d run%s · %d measurements survived", runs, runs == 1 ? "" : "s", b[n]["meas"].whole()) : t.name + ": " + t.desc);
      return give(n);
    }
  }
  for (int tries = 0; tries < 12; tries++) {
    const string& f = looks().pick(firsts); bool living = false; int gen = 0; for (auto& n : b.keys()) if (contains(n, f) && core(n) == f) { living |= b[n]["alive"].yes(); gen = std::max(gen, b[n]["gen"].whole(1)); }
    if (living) continue; // a living veteran owns this name
    string n = (full && chance(0.15) ? looks().pick(titles) + " " : "") + f + (full && chance(0.15) ? " " + looks().pick(surnames) : "") + (gen ? string(" ") + roman(std::min(12, gen + 1)) : "");
    if (!taken(n)) return give(n);
  }
  return give(looks().pick(firsts) + " " + looks().pick(surnames));
}
void survived(const vector<Cat>& cats, double p) { if (live()) for (auto& c : cats) { Rec& r = run[c.name]; r.meas++; r.coin += p >= 0.5; if (p > r.best) { r.best = p; r.bestW = game.wave; } } }
void died(const string& name, const string& cause) { if (!live() || name.empty()) return; Rec& r = run[name]; r.dead = true; r.died = Json::object(); r.died["cause"] = cause.empty() ? "bullet" : cause; r.died["at"] = nowMs(); r.died["wave"] = game.wave; }
Json pack() {
  Json j = Json::object(), all = Json::object(), here = Json::list(); for (auto& [n, r] : run) { Json o = Json::object(); o["meas"] = r.meas; o["coin"] = r.coin; o["best"] = r.best; o["bestW"] = r.bestW; if (r.dead) o["died"] = r.died; all[n] = o; }
  for (auto& n : back) here.add(n); j["cats"] = all; j["back"] = here; return j;
}
void unpack(const Json& j) {
  run.clear(); back.clear(); const Json& all = j["cats"]; for (auto& n : all.keys()) { const Json& o = all[n]; run[n] = {o["meas"].whole(), o["coin"].whole(), o["bestW"].whole(), o["best"].num(), !o["died"].isNull(), o["died"]}; } for (auto& n : j["back"]) back.insert(n.text());
}
vector<string> endRun() {
  vector<string> out; Json& R = book(); if (R.isNull()) R = Json::object();
  for (auto& [name, r] : run) {
    bool known = R.has(name); auto best = [&](Json& c) { if (r.best > c["best"].num()) { c["best"] = r.best; c["bestW"] = r.bestW; c["bestAt"] = nowMs(); } };
    auto count = [&](Json& c) { c["meas"] = c["meas"].num() + r.meas; c["coin"] = c["coin"].num() + r.coin; best(c); };
    if (r.dead) { if (known && R[name]["alive"].yes()) { Json& c = R[name]; c["alive"] = false; c["died"] = r.died; count(c); out.push_back(name + " died"); } continue; } // to the memorial
    if (r.meas < 3 && !known) continue;
    Json& c = R[name];
    if (!known) { c = Json::object(); c["name"] = name; c["base"] = baseOf(name); c["gen"] = numeral(name); c["runs"] = 0; c["meas"] = 0; c["coin"] = 0; c["first"] = nowMs(); c["died"] = Json(); out.push_back(name + " joined the lineage"); }
    c["runs"] = c["runs"].num() + 1; c["last"] = nowMs(); c["alive"] = true; count(c);
  }
  run.clear(); return out;
}
}
