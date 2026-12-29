// The four rules that came with 2.2: an enemy that one cat can't hurt, folds that hit harder the later you dare, rerolls that
// QBism has to earn, and the specialisations of a Research programme.
//   test-newrules [folder for pictures]
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/rng.h"
#include "draw/atlas.h"
#include "game/attract.h"
#include "game/boss.h"
#include "game/enemies/kinds.h"
#include "game/hud/hud.h"
#include "game/laws.h"
#include "game/programme.h"
#include "game/waves.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/cabinet.h"
#include "meta/mods.h"
#include "meta/notes.h"
#include "meta/progress.h"
#include "meta/runsave.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/input.h"
#include "screens/screens.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include <SDL3/SDL_main.h>
#include <cstdio>
#include <map>
#include <set>

static int wrong = 0; static string folder; static GpuCanvas canvas; static Post post;
static void check(const char* what, bool ok, const string& got = "") { if (!ok) wrong++; std::printf("%s  %s%s\n", ok ? "ok   " : "WRONG", what, got.empty() ? "" : (" (" + got + ")").c_str()); std::fflush(stdout); }
static void picture(const string& name) {
  if (folder.empty()) return; screens::hideAll(); screens::tick(1 / 60.0); int w = int(screen.w), h = int(screen.h); gl::Target t; gl::resize(t, w, h, true); game.render(canvas, post, &t); gl::into(&t); screens::draw(canvas); canvas.flush();
  Image img(w, h); gl::into(&t); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; files::readOnly = false; savePng(img, folder + "/" + name + ".png"); files::readOnly = true;
}

static void picturePage(const string& name) { screens::tick(1 / 60.0); int w = int(screen.w), h = int(screen.h); gl::Target t; gl::resize(t, w, h, true); game.render(canvas, post, &t); gl::into(&t); screens::draw(canvas); canvas.flush(); Image img(w, h); gl::into(&t); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; files::readOnly = false; savePng(img, folder + "/" + name + ".png"); files::readOnly = true; }

static void clean() { screens::hideAll(); announce::clear(); game.spawns.clear(); game.enemies.clear(); volley::clear(); while (shots.n) shots.kill(0); game.pickups.clear(); }
static void fight(int wave = 1, Variant v = Variant::Campaign) { game.newRun(Mode::Arcade, wave, {.difficulty = "graduate", .variant = v}); game.state = State::Playing; director = {}; laws::clear(); clean(); player.safeT = 0; }
static void live(double seconds) { for (double t = 0; t < seconds; t += 1 / 60.0) { player.safeT = 1; if (announce::reading()) announce::dismiss(); game.frame(1 / 60.0, {}, true); game.render(canvas, post, nullptr); } }

// ----- the logical qubit -----
static void qubit() {
  fight(); Enemy* e = game.add("logical", 900, 500); double hp = e->hp; game.damage(*e, 1, e->x, e->y); check("one cat: the hit is corrected", e->hp == hp && kinds::repairing(*e));
  player.split(); game.damage(*e, 1, e->x, e->y); check("two cats: it hurts", e->hp == hp - 1, str("%.0f of %.0f", e->hp, hp));
  fight(); e = game.add("logical", 900, 500); hp = e->hp; Ghost g; g.life = g.whole = 5; player.ghosts.push_back(g); game.damage(*e, 1, e->x, e->y); check("one cat and a drone: it hurts", e->hp == hp - 1);
  fight(); player.x = W / 2; player.y = H / 2; player.split(); e = game.add("logical", player.x + 90, player.y); hp = e->hp; player.fold(); for (int k = 0; k < 40; k++) { e->vx = e->vy = 0; game.step(1 / 120.0, {}); if (!player.splits) break; } check("the blast of a fold hurts it, though only one cat is left", !player.splits && e->hp < hp, str("%.1f of %.0f", e->hp, hp));

  // the first wave: everything a single cat can do for a minute and a half, then a split
  game.newRun(Mode::Arcade, 1, {.difficulty = "graduate"}); game.state = State::Playing; bool came = false; double before = -1; int early = 0;
  auto play = [&](double seconds) { for (double t = 0; t < seconds && director.phase != Director::Clear; t += 1 / 120.0) { player.safeT = 1; player.coh = 100; if (announce::reading()) announce::dismiss(); game.step(1 / 120.0, {}); for (Enemy* q : vector<Enemy*>(game.enemies.list())) { if (q->kind->id == "logical" && !came) { came = true; before = director.t; } if (chance(0.05)) game.damage(*q, 2, q->x, q->y); } early += !came && director.budget > 0; } };
  play(90); int left = 0; for (Enemy* q : game.enemies.list()) left += !q->dead && q->kind->id == "logical"; check("wave 1 ends with one or two of them, and waits", came && left >= 1 && left <= 2 && director.phase == Director::Fight, str("%d there, after %.0f s", left, before)); check("and says what to do", director.how.find("Split") != string::npos, director.how);
  if (!player.splits) player.split(); play(20); check("two cats finish the wave", director.phase == Director::Clear);
  int seen = 0; for (int k = 0; k < 400; k++) { game.spawns.clear(); game.setLevel(10); waves::sendAny(); for (auto& q : game.spawns) if (q.what == "logical") { seen++; break; } } game.setLevel(3); for (int k = 0; k < 400; k++) { game.spawns.clear(); waves::sendAny(); for (auto& q : game.spawns) if (q.what == "logical") seen += 1000; } check("later it is one flock among others, from level 7", seen > 5 && seen < 80, str("%d of 400 at level 10", seen));
}

// ----- folds that hit harder when they are timed well -----
static double foldWith(double seconds) { // a bullet that touches in so many seconds, and a sturdy enemy beside: how much does the fold hurt it?
  fight(); player.x = W / 2; player.y = H / 2; player.lastPerfect = -99; player.split(); for (auto& c : player.cats) { c.ox = c.oy = 0; c.x = player.x; c.y = player.y; c.grace = 0; } player.vx = player.vy = 0;
  Enemy* e = game.add("atom", player.x, player.y + 8); e->hp = e->maxHp = 1e6; double touch = 7 * 0.78 + game.hitR(); if (seconds >= 0) volley::fire(player.x + touch + 1200 * seconds, player.y, -1200, 0, {.r = 7, .life = 9});
  e->ghost = true; double late = player.late(); player.fold(); e->ghost = false; /* so that the enemy itself is no threat */ for (int k = 0; k < 60 && player.splits; k++) { player.safeT = 1; e->x = player.x; e->y = player.y + 8; e->vx = e->vy = 0; game.step(1 / 120.0, {}); } std::printf("      %.3f s before the hit: %.2f late, %.1f damage\n", seconds, late, 1e6 - e->hp); return 1e6 - e->hp;
}
static void qubitPictures() { // one cat, then two
  if (folder.empty()) return; game.newRun(Mode::Lab); game.state = State::Playing; clean(); player.x = W / 2; player.y = H / 2; live(4.5); clean(); Enemy* e = game.add("logical", player.x + 150, player.y - 50); e->hp = 1e6; auto wait = [&](double t) { for (; t > 0; t -= 1 / 60.0) { e->x = player.x + 150; e->y = player.y - 50; live(1 / 60.0); volley::clear(); } }; wait(0.8); picture("qubit-1"); player.split(); wait(0.8); picture("qubit-2");
}
static void folds() {
  double plain = foldWith(-1), early = foldWith(cfg.fold.perfectLook * 0.98), half = foldWith(cfg.fold.perfectLook / 2), last = foldWith(0.002); auto near_ = [&](double got, double want) { return std::abs(got / plain - want) < 0.12; };
  check("a perfect fold hits 1.5 times as hard at the earliest", near_(early, 1.5), str("%.2f", early / plain)); check("2.25 times halfway", near_(half, 2.25), str("%.2f", half / plain)); check("and 3 times at the last moment", near_(last, 3), str("%.2f", last / plain));
  fight(); player.lastPerfect = -99; player.x = W / 2; player.y = H / 2; player.split(); player.splitCd = 0; player.split(); live(0.3); volley::clear(); volley::fire(player.x + 60, player.y, -900, 0, {.r = 7, .life = 9}); Enemy* e = game.add("proton", player.x + 150, player.y); (void)e; player.fold(); live(0.45); picture("fold");
}

// ----- QBism -----
static void beliefs() {
  fight(3); director.phase = Director::Fight; run::choose("qb"); check("chosen in the middle of a wave: one reroll, two at most", player.rerolls == 1 && mods.rerolls == 2); for (int k = 0; k < 19; k++) player.learn(cfg.evid.graze); check("19 near misses are not quite enough", player.rerolls == 1 && int(player.evid) == 95, str("%d%%", int(player.evid)));
  player.learn(cfg.evid.graze); check("the 20th earns one", player.rerolls == 2 && player.evid == 0); for (int k = 0; k < 9; k++) player.learn(cfg.evid.perfect); check("with two in hand nothing is gathered", player.rerolls == 2 && player.evid == 0); player.rerolls = 1; for (int k = 0; k < 10; k++) player.learn(cfg.evid.perfect); check("ten perfect folds earn one", player.rerolls == 2 && player.evid == 0);
  volley::fire(player.x + 14, player.y, 0, 0, {.r = 7, .life = 9}); int grazes = game.stats.grazes; player.rerolls = 0; player.safeT = 0; game.step(1 / 120.0, {}); check("a real near miss counts", game.stats.grazes == grazes + 1 && player.evid == 5, str("%.0f", player.evid));
  volley::clear(); player.evid = 0; player.rerolls = 2; int lives = game.lives; player.safeT = 0; player.measureHit({0}, "bullet"); check("a hit that is sure to kill takes one and spares you", game.lives == lives && !player.dead && player.rerolls == 1, str("%d left", player.rerolls));

  int died = 0, spared = 0, used[4] = {}, wrongly = 0; string said; const int ALL = 4000; for (int k = 0; k < ALL; k++) { // two cats, one is hit: half of the time it was you. With two rerolls that is one in eight
    if (k % 200 == 0) fight(3); run::choose("qb"); mods.rerolls = 2; game.lives = 9; player.dead = false; player.meas.reset(); player.cats.clear(); player.cats.push_back(player.makeCat(0, 1, 0, "Mittens")); player.splits = 0; player.splitCd = 0; player.coh = 100; player.split(); for (auto& c : player.cats) c.grace = 0; player.safeT = 0; player.rerolls = 2; announce::clear(); player.measureHit({1}, "bullet");
    if (player.dead) { died++; wrongly += player.rerolls != 0; if (announce::now) said = announce::now->sub; } else spared++; used[2 - player.rerolls]++; }
  check("it rolls until you live or none is left: one death in eight, not one in two", std::abs(double(died) / ALL - 0.125) < 0.02 && !wrongly, str("%.3f, %d used none, %d one, %d two", double(died) / ALL, used[0], used[1], used[2])); check("and the death says so", said.find("a 1/2 chance, both rerolls failed") != string::npos, said);

  fight(3); director.phase = Director::Choice; run::choose("qb"); check("chosen between waves: none yet", player.rerolls == 0); director.start(3); check("the next wave brings one", player.rerolls == 1); director.start(3); director.start(3); check("never more than two", player.rerolls == 2); player.rerolls = 0; player.evid = 48; director.start(4); runsave::go(); check("a saved run keeps both, and its wave adds one", run::is("qb") && player.rerolls == 1 && player.evid == 48, str("%d, %.0f%%", player.rerolls, player.evid));
  clean(); live(1.5); picture("qbism"); run::take("prior"); check("Prior update: hold three, half as much again", mods.rerolls == 3 && mods.evid == 1.5); int three = mods.choices; run::take("personal"); check("Personalist: one more to choose from", mods.choices == three + 1); run::choose("cph"); director.start(5); check("another interpretation has none", player.rerolls == 0 && player.evid == 0);
}

// ----- specialisations -----
static void careers() {
  check("there are six", run::specials().size() == 6); for (auto& s : run::specials()) {
    fight(); Mods was = mods; int lives = game.lives; run::specialise(s.id); auto& m = mods; const std::map<string, bool> RIGHT = {{"theory", m.choices == was.choices + 1 && std::abs(m.dmg - 0.88) < 1e-9}, {"exp", m.dmg == 1.25 && m.drain == 1.2}, {"cosmo", m.drain == 0.7 && m.speed == 0.9}, {"nuclear", m.foldR == 1.15 && m.foldDmg == 1.6 && m.fire == 0.88}, {"grants", m.fund == 1.5 && m.bossHp == 1.2}, {"emeritus", m.choices == 2 && game.lives == lives + 2}}; check(s.name.c_str(), RIGHT.at(s.id)); }
  std::map<string, int> offered; for (int k = 0; k < 40; k++) { game.newRun(Mode::Arcade, 1, {.difficulty = "graduate", .variant = Variant::Programme}); auto* cards = page::id("perks"); std::set<string> names; for (auto& c : cards->kids) if (page::Node* h = c->find("h4")) { names.insert(h->words()); offered[h->words()]++; } if (names.size() != 3 || !screens::up("scr-choice")) { check("three different cards", false); break; } } check("in the end every one of them is offered", offered.size() == 6, str("%d", int(offered.size())));
  auto pick = [](const char* name) { for (int k = 0; k < 60; k++) { game.newRun(Mode::Arcade, 1, {.difficulty = "graduate", .variant = Variant::Programme}); for (auto& c : page::id("perks")->kids) if (page::Node* h = c->find("h4"); h && h->words() == name) { if (!folder.empty()) picturePage("spec"); c->click(); return true; } } return false; };
  check("picking one opens the map", pick("Grant writer") && screens::up("scr-map") && run::special == "grants"); if (!folder.empty()) picturePage("spec-map"); auto said = page::id("map-stats")->words(); check("which names it", said.find("Grant writer") != string::npos, said);
  int fund = programme::fund; programme::room = "exp"; programme::roomCleared(); check("a fight pays 60 instead of 40", programme::fund == fund + 60, str("%d", programme::fund - fund)); programme::boss = "observer"; programme::room = "boss"; check("bosses have a fifth more health", std::abs(programme::wave(3).hpMul - 1.2) < 1e-9);
  runsave::go(); check("a saved run keeps it", run::special == "grants" && mods.fund == 1.5, run::special); game.newRun(Mode::Arcade, 1, {.difficulty = "graduate"}); check("a new campaign has none", run::special.empty() && mods.fund == 1);
}

int main(int count, char** words) {
  if (count > 1) folder = words[1];
  files::init(); files::readOnly = true; logStart(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  app::Options o; o.w = 1280; o.h = 720; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1; atlas::start(); canvas.start(); post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(1280, 720, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();
  qubit(); qubitPictures(); folds(); beliefs(); careers();
  std::printf("%s\n", wrong ? str("%d WRONG", wrong).c_str() : "all as it should be"); sound::stop(); jobs::stop(); app::stop(); return wrong ? 1 : 0;
}
