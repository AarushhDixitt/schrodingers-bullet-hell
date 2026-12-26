// Schrödinger's Bullet Hell, Tachyon Edition. The program starts here: load everything, open the window, then one picture
// after another until the player leaves.
#include "core/files.h"
#include "core/log.h"
#include "game/attract.h"
#include "game/game.h"
#include "game/hud/hud.h"
#include "game/pace.h"
#include "game/speedtest.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/buzz.h"
#include "platform/gl.h"
#include "platform/input.h"
#include "platform/phone.h"
#include "meta/cabinet.h"
#include "meta/notes.h"
#include "meta/progress.h"
#include "meta/runsave.h"
#include "screens/screens.h"
#include "sound/sound.h"
#include "space/particles.h"
#include "core/jobs.h"
#include "draw/atlas.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

static bool fingers = false, lost = false; // fingers: --phone, the mouse is a finger. lost: the graphics memory is empty
static void handle(const SDL_Event& e);
static void asFinger(const SDL_Event& e) {
  SDL_Event f{}; int w = 1, h = 1; SDL_GetWindowSize(app::window, &w, &h); f.type = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? SDL_EVENT_FINGER_DOWN : e.type == SDL_EVENT_MOUSE_BUTTON_UP ? SDL_EVENT_FINGER_UP : SDL_EVENT_FINGER_MOTION; f.tfinger.fingerID = 1; f.tfinger.x = (e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.x : e.button.x) / float(w); f.tfinger.y = (e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.y : e.button.y) / float(h); handle(f);
}
static void handle(const SDL_Event& e) {
  if (speedtest::on) return;
  if (fingers && (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP || e.type == SDL_EVENT_MOUSE_MOTION)) return asFinger(e);
  if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && (e.key.scancode == SDL_SCANCODE_F11 || (e.key.scancode == SDL_SCANCODE_RETURN && (e.key.mod & SDL_KMOD_ALT)))) { bool on = !app::isFullscreen(); app::setFullscreen(on); settings.fullscreen = on; settings_file::save(); return; }
  if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.scancode == SDL_SCANCODE_F3) { pace::graph = !pace::graph; return; }
  if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) screens::pause();
  if (e.type == SDL_EVENT_WILL_ENTER_BACKGROUND || e.type == SDL_EVENT_TERMINATING) { screens::pause(); screens::keep(); return; } // a phone may close the game at any time once it is out of sight
  if (e.type == SDL_EVENT_RENDER_DEVICE_RESET) { lost = true; return; }
  if ((e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP) && e.key.scancode == SDL_SCANCODE_AC_BACK) { if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) screens::backKey(); return; }
  bool reading = announce::reading() && game.playing(); if (screens::event(e)) return; input::event(e);
  if (reading && !screens::open() && input::takeAny() && announce::dismiss()) { bool pause = input::take(Act::Pause); input::clear(); if (pause) screens::pause(); } // any key puts a card away, and does nothing else
}
#ifdef __EMSCRIPTEN__ // once a page is hidden no more pictures are asked for, so this can't wait for the next one
static bool SDLCALL leaving(void*, SDL_Event* e) { if (e->type == SDL_EVENT_WINDOW_HIDDEN) { screens::pause(); screens::keep(); } return true; }
#endif
// For trying the game out:   --start rush 4   goes straight to the 4th wave of a mode,   --watch   lets the autopilot play,   --lives 1   for looking at the last page,   --phone 430 932   a window of that size where the mouse is a finger,   --es   draws the way a phone does,   --edges 0 40 0 20   as if there were a notch (left, top, right, bottom),   --no-box   without the box at the start,   --daily   straight into today's run (the launcher uses this),   --speedtest   see game/speedtest.h
int main(int count, char** words) {
  app::Options tall; string mode; int wave = 1; bool watch = false, box = true, daily = false; int lives = 0, test = 0; for (int i = 1; i < count; i++) { string w = words[i]; if (w == "--watch") watch = true; else if (w == "--no-box") box = false; else if (w == "--daily") daily = true; else if (w == "--lives" && i + 1 < count) lives = atoi(words[++i]); else if (w == "--phone" && i + 2 < count) { tall.w = atoi(words[i + 1]); tall.h = atoi(words[i + 2]); fingers = true; i += 2; } else if (w == "--es") tall.es = true; else if (w == "--edges" && i + 4 < count) { app::edges = {atof(words[i + 1]), atof(words[i + 2]), atof(words[i + 3]), atof(words[i + 4])}; i += 4; } else if (w == "--speedtest") test = i + 1 < count && atoi(words[i + 1]) > 0 ? atoi(words[++i]) : 900; else if (w == "--start" && i + 2 < count) { mode = words[i + 1]; wave = std::max(1, atoi(words[i + 2])); i += 2; } }
  phone::look(); files::init(); logStart(); watchForCrashes(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  app::Options window = tall; window.es = tall.es; window.fullscreen = settings.fullscreen && !fingers; window.vsync = settings.vsync && !test; if (!app::start(window)) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Schrödinger's Bullet Hell", phone::is ? "This phone's graphics chip is too old: the game needs OpenGL ES 3." : "The graphics card or its driver is too old: the game needs OpenGL 3.3.", nullptr); return 1; }
  gl::ClearColor(0.047f, 0.039f, 0.094f, 1); gl::Clear(GL_COLOR_BUFFER_BIT); app::present(); // the window isn't white while the rest is loading
  SDL_InitSubSystem(SDL_INIT_GAMEPAD); atlas::start(); GpuCanvas canvas; canvas.start(); Post post; post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); medals::settle(); cabinet::apply(); notes::start(); records::start(); runsave::start(); buzz::start(); sound::start(); screen.set(app::w, app::h, app::scale); cam.fit(); screens::start(); game.newRun(Mode::Attract); if (box && mode.empty() && !daily && !test) screens::boot::start(); screens::home();
  if (!mode.empty()) screens::play({mode == "lab" ? Mode::Lab : mode == "tutorial" ? Mode::Tutorial : Mode::Arcade, wave, {.difficulty = "graduate", .variant = variantOf(mode)}}); if (lives) game.lives = lives;
  if (daily) screens::title::straightToDaily();
  if (test) { watch = true; speedtest::start(test); }
  input::touch = fingers || phone::is; bool cursor = true; double shown = 0;
  auto picture = [&]() -> bool { // one picture; false: that was the last one
    if (screens::quit) return false; if (phone::web) jobs::one(); // no helpers there
    if (!app::pump(handle)) return false; double dt = app::tick(); if (test && !speedtest::tick()) { speedtest::finish(); return false; } pace::begin(dt); fx::amount = pace::effects(); if (test) dt = 1 / 60.0; if (app::minimised) { SDL_Delay(50); return true; }
    if (lost) { lost = false; atlas::start(); canvas.start(); post.start(); logLine("the graphics memory was lost, and is filled again"); }
    screen.set(app::w, app::h, app::scale); cam.fit(); input::poll(); if (input::take(Act::Pause) && !screens::open()) screens::pause(); if (input::take(Act::Mute)) screens::mute(); if (input::padGone) { input::padGone = false; screens::pause(); }
    screens::boot::tick(dt); if (screens::boot::covers()) { gl::into(nullptr, app::w, app::h); canvas.begin(app::w, app::h); screens::boot::draw(canvas); canvas.flush(); app::present(); return true; }
    bool demo = game.mode == Mode::Attract; if (watch && announce::reading() && announce::now->t > 2) announce::dismiss();
    Steering hands = demo || watch ? attract::pilot(dt) : input::steering(); game.frame(dt, hands, demo); pace::done(pace::World);
    bool wanted = screens::open() || page::overControl() || screens::photo::on; if (wanted != cursor) { cursor = wanted; if (cursor) SDL_ShowCursor(); else SDL_HideCursor(); } if (cursor) screens::cursors::tick();
    screens::tick(dt); save::tick(dt); notes::tick(dt); pace::done(pace::Menus); game.render(canvas, post, nullptr); if (screens::layout::editing && demo) hud::setup(canvas); screens::photo::capture(canvas); screens::draw(canvas);
    if (settings.fps) { shown += ((dt > 0 ? 1 / dt : 0) - shown) * 0.05; canvas.m = Mat(); canvas.scale(screen.rs); hud::text(canvas, str("%.0f", shown), screen.w - 8, screen.h - 8, hud::label(11), hud::tint::green, Align::Right); }
    if (pace::graph) { canvas.m = Mat(); canvas.scale(screen.rs); pace::draw(canvas, screen.w, screen.h); }
    canvas.flush(); pace::done(pace::Over); pace::drawn(canvas.count.calls, canvas.count.vertices); canvas.count = {}; app::present();
    return true;
  };
#ifdef __EMSCRIPTEN__ // a browser asks for each picture when it needs one, instead of waiting for a loop to end
  static std::function<bool()> next = picture; SDL_AddEventWatch(leaving, nullptr);
  emscripten_set_main_loop([] { if (!next()) { emscripten_cancel_main_loop(); screens::leave(); } }, 0, true); // never comes back
#else
  while (picture()) {}
#endif
  screens::leave(); sound::stop(); jobs::stop(); app::stop(); SDL_Quit(); return 0;
}
