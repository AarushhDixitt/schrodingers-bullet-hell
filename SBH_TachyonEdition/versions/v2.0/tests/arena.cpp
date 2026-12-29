// The arena without any menus: for looking at pictures of a run, for trying one thing at a time, and for measuring speed.
//   test-arena --shot a.png --frames 200 --wave 9             plays that many frames, then takes a picture
//   test-arena --law zeno --enemy atom,turret --weather rays   only these, no waves
//   test-arena --boss die --phase 3 --every 120 --shot d.png --frames 600   a boss, and a picture (d-120.png ...) every 120 frames
//   test-arena --hole 60000:-140:-200,55000:140:-200          black holes: mass, and where, from the cat. --bend off draws them flat
//   test-arena --at 60:60                                    where the cat begins
//   test-arena --soak 20000                                    plays waves with everything on, without pictures, looking for crashes
#include "core/files.h"
#include "core/log.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/hud/hud.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/input.h"
#include "space/bullets.h"
#include "space/holes.h"
#include <SDL3/SDL_main.h>
#include <cstdio>

static vector<string> parts(const string& s) { vector<string> out; string w; for (char c : s + ",") if (c == ',') { if (!w.empty()) out.push_back(w); w.clear(); } else w += c; return out; }

int main(int n, char** arg) {
  std::map<string, string> o; for (int i = 1; i + 1 < n; i += 2) o[arg[i] + 2] = arg[i + 1]; auto num = [&](const char* k, double d) { return o.count(k) ? atof(o[k].c_str()) : d; };
  int frames = int(num("frames", 0)), soak = int(num("soak", 0)), every = int(num("every", 0)); double zoom = num("zoom", 1); if (soak) frames = soak; bool alone = o.count("law") || o.count("enemy") || o.count("weather") || o.count("boss") || o.count("hole"); string shot = o["shot"], size = o["size"];
  files::init(); logStart(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); app::Options a; a.w = 1600; a.h = 900; if (!size.empty()) sscanf(size.c_str(), "%dx%d", &a.w, &a.h); a.hidden = frames; a.vsync = !frames; if (!app::start(a)) return 1;
  atlas::start(); GpuCanvas c; c.start(); Post post; post.start(); theme::load(); input::load(); hud::load(); game.init(); screen.set(app::w, app::h, zoom); cam.fit(); RunOptions run; run.variant = variantOf(o.count("variant") ? o["variant"] : "campaign"); game.newRun(Mode::Arcade, int(num("wave", 1)), run); game.unhurt = frames; input::playing = true;
  if (o.count("bend")) settings.bend = o["bend"];
  if (o.count("at")) { sscanf(o["at"].c_str(), "%lf:%lf", &player.x, &player.y); }
  if (alone) { game.mode = Mode::Lab; director = {}; announce::clear(); laws::set(parts(o["law"])); game.setLevel(num("level", 15)); int k = 0; auto list = parts(o["enemy"]); for (auto& e : list) { double an = k++ * TAU / double(list.size()), x = player.x + std::cos(an) * 420, y = player.y + std::sin(an) * 300; if (e[0] == '@') enemies::spawnSpecial(e, x, y); else game.add(e, x, y); } for (auto& w : parts(o["weather"])) weather::start(w); }
  for (auto& s : parts(o["hole"])) { double M = 20, x = 0, y = 0; sscanf(s.c_str(), "%lf:%lf:%lf", &M, &x, &y); if (Hole* h = holes::add(player.x + x, player.y + y, M, {.arrive = 0, .tag = "lab"})) h->born = 1; }
  if (o.count("boss")) { Enemy* e = game.spawnBoss(o["boss"]); if (e) { e->boss->phase = int(num("phase", 1)); if (e->boss->phase > 1) e->hp = e->maxHp * (e->boss->phases[e->boss->phase - 2] - 0.01); e->maxHp *= 20; e->hp *= 20; } }
  auto picture = [&](const string& name, GpuCanvas& c, Post& post, gl::Target& out) {
    gl::resize(out, app::w, app::h, true); double t0 = app::seconds(); game.render(c, post, &out); double took = app::seconds() - t0; int w = app::w, h = app::h; Image img(w, h); gl::into(&out); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data());
    for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; savePng(img, name); return took;
  };
  double world = 0, slowest = 0, build = 0; int most = 0; gl::Target out; for (int f = 0;; f++) {
    if (!app::pump(input::event)) break; double dt = frames ? 1 / 60.0 : app::tick(); screen.set(app::w, app::h, zoom); cam.fit(); input::poll(); Steering s = input::steering();
    if (frames) { s.split = f == 20 || f == 60 || f == 100 || (soak && f % 90 == 0); s.fold = soak && f % 700 == 0; s.mx = std::sin(f * 0.02); s.my = std::cos(f * 0.03); if (announce::reading() && f % 60 == 59) announce::dismiss(); }
    double t0 = app::seconds(); game.frame(dt, s); double t1 = app::seconds(); world += t1 - t0; slowest = std::max(slowest, t1 - t0); most = std::max(most, bullets.n);
    if (soak && f % 2000 == 1999) { std::printf("frame %d: wave %d, level %.0f, %d enemies, %d bullets, %d kills, score %.0f\n", f + 1, game.wave, game.level, int(game.enemies.list().size()), bullets.n, game.stats.kills, game.score); std::fflush(stdout); }
    if (every && (f + 1) % every == 0) { string move = game.boss ? game.boss->boss->moveName : ""; const char* weak = game.boss ? game.bossWindow(*game.boss) : nullptr; std::printf("%d: %s, %d bullets%s%s\n", f + 1, move.c_str(), bullets.n, weak ? ", weak: " : "", weak ? weak : ""); if (!shot.empty()) picture(shot.substr(0, shot.size() - 4) + "-" + std::to_string(f + 1) + ".png", c, post, out); }
    if (!frames) { game.render(c, post, nullptr); app::present(); continue; } if (f + 1 < frames) continue;
    if (!shot.empty() && !every) build = picture(shot, c, post, out);
    std::printf("world %.3f ms (slowest %.2f), most bullets %d, picture %.1f ms, gl error %u\n", world / frames * 1000, slowest * 1000, most, build * 1000, gl::GetError()); break;
  }
  app::stop(); return 0;
}
