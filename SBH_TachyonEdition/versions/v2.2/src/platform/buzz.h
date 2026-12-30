// What the hands feel. A controller rumbles; a phone buzzes, also for sounds and for the buttons under the finger.
// The strengths are the web version's.
#pragma once
#include "core/base.h"

namespace buzz {
void start();                                    // listens for what the rules send (game/say.h, Rumble)
void sfx(const char* name, double value);        // every sound of a run passes here first, so it is felt even with the sound off
void press(const char* what, bool can);          // a button on the glass: "split", "fold", "dash", "focus". can: the move is available
void click(const char* kind);                    // the menus; the kinds are those of sound::click
}
