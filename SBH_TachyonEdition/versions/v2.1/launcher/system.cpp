#include "launcher/system.h"
#ifdef _WIN32
#include <windows.h>
#include <dwmapi.h>
#include <SDL3/SDL_video.h>

namespace windows {
static const wchar_t* TITLE = L"Schr\u00f6dinger\u2019s Bullet Hell, launcher";
static std::wstring wide(std::string_view s) { std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0)), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size())); return w; }
bool alone() {
  for (int i = 0;; i++) {
    HANDLE m = CreateMutexW(nullptr, FALSE, L"SchrodingersBulletHell.Launcher"); if (GetLastError() != ERROR_ALREADY_EXISTS) return true; CloseHandle(m); if (i == 15) return false; // Windows takes the name away when a program ends
    if (HWND w = i ? nullptr : FindWindowW(nullptr, TITLE)) { ShowWindow(w, IsIconic(w) ? SW_RESTORE : SW_SHOW); SetForegroundWindow(w); } Sleep(100); // the other one may be closing at this very moment, so it gets a second and a half
  }
}
void dock(bool) {} bool called() { return false; }
bool shiftHeld() { return GetAsyncKeyState(VK_SHIFT) & 0x8000; }
void dress(SDL_Window* w) { HWND h = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(w), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr)); int round = 2; if (h) DwmSetWindowAttribute(h, 33, &round, sizeof round); } // 33: how the corners look. Windows 10 doesn't know it and keeps them square
void tellVersion(const string& v) {
  HKEY k; if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\SchrodingersBulletHell.Cpp", 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS) return;
  std::wstring s = wide(v); RegSetValueExW(k, L"DisplayVersion", 0, REG_SZ, reinterpret_cast<const BYTE*>(s.c_str()), DWORD((s.size() + 1) * 2)); RegCloseKey(k);
}
bool update(const string& setup, const string& home) {
  std::wstring h = wide(home); while (!h.empty() && (h.back() == L'\\' || h.back() == L'/')) h.pop_back(); std::wstring line = L"\"" + wide(setup) + L"\" /S /RUN \"/D=" + h + L"\""; STARTUPINFOW s{}; s.cb = sizeof s; PROCESS_INFORMATION p{};
  if (!CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &s, &p)) return false; CloseHandle(p.hProcess); CloseHandle(p.hThread); return true;
}
}
#elif defined(__APPLE__) || defined(SBH_PRETEND_MAC)
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"
#include <SDL3/SDL_filesystem.h>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

namespace windows {
static string temp() { const char* t = getenv("TMPDIR"); string s = t && *t ? t : "/tmp"; return s.back() == '/' ? s : s + "/"; }
bool alone() { // macOS brings an open app to the front by itself. This is for a second copy of it in another folder
  int f = open((temp() + "SchrodingersBulletHell.Launcher").c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600); if (f < 0) return true; for (int i = 0; i < 16; i++) { if (!flock(f, LOCK_EX | LOCK_NB)) return true; usleep(100000); } close(f); return false;
}
#ifndef __APPLE__ // the real ones are in mac.mm
bool shiftHeld() { return false; } void dress(SDL_Window*) {} void dock(bool) {} bool called() { return false; }
string place() { string s = SDL_GetBasePath() ? SDL_GetBasePath() : ""; size_t e = s.rfind("/Contents/"); return e == string::npos ? "" : s.substr(0, e); }
#else
string place();
#endif
void tellVersion(const string&) {} // nobody asks: there is no list of installed programs with their numbers
// A program can't be swapped while it runs, so a small script does it: it waits until this one has closed. If macOS doesn't let it,
// the disk with the new launcher opens, and the player drags it onto Applications like the first time. (set -m: the script gets a
// group of its own, or macOS might end it together with the launcher)
bool update(const string& dmg, const string&) {
  static const char* SCRIPT = R"(me=$1; dmg=$2; app=$3; new="$(dirname "$app")/.new launcher.app"; disk=$(mktemp -d); old=$(mktemp -d); good=
while kill -0 "$me" 2> /dev/null; do sleep 0.2; done
if hdiutil attach -quiet -nobrowse -readonly -mountpoint "$disk" "$dmg"; then
  rm -rf "$new"
  if ditto "$disk"/*.app "$new" && codesign --verify --strict "$new" && mv "$app" "$old/old.app"; then
    if mv "$new" "$app"; then good=1; else mv "$old/old.app" "$app"; fi
  fi
  rm -rf "$new"; hdiutil detach -quiet "$disk" || hdiutil detach -quiet -force "$disk"
fi
[ $good ] && echo "the launcher is new" || echo "the launcher could not be changed"
if [ $good ]; then rm -rf "$old" "$dmg"; open "$app"; else
  open "$dmg"; osascript -e 'display dialog "macOS didn’t let the launcher change itself. Please drag the new one onto Applications, then open it." buttons {"OK"} default button 1 with title "Schrödinger’s Bullet Hell"'
fi
)";
  string app = place(), script = files::saveFolder() + "launcher/update.sh"; if (app.empty() || !files::write(script, SCRIPT)) return false;
  return !std::system(("set -m 2> /dev/null; /bin/bash " + shellWord(script) + str(" %d ", int(getpid())) + shellWord(dmg) + " " + shellWord(app) + " > " + shellWord(files::saveFolder() + "launcher/update.txt") + " 2>&1 &").c_str());
}
}
#else
namespace windows { bool alone() { return true; } bool shiftHeld() { return false; } void dress(SDL_Window*) {} void dock(bool) {} bool called() { return false; } void tellVersion(const string&) {} bool update(const string&, const string&) { return false; } }
#endif
