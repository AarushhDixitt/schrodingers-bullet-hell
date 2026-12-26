// The line under Figure 1 says what is happening in it: a law starts, a cat was hit, how many cats and enemies there are.
#include "game/laws.h"
#include "screens/screens.h"

namespace screens::caption {
static int runId = -1, deaths = 0, survived = 0, decohered = 0, folds = 0, rank = 0; static double until = 0, next = 0, now = 0; static string shown, law;
static bool fits(const string& html) { need("fig-txt").html(html); shown = html; page::layoutNow(); Node& c = *need("fig-txt").parent; return c.insideH <= c.h + 2; }
static void say(int importance, double seconds, const vector<string>& ways) { // several ways to say it, longest first: the first one that fits stays
  if (now < until && importance < rank) return; rank = importance; until = now + seconds; for (auto& w : ways) if (fits(w)) break;
}
static string first(const string& s) { size_t i = s.find(". "); return i == string::npos ? s : s.substr(0, i + 1); }
static void hit(const string& who, const string& odds, bool alive) {
  string end = string(" The cat is <b class=\"") + (alive ? "alive\">alive" : "dead\">dead") + "</b>."; if (odds.empty()) say(4, 2.8, {"Hit with no copies left." + end}); else say(alive ? 3 : 4, 2.8, {safe(who) + " was hit, with " + odds + " odds of death." + end, "Hit, with " + odds + " odds of death." + end});
}
void tick(double dt) {
  now += dt; auto& S = game.stats; if (runId != game.runId) { runId = game.runId; deaths = S.deaths; survived = S.survived; decohered = S.decohered; folds = S.folds; rank = 0; until = 0; law.clear(); }
  string id = laws::active.empty() ? "" : laws::active[0]->id; if (id != law) { law = id; if (!id.empty()) { Law& L = *laws::active[0]; vector<string> ways; for (auto& s : {L.brief, first(L.brief), first(L.line), string()}) ways.push_back(safe(L.name + ". " + s)); say(2, 3.6, ways); } }
  Measurement* m = player.meas && player.meas->what == Measurement::Hit ? player.meas.get() : nullptr; string who = m && !m->who.empty() && m->who.size() < 13 ? m->who : "One cat", odds = m && m->p < 0.999 ? fmtFrac(m->p) : "";
  if (S.deaths > deaths) hit(who, odds, false); else if (S.survived > survived) hit(who, odds, true); else if (S.decohered > decohered) say(3, 2.6, {"It lost coherence and collapsed into one cat."}); else if (S.folds > folds) { int k = game.foldKills; say(1, 2.2, {str("%d cats folded into one", player.foldN) + (k > 1 ? str(", taking %d enemies with them.", k) : k ? ", taking an enemy with them." : ".")}); }
  deaths = S.deaths; survived = S.survived; decohered = S.decohered; folds = S.folds; if (now < until || now < next) return; rank = 0; next = now + 0.3;
  int n = player.dead ? 0 : player.n(), foes = 0; for (auto& e : game.enemies.list()) if (!e->dead && !e->ghost) foes++; string t = string(n > 1 ? "A cat in superposition, " : "A cat in one place, ") + str("<i>n</i>\u00a0=\u00a0%d", std::max(1, n)) + (foes ? str(", against %d enem%s.", foes, foes == 1 ? "y" : "ies") : ". Nothing left to shoot."); if (t != shown) fits(t);
}
}
