// The save: what the player has reached, earned and seen. It is one JSON document with the same shape as the web version's, so
// a save code from there works here and the other way round. meta/progress.h answers questions about it.
#pragma once
#include "core/json.h"

namespace save {
extern Json d;
Json fresh();                                              // the save of somebody who has never played
void load(); void write();
void soon();                                               // write it within a few seconds, not on every small change
void tick(double dt);
void settle(const Json& old);                              // makes `old` the save, and fills in whatever is missing
void reset();
double nowMs();                                            // the time the way the web version writes it: milliseconds since 1970
bool grantsOn();                                           // grants count, unless the player switched them off or plays the daily
int grant(const char* id);                                 // the level you have bought of a grant, whether they count or not

// save codes: the whole save as one long word, "QCAT5-..." (codes.h)
string code();
string why(const string& code, Json* out = nullptr);       // what is wrong with a code; "" if nothing is
string take(const string& code);                           // the save becomes the one in the code, the old one is kept. "", or what is wrong
bool canUndo(); bool undo();
}
