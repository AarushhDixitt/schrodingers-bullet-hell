// The daily experiment: one run a day that is the same for everyone. Endless on Graduate, without grants. Everything that
// matters comes from the date (see seeded:: in core/rng.h), with the same recipe as the web version, so both deal the same run.
// The first attempt each day is the one that counts.
#pragma once
#include "core/json.h"

namespace daily {
string today();                                            // "2026-12-25"
bool valid(const string& date);
string label(const string& date); string brief(const string& date); // "25 Dec 2026", "25 Dec"
const Json& record(const string& date);                    // {first, best, tries}, empty if it wasn't played
bool end();                                                // a daily run is over: true if it was the first attempt
string shareText();
}
