#include "installer/work.h"
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <aclapi.h>
#include <sddl.h>
#include <set>

namespace work {
static const wchar_t *KEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\SchrodingersBulletHell.Cpp", *EXE = L"SchrodingersBulletHell.exe", *LIST = L"installed.txt", *GONE = L"Uninstall.exe", *OUR = L"Schrodingers Bullet Hell";
static const string NAME = "Schrödinger's Bullet Hell: " SBH_EDITION " Edition", LINK = "Schrödinger's Bullet Hell - " SBH_EDITION " Edition.lnk", HEAD = "Schrödinger's Bullet Hell. Uninstall.exe removes exactly these files:";

std::wstring wide(std::string_view s) { std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0)), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size())); return w; }
string narrow(std::wstring_view w) { string s(size_t(WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr)), 0); WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), int(s.size()), nullptr, nullptr); return s; }

static const std::wstring EDITION = wide(SBH_EDITION);

// ----- small helpers -----
static fs::path known(const KNOWNFOLDERID& id) { PWSTR p = nullptr; fs::path r; if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_CREATE, nullptr, &p))) r = p; CoTaskMemFree(p); return r; }
static string readKey(const wchar_t* name) { wchar_t v[1024]; DWORD n = sizeof v; return RegGetValueW(HKEY_CURRENT_USER, KEY, name, RRF_RT_REG_SZ, nullptr, v, &n) == ERROR_SUCCESS ? narrow(v) : ""; }
static bool readFile(const fs::path& p, string& out) {
  HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
  out.assign(GetFileSize(f, nullptr), 0); DWORD n = 0; bool ok = ReadFile(f, out.data(), DWORD(out.size()), &n, nullptr) && n == out.size(); CloseHandle(f); return ok;
}
static bool writeFile(const fs::path& p, std::string_view s) { // beside it first, then swapped
  fs::path t = p; t += L".new"; std::error_code e; fs::create_directories(p.parent_path(), e);
  HANDLE f = CreateFileW(t.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return false;
  DWORD n = 0; bool ok = WriteFile(f, s.data(), DWORD(s.size()), &n, nullptr) && n == s.size(); CloseHandle(f);
  if (ok && MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) return true; DeleteFileW(t.c_str()); return false;
}
static bool open(const fs::path& exe) { // Windows doesn't let anyone write to a program that is open
  HANDLE f = CreateFileW(exe.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr); if (f != INVALID_HANDLE_VALUE) { CloseHandle(f); return false; } DWORD e = GetLastError(); return e == ERROR_SHARING_VIOLATION || e == ERROR_ACCESS_DENIED;
}
static vector<string> listIn(const fs::path& folder) { // what an earlier installation put there
  string s; vector<string> v; if (!readFile(folder / LIST, s) || s.compare(0, HEAD.size(), HEAD)) return v;
  for (size_t i = s.find('\n'); i != string::npos && i + 1 < s.size();) { size_t e = s.find('\n', ++i); string l = s.substr(i, e == string::npos ? e : e - i); while (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.empty()) v.push_back(l); i = e; }
  return v;
}
static bool running(const fs::path& folder) { // the launcher or one of the versions. They get three seconds, because the launcher starts an update just before it closes
  auto list = listIn(folder); list.push_back(narrow(EXE)); for (int i = 0;; i++) { bool any = false; for (auto& l : list) any = any || (l.ends_with(".exe") && l != narrow(GONE) && open(folder / wide(l))); if (!any || i == 30) return any; Sleep(100); }
}
static bool shortcut(const string& l) { return l.size() > 4 && l.ends_with(".lnk"); }
static void erase(const fs::path& folder, const string& l) { // one line of the list
  fs::path p = wide(l); if (shortcut(l) ? !p.is_absolute() : p.has_root_path() || l.find("..") != string::npos) return; if (!shortcut(l)) p = folder / p;
  for (int i = 0; i < 20 && !DeleteFileW(p.c_str()); i++) { DWORD e = GetLastError(); if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) break; if (e == ERROR_ACCESS_DENIED) SetFileAttributesW(p.c_str(), FILE_ATTRIBUTE_NORMAL); Sleep(100); } // the uninstaller in the folder may need a moment to close
}
static void tidy(const fs::path& folder, const vector<string>& list) { // removes folders that are empty now, the deepest first. Windows refuses if something is still in one
  std::set<fs::path> in; for (auto& l : list) if (!shortcut(l)) for (fs::path p = fs::path(wide(l)).parent_path(); !p.empty(); p = p.parent_path()) in.insert(p);
  for (auto i = in.rbegin(); i != in.rend(); ++i) RemoveDirectoryW((folder / *i).c_str());
}
static void leave(const fs::path& folder) { RemoveDirectoryW(folder.c_str()); if (folder.parent_path().filename() == OUR) RemoveDirectoryW(folder.parent_path().c_str()); } // the game's folder and the one around it, if they are empty
static bool link(const fs::path& at, const fs::path& folder) {
  IShellLinkW* l = nullptr; IPersistFile* f = nullptr; bool ok = false; fs::path exe = folder / EXE;
  if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_IShellLinkW, reinterpret_cast<void**>(&l)))) {
    l->SetPath(exe.c_str()); l->SetWorkingDirectory(folder.c_str()); l->SetIconLocation(exe.c_str(), 0); l->SetDescription(L"Be in several places at once");
    if (SUCCEEDED(l->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&f)))) { ok = SUCCEEDED(f->Save(at.c_str(), TRUE)); f->Release(); } l->Release();
  }
  return ok;
}

// ----- where -----
string there() { string at = readKey(L"InstallLocation"); return !at.empty() && holdsGame(wide(at)) ? readKey(L"DisplayVersion") : ""; }
bool holdsGame(const fs::path& folder) { return !listIn(folder).empty(); }
fs::path usual() { if (!there().empty()) return wide(readKey(L"InstallLocation")); return known(FOLDERID_LocalAppData) / L"Programs" / OUR / EDITION; } // a folder of its own: room for other versions beside it
fs::path settle(const fs::path& typed) {
  std::error_code e; fs::path p = typed.lexically_normal(); if (!p.has_filename()) p = p.has_relative_path() ? p.parent_path() : p; // without the \ at the end
  if (!fs::exists(p, e) || holdsGame(p) || (fs::is_directory(p, e) && fs::is_empty(p, e) && p.has_relative_path())) return p;
  return p.filename() == OUR ? p / EDITION : p / OUR / EDITION;
}

// ----- permission -----
static bool locked(const fs::path& to) { // tries it out: a file if the folder is there, otherwise a new folder in the nearest one that is (in C:\ everyone may make folders, but not files)
  std::error_code e; fs::path at = to; while (!fs::exists(at, e) && at.has_relative_path()) at = at.parent_path(); if (!fs::exists(at, e)) return false; // no such disk: permission wouldn't help
  fs::path t = at / L"sbh-try.tmp"; if (at != to) { if (CreateDirectoryW(t.c_str(), nullptr)) { RemoveDirectoryW(t.c_str()); return false; } return GetLastError() == ERROR_ACCESS_DENIED; }
  HANDLE f = CreateFileW(t.c_str(), GENERIC_WRITE | DELETE, 0, nullptr, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, nullptr); if (f != INVALID_HANDLE_VALUE) { CloseHandle(f); return false; } return GetLastError() == ERROR_ACCESS_DENIED;
}
static std::wstring me() { // the account that runs this program, like S-1-5-21-...
  HANDLE t; std::wstring s; if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) return s;
  alignas(TOKEN_USER) BYTE b[256]; DWORD n = 0; PWSTR p = nullptr; if (GetTokenInformation(t, TokenUser, b, sizeof b, &n) && ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(b)->User.Sid, &p)) { s = p; LocalFree(p); } CloseHandle(t); return s;
}
string unlock(const fs::path& folder, void* window) {
  if (!folder.is_absolute() || !locked(folder)) return "";
  wchar_t own[1024]; GetModuleFileNameW(nullptr, own, 1024); std::wstring line = L"\"/OPEN=" + folder.wstring() + L"\" /FOR=" + me();
  SHELLEXECUTEINFOW x{}; x.cbSize = sizeof x; x.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC; x.hwnd = HWND(window); x.lpVerb = L"runas"; x.lpFile = own; x.lpParameters = line.c_str(); x.nShow = SW_SHOWNORMAL;
  if (!ShellExecuteExW(&x)) return GetLastError() == ERROR_CANCELLED ? "This folder needs your permission, and Windows got a no. Try again and say yes, or choose another folder." : "Windows doesn't let me write in that folder. Please choose another one.";
  if (x.hProcess) { WaitForSingleObject(x.hProcess, INFINITE); CloseHandle(x.hProcess); }
  return locked(folder) ? "Windows doesn't let me write in that folder. Please choose another one." : "";
}
static bool allow(const fs::path& folder, PSID who) { // adds one line to the folder's list of who may do what, for everything in it too. The other lines stay
  PACL old = nullptr, fresh = nullptr; PSECURITY_DESCRIPTOR d = nullptr; std::wstring name = folder.wstring(); if (GetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &old, nullptr, &d) != ERROR_SUCCESS) return false;
  EXPLICIT_ACCESSW a{}; a.grfAccessPermissions = FILE_GENERIC_READ | FILE_GENERIC_WRITE | FILE_GENERIC_EXECUTE | DELETE; a.grfAccessMode = GRANT_ACCESS; a.grfInheritance = SUB_CONTAINERS_AND_OBJECTS_INHERIT; a.Trustee.TrusteeForm = TRUSTEE_IS_SID; a.Trustee.TrusteeType = TRUSTEE_IS_USER; a.Trustee.ptstrName = static_cast<LPWSTR>(who);
  bool ok = SetEntriesInAclW(1, &a, old, &fresh) == ERROR_SUCCESS && SetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, fresh, nullptr) == ERROR_SUCCESS; if (fresh) LocalFree(fresh); LocalFree(d); return ok;
}
bool openUp(const fs::path& folder, const std::wstring& who) {
  if (!folder.is_absolute() || settle(folder) != folder) return false; // only a new folder, an empty one or the game's own. Never one with other things in it
  PSID sid = nullptr; if (!ConvertStringSidToSidW(who.c_str(), &sid)) return false; std::error_code e; fs::create_directories(folder, e);
  bool ok = fs::is_directory(folder, e) && allow(folder, sid); if (ok && folder.parent_path().filename() == OUR) allow(folder.parent_path(), sid); LocalFree(sid); return ok; // the one around it as well, so that it can go when the game goes
}

// ----- in -----
string ready(const fs::path& to) { return !to.is_absolute() ? "That isn't a folder. It should look like C:\\Games\\Schrodingers Bullet Hell." : running(to) ? "The game is still open. Close it, then try again." : ""; }
string install(const Archive& pack, std::string_view uninstaller, const Job& job) {
  const fs::path& to = job.folder; if (string why = ready(to); !why.empty()) return why;
  std::error_code e; fs::create_directories(to, e); if (!fs::is_directory(to, e)) return "Windows doesn't let me make that folder. Please choose another one.";
  if (auto s = fs::space(to, e); !e && s.available < pack.size() + uninstaller.size() + job.size + 4'000'000) return "There isn't enough room on that disk.";
  const char* BROKEN = "The download arrived damaged. Please try again."; string s; for (auto& f : pack.entries) if (!pack.unpack(f, s)) return BROKEN; // before anything is touched
  vector<string> before = listIn(to), now; for (auto& f : pack.entries) now.push_back(f.name); now.push_back(narrow(GONE)); now.push_back(narrow(LIST));
  for (auto& b : before) if (b.starts_with("versions/")) now.push_back(b); // the versions of the game belong to the launcher, they stay
  vector<fs::path> links; const std::wstring l = wide(LINK); for (auto& [wanted, where] : {std::pair{job.desktop, FOLDERID_Desktop}, {job.menu, FOLDERID_Programs}}) if (fs::path p = known(where) / l; job.update ? fs::exists(p, e) : wanted) links.push_back(p); for (auto& p : links) now.push_back(narrow(p.wstring()));
  // the list comes first: even an installation that stops halfway can be removed
  string list = HEAD + "\r\n"; for (auto& s : now) list += s + "\r\n"; for (auto& s : before) if (std::find(now.begin(), now.end(), s) == now.end()) list += s + "\r\n";
  auto failed = [&](const string& why) { if (before.empty()) { for (auto& s : now) erase(to, s); tidy(to, now); leave(to); } return why; };
  if (!writeFile(to / LIST, list)) return failed("Windows doesn't let me write in that folder. Please choose another one.");
  for (auto& f : pack.entries) {
    if (!pack.unpack(f, s)) return failed(BROKEN);
    if (!writeFile(to / wide(f.name), s)) return failed("Could not write " + f.name + ". Is the game open, or the disk full?");
  }
  if (!writeFile(to / GONE, uninstaller)) return failed("Could not write the uninstaller.");
  vector<string> old; for (auto& b : before) if (std::find(now.begin(), now.end(), b) == now.end()) { erase(to, b); old.push_back(b); } tidy(to, old); // what the new version no longer has
  for (auto& p : links) link(p, to); list = HEAD + "\r\n"; for (auto& f : now) list += f + "\r\n"; writeFile(to / LIST, list);
  HKEY k; if (RegCreateKeyExW(HKEY_CURRENT_USER, KEY, 0, nullptr, 0, KEY_WRITE, nullptr, &k, nullptr) == ERROR_SUCCESS) {
    auto text = [&](const wchar_t* name, const std::wstring& v) { RegSetValueExW(k, name, 0, REG_SZ, reinterpret_cast<const BYTE*>(v.c_str()), DWORD((v.size() + 1) * 2)); }; auto number = [&](const wchar_t* name, DWORD v) { RegSetValueExW(k, name, 0, REG_DWORD, reinterpret_cast<const BYTE*>(&v), 4); };
    std::wstring un = L"\"" + (to / GONE).wstring() + L"\""; text(L"DisplayName", wide(NAME)); text(L"DisplayVersion", wide(job.v)); text(L"Publisher", L"AarushhDixitt"); text(L"DisplayIcon", (to / EXE).wstring()); text(L"InstallLocation", to.wstring()); text(L"UninstallString", un); text(L"QuietUninstallString", un + L" /S");
    number(L"EstimatedSize", DWORD((pack.size() + uninstaller.size() + job.size) / 1024)); number(L"NoModify", 1); number(L"NoRepair", 1); RegCloseKey(k);
  }
  SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr); return "";
}

// ----- out -----
string remove(const fs::path& folder, bool progressToo, std::atomic<double>& done) {
  auto list = listIn(folder); if (list.empty()) return "The game isn't in this folder, or its installed.txt is missing.";
  if (running(folder)) return "The game is still open. Close it, then try again.";
  double n = 0; const string last = narrow(LIST); for (auto& l : list) { if (l != last) erase(folder, l); done = 0.95 * ++n / double(list.size()); } erase(folder, last);
  tidy(folder, list); leave(folder);
  if (fs::path(wide(readKey(L"InstallLocation"))) == folder) RegDeleteKeyW(HKEY_CURRENT_USER, KEY);
  if (progressToo) { std::error_code e; fs::path save = known(FOLDERID_RoamingAppData) / L"SchrodingersBulletHell"; if (fs::is_directory(save, e)) { std::wstring from = save.wstring() + L'\0'; SHFILEOPSTRUCTW op{}; op.wFunc = FO_DELETE; op.pFrom = from.c_str(); op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI; SHFileOperationW(&op); } } // into the Recycle Bin, not gone for good
  SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr); done = 1; return "";
}
bool play(const fs::path& folder) { return reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", (folder / EXE).c_str(), nullptr, folder.c_str(), SW_SHOWNORMAL)) > 32; }
}
