#include "core/rng.h"
#include <chrono>

u32 fnv(std::string_view s) {
  // The web version hashes UTF-16 units. Seeds and topics are plain ASCII, where that is the same as bytes.
  u32 h = 0x811c9dc5u;
  for (unsigned char ch : s) { h ^= ch; h *= 0x01000193u; }
  return h;
}

double Rng::next() {
  count++;
  u32 t = a + b + d; d++;
  a = b ^ (b >> 9); b = c + (c << 3); c = (c << 21) | (c >> 11); c += t;
  return t / 4294967296.0;
}

Rng::Rng(std::string_view text) {
  string s(text);
  a = fnv(s); b = fnv(s + "#1"); c = fnv(s + "#2"); d = fnv(s + "#3");
  for (int i = 0; i < 15; i++) next();
  count = 0;
}

Rng& looks() {
  static Rng r(u32(std::chrono::steady_clock::now().time_since_epoch().count()));
  return r;
}

double gauss() {
  double u = 0, v = 0; while (u == 0) u = rnd(); while (v == 0) v = rnd();
  return std::sqrt(-2 * std::log(u)) * std::cos(TAU * v);
}

namespace seeded {
static bool active = false;
static string theSeed;
static std::unordered_map<string, Rng> rows;

void start(string s) { active = true; theSeed = std::move(s); rows.clear(); }
void stop() { active = false; theSeed.clear(); rows.clear(); }
bool on() { return active; }
const string& seed() { return theSeed; }
Rng& g(const string& topic) {
  if (!active) return looks();
  auto it = rows.find(topic);
  if (it == rows.end()) it = rows.emplace(topic, Rng(theSeed + "|" + topic)).first;
  return it->second;
}
Rng fresh(const string& topic) { return active ? Rng(theSeed + "|" + topic) : Rng(u32(rnd() * 4294967295.0)); }
std::unordered_map<string, int> counts() { std::unordered_map<string, int> out; for (auto& [k, r] : rows) out[k] = r.count; return out; }
void replay(const std::unordered_map<string, int>& c) { if (active) for (auto& [k, n] : c) { Rng& r = g(k); while (r.count < n) r.next(); } }
}
string layered(std::string_view packed, std::string_view by) {
  static const string LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; Rng r(by); string out; u32 v = 0; int bits = 0;
  for (char c : packed) { v = v << 6 | u32(LETTERS.find(c) & 63); if ((bits += 6) >= 8) { bits -= 8; out += char((v >> bits & 255) ^ u32(r() * 256)); } } return out;
}
