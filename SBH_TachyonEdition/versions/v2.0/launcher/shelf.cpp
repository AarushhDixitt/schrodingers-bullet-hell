#include "launcher/shelf.h"
#include "core/files.h"
#include "core/version.h"
#include "core/log.h"
#include "core/text.h"
#include "installer/archive.h"
#include "launcher/sum.h"
#include "launcher/tasks.h"
#include <chrono>
#include <filesystem>
#include <thread>

namespace shelf {
namespace fs = std::filesystem;
static string root; static vector<Version> list; static Setup newSetup, newLauncher; static Json online;
constexpr const char *GAME = "SchrodingersBulletHell.exe", *LIST = "installed.txt", *SUMS = "files.txt", *BROKEN = "The download arrived damaged. Please try again.", *CLOSED = "Windows doesn’t let me write in the game’s folder.";
static fs::path at(const string& s) { return fs::path(reinterpret_cast<const char8_t*>(s.c_str())); } // all our texts are UTF-8, also on Windows
static string words(const fs::path& p) { auto s = p.generic_u8string(); return string(reinterpret_cast<const char*>(s.c_str()), s.size()); }
static string folder(const string& v) { return root + "versions/" + v; }
static string kept() { return files::saveFolder() + "launcher/versions.json"; }

bool newer(const string& a, const string& b) { auto x = split(a, '.'), y = split(b, '.'); for (size_t i = 0; i < std::max(x.size(), y.size()); i++) { int p = i < x.size() ? atoi(x[i].c_str()) : 0, q = i < y.size() ? atoi(y[i].c_str()) : 0; if (p != q) return p > q; } return false; }
static bool number(const string& v) { return !v.empty() && v.size() < 12 && v.find_first_not_of("0123456789.") == string::npos && isdigit(u8(v[0])) && isdigit(u8(v.back())); } // it becomes the name of a folder, so nothing else may be in it
const string& home() { return root; } const vector<Version>& all() { return list; } const Setup& setup() { return newSetup; } double launcherBytes() { return newLauncher.bytes; } string program(const string& v) { return folder(v) + "/" + GAME; }
const Version* find(const string& v) { for (auto& k : list) if (k.v == v) return &k; return nullptr; }
const Version* newest() { for (auto& k : list) if (k.here || k.there) return &k; return nullptr; }
const Version* best() { for (auto& k : list) if (k.here) return &k; return nullptr; }

// ----- which there are -----
static Setup setupIn(const Json& s) { return number(s["v"].text()) ? Setup{s["v"].text(), s["file"].text(), s["sha256"].text(), s["size"].num()} : Setup{}; }
static Version versionIn(const Json& e) { Version k; k.v = e["v"].text(); k.name = e["name"].text(); k.text = e["text"].text(); k.date = e["date"].text(); k.file = e["file"].text(); k.sum = e["sha256"].text(); k.bytes = e["size"].num(); return k; }
static void read(const Json& j) { // versions.json
  for (auto& e : j["versions"]) {
    Version n = versionIn(e); if (!number(n.v)) continue; Version* k = nullptr; for (auto& q : list) if (q.v == n.v) k = &q; if (!k) { list.push_back({}); k = &list.back(); } n.here = k->here; n.there = k->there; *k = n;
  }
  newSetup = setupIn(j["setup"]); newLauncher = setupIn(j["launcher"]);
}
void again() {
  std::error_code e; for (auto& k : list) k.here = false;
  for (auto& f : fs::directory_iterator(at(root + "versions"), e)) { string v = words(f.path().filename()); if (!number(v) || !fs::exists(at(program(v)), e)) continue; Version* k = nullptr; for (auto& q : list) if (q.v == v) k = &q; if (!k) { list.push_back({}); k = &list.back(); k->v = v; } k->here = true; }
  std::sort(list.begin(), list.end(), [](auto& a, auto& b) { return newer(a.v, b.v); });
  if (auto* b = best()) { string t; if (files::read(folder(b->v) + "/data/text/history.json", t)) for (auto& h : Json::parse(t)) for (auto& k : list) if ("v" + k.v == h[0].text() && k.name.empty()) { k.name = h[1].text(); k.text = h[2].text(); } } // without the internet, the game's own history knows the names
}
void use(const string& home) { root = home; if (!root.empty() && root.back() != '/' && root.back() != '\\') root += '/'; }
string offer(const string& from, Offer& o) {
  auto a = net::get(from); if (!a.status) return "There is no internet connection. The launcher and the game have to be downloaded."; string error; Json j = a.good() ? Json::parse(a.body, &error) : Json(); if (!a.good() || !error.empty()) return "GitHub doesn’t answer the way it should. Please try again later.";
  o = {}; o.launcher = setupIn(j["launcher"]); for (auto& e : j["versions"]) if (Version k = versionIn(e); number(k.v) && (o.game.v.empty() || newer(k.v, o.game.v)) && net::there(k.file)) o.game = k; // in the list doesn’t mean that its file is there already
  return o.launcher.v.empty() || o.game.v.empty() || !net::there(o.launcher.file) ? "The files aren’t on GitHub right now. Please try again later." : "";
}
void start(const string& home) {
  use(home); std::error_code e; fs::create_directories(at(files::saveFolder() + "launcher"), e);
  vector<fs::path> halves; for (auto& f : fs::directory_iterator(at(root + "versions"), e)) if (f.path().extension() == ".part" || f.path().extension() == ".old") halves.push_back(f.path()); for (auto& h : halves) { fs::path real = h; real.replace_extension(); if (h.extension() == ".old" && !fs::exists(real, e)) fs::rename(h, real, e); else fs::remove_all(h, e); } // what a download left behind that never finished
  string t; if (files::read(kept(), t)) read(Json::parse(t)); newSetup = {}; again(); // the list from last time: names. What can be downloaded is asked anew
}
void look(const string& from, std::function<void(bool)> then) {
  vector<string> have; for (auto& k : list) if (k.here) have.push_back(k.v);
  tasks::start([from, then, have] {
    auto a = net::get(from); string error; Json j = a.good() ? Json::parse(a.body, &error) : Json(); bool ok = error.empty() && j["versions"].isList(); vector<string> there;
    if (ok) for (auto& e : j["versions"]) if (std::find(have.begin(), have.end(), e["v"].text()) == have.end() && net::there(e["file"].text())) there.push_back(e["v"].text()); // in the list doesn't mean that its file has been put on GitHub already
    bool setupThere = ok && newer(j["setup"]["v"].text(), VERSION) && net::there(j["setup"]["file"].text());
    logLine("GitHub: %s, status %d, %d versions to download", from.c_str(), a.status, int(there.size()));
    tasks::later([=, body = a.body] { if (ok) { files::write(kept(), body); read(j); if (!setupThere) newSetup = {}; for (auto& k : list) k.there = std::find(there.begin(), there.end(), k.v) != there.end(); again(); } then(ok); });
  });
}

// ----- the list for the uninstaller -----
static vector<string> lines(const string& file) { string t; vector<string> v; if (files::read(file, t)) for (auto& l : split(t, '\n')) if (string s = trim(l); !s.empty()) v.push_back(s); return v; }
static bool note(const vector<string>& v) { string t; for (auto& l : v) t += l + "\r\n"; return files::write(root + LIST, t); }

// ----- in -----
string fetch(const string& url, const string& sum, double bytes, net::Watch& w, string& out) {
  if (sum.size() != 64) return "This version’s entry on GitHub is incomplete."; auto a = net::get(url, &w); if (w.stop) return "Stopped."; if (!a.status) return "The internet connection broke off."; if (!a.good()) return str("GitHub doesn’t have that file (%d).", a.status);
  if (double(a.body.size()) != bytes || sha256(a.body) != sum) { logLine("%s: %d bytes, fingerprint %s", url.c_str(), int(a.body.size()), sha256(a.body).c_str()); return BROKEN; } out = std::move(a.body); return "";
}
static bool rename(const string& from, const string& to) { std::error_code e; for (int i = 0; i < 25; i++) { fs::rename(at(from), at(to), e); if (!e) return true; std::this_thread::sleep_for(std::chrono::milliseconds(120)); } logLine("could not rename %s: %s", from.c_str(), e.message().c_str()); return false; } // a virus scanner may be looking at the new files
string bring(const Version& v, net::Watch& w) {
  string zip, why = fetch(v.file, v.sum, v.bytes, w, zip); return why.empty() ? unpack(v.v, std::move(zip)) : why;
}
string unpack(const string& v, string zip) {
  Archive pack; if (!pack.open(std::move(zip))) return BROKEN; string prefix = "?"; for (auto& f : pack.entries) if (f.name.ends_with(GAME)) prefix = f.name.substr(0, f.name.size() - strlen(GAME)); if (prefix == "?") return "That file doesn’t hold the game.";
  std::error_code e; if (auto s = fs::space(at(root), e); !e && double(s.available) < double(pack.size()) + 4e6) return "There isn’t enough room on the disk.";
  // everything goes into a folder beside it first. It gets its real name when all of it is there, so half a version can never be started
  const string to = folder(v), part = to + ".part"; fs::remove_all(at(part), e); vector<string> mine; string sums, s;
  for (auto& f : pack.entries) {
    if (!f.name.starts_with(prefix)) continue; string name = f.name.substr(prefix.size()); if (!pack.unpack(f, s)) { fs::remove_all(at(part), e); return BROKEN; }
    if (name == SUMS) continue; fs::create_directories(at(part + "/" + name).parent_path(), e); if (!files::write(part + "/" + name, s)) { fs::remove_all(at(part), e); return CLOSED; } mine.push_back("versions/" + v + "/" + name); sums += sha256(s) + "  " + name + "\n";
  }
  fs::permissions(at(part + "/" + GAME), fs::perms::owner_exec, fs::perm_options::add, e); // Linux asks for this, Windows doesn't
  files::write(part + "/" + SUMS, sums); mine.push_back("versions/" + v + "/" + SUMS);
  auto all = lines(root + LIST); bool uninstalls = !all.empty(); for (auto& m : mine) if (std::find(all.begin(), all.end(), m) == all.end()) all.push_back(m); if (uninstalls && !note(all)) { fs::remove_all(at(part), e); return CLOSED; }
  if (fs::exists(at(to), e)) { fs::remove_all(at(to + ".old"), e); if (!rename(to, to + ".old")) { fs::remove_all(at(part), e); return "This version is still open. Close it, then try again."; } } // a repair
  if (!rename(part, to)) { rename(to + ".old", to); return CLOSED; } fs::remove_all(at(to + ".old"), e); logLine("installed %s", v.c_str()); return "";
}
string bringSetup(const Setup& s, net::Watch& w, string& where) {
  string exe, why = fetch(s.file, s.sum, s.bytes, w, exe); if (!why.empty()) return why; std::error_code e; where = words(fs::temp_directory_path(e) / "SBH_TachyonEdition-Launcher.exe"); return files::write(where, exe) ? "" : "Windows doesn’t let me save the update.";
}
bool whole(const string& v) {
  auto l = lines(folder(v) + "/" + SUMS); if (l.empty()) return false;
  for (auto& s : l) { string t; if (s.size() < 67 || !files::read(folder(v) + "/" + s.substr(66), t) || sha256(t) != s.substr(0, 64)) { logLine("%s: %s is missing or changed", v.c_str(), s.c_str()); return false; } } return true;
}

// ----- out -----
string drop(const string& v) { // exactly the files that came with it. Anything else in its folder stays
  if (!number(v)) return "That isn’t a version."; std::error_code e; const string mine = "versions/" + v + "/"; auto all = lines(root + LIST); vector<string> gone, stay; for (auto& l : all) (l.starts_with(mine) && l.find("..") == string::npos ? gone : stay).push_back(l);
  if (gone.empty()) { for (auto& s : lines(folder(v) + "/" + SUMS)) if (s.size() > 66 && s.find("..") == string::npos) gone.push_back(mine + s.substr(66)); gone.push_back(mine + SUMS); }
  if (fs::exists(at(program(v)), e) && !fs::remove(at(program(v)), e)) return "This version is still open. Close it, then try again."; // the program goes first: Windows says no while it runs
  vector<fs::path> folders; for (auto& g : gone) { fs::path p = at(root + g); fs::remove(p, e); for (p = p.parent_path(); words(p).size() >= folder(v).size(); p = p.parent_path()) if (std::find(folders.begin(), folders.end(), p) == folders.end()) folders.push_back(p); }
  std::sort(folders.begin(), folders.end(), [](auto& a, auto& b) { return a.native().size() > b.native().size(); }); for (auto& f : folders) if (fs::is_empty(f, e)) fs::remove(f, e);
  if (!all.empty()) note(stay); logLine("removed %s", v.c_str()); return "";
}
}
