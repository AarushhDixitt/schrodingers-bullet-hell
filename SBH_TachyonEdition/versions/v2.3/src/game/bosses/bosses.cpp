// Which bosses there are, and the engine they all run on (see kit.h).
#include "game/bosses/kit.h"
#include "core/files.h"
#include "meta/save.h"

namespace {
std::unordered_map<string, BossFacts> table; vector<string> order;
const std::unordered_map<string, std::shared_ptr<Boss> (*)(Enemy&)> MAKERS = {
  {"observer", bosses::observer}, {"laplace", bosses::laplace}, {"die", bosses::die}, {"maxwell", bosses::maxwell}, {"slit", bosses::slit},
  {"threebody", bosses::threebody}, {"oscillator", bosses::oscillator}, {"cyclotron", bosses::cyclotron}, {"bell", bosses::bell}, {"apparatus", bosses::apparatus}};
}

namespace bosses {
void load() {
  const Json file = files::json("bosses.json"); table.clear(); order.clear();
  for (auto& ch : config::chapters) if (MAKERS.count(ch.boss)) order.push_back(ch.boss);
  for (auto& [id, maker] : MAKERS) {
    const Json& j = file["bosses"][id]; const Json& names = file["attacks"][id]; BossFacts& f = table[id]; if (std::find(order.begin(), order.end(), id) == order.end()) order.push_back(id);
    f.id = id; f.name = j["name"].text(); f.sub = j["sub"].text(); f.brief = j["short"].text(); f.how = j["how"].text(); f.hp = j["hp"].num(1000); f.r = j["r"].num(50); f.mass = j["mass"].num(10); f.score = j["score"].num(); f.col = hueByName(j["col"].text());
    for (int k = 0; k < 2; k++) if (!j["phases"].isNull()) f.phases[k] = j["phases"][k].num();
    for (size_t k = 0; k < names.size(); k++) { const string& key = names.keys()[k]; const Json& a = j["atk"][key]; f.moves.push_back({key, names[k].text(), a["line"].text(), a["dur"].num(3), a["every"].num(), a["first"].num(0.35), a["after"].num()}); }
    for (auto& d : j["pool"]) { f.decks.emplace_back(); for (auto& m : d) f.decks.back().push_back(m.text()); }
    for (auto& x : j["extra"]) f.extras.push_back({x["id"].text(), x["diff"].text(), x["phase"].whole(1)});
  }
}
const vector<string>& ids() { return order; }
const BossFacts& facts(const string& id) { static const BossFacts none; auto it = table.find(id); return it == table.end() ? none : it->second; }
string nameOf(const string& id) { return facts(id).name; }
string briefOf(const string& id) { return facts(id).brief; }
std::shared_ptr<Boss> make(const string& id, Enemy& e) {
  auto it = MAKERS.find(id); if (it == MAKERS.end()) return nullptr;
  const BossFacts& f = facts(id); e.r = f.r; e.mass = f.mass; e.maxHp = f.hp; e.col = f.col; e.score = f.score; e.t = 0; return it->second(e);
}
void linkedPair(double x0, double y0, double x1, double y1, double angle) {
  int n = 0; for (Enemy* e : game.enemies.list()) n += !e->dead && e->kind->id == "bellpair"; if (n >= 2) return;
  Enemy* p[2]; for (int k = 0; k < 2; k++) { Extra o; o.slot = k; o.angle = angle + k * PI; p[k] = game.add("bellpair", k ? x1 : x0, k ? y1 : y0, o); } enemies::tie(p[0], p[1]);
}
}

// ----- the engine -----
Fighter::Fighter(Enemy& e, const char* which) : b(e) {
  me = &e; facts = &bosses::facts(which); id = which; name = facts->name; phases[0] = facts->phases[0]; phases[1] = facts->phases[1];
  for (auto& t : facts->moves) moves.push_back({&t, {}, {}, {}, {}, {}});
}
Move& Fighter::move(const char* which) { for (auto& m : moves) if (m.is->id == which) return m; static Move none; return none = {}; }

void Fighter::update(double dt) {
  if (!think(dt) || facts->decks.empty()) return;
  if (!now) next(); if (!now) return;
  const auto& T = *now->is; double k = speed(); at += dt; reload -= dt;
  if (now->tick) now->tick(dt, k);
  if (now && T.every && reload <= 0 && at >= T.after) { reload = T.every / k; if (now->fire) now->fire(k); }
  if (now && at >= length) { Move* m = now; if (m->end) m->end(); now = nullptr; }
}
void Fighter::next() {
  if (deck.empty()) {
    deck = facts->decks[size_t(std::min(phase, int(facts->decks.size())) - 1)];
    for (auto& x : facts->extras) if (phase >= x.phase && hard(x.difficulty)) deck.push_back(x.id);
    seeded::g("boss:" + std::to_string(game.wave)).shuffle(deck);
  }
  now = &move(deck.front().c_str()); deck.erase(deck.begin()); if (!now->is) { now = nullptr; return; }
  at = 0; reload = now->is->first; length = now->is->length; if (now->start) now->start();
  announce(now->is->id, now->is->line);
}
void Fighter::announce(const string& key, const string& line) {
  auto& m = move(key.c_str()); if (!m.is) return;
  moveName = m.is->name; nameT = 0; if (!line.empty()) game.bossLine(line); learned("boss:" + id, m.is->id.c_str());
  if (game.mode == Mode::Attract || game.mode == Mode::Lab) return;
  Json& known = save::d["seenAtk"][id + ":" + key]; if (known.yes()) return;
  known = 1; save::write(); game.slowmo(cfg.boss.firstDur, cfg.boss.firstSlow); banner("NEW ATTACK · " + upper(m.is->name), line, cfg.boss.firstDur + 0.5);
}
// On easier difficulties a boss still learns its hard moves if the fight drags on (two minutes for each step of difficulty)
// or the run has gone on for very long (twelve minutes for each step).
bool Fighter::hard(const string& difficulty) {
  if (game.mode == Mode::Lab) return true; if (game.mode != Mode::Arcade) return false;
  int gap = config::rank(difficulty) - config::rank(game.difficulty); if (gap <= 0) return true;
  if (b.t < 120 * gap && game.stats.time < 720 * gap) return false;
  if (!adapted) { adapted = true; feed(name + " is adapting", "red", "new moves"); game.bossLine("The fight has gone on long enough for it to learn something new."); seen("adapt"); }
  return true;
}
void Fighter::cone(Canvas& c, double x, double y, double angle, double half, Rgb col, double k) {
  pen::glowing(c, [&] { c.fillStyle = c.radial(x, y, 60, x, y, 1500, {{0, ink(col, 0.2 * k)}, {1, ink(col, 0.02 * k)}}); c.beginPath(); c.moveTo(x, y); c.arc(x, y, 1500, angle - half, angle + half); c.closePath(); c.fill(); for (double e : {angle - half, angle + half}) pen::line(c, x, y, x + std::cos(e) * 1500, y + std::sin(e) * 1500, ink(col, 0.55 * k), 2); });
}
