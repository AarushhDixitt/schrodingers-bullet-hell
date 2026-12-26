#include "launcher/copies.h"
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"
#include <chrono>
#include <ctime>
#include <filesystem>

namespace copies {
namespace fs = std::filesystem; constexpr size_t MOST = 20; constexpr const char* PARTS[] = {"save.json", "run.json"};
static string folder() { return files::saveFolder() + "copies/"; } static fs::path at(const string& s) { return fs::path(reinterpret_cast<const char8_t*>(s.c_str())); }
static Json read(const string& path) { string t; return files::read(path, t) ? Json::parse(t) : Json(); }
static string raw(const string& path) { string t; files::read(path, t); return t; }
static double now() { return double(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()); }
static std::tm clock(double ms) { std::time_t t = std::time_t(ms / 1000); std::tm* l = std::localtime(&t); return l ? *l : std::tm{}; }
Json save() { return read(files::saveFolder() + "save.json"); } Json run() { return read(files::saveFolder() + "run.json"); }

string when(double ms) {
  std::tm a = clock(ms), b = clock(now()); static const char* const M[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  bool today = a.tm_year == b.tm_year && a.tm_yday == b.tm_yday; return (today ? string("today") : str("%d %s", a.tm_mday, M[a.tm_mon])) + (a.tm_year == b.tm_year ? "" : str(" %d", a.tm_year + 1900)) + str(", %02d:%02d", a.tm_hour, a.tm_min);
}
vector<Copy> all() {
  vector<Copy> v; std::error_code e; for (auto& f : fs::directory_iterator(at(folder()), e)) { auto n = f.path().filename().u8string(); string name(reinterpret_cast<const char*>(n.c_str()), n.size()); Json a = read(folder() + name + "/about.json"); if (a["when"].isNum()) v.push_back({name, a["why"].text(), a["when"].num(), a["best"].num(), a["run"].yes()}); }
  std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.when > b.when; }); return v;
}
bool make(const string& why) {
  Json s = save(); if (!s.isObject()) return false; auto old = all(); bool same = !old.empty(); for (auto* p : PARTS) same = same && raw(files::saveFolder() + p) == raw(folder() + old[0].folder + "/" + p); if (same) return true;
  double t = now(); std::tm c = clock(t); string name = str("%04d-%02d-%02d %02d.%02d.%02d", c.tm_year + 1900, c.tm_mon + 1, c.tm_mday, c.tm_hour, c.tm_min, c.tm_sec), to = folder() + name + "/"; std::error_code e; fs::create_directories(at(to), e);
  for (auto* p : PARTS) if (string text = raw(files::saveFolder() + p); !text.empty() && !files::write(to + p, text)) return false;
  Json a = Json::object(); a["when"] = t; a["why"] = why; a["best"] = s["life"]["bestScore"].num(); a["run"] = run().isObject(); if (!files::write(to + "about.json", a.write())) return false; logLine("copied the progress: %s, %s", name.c_str(), why.c_str());
  for (size_t i = MOST - 1; i < old.size(); i++) { for (auto* p : {"save.json", "run.json", "about.json"}) fs::remove(at(folder() + old[i].folder + "/" + p), e); fs::remove(at(folder() + old[i].folder), e); } return true; // the oldest ones make room
}
bool bringBack(const Copy& c) {
  string s = raw(folder() + c.folder + "/save.json"), r = raw(folder() + c.folder + "/run.json"); if (!Json::parse(s).isObject()) return false; if (save().isObject() && !make("Before bringing back " + when(c.when))) return false;
  return files::write(files::saveFolder() + "save.json", s) && files::write(files::saveFolder() + "run.json", r.empty() ? "null" : r);
}
}
