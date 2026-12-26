// The title page: a preprint about a cat. It reports the player's progress in its own words (version, status, citations),
// and Figure 1 is the game itself, played by the autopilot. The offer of the tutorial and the daily run belong to it.
#include "core/version.h"
#include "game/tutorial.h"
#include "game/boss.h"
#include "game/camera.h"
#include "meta/daily.h"
#include "meta/notes.h"
#include "meta/progress.h"
#include "meta/runsave.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/input.h"
#include "platform/phone.h"
#include "screens/screens.h"
#include "sound/sound.h"
#include <map>

namespace screens::title {
static double ketT = 0, reviewT = 0, reviewWait = -1; static size_t reviewK = 0; static string day; static const Json& S() { return save::d; }
static Node& pressed(const string& id, bool on) { return need(id).set("aria-pressed", on ? "true" : "false"); }
static void chips() { for (const char* pre : {"s-", "p-"}) { pressed(string(pre) + "sound", settings.sound); pressed(string(pre) + "music", settings.music); pressed(string(pre) + "voice", settings.voice); pressed(string(pre) + "aim", settings.autoAim); } }

// ----- Reviewer 1 has advice, Reviewer 2 has read how the last runs went -----
struct Review { const char* who; string text; };
static vector<Review> reviews() {
  vector<Review> v; for (auto& t : words()["tips"]) v.push_back({"Reviewer 1", t.text()}); const Json& L = S()["life"]; auto n = [&](const char* k) { return L[k].num(); }; std::map<string, int> how; int failed = 0, k = 0; for (auto& h : S()["hist"]) { if (++k > 10) break; const string& o = h["o"].text(); if (o != "win" && o != "quit") { failed++; how[o]++; } }
  if (failed >= 3) { auto top = std::max_element(how.begin(), how.end(), [](auto& a, auto& b) { return a.second < b.second; }); if (top->second >= 2) v.push_back({"Reviewer 2", "The cat was " + causeText(top->first) + str(" in %d of the last %d failed runs. The authors should address this before resubmitting.", top->second, failed)}); }
  if (n("splits") > 30 && n("folds") < n("splits") * 0.15) v.push_back({"Reviewer 2", "The authors split far more often than they fold. Coherence does not grow on trees."}); if (n("runs") > 3 && !n("perfect")) v.push_back({"Reviewer 2", "Not a single perfect fold. I am not convinced the authors have read the methods."});
  auto c = notes::count({"enemy:", "boss:", "law:", "event:", "hole:"}); if (n("runs") > 2 && c.seen < 15) v.push_back({"Reviewer 2", str("Only %d of %d subjects observed. The results section is thin.", c.seen, c.all)}); if (c.done >= 20) v.push_back({"Reviewer 1", str("%d conclusions, each with sources. A thorough piece of work.", c.done)});
  if (!S()["tut"].yes()) v.push_back({"Reviewer 2", "The introduction (§1) is skipped by most readers. The authors might begin there."}); if (n("runs") > 5 && !progress::cleared("graduate") && progress::furthest() >= 5) v.push_back({"Reviewer 2", "Halfway through the experiments, and yet the box remains closed."}); return v;
}
static void nextReview() { // the next one that is short enough for the room above the buttons
  Node &t = need("review-t"), &who = need("review-who"), *paper = page::root.find("#scr-title .preprint"), *play = page::root.find(".pp-play"); if (t.show == page::Show::None || !paper || !play) return; auto R = reviews(); // a phone has no room for reviewers
  for (size_t k = 0; k < R.size(); k++) { reviewK = (reviewK + 1 + size_t(k ? 0 : rndi(0, 2))) % R.size(); who.say(string(R[reviewK].who) + ":"); t.say(R[reviewK].text); page::layoutNow(); if (page::corner(t).y + t.h <= page::corner(*play).y - 12 && paper->insideH <= paper->h + 1) break; } t.look("opacity", "1");
}

// ----- what the page says -----
static void button(const string& id, const string& name, const char* icon, const string& label = "") { Node& b = need(id); b.clear(); b.say(name); withIcon(b, icon); b.set("aria-label", label.empty() ? name : label); }
static void continuing() { // a run that waits: Continue takes the place of the big button, and a new run moves beside it
  bool any = runsave::any(); Node &b = need("b-continue"), &n = need("b-start"); b.hide(!any); need("pp-go").cls("two", any); b.cls("btn-primary", any); n.cls("btn-primary", !any).cls("pp-new", any); if (!any) { button("b-start", "Open the box", "gate"); return; }
  n.clear().add(el("span", "", "New run")); b.clear().add(el("span", "ct", "<b>Continue · " + safe(runsave::where()) + "</b><small>" + safe(runsave::what()) + "</small>")); withIcon(b, "play");
}
void refresh() {
  bench::refresh();  string t = daily::today(); const Json& r = daily::record(t); double s = r["first"]["s"].num(); button("b-daily", "Daily · " + (r.isNull() ? daily::brief(t) : s < 1e6 ? fmtInt(s) : str("%.1fM", s / 1e6)), "calendar"); continuing(); int ch = progress::furthest(), all = int(config::chapters.size()); bool cleared = false; for (auto& c : S()["cleared"]) cleared |= c.yes(); int done = cleared ? all : ch - 1; double best = progress::bestScore();
  need("best-h").hide(!(best || ch > 1)); need("best").hide(!(best || ch > 1)).html("<b>" + fmtInt(best) + "</b>, " + (cleared ? "box <b>opened</b>" : string("chapter <b>") + roman(ch) + "</b>") + str(", %d of %d publications", papers::count(), int(papers::all().size())));
  need("pp-comments").html(str("%d experiments, %d waves", all, int(config::campaign.size())) + (done ? str(", <b class=\"y\">%d of %d</b> done", done, all) : "")); string ver = str("v%d", std::min(all, ch)), date = daily::label(t);
  need("pp-dates").html(ch > 1 ? "[Submitted 28 Nov 2026 (v1), last revised " + date + " (this version, <b>" + ver + "</b>)]" : "[Submitted 28 Nov 2026 (this version, <b>v1</b>)]"); need("stamp").say("arXiv:2611.20415" + ver + "  [quant-ph]  " + (ch > 1 ? date : "28 Nov 2026"));
  need("paper-status").set("class", string("pp-stamp ") + (cleared ? "ok" : done ? "" : "new")).html(cleared ? "<b>ACCEPTED</b><span>Phys. Rev. Cats " + t.substr(0, 4) + "</span>" : done ? str("<b>UNDER REVIEW</b><span>%d of %d experiments</span>", done, all) : "<b>PREPRINT</b><span>not peer reviewed</span>");
  double cited = S()["life"]["citesEarned"].num(); string line = VERSION_NAME + (cited > 0 ? " · Cited by " + fmtInt(cited) : ""); static string last; need("cited").say(line); bool longer = line != last; last = line; auto mode = [](const char* id, const char* name, const char* icon, const char* what, const char* full) { bool on = progress::unlocked(what); need(id).cls("locked", !on); button(id, name, on ? icon : "lock", string(full) + (on ? "" : ", locked")); }; mode("b-endless", "Endless", "infinity", "endless", "Endless"); mode("b-programme", "Research", "flow", "programme", "Research programme");
  auto pill = [](const char* id, double n) { need(id).say(n >= 1e4 ? str("%dk", int(n / 1000)) : n >= 1000 && phone() ? str("%.1fk", std::floor(n / 100) / 10) : n > 0 ? fmtInt(n) : ""); }; pill("cites-pill", S()["cites"].num()); pill("medal-pill", S()["medals"].num()); need("b-tutorial").cls("fresh", !S()["tut"].yes()); chips(); fit();
  if (longer) fit(); // the last line has to fit too
}
void tick(double dt) {
  if (!up("scr-title")) { cam.window.on = false; return; }
  if (Node* f = page::id("fig-win"); f && f->w > 0) { Vec c = page::corner(*f); double k = screen.rs; cam.window = {true, (c.x + f->w / 2 - screen.w / 2) * k, (c.y + f->h / 2 - screen.h / 2) * k, f->w * k / 2, f->h * k / 2}; } // the camera keeps the cats in the middle of Figure 1
  caption::tick(dt); if ((ketT -= dt) <= 0) { ketT = 0.9; bool alive = chance(0.5); need("ket-a").look("color", alive ? "var(--psi-0)" : ""); need("ket-b").look("color", alive ? "" : "var(--psi-2)"); }
  if ((reviewT -= dt) <= 0) { reviewT = 9; need("review-t").look("opacity", "0"); reviewWait = 0.45; } if (reviewWait > 0 && (reviewWait -= dt) <= 0) nextReview(); if (medals::owed > 0) { note(plural(medals::owed, "medal"), "For what you have already done, and looks cost less now. The cabinet shows what else pays.", 7); medals::owed = 0; save::write(); refresh(); }
}
static void tutorial() { play({Mode::Tutorial, 1, {}}); }
bool enter() { if (runsave::any()) goOn(); else page::press(&need("b-start")); return true; }

// ----- the daily run -----
void daily(const string& date) {
  day = daily::valid(date) ? date : daily::today(); const Json& r = daily::record(day); bool today = day == daily::today(); need("daily-d").say(daily::label(day) + (today ? " · today" : "")); double tries = r["tries"].num();
  need("daily-p").say(string(today ? "Everyone gets the same run today" : "Everyone who plays this date gets the same run") + ": the same laws, the same drops, the same boss attacks and the same luck when a bullet touches you. Graduate difficulty, no grant-office upgrades.");
  need("daily-r").say(r.isNull() ? "Your first attempt is the one that counts." : str("Your first attempt: wave %d, %s points. Anything more is practice", r["first"]["w"].whole(), fmtInt(r["first"]["s"].num()).c_str()) + (tries > 1 ? str(" (best %s in %d tries)", fmtInt(r["best"]["s"].num()).c_str(), int(tries)) : "") + "."); need("b-daily-go").say(r.isNull() ? "Begin" : "Practise"); need("b-daily-today").hide(today); need("scr-daily").hide(false); page::focus(&need("b-daily-go")); fit();
}
void straightToDaily() { daily(daily::today()); if (!runsave::any()) page::press(&need("b-daily-go")); } // with a run waiting, the page asks first
void start() {
  events::on<TutorialDone>([](const TutorialDone&) { save::d["tut"] = true; save::write(); toTitle(); note("Tutorial done", "Start with High School or Undergrad if you are new to bullet hells."); });
  for (Node* g : page::root.all(".preprint [data-ico]")) withIcon(*g, g->get("data-ico"));
  click("b-start", [] { Json& s = save::d; if (!s["tut"].yes() && !s["tutAsked"].yes() && s["life"]["runs"].num() <= 0) { s["tutAsked"] = 1; save::soon(); need("scr-tutoffer").hide(false); page::focus(&need("b-tut-yes")); fit(); return; } setup::open("campaign"); });
  click("b-continue", goOn); click("b-endless", [] { setup::open("endless"); }); click("b-programme", [] { setup::open("programme"); }); click("b-tutorial", tutorial); click("b-tut-yes", tutorial); click("b-tut-skip", [] { need("scr-tutoffer").hide(); setup::open("campaign"); }); click("b-lab", [] { play({Mode::Lab, 1, {}}); });
  click("b-daily", [] { daily(daily::today()); }); click("b-daily-today", [] { daily(daily::today()); }); click("b-daily-back", [] { need("scr-daily").hide(); });
  click("b-daily-go", [] { auto go = [] { need("scr-daily").hide(); play({Mode::Arcade, 1, {.difficulty = "graduate", .variant = Variant::Endless, .daily = day}}); }; if (runsave::any()) sure("b-daily-go", go, "This ends your saved run (" + runsave::where() + ", " + runsave::what() + ").", "daily-r"); else go(); });
  for (const char* pre : {"s-", "p-"}) for (auto [id, set] : {std::pair<const char*, bool*>{"sound", &settings.sound}, {"music", &settings.music}, {"voice", &settings.voice}, {"aim", &settings.autoAim}}) click(string(pre) + id, [set, id = string(id)] { *set = !*set; settings_file::save(); chips(); if (id == "sound") toast(settings.sound ? "Sound on" : "Sound off"); });
  click("s-full", [] { settings.fullscreen = !app::isFullscreen(); app::setFullscreen(settings.fullscreen); settings_file::save(); }); if (phone::is) need("s-full").hide(); if (phone::web) { need("b-min").hide(); need("b-close").hide(); } /* a page is closed like any other page */ click("b-min", app::minimise); click("b-close", [] { quit = true; }); // main.cpp saves everything on the way out
}
}
namespace screens { void mute() { settings.sound = !settings.sound; settings_file::save(); title::chips(); toast(settings.sound ? "Sound on" : "Sound off"); } }
