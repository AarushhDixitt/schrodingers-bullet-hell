// Small experiments, each of them once a mistake that was found and put right. Without a window: only the rules run.
#include "core/files.h"
#include "core/rng.h"
#include "game/enemy.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/programme.h"
#include "game/say.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/cabinet.h"
#include "meta/mods.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "space/holes.h"
#include "space/bullets.h"
#include "space/mass.h"
#include <cstdio>

static int wrong = 0;
static void check(const char* what, bool ok, const string& got = "") { if (!ok) wrong++; std::printf("%s  %s%s\n", ok ? "ok   " : "WRONG", what, got.empty() ? "" : (" (" + got + ")").c_str()); }
static void begin(const char* level = "graduate", Variant v = Variant::Campaign, vector<string> suspended = {}) { // an empty arena, the cat in the middle
  game.newRun(Mode::Arcade, 9, {.difficulty = level, .variant = v}); game.state = State::Playing; director.has = false; game.spawns.clear(); game.enemies.clear(); game.triads.clear(); game.blasts.clear(); volley::clear(); weather::clear(); weather::next = 1e9; laws::set(suspended); holes::clear(); /* a random law may have brought one */ player.x = W / 2; player.y = H / 2; player.vx = player.vy = 0; player.safeT = 0; run::immortal = player.rerolls = 0; /* a late start may have found one, or picked QBism */ for (auto& c : player.cats) { c.x = player.x; c.y = player.y; c.grace = 0; }
}
static void pass(double seconds, double dt = 1 / 120.0) { for (double t = 0; t < seconds - 1e-9; t += dt) game.step(dt, {}); }
static double far(Vec a, double x, double y) { return len(a.x - x, a.y - y); }

int main() {
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); papers::load(); save::load(); records::start(); screen.set(1280, 720, 1); cam.fit();

  begin(); game.add("proton", player.x, player.y); pass(0.05); check("an enemy that touches you is the cause", game.stats.lastCause == "a proton", game.stats.lastCause);
  begin(); game.add("darkmatter", player.x, player.y); game.add("proton", player.x, player.y); volley::fire(player.x, player.y, 0, 0); pass(0.05); check("a bullet in the same step stays the cause", game.stats.lastCause == "bullet", game.stats.lastCause);
  begin(); game.mult = 19.5; game.kill(*game.add("electron", 300, 300), "shot"); check("a kill never lowers the multiplier", game.mult >= 19.5, fmtNum(game.mult)); game.mult = 15.99; game.kill(*game.add("electron", 300, 300), "shot"); check("a kill alone stops at the highest multiplier", game.mult == cfg.multMax, fmtNum(game.mult));
  { begin("highschool"); auto width = [] { double y = 0; while (y < 60 && !player.onLine(player.x - 200, player.y + y, 0, 400, 5).empty()) y += 0.05; return y - 5; }; double small = width(); begin("graduate"); double normal = width(); check("the smaller cat counts for lasers", std::fabs(small / normal - 0.8) < 0.03, str("%.2f of %.2f", small, normal)); }

  { begin("graduate", Variant::Endless, {"wormhole", "planck"}); auto holes = laws::mouths(); Enemy& e = *game.add("turret", holes[0].x + 3, holes[0].y); e.vx = 0; pass(0.3); check("with h-bar = 1, an enemy stays where the wormhole put it", far(holes[1], e.x, e.y) < 260, str("%.0f from the exit, %.0f from the entrance", far(holes[1], e.x, e.y), far(holes[0], e.x, e.y))); }
  { begin("graduate", Variant::Endless, {"wormhole"}); auto h = laws::mouths(); enemies::spawnSpecial("@triad", h[0].x, h[0].y); pass(0.3); double worst = 0; int n = 0; for (Enemy* e : game.enemies.list()) { worst = most(worst, far(h[1], e->x, e->y)); n++; } check("a quark triad travels together", n == 3 && worst < 260, str("%d of them, the furthest %.0f from the exit", n, worst)); }
  { begin("graduate", Variant::Endless, {"wormhole"}); auto h = laws::mouths(); Bullet* b = volley::fire(h[0].x - 60, h[0].y, 300, 0, {.life = 20}); float x0 = b->x; int steps = 0; while (bullets.n && bullets[0].warp <= 0 && steps++ < 200) pass(1 / 120.0); double at = far(h[1], bullets[0].x, bullets[0].y); (void)x0;
    check("a bullet comes out at the other end", bullets.n == 1 && at < 60, str("%.0f from it", at)); auto put = [&] { player.x = bullets[0].x; player.y = bullets[0].y; player.vx = player.vy = 0; player.safeT = 0; for (auto& c : player.cats) { c.x = player.x; c.y = player.y; c.grace = 0; } bullets[0].vx = bullets[0].vy = 0; }; put(); int lives = game.lives, before = game.stats.measurements;
    pass(0.15); check("it is harmless for 0.2 s", bullets.n == 1 && game.lives == lives && game.stats.measurements == before); put(); pass(0.1); check("and then it isn't", game.stats.measurements == before + 1, str("%d hits", game.stats.measurements - before)); }
  { begin("graduate", Variant::Endless, {"wormhole"}); auto h = laws::mouths(); player.x = h[0].x + 5; player.y = h[0].y; pass(1 / 120.0); check("your cats travel, and can't be hit for 0.2 s", far(h[1], player.x, player.y) < 90 && player.safeT > 0.15 && player.safeT < 0.21, str("%.0f from the exit, safe for %.2f s", far(h[1], player.x, player.y), player.safeT));
    while (shots.n) shots.kill(0); volley::shoot(h[0].x, h[0].y, 50, 0, 1, 0); pass(1 / 60.0); bool there = false; for (int i = 0; i < shots.n; i++) there |= far(h[1], shots[i].x, shots[i].y) < 60; check("your shots travel too", there); }

  { begin("graduate", Variant::Endless, {"wormhole", "pauli"}); auto h = laws::mouths(); game.blasts.push_back({200, 300, 0, 80}); enemies::spawnSpecial("@triad", 700, 500); pass(5.02); auto now = laws::mouths(); check("Pauli's X mirrors the wormholes", std::fabs(now[0].x - (W - h[0].x)) < 1, str("%.0f became %.0f", h[0].x, now[0].x)); }
  { begin("graduate", Variant::Endless, {"pauli"}); player.x = 2000; player.y = 1200; enemies::spawnSpecial("@triad", 300, 300); for (Enemy* e : game.enemies.list()) e->hp = 1e9; /* the cat may hit one */ pass(4.99); vector<Vec> was; for (Enemy* e : game.enemies.list()) was.push_back({e->x, e->y}); pass(0.03); double worst = 0; size_t k = 0; for (Enemy* e : game.enemies.list()) { worst = most(worst, far({W - was[k].x, was[k].y}, e->x, e->y)); k++; } check("a triad is where the mirror puts it", k == 3 && worst < 12, str("%d of them, %.1f off", int(k), worst)); }

  { auto after = [](vector<string> l) { begin("graduate", Variant::Endless, l); player.x = 200; player.y = 200; Bullet* b = volley::fire(1200, 700, 60, 0, {.life = 20}); (void)b; pass(2); return bullets.n ? len(bullets[0].vx, bullets[0].vy) : 0; }; double one = after({"doppler"}), both = after({"doppler", "hubble"}); check("the expansion works together with Doppler", both > one * 2.5, str("%.0f, without it %.0f", both, one)); }
  { begin("graduate", Variant::Endless); weather::start("gflip"); director.def.laws = {"gravity"}; laws::set({"gravity"}); weather::clear(); check("the gravity flip leaves a wave's own law alone", laws::on(LawId::gravity)); begin("graduate", Variant::Endless); director.def.laws = {}; weather::start("gflip"); weather::clear(); check("and ends its own", !laws::on(LawId::gravity)); }
  { auto spread = [](double dt) { double sum = 0; for (int k = 0; k < 300; k++) { begin("graduate", Variant::Endless, {"uncertainty"}); Law& L = laws::get(LawId::uncertainty); Vec v; for (double t = 0; t < 1.5; t += dt) { L.update(dt); Vec o; L.acc(nullptr, 0, 0, Kind::Enemy, o, 1); v.x += o.x * dt; v.y += o.y * dt; } sum += v.x * v.x + v.y * v.y; } return std::sqrt(sum / 60); }; double a = spread(1 / 120.0), b = spread(1 / 240.0); check("Uncertainty shakes as much with shorter steps", b / a > 0.8 && b / a < 1.25, str("%.2f times", b / a)); }
  { begin("graduate", Variant::Endless, {"casimir"}); world::box.x0 = 700; world::box.x1 = W - 700; player.x = 740; player.y = 700; double worst = 1e9; for (int k = 0; k < 50; k++) game.queue("electron", 600 + k * 3, 700); for (auto& s : game.spawns) worst = least(worst, s.x); check("nobody arrives behind a plate", worst >= world::box.x0, str("%.0f, the plate is at %.0f", worst, world::box.x0)); }
  { game.newRun(Mode::Arcade, 9, {.difficulty = "graduate", .variant = Variant::Endless}); game.state = State::Playing; laws::set({"zombie"}); weather::clear(); weather::next = 1e9; director.phase = Director::Fight; director.t = 10; director.budget = 0; director.def.elites = 0; director.def.laws = {"zombie"}; game.spawns.clear(); game.enemies.clear(); player.safeT = 1e9; Enemy* e = game.add("electron", 300, 300); game.kill(*e, "shot"); pass(0.5); check("the wave waits for the last box", director.phase == Director::Fight && laws::boxesLeft()); for (int k = 0; k < 40 && director.phase == Director::Fight; k++) { pass(0.5); for (Enemy* z : vector<Enemy*>(game.enemies.list())) game.kill(*z, "shot"); } check("and ends once it is open", director.phase == Director::Clear); }
  { begin("graduate", Variant::Programme); auto clears = [] { return progress::record("programme", "graduate")["clears"].num(); }; double was = clears(); game.stats.time = 100; feat("published"); double one = clears(); game.endRun("win"); check("a finished programme counts once", one == was + 1 && clears() == one, str("%.0f, then %.0f", one - was, clears() - was)); }
  { auto put = [](double x) { Json q = Json::list(); q.add(x); q.add(0.5); settings.btnPos["split"] = q; settings.hudPsi = 1 + x; }; auto at = [] { return std::as_const(settings.btnPos)["split"][0].num(); };
    settings.layouts = Json(); put(0.1); settings_file::turned(true); check("an old layout counts for both ways of holding the phone", at() == 0.1); put(0.2); settings_file::turned(false); double other = at(); put(0.3); settings_file::turned(true); double up = at(), size = settings.hudPsi; settings_file::turned(false);
    check("upright and sideways each keep their own layout", other == 0.1 && up == 0.2 && size == 1.2 && at() == 0.3 && settings.hudPsi == 1.3, str("%.1f %.1f %.1f", other, up, at())); }
  { save::d["upg"]["life"] = 2; save::d["upg"]["luck"] = 1; save::d["useUpg"] = false; begin("graduate"); auto lives = [] { auto c = run::found.find("clone"); return game.lives - (c == run::found.end() ? 0 : 2 * c->second); }; /* a late start may have found lives */ int plain = lives(); bool none = run::grant("life") == 0 && !run::immortal; save::d["useUpg"] = true; run::compute(); check("a run without grants stays one, whatever is switched on later", none && run::grant("life") == 0);
    begin("graduate"); check("with grants you get their lives", lives() == plain + 2, str("%d and %d", plain, game.lives)); save::d["useUpg"] = false; check("the shop knows what you own with grants off", save::grant("life") == 2 && run::grant("life") == 2); save::d["upg"] = Json::object(); run::compute(); check("a refund doesn't reach into a run", run::grant("life") == 2); }
  { begin("graduate"); player.boost = player.pierce = 1e9; player.boostQ = 4; for (auto w : {Pickup::Boost, Pickup::Pierce}) game.spawnPickup(w, player.x, player.y); pass(0.5); check("a power-up never shortens what the lab gave for good", player.boost > 1e6 && player.pierce > 1e6 && player.boostQ == 4); }
  { // what is heavier in reality is heavier here, and a light thing isn't thrown out of the arena
    begin(); const char* row[] = {"neutrino", "electron", "quark", "muon", "proton", "alpha", "atom", "higgs", "lead", "physicist", "turret", "decoherer", "titan", "neutronstar", "quasar"}; bool sorted = true; for (size_t i = 1; i < std::size(row); i++) sorted &= enemies::kind(row[i])->mass >= enemies::kind(row[i - 1])->mass;
    check("weights are in the order of the real ones", sorted); player.safeT = 1e9; Enemy& e = *game.add("turret", player.x + 90, player.y); e.mass = 0.06; e.hp = e.maxHp = 1e6; e.spawning = false; player.splitCd = 0; player.coh = 100; player.split(); pass(0.5); e.vx = e.vy = 0; player.fold(); double v = 0; for (int k = 0; k < 60; k++) { game.step(1 / 120.0, {}); v = most(v, len(e.vx, e.vy)); } check("a fold throws the lightest thing as far as one of 0.5", v > 900 && v < 1300, str("%.0f units a second", v));
    begin(); game.spawnBoss("observer"); double moon = game.boss->mass; begin(); game.spawnBoss("bell"); check("every boss has a weight of its own", std::fabs(moon - 16.41) < 1e-9 && std::fabs(game.boss->mass - 9.62) < 1e-9, str("%.2f and %.2f", moon, game.boss->mass));
    begin(); game.spawnBoss("threebody"); pass(0.1); vector<Well> dents; mass::wells(dents); bool same = dents.size() == 3; for (auto& w : dents) same &= w.body == dents[0].body; check("three suns, three equal dents", same, str("%zu", dents.size()));
    bool all = true; string got; for (auto& k : bosses::ids()) { begin(); game.spawnBoss(k); pass(1); mass::wells(dents); size_t want = k == "threebody" ? 3 : 1; bool fine = dents.size() == want; for (auto& w : dents) fine &= w.body > 50 && w.body < 125 && w.glow * w.body * w.body < 1500; all &= fine; got += str(" %s %zu %.0f", k.c_str(), dents.size(), dents.empty() ? 0 : dents[0].body); }
    check("every boss bends space, without lighting up the grid as a hole does", all, got.substr(1)); begin(); Enemy& small = *game.add("electron", player.x + 300, player.y); small.spawning = false; mass::wells(dents); size_t none = dents.size(); small.elite = true; mass::wells(dents); check("an elite bends space, whatever it weighs", none == 0 && dents.size() == 1);
  }
  { begin("graduate"); holes::clear(); auto pair = [](double x, double M) { Hole* h = holes::add(x, 700, M, {.arrive = 0, .tag = "lab"}); h->born = 1; return h; }; bool fine = true; for (int k = 0; k < 40; k++) { pair(1000, 30); pair(1100, 20 + k); for (int i = 0; i < 400 && fine; i++) { holes::update(1 / 60.0 + k * 1e-4); for (auto& h : holes::list) fine &= std::isfinite(h->x) && std::isfinite(h->y); } holes::clear(); } check("mergers always end somewhere", fine); }
  { begin("graduate"); static string said; events::on<FeedLine>([](const FeedLine& l) { if (l.text.ends_with(" died")) said = l.text; }); player.splitCd = 0; player.split(); player.cats[1].name = "Pixel"; player.cats[0].name = player.name = "Mittens"; bool dies = false;
    for (int k = 0; k < 60 && !dies; k++) { if (player.dead || player.n() < 2) { begin("graduate"); player.split(); player.cats[1].name = "Pixel"; player.cats[0].name = player.name = "Mittens"; } player.safeT = 0; player.meas.reset(); for (auto& c : player.cats) c.grace = 0; player.measureHit({1}, "bullet"); dies = player.dead; }
    check("the feed names the cat that was hit", dies && said == "Pixel died" && game.stats.lastCat == "Pixel", said); }
  { events::on<Ask>([](const Ask&) {}); /* somebody who looks at the cards; from here on */ begin("graduate", Variant::Programme); auto office = [] { programme::Room r; r.kind = "shop"; programme::enter(r); }; auto card = [](const string& n) -> const programme::Card& { for (auto& c : programme::sheet.cards) if (c.name == n) return c; return programme::sheet.cards[0]; }; bool fine = true;
    programme::fund = 1000; office(); for (const char* n : {"Dilution fridge", "Ĥ⁺ voucher"}) { fine &= !card(n).off; auto take = card(n).take; take(); fine &= card(n).off && card(n).tag == "Booked"; } check("the fridge and the voucher can only be booked once", fine && programme::fund == 900, str("%d left", programme::fund));
    programme::fightStarts(); office(); check("after the fight they are for sale again", !card("Dilution fridge").off && !card("Ĥ⁺ voucher").off); bool before = card("Quantum insurance").off; run::choose("sd"); office(); check("no insurance with Superdeterminism", !before && card("Quantum insurance").off); }
  std::printf("%d wrong\n", wrong); return wrong > 0;
}
