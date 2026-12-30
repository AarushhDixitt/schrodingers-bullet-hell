// The few things only Windows or macOS can answer. On Linux they do nothing.
#pragma once
#include "core/base.h"
struct SDL_Window;

// Windows and the Mac differ in how a program comes and goes. On Windows a version is a .zip, and an installer brings a new launcher.
// On a Mac both are a .dmg, a disk in a file with one app on it, and the launcher changes itself.
#if defined(__APPLE__) || defined(SBH_PRETEND_MAC)
constexpr bool MAC = true;
constexpr const char* SYSTEM = "macOS";
#else
constexpr bool MAC = false;
constexpr const char* SYSTEM = "Windows";
#endif

namespace windows {
// Mac only: the icon in the Dock goes away with the window while the game is open, so that only the game has one.
// called: the player has opened the launcher again meanwhile. (On Windows the second one shows the window of the first)
void dock(bool on);
bool called();
bool alone();                                    // false: the launcher is open already. That window comes to the front
bool shiftHeld();
void dress(SDL_Window* w);                       // round corners and a shadow, although the window draws its own title bar
void tellVersion(const string& v);               // the number under Windows Settings, Apps
bool update(const string& setup, const string& home); // Windows: starts the installer, which only shows a bar this way. Mac: puts the new launcher in the place of this one. Both start the launcher again when they are done
}
