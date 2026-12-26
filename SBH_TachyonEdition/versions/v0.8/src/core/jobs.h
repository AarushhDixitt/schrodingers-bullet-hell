// Jobs: work that can happen on the side while the game goes on (reading mp3 files, painting cats).
// On systems without threads (the later browser build) a job simply runs right away.
#pragma once
#include "core/base.h"

namespace jobs {
void start();                                  // makes the helpers, one less than the PC has cores (4 at most)
void stop();                                   // lets the running jobs finish
void run(std::function<void()> job);           // some helper will do it soon
int waiting();                                 // jobs not finished yet
void finish();                                 // helps along and waits until all are done
}
