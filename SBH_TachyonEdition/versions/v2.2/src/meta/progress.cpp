#include "meta/progress.h"
#include "core/files.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/weather.h"
#include "meta/cabinet.h"
#include "meta/mods.h"
#include "meta/save.h"
#include "sound/sound.h"

using save::d;
static const vector<Difficulty>& levels() { return config::difficulties; }
static const Json& saved() { return d; } // reading through a const document never adds anything to it

namespace progress {
const char* const BOSS_CAT = "postdoc";
Json& record(const string& variant, const string& difficulty) { Json& r = d["rec"][variant + ":" + difficulty]; if (!r.isObject()) r = Json::parse(R"({"score":0,"wave":0,"runs":0,"clears":0,"fastest":0,"kills":0})"); return r; }
int reached(const string& id) { int most = 1; for (auto& l : levels()) if (config::rank(l.id) >= config::rank(id)) most = std::max(most, saved()["reached"][l.id].whole(1)); return most; }
bool cleared(const string& id) { for (auto& l : levels()) if (config::rank(l.id) >= config::rank(id) && saved()["cleared"][l.id].yes()) return true; return false; }
int furthest() { return levels().empty() ? 1 : reached(levels()[0].id); }
static bool bossOnGraduate() { int from = config::rank("graduate"); for (auto& l : levels()) if (config::rank(l.id) >= from && (saved()["bossOn"][l.id].yes() || saved()["reached"][l.id].whole(1) >= 2 || saved()["cleared"][l.id].yes())) return true; return false; }
bool unlocked(std::string_view what) {
  if (saved()["unlock"][what].yes()) return true; if (what == "nobel") return cleared("reviewer2"); if (what == "programme") return bossesBeaten() >= 1 || bossOnGraduate(); return cleared("undergrad") || bossesBeaten() >= 3;
}
bool locked(const string& id) { return config::difficulty(id).locked && !unlocked("nobel"); }
static string volume(const string& boss, int rank) { return "b_" + boss + (rank ? "_" + std::to_string(rank + 1) : ""); } // a boss's papers come in volumes, one for each difficulty
bool beaten(const string& boss, const string& id) { return saved()["ach"][volume(boss, config::rank(id))].yes(); }
bool bossCat(const string& boss) { if (beaten(boss, BOSS_CAT)) return true; for (auto& c : cabinet::shelf(cabinet::Cats)) if (c.boss == boss) return saved()["cos"]["own"]["skin:" + c.id].yes(); return false; }
int bossesBeaten() { int n = 0; for (auto& b : saved()["beaten"]) n += b.num() > 0; return n; }
double bestScore() { double m = 0; for (auto& r : saved()["rec"]) m = most(m, r["score"].num()); return m; }
double award(double n) { n = most(0, std::round(n)); d["cites"] = d["cites"].num() + n; d["life"]["citesEarned"] = d["life"]["citesEarned"].num() + n; return n; }
}

namespace medals {
const int PAY_BOSS[6] = {1, 1, 2, 2, 3, 4}, PAY_CLEAN[6] = {1, 1, 2, 2, 3, 4}, PAY_CLEAR[6] = {2, 3, 4, 5, 6, 7}, PAY_RUSH[6] = {0, 0, 3, 4, 5, 6}, PAY_ENDLESS[6] = {0, 0, 1, 2, 3, 4}, PAY_CYCLE[6] = {0, 0, 1, 1, 2, 2}, PAY_PROGRAMME[6] = {0, 0, 2, 3, 4, 5};
int owed = 0;
int worth(const string& key) {
  auto p = split(key, ':'); string what = p[0], a = p.size() > 1 ? p[1] : "", b = p.size() > 2 ? p[2] : ""; auto at = [](const int* row, const string& id) { int r = config::rank(id); return r < 0 || r > 5 ? 0 : row[r]; };
  if (what == "ach") { auto* q = papers::find(a); return !q || startsWith(a, "b_") ? 0 : q->cites < 80 ? 1 : q->cites < 200 ? 2 : q->cites < 500 ? 3 : 4; } // a boss's papers don't pay: beating the boss does already
  if (what == "boss") return at(PAY_BOSS, b); if (what == "flawless") return at(PAY_CLEAN, b); if (what == "clear") return at(PAY_CLEAR, a); if (what == "rush") return at(PAY_RUSH, a); if (what == "endless") return at(PAY_ENDLESS, a); if (what == "cycle") return at(PAY_CYCLE, a); if (what == "programme") return at(PAY_PROGRAMME, a); return what == "pb" ? 1 : 0;
}
// Version 5 of the web game has the same kind of save and pays less for a few things. What was added since has a key of its own, with a +
static int inV5(const string& key) { auto p = split(key, ':'); return p[0] == "flawless" || p[0] == "programme" ? 1 : p[0] == "clear" && p.size() > 1 ? std::max(1, config::rank(p[1])) : 0; }
static vector<std::pair<string, int>> parts(const string& key) { int all = worth(key), old = std::min(all, inV5(key)); vector<std::pair<string, int>> v; if (old ? old : all) v.push_back({key, old ? old : all}); if (old && all > old) v.push_back({key + "+", all - old}); return v; }
bool paid(const string& key) { auto v = parts(key); for (auto& p : v) if (!saved()["medalKeys"][p.first].yes()) return false; return !v.empty(); }
int give(const string& key) {
  int n = 0; for (auto& [k, m] : parts(key)) if (!saved()["medalKeys"][k].yes()) { d["medalKeys"][k] = save::nowMs(); n += m; } if (n) { d["medals"] = d["medals"].num() + n; d["life"]["medalsEarned"] = d["life"]["medalsEarned"].num() + n; } return n;
}
void note(int n, const string& why) { if (!n) return; game.stats.medals += n; ::note(n > 1 ? str("%d medals", n) : "Medal", why, 5.2, "medal"); if (saved()["life"]["medalsEarned"].num() >= 10) papers::unlock("decorated"); save::soon(); }
void earn(const string& key, const string& why) { if (game.counts()) note(give(key), why); }
int settle() {
  double before = saved()["medals"].num(); for (auto& id : papers::standing()) { d["ach"][id] = save::nowMs(); progress::award(papers::find(id)->cites); }
  vector<string> proven; for (auto& k : saved()["ach"].keys()) proven.push_back("ach:" + k);
  for (auto& k : saved()["medalKeys"].keys()) if (!k.ends_with("+")) { if (inV5(k)) proven.push_back(k); if (startsWith(k, "flawless:")) proven.push_back(replaceAll(k, "flawless", "boss")); }
  for (auto& b : bosses::ids()) for (size_t i = levels().size(); i--;) if (progress::beaten(b, levels()[i].id)) { proven.push_back("boss:" + b + ":" + levels()[i].id); break; }
  for (auto& l : levels()) {
    auto rec = [&](const char* v) -> const Json& { return saved()["rec"][string(v) + ":" + l.id]; }; double wave = least(1000, most(rec("endless")["wave"].num(), rec("daily")["wave"].num())); if (saved()["cleared"][l.id].yes()) proven.push_back("clear:" + l.id);
    for (int n = 10; n < wave; n += 10) proven.push_back("endless:" + l.id + ":" + std::to_string(n)); if (rec("rush")["wave"].num() > double(bosses::ids().size())) proven.push_back("rush:" + l.id);
    if (rec("programme")["clears"].yes()) for (string k : {"cycle:" + l.id + ":1", "cycle:" + l.id + ":2", "programme:" + l.id}) proven.push_back(k);
  }
  for (auto& k : proven) give(k);
  double spent = 0; for (int s = 0; s < cabinet::SHELVES; s++) for (auto& i : cabinet::shelf(cabinet::Shelf(s))) if (saved()["cos"]["own"][string(cabinet::KEY[s]) + ":" + i.id].yes()) spent += i.cost; // looks used to cost more: the difference comes back
  d["medals"] = most(saved()["medals"].num(), saved()["life"]["medalsEarned"].num() - spent);
  auto* worn = cabinet::find(cabinet::Cats, saved()["cos"]["skin"].text()); if (worn && !cabinet::have(*worn)) d["cos"]["skin"] = "classic"; return owed = int(saved()["medals"].num() - before);
}
}

namespace papers {
static vector<Paper> list; static std::unordered_map<string, size_t> index;
void load() { Json meta = files::json("meta.json"); list.clear(); for (auto& p : meta["papers"]) { index[p["id"].text()] = list.size(); list.push_back({p["id"].text(), p["name"].text(), p["desc"].text(), p["cites"].num()}); } }
const vector<Paper>& all() { return list; }
const Paper* find(const string& id) { auto i = index.find(id); return i == index.end() ? nullptr : &list[i->second]; }
bool has(const string& id) { return saved()["ach"][id].yes(); }
int count() { int n = 0; for (auto& p : list) n += has(p.id); return n; }
bool unlock(const string& id, bool anyMode, const vector<string>& also, int won) {
  if (!anyMode && !game.counts()) return false; vector<string> got; if (find(id) && !has(id)) got.push_back(id); for (auto& k : also) if (find(k) && !has(k)) got.push_back(k); if (got.empty()) return false;
  const Paper& a = *find(got[0]); double n = 0; int m = 0; for (auto& k : got) { d["ach"][k] = save::nowMs(); n += progress::award(find(k)->cites); m += medals::give("ach:" + k); }
  if (game.counts()) { game.stats.medals += m + won; game.stats.pubs.push_back(a.name); } save::soon(); m += won; events::send(Note{"Published: " + a.name, a.desc + str(" +%s citations", fmtInt(n).c_str()) + (m ? str(", +%d medal%s", m, m == 1 ? "" : "s") : "") + ".", 4.2, "ach", a.name, n, m}); return true;
}
vector<string> standing() {
  const Json &s = saved(), &T = s["tally"]; auto& B = bosses::ids(); auto everyBoss = [&](const char* id) { return std::all_of(B.begin(), B.end(), [&](auto& b) { return progress::beaten(b, id); }); }; auto wave = [&](const char* v) { double m = 0; for (auto& l : levels()) m = most(m, s["rec"][string(v) + ":" + l.id]["wave"].num()); return m; };
  auto every = [](const vector<string>& ids, const Json& in) { return std::all_of(ids.begin(), ids.end(), [&](auto& k) { return in[k].yes(); }); }; vector<string> schools; for (auto& q : run::schools()) schools.push_back(q.id);
  bool clean = std::all_of(B.begin(), B.end(), [&](auto& b) { for (auto& l : levels()) if (s["medalKeys"]["flawless:" + b + ":" + l.id].yes()) return true; return false; });
  const std::pair<const char*, bool> facts[] = {{"allgrad", everyBoss("graduate")}, {"allpost", everyBoss("postdoc")}, {"allrev", everyBoss("reviewer2")}, {"allnobel", everyBoss("nobel")}, {"cleanall", clean}, {"schools", every(schools, s["bossSchool"])}, {"lawless", every(laws::ids(), T["law"])}, {"forecast", every(weather::ids(), T["event"])}, {"endless30", wave("endless") >= 30}, {"endless50", wave("endless") >= 50}, {"daily15", wave("daily") >= 15}};
  vector<string> v; for (auto& [id, yes] : facts) if (yes && !has(id)) v.push_back(id); return v;
}
void checkStanding() { for (auto& id : standing()) unlock(id); }
}
