#include "meta/labcode.h"
#include "core/files.h"
#include "core/json.h"

// After "LAB1-" come letters of 5 bits each, in groups of five. The bits, the highest first:
//   32 laws (the first in the list is the highest bit), 5 boss (0 none, else its place + 1), 3 cats (0 as usual, else 32 << k-1),
//   8 cheats, 6 how many things, and for each of them 7 its place in the list and 4 how often, less one
// filled up with zeros to a whole letter. Then two letters to check it: h = 7, for each letter h = (h * 31 + letter) mod 1021.
namespace labcode {
static const char LETTERS[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"; // no I, L, O or U, so nothing looks like something else
static const Json& lists() { static const Json j = files::json("text/lab.json"); return j; }
static int place(const char* list, const string& id) { const Json& l = lists()[list]; for (size_t i = 0; i < l.size(); i++) if (l[i].text() == id) return int(i); return -1; }
static int sum(const vector<int>& v, size_t n) { int h = 7; for (size_t i = 0; i < n; i++) h = (h * 31 + v[i]) % 1021; return h; }

string write(const Setup& s) {
  vector<int> bits; auto put = [&](u32 value, int n) { while (n--) bits.push_back(value >> n & 1); };
  u32 laws = 0; for (auto& l : s.laws) if (int k = place("laws", l); k >= 0 && k < 32) laws |= 1u << (31 - k); put(laws, 32); put(u32(place("bosses", s.boss) + 1), 5); put(s.cats >= 5 && s.cats <= 8 ? u32(s.cats - 4) : 0, 3);
  u32 cheats = 0; for (auto& q : s.cheats) if (int k = place("cheats", q); k >= 0 && k < 8) cheats |= 1u << (7 - k); put(cheats, 8);
  vector<std::pair<int, int>> t; for (auto& [id, n] : s.things) if (int k = place("things", id); k >= 0 && k < 128 && n > 0 && t.size() < 63) t.push_back({k, std::min(16, n)}); put(u32(t.size()), 6); for (auto& [k, n] : t) { put(u32(k), 7); put(u32(n - 1), 4); }
  while (bits.size() % 5) bits.push_back(0); vector<int> v; for (size_t i = 0; i < bits.size(); i += 5) { int k = 0; for (size_t j = 0; j < 5; j++) k = k * 2 + bits[i + j]; v.push_back(k); } int h = sum(v, v.size()); v.push_back(h / 32); v.push_back(h % 32);
  string out = "LAB1"; for (size_t i = 0; i < v.size(); i++) { if (i % 5 == 0) out += '-'; out += LETTERS[v[i]]; } return out;
}
bool read(std::string_view text, Setup& s) {
  string up; for (char c : text) up += char(std::toupper(u8(c))); size_t at = up.find("LAB1-"); if (at == string::npos) return false; vector<int> v; // what follows, up to the first sign that can't belong to it
  for (size_t i = at + 5; i < up.size(); i++) { char c = up[i]; if (c == '-') continue; if (c == 'O') c = '0'; if (c == 'I' || c == 'L') c = '1'; const char* p = std::strchr(LETTERS, c); if (!p || !c) break; v.push_back(int(p - LETTERS)); }
  if (v.size() < 13) return false; size_t n = v.size() - 2; if (sum(v, n) != v[n] * 32 + v[n + 1]) return false;
  size_t bit = 0; bool all = true; auto get = [&](int k) { u32 x = 0; while (k--) { if (bit / 5 >= n) { all = false; return 0u; } x = x * 2 + (u32(v[bit / 5]) >> (4 - bit % 5) & 1); bit++; } return x; };
  Setup r; const Json& L = lists(); u32 laws = get(32); for (size_t k = 0; k < L["laws"].size(); k++) if (laws >> (31 - k) & 1) r.laws.push_back(L["laws"][k].text()); u32 b = get(5); if (b > L["bosses"].size()) return false; if (b) r.boss = L["bosses"][size_t(b - 1)].text(); u32 q = get(3); if (q > 4) return false; r.cats = q ? int(q) + 4 : 0;
  u32 cheats = get(8); for (size_t k = 0; k < L["cheats"].size(); k++) if (cheats >> (7 - k) & 1) r.cheats.push_back(L["cheats"][k].text()); for (u32 k = get(6); k && all; k--) { u32 i = get(7), m = get(4); if (i >= L["things"].size()) return false; r.things.push_back({L["things"][size_t(i)].text(), int(m) + 1}); } // from a newer version: nothing half right
  if (!all) return false; s = std::move(r); return true;
}
}
