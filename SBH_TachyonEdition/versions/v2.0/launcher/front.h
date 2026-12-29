// What the launcher's pages say, and what their buttons do. main.cpp runs the window around it.
#pragma once
#include "core/base.h"

namespace front {
extern bool leaving, wantsAway, getsNow;          // leaving: close the launcher. wantsAway: the window hides, because the game is open. getsNow: the launcher has just been installed, so it fetches the game without being asked
void start(const string& from);                   // from: the address of versions.json
void tick(double dt);
bool playNow();                                   // "Skip this window": starts the newest version on this PC. false: there is none
bool playing();                                   // is a game open that was started here?
bool news();                                      // is there a newer version to get?
bool skips();                                     // the setting
}
