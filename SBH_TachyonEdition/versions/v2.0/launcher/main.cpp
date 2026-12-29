// The launcher: the small window from which the game is installed, updated and played. It is a program of its own, but it draws with
// the game's page engine (src/page), so its pages are written in the same HTML and CSS as the game's menus.
//
//   main.cpp    the window              cat.cpp     the picture behind it
//   front.cpp   pages and buttons       shelf.cpp   the versions on this PC and on GitHub
//   saves.cpp   whose progress is it?   net.cpp     downloads        sum.cpp  is a download the right one?
//   copies.cpp  copies of the progress
#include "core/files.h"
#include "core/log.h"
#include "core/version.h"
#include "draw/atlas.h"
#include "draw/gpu.h"
#include "game/camera.h"
#include "launcher/cat.h"
#include "launcher/front.h"
#include "launcher/shelf.h"
#include "launcher/system.h"
#include "launcher/tasks.h"
#include "look/palette.h"
#include "page/page.h"
#include "platform/app.h"
#include "platform/gl.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

constexpr double WIDE = 960, HIGH = 600, BAR = 34; // in points
static double zoom = 1;                            // pixels per point
static SDL_Cursor* cursors[2] = {};

static void loadCursors() { // the neon sign, as on Cloud Edition's page with all versions
  int i = 0; for (const char* n : {"cursor", "cursor-on"}) {
    auto load = [](const string& name) { string f = files::data("pictures/" + name + ".png"); return SDL_LoadPNG_IO(SDL_IOFromConstMem(f.data(), f.size()), true); };
    if (SDL_Surface* s = load(n)) { if (SDL_Surface* big = load(string(n) + "-2x")) { SDL_AddSurfaceAlternateImage(s, big); SDL_DestroySurface(big); } cursors[i] = SDL_CreateColorCursor(s, 3, 3); SDL_DestroySurface(s); } i++;
  }
}
static SDL_HitTestResult SDLCALL grip(SDL_Window*, const SDL_Point* p, void*) { double k = zoom / SDL_GetWindowPixelDensity(app::window); return p->y < BAR * k && p->x < (WIDE - 94) * k ? SDL_HITTEST_DRAGGABLE : SDL_HITTEST_NORMAL; } // the title bar is ours, so Windows has to be told where the window can be held
static void resize() { // on a screen with another zoom, and on small screens, where it has to fit
  SDL_DisplayID d = SDL_GetDisplayForWindow(app::window); SDL_Rect r{0, 0, 1920, 1040}; SDL_GetDisplayUsableBounds(d, &r); double k = least(app::scale, r.h * 0.96 / HIGH, r.w * 0.96 / WIDE), density = SDL_GetWindowPixelDensity(app::window); int w = int(std::lround(WIDE * k / density)), h = int(std::lround(HIGH * k / density)), nw = 0, nh = 0;
  SDL_GetWindowSize(app::window, &nw, &nh); if (nw != w || nh != h) { SDL_SetWindowSize(app::window, w, h); SDL_SyncWindow(app::window); } app::measure();
}

// For trying it out:   --home folder   where the versions are,   --from address   of another versions.json,   --get   fetches the newest version right away (the installer says that),   --open   the window comes up even if it is switched off
int main(int count, char** words) {
  string home, from = "https://raw.githubusercontent.com/AarushhDixitt/schrodingers-bullet-hell/main/SBH_TachyonEdition/versions.json"; bool open = false;
  for (int i = 1; i < count; i++) { string w = words[i]; if (w == "--home" && i + 1 < count) home = words[++i]; else if (w == "--from" && i + 1 < count) from = words[++i]; else if (w == "--open") open = true; else if (w == "--get") open = front::getsNow = true; }
  if (!windows::alone()) return 0; const char* base = SDL_GetBasePath(); if (home.empty()) home = base ? base : ""; files::init(); files::setDataFolder((base ? string(base) : string()) + "launcher/"); logStart("launcher"); watchForCrashes(); fonts::load(); buildPalette("off", nullptr);
  if (!app::start({.w = int(WIDE), .h = int(HIGH), .hidden = true, .bare = true, .title = "Schrödinger’s Bullet Hell, launcher"})) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Schrödinger's Bullet Hell", "The graphics card or its driver is too old: the game needs OpenGL 3.3.", nullptr); return 1; }
  resize(); SDL_SetWindowPosition(app::window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); SDL_SetWindowHitTest(app::window, grip, nullptr); windows::dress(app::window); loadCursors();
  atlas::start(); GpuCanvas canvas; canvas.start(); NeonCat cat; cat.start(); auto fit = [] { zoom = most(0.2, app::h / HIGH); screen.set(app::w, app::h, zoom); page::view.scale = zoom; }; fit(); page::view.w = screen.w; page::view.h = screen.h;
  page::start(files::data("pages/launcher.css"), {"pages/launcher.html"}); shelf::start(home); front::start(from);

  bool visible = false, quiet = !open && front::skips() && !windows::shiftHeld() && front::playNow(); double t = 0; int over = -1; // quiet: "Skip this window" is on. The game has started, and the window only comes if there is something to say
  while (!front::leaving) {
    if (!app::pump([](const SDL_Event& e) { if (e.type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED) resize(); page::event(e); })) break;
    double dt = app::tick(); t += dt; front::tick(dt); if (front::leaving) break;
    if (quiet && !front::playing()) { if (!front::news()) break; quiet = false; }
    bool wanted = !quiet && !front::wantsAway; if (wanted != visible) { visible = wanted; if (visible) { SDL_ShowWindow(app::window); SDL_RaiseWindow(app::window); } else SDL_HideWindow(app::window); }
    if (!visible && !(SDL_GetWindowFlags(app::window) & SDL_WINDOW_HIDDEN)) { quiet = front::wantsAway = false; visible = true; } // it was started a second time, which brings this window back
    if (!visible || app::minimised) { SDL_Delay(150); continue; }
    fit(); page::update(dt); if (int on = page::overControl(); on != over) { over = on; if (cursors[on]) SDL_SetCursor(cursors[on]); }
    gl::into(nullptr, app::w, app::h); cat.draw(t, app::w, app::h, zoom); canvas.begin(app::w, app::h); page::draw(canvas); canvas.flush(); app::present(); if (!app::focused) SDL_Delay(30); // behind other windows it takes it easy
  }
  app::stop(); fflush(nullptr); std::_Exit(0); // without waiting for a download. Half a version is thrown away at the next start (shelf::start)
}
