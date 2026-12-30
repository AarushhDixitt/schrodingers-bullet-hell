// The most the Laboratory can hold: 256 cats with every power-up, many black holes, elites, and laws that come and go. Looks
// for places that stop being numbers and for steps that take too long.   test-crowd 1 6000 [law law ...]   seed, pictures
#include "core/files.h"
#include "core/log.h"
#include "core/rng.h"
#include "draw/atlas.h"
#include "game/attract.h"
#include "game/enemy.h"
#include "game/hud/hud.h"
#include "game/laws.h"
#include "game/weather.h"
#include "look/art.h"
#include "look/cats.h"
#include "meta/cabinet.h"
#include "look/theme.h"
#include "meta/progress.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "space/bullets.h"
#include "space/holes.h"
#include <cstdio>
#include <SDL3/SDL_main.h>

int main(int count, char** words) {
  unsigned seed = count > 1 ? unsigned(atoi(words[1])) : 1; int pictures = count > 2 ? atoi(words[2]) : 6000; std::srand(seed); looks() = Rng(seed);
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); papers::load(); save::load(); screen.set(1280, 720, 1); cam.fit();
  game.newRun(Mode::Lab); for (int i = 3; i < count; i++) laws::toggle(words[i]); auto roll = [](int n) { return std::rand() % n; }; auto all = enemies::elites(), laws = laws::ids(); double slowest = 0, sum = 0; int most_ = 0, bad = 0, steps = 0; size_t holes = 0;
  auto odd = [](double a, double b = 0, double c = 0, double d = 0) { return !std::isfinite(a + b + c + d); };
  for (int f = 0; f < pictures && !bad; f++) {
    if (roll(25) == 0 && holes::list.size() < 24) holes::spawn({.cls = roll(4), .tag = "lab"}); if (roll(40) == 0) game.queue(all[size_t(roll(int(all.size())))], rnd(200, 2000), rnd(200, 1300)); if (roll(900) == 0) weather::start(weather::ids()[size_t(roll(int(weather::ids().size())))]);
    if (count < 4 && roll(600) == 0) laws::toggle(laws[size_t(roll(int(laws.size())))]);
    player.boost = player.pierce = player.fridge = player.kick = player.echo = 10; player.boostQ = 4; player.coh = cfg.coh.max; game.lives = 9; game.unhurt = roll(4) > 0;
    Steering hands = attract::pilot(1 / 60.0); hands.split = roll(20) == 0; hands.fold = roll(1500) == 0; hands.dash = roll(60) == 0; double t0 = app::seconds(); game.frame(1 / 60.0, hands, false); double t = app::seconds() - t0; sum += t; steps++; slowest = most(slowest, t); most_ = std::max(most_, player.n()); holes = std::max(holes, holes::list.size());
    auto say = [&](const char* what) { std::printf("%d: %s is not a number. %d cats, %zu holes, laws:", f, what, player.n(), holes::list.size()); for (auto* l : laws::active) std::printf(" %s", l->id.c_str()); std::printf("\n"); bad++; };
    if (odd(player.x, player.y, player.vx, player.vy)) say("the player"); if (odd(cam.x, cam.y, cam.zoom, cam.rot) || odd(cam.shakeX, cam.shakeY)) say("the camera"); for (auto& c : player.cats) if (odd(c.x, c.y, c.weight())) { say("a cat"); break; } for (auto& h : holes::list) if (odd(h->x, h->y, h->vx, h->M)) { say("a hole"); break; } for (Enemy* e : game.enemies.list()) if (odd(e->x, e->y, e->vx, e->hp)) { say(("enemy " + e->kind->id).c_str()); break; } for (int i = 0; i < bullets.n; i++) if (odd(bullets[i].x, bullets[i].y, bullets[i].vx, bullets[i].vy)) { say("a bullet"); break; }
  }
  std::printf("seed %u: most cats %d, most holes %zu, a step takes %.2f ms, at most %.1f ms: %s\n", seed, most_, holes, sum / std::max(1, steps) * 1000, slowest * 1000, bad ? "WRONG" : "fine"); return bad;
}
