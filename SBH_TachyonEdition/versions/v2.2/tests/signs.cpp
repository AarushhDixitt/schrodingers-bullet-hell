// The signs that say what comes next: Maxwell's memory as lights, dots where the Oscillator's bullets come back,
// and drones in Many-Worlds that look like the cats you lost.
//   test-signs [folder for pictures]
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/rng.h"
#include "draw/atlas.h"
#include "draw/soft.h"
#include "game/attract.h"
#include "game/boss.h"
#include "game/bosses/demon.h"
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
#include "space/mass.h"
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
static void dots() { // when a ring has closed, are the bullets there?
  Enemy& b = lab("oscillator"); std::map<string, std::array<double, 3>> all; int shots = 0; size_t top = 0; vector<vector<Vec>> before;
  for (double t = 0; t < 80; t += 1 / 120.0) {
    step(b); before.push_back(b.boss->expects(1)); top = std::max(top, before.back().size()); string m = b.boss->moveName;
    for (Vec h : b.boss->expects(1 / 60.0)) { double d = 0; int n = 0; for (int i = 0; i < bullets.n; i++) if (bullets[i].spring && bullets[i].cx == float(h.x) && bullets[i].cy == float(h.y)) { d += len(bullets[i].x - h.x, bullets[i].y - h.y); n++; }
      auto& a = all["all"]; a[0] += n ? d / n : 0; a[1]++; size_t ago = before.size() > 100 ? before.size() - 100 : 0; for (Vec q : before[ago]) if (q.x == h.x && q.y == h.y) { a[2]++; goto was; } was:; }
    if (!folder.empty() && shots < 4 && t > 5 + shots * 7 && before.back().size() >= 1) { live(); picture("dots-" + std::to_string(shots++)); }
  }
  auto& a = all["all"]; check("bullets are at their dot when the ring closes", a[1] > 20 && a[0] / a[1] < 25, str("%.0f units away, %.0f times", a[0] / a[1], a[1])); check("and the dot was there long before", a[2] > 0.9 * a[1], str("%.0f of %.0f", a[2], a[1])); check("never many dots at once", top <= 7, std::to_string(top));
  bullets.n = 0; for (int again = 0; again < 3; again++) for (double x = 50; x < W - 40; x += 66) volley::fire(x, 700, 0, 90, {.life = 6.5, .cx = float(x), .cy = 700, .spring = 7}); auto stay = b.boss->expects(9); check("a cat that stands still gets no line of dots from the Travelling Wave", stay.empty(), std::to_string(stay.size())); bullets.n = 0;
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

static void demon() { // Maxwell's Demon is a puppet: is it where it is drawn, and does it behave?
  Enemy& b = lab("maxwell"); Boss& m = *b.boss; for (int i = 0; i < 240; i++) step(b); auto at = [&](double x, double y) { return m.hit(b.x + x, b.y + y) > 0; }; int s = player.x > b.x ? 1 : -1;
  check("shots hit its head, its trunk and its legs", at(s * 26, 0) && at(s * 38, 60) && at(s * 20, 105), str("%d %d %d", at(s * 26, 0), at(s * 38, 60), at(s * 20, 105))); check("not the air around it, nor its lights", !at(-s * 60, 40) && !at(s * 90, -30) && !at(0, -110) && !at(0, 190));
  check("only its head hurts the cat", m.touches(b.x + s * 26, b.y, 4) && !m.touches(b.x + s * 40, b.y + 80, 4));
  double low = 0, high = 1e9; for (int i = 0; i < 2400; i++) { player.y = i < 1200 ? H - 20 : 20; step(b); low = most(low, b.y); high = least(high, b.y); } check("it stays high enough for its feet", low <= H - 215 + 0.01 && high >= 159.9, str("%.0f to %.0f of %.0f", high, low, double(H)));
  DemonPuppet p(500); int spins = 0; double before = 0, longest = 0, now = 0; for (double t = 0; t < 120; t += 1 / 120.0) { p.step(1 / 120.0, 500 + 60 * std::sin(t), 300, 500, DemonPuppet::Work); double k = p.twirling(); spins += k > 0 && before == 0; now = k > 0 ? now + 1 / 120.0 : 0; longest = most(longest, now); before = k; }
  check("it twirls its fork now and then, not all the time", spins >= 11 && spins <= 21 && longest < 1.3, str("%d times in two minutes, %.1f s each", spins, longest));
  int bad = 0; for (auto mode : {DemonPuppet::Aims, DemonPuppet::Dizzy}) for (double t = 0; t < 20; t += 1 / 120.0) { p.step(1 / 120.0, 500, 300, 500, mode); bad += t > 1 && p.twirling() > 0; } check("never while it shoots or erases", !bad);
  double l = 1e9, r = -1e9; for (double t = 0; t < 8; t += 1 / 120.0) { p.step(1 / 120.0, 500, 300, 500, DemonPuppet::Dizzy); l = least(l, p.head().x); r = most(r, p.head().x); } check("dizzy, it swings a little", r - l > 12 && r - l < 45, str("its head by %.0f", r - l));
  DemonPuppet q(500); double a = 0, z = 0; for (double t = 0; t < 1; t += 1 / 120.0) q.step(1 / 120.0, 500, 300, 500, DemonPuppet::Work); a = q.head().y; q.step(1 / 120.0, 1200, 300, 500, DemonPuppet::Work); z = q.head().y; check("carried across the arena it doesn't stretch", z - a > 600, str("%.0f", z - a));
  if (folder.empty()) return; { SoftCanvas c(1000, 250), away(250, 250); c.fillStyle = hex(0x0c0817); c.fillRect(0, 0, 1000, 250); away.translate(125, 125); int n = 0; for (double t = 0; t < 7.6; t += 1 / 60.0) { bool due = false; for (double d : {1.0, 3.0, 5.0, 7.4}) due |= std::abs(t - d) < 1 / 121.0; if (!due) { m.icon(away, t); continue; } c.save(); c.translate(125 + 250 * n++, 125); m.icon(c, t); c.restore(); } files::readOnly = false; savePng(c.img, folder + "/guide.png"); files::readOnly = true; }
  Enemy& e = lab("maxwell"); int k = 0; for (double t = 0; t < 40 && k < 12; t += 1 / 120.0) { player.y = 700 + 380 * std::sin(t * 0.8); step(e); if (t > 1 + k * 2.4) { player.x = W / 2 + 330; live(); picture("demon-" + std::to_string(k++)); } }
}

int main(int count, char** words) {
  if (count > 1) folder = words[1];
  files::init(); files::readOnly = true; logStart(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  app::Options o; o.w = 1280; o.h = 720; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1; atlas::start(); canvas.start(); post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(1280, 720, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();
  { Enemy& b = lab("threebody"); for (int i = 0; i < 600; i++) step(b); vector<Well> out; mass::wells(out); auto suns = b.boss->bodies(); int found = 0; bool middle = false; for (auto& w : out) { for (Vec s : suns) found += w.x == s.x && w.y == s.y; middle |= w.x == b.x && w.y == b.y; }
    check("three suns, three dents, and none in the empty middle", suns.size() == 3 && found == 3 && !middle, str("%d under suns", found)); live(1); picture("suns"); }
  dots(); lights(); demon(); drones();
  std::printf("%s\n", wrong ? str("%d WRONG", wrong).c_str() : "all as it should be"); sound::stop(); jobs::stop(); app::stop(); return wrong ? 1 : 0;
}
