#include "game/programme.h"
#include "core/text.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "meta/mods.h"
#include "space/bullets.h"
#include "space/holes.h"
#include "game/weather.h"
#include "sound/sound.h"

namespace programme {
vector<vector<Room>> map; Sheet sheet; int cycle = 1, layer = 0, fund = 0, rooms = 0, atLayer = 0, atRoom = 0; string boss, room;
static vector<string> beaten; static bool harder = false, race = false, published = false; static double fridge = 0, boost = 0; // race: the next fight has an elite, and a discovery after it. fridge, boost: bought for the next fight

const vector<Kind>& kinds() {
  static const vector<Kind> K = {
    {"exp", "Experiment", "Experiment", "flask", "A fight with a law of physics suspended.", 40}, {"risk", "Risky", "Risky experiment", "risk", "Two laws, an elite, and twice the funding.", 90},
    {"anom", "Anomaly", "Anomaly", "anomaly", "Several laws at once, or space weather all the way through.", 70}, {"shop", "Grants", "Grant office", "seal", "Spend funding on discoveries, lives and supplies.", 0},
    {"review", "Review", "Peer review", "review", "A choice with a cost. Reviewer 2 is waiting.", 0}, {"conf", "Conference", "Conference", "conf", "Rest, change your interpretation, or improve a discovery.", 0}, {"boss", "Boss", "Boss", "rush", "The end of this grant cycle.", 150}};
  return K;
}
const Kind& kind(const string& id) { for (auto& k : kinds()) if (id == k.id) return k; return kinds()[0]; }
static bool nobody() { return events::listeners<Ask>().empty(); }   // a test plays: there are no pages
static int earn(double n) { int k = int(std::round(n)); fund += k; return k; }
static void spend(int n) { fund = std::max(0, fund - n); }
static bool tenure() { return cycle > CYCLES; }

// ----- the map -----
static void pickBoss() { vector<string> pool; for (auto& b : bosses::ids()) if (std::find(beaten.begin(), beaten.end(), b) == beaten.end()) pool.push_back(b); boss = looks().pick(pool.empty() ? bosses::ids() : pool); }
static void newMap() {
  map.clear(); layer = atLayer = atRoom = 0; struct Odds { const char* kind; double w; };
  for (int l = 1; l <= LAYERS; l++) {
    vector<Room> row; int n = l == 1 ? 2 : rndi(2, 3); vector<Odds> odds = {{"exp", 4.5}, {"risk", l >= 3 ? 1.8 : 0.6}, {"anom", l >= 2 ? 1.2 : 0}, {"shop", l >= 3 ? 1 : 0.3}, {"review", 0.8}, {"conf", l >= 4 ? 0.6 : 0}};
    for (int i = 0; i < n; i++) row.push_back({l, i, l == 1 ? "exp" : l == LAYERS && i == 0 ? "conf" : weightedPick(odds, [](const Odds& o) { return o.w; }).kind, {}, false}); map.push_back(row);
  }
  bool office = false; for (int l = 2; l < 5; l++) for (auto& r : map[size_t(l)]) office |= r.kind == "shop"; if (!office) map[size_t(rndi(2, 4))][0].kind = "shop"; // somewhere in the middle money can be spent
  for (size_t l = 0; l + 1 < map.size(); l++) { // every room leads to the nearest one or two of the next layer, and every room can be reached
    auto &A = map[l], &B = map[l + 1]; int nb = int(B.size()); auto at = [](int i, size_t n) { return n > 1 ? double(i) / double(n - 1) : 0.5; }; auto has = [](const Room& r, int j) { return std::find(r.to.begin(), r.to.end(), j) != r.to.end(); };
    for (auto& r : A) { int j = int(std::round(at(r.i, A.size()) * (nb - 1))), k = std::clamp(j + (chance(0.5) ? -1 : 1), 0, nb - 1); r.to = {j}; if (chance(0.5) && k != j) r.to.push_back(k); }
    for (int j = 0; j < nb; j++) { bool found = false; for (auto& r : A) found |= has(r, j); if (found) continue; Room* best = &A[0]; auto gap = [&](const Room& r) { return std::abs(at(r.i, A.size()) - at(j, B.size())); }; for (auto& r : A) if (gap(r) < gap(*best)) best = &r; best->to.push_back(j); }
  }
  for (auto& r : map.back()) r.to = {0}; map.push_back({{LAYERS + 1, 0, "boss", {}, false}}); pickBoss();
}
vector<Room*> reachable() { vector<Room*> out; if (map.empty()) return out; if (!layer) { for (auto& r : map[0]) out.push_back(&r); return out; } if (atLayer && size_t(layer) < map.size()) for (int j : map[size_t(atLayer - 1)][size_t(atRoom)].to) out.push_back(&map[size_t(layer)][size_t(j)]); return out; }
static void showMap() {
  director.phase = Director::Map; auto& G = game; if (G.boss) G.removeBoss(); G.enemies.clear(); G.spawns.clear(); G.triads.clear(); laws::clear(); holes::clear(); weather::clear(); volley::clear(); G.pickups.clear(); if (nobody()) { auto r = reachable(); if (!r.empty()) enter(*r[0]); return; } sound::music("wave", 1); game.ask({Ask::Map, title(), "", nullptr});
}
void begin() { cycle = 1; fund = 60; rooms = 0; beaten.clear(); harder = race = published = false; fridge = boost = 0; room.clear(); newMap(); if (nobody() || !run::on) { showMap(); return; }
  game.ask({Ask::Special, "", "", [] { if (run::grant("start")) game.ask({Ask::Discovery, "Prior publication", "Your grant lets you start with one discovery. Choose it.", showMap}); else showMap(); }});
}

// ----- rooms with cards -----
static int owned() { int n = 0; for (auto& [id, k] : run::found) n += k; return n; }
static void offer(const string& title, std::function<void()> then) { if (nobody() || !run::on) { then(); return; } game.ask({Ask::Discovery, title, "It lasts for the rest of this run.", std::move(then)}); }
static void show(Sheet s) { sheet = std::move(s); game.ask({Ask::Room, sheet.title, sheet.text, nullptr}); }
static void done(const string& what, const char* colour, const char* where) { feed(what, colour, where); leave(); }
void leave() { showMap(); }

static void shop() {
  auto buy = [](int price, std::function<void()> get, const char* what) { return [=] { if (fund < price) return; spend(price); feed(what, "gold", str("−%d funding", price)); get(); shop(); }; }; auto card = [&](const char* icon, int price, const char* name, const char* text, std::function<void()> f, const char* off = nullptr) { return Card{icon, off ? off : str("%d funding", price), name, text, std::move(f), off || fund < price}; }; auto booked = [](double left) { return left > 0 ? "Booked" : nullptr; }; const char* waits = "It is waiting for your next fight."; bool decided = run::is("sd"); // off: why it can't be bought just now
  show({"Grant office", "You have " + fmtInt(fund) + " funding. Buy as much as you can afford, then leave.", {
    card("notes", 120, "A discovery", "Choose one of three. It lasts for the rest of the run.", [] { if (fund < 120) return; spend(120); feed("Discovery funded", "gold", "−120 funding"); offer("Grant awarded. Choose a discovery.", shop); }),
    card("gate", 90, "A spare timeline", "One extra life.", buy(90, [] { game.lives++; }, "+1 life")), card("dial", 45, "Dilution fridge", fridge > 0 ? waits : "Your next fight starts with twenty seconds of coherence that never drains.", buy(45, [] { fridge = 20; }, "Fridge booked"), booked(fridge)),
    card("seal", 55, "Ĥ⁺ voucher", boost > 0 ? waits : "Your next fight starts with an extra qubit for thirty seconds.", buy(55, [] { boost = 30; }, "Voucher bought"), booked(boost)), card("medal", 150, "Quantum insurance", decided ? "No use with Superdeterminism. Your hits are already decided." : "The next measurement that would kill you lets you live instead.", buy(150, [] { run::immortal++; }, "Insured"), decided ? "150 funding" : nullptr)}, true, true});
}
struct Review { const char *text, *yes, *no; bool (*fits)(); std::function<void()> accept, decline; };
static void review() {
  auto say = [](const string& s) { done(s, "violet", "peer review"); };
  const vector<Review> all = {
    {"Reviewer 2 demands you remove a discovery.", "Comply: lose a random discovery, gain a life.", "Refuse: lose 40 funding.", [] { return owned() > 0; },
      [=] { vector<string> have; for (auto& [id, k] : run::found) if (k > 0) have.push_back(id); string id = looks().pick(have); if (--run::found[id] <= 0) run::found.erase(id); run::compute(); game.lives++; say("Removed " + run::discovery(id)->name + ". +1 life."); }, [=] { spend(40); say("Refused. −40 funding."); }},
    {"Major revisions: the reviewers want a harder experiment.", "Accept: the next fight has an extra law; gain 120 funding.", "Decline politely.", nullptr, [=] { harder = true; earn(120); say("Next fight is harder. +120 funding."); }, [=] { say("Nothing changes."); }},
    {"A conflict of interest has been declared.", "Settle: give up half your funding for a discovery.", "Contest it: lose a life, keep the money.", [] { return game.lives > 1; }, [] { spend(fund / 2); offer("Settled. Choose a discovery.", showMap); }, [=] { game.lives--; say("Contested. −1 life."); }},
    {"Replication crisis: nobody can reproduce your results.", "Redo everything: every discovery is replaced by a random one.", "Stand by your data: lose 30 funding.", [] { return owned() > 0; },
      [=] { int n = owned(); run::found.clear(); run::compute(); for (int k = 0; k < n; k++) if (auto o = run::offer(1); !o.empty()) run::take(o[0]); say(str("Replaced %d discover%s.", n, n == 1 ? "y" : "ies")); }, [=] { spend(30); say("Stood firm. −30 funding."); }},
    {"The journal charges an open-access fee.", "Pay 60 funding: +2 lives.", "Publish behind a paywall: +30 funding.", [] { return fund >= 60; }, [=] { spend(60); game.lives += 2; say("+2 lives."); }, [=] { earn(30); say("+30 funding."); }},
    {"A rival group has scooped your result.", "Race them: the next fight has an elite, +1 discovery after it.", "Let it go: +1 life.", nullptr, [=] { race = true; say("The race is on."); }, [=] { game.lives++; say("+1 life."); }}};
  vector<const Review*> can; for (auto& r : all) if (!r.fits || r.fits()) can.push_back(&r); const Review R = *looks().pick(can);
  show({"Peer review", R.text, {{"review", "Option A", "Accept", R.yes, R.accept}, {"risk", "Option B", "Decline", R.no, R.decline}}});
}
static void conference() {
  vector<string> can; for (auto& [id, k] : run::found) if (auto* d = run::discovery(id); d && k > 0 && k < d->most) can.push_back(id);
  show({"Conference", "A few days away from the lab. Choose one.", {
    {"conf", "Rest", "Recover", "One extra life.", [] { game.lives++; done("+1 life", "cyan", "conference"); }},
    {"book", "Interpretation", "Change your mind", run::school.empty() ? "Choose your interpretation now." : "Switch to another interpretation of quantum mechanics.", [] { game.ask({Ask::School, "", "", showMap}); }},
    {"notes", "Discovery", "Present your work", can.empty() ? "You have nothing to improve yet." : "Improve one of your discoveries by a level.", [can] { string id = looks().pick(can); run::take(id); done(run::discovery(id)->name + " improved", "gold", "conference"); }, can.empty()}}});
}

// ----- fights -----
void enter(Room& r) {
  atLayer = layer = r.layer; atRoom = r.i; r.done = true; string k = r.kind;
  if (k == "shop" || k == "review" || k == "conf") { if (nobody()) { if (k == "conf") game.lives++; showMap(); } else if (k == "shop") shop(); else if (k == "review") review(); else conference(); return; }
  rooms++; room = k; game.state = State::Playing; director.start(rooms);
}
WaveDef wave(int n) {
  WaveDef d; d.n = n; d.room = room.empty() ? "exp" : room; d.level = 3 + (cycle - 1) * 12 + layer * 1.6; auto& C = config::chapters; const string& k = d.room;
  if (k == "boss") { d.boss = boss; d.name = bosses::nameOf(boss); if (cycle >= 2) d.laws = waves::pickLaws(std::min(2, cycle - 1), true, looks()); d.hpMul = (1 + 0.12 * (cycle - 1)) * mods.bossHp; for (size_t i = 0; i < C.size(); i++) if (C[i].boss == boss) d.chapter = int(i) + 1; return d; }
  int laws = k == "risk" ? 2 : k == "anom" && !hardEnough() ? 3 : 1; if (harder) { laws++; harder = false; }
  d.laws = waves::pickLaws(laws, false, looks()); d.weather = k == "anom" && hardEnough(); d.budgetMul = k == "risk" ? 1.3 : k == "anom" ? 1.15 : 1; d.elites = (k == "risk" || race) && hardEnough() ? 1 : 0; d.chapter = std::min(int(C.size()), cycle * 3); return d;
}
void fightStarts() { // what was bought for this fight
  if (fridge > 0) { player.fridge = fridge; fridge = 0; feed("Dilution fridge on", "cyan", "20 s"); }
  if (boost > 0) { player.boost = boost; player.boostQ = std::max(1, player.boostQ); boost = 0; feed("Ĥ⁺ voucher used", "gold", "30 s"); }
}
static double pay(const string& k) { return kind(k).fund * (1 + 0.15 * (cycle - 1)) * mods.fund; }
void roomCleared() { int got = earn(pay(room)); feed(str("+%d funding", got), "gold", lower(kind(room).name)); if (race) { race = false; feat("rival"); offer("You beat the rival group. Choose a discovery.", showMap); } else showMap(); }

static void nextCycle() { cycle++; newMap(); banner(tenure() ? "TENURE TRACK" : str("GRANT CYCLE %s", roman(cycle)), tenure() ? "No end in sight. Every cycle is harder." : "New funding, new rooms, a harder boss.", 2); showMap(); }
static void publish() { // the run counts as finished. Tenure track is up to the player
  published = true; feat("published"); if (nobody()) { nextCycle(); return; }
  show({"Published.", "Three grant cycles, three bosses, and the paper is out. The run counts as finished. You can stop here, or go on into Tenure track: endless cycles, each harder than the last.", {
    {"seal", "Tenure track", "Keep going", "More cycles, harder every time, for as long as you last. Your score keeps counting.", nextCycle}, {"book", "Stop here", "Retire with the paper", "End the run now, published.", [] { game.victory(); }}}});
}
void bossBeaten() {
  beaten.push_back(boss); boss.clear(); earn(pay("boss")); if (cycle - CYCLES >= 2) feat("tenured"); feat(str("cycle%d", cycle)); auto next = [] { if (cycle == CYCLES && !published) publish(); else nextCycle(); };
  if (nobody() || !run::on) { next(); return; } auto pick = [next] { game.ask({Ask::Discovery, "Paper accepted", "Choose one discovery. It lasts for the rest of this run.", next, true}); }; if (run::school.empty()) game.ask({Ask::School, "", "", pick, true}); else pick();
}

// ----- words -----
string title() { return tenure() ? str("Tenure track · cycle %d", cycle - CYCLES) : str("Grant cycle %s of %s", roman(cycle), roman(CYCLES)); }
string label() { return (tenure() ? str("Tenure track %d", cycle - CYCLES) : str("Grant cycle %s", roman(cycle))) + str(", room %d", std::max(1, rooms)); }
string where() { return (tenure() ? str("TENURE %d", cycle - CYCLES) : str("CYCLE %s", roman(cycle))) + str(" · ROOM %d", rooms); }
string hudLine() { return fmtInt(fund) + " funding · " + (tenure() ? str("tenure %d", cycle - CYCLES) : str("cycle %s", roman(cycle))); }
string tag(const WaveDef& d) { return (tenure() ? str("TENURE TRACK %d", cycle - CYCLES) : str("GRANT CYCLE %s", roman(cycle))) + " · " + upper(kind(d.room).name) + str(" · ROOM %d", d.n); }

// ----- saving, with the web version's names -----
Json pack() {
  Json j = Json::object(); j["act"] = cycle; j["layer"] = layer; j["fund"] = fund; j["rooms"] = rooms; j["harder"] = harder; j["race"] = race; j["published"] = published; j["tenure"] = tenure(); j["room"] = room; j["boost"] = boost; j["fridge"] = fridge; j["nextBoss"] = boss;
  Json used = Json::list(); for (auto& b : beaten) used.add(b); j["bossesUsed"] = used; Json M = Json::list(); for (auto& row : map) { Json R = Json::list(); for (auto& r : row) { Json o = Json::object(); o["l"] = r.layer; o["i"] = r.i; o["k"] = r.kind; Json to = Json::list(); for (int t : r.to) to.add(t); o["to"] = to; if (r.done) o["done"] = true; R.add(o); } M.add(R); } j["map"] = M;
  if (atLayer) { Json at = Json::list(); at.add(atLayer); at.add(atRoom); j["at"] = at; } return j;
}
void unpack(const Json& j) {
  cycle = j["act"].whole(1); layer = j["layer"].whole(); fund = j["fund"].whole(); rooms = j["rooms"].whole(); harder = j["harder"].yes(); race = j["race"].yes(); published = j["published"].yes(); room = j["room"].text(); boost = j["boost"].num(); fridge = j["fridge"].num(); boss = j["nextBoss"].text();
  beaten.clear(); for (auto& b : j["bossesUsed"]) beaten.push_back(b.text()); map.clear(); for (auto& R : j["map"]) { map.emplace_back(); for (auto& o : R) { Room r{o["l"].whole(1), o["i"].whole(), o["k"].text(), {}, o["done"].yes()}; for (auto& t : o["to"]) r.to.push_back(t.whole()); map.back().push_back(r); } }
  atLayer = j["at"][0].whole(); atRoom = j["at"][1].whole(); showMap();
}
}
