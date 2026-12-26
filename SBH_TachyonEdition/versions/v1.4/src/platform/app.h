// The window, the clock and the main loop's helpers. Everything here is thin: SDL does the actual talking to Windows.
#pragma once
#include "core/base.h"
#include <SDL3/SDL_events.h>
struct SDL_Window;

namespace app {
struct Options { int w = 0, h = 0; bool hidden = false; bool fullscreen = false; bool vsync = true; bool bare = false; string title; }; // bare: without a frame, and its size is fixed (the launcher)
bool start(const Options& o);
void stop();
bool pump(const std::function<void(const SDL_Event&)>& each);   // hands out what happened since last time; false: the player closed the window
void present();                                                 // shows the finished picture
double tick();                                                  // seconds since the last tick, evened out to the screen's rhythm

extern SDL_Window* window;
extern int w, h;                                                // the window in real pixels
extern double scale;                                            // Windows' own zoom (1.5 on many laptops). Sizes in the menus are in "points": pixels / scale
extern double refresh;                                          // the screen's pictures per second
extern bool focused, minimised;
void setFullscreen(bool on);
bool isFullscreen();
void minimise();
void setVsync(bool on);
double seconds();                                               // a clock that never jumps
void measure();                                                 // reads size, zoom and refresh rate again
}
