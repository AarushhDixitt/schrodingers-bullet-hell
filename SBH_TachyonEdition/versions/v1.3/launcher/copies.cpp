#include "launcher/copies.h"
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"
#include "launcher/saves.h"
#include <chrono>
#include <ctime>
#include <filesystem>

namespace copies {
namespace fs = std::filesystem; constexpr size_t MOST = 20; using saves::PARTS;
static string folder() { return files::saveFolder() + "copies/"; } static fs::path at(const string& s) { return fs::path(reinterpret_cast<const char8_t*>(s.c_str())); }
static Json parse(const string& path) { string t; return files::read(path, t) ? Json::parse(t) : Json(); }
static string raw(const string& path) { string t; files::read(path, t); return t; }
static double now() { return double(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()); }
static std::tm clock(double ms) { std::time_t t = std::time_t(ms / 1000); std::tm* l = std::localtime(&t); return l ? *l : std::tm{}; }

Json read(const string& v) { string from = saves::find(v); return from.empty() ? Json() : parse(from + "save.json"); }

string when(double ms) {
  std::tm a = clock(ms), b = clock(now()); static const char* const M[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  bool today = a.tm_year == b.tm_year && a.tm_yday == b.tm_yday; return (today ? string("today") : str("%d %s", a.tm_mday, M[a.tm_mon])) + (a.tm_year == b.tm_year ? "" : str(" %d", a.tm_year + 1900)) + str(", %02d:%02d", a.tm_hour, a.tm_min);
}
vector<Copy> all() {
  vector<Copy> v; std::error_code e; for (auto& f : fs::directory_iterator(at(folder()), e)) { auto n = f.path().filename().u8string(); string name(reinterpret_cast<const char*>(n.c_str()), n.size()); Json a = parse(folder() + name + "/about.json"); if (a["when"].isNum()) v.push_back({name, a["v"].text(), a["why"].text(), a["when"].num(), a["best"].num()}); }
  std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.when > b.when; }); return v;
}
bool make(const string& v, const string& why) {
  const string from = saves::find(v); if (from.empty()) return false; Json s = parse(from + "save.json"); if (!s.isObject()) return false; auto old = all(); bool same = !old.empty() && old[0].v == v; for (auto* p : PARTS) same = same && raw(from + p) == raw(folder() + old[0].folder + "/" + p); if (same) return true;
  double t = now(); std::tm c = clock(t); string name = str("%04d-%02d-%02d %02d.%02d.%02d", c.tm_year + 1900, c.tm_mon + 1, c.tm_mday, c.tm_hour, c.tm_min, c.tm_sec); while (files::exists(folder() + name)) name += "+"; const string to = folder() + name + "/"; std::error_code e; fs::create_directories(at(to), e);
  for (auto* p : PARTS) if (string text = raw(from + p); !text.empty() && !files::write(to + p, text)) return false;
  Json a = Json::object(); a["when"] = t; a["v"] = v; a["why"] = why; a["best"] = s["life"]["bestScore"].num(); if (!files::write(to + "about.json", a.write())) return false; logLine("copied the progress: %s, %s", name.c_str(), why.c_str());
  for (size_t i = MOST - 1; i < old.size(); i++) { for (auto* p : {"save.json", "run.json", "about.json"}) fs::remove(at(folder() + old[i].folder + "/" + p), e); fs::remove(at(folder() + old[i].folder), e); } return true; // the oldest ones make room
}
bool bringBack(const Copy& c, const string& v) {
  string s = raw(folder() + c.folder + "/save.json"), r = raw(folder() + c.folder + "/run.json"); if (!Json::parse(s).isObject()) return false; const string to = saves::home(v); if (!saves::find(v).empty() && !make(v, "Before bringing back " + when(c.when))) return false;
  std::error_code e; fs::create_directories(at(to), e); return files::write(to + "run.json", r.empty() ? "null" : r) && files::write(to + "save.json", s);
}
}
