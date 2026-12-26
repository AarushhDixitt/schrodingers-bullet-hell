// Work that takes long (downloads, unpacking) runs beside the window, so that it never freezes. When such a piece of work is
// finished, it hands what is left to do back to the window with later(), so that only one of them ever touches the lists.
#pragma once
#include "core/base.h"

namespace tasks {
void start(std::function<void()> work);          // runs beside everything else
void later(std::function<void()> fn);            // from there: do this in the window's own time
void settle();                                   // the window: does what has come in
}
