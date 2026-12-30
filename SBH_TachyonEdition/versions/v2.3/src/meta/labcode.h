// Lab codes: a setup of the laboratory as a short word to send to a friend, like LAB1-0C000-2G08E-... Unlike a save code it holds no
// progress and isn't secret. Cloud Edition writes and reads exactly the same codes.
#pragma once
#include "core/base.h"

namespace labcode {
struct Setup { vector<string> laws; string boss; int cats = 0; vector<string> cheats; vector<std::pair<string, int>> things; }; // cats: how many times doubled, 5 to 8, or 0 for the usual. things: what was called, and how often
string write(const Setup& s);
bool read(std::string_view code, Setup& s);                // false: not a lab code, or one with a mistake in it. Finds the code inside a longer message
}
