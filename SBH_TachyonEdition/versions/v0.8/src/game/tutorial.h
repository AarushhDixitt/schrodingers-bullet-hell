// The tutorial: learn by doing. One small situation after another, each with a key and a few words, and each waits until you
// have done it. Nothing in here can kill you.
#pragma once
struct TutorialDone {};                                          // sent when the last step is over

namespace tutorial {
void start(int step = 1);                                                    // called by a new run of that kind. step: where to begin, for trying things out
void update(double dt);
const char* move();                                              // the move this step is about: its button on the glass pulses. "" for none
}
