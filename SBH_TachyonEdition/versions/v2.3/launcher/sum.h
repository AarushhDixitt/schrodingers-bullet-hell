// SHA-256: a fingerprint of a file, 64 letters long. If even one bit of a download is different, so is its fingerprint. The list
// of versions says what it has to be, so the launcher never unpacks or starts a file that isn't exactly the one that was published.
#pragma once
#include "core/base.h"
string sha256(std::string_view data);
