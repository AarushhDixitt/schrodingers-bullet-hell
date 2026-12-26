// A new experiment: which mode, how hard, and where to start.
#include "game/boss.h"
#include "meta/progress.h"
#include "meta/runsave.h"
#include "meta/save.h"
#include "screens/screens.h"

namespace screens::setup {
static struct { string variant = "campaign", difficulty = "undergrad", before; int chapter = 1; } choice; // before: the difficulty the campaign had, for when the player comes back to it
static bool hard(const string& v) { return v != "campaign"; } // every mode beyond the campaign is played on Graduate or harder
static bool shut(const string& v) { return hard(v) && !progress::unlocked(v); }
static string nameOf(const string& v) { return v == "programme" ? "Research programme" : v == "endless" ? "Endless" : v == "rush" ? "Boss rush" : "Campaign"; }
static string about(const string& v, bool locked) {
  if (locked) return v == "programme" ? "Beat any boss, on any difficulty, to unlock the Research programme. It is played on Graduate or harder." : "Beat three different bosses (or finish the campaign on Undergrad) to unlock " + nameOf(v) + str(". Bosses beaten so far: %d of 3. It is played on Graduate or harder.", progress::bossesBeaten());
  if (v == "campaign") return "Ten experiments of four waves: three with laws of physics suspended, then a boss. Beat a boss and you choose a discovery for the rest of the run.";
  if (v == "programme") return "A new map every run. Three grant cycles of branching rooms: experiments, risky experiments, anomalies, a grant office, peer review and conferences, each cycle ending in a boss. Funding is earned and spent inside the run. Beat the third boss and your paper is published; Tenure track goes on for as long as you last. Played on Graduate or harder.";
  if (v == "endless") return "The waves never stop. Laws combine at random, a random boss arrives every fifth wave, and every wave is harder than the last. The background changes colour as you go. Elites and space weather (meteor showers, eclipses, black holes) turn up more and more often. Played on Graduate or harder.";
  return "Every boss back to back, each with a law of physics suspended and a discovery after it. Then around again, tougher. Space weather turns up as you go. Played on Graduate or harder.";
}
static void refresh() {
  auto& C = choice; bool locked = shut(C.variant), campaign = C.variant == "campaign"; const Json& S = save::d;
  for (string v : {"campaign", "programme", "endless", "rush"}) { Node& t = need("mode-" + v); t.set("aria-selected", v == C.variant ? "true" : "false").html(v == "programme" ? "<span class=\"lw\">Research </span>programme" : nameOf(v)); if (shut(v)) t.add(icon("lock")); } need("mode-note").say(about(C.variant, locked)); need("setup-body").hide(locked); locked ? need("b-begin").set("disabled") : need("b-begin").drop("disabled");
  Node& list = need("diffs").clear().cls("four", hard(C.variant)); auto record = [&](const string& id) -> const Json& { return S["rec"][C.variant + ":" + id]; };
  for (auto& D : config::difficulties) {
    if (hard(C.variant) && config::rank(D.id) < config::rank("graduate")) continue; bool closed = progress::locked(D.id); int at = S["reached"][D.id].whole(1); double best = record(D.id)["score"].num();
    Made b = el("button", "dcard", "<b>" + safe(D.name) + "</b><span>" + safe(closed ? "Finish the campaign on Reviewer 2 to be considered." : D.blurb) + "</span><small>" + str("%d lives · score ×%s", D.lives, fmtNum(D.score).c_str()) + "<i>" + (S["cleared"][D.id].yes() ? " · box opened" : campaign && at > 1 ? string(" · ch. ") + roman(at) : "") + (best > 0 ? " · best " + fmtInt(best) : "") + "</i></small>");
    b->set("role", "radio").set("aria-checked", D.id == C.difficulty ? "true" : "false").look("--dc", color(hueByName(D.col))); if (closed) { b->set("disabled"); b->find("b")->add(icon("lock")); } b->on([id = D.id] { choice.difficulty = id; choice.chapter = std::min(choice.chapter, progress::reached(id)); refresh(); }); list.add(std::move(b));
  }
  need("chap-wrap").hide(!campaign); Node& row = need("chaps").clear(); int most = progress::reached(C.difficulty); for (int n = 1; n <= int(config::chapters.size()); n++) { Made b = el("button", "chap", string("<small>Ch. ") + roman(n) + str("<i> · wave %d</i></small><span>", (n - 1) * config::CHAPTER_LEN + 1) + safe(n > most ? "???" : config::chapters[size_t(n - 1)].title) + "</span>"); b->set("role", "radio").set("aria-checked", n == C.chapter ? "true" : "false"); if (n > most) b->set("disabled"); b->on([n] { choice.chapter = n; refresh(); }); row.add(std::move(b)); }
  const Json& r = record(C.difficulty); int runs = r["runs"].whole(), clears = r["clears"].whole(); string s = runs ? "Best on this setting: <b>" + fmtInt(r["score"].num()) + "</b> · furthest wave <b>" + std::to_string(r["wave"].whole()) + "</b> · " + plural(runs, "run") + (clears ? str(" · finished %d×", clears) + (r["fastest"].num() > 0 ? ", fastest " + fmtTime(r["fastest"].num()) : "") : "") : "No runs on this setting yet.";
  if (campaign && C.chapter > 1) s += string(" Starting at chapter ") + roman(C.chapter) + str(" gives you an interpretation and %d free discover%s", C.chapter - 1, C.chapter == 2 ? "y." : "ies."); if (campaign) s += "<span class=\"xl\"> Chapters open per difficulty: reaching one on a harder setting opens it on the easier ones too.</span>"; need("rec-line").html(s); need("use-upg").checked = S["useUpg"].yes(true); fit();
}
void open(const string& variant, const string& from) {
  const Json& last = save::d["last"]; string id = last["diff"].text("undergrad"); if (config::rank(id) < 0 || progress::locked(id)) id = "undergrad"; choice = {variant, id, "", std::max(1, std::min(last["chapter"].whole(1), progress::reached(id)))}; if (hard(variant) && config::rank(id) < config::rank("graduate")) { choice.before = id; choice.difficulty = "graduate"; } show("scr-setup", from); refresh(); page::focus(&need("b-begin"));
}
void start() {
  for (string v : {"campaign", "programme", "endless", "rush"}) click("mode-" + v, [v] { auto& C = choice; C.variant = v; if (hard(v) && config::rank(C.difficulty) < config::rank("graduate")) { C.before = C.difficulty; C.difficulty = "graduate"; } else if (!hard(v) && !C.before.empty()) { C.difficulty = C.before; C.before.clear(); } C.chapter = std::min(C.chapter, progress::reached(C.difficulty)); refresh(); });
  need("use-upg").input = [] { save::d["useUpg"] = need("use-upg").checked; save::soon(); }; click("b-setup-back", [] { hide("scr-setup"); });
  click("b-begin", [] { auto& C = choice; if (shut(C.variant) || progress::locked(C.difficulty)) return; auto go = [] { auto& C = choice; play({Mode::Arcade, C.variant == "campaign" ? (C.chapter - 1) * config::CHAPTER_LEN + 1 : 1, {.difficulty = C.difficulty, .variant = variantOf(C.variant)}}); }; if (runsave::any()) sure("b-begin", go, "This ends your saved run (" + runsave::where() + ", " + runsave::what() + ").", "rec-line"); else go(); });
}
}
