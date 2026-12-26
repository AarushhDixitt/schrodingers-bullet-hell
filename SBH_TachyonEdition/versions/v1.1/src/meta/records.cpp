// The bookkeeper: listens to what happens in a run and writes down what is worth keeping. Records, split times, medals,
// publications, the statistics of a lifetime, and what a boss leaves behind. The rules of the game don't know about any of it.
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/programme.h"
#include "meta/cabinet.h"
#include "meta/daily.h"
#include "meta/flavour.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "sound/sound.h"

using save::d;
namespace records {
RunResult last;
static int rank() { return config::rank(game.difficulty); }
static void feats(std::initializer_list<std::pair<bool, const char*>> list) { for (auto& [yes, id] : list) if (yes) papers::unlock(id); }
static void more(Json& in, const string& key, double n = 1) { in[key] = in[key].num() + n; }
static void highest(Json& in, const char* key, double n) { in[key] = most(in[key].num(), n); }

// ----- split times: how long each wave took, against the best run so far and the fastest ever ("gold") -----
static Json& pace() { Json& r = d["splits"][string(name(game.variant)) + ":" + game.difficulty + ":" + std::to_string(game.stats.startWave)]; if (!r.isObject()) r = Json::parse(R"({"gold":{},"pb":{},"waves":0,"total":0})"); return r; }
static void waveLasted(const WaveLasted& e) {
  auto& L = game.stats.waveTimes; for (auto& w : L) if (w.n == e.n) return; Stats::WaveTime w{e.n, e.seconds, (L.empty() ? 0 : L.back().cum) + e.seconds}; string n = std::to_string(e.n);
  if (game.counts()) { Json& r = pace(); if (r["pb"].has(n)) { w.hasDiff = true; w.diff = w.cum - r["pb"][n].num(); } bool had = r["gold"].has(n); if (!had || e.seconds < r["gold"][n].num()) { w.gold = had; r["gold"][n] = e.seconds; } } L.push_back(w); if (w.gold) papers::unlock("gold");
}
static bool finishPace() { // the best run is the one that got furthest, and of those the fastest
  auto& L = game.stats.waveTimes; if (L.empty()) return false; Json& r = pace(); double n = double(L.size()); if (n < r["waves"].num() || (n == r["waves"].num() && L.back().cum >= r["total"].num())) return false;
  r["waves"] = n; r["total"] = L.back().cum; Json pb = Json::object(); for (auto& w : L) pb[std::to_string(w.n)] = w.cum; r["pb"] = pb; return true;
}
static void readPace() { game.pace.wave = [](int n) { const Json& r = pace(); const Json& t = r["pb"][std::to_string(n)]; return t.isNum() ? t.num() : -1; }; game.pace.total = game.counts() ? pace()["total"].num() : 0; }

// ----- a boss falls -----
static void bossBeaten(const BossBeaten& e) {
  Boss& B = *e.boss.boss; auto& S = game.stats; auto& E = game.experiment; double win = S.windowDmg / most(1e-9, S.bossDmg);
  if (game.counts()) {
    const string &id = B.id, &level = game.difficulty; bool first = d["beaten"][id].num() <= 0, endless = progress::unlocked("endless"), research = progress::unlocked("programme"), hadCat = progress::bossCat(id); more(d["beaten"], id); d["bossOn"][level] = true;
    if (first) { double n = progress::award(150 * game.D.cites); game.later(1.5, [title = "First defeat of " + bosses::nameOf(id), n] { note(title, "+" + fmtInt(n) + " citations."); }); }
    if (!research && progress::unlocked("programme")) game.later(3.4, [] { note("Unlocked", "The Research programme: a branching map of experiments, played on Graduate or harder.", 7); });
    if (!endless && progress::unlocked("endless")) game.later(4.2, [] { note("Unlocked", "Endless and Boss rush: three bosses beaten. Find them on the title page.", 7); });
    vector<string> volumes; for (int k = rank(); k >= 0; k--) volumes.push_back("b_" + id + (k ? "_" + std::to_string(k + 1) : "")); int won = medals::give("boss:" + id + ":" + level); string what = bosses::nameOf(id) + " beaten on " + game.D.name; // this volume, and every easier one
    if (!papers::unlock(volumes[0], false, vector<string>(volumes.begin() + 1, volumes.end()), won)) medals::note(won, what + ".");
    if (!hadCat && progress::bossCat(id)) for (auto& c : cabinet::shelf(cabinet::Cats)) if (c.boss == id) game.later(2.1, [n = c.name] { note("New cat", n + " is now a cat in your cabinet."); });
    if (!game.bossHits) { papers::unlock("flawless"); medals::earn("flawless:" + id + ":" + level, what + " without being measured once."); }
    S.cleanBosses = game.bossHits ? 0 : S.cleanBosses + 1; if (!run::school.empty()) d["bossSchool"][run::school] = true;
    feats({{S.cleanBosses >= 3, "streak3"}, {S.splits == game.bossFrom.splits, "lone"}, {S.time - game.bossFrom.t < 30, "quick"}, {game.lives == 1, "lastlife"}, {player.n() >= 16, "crowd"}, {game.inFold, "bossfold"}, {game.variant == Variant::Campaign && E.on && S.measurements == E.measured, "cleanexp"}, {S.bossDmg > 0 && win > 0.6, "window"}}); papers::checkStanding();
    if (!d["tracks"][id].yes()) { d["tracks"][id] = true; for (auto& s : sound::songs()) if (s.id == "boss:" + id) game.later(2.6, [n = s.name] { note("Song unlocked", "“" + n + "” is now in the settings, under Sound."); }); } save::soon();
  }
  Stats::Paper p{B.id, flavour::abstract(B.id), flavour::journal(), E.on && game.variant == Variant::Campaign, {}}; if (p.hasResult) p.result = {E.ch, S.time - E.t, S.survived - E.survived, S.measurements - E.measured, S.catsLost - E.lost, S.log10p - E.log, win}; S.papers.push_back(p);
}

// ----- things that earn something at once -----
static void done(const Feat& f) {
  const string& id = f.id; string level = game.difficulty, on = " on " + game.D.name + "."; if (id == "rush") { papers::unlock("rush"); if (!game.stats.deaths) papers::unlock("rushlife"); medals::earn("rush:" + level, "Every boss beaten in one Boss rush" + on); return; }
  if (startsWith(id, "cycle")) { int n = atoi(id.c_str() + 5); if (n == programme::CYCLES) medals::earn("programme:" + level, "Research programme published" + on); else medals::earn("cycle:" + level + ":" + std::to_string(n), (n > programme::CYCLES ? str("Tenure track cycle %d", n - programme::CYCLES) : string("Grant cycle ") + roman(n)) + " finished" + on); return; }
  if (startsWith(id, "elite:")) { if (!game.counts()) return; auto& all = enemies::elites(); Json& E = d["life"]["elites"]; more(E, id.substr(6)); feats({{true, "elite1"}, {std::all_of(all.begin(), all.end(), [&](auto& k) { return E[k].num() > 0; }), "elites5"}}); return; }
  papers::unlock(id, id == "tutorial"); if (id == "published" && game.counts()) { more(progress::record("programme", level), "clears"); if (rank() >= config::rank("postdoc")) papers::unlock("proghard"); save::soon(); }
}
static void waveCleared(const WaveCleared& e) {
  if (game.mode != Mode::Arcade) return; int n = e.def.n; feats({{n == 1 && game.variant == Variant::Campaign, "first"}, {n >= 3 && e.def.boss.empty() && !game.waveSplits, "classical"}, {game.stats.cleanWaves >= 5, "clean5"}}); if (game.variant == Variant::Endless && n % 10 == 0) medals::earn("endless:" + game.difficulty + ":" + std::to_string(n), str("Wave %d of Endless cleared on ", n) + game.D.name + ".");
}
static void campaignWon() {
  bool endless = progress::unlocked("endless"), nobel = progress::unlocked("nobel"); d["cleared"][game.difficulty] = true; string s; if (!endless && progress::unlocked("endless")) s = "Endless and Boss rush"; if (!nobel && progress::unlocked("nobel")) s += (s.empty() ? "" : " and ") + string("the Nobel Committee difficulty"); if (!s.empty()) { s[0] = char(std::toupper(s[0])); note("Unlocked", s + ".", 6); }
  int r = rank(); auto from = [&](const char* id) { return r >= config::rank(id); }; feats({{from("highschool"), "matric"}, {from("postdoc"), "tenure"}, {from("reviewer2"), "reviewer"}, {from("nobel"), "laureate"}, {!game.stats.deaths && game.stats.startWave == 1, "nolife"}, {!d["useUpg"].yes(true), "unfunded"}}); if (!run::school.empty()) papers::unlock("s_" + run::school); medals::earn("clear:" + game.difficulty, "Campaign finished on " + game.D.name + ".");
}

// ----- the run is over -----
static void ending(const RunEnding& e) {
  last = {}; string how = e.how; bool win = how == "win"; if (!game.counts() || (how == "quit" && game.stats.time < 15)) return; auto& S = game.stats; string V = name(game.variant); if (win && game.variant == Variant::Campaign) campaignWon();
  RunResult& R = last; R.counted = true; R.win = win; R.daily = !game.daily.empty(); { Json& r = progress::record(R.daily ? "daily" : V, game.difficulty); R.before = r["score"].num(); R.isBest = game.score > R.before && game.score > 0; R.bestWave = game.wave > r["wave"].num() && r["runs"].num() > 0; more(r, "runs"); highest(r, "score", game.score); highest(r, "wave", game.wave); highest(r, "kills", S.kills); if (win) { if (game.variant != Variant::Programme) more(r, "clears"); if (!(r["fastest"].num() > 0) || S.time < r["fastest"].num()) r["fastest"] = std::round(S.time); } }
  bool again = progress::record(R.daily ? "daily" : V, game.difficulty)["runs"].num() > 1; R.cites = progress::award((8 * std::sqrt(game.score / 1000) + 6 * S.wavesCleared + 60 * S.bossKills + (win ? 400 : 0)) * game.D.cites);
  Json& L = d["life"]; const std::pair<const char*, double> SUMS[] = {{"kills", S.kills}, {"deaths", S.deaths}, {"splits", S.splits}, {"folds", S.folds}, {"perfect", S.perfect}, {"survived", S.survived}, {"measurements", S.measurements}, {"observed", S.observed}, {"decohered", S.decohered}, {"grazes", S.grazes}, {"wavesCleared", S.wavesCleared}, {"bossKills", S.bossKills}, {"eliteKills", S.eliteKills}, {"pickups", S.pickups}, {"time", S.time},
    {"catsLost", S.catsLost}, {"dashes", S.dashes}, {"sprintT", S.sprintT}, {"mergers", S.mergers}, {"events", S.events}, {"perks", S.perks}, {"rerolls", S.rerolls}, {"score", game.score}, {"runs", 1}}; for (auto& [k, n] : SUMS) more(L, k, n);
  highest(L, "bestScore", game.score); highest(L, "bestWave", game.wave); highest(L, "longest", std::round(S.time)); highest(L, "bestMult", S.bestMult); Json& T = d["tally"]; auto tally = [&](const char* where, const std::map<string, int>& from) { for (auto& [k, n] : from) more(T[where], k.empty() ? "bullet" : k, n); }; tally("kill", S.killsBy); tally("death", S.causes); tally("law", S.lawWaves); tally("event", S.eventsBy); for (auto& [k, n] : S.lawWaves) more(L, "lawWaves", n); if (!run::school.empty()) more(T["school"], run::school);
  if (R.daily) R.firstDaily = daily::end();
  Json h = Json::object(); h["d"] = save::nowMs(); h["v"] = R.daily ? "daily" : V; h["df"] = game.difficulty; h["s"] = game.score; h["w"] = game.wave; h["t"] = std::round(S.time); h["k"] = S.kills; h["o"] = win ? "win" : how == "quit" ? "quit" : S.lastCause.empty() ? "bullet" : S.lastCause.c_str(); Json list = Json::list(); list.add(h); for (auto& old : d["hist"]) if (list.size() < 30) list.add(old); d["hist"] = list;
  auto& out = R.records; if (R.isBest && R.before > 0) { out.push_back("Best score on " + game.D.name + (game.variant == Variant::Campaign ? "" : " " + V) + " (was " + fmtInt(R.before) + ")"); if (game.score >= R.before * 1.1) medals::earn("pb:" + V + ":" + game.difficulty + ":" + std::to_string(int(std::floor(std::log(game.score) / std::log(1.5)))), "New personal best score."); }
  if (R.bestWave) out.push_back("Furthest wave: " + std::to_string(game.wave)); if (finishPace() && again) out.push_back("New personal best splits"); if (S.maxCats > L["maxCats"].num()) out.push_back("Most cats at once: " + std::to_string(S.maxCats)); if (S.log10p < L["bestOdds"].num()) out.push_back("Most improbable survival: " + fmtOdds(S.log10p));
  vector<string> joined, others; const string J = " joined the lineage"; for (auto& l : lineage::endRun()) if (l.ends_with(J)) joined.push_back(l.substr(0, l.size() - J.size())); else others.push_back(l);
  if (joined.size() == 1) out.push_back(joined[0] + J); else if (!joined.empty()) { size_t n = joined.size(); vector<string> some(joined.begin(), joined.begin() + long(std::min<size_t>(4, n))); out.push_back(str("%d cats joined the lineage (", int(n)) + join(some, ", ") + (n > 4 ? str(" and %d more", int(n - 4)) : "") + ")"); } out.insert(out.end(), others.begin(), others.end());
  bool E = game.variant == Variant::Endless; feats({{game.score >= 1e6, "million"}, {S.log10p <= -6, "improbable"}, {S.log10p <= -15, "astro"}, {S.grazes >= 100, "graze100"}, {L["kills"].num() >= 5000, "kills5k"}, {E && game.wave >= 20, "endless20"}, {E && game.wave >= 40, "endless40"}, {game.score >= 1e7, "tenmillion"}, {S.grazes >= 300, "graze300"}}); papers::checkStanding();
  highest(d["life"], "maxCats", S.maxCats); d["life"]["bestOdds"] = least(d["life"]["bestOdds"].num(), S.log10p); save::write();
}
void start() {
  events::on<WaveLasted>(waveLasted); events::on<BossBeaten>(bossBeaten); events::on<Feat>(done); events::on<WaveCleared>(waveCleared); events::on<RunEnding>(ending);
  events::on<RunStarted>([](const RunStarted& e) { if (e.mode != Mode::Arcade) return; last = {}; readPace(); if (game.daily.empty()) { Json& l = d["last"]; l["diff"] = game.difficulty; l["variant"] = name(game.variant); if (game.variant == Variant::Campaign) l["chapter"] = config::chapterOf(game.stats.startWave); } save::soon(); });
  events::on<WaveStarted>([](const WaveStarted& e) { if (game.counts() && game.variant == Variant::Campaign && e.def.chapter > d["reached"][game.difficulty].num(1)) { d["reached"][game.difficulty] = e.def.chapter; save::soon(); } });
  events::on<Survived>([](const Survived& e) { feats({{e.p >= 0.5 - 1e-9, "coin"}, {e.p >= 0.75 - 1e-9, "odds"}, {e.p >= 0.9 - 1e-9, "lucky90"}}); });
}
}
