#include "meta/mods.h"
#include "core/files.h"
#include "game/game.h"
#include "game/waves.h"
#include "meta/save.h"

Mods mods;
namespace run {
bool on = false; std::unordered_map<string, int> funded; string school, special; int immortal = 0; std::unordered_map<string, int> found;
namespace {
vector<Discovery> table; vector<School> schoolList; vector<Special> specialList; vector<Grant> grantList;
// what each discovery does. The words are in data/meta.json; here are the numbers it changes
struct Effect { const char* id; void (*apply)(Mods&); };
const Effect EFFECTS[] = {
  {"rate", [](Mods& m) { m.fire *= 1.15; }}, {"dmg", [](Mods& m) { m.dmg *= 1.2; }}, {"drain", [](Mods& m) { m.drain *= 0.8; }}, {"spread", [](Mods& m) { m.spread++; }}, {"homing", [](Mods& m) { m.homing++; }},
  {"ricochet", [](Mods& m) { m.ricochet = true; }}, {"pierce", [](Mods& m) { m.pierce += 0.33; }}, {"split", [](Mods& m) { m.splitCost *= 0.5; m.splitCd *= 0.5; }}, {"graze", [](Mods& m) { m.graze *= 3; }}, {"chain", [](Mods& m) { m.chain++; }},
  {"anti", [](Mods& m) { m.anti += 0.2; }}, {"autofold", [](Mods& m) { m.autoFold = true; }}, {"subspace", [](Mods& m) { m.subspace = true; }}, {"zeno", [](Mods& m) { m.zeno = true; }}, {"perCat", [](Mods& m) { m.perCat = true; }},
  {"dense", [](Mods& m) { m.dense = true; }}, {"echoFold", [](Mods& m) { m.echoFold = true; }}, {"kickback", [](Mods& m) { m.kickback = true; }}, {"emission", [](Mods& m) { m.emission = 0.2; }}, {"teleport", [](Mods& m) { m.teleport = 90; }},
  {"clone", [](Mods&) { game.lives = std::min(99, game.lives + 2); }}, {"immortal", [](Mods&) { immortal++; }}, {"cascade", [](Mods& m) { m.cascade = true; }}, {"observe", [](Mods& m) { m.observe = true; }}, {"complement", [](Mods& m) { m.complement = true; }},
  {"backup", [](Mods& m) { m.ghostMax += 4; }}, {"harvest", [](Mods& m) { m.harvest = true; }}, {"merge", [](Mods& m) { m.merge = true; }}, {"guide", [](Mods& m) { m.homing++; m.lead = true; }}, {"hidden", [](Mods& m) { m.grazeR *= 2; m.graze *= 3; }},
  {"nonlocal", [](Mods& m) { m.nonlocal = true; }}, {"dutch", [](Mods& m) { m.dutch = true; }}, {"prior", [](Mods& m) { m.rerolls = 3; m.evid = 1.5; }}, {"personal", [](Mods& m) { m.choices++; }}, {"initial", [](Mods& m) { m.fateN = 3; }}, {"conspire", [](Mods& m) { m.conspire = true; }},
  {"doomed", [](Mods& m) { m.doomed = true; }}, {"tetra", [](Mods& m) { m.dmg *= 2; m.foldMin = 4; }}, {"roomtemp", [](Mods& m) { m.splitCost = 0; m.noCool = true; }}, {"deloc", [](Mods& m) { m.fire *= 1.6; m.hitR *= 1.4; }}, {"purity", [](Mods& m) { m.purity = true; }},
  {"decay", [](Mods& m) { m.decay = true; }}, {"publish", [](Mods&) { game.lives = std::max(1, game.lives - 2); }},
};
const Effect SPECIALS[] = {
  {"theory", [](Mods& m) { m.choices++; m.dmg *= 0.88; }}, {"exp", [](Mods& m) { m.dmg *= 1.25; m.drain *= 1.2; }}, {"cosmo", [](Mods& m) { m.drain *= 0.7; m.speed *= 0.9; }},
  {"nuclear", [](Mods& m) { m.foldR *= 1.15; m.foldDmg *= 1.6; m.fire *= 0.88; }}, {"grants", [](Mods& m) { m.fund *= 1.5; m.bossHp *= 1.2; }}, {"emeritus", [](Mods& m) { m.choices--; }}, // and two lives, once
};
bool can(const Discovery& p, bool alone) { // alone: it is given, not chosen, and then it must not have a price
  auto it = found.find(p.id); if ((it != found.end() && it->second >= p.most) || (!p.school.empty() && p.school != school) || (!p.notSchool.empty() && p.notSchool == school)) return false;
  if ((!p.price.empty() && alone) || (p.ok && !p.ok())) return false;
  for (auto& q : table) if (found.count(q.id) && (q.clash == p.id || p.clash == q.id)) return false;
  return true;
}
}
void loadTables() {
  Json j = files::json("meta.json"); table.clear(); schoolList.clear(); specialList.clear(); grantList.clear();
  for (auto& p : j["perks"]) {
    Discovery d; d.id = p["id"].text(); d.name = p["name"].text(); d.icon = p["icon"].text(); d.desc = p["desc"].text(); d.price = p["price"].text(); d.school = p["school"].text(); d.notSchool = p["not"].text(); d.clash = p["clash"].text();
    d.most = p["max"].whole(1); d.more = p["more"].whole(); d.weight = p["w"].num(1); d.once = p["once"].yes(); if (d.id == "publish") d.ok = [] { return game.lives >= 4; };
    for (auto& e : EFFECTS) if (d.id == e.id) d.apply = e.apply;
    table.push_back(std::move(d));
  }
  for (auto& k : j["schools"].keys()) { const Json& s = j["schools"][k]; schoolList.push_back({k, s["name"].text(), s["icon"].text(), s["motto"].text(), s["sig"].text(), s["cost"].text()}); }
  for (auto& k : j["specs"].keys()) { const Json& s = j["specs"][k]; Special x{k, s["name"].text(), s["icon"].text(), s["motto"].text(), s["good"].text(), s["bad"].text()}; for (auto& e : SPECIALS) if (k == e.id) x.apply = e.apply; specialList.push_back(std::move(x)); }
  for (auto& g : j["upgrades"]) { Grant x{g["id"].text(), g["name"].text(), g["icon"].text(), g["step"].text(), {}}; for (auto& c : g["cost"]) x.cost.push_back(c.whole()); grantList.push_back(std::move(x)); }
}
const vector<Discovery>& discoveries() { return table; }
const Discovery* discovery(const string& id) { for (auto& p : table) if (p.id == id) return &p; return nullptr; }
const vector<School>& schools() { return schoolList; }
const School* schoolOf(const string& id) { for (auto& s : schoolList) if (s.id == id) return &s; return nullptr; }
const vector<Grant>& grants() { return grantList; }
const vector<Special>& specials() { return specialList; }
const Special* specialOf(const string& id) { for (auto& s : specialList) if (s.id == id) return &s; return nullptr; }

int grant(const char* id) { auto i = funded.find(id); return i == funded.end() ? 0 : i->second; }
void start(bool counts) { found.clear(); school.clear(); special.clear(); on = counts; funded.clear(); if (counts && save::grantsOn()) for (auto& g : grantList) if (int l = save::grant(g.id.c_str())) funded[g.id] = l; immortal = grant("luck"); compute(); }
void compute() {
  Mods& m = mods = Mods{};
  if (game.mode == Mode::Attract) m.speed *= 0.9; // on the title page a little slower, so that you can follow the fight
  if (game.trial) { m.speed *= game.trim.move; m.fire *= game.trim.fire; m.dmg *= game.trim.dmg; }
  if (!on) return;
  auto l = [](const char* k) { return double(grant(k)); };
  m.drain *= 1 - 0.08 * l("coh"); m.fire *= 1 + 0.05 * l("rate"); m.dmg *= 1 + 0.06 * l("dmg"); m.foldR *= 1 + 0.1 * l("fold"); m.foldDmg *= 1 + 0.1 * l("fold"); m.foldCd *= 1 - 0.12 * l("foldcd"); m.perfectW *= 1 + 0.25 * l("perfect");
  m.grace *= 1 + 0.5 * l("grace"); m.magnet *= 1 + 0.25 * l("magnet"); m.drops *= 1 + 0.2 * l("drops"); m.powerDur *= 1 + 0.15 * l("drops"); m.eliteDrops += grant("elite");
  if (auto* s = specialOf(special); s && s->apply) s->apply(m);
  if (is("pw")) { m.splitCd *= 2.2; m.splitCost *= 1.25; }
  if (is("qb")) { m.score *= 0.75; m.rerolls = 2; }
  for (auto& p : table) if (!p.once && p.apply) { auto it = found.find(p.id); if (it != found.end()) for (int k = it->second; k > 0; k--) p.apply(m); }
}
void take(const string& id) {
  const Discovery* p = discovery(id); if (!p) return;
  found[id]++; game.stats.perks++; if (p->once && p->apply) p->apply(mods); compute(); player.foresee();
  int priced = 0; for (auto& q : table) priced += !q.price.empty() && found.count(q.id); if (priced >= 3) feat("price3");
}
void choose(const string& s) { if (s != school) { auto p = director.phase; player.rerolls = s == "qb" && p != Director::Choice && p != Director::Map && p != Director::Clear; player.evid = 0; } school = s; compute(); player.foresee(); } // between waves the next one brings it
void specialise(const string& id) { special = id; compute(); if (id == "emeritus") game.lives += 2; }
vector<string> offer(int n) {
  vector<const Discovery*> pool; for (auto& p : table) if (can(p, n < 2)) pool.push_back(&p);
  vector<string> out;
  while (int(out.size()) < n && !pool.empty()) {
    const Discovery* p = weightedPick(pool, [](const Discovery* q) { return q->weight * (q->school.empty() ? 1 : 1.6); }, seeded::g("perks")); out.push_back(p->id);
    std::erase_if(pool, [&](const Discovery* q) { return q == p || (!p->price.empty() && !q->price.empty()); }); // at most one with a price
  }
  return out;
}
}
string Grant::now(int l) const { // what it does at this level
  if (id == "coh") return str("Coherence drains %d%% slower.", 8 * l);
  if (id == "rate") return str("Every cat fires %d%% faster.", 5 * l);
  if (id == "dmg") return str("Shots deal %d%% more damage.", 6 * l);
  if (id == "life") return str("Start every run with %d extra %s.", l, l == 1 ? "life" : "lives");
  if (id == "fold") return str("Fold shockwaves are %d%% bigger and stronger.", 10 * l);
  if (id == "foldcd") return str("Folds recharge %d%% faster.", 12 * l);
  if (id == "perfect") return str("The perfect-fold window is %d%% wider.", 25 * l);
  if (id == "magnet") return str("Pick-ups fly to you from %d%% farther away.", 25 * l);
  if (id == "drops") return str("Power-ups drop %d%% more often and last %d%% longer.", 20 * l, 15 * l);
  if (id == "luck") return str("%s per run, a measurement that would kill you is rolled again in your favour.", l == 1 ? "Once" : "Twice");
  return step;
}
