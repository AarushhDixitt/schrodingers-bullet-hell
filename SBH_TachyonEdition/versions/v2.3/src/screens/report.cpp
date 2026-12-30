// The end of a run: what happened, what it earned, and an obituary put together from the facts. Whoever wins gets one too, withdrawn.
#include "game/boss.h"
#include "game/programme.h"
#include "game/waves.h"
#include "meta/daily.h"
#include "meta/flavour.h"
#include "meta/mods.h"
#include "meta/paper.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "platform/input.h"
#include "screens/screens.h"

namespace screens::report {
static string paperTitle;
struct Fact { const char* what; string value; };
static void facts(const string& id, const vector<Fact>& list) { Node& n = need(id).clear(); for (auto& f : list) n.add(el("div", &f == &list[0] ? "st big" : "st", string("<span>") + f.what + "</span><b>" + safe(f.value) + "</b>")); }
static string modeName() { return game.variant == Variant::Endless ? "Endless" : game.variant == Variant::Programme ? "Research programme" : "Boss rush"; }
static void earned(const string& id) {
  auto& R = records::last; Node& n = need(id).clear(); n.hide(!R.counted); if (!R.counted) return; string s = "<b>+" + fmtInt(R.cites) + "</b><span> citations. You have " + fmtInt(save::d["cites"].num()) + " to spend in the grant office.</span>";
  if (R.daily) s += "<span> </span><em>" + (R.firstDaily ? "First attempt at the " + daily::brief(game.daily) + " daily: this is your score for the day." : "Practice run: your " + daily::brief(game.daily) + " score stays " + fmtInt(daily::record(game.daily)["first"]["s"].num()) + ".") + "</em>"; else if (R.isBest) s += "<span> </span><em>New best score for " + game.D.name + (game.variant == Variant::Campaign ? "" : " " + modeName()) + ".</em>"; n.html(s); withIcon(n, "cite");
}
static string dead() { return game.lives <= 0 && !game.stats.lastCat.empty() ? game.stats.lastCat : player.name; } // the cat that was hit last, as in the message over the arena
static vector<std::pair<const Discovery*, int>> found() { vector<std::pair<const Discovery*, int>> v; for (auto& d : run::discoveries()) if (auto it = run::found.find(d.id); it != run::found.end()) v.push_back({&d, it->second}); return v; }
static void table(const string& id, bool win) {
  auto& S = game.stats; vector<Fact> rows; paperTitle = flavour::title(win); rows.push_back({"Paper", "“" + paperTitle + "”"});
  if (!S.causes.empty()) { auto top = std::max_element(S.causes.begin(), S.causes.end(), [](auto& a, auto& b) { return a.second < b.second; }); rows.push_back({"Most common death", causeText(top->first) + (top->second > 1 ? str(" (%d×)", top->second) : "")}); }
  auto F = found(); std::stable_sort(F.begin(), F.end(), [](auto& a, auto& b) { return a.second > b.second; }); vector<string> combo; if (auto* s = run::schoolOf(run::school)) combo.push_back(s->name); for (size_t i = 0; i < F.size() && i < 3; i++) combo.push_back(F[i].first->name + (F[i].second > 1 ? str(" ×%d", F[i].second) : "")); if (!combo.empty()) rows.push_back({"Best combination", join(combo, " + ")});
  for (auto [name, n] : {std::pair<const char*, int>{"Perfect folds", S.perfect}, {"Elites defeated", S.eliteKills}, {"Space weather survived", S.events}, {"Medals earned", S.medals}}) if (n) rows.push_back({name, std::to_string(n)}); if (auto& P = S.pubs; !P.empty()) rows.push_back({"Published", join(vector<string>(P.begin(), P.begin() + long(std::min<size_t>(5, P.size()))), " · ") + (P.size() > 5 ? str(" and %d more", int(P.size()) - 5) : "")}); // those of the last fight had no calm moment left
  if (!records::last.records.empty()) rows.push_back({"Records beaten", join(records::last.records, " · ")});
  paper::write(win, paperTitle, win ? player.name : dead(), causeText(S.lastCause)); // the page says more
  Node& n = need(id).clear(); for (auto& r : rows) n.add(el("div", "", string("<span>") + r.what + "</span><b>" + safe(r.value) + "</b>"));
  Made b = el("button", "btn", "Read it"); b->id = win ? "b-win-paper" : "b-over-paper"; b->on([win] { sheet::open(win ? "scr-win" : "scr-over"); }); for (auto& k : n.kids) if (!k->isText()) { k->add(std::move(b)); break; }
}
// a few short paragraphs, built from what actually happened
static string obituary() {
  auto& S = game.stats; const string name = dead(); string place = !director.has ? "the laboratory" : !director.def.boss.empty() ? bosses::nameOf(director.def.boss) : director.def.name; vector<string> P;
  P.push_back(str("%s (timeline 0x%06X) died in wave %d, %s, after %s in the box. They were %s.", name.c_str(), unsigned(std::fmod(std::fabs(S.log10p * 1e5 + game.score), 0xffffff)), game.wave, place.c_str(), fmtTime(S.time).c_str(), causeText(S.lastCause).c_str()));
  vector<const Stats::Lost*> lost; for (auto& c : S.lost) if (c.name != name) lost.push_back(&c); int n = int(lost.size());
  if (n) {
    vector<string> few; for (int i = n - 1; i >= 0 && i >= n - 4; i--) { string why = causeText(lost[size_t(i)]->cause); if (startsWith(why, "measured by ")) why = why.substr(12); few.push_back(lost[size_t(i)]->name + " (" + why + ", wave " + std::to_string(lost[size_t(i)]->wave) + ")"); }
    P.push_back(name + str(" was predeceased by %d of their own branches: ", n) + join(few, ", ") + (n > 4 ? str(n == 5 ? ", and %d other whose name the universe did not keep" : ", and %d others whose names the universe did not keep", n - 4) : "") + ". They are survived by " + (S.maxCats > 1 ? std::to_string(S.maxCats - 1) : "no") + " versions of themselves in neighbouring timelines, none of whom return calls.");
  } else P.push_back(S.maxCats > 1 ? name + str(" split into as many as %d cats and lost none of them, which the committee finds suspicious.", S.maxCats) : name + " never once entered superposition, which the committee finds baffling.");
  if (S.lucky.n) P.push_back(str("Their luckiest moment came in wave %d: %s touched them while they were %d cats, with a %d%% chance of death, and they walked away.", S.lucky.wave, S.lucky.cause == "bullet" ? "a bullet" : enemies::isBody(S.lucky.cause) || startsWith(lower(S.lucky.cause), "the ") ? S.lucky.cause.c_str() : ("the " + S.lucky.cause).c_str(), S.lucky.n, int(std::lround(S.lucky.p * 100))));
  static const std::map<string, string> BELIEVER = {{"cph", "Copenhagenist"}, {"mw", "Many-Worlder"}, {"pw", "Bohmian"}, {"qb", "QBist"}, {"sd", "Superdeterminist"}}; auto it = BELIEVER.find(run::school); string who = it != BELIEVER.end() ? "A committed " + it->second : "Never one to pick an interpretation";
  auto F = found(); vector<string> names; for (auto& f : F) if (names.size() < 4) names.push_back(f.first->name); P.push_back(who + ", " + name + " " + (F.empty() ? "made no discoveries" : "made " + plural(int(F.size()), "discovery", "discoveries") + " (" + join(names, ", ") + (F.size() > 4 ? ", …" : "") + ")") + (S.papers.empty() ? "" : " and is best remembered for a paper in " + S.papers.back().journal + " on " + bosses::nameOf(S.papers.back().boss)) + ".");
  static const vector<string> LAST = {"In lieu of flowers, please do not open the box.", "The family asks that you stop observing them.", "A memorial will be held in every timeline except this one.", "They are not dead, merely very improbable.", "Their final words were a superposition of two different sentences."}; P.push_back(looks().pick(LAST)); return join(P, "\n\n");
}
static void odds(const string& id, const string& before, const string& after) { need(id).html(safe(before) + "<b>" + safe(fmtOdds(game.stats.log10p)) + "</b>" + safe(after)); }
void over() {
  hushToasts(); page::root.cls("playing", false); auto& S = game.stats; auto& d = director.def; bool nudge = false;
  if (game.mode == Mode::Arcade && !save::d["tut"].yes() && !save::d["tutNudged"].yes() && game.wave <= 3 && !S.folds) { double n = save::d["earlyNoFold"].num() + 1; save::d["earlyNoFold"] = n; if (n >= 2) { nudge = true; save::d["tutNudged"] = 1; } save::soon(); } // twice dead early without a single fold: the tutorial might help, said once
  need("over-tut").hide(!nudge); if (nudge) need("over-tut-key").say(input::cap(Act::Fold)); string sub = "(in this timeline)";
  if (!game.daily.empty()) sub += " · Daily experiment, " + daily::label(game.daily) + str(": wave %d.", game.wave); else if (game.mode == Mode::Arcade && director.has) sub += game.variant == Variant::Campaign ? string(" · Experiment ") + roman(std::max(1, d.chapter)) + ", " + config::chapters[size_t(std::max(1, d.chapter) - 1)].title + ": inconclusive." : game.variant == Variant::Programme ? " · " + programme::label() + ": funding withdrawn." : " · " + modeName() + str(", wave %d: data lost.", game.wave);
  need("over-sub").say(sub); facts("over-stats", {{"Score", fmtInt(game.score)}, {"Wave reached", std::to_string(game.wave)}, {"Time in the box", fmtTime(S.time)}, {"Kills", fmtInt(S.kills)}, {"Measurements survived", std::to_string(S.survived)}, {"Most cats at once", std::to_string(S.maxCats)}, {"Bosses defeated", std::to_string(S.bossKills)}, {"Cats lost", std::to_string(S.catsLost)}, {"Grazes", fmtInt(S.grazes)}});
  earned("over-earn"); odds("over-odds", "The probability of this exact timeline was ", ". Every other version of you is somewhere else, doing better or worse."); table("over-report", false); need("obit").say(obituary()); need("obit-row").hide(); need("share-text").hide(); need("b-over-grants").hide(!records::last.counted); show("scr-over"); page::focus(&need("b-again"));
}
void won() {
  hushToasts(); page::root.cls("playing", false); auto& S = game.stats; bool prog = game.variant == Variant::Programme; need("win-h").say(prog ? "Published." : "The box is open."); need("win-sub").say(prog ? str("%d rooms, %d bosses, and the paper is out. The cat is alive.", programme::rooms, S.bossKills) : "The cat is alive. In this timeline, at least.");
  facts("win-stats", {{"Score", fmtInt(game.score)}, {"Difficulty", game.D.name}, {"Time in the box", fmtTime(S.time)}, {"Kills", fmtInt(S.kills)}, {"Bosses defeated", std::to_string(S.bossKills)}, {"Measurements survived", std::to_string(S.survived)}, {"Most cats at once", std::to_string(S.maxCats)}}); earned("win-earn");
  odds("win-odds", player.name + " is alive. Out of every timeline that opened this box, yours had odds of ", progress::unlocked("endless") ? ". Endless and Boss rush are open." : ". Beat three different bosses, or finish on Undergrad or harder, to open Endless and Boss rush."); table("win-report", true); need("win-obit").say(paper::alive()); show("scr-win"); page::focus(&need("b-win-endless"));
}
static void copy(bool win) {
  auto& S = game.stats; const string odds = fmtOdds(S.log10p), points = fmtInt(game.score); string t;
  if (!game.daily.empty()) t = daily::shareText(); else if (win) t = "Schrödinger’s Bullet Hell: " + player.name + " opened the box on " + game.D.name + ". " + points + " points in " + fmtTime(S.time) + ", every boss down, " + str("%d measurements survived, and the odds of my timeline were ", S.survived) + odds + ". The cat is alive.";
  else t = "Schrödinger’s Bullet Hell (" + game.D.name + (game.variant == Variant::Campaign ? "" : ", " + modeName()) + "): " + dead() + str(" reached wave %d with ", game.wave) + points + " points. Survived " + plural(S.survived, "measurement") + ", " + (S.maxCats > 1 ? str("was %d cats at once", S.maxCats) : "never split") + ", and the odds of my timeline were " + odds + ". The cat is dead (in this timeline)."; clip(t, "Result copied");
}
void start() {
  click("b-again", restart); click("b-title", toTitle); click("b-copy", [] { copy(false); }); click("b-over-tut", [] { play({Mode::Tutorial, 1, {}}); }); click("b-win-title", toTitle); click("b-win-copy", [] { copy(true); }); click("b-win-endless", [] { toTitle(); setup::open("endless"); });
}
}
