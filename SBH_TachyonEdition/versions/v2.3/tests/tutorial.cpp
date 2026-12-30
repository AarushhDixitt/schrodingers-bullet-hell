// Plays the tutorial from start to finish, as a player would who reads the box and does what it says, with two mistakes on the
// way. On a computer, an upright phone and one on its side.   test-tutorial [folder for pictures]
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
#include "game/tutorial.h"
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

static int wrong = 0; static string folder, screenName; static GpuCanvas canvas; static Post post;
static void check(const string& what, bool ok, const string& got = "") { if (!ok) wrong++; std::printf("%s  %s%s\n", ok ? "ok   " : "WRONG", what.c_str(), got.empty() ? "" : (" (" + got + ")").c_str()); std::fflush(stdout); }
static void picture(const string& name) {
  if (folder.empty()) return; int w = int(screen.w), h = int(screen.h); gl::Target t; gl::resize(t, w, h, true); game.render(canvas, post, &t); gl::into(&t); screens::draw(canvas); canvas.flush();
  Image img(w, h); gl::into(&t); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; files::readOnly = false; savePng(img, folder + "/" + screenName + "-" + name + ".png"); files::readOnly = true;
}
static bool touching; static double clockT = 0, nextPress = 0;
static void frame(const Steering& s) { SDL_Event e; while (SDL_PollEvent(&e)) {} input::touch = touching; clockT += 1 / 60.0; game.frame(1 / 60.0, s, false); static int nth = 0; if (folder.empty() || ++nth % 5) hud::draw(canvas); else game.render(canvas, post, nullptr); canvas.flush(); screens::tick(1 / 60.0); }
static bool some() { if (clockT < nextPress) return false; nextPress = clockT + 0.5; return true; }

// what a player does, from the name of the step and the words in the box
struct Habit { bool early = false, late = false, opposite = false, sawMiddle = false, sawEarly = false, sawLate = false, dashed = false; double t = 0, press = 0, x = player.x, y = player.y; } habit;
static Steering hands(const tutorial::Lesson& l) {
  Steering s; s.how = Steering::Dir; s.ax = 1; habit.t += 1 / 60.0; auto to = [&](double x, double y) { s.mx = x < player.x - 12 ? -1 : x > player.x + 12 ? 1 : 0; s.my = y < player.y - 12 ? -1 : y > player.y + 12 ? 1 : 0; };
  auto aim = [&] { for (Enemy* e : game.enemies.list()) if (!e->dead) { double a = std::atan2(e->y - player.y, e->x - player.x); s.ax = std::cos(a); s.ay = std::sin(a); return true; } return false; };
  if (l.name == "Move") { // the dots are the tutorial's own secret: go round in a circle that meets them
    double a = habit.t * 0.45; to(habit.x + std::cos(a) * 300, habit.y + std::sin(a) * 240);
  } else if (l.name == "Shoot") aim();
  else if (l.name == "Split" || l.name == "Get hit" || l.name == "Coherence") s.split = !l.cap.empty() && some();
  else if (l.name == "Fold") (player.n() < 4 ? s.split : s.fold) = some();
  else if (l.name == "Choose where you land") {
    habit.sawMiddle |= l.why.find("middle") != string::npos; if (player.n() < 4) { s.split = some(); habit.press = clockT + 0.5; } else { if (habit.opposite) s.mx = l.say.find("right") != string::npos ? 1 : -1; if (clockT > habit.press) { s.fold = true; habit.press = clockT + 0.6; habit.opposite = true; } } // the first time without steering
  } else if (l.name == "Fold to dodge") {
    habit.sawEarly |= startsWith(l.why, "Too early"); habit.sawLate |= startsWith(l.why, "Too late"); if (player.n() < 2) s.split = some(); else if (!habit.sawEarly) s.fold = some(); else if (habit.sawLate && l.say == "Fold now!") s.fold = some();
  } else if (l.name == "Focus") {
    s.focus = true; vector<double> xs; for (auto& b : bullets) xs.push_back(b.x); std::sort(xs.begin(), xs.end()); double gap = 1e9; for (size_t i = 1; i < xs.size(); i++) if (xs[i] - xs[i - 1] > 50) gap = (xs[i] + xs[i - 1]) / 2;
    if (gap < 1e8) s.mx = gap < player.x - 4 ? -1 : gap > player.x + 4 ? 1 : 0; else s.mx = std::fmod(clockT, 1) < 0.5 ? -1 : 1;
  } else if (l.name == "Sprint") { s.mx = 1; s.sprint = habit.t > 3 && std::fmod(habit.t, 2.5) > 0.5; s.dash = s.sprint && !habit.dashed; habit.dashed = s.sprint; } // presses, holds, lets go
  else { if (aim()) s.mx = std::fmod(clockT, 2) < 1 ? -1 : 1; if (player.n() < 4) s.split = some(); else if (player.coh < 30) s.fold = some(); }
  return s;
}
static bool over(const hud::Box& a, const hud::Box& b) { return a.any() && b.any() && a.x < b.x + b.w - 1 && a.x + a.w > b.x + 1 && a.y < b.y + b.h - 1 && a.y + a.h > b.y + 1; }
static hud::Box place(const char* id) { page::Node* n = &screens::need(id); for (auto& h : page::hits) if (h.n == n && !h.bar) { Vec a = h.m(0, 0), b = h.m(n->w, n->h); return {a.x / screen.rs, a.y / screen.rs, (b.x - a.x) / screen.rs, (b.y - a.y) / screen.rs}; } return {}; } // where it was painted
static string covers() { // does the box leave the screen, or lie over a button or a part of the HUD?
  game.render(canvas, post, nullptr); screens::draw(canvas); canvas.flush(); hud::Box b = place("tut"); string s; if (!b.any()) return "no box"; if (b.x < 0 || b.y < 0 || b.x + b.w > screen.w || b.y + b.h > screen.h) s += "off the screen "; for (const char* id : {"t-split", "t-fold", "t-focus", "t-dash", "t-pause", "b-pausebtn"}) if (over(b, place(id))) s += string(id) + " "; const char* PART[] = {"psi ", "strip ", "log "}; for (int i = 0; i < 3; i++) if (over(b, hud::boxes[i])) s += PART[i];
  double cat = cam.toPoint(player.x, player.y).y; if (cat > b.y && habit.t > 2) s += str("the cat at %.0f, the box from %.0f", cat, b.y); return s.empty() ? s : s + str(" [%.0f %.0f %.0f %.0f]", b.x, b.y, b.w, b.h);
}
static void tap(const char* id) { // with the mouse, or a finger
  game.render(canvas, post, nullptr); screens::draw(canvas); canvas.flush(); hud::Box b = place(id); float x = float(b.x + b.w / 2), y = float(b.y + b.h / 2); for (bool down : {true, false}) { SDL_Event e{}; if (touching) { e.type = down ? SDL_EVENT_FINGER_DOWN : SDL_EVENT_FINGER_UP; e.tfinger.fingerID = 7; e.tfinger.x = x / float(screen.w); e.tfinger.y = y / float(screen.h); } else { e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP; e.button.button = SDL_BUTTON_LEFT; float k = float(screen.rs / SDL_GetWindowPixelDensity(app::window)); e.button.x = x * k; e.button.y = y * k; } screens::event(e); }
}
static void enter() { SDL_Event e{}; e.type = SDL_EVENT_KEY_DOWN; e.key.scancode = SDL_SCANCODE_RETURN; screens::event(e); }

static void play(const string& name, int w, int h, bool touch) {
  screenName = name; touching = touch; screen.set(w, h, 1); cam.fit(); input::touch = touch; screens::play({Mode::Tutorial, 1, {}}); clockT = nextPress = 0; double all = 0; string bad; bool ends = true; int steps = tutorial::lesson().of;
  for (int k = 0; k < steps; k++) {
    habit = {}; double from = clockT; int shot = 0; string first; for (; clockT - from < 90;) {
      tutorial::Lesson l = tutorial::lesson(); if (!l.on || l.ok || l.at != k) break; if (first.empty()) first = (l.cap.empty() ? "" : "[" + l.cap + "] ") + l.say + " | " + l.why; frame(hands(l)); l = tutorial::lesson(); double t = clockT - from; if (l.ok) break; if (t > 0.7 && int(t * 60) % 12 == 0) if (string c = covers(); !c.empty() && bad.find(l.name) == string::npos) bad += name + " " + l.name + ": " + c + "; ";
      double due[] = {0.8, 3.4, 6}; if (shot < 3 && t > due[shot]) { picture(str("%02d%c", k + 1, 'a' + shot)); shot++; }
    }
    tutorial::Lesson l = tutorial::lesson(); double t = clockT - from; all += t; if (!l.ok || l.at != k) { check(name + ": step " + std::to_string(k + 1) + " (" + l.name + ") can be done", false, str("%.0f s, ", t) + l.say + " " + l.why); ends = false; break; }
    if (!touch) std::printf("       %-22s %4.1f s  %s -> %s | %s\n", l.name.c_str(), t, first.c_str(), l.say.c_str(), l.why.c_str());
    for (int i = 0; i < 90; i++) frame({}); if (string c = covers(); !c.empty()) bad += name + " " + l.name + " done: " + c + "; "; picture(str("%02dz", k + 1)); if (k < 1) for (int i = 0; i < 1200; i++) frame({}); if (tutorial::lesson().at != k || bullets.n || !game.enemies.list().empty()) check("it waits, with nothing flying around", false, l.name);
    if (l.name == "Choose where you land") check(name + ": folding without steering gets an answer", habit.sawMiddle); if (l.name == "Fold to dodge") check(name + ": too early and too late get an answer", habit.sawEarly && habit.sawLate);
    if (k == 2) { tap("tut-again"); check(name + ": Again starts the step over", tutorial::lesson().at == k && !tutorial::lesson().ok); for (int i = 0; i < 600 && !tutorial::lesson().ok; i++) frame(hands(tutorial::lesson())); frame({}); }
    if (touch || k % 2) tap("tut-next"); else enter(); if (k + 1 < steps && tutorial::lesson().at != k + 1) { check(name + ": Next goes on", false, str("still at %d", tutorial::lesson().at + 1)); ends = false; break; } frame({});
  }
  bool gone = screens::need("tut").hidden(); for (int i = 0; i < 300; i++) frame({}); check(name + ": played from start to finish", ends && steps == 11 && gone && game.mode != Mode::Tutorial, str("%d steps, %.0f s, %d deaths", steps, all, game.stats.deaths)); check(name + ": the box covers nothing", bad.empty(), bad);
}

int main(int count, char** words) {
  if (count > 1) folder = words[1];
  files::init(); files::readOnly = true; logStart(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  app::Options o; o.w = 1280; o.h = 720; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1; atlas::start(); canvas.start(); post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(1280, 720, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();
  play("desk", 1280, 720, false); play("upright", 390, 844, true); play("sideways", 844, 390, true);
  screen.set(1280, 720, 1); cam.fit(); touching = false; screens::toTitle(); screens::play({Mode::Tutorial, 1, {}}); for (int i = 0; i < 44 * 60; i++) frame({}); bool before = tutorial::lesson().skip; for (int i = 0; i < 120; i++) frame({}); tutorial::Lesson l = tutorial::lesson(); check("a step that takes long can be skipped, but nobody is pushed", !before && l.skip && l.at == 0 && screens::need("tut-nt").words() == "Skip this one"); picture("skip"); enter(); check("and Enter skips it", tutorial::lesson().at == 1);
  std::printf("%s\n", wrong ? str("%d WRONG", wrong).c_str() : "all as it should be"); sound::stop(); jobs::stop(); app::stop(); return wrong ? 1 : 0;
}
