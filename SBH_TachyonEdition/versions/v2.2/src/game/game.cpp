#include "game/game.h"
#include "core/files.h"
#include "game/boss.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/theme.h"
#include "game/attract.h"
#include "game/programme.h"
#include "game/tutorial.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/fields.h"
#include "space/holes.h"
#include "space/mass.h"
#include "space/particles.h"

Game game;
static const char* const VARIANTS[] = {"campaign", "endless", "rush", "programme"};
const char* name(Variant v) { return VARIANTS[int(v)]; }
Variant variantOf(std::string_view s) { for (int i = 0; i < 4; i++) if (s == VARIANTS[i]) return Variant(i); return Variant::Campaign; }

void Game::init() { config::load(); enemies::load(); bosses::load(); laws::load(); weather::load(); waves::load(); run::loadTables(); lineage::load(); theme::load(); grid::reset(); D = config::difficulty(difficulty); player.reset(); }
bool Game::calm() const {
  if (state == State::Paused || (state == State::Playing && mode == Mode::Tutorial)) return false; if (state != State::Playing || mode != Mode::Arcade) return true; // the tutorial has a box of its own
  if (player.dead || dyingT > 0 || countdown > 0) return false; auto& d = director;
  return d.phase == Director::Intro ? d.t < 0.7 : d.phase == Director::BossIntro ? d.t < 1.4 : d.phase != Director::Fight && d.phase != Director::BossFight;
}
double Game::calmLeft() const { if (state != State::Playing || mode != Mode::Arcade) return INFINITY; auto& d = director; return most(1.5, d.phase == Director::Clear ? 5 - d.t : d.phase == Director::Intro ? 2.4 - d.t : d.phase == Director::BossIntro ? 3.4 - d.t : 9); }
bool Game::counts() const { return mode == Mode::Arcade && !trial; }
double Game::tele(bool forBoss) const { return (mode == Mode::Arcade ? D.tele : 1) * (forBoss ? cfg.boss.tele : 1); }
void Game::once(const char* key, const string& text) { if (!settings.hints || mode == Mode::Attract || mode == Mode::Tutorial || told[key]) return; told[key] = true; note("", text, 5.2); }
void Game::later(double seconds, std::function<void()> fn) { timers.push_back({seconds, runId, std::move(fn)}); }
void Game::slowmo(double seconds, double scale) { if (!settings.slowmo) { scale = most(scale, 0.75); seconds *= 0.5; } slowScale = slowT > 0 ? least(slowScale, scale) : scale; slowT = most(slowT, seconds); }

// ----- a run -----
void Game::resetWorld() {
  if (boss) boss->boss->cleanup();
  enemies.clear(); spawns.clear(); triads.clear(); pickups.clear(); speech.clear(); zaps.clear(); blasts.clear(); boss = nullptr; world::wall = {}; world::box = {}; world::boxed = false; timeScale = 1; slowT = hitStop = 0; post = {}; summonBy.clear(); aimLock.clear(); nearest.clear();
  announce::clear(); volley::clear(); fx::clear(); grid::reset(); laws::clear(); holes::clear(); weather::clear(); world::wrap = false; cam.rot = 0; cam.free = false; bossSays = {};
}
static void headStart(int skipped) { // starting partway: an interpretation, and a discovery for every boss that was skipped. A grant gives one to choose as well
  auto go = [skipped] {
    for (int k = 0; k < skipped; k++) if (auto o = run::offer(1); !o.empty()) run::take(o[0]);
    if (skipped) game.later(0.3, [skipped] { note("Head start", str("You begin with %d discover%s from earlier papers. The pause menu lists them.", skipped, skipped == 1 ? "y" : "ies")); });
    if (run::grant("start") && game.variant != Variant::Programme && !events::listeners<Ask>().empty()) game.ask({Ask::Discovery, "Prior publication", "Your grant lets you start with one discovery. Choose it.", nullptr});
  };
  if (skipped && !events::listeners<Ask>().empty()) { game.ask({Ask::School, "", "", go}); return; } if (skipped) run::choose(looks().pick(run::schools()).id); go();
}
void Game::newRun(Mode m, int startWave, const RunOptions& o) {
  if (running) endRun("quit");
  countdown = 0; runId++; resetWorld(); bool arcade = m == Mode::Arcade; mode = m; state = State::Playing; daily = arcade ? o.daily : ""; variant = arcade ? o.variant : Variant::Campaign; string diff = o.difficulty;
  if (!daily.empty()) { variant = Variant::Endless; diff = "graduate"; seeded::start("qcat-daily-" + daily); } else seeded::stop();
  if (config::rank(diff) < 0) diff = save::d["last"]["diff"].text("undergrad");
  if (!arcade || (variant != Variant::Campaign && config::rank(diff) < config::rank("graduate"))) diff = "graduate"; // every mode beyond the campaign is Graduate-level work
  difficulty = diff; D = config::difficulty(diff); scoreMul = arcade ? D.score : 1; score = 0; mult = 1; dropPity = t = dyingT = 0; stats = {}; stats.startWave = startWave; experiment = {}; cardChapter = 0; speedup = 1;
  run::start(arcade); lives = D.lives + run::grant("life"); nextLife = D.noExtra ? INFINITY : 1e5;
  player.cats.clear(); player.name.clear(); player.fate.clear(); player.ghosts.clear(); lineage::newRun(); player.name = lineage::name(true); player.reset(W / 2, H / 2 + 120); cam.x = player.x; cam.y = player.y; director = {}; running = arcade; events::send(RunStarted{m});
  if (arcade) { if (o.saved) return; if (variant == Variant::Programme) programme::begin(); else director.start(startWave); headStart(variant == Variant::Campaign ? config::chapterOf(startWave) - 1 : 0); return; }
  theme::chapter(0, 1.5);
  if (m == Mode::Lab) { wave = 6; setLevel(6); sound::key(0); sound::music("wave", 6); banner("THE LABORATORY", "Toggle laws of physics on the right.", 2.2); }
  else if (m == Mode::Tutorial) { wave = 1; setLevel(1); lives = 99; sound::music("tutorial"); tutorial::start(startWave); }
  else { wave = 4; setLevel(8); hpMul *= 1.8; state = State::Title; sound::key(0); attract::begin(); }
}
void Game::setLevel(double L) { // everything gets a little faster and tighter, quickly at first, then more and more slowly
  const Difficulty& b = config::difficulty(difficulty); double k = most(0, L - 1), over = most(0, L - double(config::campaign.size())); auto ramp = [&](double by, double slow) { return by * (1 - std::exp(-k / slow)); };
  level = L; enemySpeed = b.espd * (1 + ramp(0.55, 24) + 0.006 * over); fireRate = b.fire * (1 + ramp(0.8, 22) + 0.012 * over); bulletSpeed = b.bspd * (1 + ramp(0.35, 26) + 0.004 * over); hpMul = b.hp * (1 + 0.06 * most(0, L - 5));
  D = b; D.tele *= 1 - ramp(0.16, 28); D.gap *= 1 - ramp(0.14, 28); D.drain *= 1 + ramp(0.25, 28) + 0.003 * over;
}
void Game::ask(Ask a) { state = State::Choice; events::send(a); }
void Game::endRun(const char* how) { if (!running) return; events::send(RunEnding{how}); running = false; }
void Game::gameOver() { state = State::Over; sound::drone(false); sound::crush(false); sound::tempo(1); sound::pan(0); sound::music("over", wave); endRun("dead"); events::send(Ask{Ask::GameOver, "", "", nullptr}); }
void Game::victory() { state = State::Won; sound::music("title"); endRun("win"); events::send(Ask{Ask::Victory, "", "", nullptr}); }
void Game::beginEnding() {
  player.safeT = 1e9; volley::clear(player.x, player.y, 1e5, 0); theme::set({"", "", {34, 28, 18}, {120, 100, 60}, {255, 236, 190}, {255, 220, 150}, {{255, 236, 190}, {255, 207, 74}, WHITE}}, 3);
  banner("THE BOX IS OPEN", "The cat is alive.", 4); post.flashOf(1, 1, 0.9, 0.9); sfx("life"); sound::say("The box is open. The cat is alive.", 2);
  for (int k = 0; k < 8; k++) later(k * 0.26, [k] { fx::ring(player.x, player.y, 20, 300 + k * 120, 1.2, k % 2 ? Hue::gold : Hue::white, 5); });
}

// ----- one frame -----
static void tickTimers(auto& timers, double dt, int run) {
  vector<std::function<void()>> due; std::erase_if(timers, [&](auto& l) { if (l.run != run) return true; if ((l.t -= dt) > 0) return false; due.push_back(std::move(l.fn)); return true; }); for (auto& f : due) f();
}
void Game::frame(double realDt, const Steering& in, bool bot) {
  real = realDt; now += realDt; theme::update(realDt); if (in.split && bot) player.split(); if (in.fold && bot) player.fold();
  if (state != State::Playing && state != State::Title) { frozen(realDt); return; }
  if (countdown > 0) { int was = int(std::ceil(countdown / 0.65)); countdown = most(0, countdown - realDt); if (countdown > 0 && int(std::ceil(countdown / 0.65)) != was) sfx("tick"); sound::update(realDt); frozen(realDt); return; } // 3, 2, 1 after a pause
  if (!bot && state == State::Playing) { // a move that doesn't happen says why. A press that comes too early is lost on purpose: nothing should happen later than its key
    auto did = [](const char* what, bool ok) { if (ok) events::send(MoveDone{what, ""}); else if (*player.why && !(!std::strcmp(what, "dash") && !std::strcmp(player.why, "cool"))) events::send(MoveDone{what, player.why}); };
    if (in.split) did("split", player.split()); if (in.fold) did("fold", player.fold()); if (in.dash) did("dash", player.dash());
  }
  // slow motion comes and goes softly; a hit-stop freezes everything for a blink
  if (slowT > 0) { slowT -= realDt; timeScale += (slowScale - timeScale) * damp(18, realDt); } else timeScale += (1 - timeScale) * damp(6, realDt);
  if (hitStop > 0) hitStop -= realDt;
  bool reading = announce::reading() && state == State::Playing; double dt = reading || hitStop > 0 ? 0 : least(realDt, 1 / 20.0) * timeScale * speedup; // while a card is up the run holds still
  int steps = std::clamp(int(std::ceil(dt / STEP - 1e-6)), 1, std::max(16, int(16 * speedup))); if (dt > 0) for (int s = 0; s < steps; s++) step(dt / steps, in);
  mass::wells(grid::wells); grid::on = settings.gridWarp; grid::update(realDt); moveCamera(realDt); fadePost(realDt); tickTimers(timers, realDt, runId);
  std::erase_if(speech, [&](Speech& s) { return (s.t += realDt) > s.length; }); announce::tick(realDt); cohFlash = most(0, cohFlash - realDt); cardT += realDt; director.howT += realDt; bossSays.t += realDt;
  if (dyingT > 0 && (dyingT -= realDt) <= 0) gameOver();
  sound::update(realDt);
}
void Game::frozen(double realDt) { real = realDt; grid::update(realDt); fadePost(realDt); }

// ----- one step of the world, 1/120 of a second at most -----
void Game::step(double dt, const Steering& in) {
  t += dt; if (mode != Mode::Attract) stats.time += dt;
  double edt = dt * laws::worldTime() * (player.echo > 0 ? 0.5 : 1); // everything but the cats may run slower
  if (!player.dead) target = player.expected();
  fields::begin(); player.update(dt, in); if (boss && !boss->dead && !player.dead) boss->boss->constrain();
  laws::update(dt); holes::update(edt); weather::update(edt); if (mode == Mode::Arcade) director.update(dt); else if (mode == Mode::Attract) attract::update(dt); else if (mode == Mode::Tutorial) tutorial::update(dt);
  sendSpawns(edt); moveEnemies(edt); for (auto& T : triads) enemies::updateTriad(*T, edt);
  volley::moveShots(dt); volley::moveBullets(edt); buckets::build(); collideShots(); if (!player.dead) collideCats();
  updatePickups(dt); if (!blasts.empty()) tickBlasts(dt); std::erase_if(zaps, [&](Zap& z) { return (z.t += dt) > 0.22; }); fx::update(dt);
  if (boss && boss->dead) boss = nullptr;
  enemies.sweep([](Enemy& e) { return e.dead; });
  std::erase_if(triads, [](auto& T) { bool any = false; for (int i = 0; i < 3; i++) any |= T->members[i] || (!T->done && T->regen[i] > 0); return !any; });
}
void Game::sendSpawns(double dt) {
  for (size_t i = spawns.size(); i-- > 0;) {
    if ((spawns[i].t += dt) < spawns[i].length + spawns[i].delay) continue;
    Spawn s = spawns[i]; spawns.erase(spawns.begin() + long(i)); if (s.by && !s.by->dead) summonBy = s.by;
    if (s.what[0] == '@') enemies::spawnSpecial(s.what, s.x, s.y); else add(s.what, s.x, s.y, s.extra);
    summonBy.clear(); fx::burst(s.x, s.y, 10, 140, Hue::white, {.life = 0.35, .size = 3}); grid::impulse(s.x, s.y, 120, 120);
  }
}
void Game::moveEnemies(double edt) {
  bool leaps = laws::on(LawId::planck); static vector<Enemy*> row; row = enemies.list(); // a copy, because enemies can call others while they move
  for (Enemy* p : row) {
    Enemy& e = *p; if (e.dead || !e.id) continue;
    e.flash = most(0, e.flash - edt); e.linkFlash = most(0, e.linkFlash - edt); e.heavy = false; double pace = fields::anySlow ? fields::time(e.x, e.y, Kind::Enemy, &e) : 1, dt = edt * pace; e.frozen = pace == 0;
    if (dt > 0) {
      bool leap = leaps && !e.spawning; auto& L = e.leap; if (leap) { if (!L.on) { L.on = true; L.x = e.x; L.y = e.y; L.t = L.gap = 0.2; } else { e.x = L.x; e.y = L.y; } } // think and move from where it really is
      e.t += dt; if (e.boss) { summonBy = &e; e.boss->update(dt); summonBy.clear(); } else if (e.kind->update) e.kind->update(e, dt); else enemies::step(e, dt);
      if (leap && !e.dead) {
        L.x = e.x; L.y = e.y;
        if ((L.t -= dt) <= 0) { // the body that can be seen jumps to where the real one is
          L.t = L.gap = e.boss ? 0.12 : clamp(36 / most(40, len(e.vx, e.vy)), 0.16, 0.5) * (e.elite ? 0.6 : 1);
          if (L.shown && inView(L.lx, L.ly, 40) && world::dist2(L.lx, L.ly, e.x, e.y) > 64) fx::ring(L.lx, L.ly, e.r * 0.4, e.r * 1.1, 0.16, e.col, 1.4);
          L.lx = e.x; L.ly = e.y; L.shown = true;
        } else if (L.shown) { e.x = L.lx; e.y = L.ly; } else { L.lx = e.x; L.ly = e.y; L.shown = true; }
      }
      if (!e.dead && !e.boss) {
        if (fields::anyAcc) { Body* b = e.rides.get(); Vec o = fields::accel(e.x, e.y, Kind::Enemy, mass::enemy(e, b ? b->drag : e.drag)); double f = b ? dt / std::max(1, b->crew) : dt; (b ? b->vx : e.vx) += o.x * f; (b ? b->vy : e.vy) += o.y * f; } // those that ride on a shared centre: it takes the average of the pulls
        if (fields::anyDrag && !e.rides) { Vec o = fields::drag(e.x, e.y); e.x += o.x * edt; e.y += o.y * edt; }
        if (e.loose > 0) e.loose -= dt;
        Hole* h = fields::anySink && e.loose <= 0 ? fields::swallow(e.x, e.y, Kind::Enemy) : nullptr;
        if (h && e.elite) holes::tear(*h, e, dt); else if (h) { fx::text(e.x, e.y - 14, "spaghettified", Hue::orange, {.size = 12, .serif = true}); holes::feed(*h, e); kill(e, "blackhole"); }
      }
    }
    if (e.boss && !e.dead && e.boss->phase < 3 && e.hp <= e.maxHp * e.boss->phases[e.boss->phase - 1]) bossPhase(e);
  }
}
