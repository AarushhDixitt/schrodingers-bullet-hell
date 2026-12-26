// Copies of the player's progress. All versions share one save, and an older version may not understand everything a newer one
// has written. So a copy is made before an older one starts, and whenever the player asks for one.
#pragma once
#include "core/json.h"

namespace copies {
struct Copy { string folder, why; double when = 0, best = 0; bool run = false; };  // best: the best score in it. run: with an unfinished run
vector<Copy> all();                               // the newest first
bool make(const string& why);                     // false: there is no progress yet. If nothing changed since the last copy, that one counts
bool bringBack(const Copy& c);                    // what is there now is copied first, so this can be undone too
string when(double ms);                           // "today, 18:40", "24 Dec, 09:12"
Json save(), run();                               // the progress as it is now
}
