#include "meta/save.h"
#include "core/files.h"
#include "core/text.h"
#include "game/game.h"
#include "meta/codes.h"
#include "meta/mods.h"
#include <chrono>

namespace save {
Json d; // filled by load()
static double due = -1;
static string path(const char* name) { return files::saveFolder() + "/" + name; }
double nowMs() { return double(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()); }

Json fresh() {
  Json s = Json::parse(R"({"v":4,"cites":0,"medals":0,"upg":{},"useUpg":true,"unlock":{"endless":false,"rush":false,"nobel":false},"cleared":{},"reached":{},"beaten":{},"rec":{},"life":{"maxCats":1,"bestMult":1,"bestOdds":0,"elites":{},"bestWave":0,"longest":0,"bestScore":0},
    "hist":[],"ach":{},"last":{"diff":"undergrad","variant":"campaign","chapter":1},"seenAtk":{},"splits":{},"cos":{"skin":"classic","trail":"bolt","pal":"default","cursor":"neon","own":{}},"medalKeys":{},"tut":false,"tracks":{},
    "tally":{"kill":{},"death":{},"law":{},"event":{},"school":{}},"obs":{},"cats":{},"daily":{},"updated":0})");
  Json meta = files::json("meta.json"); for (auto& k : meta["lifeKeys"]) s["life"][k.text()] = 0; return s;
}
void settle(const Json& old) {
  Json f = fresh(); if (!old.isObject() || old["v"].num() < 2) { d = f; return; }
  Json was = old; auto fill = [](Json& to, const Json& from) { for (auto& k : from.keys()) if (!to.has(k) || to[k].isNull()) to[k] = from[k]; }; fill(was, f); for (const char* part : {"life", "tally", "last", "unlock", "cos"}) fill(was[part], f[part]);
  if (config::rank(was["last"]["diff"].text("")) < 0 || (was["life"]["runs"].num() <= 0 && was["last"]["diff"].text() == "graduate")) was["last"]["diff"] = "undergrad"; // somebody who has never played starts where the game is easiest to learn
  was["v"] = 4; d = std::move(was);
}
static Json fromFile(const char* name) { string t; return files::read(path(name), t) ? Json::parse(t) : Json(); }
void load() { settle(fromFile("save.json")); }
void write() { due = -1; d["updated"] = nowMs(); files::write(path("save.json"), d.write()); }
void soon() { if (due < 0) due = 3; }
void tick(double dt) { if (due > 0 && (due -= dt) <= 0) write(); }
void reset() { d = fresh(); write(); }
bool grantsOn() { return d["useUpg"].yes(true) && game.daily.empty(); }
int grant(const char* id) { return grantsOn() ? d["upg"][id].whole() : 0; }

// ----- save codes: how one is made is in codes.cpp -----
string code() { return codes::pack(d.write()); }
// every part the game reads is checked, so that a bad code can never leave a half-broken save behind
static string faults(const Json& s) {
  auto count = [](const Json& x) { return x.isNull() || (x.isNum() && std::isfinite(x.num()) && x.num() >= 0); };
  if (!s.isObject()) return "That code does not hold a save."; if (!(s["v"].num() >= 2 && s["v"].num() <= 9)) return "That save is from a version this game does not know.";
  if (!s["cites"].isNum() || !count(s["cites"]) || !count(s["medals"])) return "The citations or medals in that save are not valid numbers.";
  for (const char* k : {"rec", "life", "upg", "unlock", "cleared", "reached", "ach"}) if (!s[k].isNull() && !s[k].isObject()) return string("Part of that save (") + k + ") is damaged.";
  if (!s["rec"].isObject() || !s["life"].isObject()) return "That save is missing its records.";
  for (auto& r : s["rec"]) if (!r.isObject() || !count(r["score"]) || !count(r["wave"])) return "A record in that save is damaged.";
  for (auto& k : s["life"].keys()) if (s["life"][k].isNum() && k != "bestOdds" && !count(s["life"][k])) return "A lifetime statistic (" + k + ") is not a valid number.";
  for (auto& g : run::grants()) { const Json& v = s["upg"][g.id]; if (!v.isNull() && (!count(v) || v.num() != std::floor(v.num()) || v.num() > double(g.cost.size()))) return "An upgrade level in that save is out of range."; }
  for (auto& v : s["reached"]) if (!count(v)) return "A chapter number in that save is damaged.";
  if (!s["hist"].isNull() && !s["hist"].isList()) return "The run history in that save is damaged."; if (!s["cos"].isNull() && !s["cos"].isObject()) return "The cosmetics in that save are damaged."; return "";
}
string why(const string& given, Json* out) {
  string raw; for (char c : given) if (!isspace(u8(c))) raw += char(std::toupper(u8(c))); if (raw.empty()) return "The box is empty. Paste a save code first.";
  if (raw.size() > 5 && startsWith(raw, "QCAT") && raw[4] >= '1' && raw[4] <= '4' && raw[5] == '-') return "That is an old save code, and this version only reads new ones, which start with QCAT5-."; if (!startsWith(raw, "QCAT5-")) return "That is not a save code: it should start with QCAT5-.";
  string text, error; Json s; if (codes::unpack(raw, text)) s = Json::parse(text, &error); if (s.isNull() || !error.empty()) return "That code was changed, damaged or cut short. Copy it again, all of it.";
  string bad = faults(s); if (bad.empty() && out) *out = std::move(s); return bad;
}
string take(const string& given) { Json s; string bad = why(given, &s); if (!bad.empty()) return bad; files::write(path("save-before-import.json"), d.write()); settle(s); write(); return ""; }
bool canUndo() { return fromFile("save-before-import.json").isObject(); }
bool undo() { Json b = fromFile("save-before-import.json"); if (!faults(b).empty()) return false; settle(b); write(); files::write(path("save-before-import.json"), "null"); return true; }
}
