// The Three-Body Problem: do its suns really follow Newton, are the set pieces fair, and does nothing jump or leave the arena?
#include "core/files.h"
#include "core/rng.h"
#include "game/boss.h"
#include "game/bosses/suns.h"
#include "game/enemy.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/cabinet.h"
#include "meta/save.h"
#include "meta/settings.h"
#include <cstdio>
#include <set>

using suns::Three;
static int wrong = 0;
static void check(const char* what, bool ok, const string& got = "") { if (!ok) wrong++; std::printf("%s  %s (%s)\n", ok ? "ok   " : "WRONG", what, got.c_str()); std::fflush(stdout); }
static void fly(Three& s, double dt) { suns::fly({&s[0], &s[1], &s[2]}, dt); }
static double gap(const Three& s, size_t i, size_t j) { return len(s[i].x - s[j].x, s[i].y - s[j].y); }
static double closest(const Three& s) { return least(gap(s, 0, 1), least(gap(s, 0, 2), gap(s, 1, 2))); }
static Enemy& lab() { game.newRun(Mode::Lab, 1, {.difficulty = "graduate"}); game.state = State::Playing; game.spawns.clear(); game.enemies.clear(); laws::clear(); weather::clear(); weather::next = 1e9; return *game.spawnBoss("threebody"); }

int main() {
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); save::load(); screen.set(1280, 720, 1); cam.fit(); const double dt = 1 / 60.0;
  { Three s = suns::sling(); double e0 = suns::energy(s), near = 1e9; for (int i = 0; i < 180; i++) { fly(s, dt); near = least(near, closest(s)); } double px = 0, py = 0; for (auto& o : s) { px += o.vx; py += o.vy; }
    check("energy and momentum last through a slingshot", std::fabs(suns::energy(s) / e0 - 1) < 0.02 && len(px, py) < 1, str("%.4f of it, momentum %.3f", suns::energy(s) / e0, len(px, py))); check("the slingshot is a close pass, and the two don't touch", near > 60 && near < 90, str("%.0f apart", near)); }
  { Three s = suns::eight()[0], was = s; for (int i = 0; i < 240; i++) fly(s, suns::round() / 240); double off = 0; for (size_t i = 0; i < 3; i++) off = most(off, len(s[i].x - was[i].x, s[i].y - was[i].y)); check("the figure-eight comes back to where it began, by gravity alone", off < 3, str("%.2f units off after %.1f s", off, suns::round())); }
  { Three s = suns::line(0.4); double off = 0, L = gap(s, 0, 2); for (int i = 0; i < 360; i++) { fly(s, dt); double a = std::atan2(s[2].y - s[0].y, s[2].x - s[0].x); off = most(off, most(std::fabs(std::sin(a) * (s[1].x - s[0].x) - std::cos(a) * (s[1].y - s[0].y)), std::fabs(gap(s, 0, 2) - L))); } check("three in a line stay in a line for six seconds", off < 1, str("%.3f units off", off)); }
  { // four minutes of it, with a cat that never moves. The slingshot's sun has to come to it, and the fight can't get stuck
    Enemy* b = &lab(); double fastest = 0, open = 0, n = 0; int outside = 0, passes = 0, throws = 0; double nearest = 1e9; std::set<string> seen; auto last = b->boss->bodies(); Vec spots[] = {{300, 300}, {1900, 1100}, {1100, 1250}, {1900, 200}, {500, 900}}; string was;
    for (int i = 0; i < 60 * 240; i++) {
      b->hp = b->maxHp * (i < 7200 ? 0.9 : 0.2); Vec p = spots[throws % 5]; player.x = p.x; player.y = p.y; player.vx = player.vy = 0; player.safeT = 1e9; player.coh = 100; game.step(dt, {}); auto now = b->boss->bodies(); const string& name = b->boss->moveName; seen.insert(name);
      if (was == "Slingshot" && name != was) { throws++; passes += nearest < 60; nearest = 1e9; } was = name;
      for (size_t k = 0; k < 3; k++) { fastest = most(fastest, len(now[k].x - last[k].x, now[k].y - last[k].y) / dt); outside += now[k].x < 89 || now[k].x > W - 89 || now[k].y < 89 || now[k].y > H - 89; if (name == "Slingshot") nearest = least(nearest, len(now[k].x - p.x, now[k].y - p.y)); }
      last = now; n++; open += b->boss->window() != nullptr;
    }
    string all; for (auto& s : seen) all += (all.empty() ? "" : ", ") + s;
    check("no sun jumps, and none leaves the arena, in four minutes", fastest < 2400 && !outside, str("at most %.0f a second", fastest)); check("they are weak between 35 and 65% of the time", open / n > 0.35 && open / n < 0.65, str("%.0f%%", open / n * 100));
    check("the thrown sun flies through where the cat is", throws > 3 && passes >= throws - 1, str("%d of %d", passes, throws)); check("every attack is used", seen.size() >= 6, all);
  }
  std::printf(wrong ? "%d WRONG\n" : "all as it should be\n", wrong); return wrong != 0;
}
