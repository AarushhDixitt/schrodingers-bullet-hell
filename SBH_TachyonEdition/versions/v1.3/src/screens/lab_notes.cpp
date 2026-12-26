// The lab notes, a book of two volumes. Observations: a double page for every enemy, boss, law, event and black hole.
// Records: results, tallies, the family tree of the cats, the log of the last runs, and the publications.
// Everything is written by hand: see handwrite() in screens.cpp.
#include "game/boss.h"
#include "game/laws.h"
#include "game/weather.h"
#include "meta/daily.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/notes.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "screens/screens.h"

namespace screens::lab_notes {
static const vector<string> KINDS = {"enemy:", "boss:", "law:", "event:", "hole:"};
struct Section { string id, volume, name, number, colour, hint; vector<string> subjects; }; static vector<Section> sections; static Json book; // book: the parts of data/text/notes.json that the pages themselves need
static string now_ = "matter"; static std::unordered_map<string, string> lastIn, page_; static void refresh();       // the open section; the last one of each volume; the open subject of each section
static const Json& S() { return save::d; }
static const Section& section(const string& id) { for (auto& s : sections) if (s.id == id) return s; return sections[0]; }
static int stateOf(const string& id) { const Json& r = notes::seen(id); return !r["s"].yes() ? 0 : r["c"].yes() ? 3 : notes::hasHypothesis(id) ? 2 : 1; } // unknown, seen, a hypothesis, concluded
static string capital(string s) { if (!s.empty()) s[0] = char(std::toupper(u8(s[0]))); return s; }
static string p(const char* cls, const string& text) { return string("<p class=\"") + cls + "\">" + safe(text) + "</p>"; }
static string h5(const string& text) { return "<h5>" + safe(text) + "</h5>"; }
static Made pictureOf(const string& id, int size) { // the thing itself, moving; a sign for laws and weather
  size_t c = id.find(':'); string kind = id.substr(0, c), key = id.substr(c + 1); if (kind == "law" || kind == "event") { string g = kind == "law" ? laws::find(key) ? laws::find(key)->glyph : "" : weather::glyphOf(key); return el("span", "gl", safe(g.empty() ? "·" : g)); }
  Made n = el("canvas"); n->look(str("width:%dpx;height:%dpx", size, size)); n->paint = sketch::of(id); n->alive = true; return n;
}

// ---- Observations ----
static string missing(const string& id, const Json& D) { // what it still takes
  int need = D["need"].whole(), have = std::min(need, notes::seen(id)["n"].whole()); string kind = D["kind"].text(), so = str(" (%d so far).", have), n = std::to_string(need), s = "Conclusion pending: ";
  if (kind == "boss") return s + "defeat it in a run."; if (kind == "law") return s + "survive " + n + " waves with this law suspended" + so; if (kind == "event") return s + "live through it " + n + " times" + so;
  if (id == "hole:primordial") return s + "watch " + n + " evaporate" + so; if (id == "hole:merger") return s + "witness " + n + " mergers" + so; if (id == "hole:supermassive") return s + "see one form."; return s + (kind == "hole" ? "encounter " : "defeat ") + n + so;
}
// How a picture is taped to its page: how far it is tilted, then the strips: the middle of each in % of the picture, its length, its angle, the kind of tape
struct Strip { double x, y, length, angle; const char* kind = ""; }; struct Taped { double tilt; vector<Strip> strips; };
static const vector<Taped> TAPES = {
  {1.6, {{50, -1, 42, -4}}},                                                         // one on top
  {-1.4, {{8, 8, 28, -45, "clear"}, {92, 8, 28, 45, "clear"}}},                      // both upper corners
  {2.4, {{34, 0, 26, -9}}},                                                          // a short one, off to the left
  {-1, {{0, 46, 34, 88}, {100, 54, 30, 93}}},                                        // both sides
  {-2.6, {{60, -1, 48, 5, "stripes"}}},                                              // striped, off to the right
  {0.8, {{46, -1, 40, -13}, {55, 0, 38, 9}}},                                        // two pieces crossed
  {-1.2, {{50, 0, 86, -1.5, "clear"}}},                                              // all the way across
  {2, {{8, 8, 28, -46}, {92, 92, 28, -43}}},                                         // two opposite corners
  {1.4, {{50, 5, 25, 86, "clear"}}},                                                 // upright, over the edge
  {-1.8, {{0, 38, 30, 86, "stripes"}, {92, 8, 26, 46, "stripes"}}},                  // one side and one corner
  {0.6, {{7, 7, 20, -45}, {93, 7, 20, 45}, {7, 93, 20, 45}, {93, 93, 20, -45}}}};    // all four corners
static void tape(Node& figure, Made picture, int number, int section) { // a page always looks the same, and the ones next to it look different
  const Taped& t = TAPES[size_t(number - 1 + 3 * section) % TAPES.size()]; figure.look("--tilt", str("%.1fdeg", t.tilt)); Made shot = el("div", "shot"); shot->add(std::move(picture));
  for (auto& s : t.strips) { Made strip = el("i", string("tape ") + s.kind); strip->look("left", str("%.0f%%", s.x)).look("top", str("%.0f%%", s.y)).look("--len", str("%.0fpx", s.length)).look("--a", str("%.1fdeg", s.angle)); shot->add(std::move(strip)); }
  shot->parent = &figure; figure.kids.insert(figure.kids.begin(), std::move(shot));
}
static void subjectPages(Node& spread, const string& id, int number, const Section& sec) {
  const Json &D = notes::subject(id), &r = notes::seen(id); int st = stateOf(id); string kind = D["kind"].text(), key = D["key"].text();
  if (!st) { spread.add(el("article", "npage one", "<div class=\"unknown\"><div class=\"q\">?</div>" + p("pending", "Not yet observed.") + p("nbintro", sec.hint) + "</div>")); return; }
  string what = kind == "enemy" ? sec.id == "elites" ? "Elite" : "Matter" : kind == "boss" ? "Boss" : kind == "law" ? "Suspended law" : kind == "event" ? "Space weather" : "Black hole", eq = kind == "law" && laws::find(key) ? laws::find(key)->equation : kind == "boss" ? bosses::facts(key).sub : "", at = r["at"].text();
  string left = "<div class=\"phead\"><div>" + p("pkind", what + str(" · No. %d", number)) + "<h3 class=\"ptitle\">" + safe(notes::titleOf(id)) + "</h3>" + (eq.empty() ? "" : p("eqn", eq)) + p("seen", "first seen " + when(r["s"].num()) + (at.empty() ? "" : " · " + at)) + str("</div><figure><figcaption>fig. %d</figcaption></figure></div>", number);
  left += h5("First sighting") + p("hand", D["first"].text()) + h5(str("Observations · %d of %d", notes::seenCount(id), notes::total(id))) + "<ul class=\"obs hand\">"; const Json& all = D["obs"];
  for (auto& k : all.keys()) { string from = all[k]["diff"].text(); if (r["o"][k].yes()) left += (from.empty() ? "<li>" : "<li class=\"hard\">") + safe(all[k]["t"].text()) + "</li>"; else left += "<li class=\"blank\">not yet observed" + safe(from == "opt" ? " (only on easier difficulties, in a very long fight)" : from.empty() ? "" : " (" + config::difficulties[size_t(std::max(0, config::rank(from)))].name + " or harder, or a very long fight)") + "</li>"; }
  Made lp = el("article", "npage lp", left + "</ul>"); tape(*lp->find("figure"), pictureOf(id, 92), number, int(&sec - &sections[0])); spread.add(std::move(lp));
  bool wrong = st == 3 && D["wrong"].yes(); string right = h5("Hypothesis") + (st < 2 ? p("pending", "Not enough data yet. Keep observing.") : p(wrong ? "hand struck" : "hand", D["hyp"].text()) + (wrong ? p("scrawl", "Rejected: " + D["wrong"].text()) : ""));
  if (st < 3) right += h5("Conclusion") + p("pending", missing(id, D)); else { // how close the game's rule is to the real physics in the footnote
    string how = std::as_const(book)["footKind"][id].text("simple"); const Json& tag = std::as_const(book)["footTag"][how]; right += "<h5>Conclusion<span class=\"cstamp\">CONFIRMED</span></h5>" + p("concl", D["concl"].text()) + "<p class=\"foot\"><sup>1</sup><b>Further reading. </b><span class=\"ftag " + how + "\">" + safe(tag[0].text()) + "</span> " + safe(D["foot"].text()) + "</p>" + p("ftagkey", tag[1].text());
  } spread.add(el("article", "npage rp", right));
}
static void subjects(Node& pane, const Section& s) { // an open book: two pages, and a tab for every subject at the right edge
  string& id = page_[s.id]; auto& all = s.subjects; if (std::find(all.begin(), all.end(), id) == all.end()) { id = all[0]; for (auto& k : all) if (stateOf(k)) { id = k; break; } } int at = int(std::find(all.begin(), all.end(), id) - all.begin()), n = int(all.size());
  bench::remark(pane); pane.add(el("p", "nbintro", safe(s.hint))); Made spread = el("div", "spread"), tabs = el("div", "stabs"); subjectPages(*spread, id, at + 1, s); auto go = [&s, at, n](int d) { if (at + d < 0 || at + d >= n) return; page_[s.id] = s.subjects[size_t(at + d)]; refresh(); };
  for (auto& k : all) {
    int st = stateOf(k); Made b = el("button", st ? "stab" : "stab unk"); b->look("--tc", "var(" + s.colour + ")"); b->set("aria-current", k == id ? "true" : "false").set("title", st ? notes::titleOf(k) : "Not yet observed"); b->add(st ? pictureOf(k, 22) : el("span", "gl", "?")); b->add(el("span", "nm", safe(st ? notes::titleOf(k) : "Unknown"))); static constexpr const char *MARK[] = {"", "·", "◐", "★"}, *CLS[] = {"st", "st", "st h", "st c"}; b->add(el("span", CLS[st], MARK[st]));
    b->on([&s, k] { page_[s.id] = k; refresh(); }); tabs->add(std::move(b));
  }
  spread->add(std::move(tabs)); pane.add(std::move(spread)); Made nav = el("div", "pnav", str("<button>‹ previous</button><span>pp. %d–%d of %d</span><button>next ›</button>", 2 * at + 1, 2 * at + 2, 2 * n)); auto b = nav->all("button"); b[0]->on([go] { go(-1); }); b[1]->on([go] { go(1); }); if (!at) b[0]->set("disabled"); if (at == n - 1) b[1]->set("disabled"); pane.add(std::move(nav));
}

// ---- Records: blocks of tables, dealt onto the two pages so that both are about as full ----
struct Cell { string text, cls, extra; Cell(string t, string c = "", string e = "") : text(std::move(t)), cls(std::move(c)), extra(std::move(e)) {} Cell(const char* t) : text(t) {} };
struct Column { const char* head; bool number = false; }; struct Block { string title, body; int size = 1; };
static string table(std::initializer_list<Column> columns, const vector<vector<Cell>>& rows, bool top = false, const char* cls = "ntable") {
  vector<Column> C = columns; string t = string("<table class=\"") + cls + "\"><thead><tr>"; for (auto& c : C) t += string(c.number ? "<th class=\"n\">" : "<th>") + c.head + "</th>"; t += "</tr></thead><tbody>";
  for (size_t i = 0; i < rows.size(); i++) { t += top && !i ? "<tr class=\"top\">" : "<tr>"; for (size_t k = 0; k < rows[i].size(); k++) { auto& c = rows[i][k]; t += "<td class=\"" + string(C[k].number ? "n " : "") + c.cls + "\">" + (c.extra.empty() ? safe(c.text) : "<span>" + safe(c.text) + c.extra + "</span>") + "</td>"; } t += "</tr>"; } return t + "</tbody></table>";
}
static void deal(Node& pane, const Section& s, const vector<Block>& blocks, const string& note = "") {
  bench::remark(pane); if (!s.hint.empty()) pane.add(el("p", "nbintro", safe(s.hint))); int all = 0, left = 0; for (auto& b : blocks) all += b.size; string l, r; for (auto& b : blocks) { bool first = left * 2 < all; if (first) left += b.size; (first ? l : r) += (b.title.empty() ? "" : h5(b.title)) + b.body; } if (!note.empty()) r += p("rec-note", note);
  Made spread = el("div", "spread"); spread->add(el("article", r.empty() ? "npage one" : "npage lp", l)); if (!r.empty()) spread->add(el("article", "npage rp", r)); pane.add(std::move(spread));
}
static string longTime(double t) { int n = int(std::lround(t)), h = n / 3600, m = n / 60 % 60; return h ? str("%d h %d min", h, m) : m ? str("%d min %02d s", m, n % 60) : str("%d s", n); }
static string modeName(const string& v) { return v == "programme" ? "Research programme" : v == "endless" ? "Endless" : v == "rush" ? "Boss rush" : v == "daily" ? "Daily" : v == "campaign" ? "Campaign" : v; }
static vector<std::pair<string, double>> most(const char* what) { const Json& T = S()["tally"][what]; vector<std::pair<string, double>> v; for (auto& k : T.keys()) v.push_back({k, T[k].num()}); std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.second > b.second; }); return v; }

static void results(Node& pane, const Section& s) {
  vector<Block> all; for (string v : {"campaign", "programme", "endless", "rush"}) {
    vector<vector<Cell>> rows; bool any = v == "campaign"; for (auto& D : config::difficulties) { const Json& r = S()["rec"][v + ":" + D.id]; int runs = r["runs"].whole(); any |= runs > 0; if (!runs) rows.push_back({Cell(D.name, "dim"), "—", "—", "0", "—", "—"}); else rows.push_back({D.name, fmtInt(r["score"].num()), std::to_string(r["wave"].whole()), std::to_string(runs), v == "endless" ? "—" : std::to_string(r["clears"].whole()), r["fastest"].num() > 0 ? fmtTime(r["fastest"].num()) : "—"}); }
    if (any) all.push_back({modeName(v), table({{"Difficulty"}, {"Best", true}, {v == "programme" ? "Rooms" : "Wave", true}, {"Runs", true}, {"Done", true}, {"Fastest", true}}, rows), int(rows.size()) + 1});
  }
  const Json& daily = S()["daily"]; vector<string> days = daily.keys(); std::sort(days.rbegin(), days.rend()); if (days.size() > 14) days.resize(14); if (!days.empty()) { vector<vector<Cell>> rows; for (auto& d : days) { const Json& r = daily[d]; rows.push_back({daily::label(d), fmtInt(r["first"]["s"].num()), std::to_string(r["first"]["w"].whole()), fmtInt(r["best"]["s"].num()), std::to_string(r["tries"].whole())}); } all.push_back({"Daily experiments", table({{"Day"}, {"First try", true}, {"Wave", true}, {"Best", true}, {"Tries", true}}, rows), int(rows.size()) + 1}); }
  vector<vector<Cell>> beaten, far; for (auto& b : bosses::ids()) { int n = S()["beaten"][b].whole(); beaten.push_back({bosses::nameOf(b), n ? str("×%d", n) : string("—")}); } for (auto& D : config::difficulties) far.push_back({D.name, S()["cleared"][D.id].yes() ? "box opened" : string("exp. ") + roman(progress::reached(D.id))});
  all.push_back({"Bosses defeated", table({{"Boss"}, {"Times", true}}, beaten), int(beaten.size()) + 1}); all.push_back({"Furthest experiment", table({{"Difficulty"}, {"Reached", true}}, far), int(far.size()) + 1}); deal(pane, s, all);
}
static void tallies(Node& pane, const Section& s) {
  vector<Block> all; auto list = [&](const char* title, const char* what, Column a, Column b, const char* nothing, std::function<string(const string&)> name, bool top, bool bars = false) {
    auto v = most(what); if (v.empty()) { if (nothing) all.push_back({title, p("pending", nothing), 2}); return; } vector<vector<Cell>> rows; auto& E = enemies::elites(); for (auto& [k, n] : v) rows.push_back({name(k), Cell(fmtInt(n), "", bars ? str("<span class=\"bar\" style=\"width:%dpx;--tc:%s\"></span>", std::max(3, int(std::lround(70 * n / v[0].second))), std::find(E.begin(), E.end(), k) != E.end() ? "var(--psi-1)" : "var(--psi-0)") : "")}); all.push_back({title, table({a, b}, rows, top), std::max(2, int(rows.size()) + 1)}); };
  list("Destroyed, by kind", "kill", {"Subject"}, {"Destroyed", true}, "Nothing destroyed in a counted run yet.", [](const string& k) { auto* e = enemies::kind(k); return e ? e->name : capital(k); }, true, true); list("What got you", "death", {"Cause"}, {"Lives", true}, "No lives lost yet.", [](const string& k) { return capital(causeText(k)); }, true);
  list("Laws outlasted (waves)", "law", {"Suspended law"}, {"Waves", true}, "Clear a wave with a law suspended.", [](const string& k) { auto* l = laws::find(k); return l ? l->name : k; }, false); list("Space weather lived through", "event", {"Event"}, {"Times", true}, "None yet (Graduate and up).", [](const string& k) { return weather::nameOf(k); }, false);
  list("Interpretations held", "school", {"Interpretation"}, {"Runs", true}, nullptr, [](const string& k) { auto* q = run::schoolOf(k); return q ? q->name : k; }, false); deal(pane, s, all);
}
static void lifetime(Node& pane, const Section& s) {
  const Json &L = S()["life"], &cats = S()["cats"]; auto n = [&](const char* k) { return fmtInt(L[k].num()); }; auto t = [&](const char* k) { return longTime(L[k].num()); }; int alive = 0; for (auto& c : cats) alive += c["alive"].yes(); double met = L["measurements"].num(), lived = L["survived"].num(); vector<Block> all; auto add = [&](const char* title, vector<vector<Cell>> rows) { int k = int(rows.size()); all.push_back({title, table({{""}, {"", true}}, rows), k}); };
  add("Runs and time", {{"Runs", n("runs")}, {"Time in the box", t("time")}, {"Longest run", L["longest"].num() > 0 ? t("longest") : "—"}, {"Furthest wave", n("bestWave")}, {"Total score", n("score")}, {"Best score", n("bestScore")}, {"Waves cleared", n("wavesCleared")}});
  add("The cat", {{"Splits", n("splits")}, {"Folds", n("folds")}, {"Perfect folds", n("perfect")}, {"Dashes and sprints", n("dashes")}, {"Time spent sprinting", t("sprintT")}, {"Most cats at once", n("maxCats")}, {"Decoherence events", n("decohered")}});
  add("Measurement", {{"Measurements", n("measurements")}, {"Survived", n("survived")}, {"Survival rate", met > 0 ? str("%.0f%%", 100 * lived / met) : "—"}, {"Least likely timeline", L["bestOdds"].num() < 0 ? fmtOdds(L["bestOdds"].num()) : "—"}, {"Observed by physicists", n("observed")}});
  add("Fighting", {{"Particles destroyed", n("kills")}, {"Elites defeated", n("eliteKills")}, {"Bosses defeated", n("bossKills")}, {"Grazes", n("grazes")}, {"Power-ups collected", n("pickups")}, {"Best multiplier", str("×%.2f", L["bestMult"].num(1))}, {"Lives lost", n("deaths")}});
  add("Discovery", {{"Discoveries taken", n("perks")}, {"Outcomes rerolled", n("rerolls")}, {"Waves under suspended laws", n("lawWaves")}, {"Space weather events", n("events")}, {"Black hole mergers", n("mergers")}, {"Subjects concluded", std::to_string(notes::count(KINDS).done)}, {"Papers published", std::to_string(papers::count())}, {"Citations earned", n("citesEarned")}, {"Medals earned", n("medalsEarned")}});
  add("Cats", {{"Named cats lost", n("catsLost")}, {"Veterans alive", std::to_string(alive)}, {"In the memorial", std::to_string(int(cats.size()) - alive)}}); deal(pane, s, all, L["runs"].num() > 0 ? "" : "Nothing here yet: finished runs are added up as they end.");
}
static void logbook(Node& pane, const Section& s) {
  const Json& H = S()["hist"]; if (!H.size()) { deal(pane, s, {{"", p("pending", "No finished runs yet. They are written here when a run ends."), 1}}); return; } vector<vector<Cell>> rows;
  for (auto& h : H) { string o = h["o"].text(); rows.push_back({when(h["d"].num()), modeName(h["v"].text()), config::difficulties[size_t(std::max(0, config::rank(h["df"].text())))].name, fmtInt(h["s"].num()), std::to_string(h["w"].whole()), fmtTime(h["t"].num()), Cell(o == "win" ? "opened the box" : o == "quit" ? "quit" : causeText(o), "h wrap")}); }
  deal(pane, s, {{"", table({{"When"}, {"Mode"}, {"Difficulty"}, {"Score", true}, {"Wave", true}, {"Time", true}, {"Outcome"}}, rows, false, "ntable logbook"), int(rows.size())}});
}
static void publications(Node& pane) {
  bench::remark(pane); pane.add(el("p", "nbintro", str("%d of %d published.", papers::count(), int(papers::all().size())))); Made spread = el("div", "spread"), sheet = el("article", "npage one"), list = el("div", "pubs");
  for (auto& a : papers::all()) { double got = S()["ach"][a.id].num(); int m = medals::worth("ach:" + a.id); Made c = el("div", papers::has(a.id) ? "pub" : "pub locked", "<h4>" + safe(a.name) + "</h4><p>" + safe(a.desc) + "</p><small></small>"); Node& small = *c->find("small"); small.say((papers::has(a.id) ? "Published " + when(got) + " · " : "") + "+" + fmtInt(a.cites) + " citations" + (m ? ", " + plural(m, "medal") : "")); withIcon(small, "cite"); list->add(std::move(c)); }
  sheet->add(std::move(list)); spread->add(std::move(sheet)); pane.add(std::move(spread)); pane.add(el("div", "pnav"));
}

// ---- the family tree of the cats ----
static string escape(const Json& c) { double b = c["best"].num(); int w = c["bestW"].whole(); if (b <= 0) return ""; return (b >= 0.999 ? string("survived a certain death") : str("%.0f%% chance of dying", b * 100) + (b >= 0.5 ? str(" (1 in %.0f to live)", 1 / (1 - b)) : "")) + (w ? str(", wave %d", w) : ""); }
static string fate(const Json& c) { const Json& d = c["died"]; string k = d["cause"].text(); int w = d["wave"].whole(); return (k.empty() ? "measured" : causeText(k)) + (w ? str(", wave %d", w) : ""); }
static string card(const Json& c) {
  int meas = c["meas"].whole(), coin = c["coin"].whole(), runs = c["runs"].whole(); string title = meas >= 100 ? "the Unkillable" : coin >= 5 ? "the Improbable" : meas >= 50 ? "Survivor of 50 Measurements" : meas >= 25 ? "Survivor of 25 Measurements" : runs >= 5 ? "the Veteran" : "veteran", s; auto add = [&](const string& k, const string& v) { if (!v.empty()) s += "<dt>" + safe(k) + "</dt><dd>" + safe(v) + "</dd>"; };
  auto& T = lineage::traitOf(c["name"].text()); add(T.name, T.desc); add("Runs", std::to_string(runs)); add("Measurements", std::to_string(meas)); add("Coin flips won", coin ? std::to_string(coin) : ""); add("Greatest escape", escape(c)); if (c["first"].yes()) add("First seen", when(c["first"].num())); if (c["last"].yes()) add("Last seen", when(c["last"].num())); return "<div class=\"vcard\"><b class=\"vname\">" + safe(c["name"].text()) + "</b><span class=\"vtitle\">" + title + "</span><dl>" + s + "</dl></div>";
}
static void family(Node& pane) {
  vector<const Json*> alive, dead; std::map<string, vector<const Json*>> lines; for (auto& c : S()["cats"]) { (c["alive"].yes() ? alive : dead).push_back(&c); lines[lineage::core(c["name"].text())].push_back(&c); }
  std::stable_sort(alive.begin(), alive.end(), [](auto* a, auto* b) { return (*a)["meas"].num() > (*b)["meas"].num(); }); std::stable_sort(dead.begin(), dead.end(), [](auto* a, auto* b) { return (*a)["died"]["at"].num() > (*b)["died"]["at"].num(); });
  bench::remark(pane); pane.add(el("p", "nbintro", "Named cats that survive three measurements in a run join the lineage. Veterans come back in later runs, up to three at a time, and wear a small gold halo. Each is good at one thing, and helps you with it until it is collapsed (not in the daily experiment). When a veteran is finally collapsed, its name passes to a successor: Mittens II, Mittens III…"));
  string l = h5(str("Living veterans · %d", int(alive.size()))), r = h5(str("Memorial · %d", int(dead.size()))); if (alive.empty()) l += p("pending", "None yet. Keep your cats alive through a few measurements."); else { l += "<div class=\"vcards\">"; for (auto* c : alive) l += card(*c); l += "</div>"; } if (dead.empty()) r += p("pending", "Nobody yet.");
  for (size_t i = 0; i < dead.size() && i < 12; i++) { const Json& c = *dead[i]; string e = escape(c); r += "<p class=\"hand dead\">" + safe(c["name"].text()) + "<span class=\"lmeta\">" + safe(plural(c["runs"].whole(), "run") + str(", %d measurements · ", c["meas"].whole()) + fate(c) + (e.empty() ? "" : " · greatest escape: " + e)) + "</span></p>"; } if (dead.size() > 12) r += p("pending", str("…and %d more.", int(dead.size()) - 12));
  r += h5("Family trees"); vector<std::pair<string, vector<const Json*>>> trees; for (auto& t : lines) if (t.second.size() > 1) trees.push_back(t); std::stable_sort(trees.begin(), trees.end(), [](auto& a, auto& b) { return a.second.size() > b.second.size(); }); if (trees.empty()) r += p("pending", "A tree grows when a veteran dies and a successor takes its name.");
  for (auto& [name, cats] : trees) { std::map<int, string> rows; for (auto* c : cats) { bool lives = (*c)["alive"].yes(); rows[(*c)["gen"].whole(1)] += "<span class=\"fnode" + string(lives ? " alive" : "") + "\">" + safe((*c)["name"].text()) + (lives ? "" : " †") + "</span>"; } r += "<div class=\"ftree\"><span class=\"froot\">" + safe(name) + "</span>"; for (auto& [g, t] : rows) r += string("<div class=\"fgen\"><span class=\"fg\">") + roman(g) + "</span>" + t + "</div>"; r += "</div>"; }
  pane.add(el("div", "spread", "<article class=\"npage lp lineage\">" + l + "</article><article class=\"npage rp lineage\">" + r + "</article>")); pane.add(el("div", "pnav"));
}

// ---- the book ----
static void fitTitle() { // a long name gets smaller until its longest word fits beside the picture
  Node *t = need("nb-pane").find(".ptitle"), *head = t ? t->closest(".phead") : nullptr, *fig = head ? head->find("figure") : nullptr; if (!fig) return; t->look("font-size", ""); page::layoutNow();
  double widest = 1, room = head->w - fig->w - 14; for (Node* w : t->all(".w")) widest = std::max(widest, w->w); if (widest > room && t->style) { t->look("font-size", str("%.1fpx", std::max(16.0, std::floor(t->style->size * room / widest * 2) / 2))); page::layoutNow(); }
}
static void fitPages() { // no scroll bars on a big screen: the hand gets smaller until both pages fit, the same on both
  fitTitle(); auto pages = need("nb-pane").all(".spread > .npage"); Node* tabs = need("nb-pane").find(".stabs"); auto set = [&](double k) { for (Node* n : pages) { n->look("--k", str("%.2f", k)); n->look("--lh", str("%.0fpx", 28 * k)); } page::layoutNow(); }; set(1);
  auto wide = [&] { for (Node* n : pages) for (Node* t : n->all("table")) if (t->w > n->w - n->padL - n->padR + 1) return true; return false; }; for (double k = 0.98; k >= 0.8 && wide(); k -= 0.02) set(k); // a table wider than its page
  if (page::view.w <= 900 || pages.empty()) return;
  double low = page::view.h < 520 || settings.textSize > 1 ? 0.88 : 0.58; auto over = [&] { for (Node* n : pages) if (n->insideH > n->h + 1) return true; return false; }; if (over()) { int a = 1, b = int((1 - low) / 0.02 + 0.5); while (a < b) { int m = (a + b) / 2; set(1 - 0.02 * m); if (over()) a = m + 1; else b = m; } set(1 - 0.02 * a); } // a page that would get too small to read scrolls instead
  if (tabs) for (const char* c : {"tight", "tighter", "icons"}) { if (tabs->insideH <= tabs->h + 1) break; tabs->cls(c); page::layoutNow(); fitTitle(); }
}
static void refresh() {
  const Section& s = section(now_); auto c = notes::count(KINDS); need("nb-sub").say(str("%d of %d subjects observed · %d concluded · %s runs · %d of %d papers", c.seen, c.all, c.done, fmtInt(S()["life"]["runs"].num()).c_str(), papers::count(), int(papers::all().size())));
  Node& vols = need("nb-vols").clear(); for (auto& v : std::as_const(book)["volumes"]) { string id = v["id"].text(); Made b = el("button", "vol", "<span class=\"tno\">" + v["no"].text() + "</span>" + safe(v["name"].text())); b->set("role", "tab").set("aria-selected", id == s.volume ? "true" : "false").look("--tc", "var(" + v["col"].text() + ")"); if (id == s.volume) if (Node* n = need("nb-cover").closest(".nb")) n->look("--vc", "var(" + v["col"].text() + ")");
    b->on([id] { auto& last = section(now_); if (id == last.volume) return; lastIn[last.volume] = now_; if (!lastIn[id].empty()) now_ = lastIn[id]; else for (auto& q : sections) if (q.volume == id) { now_ = q.id; break; } refresh(); }); vols.add(std::move(b)); }
  Node& tabs = need("nb-tabs").clear(); for (auto& q : sections) if (q.volume == s.volume) { int seen = 0; for (auto& k : q.subjects) seen += stateOf(k) > 0; Made b = el("button", "tab", "<span class=\"tno\">" + q.number + "</span>" + safe(q.name) + (q.subjects.empty() ? "" : str("<span class=\"tc\">%d/%d</span>", seen, int(q.subjects.size())))); b->set("role", "tab").set("aria-selected", q.id == s.id ? "true" : "false").look("--tc", "var(" + q.colour + ")"); b->on([id = q.id] { now_ = id; refresh(); }); tabs.add(std::move(b)); }
  Node& pane = need("nb-pane").clear(); pane.scrollY = 0; if (!s.subjects.empty()) subjects(pane, s); else if (s.id == "results") results(pane, s); else if (s.id == "tallies") tallies(pane, s); else if (s.id == "life") lifetime(pane, s); else if (s.id == "lineage") family(pane); else if (s.id == "runs") logbook(pane, s); else publications(pane);
  handwrite(pane.all(".npage .ptitle,.npage h5"), true); handwrite(pane.all(".npage p.hand,.npage .obs li:not(.blank),.npage .concl,.npage p.pending,.npage .scrawl,.npage .seen,.npage .pkind,.npage .ntable th,.npage .ntable td,.npage .rec-note")); fitPages(); for (Node* t : {pane.find(".stab[aria-current=\"true\"]"), tabs.find(".tab[aria-selected=\"true\"]")}) if (t) page::scrollTo(*t); page::focus(nullptr);
}
void turned() { if (up("scr-notebook")) { if (Node* t = need("nb-pane").find(".stabs")) for (const char* c : {"tight", "tighter", "icons"}) t->cls(c, false); fitPages(); } }
void open(const string& from, const string& where, const string& subject) { if (!where.empty()) now_ = where; if (!subject.empty()) page_[now_] = subject; show("scr-notebook", from); refresh(); page::focus(&need("b-nb-back")); }
void start() {
  Json all = files::json("text/notes.json"); for (const char* k : {"volumes", "footTag", "footKind"}) book[k] = std::as_const(all)[k]; const Json& A = all;
  for (auto& s : A["sections"]) {
    Section q{s["id"].text(), s["vol"].text(), s["name"].text(), s["no"].text(), s["col"].text(), s["hint"].text(), {}}; if (q.id == "matter") for (auto& k : A["matter"]) q.subjects.push_back("enemy:" + k.text()); if (q.id == "elites") for (auto& k : enemies::elites()) q.subjects.push_back("enemy:" + k); if (q.id == "bosses") for (auto& k : bosses::ids()) q.subjects.push_back("boss:" + k);
    if (q.id == "laws") { const Json L = files::json("laws.json"); for (auto& k : L["order"]) q.subjects.push_back("law:" + k.text()); } if (q.id == "weather") for (auto& k : weather::ids()) q.subjects.push_back("event:" + k); if (q.id == "holes") for (const char* k : {"primordial", "stellar", "intermediate", "supermassive", "merger"}) q.subjects.push_back(string("hole:") + k); sections.push_back(std::move(q));
  }
  click("b-notebook", [] { open("scr-title"); }); click("p-notes", [] { open("scr-pause"); }); click("b-map-notes", [] { open("scr-map"); }); click("b-nb-back", [] { hide("scr-notebook"); });
}
}
