#include "meta/daily.h"
#include "game/game.h"
#include "meta/save.h"
#include <algorithm>
#include <ctime>

namespace daily {
static bool read(const string& s, int& y, int& m, int& d) { if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false; for (size_t i = 0; i < 10; i++) if (i != 4 && i != 7 && !isdigit(u8(s[i]))) return false; y = atoi(s.c_str()); m = atoi(s.c_str() + 5); d = atoi(s.c_str() + 8); return m >= 1 && m <= 12 && d >= 1 && d <= 31; }
static string month(int m) { static const char* const M[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"}; return M[m - 1]; }
string today() { std::time_t t = std::time(nullptr); std::tm* l = std::localtime(&t); return str("%04d-%02d-%02d", l->tm_year + 1900, l->tm_mon + 1, l->tm_mday); }
bool valid(const string& s) { // a real date, and not after tomorrow (somebody a time zone ahead may send tomorrow's)
  int y, m, d; if (!read(s, y, m, d) || y < 2026) return false; std::tm t{}; t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = d; t.tm_hour = 12; t.tm_isdst = -1; std::time_t at = std::mktime(&t); return t.tm_mday == d && t.tm_mon == m - 1 && std::difftime(at, std::time(nullptr)) <= 2 * 86400;
}
string label(const string& s) { int y, m, d; return read(s, y, m, d) ? str("%d %s %d", d, month(m).c_str(), y) : s; }
string brief(const string& s) { int y, m, d; return read(s, y, m, d) ? str("%d %s", d, month(m).c_str()) : s; }
const Json& record(const string& s) { return static_cast<const Json&>(save::d)["daily"][s]; }
bool end() {
  Json& all = save::d["daily"]; Json e = Json::object(); e["s"] = game.score; e["w"] = game.wave; e["t"] = std::round(game.stats.time); e["c"] = game.stats.maxCats; e["at"] = save::nowMs(); bool first = !all[game.daily].isObject(); Json& r = all[game.daily]; if (first) { r = Json::object(); r["first"] = e; r["best"] = e; r["tries"] = 0; }
  r["tries"] = r["tries"].num() + 1; if (game.score > r["best"]["s"].num()) r["best"] = e; vector<string> days = all.keys(); std::sort(days.begin(), days.end()); for (size_t i = 0; i + 60 < days.size(); i++) all.remove(days[i]); return first; // the last 60 days are kept
}
string shareText() {
  const string& s = game.daily; bool practice = record(s)["tries"].num() > 1; int n = game.stats.maxCats;
  return "Schrödinger’s Bullet Hell · Daily " + label(s) + (practice ? " (practice)" : "") + str(": wave %d, %s points, %d cat%s at once.\nPlay the same run: https://aarushhdixitt.github.io/schrodingers-bullet-hell/v6/?daily=%s", game.wave, fmtInt(game.score).c_str(), n, n == 1 ? "" : "s", s.c_str());
}
}
