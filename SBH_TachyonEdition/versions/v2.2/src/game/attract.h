// The fight behind the title page, and the autopilot that plays it. Nothing in it goes on the record.
#pragma once
#include "game/player.h"

namespace attract {
void begin();                    // after newRun(Mode::Attract)
void update(double dt);          // sends enemies, changes the law every 15 seconds
Steering pilot(double dt);       // what the autopilot wants to do. It also plays for tests, a little more carefully
}
