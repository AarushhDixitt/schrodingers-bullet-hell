// The versions: which ones there are, which of them are on this PC, and how they come and go.
//
//   <home>/SchrodingersBulletHell.exe      the launcher itself
//   <home>/launcher/                       its pages, pictures and fonts
//   <home>/versions/1.3/                   the game, one folder for each version, so that they never mix
//   <home>/installed.txt                   every file, for the uninstaller (installer/work.cpp). A new version is added to it
//
// On a Mac the launcher is an app in Applications, <home> is the save folder or one the player chose, and there is no list:
//   <home>/versions/2.1/Schrödinger's Bullet Hell.app
//
// What exists is in versions.json on GitHub: number, name, date, where its .zip is, and the fingerprint the .zip has to have.
// Under "mac" stands the same for its .dmg.
#pragma once
#include "core/json.h"
#include "launcher/net.h"

namespace shelf {
struct Version { string v, name, text, date, file, sum; double bytes = 0; bool here = false, there = false; }; // here: on this PC. there: can be downloaded right now. text: what was new in it
void start(const string& home);
const string& home();
const vector<Version>& all();                     // the newest first
const Version* find(const string& v);
const Version* newest();                          // of all, on this PC or not
const Version* best();                            // the newest one on this PC, nullptr if there is none
bool newer(const string& a, const string& b);     // "1.10" is newer than "1.9"

void look(const string& from, std::function<void(bool online)> then); // asks GitHub. from: where versions.json is
struct Setup { string v, file, sum; double bytes = 0; }; const Setup& setup(); double launcherBytes(); // the newest installer. It fetches a newer launcher, too

// These run beside the window (tasks.h) and give back "" or what went wrong
string bring(const Version& v, net::Watch& w);    // downloads it and puts it on the shelf
string fetch(const string& url, const string& sum, double bytes, net::Watch& w, string& out); // downloads a file and compares its fingerprint
string unpack(const string& v, string zip);       // the second half of bring()
string bringSetup(const Setup& s, net::Watch& w, string& at); // at: where the installer is now
bool whole(const string& v);                      // is every file of it as it should be?
string drop(const string& v);                     // takes it off the PC
void again();                                     // something came or went: looks at the folder again
string program(const string& v);                  // the .exe

// For the installer (installer/setup.cpp): the newest launcher and the newest game that can be downloaded right now
constexpr const char* ONLINE = "https://raw.githubusercontent.com/AarushhDixitt/schrodingers-bullet-hell/main/SBH_TachyonEdition/versions.json";
struct Offer { Setup launcher; Version game; };
string offer(const string& from, Offer& o);
void use(const string& home);                     // from now on, that folder is home
}
