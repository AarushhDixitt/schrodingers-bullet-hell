// What makes this run's cats different: grants bought between runs, the discoveries picked during it, and the interpretation
// of quantum mechanics they believe in. Everything ends up in one set of numbers, `mods`, which the rules multiply with.
#pragma once
#include "core/json.h"

struct Mods {
  double speed = 1, fire = 1, dmg = 1, drain = 1, splitCost = 1, splitCd = 1, foldR = 1, foldDmg = 1, foldCd = 1, perfectW = 1, grace = 1, magnet = 1, drops = 1, powerDur = 1, graze = 1, grazeR = 1, score = 1, hitR = 1, evid = 1, fund = 1, bossHp = 1;
  double pierce = 0, anti = 0, emission = 0, teleport = 0; int eliteDrops = 1, spread = 0, homing = 0, chain = 0, ghostMax = 6, rerolls = 0, choices = 3, fateN = 1, foldMin = 1;
  bool ricochet = false, autoFold = false, subspace = false, zeno = false, perCat = false, dense = false, echoFold = false, kickback = false, cascade = false, observe = false, complement = false, harvest = false, merge = false,
    lead = false, nonlocal = false, dutch = false, conspire = false, doomed = false, noCool = false, purity = false, decay = false;
};
extern Mods mods;

struct Discovery {
  string id, name, icon, desc, price, school, notSchool, clash; int most = 1, more = 0; double weight = 1; bool once = false;
  void (*apply)(Mods&) = nullptr; bool (*ok)() = nullptr;
};
struct Special { string id, name, icon, motto, good, bad; void (*apply)(Mods&) = nullptr; }; // a specialisation: one bonus, one downside, for a whole Research programme
struct School { string id, name, icon, motto, sig, cost; };
struct Grant { string id, name, icon, step; vector<int> cost; string now(int level) const; };

namespace run {                                            // the choices of this run
extern bool on;                                            // off in the lab and behind the title
extern string school;                                      // "" until it is chosen: "cph", "mw", "pw", "qb", "sd"
extern string special;                                     // "" outside the Research programme: "theory", "exp", "cosmo", "nuclear", "grants", "emeritus"
extern int immortal;                                       // free rerolls of a fatal measurement
extern std::unordered_map<string, int> found;              // discoveries, and how many of each
void loadTables();
extern std::unordered_map<string, int> funded;             // the levels of the grants that count in this run. Settled when it starts, and saved with it
int grant(const char* id);                                 // the level of a grant in this run
void start(bool counts);
void compute();
const vector<Discovery>& discoveries(); const Discovery* discovery(const string& id);
const vector<School>& schools(); const School* schoolOf(const string& id);
const vector<Grant>& grants();
const vector<Special>& specials(); const Special* specialOf(const string& id);
void take(const string& id);
void choose(const string& school); void specialise(const string& id);
vector<string> offer(int n);                               // that many different discoveries that make sense now
inline bool is(const char* s) { return school == s; }
}
