// The few things only Windows can answer. On Linux they do nothing.
#pragma once
#include "core/base.h"
struct SDL_Window;

namespace windows {
bool alone();                                    // false: the launcher is open already. That window comes to the front
bool shiftHeld();
void dress(SDL_Window* w);                       // round corners and a shadow, although the window draws its own title bar
void tellVersion(const string& v);               // the number under Windows Settings, Apps
bool update(const string& setup, const string& home); // starts the installer, which only shows a bar this way; it starts the launcher again when it is done
}
