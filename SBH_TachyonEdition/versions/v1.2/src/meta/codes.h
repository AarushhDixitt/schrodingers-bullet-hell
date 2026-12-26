// Save codes: "QCAT5-" and then hexadecimal digits. The save, packed small, scrambled and sealed, so that nobody can read it
// or change a number in it by hand. Cloud Edition writes and reads exactly the same codes. In a file on the player's own
// computer this can only be a lock against curiosity: whoever reads this source can write codes too.
#pragma once
#include "core/base.h"

namespace codes {
string pack(const string& text);                           // the code for this text
bool unpack(std::string_view code, string& text);          // false: something about the code is wrong. It has to start with QCAT5-
}
