// The speed test:   SchrodingersBulletHell --speedtest   plays a few busy scenes by itself, as fast as the PC can, and
// writes how long each took to speed.txt next to the save. --speedtest 200: only so many pictures of each.
#pragma once
#include "core/base.h"

namespace speedtest {
extern bool on;
void start(int pictures);
bool tick();                                               // once per picture; false when all scenes are done
void finish();                                             // writes the file
}
