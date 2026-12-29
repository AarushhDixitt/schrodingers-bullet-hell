// Copies of the player's progress, made when the player asks for one. Each belongs to a version (saves.h).
#pragma once
#include "core/json.h"

namespace copies {
struct Copy { string folder, v, why; double when = 0, best = 0; };  // v: whose progress it is. best: the best score in it
vector<Copy> all();                               // the newest first
bool make(const string& v, const string& why);                     // false: there is no progress yet. If nothing changed since the last copy, that one counts
bool bringBack(const Copy& c, const string& v); // for version v.               // what is there now is copied first, so this can be undone too
Json read(const string& v);                       // the progress version v would start with
string when(double ms);                           // "today, 18:40", "24 Dec, 09:12"
}
