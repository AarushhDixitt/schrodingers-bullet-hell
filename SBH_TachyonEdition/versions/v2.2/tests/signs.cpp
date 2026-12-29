// The signs that say what comes next: Maxwell's memory as lights, dots where the Oscillator's bullets come back, dashes ahead
// of the three suns, and drones in Many-Worlds that look like the cats you lost.
//   test-signs [folder for pictures]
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
#include <map>

static int wrong = 0; static string folder; static GpuCanvas canvas; static Post post;
static void check(const char* what, bool ok, const string& got = "") { if (!ok) wrong++; std::printf("%s  %s%s\n", ok ? "ok   " : "WRONG", what, got.empty() ? "" : (" (" + got + ")").c_str()); std::fflush(stdout); }
static Enemy& lab(const char* boss) { game.newRun(Mode::Lab); game.state = State::Playing; game.spawns.clear(); announce::clear(); screens::hideAll(); return *game.spawnBoss(boss, 0); }
static void picture(const string& name) {
  if (folder.empty()) return; screens::hideAll(); screens::tick(1 / 60.0); int w = int(screen.w), h = int(screen.h); gl::Target t; gl::resize(t, w, h, true); game.render(canvas, post, &t); gl::into(&t); screens::draw(canvas); canvas.flush();
  Image img(w, h); gl::into(&t); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; files::readOnly = false; savePng(img, folder + "/" + name + ".png"); files::readOnly = true;
}

static void step(Enemy& b, const Steering& s = {}) { game.lives = 9; player.safeT = 1; b.hp = b.maxHp; if (announce::reading()) announce::dismiss(); game.step(1 / 120.0, s); }

static void live(double more = 0) { static bool first = true; for (double t = first ? -4.5 : -0.5 - more; t < 0; t += 1 / 60.0) { player.safeT = 1; if (announce::reading()) announce::dismiss(); game.frame(1 / 60.0, {}, true); game.render(canvas, post, nullptr); } first = false; } // the picture needs a moment of real time to look as it does while you play
static void suns() { // are they where the dashes said, 0.45 and 0.9 s later?
  std::map<string, std::array<double, 4>> all; struct Said { double t; string move; vector<Vec> where[2]; }; vector<Said> said; int shots = 0;
  for (int level = 1; level <= 3; level++) {
    Enemy& b = lab("threebody"); b.boss->phase = level; said.clear(); double next = 0;
    for (double t = 0; t < 70; t += 1 / 120.0) {
      b.boss->phase = level; step(b); string m = b.boss->moveName; auto is = b.boss->expects(0);
      std::erase_if(said, [&](Said& s) { if (s.move != m) return true; for (int k : {0, 1}) if (std::abs(t - s.t - 0.45 * (k + 1)) < 1 / 240.0) for (size_t i = 0; i < 3; i++) if (s.where[k][i].x >= 0) { auto& a = all[m]; double d = len(is[i].x - s.where[k][i].x, is[i].y - s.where[k][i].y); a[size_t(k)] += d; a[size_t(k) + 2]++; } return t - s.t > 1; });
      if (t >= next) { next = t + 0.3; said.push_back({t, m, {b.boss->expects(0.45), b.boss->expects(0.9)}}); }
      if (level == 1 && !folder.empty() && shots < 3 && t > 3.0 + shots * 9) { player.x = W / 2; player.y = H - 160; live(); picture("suns-" + std::to_string(shots++)); }
    }
  }
  for (auto& [m, a] : all) { double e0 = a[0] / most(1, a[2]), e1 = a[1] / most(1, a[3]); check(("suns, " + m).c_str(), e0 < 25 && e1 < 60, str("%.0f units off after 0.45 s, %.0f after 0.9 s, %.0f times", e0, e1, a[2])); }
}
static void dots() { // when a ring has closed, are the bullets there?
  Enemy& b = lab("oscillator"); std::map<string, std::array<double, 3>> all; int shots = 0; size_t top = 0; vector<vector<Vec>> before;
  for (double t = 0; t < 80; t += 1 / 120.0) {
    step(b); before.push_back(b.boss->expects(1)); top = std::max(top, before.back().size()); string m = b.boss->moveName;
    for (Vec h : b.boss->expects(1 / 60.0)) { double d = 0; int n = 0; for (int i = 0; i < bullets.n; i++) if (bullets[i].spring && bullets[i].cx == float(h.x) && bullets[i].cy == float(h.y)) { d += len(bullets[i].x - h.x, bullets[i].y - h.y); n++; }
      auto& a = all["all"]; a[0] += n ? d / n : 0; a[1]++; size_t ago = before.size() > 100 ? before.size() - 100 : 0; for (Vec q : before[ago]) if (q.x == h.x && q.y == h.y) { a[2]++; goto was; } was:; }
    if (!folder.empty() && shots < 4 && t > 5 + shots * 7 && before.back().size() >= 1) { live(); picture("dots-" + std::to_string(shots++)); }
  }
  auto& a = all["all"]; check("bullets are at their dot when the ring closes", a[1] > 20 && a[0] / a[1] < 25, str("%.0f units away, %.0f times", a[0] / a[1], a[1])); check("and the dot was there long before", a[2] > 0.9 * a[1], str("%.0f of %.0f", a[2], a[1])); check("never many dots at once", top <= 7, std::to_string(top));
}
static void lights() {
  Enemy& b = lab("maxwell"); bool was = false; int shots = 0; double t = 0; for (; t < 60; t += 1 / 120.0) {
    step(b); bool weak = b.boss->window(); double due[] = {3, 9}; if (!folder.empty() && shots < 2 && t > due[shots]) { live(); picture("lights-" + std::to_string(shots++)); }
    if (weak && !was) { for (int k = 0; k < 150; k++) step(b); if (!folder.empty()) { live(0.1); picture("lights-forgetting"); } break; } was = weak;
  } check("the memory fills and is wiped", t < 60, str("after %.0f s", t));
}
static void drones() {
  game.newRun(Mode::Arcade, 1, {.difficulty = "graduate"}); run::choose("mw"); game.state = State::Playing; game.spawns.clear(); announce::clear(); for (int k = 0; k < 2; k++) { player.splitCd = 0; player.coh = 100; player.split(); } for (int k = 0; k < 90; k++) { player.safeT = 1; game.step(1 / 120.0, {}); }
  Cat gone = player.cats[1]; player.vanish(gone, true, "bullet"); player.vanish(player.cats[2], false); player.vanish(player.cats[3], false); check("a lost cat stays, with its name and colour", player.drones() == 3 && player.ghosts[0].name == gone.name && player.ghosts[0].hue == Player::hue(gone) && player.ghosts[0].id == gone.bits); player.ghosts[1].vet = true;
  auto shoot = [](const char* name) { if (folder.empty()) return; picture(name); }; for (int k = 0; k < 20; k++) { player.safeT = 1; game.frame(1 / 60.0, {}, false); } shoot("drones-named"); for (int k = 0; k < 200; k++) { player.safeT = 1; game.frame(1 / 60.0, {}, false); } shoot("drones");
}

int main(int count, char** words) {
  if (count > 1) folder = words[1];
  files::init(); files::readOnly = true; logStart(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  app::Options o; o.w = 1280; o.h = 720; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1; atlas::start(); canvas.start(); post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(1280, 720, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();
  suns(); dots(); lights(); drones();
  std::printf("%s\n", wrong ? str("%d WRONG", wrong).c_str() : "all as it should be"); sound::stop(); jobs::stop(); app::stop(); return wrong ? 1 : 0;
}
