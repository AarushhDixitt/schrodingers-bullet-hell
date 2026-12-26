// The four steps of a save code, and the same four backwards:
//   squeeze    repeats in the text become "copy so many bytes from so far back"
//   seal       two numbers that depend on every byte. Change one, and they no longer fit
//   scramble   every byte is mixed with the next one of a row of numbers that starts from the seal
//   write      the seal and the bytes as hexadecimal digits
// Everything is whole numbers of 32 bits that wrap around, which JavaScript and C++ agree on to the last bit.
#include "meta/codes.h"
#include "core/text.h"

namespace codes {
namespace {
constexpr u32 KEY[] = {0x51C47B0B, 0xA11E0DEA, 0x1935D1CE, 0x0B0C5CA7}, MOST = 1 << 23; using Bytes = vector<u8>; struct Seal { u32 p, q; bool operator==(const Seal&) const = default; };

u32 mix(u32 h) { h ^= h >> 16; h *= 0x85EBCA6B; h ^= h >> 13; h *= 0xC2B2AE35; return h ^ h >> 16; }
Seal seal(const Bytes& b) {
  u32 p = KEY[0], q = KEY[1]; for (u8 c : b) { p = (p ^ c) * 0x01000193; q = ((q << 5 | q >> 27) + c) * 0x9E3779B1; }
  p = mix(p ^ u32(b.size()) ^ q); q = mix(q ^ KEY[2] ^ p); return {p, q};
}
void scramble(Bytes& b, Seal s) { // doing it twice gives back what was there
  u32 x = s.p ^ KEY[2], y = s.q ^ KEY[3]; if (!y) y = 1;
  for (size_t i = 0; i < b.size(); i++) { if (i % 4 == 0) { y ^= y << 13; y ^= y >> 17; y ^= y << 5; x = x * 0x0019660D + 0x3C6EF35F; } b[i] ^= u8((x ^ y) >> 8 * (i % 4)); }
}

// ----- packing: a byte below 128 says how many plain bytes follow, any other is a repeat: its length, then how far back -----
Bytes squeeze(std::string_view t) {
  size_t n = t.size(), i = 0, from = 0; auto a = [&](size_t k) { return u32(u8(t[k])); }; Bytes out{1, u8(n), u8(n >> 8), u8(n >> 16), u8(n >> 24)}; vector<int> last(65536, -1), prev(n); // last: the newest place that starts with these four bytes. prev: the one before it
  auto at = [&](size_t k) { return (a(k) | a(k + 1) << 8 | a(k + 2) << 16 | a(k + 3) << 24) * 0x9E3779B1 >> 16; }; auto note = [&](size_t k) { if (k + 4 <= n) { u32 h = at(k); prev[k] = last[h]; last[h] = int(k); } };
  auto plain = [&](size_t to) { while (from < to) { size_t m = std::min<size_t>(128, to - from); out.push_back(u8(m - 1)); for (size_t k = 0; k < m; k++) out.push_back(u8(t[from + k])); from += m; } };
  while (i < n) {
    size_t length = 0, back = 0; if (i + 4 <= n) for (int j = last[at(i)], tries = 64; j >= 0 && i - size_t(j) < 65536 && tries--; j = prev[size_t(j)]) { size_t m = 0; while (m < 131 && i + m < n && t[size_t(j) + m] == t[i + m]) m++; if (m > length) { length = m; back = i - size_t(j); } }
    if (length < 4) { note(i++); continue; } plain(i); out.push_back(u8(124 + length)); out.push_back(u8(back)); out.push_back(u8(back >> 8)); for (size_t k = 0; k < length; k++) note(i + k); i += length; from = i;
  }
  plain(n); return out;
}
bool stretch(const Bytes& b, string& out) { // trusts nothing: every length is checked before it is used
  if (b.size() < 5 || b[0] != 1) return false; size_t n = b[1] | b[2] << 8 | b[3] << 16 | size_t(b[4]) << 24, i = 5; if (n > MOST) return false; out.clear(); out.reserve(n);
  while (i < b.size()) {
    size_t c = b[i++]; if (c < 128) { if (i + c + 1 > b.size() || out.size() + c + 1 > n) return false; out.append(reinterpret_cast<const char*>(&b[i]), c + 1); i += c + 1; continue; }
    if (i + 2 > b.size()) return false; size_t m = c - 124, back = size_t(b[i]) | size_t(b[i + 1]) << 8; i += 2; if (!back || back > out.size() || out.size() + m > n) return false; for (size_t k = 0; k < m; k++) out += out[out.size() - back]; // it may run into itself, that is how one letter becomes a hundred
  } return out.size() == n;
}
bool isText(std::string_view s) { // proper UTF-8, and nothing else
  for (size_t i = 0; i < s.size();) {
    u32 c = u8(s[i]); int more = c < 0x80 ? 0 : c >= 0xC2 && c < 0xE0 ? 1 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : -1; if (more < 0 || i + size_t(more) >= s.size()) return false; u32 v = more ? c & (0x3F >> more) : c;
    for (int k = 1; k <= more; k++) { u32 d = u8(s[i + size_t(k)]); if ((d & 0xC0) != 0x80) return false; v = v << 6 | (d & 0x3F); } if ((more == 2 && (v < 0x800 || (v >= 0xD800 && v < 0xE000))) || (more == 3 && (v < 0x10000 || v > 0x10FFFF))) return false; i += size_t(more) + 1;
  } return true;
}
}

string pack(const string& text) { Bytes b = squeeze(text); Seal s = seal(b); scramble(b, s); static constexpr char HEX[] = "0123456789ABCDEF"; string out = "QCAT5-" + str("%08X%08X", s.p, s.q); out.reserve(out.size() + b.size() * 2); for (u8 c : b) { out += HEX[c >> 4]; out += HEX[c & 15]; } return out; }
bool unpack(std::string_view code, string& text) {
  Bytes all; int half = -1; for (char c : code.substr(6)) { if (isspace(u8(c))) continue; int v = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; if (v < 0) return false; if (half < 0) half = v; else { all.push_back(u8(half << 4 | v)); half = -1; } } if (half >= 0 || all.size() < 13) return false;
  auto four = [&](size_t k) { return u32(all[k]) << 24 | u32(all[k + 1]) << 16 | u32(all[k + 2]) << 8 | all[k + 3]; }; Seal s{four(0), four(4)}; Bytes b(all.begin() + 8, all.end()); scramble(b, s); return seal(b) == s && stretch(b, text) && isText(text);
}
}
