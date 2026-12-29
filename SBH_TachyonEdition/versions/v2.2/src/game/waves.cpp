// What a wave holds: its laws, its boss, and the flocks of enemies it can send.
#include "core/files.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/programme.h"
#include "game/waves.h"

bool hardEnough() { return game.mode != Mode::Arcade || config::rank(game.difficulty) >= config::rank("graduate"); }

namespace waves {
vector<Flock> flocks; static std::unordered_map<string, vector<string>> clash;
void load() {
  Json e = files::json("enemies.json"), l = files::json("laws.json"); const Json &g = std::as_const(e)["groups"], &c = std::as_const(l)["clash"]; flocks.clear(); clash.clear();
  for (auto& id : g.keys()) {
    const Json& j = g[id]; Flock f; f.id = id; f.kind = j["type"].text(); f.cost = j["cost"].num(3); f.minLevel = j["min"].num(1); f.weight = j["w"].num(1); f.gap = j["gap"].num(); f.shape = j["at"][0].text(); f.a = j["at"][1].num(); f.b = j["at"][2].num();
    const Json& n = j["n"]; f.lo = n.isList() ? n[0].whole() : n.whole(1); f.hi = n.isList() ? n[1].whole() : f.lo; if (const Json& w = j["with"]; w.isList()) { f.extra = w[0].text(); f.extraN = w[1].whole(); f.extraR = w[2].num(); f.extraT = w[3].num(); }
    if (id == "electrons") f.weightAt = [](double L) { return 3 - least(2, L * 0.1); }; if (id == "turret") f.weightAt = [](double L) { return least(1.3, 0.4 + L * 0.05); }; if (id == "magnetar") f.weightAt = [](double L) { return least(1, 0.2 + L * 0.03); }; if (id == "shade") f.weightAt = [](double L) { return least(0.8, 0.3 + L * 0.02); }; // some get more common, or rarer, as it gets harder
    if (id == "electrons") { f.lo = 6; f.hi = 9; } if (id == "physicists") f.lo = f.hi = 2; if (id == "swarm") f.kind = "electron"; flocks.push_back(f);
  }
  for (auto& id : c.keys()) for (auto& o : c[id]) clash[id].push_back(o.text());
}
static void send(const Flock& f, Vec p) {
  int lo = f.lo, hi = f.hi; if (f.id == "electrons") hi += std::min(4, int(game.level) / 4); if (f.id == "physicists" && game.level >= 12) lo = hi = 3; int n = rndi(lo, hi), side = rndi(0, 3); double from = rnd(TAU);
  for (int i = 0; i < n; i++) {
    double x = p.x, y = p.y, a = from + double(i) / n * TAU;
    if (f.shape == "ring") { x += std::cos(a) * f.a; y += std::sin(a) * f.a; } else if (f.shape == "row") { x += (i - (n - 1) / 2.0) * f.a; y += rnd(-f.b, f.b); } else if (f.shape == "cloud") { x += rnd(-f.a, f.a); y += rnd(-f.a, f.a); }
    else if (!f.shape.empty()) { double s = f.shape == "edge" ? (i + 1.0) / (n + 1) : rnd(0.15, 0.85); const Vec at[4] = {{s * W, 50}, {W - 50, s * H}, {s * W, H - 50}, {50, s * H}}; x = at[side].x; y = at[side].y; } // along one side of the arena
    game.queue(f.id == "swarm" && i % 3 == 0 ? "positron" : f.kind, x, y, i * f.gap);
  }
  for (int i = 0; i < f.extraN; i++) game.queue(f.extra, p.x + rnd(-f.extraR, f.extraR), p.y + rnd(-f.extraR, f.extraR), f.extraT + i * 0.1);
}
const Flock& sendAny() { // one the level allows, the more common ones more often
  double L = game.level; vector<const Flock*> can; for (auto& f : flocks) if (f.minLevel <= L && (L > 1 || f.id == "electrons" || f.id == "protons")) can.push_back(&f);
  const Flock& f = *weightedPick(can, [&](const Flock* f) { return f->weightAt ? f->weightAt(L) : f->weight; }, seeded::g("groups:" + std::to_string(game.wave))); send(f, game.farPoint(330, 90)); return f;
}
bool spawnGroup(const string& id, const Vec* at) { for (auto& f : flocks) if (f.id == id) { send(f, at ? *at : game.farPoint(330, 90)); return true; } return false; }

vector<string> pickLaws(int n, bool forBoss, Rng& r) {
  vector<string> pool, out; for (auto& id : laws::toShuffle()) if (!(forBoss && laws::find(id)->noBoss)) pool.push_back(id); r.shuffle(pool);
  for (auto& id : pool) { if (int(out.size()) >= n) break; bool bad = false; for (auto& o : out) { auto& c = clash[o]; bad |= std::find(c.begin(), c.end(), id) != c.end(); } if (bad || (id == "manyworlds" && r() < 0.5)) continue; out.push_back(id); } return out;
}
static string joined(const vector<string>& ids, const char* between, string Law::* what) { string s; for (auto& id : ids) if (Law* l = laws::find(id)) s += (s.empty() ? "" : between) + l->*what; return s; }
WaveDef make(int n) {
  if (game.variant == Variant::Programme) { WaveDef d = programme::wave(n); if (d.name.empty()) d.name = joined(d.laws, " + ", &Law::name); return d; }
  Rng r = seeded::fresh("wave:" + std::to_string(n)); auto& C = config::chapters; int bosses = int(C.size()); WaveDef d; d.n = n;
  if (game.variant == Variant::Rush) { int k = (n - 1) % bosses; d.cycle = (n - 1) / bosses; d.boss = C[size_t(k)].boss; d.laws = pickLaws(1 + d.cycle, true, r); d.chapter = k + 1; d.level = (k + 1) * config::CHAPTER_LEN + d.cycle * int(config::campaign.size()); } // a random law from the very first boss
  else if (game.variant == Variant::Endless) {
    d.level = 14 + n * 1.15; d.endless = true;
    if (n % 5 == 0) { vector<string> pool; for (auto& c : C) if (c.boss != director.lastBoss) pool.push_back(c.boss); d.boss = r.pick(pool); if (n >= 15) d.laws = pickLaws(1, true, r); d.hpMul = 1 + 0.05 * n; d.endless = false; for (int k = 0; k < bosses; k++) if (C[size_t(k)].boss == d.boss) d.chapter = k + 1; }
    else d.laws = pickLaws(n < 8 ? 1 : n < 20 ? 2 : n < 40 ? 3 : 4, false, r);
  } else { auto& w = config::campaign[size_t(std::min(n, int(config::campaign.size())) - 1)]; d.laws = w.laws; d.boss = w.boss; d.name = w.name; d.last = w.last; d.chapter = config::chapterOf(n); d.level = n; }
  if (!d.boss.empty()) d.name = bosses::nameOf(d.boss); else if (d.name.empty()) d.name = joined(d.laws, " + ", &Law::name); return d;
}
string explain(const WaveDef& d) {
  if (!d.boss.empty()) { string s = bosses::briefOf(d.boss); if (!d.laws.empty()) s += " Also: " + laws::find(d.laws[0])->brief; return s; }
  return d.laws.empty() ? "Nothing is broken yet. Split, shoot, and see how hits work." : d.laws.size() == 1 ? laws::find(d.laws[0])->how : joined(d.laws, "  ·  ", &Law::brief);
}
string lines(const WaveDef& d, string Law::* what, const char* between) { return joined(d.laws, between, what); }
}
