// Going on with a run later. It is written down at the start of every wave (a Research programme at the map), so closing the
// game doesn't lose it. A cat lost after that is taken off the saved lives as well: closing the game in the middle of a wave
// can't win one back. One run at a time, in run.json.
#pragma once
#include "core/json.h"

namespace runsave {
void start();                                              // listens to the game
const Json& saved();                                       // the run that waits, empty if there is none
bool any();
string where(); string what();                             // "wave 7", "Graduate · 3 lives"
string where(const Json& run);                             // the same, from run.json as the launcher reads it
void go();                                                 // go on with it
void suspend();                                            // the player leaves for the title: the run stays saved instead of ending. Ends it if it can't be saved
void mark();                                               // how it stands now, for the record if it is never continued
void abandon();                                            // a new run takes its place: the old one goes on the record as it was left
void clear();
}
