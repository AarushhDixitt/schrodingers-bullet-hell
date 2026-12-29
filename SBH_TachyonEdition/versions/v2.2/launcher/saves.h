// Whose progress is it? Each version has its own. Only an update takes the progress along: when a version starts for the first
// time and is newer than all that have been played, it gets a copy of the newest one's. An older version starts from nothing.
//
// Every version reads its progress from the same place, the save folder, and the old ones can't be taught another. So the launcher
// changes what lies there before a version starts:
//
//   <save folder>/save.json, run.json      the progress of the version named in progress/now.txt
//   <save folder>/progress/1.1/            the progress of 1.1 while another one has the place
//
// The settings (sound, controls ...) are no progress; all versions share them.
#pragma once
#include "core/base.h"

namespace saves {
inline constexpr const char* PARTS[] = {"run.json", "save.json"}; // save.json always goes last: where it is, the rest is too
void start(const string& newest);                 // newest: the newest version on this PC. What was there before the launcher belongs to it. Also finishes a change that was cut off
string turn(const string& v);                     // v is about to start: puts its progress in place. "" or what went wrong
string home(const string& v);                     // the folder where v's progress is or would be
string find(const string& v);                     // the folder whose progress v would find if it started now, so also what it would take over. "" if none
}
