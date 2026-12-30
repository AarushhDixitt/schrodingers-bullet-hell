// Pages with cards to choose from: a discovery, an interpretation, or what a room of the Research programme offers. The
// game stands still until one is picked.
#include "game/boss.h"
#include "game/programme.h"
#include "game/waves.h"
#include "meta/mods.h"
#include "meta/notes.h"
#include "screens/screens.h"
#include "sound/sound.h"

namespace screens::choice {
struct Pick { string icon, tag, name, text, price, motto; std::function<string()> take; };      // take: what it does; it says what the log should show
static vector<Pick> picks; static std::function<void()> then;
static void goOn(const string& id) { need(id).hide(); page::focus(nullptr); game.state = State::Playing; input::playing = true; input::clear(); page::root.cls("playing"); }
static void take(size_t k) { if (!up("scr-choice") || k >= picks.size()) return; auto f = picks[k].take; goOn("scr-choice"); feed(f(), "gold", "chosen"); sfx("power"); auto next = std::move(then); then = nullptr; if (next) next(); }
bool number(int k) { if (k < 0 || k >= int(picks.size())) return true; take(size_t(k)); return true; }
static void paper(bool wanted) { // what was published about the boss that was just beaten
  Node& n = need("choice-paper").clear(); auto& all = game.stats.papers; n.hide(!wanted || all.empty()); if (!wanted || all.empty()) return; auto& p = all.back(); n.add(el("small", "", safe(p.journal + " · " + bosses::nameOf(p.boss)))); n.add(el("p", "", safe(p.text))); if (!p.hasResult) return;
  auto& r = p.result; n.add(el("h5", "res-h", string("Results · Experiment ") + roman(r.ch) + ": " + safe(config::chapters[size_t(r.ch - 1)].title))); vector<string> L = {fmtTime(r.time) + " in the box", str("%d of %d measurements survived", r.survived, r.measured), plural(r.lost, "cat") + " lost"}; if (r.win > 0) L.push_back(str("%d%% of the boss damage in its weak window", int(std::lround(r.win * 100)))); L.push_back("odds of this timeline " + fmtOdds(r.log)); n.add(el("p", "res", safe(join(L, " · "))));
  if (const string& c = notes::subject("boss:" + p.boss)["concl"].text(); !c.empty()) n.add(el("p", "res concl-line", "Conclusion, written up in your lab notes: " + safe(c)));
}
static void cards(const string& title, const string& sub) {
  need("choice-title").say(title); need("choice-sub").say(sub); Node& box = need("perks").clear(); string keys; int n = int(picks.size());
  for (int k = 0; k < n; k++) { auto& p = picks[size_t(k)]; Made b = el("button", "pcard", "<div class=\"ic\">" + safe(p.icon) + "</div><small>" + safe(p.tag) + "</small><h4>" + safe(p.name) + "</h4>" + (p.motto.empty() ? "" : "<em class=\"motto\">“" + safe(p.motto) + "”</em>") + "<p>" + safe(p.text) + "</p>" + (p.price.empty() ? "" : "<p class=\"cost\">" + safe(p.price) + "</p>") + str("<span class=\"k\">%d</span>", k + 1)); b->on([k] { take(size_t(k)); }); box.add(std::move(b)); keys += (k == 0 ? "" : k == n - 1 ? " or " : ", ") + std::to_string(k + 1); }
  need("scr-choice").cls("many", n > 4); show("scr-choice"); grid(box, 190); need("choice-note").say("Press " + keys + ", or click a card."); fit(); page::focus(box.kids.empty() ? nullptr : box.kids[0].get()); sfx("choose");
}
void discovery(const Ask& a) {
  auto ids = run::offer(mods.choices); then = a.then; if (ids.empty()) { goOn("scr-choice"); if (auto f = std::move(then)) f(); return; } picks.clear();
  for (auto& id : ids) {
    const Discovery& d = *run::discovery(id); int n = run::found.count(id) ? run::found[id] : 0; auto* s = run::schoolOf(d.school);
    picks.push_back({d.icon, n ? str("Level %d of %d", n + 1, d.most) : !d.price.empty() ? "Has a price" : d.once ? "Single use" : s ? s->name + " only" : "New", d.name, d.desc, d.price.empty() ? "" : "Price: " + d.price + (id == "publish" ? str(" You have %d.", game.lives) : ""), "", [id] {
      const Discovery& d = *run::discovery(id); run::take(id); if (d.more) then = [left = d.more, last = std::move(then), name = d.name] { // this one brings more to choose from, one after the other
        auto again = std::make_shared<std::function<void(int)>>(); *again = [again, last, name](int k) { if (k) game.ask({Ask::Discovery, name, k > 1 ? "Two more discoveries. This is the first." : "And the second.", [again, k] { (*again)(k - 1); }}); else if (last) last(); }; (*again)(left); };
      return d.name; }});
  }
  paper(a.paper); cards(a.title, a.text);
}
void school(const Ask& a) { // once per run, after the first boss, or at the start when chapters are skipped
  then = a.then; picks.clear(); for (auto& s : run::schools()) picks.push_back({s.icon, "Interpretation", s.name, s.sig, "Cost: " + s.cost, s.motto, [id = s.id] { run::choose(id); return run::schoolOf(id)->name; }});
  paper(a.paper && !phone()); cards("Choose an interpretation", "How you read quantum mechanics shapes the rest of this run: a signature ability, a cost, and discoveries only your school is offered."); // a phone has room for five cards or the paper, and the discoveries come next with the same paper
}
void special(const Ask& a) { // three to choose from, before the first map of a Research programme
  then = a.then; picks.clear(); vector<const Special*> all; for (auto& s : run::specials()) all.push_back(&s); looks().shuffle(all); all.resize(std::min<size_t>(3, all.size()));
  for (auto* s : all) picks.push_back({s->icon, "Specialisation", s->name, s->good, "Downside: " + s->bad, s->motto, [s] { run::specialise(s->id); return s->name; }});
  paper(false); cards("Choose a specialisation", "What kind of physicist are you? One thing gets better, one gets worse, for the whole programme.");
}
void room(const Ask&) {
  auto& S = programme::sheet; need("room-title").say(S.title); Node &sub = need("room-sub").clear(), &box = need("room-cards").clear(); sub.say(S.text); if (S.funding) withIcon(sub, "fund"); Node* first = nullptr;
  for (auto& c : S.cards) { Made b = el("button", "pcard", "<div class=\"ic\"></div><small>" + safe(c.tag) + "</small><h4>" + safe(c.name) + "</h4><p>" + safe(c.text) + "</p>"); withIcon(*b->find(".ic"), c.icon); if (c.tag.ends_with(" funding")) withIcon(*b->find("small"), "fund"); if (c.off) b->set("disabled"); else if (!first) first = b.get(); b->on([f = c.take] { sfx("choose"); auto go = f; goOn("scr-room"); if (go) go(); }); box.add(std::move(b)); }
  need("room-leave").hide(!S.leave); show("scr-room"); grid(box, 190, false); fit(); page::focus(first);
}
void start() { click("room-leave", [] { goOn("scr-room"); programme::leave(); }); }
}
