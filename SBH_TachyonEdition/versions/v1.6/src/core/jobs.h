// Jobs: work that can happen on the side while the game goes on (reading mp3 files, painting cats).
// A browser has no helpers: there the jobs wait in line until somebody has time for one.
#pragma once
#include "core/base.h"

namespace jobs {
void start();                                  // makes the helpers, one less than the PC has cores (4 at most)
void stop();                                   // lets the running jobs finish
void run(std::function<void()> job);           // some helper will do it soon
bool one();                                    // does the next job in line itself. false: there was none
int waiting();                                 // jobs not finished yet
void finish();                                 // helps along and waits until all are done
}
