#include "launcher/saves.h"
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"
#include "launcher/shelf.h"
#include <chrono>
#include <filesystem>
#include <thread>

namespace saves {
namespace fs = std::filesystem; static string owner;
static fs::path at(const string& s) { return fs::path(reinterpret_cast<const char8_t*>(s.c_str())); }
static string away(const string& v) { return files::saveFolder() + "progress/" + v + "/"; } static string note() { return files::saveFolder() + "progress/now.txt"; }
string home(const string& v) { return v == owner ? files::saveFolder() : away(v); }
static bool has(const string& v) { return files::exists(home(v) + "save.json"); }
static bool move(const string& from, const string& to) { std::error_code e; if (!files::exists(from)) return true; for (int i = 0; i < 15; i++) { fs::rename(at(from), at(to), e); if (!e) return true; std::this_thread::sleep_for(std::chrono::milliseconds(100)); } logLine("could not move %s: %s", from.c_str(), e.message().c_str()); return false; }
static string source(const string& v) { // whose progress v finds when it starts. "": nobody's
  if (v.empty() || has(v)) return v; string best = !owner.empty() && has(owner) ? owner : ""; std::error_code e;
  for (auto& f : fs::directory_iterator(at(files::saveFolder() + "progress"), e)) { auto n = f.path().filename().u8string(); string k(reinterpret_cast<const char*>(n.c_str()), n.size()); if (isdigit(u8(k[0])) && has(k) && (best.empty() || shelf::newer(k, best))) best = k; }
  return !best.empty() && shelf::newer(v, best) ? best : "";
}
static bool settle() { // the owner's files belong into the save folder. Some are still away if the last change was cut off
  bool ok = true; if (!owner.empty()) for (auto* p : PARTS) if (!files::exists(files::saveFolder() + p)) ok = move(away(owner) + p, files::saveFolder() + p) && ok; return ok;
}
void start(const string& newest) { std::error_code e; fs::create_directories(at(files::saveFolder() + "progress"), e); string t; owner = files::read(note(), t) ? trim(t) : ""; if (owner.empty() && !newest.empty()) { owner = newest; files::write(note(), owner); } settle(); }
string turn(const string& v) {
  const string no = "The progress couldn’t be changed over. Is the game still open?"; if (v == owner) return settle() ? "" : no; std::error_code e; fs::create_directories(at(away(v)), e); if (!owner.empty()) fs::create_directories(at(away(owner)), e);
  if (string from = source(v); !from.empty() && from != v) { for (auto* p : PARTS) if (string s; files::read(home(from) + p, s) && !files::write(away(v) + p, s)) return no; logLine("%s takes over the progress of %s", v.c_str(), from.c_str()); }
  if (!owner.empty()) for (auto* p : PARTS) if (!move(files::saveFolder() + p, away(owner) + p)) { settle(); return no; }
  string before = owner; owner = v; if (!files::write(note(), v)) { owner = before; settle(); return no; } logLine("now it is the progress of %s", v.c_str()); return settle() ? "" : no;
}
string find(const string& v) { string from = source(v); return from.empty() || !has(from) ? "" : home(from); }
}
