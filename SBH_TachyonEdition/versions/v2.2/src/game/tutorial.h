// The tutorial: learn by doing. One new idea per step. It says what to do and why in a line each and waits until you have
// done it (what needs practice, twice: first with nothing at stake, then for real). Then it says what just happened, with
// nothing flying around, until you press Next. There is no clock, only a Skip button when a step takes long. Nothing in
// here can kill you. The words stand in a box of the page engine, see screens/lesson.cpp.
#pragma once
#include "core/base.h"
struct TutorialDone {};                                          // sent when the last step is over

namespace tutorial {
struct Lesson { bool on = false, ok = false, skip = false, last = false; int at = 0, of = 0; string name, say, why, cap, how; }; // what the box says. ok: done, waiting for Next. skip: it may be skipped. how: "hold" or "press", before the key
Lesson lesson();
void next(); void again();                                       // the two buttons. next: does nothing before the step is done or may be skipped
extern double top;                                               // where the box begins on the screen, in points: the camera keeps the cats above it. 0: no box
int marks();                                                     // the corners on the cat a fold lands on: 0 not explained yet, 1 as in a run, 2 clear
void start(int step = 1);                                        // called by a new run of that kind. step: where to begin, for trying things out
void update(double dt);
const char* move();                                              // the move this step is about: its button on the glass pulses. "" for none
}
