#include "meta/runsave.h"
#include "core/files.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/programme.h"
#include "meta/daily.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/save.h"

namespace runsave {
namespace {
Json sheet; bool mine = false; // mine: the saved run is the one being played
constexpr int FORMAT = 1; string path() { return files::saveFolder() + "/run.json"; }
void write() { files::write(path(), sheet.isNull() ? "null" : sheet.write()); }

// Every number of the statistics by its name, for both directions
template <class F> void each(Stats& s, F f) {
  f("kills", s.kills); f("splits", s.splits); f("folds", s.folds); f("perfect", s.perfect); f("measurements", s.measurements); f("survived", s.survived); f("observed", s.observed); f("decohered", s.decohered); f("deaths", s.deaths); f("maxCats", s.maxCats); f("wavesCleared", s.wavesCleared); f("bossKills", s.bossKills); f("eliteKills", s.eliteKills); f("grazes", s.grazes); f("pickups", s.pickups); f("startWave", s.startWave); f("catsLost", s.catsLost);
  f("events", s.events); f("mergers", s.mergers); f("perks", s.perks); f("rerolls", s.rerolls); f("medals", s.medals); f("holeKills", s.holeKills); f("dashes", s.dashes); f("steady", s.steady); f("cleanWaves", s.cleanWaves); f("cleanBosses", s.cleanBosses);
  f("log10p", s.log10p); f("time", s.time); f("bestMult", s.bestMult); f("lastWin", s.lastWin); f("sprintT", s.sprintT); f("luckyP", s.lucky.p); f("luckyN", s.lucky.n); f("luckyWave", s.lucky.wave);
}
template <class F> void tables(Stats& s, F f) { f("causes", s.causes); f("killsBy", s.killsBy); f("lawWaves", s.lawWaves); f("eventsBy", s.eventsBy); }
Json texts(const vector<string>& v) { Json j = Json::list(); for (auto& s : v) j.add(s); return j; }
vector<string> texts(const Json& j) { vector<string> v; for (auto& s : j) v.push_back(s.text()); return v; }
Json packed(Stats& s) {
  Json j = Json::object(); each(s, [&](const char* k, auto& v) { j[k] = double(v); }); tables(s, [&](const char* k, auto& m) { Json t = Json::object(); for (auto& [a, n] : m) t[a] = n; j[k] = t; }); j["lastCause"] = s.lastCause; j["luckyCause"] = s.lucky.cause; j["bosses"] = texts(s.bosses); j["pubs"] = texts(s.pubs); Json gone = Json::list(); for (auto& l : s.lost) { Json o = Json::list(); o.add(l.name); o.add(l.cause); o.add(l.wave); gone.add(o); } j["lost"] = gone; Json r = Json::list(); for (int n : s.rolls) r.add(n); j["rolls"] = r;
  Json w = Json::list(); for (auto& t : s.waveTimes) { Json o = Json::object(); o["n"] = t.n; o["t"] = t.t; o["cum"] = t.cum; o["gold"] = t.gold; if (t.hasDiff) o["diff"] = t.diff; w.add(o); } j["waveTimes"] = w;
  Json p = Json::list(); for (auto& q : s.papers) { Json o = Json::object(); o["boss"] = q.boss; o["text"] = q.text; o["journal"] = q.journal; if (q.hasResult) { auto& R = q.result; Json v = Json::list(); for (double x : {double(R.ch), R.time, double(R.survived), double(R.measured), double(R.lost), R.log, R.win}) v.add(x); o["result"] = v; } p.add(o); } j["papers"] = p; return j;
}
Stats unpacked(const Json& j) {
  Stats s; each(s, [&](const char* k, auto& v) { v = std::remove_reference_t<decltype(v)>(j[k].num(double(v))); }); tables(s, [&](const char* k, auto& m) { for (auto& a : j[k].keys()) m[a] = j[k][a].whole(); }); s.lastCause = j["lastCause"].text(); s.lucky.cause = j["luckyCause"].text(); s.bosses = texts(j["bosses"]); s.pubs = texts(j["pubs"]); for (auto& l : j["lost"]) s.lost.push_back({l[0].text(), l[1].text(), l[2].whole()}); for (auto& n : j["rolls"]) s.rolls.push_back(n.whole());
  for (auto& o : j["waveTimes"]) s.waveTimes.push_back({o["n"].whole(), o["t"].num(), o["cum"].num(), o["gold"].yes(), !o["diff"].isNull(), o["diff"].num()});
  for (auto& o : j["papers"]) { Stats::Paper p{o["boss"].text(), o["text"].text(), o["journal"].text(), !o["result"].isNull(), {}}; auto& v = o["result"]; if (p.hasResult) p.result = {v[0].whole(), v[1].num(), v[2].whole(), v[3].whole(), v[4].whole(), v[5].num(), v[6].num()}; s.papers.push_back(p); } return s;
}
Json packed(const WaveDef& d) { Json j = Json::object(); j["n"] = d.n; j["chapter"] = d.chapter; j["cycle"] = d.cycle; j["elites"] = d.elites; j["level"] = d.level; j["hpMul"] = d.hpMul; j["budgetMul"] = d.budgetMul; j["laws"] = texts(d.laws); j["boss"] = d.boss; j["name"] = d.name; j["endless"] = d.endless; j["weather"] = d.weather; j["room"] = d.room; if (!d.last.empty()) j["last"] = d.last; return j; }
WaveDef wave(const Json& j) { WaveDef d; d.n = j["n"].whole(1); d.chapter = j["chapter"].whole(1); d.cycle = j["cycle"].whole(); d.elites = j["elites"].whole(); d.level = j["level"].num(1); d.hpMul = j["hpMul"].num(1); d.budgetMul = j["budgetMul"].num(1); d.laws = texts(j["laws"]); d.boss = j["boss"].text(); d.name = j["name"].text(); d.endless = j["endless"].yes(); d.weather = j["weather"].yes(); d.room = j["room"].text(); d.last = j["last"].text(); return d; }

void take(int n, const WaveDef* def) {
  if (!game.running || !game.counts()) return; Player& P = player; auto& G = game; mine = true; Json s = Json::object(); s["format"] = FORMAT; s["at"] = save::nowMs(); s["n"] = n; if (def) s["def"] = packed(*def); s["variant"] = name(G.variant); s["difficulty"] = G.difficulty; s["daily"] = G.daily; s["score"] = G.score; s["mult"] = G.mult; s["lives"] = G.lives; if (std::isfinite(G.nextLife)) s["nextLife"] = G.nextLife; s["dropPity"] = G.dropPity;
  auto& E = G.experiment; Json e = Json::list(); for (double x : {double(E.on), double(E.ch), E.t, E.log, double(E.survived), double(E.measured), double(E.lost), double(G.cardChapter)}) e.add(x); s["experiment"] = e; s["stats"] = packed(G.stats); s["lastBoss"] = director.lastBoss; s["lineage"] = lineage::pack(); Json seeds = Json::object(); for (auto& [k, c] : seeded::counts()) seeds[k] = c; s["seeds"] = seeds;
  Json found = Json::object(); for (auto& [k, c] : run::found) found[k] = c; s["found"] = found; s["school"] = run::school; s["special"] = run::special; s["immortal"] = run::immortal; Json grants = Json::object(); for (auto& [k, l] : run::funded) grants[k] = l; s["funded"] = grants; Json c = Json::object(); c["name"] = P.name; c["coh"] = P.coh; c["splits"] = P.dead ? 0 : P.splits; c["boost"] = P.boost; c["boostQ"] = P.boostQ; c["pierce"] = P.pierce; c["fridge"] = P.fridge; c["echo"] = P.echo; c["shield"] = P.shield; Json f = Json::list(); for (double x : P.fate) f.add(x); c["fate"] = f; c["rerolls"] = P.rerolls; c["evid"] = P.evid;
  Json cats = Json::list(); if (!P.dead) for (auto& k : P.cats) { Json q = Json::list(); q.add(k.bits); q.add(k.re); q.add(k.im); q.add(k.name); cats.add(q); } c["cats"] = cats; Json ghosts = Json::list(); for (auto& g : P.ghosts) if (g.drone) { Json q = Json::list(); q.add(g.hue); q.add(g.a); q.add(g.name); q.add(g.id); q.add(g.vet); ghosts.add(q); } c["ghosts"] = ghosts; s["cat"] = c; if (G.variant == Variant::Programme) s["programme"] = programme::pack(); sheet = std::move(s); write();
}
bool good(const Json& s) { // can this version still play it?
  if (s["format"].whole() != FORMAT || s["lives"].num() <= 0 || config::rank(s["difficulty"].text()) < 0 || !s["stats"].isObject() || !s["cat"].isObject()) return false; if (s["variant"].text() == "programme") return s["programme"]["map"].isList(); const Json& d = s["def"]; if (!d.isObject()) return false;
  for (auto& l : d["laws"]) if (!laws::find(l.text())) return false; const string& b = d["boss"].text(); auto& all = bosses::ids(); return b.empty() || std::find(all.begin(), all.end(), b) != all.end();
}
}
void clear() { sheet = Json(); mine = false; write(); }
const Json& saved() { return sheet; }
bool any() { return !sheet.isNull() && !mine; }
string where() { return sheet["variant"].text() == "programme" ? sheet["programme"]["act"].whole() > programme::CYCLES ? str("tenure %d", sheet["programme"]["act"].whole() - programme::CYCLES) : string("cycle ") + roman(sheet["programme"]["act"].whole(1)) : str("wave %d", sheet["n"].whole()); }
string what() {
  int lives = sheet["lives"].whole(); string day = sheet["daily"].text(); Variant v = variantOf(sheet["variant"].text()); string s = !day.empty() ? "Daily " + daily::brief(day) : v == Variant::Campaign ? config::difficulty(sheet["difficulty"].text()).name : v == Variant::Programme ? "Research programme" : v == Variant::Endless ? "Endless" : "Boss rush"; return s + str(" · %d %s", lives, lives == 1 ? "life" : "lives");
}
void mark() { if (!mine || sheet.isNull() || !game.counts()) return; Json n = Json::object(); n["score"] = game.score; n["wave"] = game.wave; n["stats"] = packed(game.stats); n["lineage"] = lineage::pack(); sheet["now"] = n; write(); }
void suspend() { if (!game.running) return; if (!mine || sheet.isNull()) { game.endRun("quit"); return; } mark(); mine = false; game.running = false; save::write(); }
void go() {
  const Json s = sheet; if (s.isNull()) return; int n = s["n"].whole(1); game.newRun(Mode::Arcade, n, {.difficulty = s["difficulty"].text(), .variant = variantOf(s["variant"].text()), .daily = s["daily"].text(), .saved = &s}); mine = true; auto& G = game; Player& P = player;
  G.score = s["score"].num(); G.mult = s["mult"].num(1); G.lives = s["lives"].whole(1); G.nextLife = s["nextLife"].num(INFINITY); G.dropPity = s["dropPity"].num(); G.stats = unpacked(s["stats"]); const Json& e = s["experiment"]; G.experiment = {e[0].yes(), e[1].whole(), e[2].num(), e[3].num(), e[4].whole(), e[5].whole(), e[6].whole()}; G.cardChapter = e[7].whole();
  run::found.clear(); if (s["funded"].isObject()) { run::funded.clear(); for (auto& k : s["funded"].keys()) run::funded[k] = s["funded"][k].whole(); } const Json& f = s["found"]; for (auto& k : f.keys()) if (run::discovery(k)) run::found[k] = f[k].whole(); run::school = run::schoolOf(s["school"].text()) ? s["school"].text() : ""; run::special = run::specialOf(s["special"].text()) ? s["special"].text() : ""; run::immortal = s["immortal"].whole(); run::compute(); std::unordered_map<string, int> seeds; const Json& q = s["seeds"]; for (auto& k : q.keys()) seeds[k] = q[k].whole(); seeded::replay(seeds); director.lastBoss = s["lastBoss"].text(); lineage::unpack(s["lineage"]);
  const Json& c = s["cat"]; P.name = c["name"].text("Mittens"); P.coh = c["coh"].num(100); P.boost = c["boost"].num(); P.boostQ = c["boostQ"].whole(); P.pierce = c["pierce"].num(); P.fridge = c["fridge"].num(); P.echo = c["echo"].num(); P.shield = c["shield"].yes(); P.rerolls = c["rerolls"].whole(run::is("qb")); P.evid = c["evid"].num(); P.fate.clear(); for (auto& x : c["fate"]) P.fate.push_back(x.num());
  if (c["cats"].size()) { P.splits = c["splits"].whole(); P.cats.clear(); for (auto& k : c["cats"]) P.cats.push_back(P.makeCat(k[0].whole(), k[1].num(), k[2].num(), k[3].text())); } P.ghosts.clear(); for (auto& g : c["ghosts"]) { Ghost d; d.hue = g[0].whole(); d.a = g[1].num(); d.name = g[2].text(); d.id = g[3].whole(); d.vet = g[4].yes(); d.drone = true; d.life = d.whole = 1e9; P.ghosts.push_back(d); }
  if (!s["programme"].isNull()) { G.wave = n; programme::unpack(s["programme"]); } else { WaveDef d = wave(s["def"]); director.start(n, &d); }
}
void abandon() {
  if (!any()) return; const Json s = sheet; const Json& e = s["now"].isObject() ? s["now"] : s; Mode m = game.mode; game.mode = Mode::Arcade; game.running = true; bool trial = game.trial; game.trial = false; game.variant = variantOf(s["variant"].text()); game.difficulty = s["difficulty"].text(); game.D = config::difficulty(game.difficulty); game.daily = s["daily"].text(); game.score = e["score"].num(); game.wave = e["wave"].isNum() ? e["wave"].whole() : s["n"].whole(); game.stats = unpacked(e["stats"]);
  run::school = s["school"].text(); lineage::unpack(e["lineage"]); mine = true; game.endRun("quit"); game.trial = trial; game.mode = m; game.daily.clear(); clear();
}
void start() {
  string t; if (files::read(path(), t)) sheet = Json::parse(t); if (!sheet.isNull() && !good(sheet)) sheet = Json(); events::on<WaveAhead>([](const WaveAhead& e) { if (game.variant != Variant::Programme) take(e.def.n, &e.def); }); events::on<Ask>([](const Ask& a) { if (a.what == Ask::Map) take(std::max(1, programme::rooms), nullptr); });
  events::on<CatDied>([](const CatDied&) { if (!mine || sheet.isNull() || !game.counts()) return; if (game.lives <= 0) clear(); else { sheet["lives"] = std::max(1, sheet["lives"].whole() - 1); sheet["stats"]["deaths"] = sheet["stats"]["deaths"].num() + 1; write(); } }); events::on<RunEnding>([](const RunEnding&) { if (mine) clear(); });
}
}
