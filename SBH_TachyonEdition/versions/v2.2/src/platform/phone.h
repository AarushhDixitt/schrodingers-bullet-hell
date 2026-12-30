// What only a phone or a browser can do: buzz, keep a picture in the gallery, read text aloud. The Android parts are written in
// Java, in android/java, the browser's parts in JavaScript, in phone.cpp; this is the bridge to them. On a PC none of it does anything.
#pragma once
#include "core/base.h"

namespace phone {
#ifdef __ANDROID__
inline constexpr bool is = true, web = false;
#elif defined(__EMSCRIPTEN__)
inline bool is = false; inline constexpr bool web = true;    // the same page opens on phones and on computers: look() finds out
#else
inline constexpr bool is = false, web = false;
#endif
#ifdef __APPLE__
inline constexpr bool mac = true;                         // its keyboard has Option where others have Alt, and F11 belongs to the system
#else
inline constexpr bool mac = false;
#endif
bool buzzes();                                            // can it? iPhones never let a page do that
void look();                                              // is this a phone or a tablet? Only a browser has to ask
bool notch(double edges[4]);                              // the edges a browser wants to keep free: left, top, right, bottom, in points
void buzz(const vector<int>& ms);                         // how long to buzz, how long to wait, how long to buzz ...
bool keepPicture(const string& file, const string& name); // copies it into the gallery, where the other apps find it
string nameOf(const string& address);                     // a file that was picked has only an address ("content://..."): its name
void speak(const string& text, const string& voice, double volume);
vector<string> voices();
void copy(const string& text, std::function<void()> done); // to the clipboard. A browser may ask for one more tap
void askCode(const string& title, const string& say, std::function<void(const string&)> done); // a box to paste a code into, made by the browser because of its keyboard
void visit(const string& url);                            // opens a link
double zoom();                                            // pixels to a point, as Android has it now (0: not known)
}
