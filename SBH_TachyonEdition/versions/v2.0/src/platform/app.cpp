#include "platform/app.h"
#include "core/version.h"
#include "core/log.h"
#include "platform/gl.h"
#include "platform/phone.h"
#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten/html5.h>
#endif

namespace app {
SDL_Window* window = nullptr; int w = 1280, h = 720; double scale = 1, refresh = 60; bool focused = true, minimised = false; Edges edges;
static SDL_GLContext context = nullptr; static bool vsyncOn = true; static GLsync fence = nullptr;

void measure() {
  SDL_GetWindowSizeInPixels(window, &w, &h); w = std::max(w, 1); h = std::max(h, 1);
  scale = SDL_GetWindowDisplayScale(window); if (double z = phone::zoom(); z > 0) scale = z; if (!(scale > 0.2)) scale = 1;
  const SDL_DisplayMode* m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window)); refresh = m && m->refresh_rate > 20 ? m->refresh_rate : 60;
  if (double e[4]{}; phone::notch(e)) edges = {e[0], e[1], e[2], e[3]};
  else if (SDL_Rect r; phone::is && SDL_GetWindowSafeArea(window, &r)) { int ww = 1, wh = 1; SDL_GetWindowSize(window, &ww, &wh); double k = SDL_GetWindowPixelDensity(window) / scale; edges = {most(0, r.x) * k, most(0, r.y) * k, most(0, ww - r.x - r.w) * k, most(0, wh - r.y - r.h) * k}; }
}
// Full screen on Windows is a plain window without a frame that covers the whole screen, one line taller than it. If it had
// exactly the screen's size, the graphics driver would take the screen for the game alone: then everything goes black for a
// moment whenever something else wants to show, such as the Start menu.
#ifdef _WIN32
static bool covers = false; static struct { SDL_Rect r; bool whole; } before;
static void cover() { SDL_Rect r; if (!SDL_GetDisplayBounds(SDL_GetDisplayForWindow(window), &r)) return; SDL_SetWindowPosition(window, r.x, r.y); SDL_SetWindowSize(window, r.w, r.h + 1); SDL_SyncWindow(window); measure(); }
static void setCover(bool on) {
  if (on == covers) return; covers = on;
  if (on) { before.whole = SDL_GetWindowFlags(window) & SDL_WINDOW_MAXIMIZED; if (before.whole) { SDL_RestoreWindow(window); SDL_SyncWindow(window); } SDL_GetWindowPosition(window, &before.r.x, &before.r.y); SDL_GetWindowSize(window, &before.r.w, &before.r.h); SDL_SetWindowBordered(window, false); cover(); }
  else { SDL_SetWindowBordered(window, true); SDL_SetWindowSize(window, before.r.w, before.r.h); SDL_SetWindowPosition(window, before.r.x, before.r.y); if (before.whole) SDL_MaximizeWindow(window); SDL_SyncWindow(window); measure(); }
}
constexpr bool OWN_COVER = true;
#else
static bool covers = false; static void cover() {} static void setCover(bool) {}
constexpr bool OWN_COVER = false;
#endif
bool start(const Options& o) {
  SDL_SetHint(SDL_HINT_TIMER_RESOLUTION, "1"); SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0"); SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
  if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) { logLine("no video: %s", SDL_GetError()); return false; }
  gl::es = o.es || phone::is || phone::web; SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1"); // the back button is a key like any other (screens::backKey)
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, gl::es ? 0 : 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, gl::es ? SDL_GL_CONTEXT_PROFILE_ES : SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0); SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
  int ww = o.w, wh = o.h;
  if (!ww) { SDL_Rect r{0, 0, 1280, 720}; SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &r); ww = r.w * 4 / 5; wh = r.h * 4 / 5; }
#ifdef __EMSCRIPTEN__
  double cw = ww, ch = wh; emscripten_get_element_css_size("#canvas", &cw, &ch); ww = int(cw); wh = int(ch); // the page has decided already
#endif
  window = SDL_CreateWindow((o.title.empty() ? "Schrödinger's Bullet Hell · " + VERSION_NAME : o.title).c_str(), ww, wh, SDL_WINDOW_OPENGL | (o.bare ? SDL_WINDOW_BORDERLESS : SDL_WINDOW_RESIZABLE) | SDL_WINDOW_HIGH_PIXEL_DENSITY | (o.hidden || (OWN_COVER && o.fullscreen) ? SDL_WINDOW_HIDDEN : 0) | ((o.fullscreen || phone::is) && !phone::web && !OWN_COVER ? SDL_WINDOW_FULLSCREEN : 0));
  if (!window) { logLine("no window: %s", SDL_GetError()); return false; }
  SDL_SetWindowMinimumSize(window, 320, 320); if (OWN_COVER && o.fullscreen) { setCover(true); if (!o.hidden) { SDL_ShowWindow(window); SDL_RaiseWindow(window); if (OWN_COVER) cover(); } }
  context = SDL_GL_CreateContext(window); if (!context) { logLine("no OpenGL 3.3: %s", SDL_GetError()); return false; }
  if (!gl::load()) return false;
  setVsync(o.vsync); measure(); logLine("window %d x %d, zoom %.2f, %.1f Hz", w, h, scale, refresh); return true;
}
void stop() { if (context) SDL_GL_DestroyContext(context); if (window) SDL_DestroyWindow(window); context = nullptr; window = nullptr; }
bool pump(const std::function<void(const SDL_Event&)>& each) {
  SDL_Event e; bool go = true;
  while (SDL_PollEvent(&e)) {
    switch (e.type) {
      case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED: go = false; break;
      case SDL_EVENT_WINDOW_FOCUS_GAINED: focused = true; if (phone::is) measure(); break; // the zoom may be another one by now
      case SDL_EVENT_WINDOW_FOCUS_LOST: focused = false; break;
      case SDL_EVENT_WINDOW_MINIMIZED: minimised = true; break;
      case SDL_EVENT_WINDOW_RESTORED: case SDL_EVENT_WINDOW_MAXIMIZED: minimised = false; measure(); break;
      case SDL_EVENT_WINDOW_RESIZED: case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: case SDL_EVENT_WINDOW_DISPLAY_CHANGED: case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: case SDL_EVENT_WINDOW_SAFE_AREA_CHANGED: measure(); break;
      case SDL_EVENT_RENDER_DEVICE_RESET: fence = nullptr; break; // the phone took the graphics memory away while the game was in the background (main.cpp fills it again)
      case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED: case SDL_EVENT_DISPLAY_MOVED: if (covers) cover(); measure(); break;
      default: break;
    }
    if (each) each(e);
  }
  return go;
}
// Never let the graphics card fall more than one picture behind: every waiting picture is a delay between hand and screen.
void present() {
  if (phone::web) { SDL_GL_SwapWindow(window); return; } // a browser decides itself when to show a picture, and never waits
  if (fence) { gl::ClientWaitSync(fence, GL_SYNC_FLUSH_COMMANDS_BIT, 100000000); gl::DeleteSync(fence); }
  fence = gl::FenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  SDL_GL_SwapWindow(window);
}
double seconds() { return double(SDL_GetTicksNS()) * 1e-9; }

// The time between two pictures. Measured times jitter by a millisecond or two although the screen itself is perfectly
// regular, and moving things by a jittery time looks like stutter. So a time close to a whole number of screen periods
// becomes exactly that, and the small error is carried over, so that the game's clock never drifts away from the real one.
double tick() {
  static double last = seconds(), owed = 0; double now = seconds(), raw = now - last; last = now;
  if (raw > 0.25) { owed = 0; return 1 / refresh; }                 // the window was moved, or the PC was asleep
  double period = 1 / refresh, n = std::round(raw / period);
  if (!vsyncOn || n < 1 || std::fabs(raw - n * period) > 0.2 * period) { owed = 0; return raw; }
  owed += raw - n * period;
  if (std::fabs(owed) > period * 0.5) { double back = owed; owed = 0; return most(0.0005, n * period + back); }
  return n * period;
}
void setVsync(bool on) { vsyncOn = on; if (on && SDL_GL_SetSwapInterval(-1)) return; if (!SDL_GL_SetSwapInterval(on ? 1 : 0) && on) vsyncOn = false; }
void minimise() { SDL_MinimizeWindow(window); }
void setFullscreen(bool on) { if (phone::is) return; if (OWN_COVER) setCover(on); else SDL_SetWindowFullscreen(window, on); }
bool isFullscreen() { return covers || (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN); }
}
