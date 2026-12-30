// The one-page paper about a run and the obituary of a cat that didn't die: does every kind of run get whole sentences?
//   test-paper [folder for pictures]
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
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/notes.h"
#include "meta/paper.h"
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
static void picture(const string& name) {
  if (folder.empty()) return; for (int k = 0; k < 30; k++) { screens::tick(1 / 60.0); game.frame(1 / 60.0, {}, false); } int w = int(screen.w), h = int(screen.h); gl::Target t; gl::resize(t, w, h, true); game.render(canvas, post, &t); gl::into(&t); screens::draw(canvas); canvas.flush();
  Image img(w, h); gl::into(&t); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; files::readOnly = false; savePng(img, folder + "/" + name + ".png"); files::readOnly = true;
}
struct Run { const char* name; bool won; int wave, cats, splits, folds, perfect, lost, survived, kills, bosses, deaths, grazes; double seconds, luck; const char* cause; };
static const Run RUNS[] = {
  {"nothing", false, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 14, 0, "bullet"}, {"short", false, 2, 2, 1, 0, 0, 1, 1, 9, 0, 1, 3, 71, 0.5, "electron"}, {"usual", false, 14, 16, 61, 44, 6, 23, 31, 412, 3, 3, 188, 1130, 0.81, "The Celestial Die"},
  {"long", false, 37, 256, 240, 198, 70, 310, 160, 2900, 9, 5, 2210, 5200, 0.94, "spaghettified"}, {"won", true, 40, 32, 130, 99, 22, 54, 77, 1530, 10, 2, 640, 3125, 0.88, "laser"}, {"won alone", true, 40, 1, 0, 0, 0, 0, 0, 1200, 10, 0, 8, 2900, 0, ""}};
static void set(const Run& r) {
  game.newRun(Mode::Arcade, 1, {.difficulty = "graduate"}); director.has = true; game.wave = r.wave; game.lives = r.won ? 2 : 0; game.score = 84210 * r.wave; auto& S = game.stats; S.maxCats = r.cats; S.splits = r.splits; S.folds = r.folds; S.perfect = r.perfect; S.survived = r.survived; S.kills = r.kills; S.bossKills = r.bosses; S.deaths = r.deaths; S.grazes = r.grazes; S.time = r.seconds; S.lastCause = r.cause; S.lastCat = "Dr. Pickle"; S.log10p = -r.survived * 0.21; S.catsLost = r.lost; if (*r.cause) S.causes[r.cause] = 1;
  for (int k = 0; k < std::min(300, r.lost); k++) S.lost.push_back({lineage::name(), k % 3 ? "bullet" : "laser", 1 + k * r.wave / 310}); if (r.luck > 0) { S.lucky.p = r.luck; S.lucky.n = 4; S.lucky.wave = std::max(1, r.wave - 2); S.lucky.cause = "laser"; }
}
static void whole(const string& what, const string& s, size_t least = 1) { if (s.size() < least || s.find_first_of("{}_") != string::npos || s.find("  ") != string::npos || s.find("..") != string::npos) check(what.c_str(), false, s); }

int main(int count, char** words) {
  if (count > 1) folder = words[1];
  files::init(); files::readOnly = true; logStart(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  app::Options o; o.w = 1280; o.h = 720; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1; atlas::start(); canvas.start(); post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(1280, 720, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();
  size_t least = 99, most_ = 0, longest = 0; for (int k = 0; k < 300; k++) for (auto& r : RUNS) {
    set(r); paper::write(r.won, "A title", "Dr. Pickle", screens::causeText(r.cause)); auto& P = paper::sheet; for (auto& p : P.parts) whole(string(r.name) + ", " + p.id, p.text, 20); for (auto& c : P.comments) whole(string(r.name) + ", Reviewer 2", c, 8); for (auto& a : P.refs) whole("references", a, 8); whole("verdict", P.verdict, 5); size_t all = 0; for (auto& p : P.parts) all += p.text.size(); longest = std::max(longest, all);
    least = std::min(least, P.comments.size()); most_ = std::max(most_, P.comments.size()); if (r.won) whole("obituary", paper::alive(), 60); if (!k) { std::printf("--- %s\n", r.name); for (auto& p : P.parts) std::printf("%s: %s\n", p.head.c_str(), p.text.c_str()); for (auto& c : P.comments) std::printf("  R2: %s\n", c.c_str()); std::printf("  %s\n", P.verdict.c_str()); if (r.won) std::printf("%s\n", paper::alive().c_str()); }
  } check("every run gets four remarks", least == 4 && most_ == 4); std::printf("longest: %d letters\n", int(longest));
  struct Size { const char* name; int w, h; bool touch; }; const Size sizes[] = {{"wide", 1280, 720, false}, {"big", 1920, 1080, false}, {"upright", 428, 926, true}, {"sideways", 926, 428, true}};
  for (auto& z : sizes) { input::touch = z.touch; screen.set(z.w, z.h, 1); cam.fit(); for (int i : {2, 4}) {
    auto& r = RUNS[i]; set(r); screens::hideAll(); screens::tick(0.02); r.won ? screens::report::won() : screens::report::over(); game.state = State::Over; string n = string(z.name) + "-" + r.name; screens::tick(0.02); picture(n); screens::sheet::open(r.won ? "scr-win" : "scr-over"); picture(n + "-paper");
    page::layoutNow(); page::Node& p = *page::id("scr-paper")->find(".panel"); check((n + ": the page fits its width").c_str(), p.insideW <= p.w + 1, str("%.0f of %.0f, height %.0f of %.0f, zoom %s", p.insideW, p.w, p.insideH, p.h, p.style ? "" : "")); if (!z.touch) check("and its height", p.insideH <= p.h + 1); screens::hide("scr-paper"); check("Back leads to the report", screens::up(r.won ? "scr-win" : "scr-over"));
  } }
  std::printf("%s\n", wrong ? str("%d WRONG", wrong).c_str() : "all as it should be"); sound::stop(); jobs::stop(); app::stop(); return wrong ? 1 : 0;
}
