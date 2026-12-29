// What the installer does to the PC: files, shortcuts and the entry under "Installed apps". All of it is written down
// in installed.txt, so that removing the game removes exactly that.
//
// Administrator rights: most folders need none. Program Files does, so there unlock() starts this program a second time
// with a question from Windows ("Do you want to allow this app to make changes?"). That second one runs openUp() and
// nothing else: it makes the game's folder and lets the player write in it. The first one then goes on as always, so the
// shortcuts land on the right desktop, and updating or removing the game later doesn't have to ask again.
#pragma once
#include "installer/archive.h"
#include <atomic>
#include <filesystem>

namespace work {
namespace fs = std::filesystem;
struct Job { fs::path folder; bool desktop = true, menu = true, update = false; string v; u64 size = 0; }; // update: only shortcuts that are still there. v and size: of the game, for Windows' list of apps

fs::path usual();                         // where the game goes if nobody says otherwise: where it already is, or the user's own Programs folder
string there();                           // the version that is installed already, "" if none
bool holdsGame(const fs::path& folder);   // did this installer fill that folder?
fs::path settle(const fs::path& typed);   // a folder with other things in it gets a new one inside, so that nothing mixes
string unlock(const fs::path& folder, void* window);    // before install and remove: asks Windows for permission if the folder needs it. "" or what went wrong
bool openUp(const fs::path& folder, const std::wstring& who);                         // the part that runs as administrator. who: the player's account, as a SID
string ready(const fs::path& folder);     // before anything is downloaded: could it go there? "" or what is in the way
string install(const Archive& pack, std::string_view uninstaller, const Job& job);      // the launcher. "" or what went wrong
string remove(const fs::path& folder, bool progressToo, std::atomic<double>& done);
bool play(const fs::path& folder);        // opens the launcher

std::wstring wide(std::string_view s);    // Windows wants its texts in UTF-16
string narrow(std::wstring_view s);
}
