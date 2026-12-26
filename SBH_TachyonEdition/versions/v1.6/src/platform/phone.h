// What only a phone can do: buzz, keep a picture in its gallery, read text aloud. The phone's own parts are written in Java,
// in android/java; this is the bridge to them. On a PC none of it does anything.
#pragma once
#include "core/base.h"

namespace phone {
#ifdef __ANDROID__
inline constexpr bool is = true;
#else
inline constexpr bool is = false;
#endif
void buzz(const vector<int>& ms);                         // how long to buzz, how long to wait, how long to buzz ...
bool keepPicture(const string& file, const string& name); // copies it into the gallery, where the other apps find it
string nameOf(const string& address);                     // a file that was picked has only an address ("content://..."): its name
void speak(const string& text, const string& voice, double volume);
vector<string> voices();
double zoom();                                            // pixels to a point, as Android has it now (0: not known)
}
