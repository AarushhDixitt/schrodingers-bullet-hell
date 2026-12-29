// Four things that make a fight easier to read: the Observer's first gaze, notes that wait for a calm moment, auto-aim on the
// Local Realist, and the corners around the cat a fold will land on.
//   test-clearer            all checks. With a folder as well, it also takes pictures: test-clearer /tmp/pictures
//   test-clearer bell 4 1 [nearest]     how long the autopilot needs for the Local Realist: fights, seed, and the old way to aim
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/rng.h"
#include "draw/atlas.h"
#include "game/attract.h"
#include "game/boss.h"
#include "game/hud/hud.h"
#include "game/laws.h"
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
#include <tuple>

static int wrong = 0; static string folder; static GpuCanvas canvas; static Post post;
static void check(const char* what, bool ok, const string& got = "") { if (!ok) wrong++; std::printf("%s  %s%s\n", ok ? "ok   " : "WRONG", what, got.empty() ? "" : (" (" + got + ")").c_str()); std::fflush(stdout); }
static Enemy& lab(const char* boss) { game.newRun(Mode::Lab); game.state = State::Playing; game.spawns.clear(); return *game.spawnBoss(boss, 0); }
static void picture(const string& name) {
  if (folder.empty()) return; int w = int(screen.w), h = int(screen.h); gl::Target t; gl::resize(t, w, h, true); game.render(canvas, post, &t); gl::into(&t); screens::draw(canvas); canvas.flush();
  Image img(w, h); gl::into(&t); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; files::readOnly = false; savePng(img, folder + "/" + name + ".png"); files::readOnly = true;
}

// ----- the first gaze -----
struct Gaze { double shotAt = 1e9, turn = 0; int measured = 0; };
static vector<Gaze> gazes(int splits, double walk) { // two gazes of one fight, with the cats standing still or walking sideways
  Enemy& b = lab("observer"); vector<Gaze> all; bool was = false; double at = 0; vector<Vec> row; int before = 0;
  for (double t = 0; t < 90 && (all.size() < 2 || was); t += 1 / 120.0) {
    bool is = b.boss->moveName == "The Gaze"; game.lives = 9; player.coh = 100; b.hp = b.maxHp;
    if (is && !was) { all.push_back({}); at = 0; row.clear(); before = game.stats.observed; player.x = b.x - (walk ? 500 : 0); player.y = b.y + 330; while (player.splits < splits) { player.splitCd = 0; if (!player.split()) break; } }
    if (!is) player.safeT = 1; was = is; Steering s; s.mx = is && walk ? (int(at / 2.2) % 2 ? -walk : walk) : 0; volley::clear(0, 0, 1e5, 0); while (bullets.n) bullets.kill(0); game.step(1 / 120.0, s); if (!is) continue;
    at += 1 / 120.0; Gaze& g = all.back(); g.measured = game.stats.observed - before;
    for (int i = 0; i < bullets.n; i++) { g.shotAt = least(g.shotAt, at); row.push_back({at, std::atan2(bullets[i].vy, bullets[i].vx)}); }
  } return all;
}
static double turning(int nth) { // how fast it turns: the cats jump to its other side, and its shots show where it looks
  vector<double> all; for (int tries = 0; tries < 21; tries++) {
    Enemy& b = lab("observer"); int n = 0; bool was = false; double at = 0, first = 0, t0 = 0, last = 0, t1 = 0;
    for (double t = 0; t < 90; t += 1 / 120.0) {
      bool is = b.boss->moveName == "The Gaze"; game.lives = 9; player.safeT = 1; b.hp = b.maxHp; if (is && !was) { n++; at = 0; } if (!is && was && n == nth) break; was = is; at += 1 / 120.0;
      bool left = !is || at < 1.6; player.x = b.x + (left ? -900 : 900); player.y = b.y + 30; player.vx = player.vy = 0; for (auto& c : player.cats) { c.x = player.x; c.y = player.y; } while (bullets.n) bullets.kill(0); game.step(1 / 120.0, {});
      if (is && n == nth && at > 1.7 && at < 3) for (int i = 0; i < bullets.n; i++) { double a = std::atan2(bullets[i].vy, bullets[i].vx); if (!t0) { t0 = at; first = a; } t1 = at; last = a; }
    } if (t1 > t0) all.push_back(std::abs(angDiff(first, last)) / (t1 - t0));
  } std::sort(all.begin(), all.end()); return all.empty() ? 0 : all[all.size() / 2]; // the middle one, because a phase change now and then breaks a gaze off
}

// ----- the Local Realist -----
struct Fight { double time = 0; int open = 0; double window = 0; };
static Fight realist(bool nearest) {
  Enemy& b = lab("bell"); Fight f; bool was = false; double start = game.stats.time;
  while (game.boss && f.time < 600) {
    game.lives = 9; if (announce::reading()) announce::dismiss(); Steering s = attract::pilot(1 / 60.0); if (nearest) { Vec q = b.boss->aimPoint(player.x, player.y); s.how = Steering::Dir; s.held = true; s.ax = q.x - player.x; s.ay = q.y - player.y; }
    game.frame(1 / 60.0, s, true); if (!game.boss) break; bool open = game.boss->boss->window(); f.open += open && !was; was = open; f.time = game.stats.time - start;
  } f.window = game.stats.lastWin; return f;
}

// ----- notes -----
static string shown() { return page::id("toast")->has("on") ? page::id("toast")->words() : ""; }
static void tickFor(double seconds) { for (double t = 0; t < seconds; t += 1 / 60.0) screens::tick(1 / 60.0); }
static void phase(Director::Phase p, double t) { director.phase = p; director.t = t; }

int main(int count, char** words) {
  bool bell = count > 1 && string(words[1]) == "bell"; if (count > 1 && !bell) folder = words[1];
  files::init(); files::readOnly = true; logStart(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  if (bell) {
    theme::load(); game.init(); cabinet::load(); save::load(); screen.set(1280, 720, 1); cam.fit(); int n = count > 2 ? atoi(words[2]) : 4; for (int k = 0; k < (count > 3 ? atoi(words[3]) : 0) * 1000; k++) rnd();
    for (int k = 0; k < n; k++) { Fight f = realist(count > 4); std::printf("%.0f s, armour down %d times, %.0f%% of the damage then\n", f.time, f.open, 100 * f.window); std::fflush(stdout); } jobs::stop(); return 0;
  }
  app::Options o; o.w = 1280; o.h = 720; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1; atlas::start(); canvas.start(); post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(1280, 720, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();

  { auto g = gazes(4, 0); check("the first gaze only looks for 1.5 s, a later one for 0.6", g.size() == 2 && g[0].shotAt >= 1.45 && g[0].shotAt < 1.9 && g[1].shotAt >= 0.55 && g[1].shotAt < 0.9, str("%.2f and %.2f s", g[0].shotAt, g[1].shotAt)); }
  { int n[2][2] = {}; for (int k = 0; k < 40; k++) for (int walk : {0, 1}) { auto g = gazes(4, walk); for (size_t i = 0; i < 2 && i < g.size(); i++) n[walk][i] += g[i].measured; } // chance decides a lot in one fight, so forty of them
    check("standing still, both measure you", n[0][0] > 8 && n[0][1] > 20, str("%d and %d times in 40 fights", n[0][0], n[0][1])); check("walking sideways helps in the first one, far less in the next", n[1][0] * 2 < n[1][1] && n[1][0] <= n[0][0], str("%d and %d times", n[1][0], n[1][1])); }
  { double a = turning(1), b = turning(2); check("the first turns at half the speed", std::abs(a - 0.42) < 0.1 && std::abs(b - 0.85) < 0.16, str("%.2f and %.2f rad/s", a, b)); }

  { Enemy& b = lab("bell"); auto aim = [&](double x) { return b.boss->autoAim(x, 1200); }; Vec a = aim(b.x - 400); int side = a.x > b.x; for (double dy = -40; dy < 120; dy += 10) b.boss->hit(b.x + (side ? 420 : -420), b.y + dy); Vec c = aim(b.x - 400); check("auto-aim goes to the other detector after a hit", (c.x > b.x) != (side != 0), str("%.0f, then %.0f beside its middle", a.x - b.x, c.x - b.x)); }

  save::d["ach"] = Json::object(); screens::play({Mode::Arcade, 2, {.difficulty = "graduate"}}); game.state = State::Playing; screens::hideAll(); screens::hushToasts(); announce::clear(); game.spawns.clear(); director.has = true;
  phase(Director::Fight, 5); note("", "A tip."); papers::unlock("first"); papers::unlock("perfect1"); papers::unlock("quick"); medals::note(2, "For a test."); tickFor(3); check("notes wait while you fight", shown().empty(), shown());
  game.state = State::Paused; tickFor(1); check("and while the game is paused", shown().empty(), shown()); game.state = State::Playing;
  phase(Director::Clear, 0); tickFor(0.1); string s = shown(); check("then they come together, the publications in one line", s.find("A tip.") != string::npos && s.find("Published: ") != string::npos && s.find(" and ") != string::npos && s.find("2 medals") != string::npos && page::id("toast")->all("p").size() == 3 && page::id("toast")->all("p")[2]->words() == "2 medals. For a test.", s); picture("notes");
  double lasts = 0; while (!shown().empty() && lasts < 20) { tickFor(1 / 60.0); lasts += 1 / 60.0; } check("and are gone 1.5 s after the next fight begins", std::abs(lasts - 6.4) < 0.2, str("%.1f s", lasts));
  phase(Director::BossIntro, 2); note("", "Too late."); tickFor(1); bool late = shown().empty(); phase(Director::BossIntro, 0.3); tickFor(1); check("before a boss there is time only at the start", late && !shown().empty(), shown()); screens::hushToasts();
  phase(Director::Fight, 5); note("", "An old tip."); events::send(Note{"Published: X", "x", 4.2, "ach", "X", 1, 0}); screens::hushToasts(screens::Keep::Papers); phase(Director::Clear, 0); tickFor(1); s = shown(); check("a new run keeps publications and forgets tips", s.find("Published: X") != string::npos && s.find("old") == string::npos, s); screens::hushToasts();
  screens::toast("At once."); check("an answer to a press never waits", shown() == "At once.", shown()); screens::hushToasts(); check("the report knows this run's publications", game.stats.pubs.size() == 3, join(game.stats.pubs, ", "));

  { game.newRun(Mode::Lab); game.state = State::Playing; player.safeT = 1e9; for (int k = 0; k < 2; k++) { player.splitCd = 0; player.coh = 100; player.split(); } for (int k = 0; k < 120; k++) game.step(1 / 120.0, {}); Steering go; go.mx = 1; bool same = true; int n = 0;
    for (int k = 0; k < 60; k++) { go.mx = std::cos(k * 0.7); go.my = std::sin(k * 0.7); player.splitCd = 0; player.coh = 100; if (player.splits < 2) player.split(); for (int j = 0; j < 40; j++) game.step(1 / 120.0, go); const Cat* on; Vec at = player.landing(&on); player.foldCd = 0; if (!player.fold()) continue; n++; same &= on && player.foldTo.x == at.x && player.foldTo.y == at.y; for (int j = 0; j < 60; j++) game.step(1 / 120.0, go); }
    check("a fold goes where the corners are", same && n > 40, str("%d folds", n)); }
  if (!folder.empty()) { game.newRun(Mode::Lab); game.state = State::Playing; announce::clear(); for (int k = 0; k < 2; k++) { player.splitCd = 0; player.coh = 100; player.split(); } Steering go; for (auto [name, x] : {std::pair<const char*, double>{"marker", 1}, {"marker-middle", 0}}) { go.mx = x; for (int k = 0; k < 90; k++) { player.coh = 100; game.frame(1 / 60.0, go, false); picture("tmp"); } picture(name); }
    go.focus = true; for (int k = 0; k < 60; k++) { player.coh = 100; game.frame(1 / 60.0, go, false); } picture("focus"); screens::toTitle(); for (auto [w, h] : {std::pair<int, int>{1632, 1349}, {1500, 1000}, {1280, 720}}) { screen.set(w, h, 1); cam.fit(); for (int k = 0; k < 40; k++) { game.frame(1 / 60.0, attract::pilot(1 / 60.0), true); screens::tick(1 / 60.0); } picture(str("title-%d", w)); } screen.set(1280, 720, 1); cam.fit(); }
  if (!folder.empty()) for (auto [name, w, h] : {std::tuple<const char*, int, int>{"upright", 430, 932}, {"sideways", 932, 430}}) { // the same notes on a phone
    input::touch = true; screen.set(w, h, 1); cam.fit(); screens::play({Mode::Arcade, 2, {.difficulty = "graduate"}}); game.state = State::Playing; screens::hideAll(); announce::clear(); game.spawns.clear(); phase(Director::Fight, 5); note("", "Hold to sprint (drains coherence). Tap to dash."); note("Medal", "Wave 10 of Endless cleared on Graduate."); for (const char* p : {"First light", "Clean collapse"}) events::send(Note{string("Published: ") + p, "x", 4.2, "ach", p, 40, 1});
    for (int k = 0; k < 20; k++) game.frame(1 / 60.0, {}, false); phase(Director::Clear, 0); tickFor(0.6); std::printf("%s: %d together\n", name, int(std::max<size_t>(1, page::id("toast")->all("p").size()))); picture(name);
  }
  std::printf("%s\n", wrong ? str("%d WRONG", wrong).c_str() : "all as it should be"); sound::stop(); jobs::stop(); app::stop(); return wrong ? 1 : 0;
}
