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
#else
namespace windows { bool alone() { return true; } bool shiftHeld() { return false; } void dress(SDL_Window*) {} void tellVersion(const string&) {} bool update(const string&, const string&) { return false; } }
#endif
