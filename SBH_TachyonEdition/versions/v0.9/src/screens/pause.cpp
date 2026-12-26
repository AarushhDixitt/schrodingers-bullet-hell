// The pause page: how the run stands, and what is going on right now.
#include "game/boss.h"
#include "game/laws.h"
#include "game/programme.h"
#include "game/weather.h"
#include "meta/daily.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/notes.h"
#include "meta/runsave.h"
#include "screens/screens.h"

namespace screens::pausing {
static void row(Node& box, const char* kind, const string& glyph, const string& name, const string& line) { box.add(el("div", string("pn ") + kind, "<i>" + safe(glyph) + "</i><div><b>" + safe(name) + "</b>" + (line.empty() ? "" : "<span> · " + safe(line) + "</span>") + "</div>")); }
static void happening(Node& box) { // what the player has seen and written down, and nothing they couldn't know yet
  box.clear(); if (game.mode != Mode::Arcade && game.mode != Mode::Tutorial) return;
  if (game.boss && !game.boss->dead) {
    Boss& B = *game.boss->boss; string id = "boss:" + B.id; const Json &N = notes::subject(id), &seen = notes::seen(id); auto observed = [&](const string& k) { return seen["o"][k].yes() ? N["obs"][k]["t"].text() : string(); }; string line, move; for (auto& m : B.facts->moves) if (m.name == B.moveName) { move = m.id; line = m.line; }
    string known = observed(move); row(box, "boss", "☠", B.name + (B.moveName.empty() ? "" : " · now: " + B.moveName), known.empty() ? line : known); string note = seen["c"].yes() ? N["concl"].text() : observed("window"); if (note.empty() && notes::hasHypothesis(id)) note = "Hypothesis: " + N["hyp"].text(); row(box, "boss", "✎", "Your notes" + str(" · %d of %d observed", notes::seenCount(id), notes::total(id)), note.empty() ? "Not enough data yet. Keep observing." : note);
  }
  for (Law* l : laws::active) row(box, "law", l->glyph.empty() ? "∅" : l->glyph, l->name, l->brief.empty() ? l->how : l->brief); for (auto& w : weather::list) row(box, "law", "☼", w->name, w->line + str(" · %ds left", int(std::ceil(w->length - w->t))));
  struct Power { const char *glyph, *name, *what; double left; }; int more = std::max(1, player.boostQ); for (auto& p : {Power{"Ĥ⁺", "Ĥ⁺ booster", more > 1 ? "extra qubits" : "an extra qubit", player.boost}, {"T", "T gate", "shots go through", player.pierce}, {"❄", "Dilution fridge", "no decoherence", player.fridge}, {"π", "Spin echo", "echoes of every shot", player.echo}}) if (p.left > 0 && p.left < 1e6) row(box, "pow", p.glyph, p.name, string(p.what) + str(" · %ds left", int(std::ceil(p.left))));
  if (auto* s = run::schoolOf(run::school)) row(box, "sch", s->icon, s->name, s->sig); vector<string> vets; for (auto& c : player.cats) if (!c.trait.empty() && vets.size() < 4) { auto& t = lineage::traitOf(c.name); vets.push_back(c.name + " (" + t.name + ": " + t.desc + ")"); } if (!vets.empty()) row(box, "sch", "✶", vets.size() == 1 ? "A veteran is with you" : str("%d veterans are with you", int(vets.size())), join(vets, ", "));
  if (!box.kids.empty()) { Made h = el("h3", "", "What's happening"); h->parent = &box; box.kids.insert(box.kids.begin(), std::move(h)); page::touch(); }
}
void refresh() {
  bench::refresh();  auto& S = game.stats; Node& t = need("pause-stats").clear(); auto stat = [&](const char* k, const string& v) { t.add(el("div", "st", string("<span>") + k + "</span><b>" + safe(v) + "</b>")); }; stat("Score", fmtInt(game.score)); stat("Wave", std::to_string(game.wave) + (game.variant == Variant::Campaign && director.has ? string(" · chapter ") + roman(director.def.chapter) : "")); stat("Measurements survived", std::to_string(S.survived)); stat("Odds of this timeline", fmtOdds(S.log10p));
  if (game.mode == Mode::Arcade) stat("Difficulty", game.D.name + (!game.daily.empty() ? " · Daily " + daily::brief(game.daily) : game.variant == Variant::Endless ? " · Endless" : game.variant == Variant::Rush ? " · Boss rush" : "")); happening(need("pause-now"));
  Node& list = need("pause-perks").clear(); for (auto& d : run::discoveries()) if (auto it = run::found.find(d.id); it != run::found.end()) list.add(el("span", d.price.empty() ? "" : "priced", "<i>" + safe(d.icon) + "</i>" + safe(d.name + (it->second > 1 ? str(" ×%d", it->second) : "")) + (d.price.empty() ? "" : "<em>Price: " + safe(d.price) + "</em>")));
}
void start() {
  for (auto [id, i] : {std::pair<const char*, const char*>{"p-photo", "camera"}, {"b-restart", "restart"}, {"b-quit", "exit"}, {"b-resume", "play"}, {"p-guide", "book"}, {"p-notes", "notes"}, {"p-settings", "dial"}}) withIcon(string(id), i); click("b-resume", resume);
  // both take a second press during a run: one ends it, the other leaves the wave
  auto twice = [](const char* id, void (*go)(), string why) { if (game.mode != Mode::Arcade) go(); else sure(id, go, why); }; click("b-restart", [twice] { twice("b-restart", restart, "Restart ends this run and starts a new one."); });
  click("b-quit", [twice] { twice("b-quit", toTitle, runsave::saved().isNull() || !game.counts() ? "This run is not saved, so quitting ends it." : "You can continue later, from the start of " + runsave::where() + "."); });
}
}
