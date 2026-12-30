// The installer and the uninstaller: one program. With its fonts glued to its end it installs; without them it removes.
// It is small because it brings nothing itself: it downloads the newest launcher and the newest game into the folder you choose. From then on the launcher does everything.
//   setup.exe                      the window
//   setup.exe /S [/D=C:\Folder]    no window, for tests and for people with many PCs. The exit code is 0 if it worked
//   Uninstall.exe [/S] [/SAVES]    /SAVES: the player's progress goes too (into the Recycle Bin)
//   setup.exe /S /RUN /D=C:\Folder   what the launcher starts for an update: only the bar, no questions. Shortcuts that were thrown away stay away, and the launcher opens afterwards
//   /FROM=address                  of another versions.json, for tests
//   /OPEN=C:\Folder /FOR=account   what it starts itself with when a folder needs permission, see work.h
// One function, scene(), draws the whole window, with the game's own painter (src/draw/soft.h), so it looks the same on every PC. The real Windows buttons lie on top of it, so Tab, Space and Enter work
// like everywhere else, and each of them just shows the piece of the scene that is underneath it.
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"
#include "draw/soft.h"
#include "installer/work.h"
#include "launcher/shelf.h"
#include <windows.h>
#include <shlobj.h>
#include <shellapi.h>
#include <fstream>
#include <map>
#include <mutex>
#include <thread>

namespace fs = std::filesystem;
constexpr int W = 640, H = 440;                                            // of the window, on a screen at 100%
constexpr u32 NIGHT = 0x0c0a18, CHALK = 0xece7ff, DIM = 0x9a93c4, FAINT = 0x5f5890, RULE = 0x3a3166, CYAN = 0x4cf2ff, PINK = 0xff5fc0, GOLD = 0xffd84a;

enum class Page { Where, Working, Done, Failed, Ask, Gone };
enum Id { Edit = 100, Browse, Desktop, Menu, Saves, Go, Cancel, Play, Close, Back };
struct Button { Id id; string label; double x, y, w, h; enum Kind { Main, Quiet, Tick } kind; HWND at = nullptr; };

static Archive package; static work::Job job; static bool update = false; static std::wstring source; // update: started by the launcher. source: where versions.json is
// the download: what there is, how far it is, and whether it is being unpacked already
static shelf::Offer offer; static std::mutex asking; static std::atomic<bool> known{false}, unpacking{false}; static string offline; static net::Watch watch; static std::atomic<double> before{0}, part{0}, total{0};
static bool removing = false, saves = false; static fs::path removeFrom;
static Page page = Page::Where; static vector<Button> buttons; static std::atomic<double> done{0}; static double shown = 0, k = 1, now = 0; static string wrong, was; static int hover = 0;
static HWND window, edit; static HFONT editFont; static HBRUSH dark; static Image picture;

// The game's font reader (src/draw/font.cpp) asks these two. Here the data comes out of the package, or, when the game is
// being removed, from its folder, read before that is gone
static std::map<string, string> kept;
string files::data(const string& name) { if (auto i = kept.find(name); i != kept.end()) return i->second; string s; auto* e = package.find("launcher/" + name); if (e) package.unpack(*e, s); return s; }
void logLine(const char*, ...) {}
static string whole(const fs::path& p) { std::ifstream f(p, std::ios::binary); return string(std::istreambuf_iterator<char>(f), {}); }
// ... and the launcher's shelf (launcher/shelf.cpp) these, to put the game where the launcher expects it
bool files::read(const string& path, string& out) { std::ifstream f(fs::path(work::wide(path)), std::ios::binary); if (!f) return false; out.assign(std::istreambuf_iterator<char>(f), {}); return true; }
bool files::write(const string& path, std::string_view s) { // beside it first, then swapped
  fs::path p = work::wide(path), t = p; t += L".new"; { std::ofstream f(t, std::ios::binary); if (!f.write(s.data(), std::streamsize(s.size())).flush()) { f.close(); DeleteFileW(t.c_str()); return false; } }
  if (MoveFileExW(t.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) return true; DeleteFileW(t.c_str()); return false;
}
const string& files::saveFolder() { static const string none; return none; }

// ----- the download -----
static string ask() { std::lock_guard l(asking); if (known) return ""; string why = shelf::offer(source.empty() ? shelf::ONLINE : work::narrow(source), offer); offline = why; known = why.empty(); return why; } // once at the start, so that the window can say what comes, and again if that didn't work
static string megabytes(double b) { return str("%.1f", b / 1e6); }
static double arrived() { return before + part * watch.share; }
static string fetchAll() { // both are here, and whole, before anything on the PC is touched
  unpacking = false; before = part = total = 0; done = 0; watch.share = 0; if (string why = work::ready(job.folder); !why.empty()) return why; if (string why = ask(); !why.empty()) return why; if (watch.stop) return "Stopped.";
  auto& [l, g] = offer; shelf::use(work::narrow(job.folder.wstring())); std::error_code e; bool has = fs::exists(work::wide(shelf::program(g.v)), e) && shelf::whole(g.v); total = l.bytes + (has ? 0 : g.bytes); string launcher, game;
  auto get = [&](const string& url, const string& sum, double bytes, string& out) { watch.share = 0; part = bytes; string why = shelf::fetch(url, sum, bytes, watch, out); watch.share = 0; before = before + bytes; part = 0; return why; };
  if (string why = get(l.file, l.sum, l.bytes, launcher); !why.empty()) return why; if (!has) if (string why = get(g.file, g.sum, g.bytes, game); !why.empty()) return why; if (watch.stop) return "Stopped.";
  unpacking = true; Archive pack, all; const char* BROKEN = "The download arrived damaged. Please try again."; if (!pack.open(std::move(launcher)) || (!has && !all.open(game))) return BROKEN;
  job.v = g.v; job.size = has ? 0 : all.size(); if (string why = work::install(pack, package.program(), job); !why.empty()) return why; done = 0.95; if (!has) if (string why = shelf::unpack(g.v, std::move(game)); !why.empty()) return why; done = 1; return "";
}

// ----- drawing -----
static int px(double v) { return int(std::lround(v * k)); }
struct Sheet {
  SoftCanvas& c;
  double text(Type t, double size, const string& s, double x, double y, u32 col, double a = 1, double spacing = 0) { c.font = {t, size}; c.spacing = spacing; c.fillStyle = ink(col, a); c.fillText(s, x, y); return c.measureText(s); } // y: the line the letters stand on
  void middle(Type t, double size, const string& s, double x, double y, u32 col, double spacing = 0) { text(t, size, s, x - (fonts::width({t, size}, s, spacing) - spacing) / 2, y, col, 1, spacing); }
  double wrapped(Type t, double size, const string& s, double x, double y, double w, u32 col) { string line; double step = size * 1.5; for (size_t i = 0; i < s.size();) { size_t e = std::min(s.find(' ', i), s.size()); string word = s.substr(i, e - i), next = line.empty() ? word : line + " " + word; if (fonts::width({t, size}, next) > w && !line.empty()) { text(t, size, line, x, y, col); y += step; line = word; } else line = next; i = e + 1; } text(t, size, line, x, y, col); return y + step; }
  void fill(double x, double y, double w, double h, double r, u32 col, double a = 1) { if (w <= 0) return; c.beginPath(); c.roundRect(x, y, w, h, least(r, w / 2, h / 2)); c.fillStyle = ink(col, a); c.fill(); }
  void frame(double x, double y, double w, double h, double r, Paint p, double thick = 1) { c.beginPath(); c.roundRect(x, y, w, h, least(r, w / 2, h / 2)); c.strokeStyle = p; c.lineWidth = thick; c.stroke(); }
  void line(double x0, double y0, double x1, double y1, u32 col, double a) { c.strokeStyle = ink(col, a); c.lineWidth = 1; c.seg(x0, y0, x1, y1); }
  void cat(double x, double y, double s, u32 col, double a) { // the cat of the icon, x and y are its middle
    c.save(); c.translate(x, y); c.scale(s / 100); c.translate(-50, -47); c.join = Join::Round; c.beginPath(); c.moveTo(24, 82); c.quadraticCurveTo(18, 82, 18, 74); for (Vec v : {Vec{18, 40}, {24, 12}, {40, 30}, {60, 30}, {76, 12}, {82, 40}, {82, 74}}) c.lineTo(v.x, v.y); c.quadraticCurveTo(82, 82, 74, 82); c.closePath();
    for (int i = 4; i--;) { c.strokeStyle = ink(col, a * 0.06); c.lineWidth = 5 + i * 4; c.stroke(); } c.fillStyle = ink(col, a * 0.13); c.fill(); c.strokeStyle = ink(col, a); c.lineWidth = 2.7; c.stroke(); c.restore();
    for (double u : {34.0, 62.0}) fill(x + (u - 50) * s / 100, y - s * 0.01, s * 0.1, s * 0.1, s * 0.02, col, a);
  }
};

static void scene() {
  SoftCanvas c(px(W), px(H)); c.scale(k); Sheet s{c}; s.fill(0, 0, W, H, 0, NIGHT);
  for (int y = 30; y < H; y += 26) s.line(0, y + 0.5, W, y + 0.5, RULE, 0.3); s.line(58.5, 0, 58.5, H, PINK, 0.5); s.text(Type::HandBold, 22, removing ? "§0" : "§1", 20, 74, PINK);
  // two cats while the box is closed, one when it has been opened: they move together while the files are copied
  double apart = (page == Page::Done || page == Page::Gone ? 0 : 1 - easeInOut(clamp(shown, 0, 1))) * (15 + 3 * std::sin(now * 1.3)), a = page == Page::Gone ? 0.3 : 1; if (apart > 0.3) s.cat(548 - apart, 84 + apart * 0.5, 96, CYAN, 0.85); s.cat(548 + apart, 84 - apart * 0.5, 96, PINK, a);
  s.text(Type::Mono, 10.5, upper(SBH_EDITION " Edition" + (removing || !known ? string() : " · version " + offer.game.v)), 84, 44, DIM, 1, 1.6); double x = 84 + s.text(Type::TitleBlack, 37, "Schrödinger’s", 84, 86, CHALK); (void)x; s.text(Type::Title, 37, "Bullet Hell", 84, 126, CYAN);

  const double L = 84, R = W - 40; auto big = [&](const string& t) { s.text(Type::TextBold, 21, t, L, 184, CHALK); };
  if (page == Page::Where) {
    s.text(Type::Mono, 10.5, was.empty() ? "WHERE TO" : "WHERE IT IS", L, 178, GOLD, 1, 1.6); s.fill(L, 190, 400, 36, 5, 0x05040b); bool f = GetFocus() == edit; s.frame(L, 190.5, 400, 36, 5, ink(f ? CYAN : RULE), f ? 1.5 : 1);
    bool k = known; const string& v = offer.game.v; s.text(Type::TextItalic, 14, !k ? (offline.empty() || !was.empty() ? "Looking for the newest version ..." : "No internet right now. The launcher and the game have to be downloaded.") : was.empty() ? "Downloads " + str("%.0f", (offer.launcher.bytes + offer.game.bytes) / 1e6) + " MB: the launcher and version " + v + " of the game." : was == v ? "This version is installed already. You can install it again, your progress stays." : "Version " + was + " is installed. This makes it version " + v + ", your progress stays.", L, 250, DIM);
  } else if (page == Page::Working) {
    big(removing ? "Taking the cat out of the box" : "Putting the cat in the box"); s.fill(L, 212, R - L, 12, 6, 0x05040b); s.frame(L, 212, R - L, 12, 6, ink(RULE)); s.fill(L + 2, 214, (R - L - 4) * clamp(shown, 0, 1), 8, 4, CYAN); s.text(Type::Mono, 12, std::to_string(int(clamp(shown, 0, 1) * 100)) + "%", L, 248, DIM); if (!removing) s.text(Type::TextItalic, 14, unpacking ? "Unpacking" : total <= 0 ? "Looking for the newest version ..." : "Downloading the launcher and the game: " + megabytes(arrived()) + " of " + megabytes(total) + " MB", L, 292, DIM);
  } else if (page == Page::Done) {
    big("The cat is in the box."); string at = job.desktop && job.menu ? "on the desktop and in the Start menu" : job.desktop ? "on the desktop" : job.menu ? "in the Start menu" : "in " + work::narrow(job.folder.wstring());
    double y = s.wrapped(Type::Text, 15, "The launcher and version " + job.v + " of the game are installed. You’ll find the launcher " + at + ".", L, 214, R - L, CHALK); s.wrapped(Type::TextItalic, 14, "You don’t need this installer any more: the launcher gets every new version. To remove both one day: Windows Settings, Apps.", L, y + 6, R - L, DIM);
  } else if (page == Page::Failed) { big(removing ? "It’s still there." : "That didn’t work."); s.wrapped(Type::Text, 15, wrong, L, 214, R - L, CHALK); }
  else if (page == Page::Ask) { big("Remove the game?"); s.wrapped(Type::Text, 15, "This removes the game and its shortcuts from this PC.", L, 214, R - L, CHALK); s.text(Type::TextItalic, 14, saves ? "Your progress goes into the Recycle Bin." : "Your progress stays, in case you come back.", L, 292, DIM); }
  else { big("The box is empty."); s.wrapped(Type::Text, 15, saves ? "The game is gone. Your progress is in the Recycle Bin." : "The game is gone. Your progress is still here, in case you come back.", L, 214, R - L, CHALK); }

  for (auto& b : buttons) {
    bool in = b.at && GetFocus() == b.at, over = hover == b.id;
    if (b.kind == Button::Tick) { bool on = b.id == Desktop ? job.desktop : b.id == Menu ? job.menu : saves; double y = b.y + b.h / 2 - 9; s.fill(b.x + 3, y, 18, 18, 4, on ? CYAN : 0x05040b); s.frame(b.x + 3, y, 18, 18, 4, ink(on || over ? CYAN : FAINT)); if (on) { c.beginPath(); c.moveTo(b.x + 7.5, y + 9.5); c.lineTo(b.x + 10.8, y + 13); c.lineTo(b.x + 16.8, y + 5.5); c.strokeStyle = ink(0x05040b); c.lineWidth = 2.4; c.stroke(); } s.text(Type::Text, 15, b.label, b.x + 31, b.y + b.h / 2 + 5, over ? CHALK : 0xcfc8ee); if (in) s.frame(b.x, y - 3, 24, 24, 6, ink(CYAN, 0.8)); continue; }
    double r = b.h / 2; if (b.kind == Button::Main) { s.fill(b.x + 2, b.y + 2, b.w - 4, b.h - 4, r, over ? 0x2a2152 : 0x05040b); s.frame(b.x + 2, b.y + 2, b.w - 4, b.h - 4, r, c.linear(b.x, 0, b.x + b.w, 0, {{0, ink(CYAN)}, {1, ink(PINK)}}), 2); s.middle(Type::MonoBold, 14, b.label, b.x + b.w / 2, b.y + b.h / 2 + 5, CHALK, 2.4); }
    else { s.fill(b.x + 2, b.y + 2, b.w - 4, b.h - 4, r, over ? 0x2a2152 : NIGHT); s.frame(b.x + 2, b.y + 2, b.w - 4, b.h - 4, r, ink(over ? DIM : FAINT)); s.middle(Type::Mono, 11.5, b.label, b.x + b.w / 2, b.y + b.h / 2 + 4, over ? CHALK : DIM, 1.6); }
    if (in) s.frame(b.x + 6, b.y + 6, b.w - 12, b.h - 12, r - 4, ink(CYAN, 0.7));
  }
  picture = std::move(c.img); for (u32& p : picture.px) p = (p & 0xff00ff00) | (p & 255) << 16 | (p >> 16 & 255); // Windows wants blue first
}
static void redraw() { scene(); InvalidateRect(window, nullptr, FALSE); for (auto& b : buttons) InvalidateRect(b.at, nullptr, FALSE); }
static void copy(HDC to, int x, int y, int w, int h) { if (picture.px.empty()) return; BITMAPINFO b{}; b.bmiHeader = {sizeof b.bmiHeader, picture.w, -picture.h, 1, 32, BI_RGB, 0, 0, 0, 0, 0}; SetDIBitsToDevice(to, 0, 0, DWORD(w), DWORD(h), x, picture.h - y - h, 0, UINT(picture.h), picture.px.data(), &b, DIB_RGB_COLORS); }

// ----- the pages -----
static void place() { // after a new page, or on another screen
  for (auto& b : buttons) SetWindowPos(b.at, nullptr, px(b.x), px(b.y), px(b.w), px(b.h), SWP_NOZORDER | SWP_NOACTIVATE);
  if (editFont) DeleteObject(editFont); editFont = CreateFontW(-px(14.5), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI"); SendMessageW(edit, WM_SETFONT, WPARAM(editFont), TRUE); SetWindowPos(edit, nullptr, px(96), px(199), px(378), px(20), SWP_NOZORDER | SWP_NOACTIVATE); ShowWindow(edit, page == Page::Where ? SW_SHOW : SW_HIDE);
  redraw();
}
static string goes() { return was.empty() ? "INSTALL" : known && was == offer.game.v ? "REPAIR" : "UPDATE"; }
static void turnTo(Page p) {
  page = p; for (auto& b : buttons) DestroyWindow(b.at); buttons.clear(); hover = 0; using B = Button;
  switch (p) {
    case Page::Where: buttons = {{Browse, "BROWSE", 494, 188, 108, 40, B::Quiet}, {Desktop, "Shortcut on the desktop", 81, 270, 250, 30, B::Tick}, {Menu, "Shortcut in the Start menu", 81, 302, 250, 30, B::Tick}, {Go, goes(), 82, 360, 170, 48, B::Main}, {Cancel, "CANCEL", 262, 364, 110, 40, B::Quiet}}; break;
    case Page::Working: if (!removing && !unpacking) buttons = {{Cancel, "STOP", 82, 364, 110, 40, B::Quiet}}; break;
    case Page::Done: buttons = {{Play, "OPEN IT", 82, 360, 180, 48, B::Main}, {Close, "CLOSE", 272, 364, 110, 40, B::Quiet}}; break;
    case Page::Failed: buttons = {{Back, "TRY AGAIN", 82, 360, 180, 48, B::Main}, {Close, "CLOSE", 272, 364, 110, 40, B::Quiet}}; break;
    case Page::Ask: buttons = {{Saves, "Delete my progress too", 81, 246, 260, 30, B::Tick}, {Go, "REMOVE", 82, 360, 160, 48, B::Main}, {Cancel, "KEEP IT", 252, 364, 120, 40, B::Quiet}}; break;
    case Page::Gone: buttons = {{Close, "CLOSE", 82, 360, 140, 48, B::Main}}; break;
  }
  for (auto& b : buttons) b.at = CreateWindowExW(0, L"BUTTON", work::wide(b.label).c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0, 0, 1, 1, window, HMENU(INT_PTR(b.id)), nullptr, nullptr);
  for (auto& b : buttons) if (b.kind == Button::Main) SetFocus(b.at);
  place();
}
static void begin() { // the work is done beside the window, so that it never freezes
  if (!removing) { wchar_t t[1024]; GetWindowTextW(edit, t, 1024); std::wstring s = t; s.erase(0, s.find_first_not_of(L" \"")); while (!s.empty() && (s.back() == ' ' || s.back() == '"')) s.pop_back(); job.folder = s.empty() ? work::usual() : work::settle(s); SetWindowTextW(edit, job.folder.c_str()); }
  done = 0; shown = 0; before = part = total = 0; unpacking = false; watch.stop = false; turnTo(Page::Working);
  std::thread([] { CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); auto* why = new string(work::unlock(removing ? removeFrom : job.folder, window)); if (why->empty()) *why = removing ? work::remove(removeFrom, saves, done) : fetchAll(); CoUninitialize(); PostMessageW(window, WM_APP, 0, LPARAM(why)); }).detach();
}
static void browse() {
  IFileOpenDialog* d = nullptr; if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, reinterpret_cast<void**>(&d)))) return;
  DWORD o = 0; d->GetOptions(&o); d->SetOptions(o | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM); d->SetTitle(L"Where should the game go?"); IShellItem* i = nullptr; PWSTR p = nullptr;
  if (SUCCEEDED(d->Show(window)) && SUCCEEDED(d->GetResult(&i))) { if (SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH, &p))) { SetWindowTextW(edit, work::settle(p).c_str()); CoTaskMemFree(p); } i->Release(); } d->Release();
}
static void press(int id) {
  switch (id) {
    case Browse: browse(); break; case Desktop: job.desktop = !job.desktop; break; case Menu: job.menu = !job.menu; break; case Saves: saves = !saves; break;
    case Go: begin(); return; case Back: turnTo(removing ? Page::Ask : Page::Where); return; case Play: work::play(job.folder); DestroyWindow(window); return; case Cancel: if (page == Page::Working) { watch.stop = true; return; } [[fallthrough]]; case Close: DestroyWindow(window); return; default: return;
  }
  redraw();
}
static LRESULT CALLBACK events(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_CREATE: window = h; k = GetDpiForWindow(h) / 96.0; dark = CreateSolidBrush(RGB(5, 4, 11)); edit = CreateWindowExW(0, L"EDIT", job.folder.c_str(), WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 1, 1, h, HMENU(INT_PTR(Edit)), nullptr, nullptr); SetTimer(h, 1, 33, nullptr); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT p; HDC c = BeginPaint(h, &p); copy(c, 0, 0, picture.w, picture.h); EndPaint(h, &p); return 0; }
    case WM_DRAWITEM: { auto* d = reinterpret_cast<DRAWITEMSTRUCT*>(l); RECT r; GetWindowRect(d->hwndItem, &r); POINT p{r.left, r.top}; ScreenToClient(h, &p); copy(d->hDC, p.x, p.y, r.right - r.left, r.bottom - r.top); return TRUE; }
    case WM_CTLCOLOREDIT: SetTextColor(HDC(w), RGB(236, 231, 255)); SetBkColor(HDC(w), RGB(5, 4, 11)); return LRESULT(dark);
    case WM_SETCURSOR: { int id = HWND(w) == h ? 0 : GetDlgCtrlID(HWND(w)); if (id == Edit) id = 0; if (id != hover) { hover = id; redraw(); } if (id) { SetCursor(LoadCursor(nullptr, IDC_HAND)); return TRUE; } break; }
    case WM_COMMAND: if (LOWORD(w) == IDCANCEL) { if (page == Page::Working) watch.stop = true; else DestroyWindow(h); } else if (LOWORD(w) == IDOK) { for (auto& b : buttons) if (b.kind == Button::Main) { press(b.id); break; } } else if (LOWORD(w) == Edit) { if (HIWORD(w) == EN_SETFOCUS || HIWORD(w) == EN_KILLFOCUS) redraw(); } else if (HIWORD(w) == BN_CLICKED || HIWORD(w) == BN_DOUBLECLICKED) press(LOWORD(w)); return 0;
    case WM_TIMER: { now += 0.033; if (page == Page::Working && !removing) { if (!unpacking && total > 0) done = 0.92 * arrived() / total; else if (unpacking && !buttons.empty()) { turnTo(Page::Working); return 0; } } double to = done; if (page == Page::Working) { shown = least(to, shown + most(0.012, (to - shown) * 0.12)); if (to >= 1 && shown >= 1) { if (update) { work::play(job.folder); DestroyWindow(h); } else turnTo(removing ? Page::Gone : Page::Done); return 0; } } POINT p; GetCursorPos(&p); if (hover) { HWND at = WindowFromPoint(p); if (at != h && GetParent(at) != h) hover = 0; } static HWND f; bool other = f != GetFocus(); f = GetFocus(); scene(); RECT r{px(440), 0, px(W), px(150)}; InvalidateRect(h, page == Page::Working ? nullptr : &r, FALSE); if (other) redraw(); return 0; }
    case WM_APP: { std::unique_ptr<string> why(reinterpret_cast<string*>(l)); if (why->empty()) return 0; shown = 0; if (update) { if (*why != "Stopped.") MessageBoxW(h, work::wide("The update didn’t work. " + *why).c_str(), L"Schrödinger's Bullet Hell", MB_ICONWARNING); work::play(job.folder); DestroyWindow(h); } else if (*why == "Stopped.") turnTo(Page::Where); else { wrong = *why; turnTo(Page::Failed); MessageBeep(MB_ICONWARNING); } return 0; } // if it worked, the page turns when the bar is full
    case WM_APP + 1: if (page == Page::Where) { for (auto& b : buttons) if (b.id == Go) { b.label = goes(); SetWindowTextW(b.at, work::wide(b.label).c_str()); } redraw(); } return 0; // now it is known what there is
    case WM_DPICHANGED: { k = HIWORD(w) / 96.0; auto* r = reinterpret_cast<RECT*>(l); SetWindowPos(h, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); place(); return 0; }
    case WM_CLOSE: if (page == Page::Working) watch.stop = true; else DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
  }
  return DefWindowProcW(h, m, w, l);
}

// ----- the start -----
static string own() { wchar_t p[1024]; GetModuleFileNameW(nullptr, p, 1024); return work::narrow(p); }
int WINAPI wWinMain(HINSTANCE me, HINSTANCE, PWSTR, int) {
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
  int n = 0; PWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n); bool silent = false; std::wstring folder, open, who; for (int i = 1; i < n; i++) { std::wstring s = a[i]; if (s == L"/S") silent = true; else if (s == L"/SAVES") saves = true; else if (s == L"/RUN") update = job.update = true; else if (s == L"/NOSHORTCUTS") job.desktop = job.menu = false; else if (s.starts_with(L"/D=")) folder = s.substr(3); else if (s.starts_with(L"/FROM=")) source = s.substr(6); else if (s.starts_with(L"/OPEN=")) open = s.substr(6); else if (s.starts_with(L"/FOR=")) who = s.substr(5); }
  if (!open.empty()) return work::openUp(open, who) ? 0 : 1;
  bool packed = package.open(whole(work::wide(own()))); if (!packed && package.damaged) { if (!silent) MessageBoxW(nullptr, L"This installer is damaged. Please download it again.", L"Schrödinger's Bullet Hell", MB_ICONWARNING); return 1; }
  removing = !packed; fs::path here = fs::path(work::wide(own())).parent_path();
  if (removing) {
    // Windows can't delete a program that is running. So a copy of it in the Temp folder does the work
    if (folder.empty()) { wchar_t t[MAX_PATH]; GetTempPathW(MAX_PATH, t); fs::path at = fs::path(t) / L"sbh-uninstall.exe"; std::wstring line = L"\"" + at.wstring() + L"\" \"/D=" + here.wstring() + L"\"" + (silent ? L" /S" : L"") + (saves ? L" /SAVES" : L""); STARTUPINFOW s{}; s.cb = sizeof s; PROCESS_INFORMATION p{}; if (!CopyFileW(work::wide(own()).c_str(), at.c_str(), FALSE) || !CreateProcessW(at.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, t, &s, &p)) return 1; CloseHandle(p.hProcess); CloseHandle(p.hThread); return 0; }
    removeFrom = folder; if (silent) return work::remove(removeFrom, saves, done).empty() ? 0 : 1;
    std::error_code e; for (auto& f : fs::directory_iterator(removeFrom / L"launcher" / L"fonts", e)) kept["fonts/" + f.path().filename().string()] = whole(f.path());
    page = Page::Ask;
  } else {
    job.folder = folder.empty() ? work::usual() : work::settle(folder); was = work::there(); if (update) page = Page::Working; else if (silent) return fetchAll().empty() ? 0 : 1;
  }
  fonts::load(); if (fonts::list(Type::Text).empty()) { MessageBoxW(nullptr, L"The game isn't in this folder any more.", L"Schrödinger's Bullet Hell", MB_ICONWARNING); return 1; }
  WNDCLASSW c{}; c.lpfnWndProc = events; c.hInstance = me; c.lpszClassName = L"SchrodingersBulletHellSetup"; c.hCursor = LoadCursor(nullptr, IDC_ARROW); c.hIcon = LoadIcon(me, MAKEINTRESOURCE(1)); RegisterClassW(&c);
  DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN; double s = GetDpiForSystem() / 96.0; RECT r{0, 0, LONG(W * s), LONG(H * s)}, screen; AdjustWindowRectExForDpi(&r, style, FALSE, 0, UINT(s * 96)); SystemParametersInfoW(SPI_GETWORKAREA, 0, &screen, 0); int w = r.right - r.left, h = r.bottom - r.top;
  HWND win = CreateWindowExW(0, c.lpszClassName, removing ? L"Remove Schrödinger's Bullet Hell" : L"Install Schrödinger's Bullet Hell", style, (screen.left + screen.right - w) / 2, (screen.top + screen.bottom - h) / 2, w, h, nullptr, nullptr, me, nullptr); if (!win) return 1;
  turnTo(page); ShowWindow(win, SW_SHOW); SetForegroundWindow(win); for (auto& b : buttons) if (b.kind == Button::Main) SetFocus(b.at);
  if (update) begin(); else if (!removing) std::thread([] { ask(); PostMessageW(window, WM_APP + 1, 0, 0); }).detach();
  MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) if (!IsDialogMessageW(win, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
  return 0;
}
