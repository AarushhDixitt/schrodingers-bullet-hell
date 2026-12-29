#include "meta/paper.h"
#include "core/files.h"
#include "core/text.h"
#include "game/game.h"
#include "meta/mods.h"

namespace paper {
Sheet sheet;
namespace {
std::map<string, double> nums; std::map<string, string> texts; // what the lines can ask for
const Json& data() { static const Json d = files::json("text/paper.json"); return d; }

bool fits(const string& when) {
  for (auto& q : split(when, ' ')) { size_t k = q.find_first_of("<>="); if (k == string::npos) continue; double a = nums[q.substr(0, k)], b = atof(q.c_str() + k + 1); if (q[k] == '<' ? a >= b : q[k] == '>' ? a <= b : a != b) return false; } return true;
}
string filled(const string& s) {
  string out; for (size_t i = 0; i < s.size();) {
    size_t a = s.find('{', i), z = a == string::npos ? a : s.find('}', a); out += s.substr(i, a == string::npos ? a : a - i); if (z == string::npos) break; i = z + 1;
    auto part = split(s.substr(a + 1, z - a - 1), ':'); if (auto t = texts.find(part[0]); t != texts.end()) { out += t->second; continue; }
    double n = nums[part[0]]; out += fmtInt(n); if (part.size() > 2) out += " " + (n == 1 ? part[1] : part[2]);
  } return out;
}
// the first `take` lines that fit. Those without a condition come last, in any order. `general`: at least so many of them
vector<string> some(const Json& part) {
  vector<string> sure, any; for (auto& l : part["lines"]) { if (l.isText()) { any.push_back(l.text()); continue; } if (!fits(l[0].text())) continue; vector<string> of; for (size_t i = 1; i < l.size(); i++) of.push_back(l[i].text()); sure.push_back(looks().pick(of)); }
  for (size_t i = any.size(); i > 1; i--) std::swap(any[i - 1], any[size_t(looks().whole(0, int(i) - 1))]);
  size_t take = size_t(part["take"].whole(1)), general = std::min(any.size(), size_t(part["general"].whole())); if (sure.size() + general > take) sure.resize(take - general); for (auto& a : any) if (sure.size() < take) sure.push_back(a); for (auto& s : sure) s = filled(s); return sure;
}
}
void write(bool won, const string& title, const string& cat, const string& cause) {
  auto& S = game.stats; vector<string> lost; for (size_t i = S.lost.size(); i-- > 0;) if (auto& n = S.lost[i].name; n != cat && !n.empty() && std::find(lost.begin(), lost.end(), n) == lost.end()) lost.push_back(n); int found = int(run::found.size()); auto& L = S.lucky;
  nums = {{"won", won}, {"cats", S.maxCats}, {"splits", S.splits}, {"folds", S.folds}, {"perfect", S.perfect}, {"lost", double(lost.size())}, {"survived", S.survived}, {"kills", S.kills}, {"bosses", S.bossKills}, {"wave", game.wave}, {"seconds", S.time}, {"deaths", S.deaths}, {"grazes", S.grazes}, {"found", found}, {"level", config::rank(game.difficulty)}, {"luck", L.n > 1 ? std::round(L.p * 100) : 0}, {"luckwave", L.wave}, {"luckcats", L.n}};
  auto the = [](const string& c) { return c == "bullet" ? string("a bullet") : c.empty() || enemies::isBody(c) || startsWith(lower(c), "the ") ? c : "the " + c; };
  string names; for (size_t i = 0; i < lost.size() && i < 3; i++) names += (i ? i + 1 == std::min<size_t>(3, lost.size()) ? " and " : ", " : "") + lost[i]; unsigned line = unsigned(std::fmod(std::fabs(S.log10p * 1e5 + game.score), 0xffffff));
  texts = {{"cat", cat}, {"cause", cause}, {"time", fmtTime(S.time)}, {"odds", fmtOdds(S.log10p)}, {"difficulty", game.D.name}, {"luckcause", the(L.cause)}, {"names", names}, {"timeline", str("0x%06X", line)}};
  const Json& D = data(); sheet = {}; sheet.won = won; sheet.title = title; sheet.number = str("2611.%05u", line % 100000); sheet.hue = player.cats.empty() ? 0 : Player::hue(player.cats[0]); sheet.authors = {cat}; for (size_t i = 0; i < lost.size() && i < 3; i++) sheet.authors.push_back(lost[i]); if (lost.size() > 3) sheet.authors.push_back(str("%d more", int(lost.size()) - 3));
  sheet.last = D["former"].text(); for (auto& p : D["parts"]) sheet.parts.push_back({p["id"].text(), p["h"].text(), join(some(p), " ")}); for (auto& r : D["refs"]) sheet.refs.push_back(filled(r.text())); sheet.comments = some(D["comments"]); sheet.figure = D["figure"].text();
  Json v = Json::object(); v["lines"] = D["verdicts"]; sheet.verdict = join(some(v), " ");
}
string alive() { vector<string> P; for (auto& p : data()["alive"]) P.push_back(join(some(p), " ")); return join(P, "\n\n"); }
}
