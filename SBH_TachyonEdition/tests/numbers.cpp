// Writes down the numbers the rules come to: every wave of every mode, every enemy and boss at several levels, black holes,
// discoveries, grants, the price of a split. tools/compare/numbers.mjs writes the same list from the web version and says
// where the two differ.
#include "core/files.h"
#include "core/log.h"
#include "core/rng.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/waves.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/cabinet.h"
#include "meta/mods.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "space/holes.h"
#include <cstdio>

static void put(const string& key, std::initializer_list<double> v) { std::printf("%s", key.c_str()); for (double x : v) std::printf(" %.6g", x); std::printf("\n"); }
static void begin(const char* diff, Variant v, int wave = 1, const string& daily = "") { game.newRun(Mode::Arcade, wave, {.difficulty = diff, .variant = v, .daily = daily}); game.state = State::Playing; }
static void modsLine(const string& key) {
  const Mods& m = mods; put(key, {m.speed, m.fire, m.dmg, m.drain, m.splitCost, m.splitCd, m.foldR, m.foldDmg, m.foldCd, m.perfectW, m.grace, m.magnet, m.drops, m.powerDur, m.graze, m.grazeR, m.score, m.hitR, m.pierce, m.anti, m.emission, m.teleport, double(m.eliteDrops), double(m.spread), double(m.homing), double(m.chain), double(m.ghostMax), double(m.rerolls), double(m.choices), double(m.fateN), double(m.foldMin),
    double(m.ricochet), double(m.autoFold), double(m.subspace), double(m.zeno), double(m.perCat), double(m.dense), double(m.echoFold), double(m.kickback), double(m.cascade), double(m.observe), double(m.complement), double(m.harvest), double(m.merge), double(m.lead), double(m.nonlocal), double(m.dutch), double(m.conspire), double(m.doomed), double(m.noCool), double(m.purity), double(m.decay)});
}
int main() {
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); save::load(); screen.set(1280, 720, 1); cam.fit();
  const char* daily = "2026-12-26"; auto wave = [&](const string& key, int n) {
    auto& d = director; d.start(n); string laws; for (auto& l : d.def.laws) laws += (laws.empty() ? "" : "+") + l;
    std::printf("%s %s %s", key.c_str(), laws.empty() ? "-" : laws.c_str(), d.def.boss.empty() ? "-" : d.def.boss.c_str()); put("", {double(d.def.cycle), d.def.hpMul, double(d.def.chapter), d.def.level, d.budget, game.enemySpeed, game.fireRate, game.hpMul, game.bulletSpeed, game.D.tele, game.D.gap, game.D.drain, game.D.boss, game.D.hitR}); };
  for (auto& level : config::difficulties) {
    const string& diff = level.id; begin(diff.c_str(), Variant::Campaign); put("lives " + diff, {double(game.lives), game.scoreMul}); for (int n = 1; n <= int(config::campaign.size()); n++) wave("campaign " + diff + " " + std::to_string(n), n); }
  begin("graduate", Variant::Endless, 1, daily); for (int n = 1; n <= 100; n++) { wave("daily " + std::to_string(n), n); put("elites " + std::to_string(n), {double(director.def.elites)}); }
  begin("graduate", Variant::Rush); for (int n = 1; n <= 30; n++) { director.start(n); auto& d = director.def; std::printf("rush %d %s", n, d.boss.c_str()); put("", {double(d.cycle), double(d.chapter), d.level, double(d.laws.size()), game.hpMul}); }
  begin("graduate", Variant::Campaign); laws::set({}); vector<string> kinds = enemies::ids(); for (auto& k : enemies::elites()) if (std::find(kinds.begin(), kinds.end(), k) == kinds.end()) kinds.push_back(k); std::sort(kinds.begin(), kinds.end());
  for (double L : {1.0, 20.0, 60.0}) { game.setLevel(L); for (auto& k : kinds) if (Enemy* e = game.add(k, 600, 400)) { put("enemy " + k + " " + fmtNum(L), {e->hp, e->r, e->score, e->mass, e->gridR}); e->dead = true; } }
  for (auto& c : config::chapters) for (int cycle : {0, 2}) { Enemy* b = game.spawnBoss(c.boss, cycle, 1); put("boss " + c.boss + " " + std::to_string(cycle), {b->hp, b->r, b->score, b->mass}); game.removeBoss(); }
  for (double M : {0.3, 1.0, 3.0, 20.0, 99.0, 100.0, 4000.0, 1e5, 3e6}) { auto f = holes::facts(M); put("hole " + fmtNum(M), {f.r, f.GM, f.drift, f.every0, f.every1, f.grip, f.kick, f.hawk, f.jetW, double(f.jets), double(f.cls)}); }
  for (auto& s : run::schools()) { begin("graduate", Variant::Campaign); run::choose(s.id); modsLine("school " + s.id); }
  for (auto& d : run::discoveries()) { begin("graduate", Variant::Campaign); run::choose(d.school.empty() ? "cph" : d.school); double lives = game.lives, coh = player.coh; run::take(d.id); if (d.most > 1) run::take(d.id); modsLine("discovery " + d.id); put("after " + d.id, {game.lives - lives, player.coh - coh, double(run::immortal), double(player.maxSplits())}); }
  save::d["useUpg"] = true; for (auto& g : run::grants()) { save::d["upg"] = Json(); save::d["upg"][g.id] = 2; begin("graduate", Variant::Campaign); modsLine("grant " + g.id); put("granted " + g.id, {double(game.lives), double(run::immortal)}); } save::d["upg"] = Json();
  begin("graduate", Variant::Campaign, 9); run::start(true); laws::set({}); game.enemies.clear(); // what a crowd of cats costs, and how it moves
  for (int k = 0; k <= 5; k++) { Player& p = player; if (k) { p.coh = 100; p.splitCd = 0; put("split " + std::to_string(k), {double(p.split()), p.coh, p.splitCd}); } Steering s; s.mx = 1; p.vx = p.vy = 0; p.x = 500; p.y = 700; p.coh = 100; for (int i = 0; i < 120; i++) { p.safeT = 1; p.update(1 / 120.0, s); } put("run " + std::to_string(k), {p.x, p.vx, p.coh, p.drain, double(p.n()), p.dashCost()}); s.focus = true; for (int i = 0; i < 120; i++) p.update(1 / 120.0, s); put("focus " + std::to_string(k), {p.x, p.vx, p.coh}); }
  { Player& p = player; p.coh = 100; p.foldCd = 0; put("fold", {double(p.fold())}); for (int i = 0; i < 120; i++) { p.safeT = 1; p.update(1 / 120.0, {}); } put("folded", {double(p.n()), p.coh, p.foldCd}); }
  begin("graduate", Variant::Endless, 1, daily); // the dice of a daily run: the same for everyone, so also the same here
  for (int i = 0; i < 40; i++) { Player& p = player; p.reset(); p.meas.reset(); p.splitCd = 0; for (int k = 0; k <= i % 3; k++) { p.coh = 100; p.splitCd = 0; p.split(); } p.safeT = 0; game.lives = 9; vector<int> hit; for (int k = 0; k <= i % 2; k++) hit.push_back(k); int had = p.n(); p.measureHit(hit, "test"); put("dice " + std::to_string(i), {double(had), double(p.dead), double(p.n()), game.stats.log10p}); }
  return 0;
}
