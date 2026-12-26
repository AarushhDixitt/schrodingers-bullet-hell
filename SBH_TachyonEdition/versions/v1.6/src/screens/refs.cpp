// The last page of the paper: references by topic, the revision history, and the credits.
#include "core/version.h"
#include "platform/phone.h"
#include "screens/screens.h"
#include <SDL3/SDL_misc.h>

namespace screens::refs {
struct List { string id, tab; int at = 0; vector<string> topics; }; static List papers{"rp", "refs", 0, {}}, people{"rc", "cred", 0, {}}; // two lists with arrows, one page of each can be seen
static string tab = "refs";
static string link(const string& text, const string& url) { return "<a data-url=\"" + safe(url) + "\">" + safe(text) + "</a>"; }
static string etAl(const string& s) { string out; auto v = split(s, '*'); for (size_t i = 0; i < v.size(); i++) out += i % 2 ? "<i>" + safe(v[i]) + "</i>" : safe(v[i]); return out; } // *et al.*
static void go(List& L, int k) { // all pages lie on top of each other and only one is visible, so the letters are the same size on each
  int n = int(L.topics.size()); L.at = std::max(0, std::min(n - 1, k)); int i = 0; for (auto& q : need(L.id + "-list").kids) q->cls("on", i++ == L.at); need(L.id + "-topic").say(L.topics[size_t(L.at)]); need(L.id + "-page").say(str("%d of %d", L.at + 1, n)); auto off = [&](const char* b, bool o) { Node& q = need(L.id + b); o ? q.set("disabled") : q.drop("disabled"); }; off("-prev", !L.at); off("-next", L.at == n - 1);
}
static void build() {
  const Json& W = words(); int n = 0; Node& box = need("rp-list"); for (auto& topic : W["refs"]) {
    string s; for (auto& r : topic[1]) { string title = r[1].text(), game = r[6].text(), vol = r[3].isText() ? r[3].text() : std::to_string(r[3].whole()); s += str("<li><span class=\"n\">[%d]</span><div>", ++n) + etAl(r[0].text() + ", ") + link(title, r[5].text()) + (title.back() == '?' ? " " : ", ") + "<i>" + safe(r[2].text()) + "</i> <b>" + vol + "</b>, " + safe(r[4].text()) + "." + (game.empty() ? "" : "<small>In the game: " + safe(game) + "</small>") + "</div></li>"; }
    papers.topics.push_back(topic[0].text()); box.add(el("ol", "rp-refs", s));
  }
  need("rp-count").say(str("[%d]", n)); string s; auto row = [&](const string& t) { s += "<li><div>" + t + "</div></li>"; }; Node& list = need("rc-list"); auto turn = [&](const char* topic) { people.topics.push_back(topic); list.add(el("ul", "rp-refs", s)); s.clear(); };
  for (auto& c : W["credits"]) row("<small>" + safe(c[0].text()) + "</small>" + (c.size() > 3 ? safe(c[1].text()) + ", " + link(c[3].text(), c[2].text()) : c.size() > 2 && c[2].isText() ? link(c[1].text(), c[2].text()) : safe(c[1].text()))); turn("The game");
  const Json& sounds = W["soundCredits"]; constexpr size_t EACH = 7; for (size_t i = 0; i < sounds.size(); i += EACH) { row("Recorded by these people. Each one was trimmed, cleaned and matched in loudness for the game."); for (size_t k = i; k < sounds.size() && k < i + EACH; k++) { auto& q = sounds[k]; string edit = q[3].text(); row(link(q[0].text(), q[2].text()) + " by " + safe(q[1].text()) + ", " + link(q[4].text(), q[5].text()) + (edit.empty() ? "" : ", " + safe(edit))); } turn("Sounds, from Freesound"); }
  const Json past = files::json("text/history.json"); Node& hist = need("rp-hist"); for (size_t i = 0; i < past.size(); i++) { auto& v = past[i]; hist.add(el("div", i ? "v" : "v on", str("<button aria-expanded=\"%s\"><b>[", i ? "false" : "true") + safe(v[0].text()) + "]</b><span>" + safe(v[1].text()) + "</span></button><p>" + safe(v[2].text()) + "</p>")); }
  need("rh-now").say("[v" + VERSION + "]"); for (Node* b : hist.all("button")) b->on([b] { for (auto& v : need("rp-hist").kids) if (!v->isText()) { bool on = v.get() == b->parent; v->cls("on", on); if (Node* q = v->find("button")) q->set("aria-expanded", on ? "true" : "false"); } fit(); });
  for (Node* a : need("scr-refs").all("a")) a->on([url = a->get("data-url")] { phone::visit(url); });
}
static void show(const string& k) { tab = k; need("scr-refs").find(".rp")->set("data-tab", k); for (const char* t : {"refs", "hist", "cred"}) need(string("rt-") + t).set("aria-selected", t == k ? "true" : "false"); page::touch(); fit(); }
void open(const string& from) { static bool built = false; if (!built) { built = true; build(); } screens::show("scr-refs", from); go(papers, 0); go(people, 0); show("refs"); page::focus(&need("b-refs-back")); }
bool turn(int d) { if (!up("scr-refs")) return false; go(tab == "cred" ? people : papers, (tab == "cred" ? people : papers).at + d); return true; }
void start() {
  need("scr-refs").key = [](const string& k) { return k == "Left" ? turn(-1) : k == "Right" ? turn(1) : false; };
  click("b-refs", [] { open("scr-title"); }); click("b-refs-back", [] { hide("scr-refs"); }); for (const char* t : {"refs", "hist", "cred"}) click(string("rt-") + t, [t] { show(t); });
  for (List* L : {&papers, &people}) { click(L->id + "-prev", [L] { go(*L, L->at - 1); }); click(L->id + "-next", [L] { go(*L, L->at + 1); }); }
}
}
