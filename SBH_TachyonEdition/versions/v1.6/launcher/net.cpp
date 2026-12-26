#include "launcher/net.h"
#include "core/log.h"
#include "core/text.h"
constexpr size_t MOST = 200'000'000;             // no file of ours is anywhere near this big

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>

namespace net {
static std::wstring wide(std::string_view s) { std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0)), 0); MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size())); return w; }
struct Handle { HINTERNET h; explicit Handle(HINTERNET h) : h(h) {} ~Handle() { if (h) WinHttpCloseHandle(h); } Handle(const Handle&) = delete; operator HINTERNET() const { return h; } }; // closes itself

static Answer ask(const string& url, const wchar_t* verb, Watch* watch) {
  std::wstring u = wide(url); URL_COMPONENTS p{}; p.dwStructSize = sizeof p; wchar_t host[256]; p.lpszHostName = host; p.dwHostNameLength = 256; p.dwUrlPathLength = p.dwExtraInfoLength = DWORD(-1);
  if (!WinHttpCrackUrl(u.c_str(), 0, 0, &p)) return {}; bool safe = p.nScheme == INTERNET_SCHEME_HTTPS; std::wstring path = std::wstring(p.lpszUrlPath, p.dwUrlPathLength + p.dwExtraInfoLength);
  Handle session(WinHttpOpen(L"SBH-Launcher", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0)); if (!session) session.h = WinHttpOpen(L"SBH-Launcher", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session) return {}; WinHttpSetTimeouts(session, 8000, 8000, 15000, 20000);
  Handle to(WinHttpConnect(session, host, p.nPort, 0)); if (!to) return {};
  Handle r(WinHttpOpenRequest(to, verb, path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, safe ? WINHTTP_FLAG_SECURE : 0)); if (!r) return {};
  if (!WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr)) { logLine("internet: %s: error %lu", url.c_str(), GetLastError()); return {}; }
  Answer a; DWORD code = 0, n = sizeof code; WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &n, nullptr); a.status = int(code); if (verb[0] == 'H') return a;
  DWORD all = 0; n = sizeof all; if (!WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &all, &n, nullptr)) all = 0;
  for (char part[32768];;) {
    DWORD got = 0; if ((watch && watch->stop) || !WinHttpReadData(r, part, sizeof part, &got) || a.body.size() + got > MOST) return {};
    if (!got) break; a.body.append(part, got); if (watch && all) watch->share = double(a.body.size()) / all;
  }
  if (all && a.body.size() != all) return {}; return a;
}
Answer get(const string& url, Watch* w) { return ask(url, L"GET", w); }
bool there(const string& url) { return ask(url, L"HEAD", nullptr).status == 200; }
}
#else
// On Linux, where the launcher only runs while it is being worked on, the program "curl" does it
#include <cstdio>
namespace net {
static string quoted(const string& s) { return "'" + replaceAll(s, "'", "") + "'"; }
Answer get(const string& url, Watch* w) {
  FILE* f = popen(("curl -sL -m 60 -w '\\n%{http_code}' " + quoted(url)).c_str(), "r"); if (!f) return {}; string s; char part[32768];
  for (size_t n; (n = fread(part, 1, sizeof part, f)) > 0 && s.size() < MOST && !(w && w->stop);) { s.append(part, n); if (w) w->share = 1 - std::exp(-double(s.size()) / 4e6); }
  pclose(f); if (w && w->stop) return {}; size_t e = s.rfind('\n'); if (e == string::npos) return {}; Answer a; a.status = atoi(s.c_str() + e + 1); s.resize(e); a.body = std::move(s); return a;
}
bool there(const string& url) { FILE* f = popen(("curl -sIL -m 20 -o /dev/null -w '%{http_code}' " + quoted(url)).c_str(), "r"); if (!f) return false; int code = 0; if (fscanf(f, "%d", &code) != 1) code = 0; pclose(f); return code == 200; }
}
#endif
