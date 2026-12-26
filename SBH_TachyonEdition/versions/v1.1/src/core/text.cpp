#include "core/text.h"
#include <cstdio>

string str(const char* format, ...) {
  char small[512];
  va_list a, b; va_start(a, format); va_copy(b, a);
  int n = std::vsnprintf(small, sizeof small, format, a); va_end(a);
  if (n < int(sizeof small)) { va_end(b); return n < 0 ? string() : string(small, n); }
  string big(n + 1, '\0'); std::vsnprintf(big.data(), big.size(), format, b); va_end(b);
  big.resize(n); return big;
}

u32 nextChar(const char*& p) {
  auto c = u8(*p); if (!c) return 0;
  p++;
  int more = c < 0x80 ? 0 : c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
  u32 v = more == 0 ? c : c & (0x3f >> more);
  while (more-- > 0 && (u8(*p) & 0xc0) == 0x80) v = v << 6 | (u8(*p++) & 0x3f);
  return v;
}

void addChar(string& o, u32 c) {
  if (c < 0x80) o += char(c);
  else if (c < 0x800) { o += char(0xc0 | c >> 6); o += char(0x80 | (c & 63)); }
  else if (c < 0x10000) { o += char(0xe0 | c >> 12); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); }
  else { o += char(0xf0 | c >> 18); o += char(0x80 | (c >> 12 & 63)); o += char(0x80 | (c >> 6 & 63)); o += char(0x80 | (c & 63)); }
}

int countChars(std::string_view s) { int n = 0; for (char c : s) n += (u8(c) & 0xc0) != 0x80; return n; }

string lower(string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c + 32); return s; }
string upper(std::string_view s) {
  string in(s), out; const char* p = in.c_str();
  while (u32 c = nextChar(p)) {
    if (c >= 'a' && c <= 'z') c -= 32;
    else if ((c >= 0xe0 && c <= 0xfe && c != 0xf7) || (c >= 0x3b1 && c <= 0x3c9 && c != 0x3c2)) c -= 32;
    else if (c >= 0x100 && c < 0x180 && c != 0x131 && c != 0x138 && c != 0x149 && c % 2 == 1) c--;
    addChar(out, c);
  }
  return out;
}

vector<string> split(std::string_view s, char at) {
  vector<string> out; size_t from = 0;
  for (size_t i = 0; i <= s.size(); i++) if (i == s.size() || s[i] == at) { out.emplace_back(s.substr(from, i - from)); from = i + 1; }
  return out;
}
string trim(std::string_view s) {
  size_t a = 0, b = s.size();
  while (a < b && u8(s[a]) <= ' ') a++;
  while (b > a && u8(s[b - 1]) <= ' ') b--;
  return string(s.substr(a, b - a));
}
string replaceAll(string s, std::string_view from, std::string_view to) {
  for (size_t i = 0; (i = s.find(from, i)) != string::npos; i += to.size()) s.replace(i, from.size(), to);
  return s;
}
bool startsWith(std::string_view s, std::string_view w) { return s.substr(0, w.size()) == w; }
bool contains(std::string_view s, std::string_view w) { return s.find(w) != std::string_view::npos; }
string join(const vector<string>& v, std::string_view between) { string o; for (size_t i = 0; i < v.size(); i++) { if (i) o += between; o += v[i]; } return o; }

string fmtInt(double n) {
  string d = str("%.0f", std::floor(std::abs(n))), out;
  for (size_t i = 0; i < d.size(); i++) { if (i && (d.size() - i) % 3 == 0) out += ','; out += d[i]; }
  return n < 0 ? "-" + out : out;
}
string fmtNum(double v, int most) {
  string s = str("%.*f", most, v);
  if (s.find('.') != string::npos) { while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); }
  return s == "-0" ? "0" : s;
}
string fmtPct(double p) {
  if (p >= 0.995) return str("%.0f%%", p * 100);
  if (p >= 0.1) return str("%.1f%%", p * 100);
  if (p >= 0.001) return str("%.2f%%", p * 100);
  int e = p > 0 ? int(std::floor(std::log10(p * 100))) : 0;
  return str("%.1fe%+d%%", p * 100 / std::pow(10, e), e);
}
string fmtFrac(double p) {
  for (int d : {2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 32, 64, 128, 256}) {
    int n = int(std::lround(p * d));
    if (n > 0 && std::abs(double(n) / d - p) < 1e-6) { int a = n, b = d; while (b) { int t = a % b; a = b; b = t; } return str("%d/%d", n / a, d / a); }
  }
  return fmtPct(p);
}
string fmtTime(double s) { int t = int(most(0, std::floor(s))); return str("%d:%02d", t / 60, t % 60); }
string fmtSplit(double s, bool sign) {
  bool neg = s < 0; s = std::abs(s); int m = int(s / 60); double r = s - m * 60;
  return (sign ? (neg ? "−" : "+") : neg ? "−" : "") + (m ? str("%d:%04.1f", m, r) : str("%.1f", r));
}
string supNum(int n) {
  static const char* sup[] = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"};
  string out; for (char c : str("%d", n)) out += c == '-' ? "⁻" : sup[c - '0']; return out;
}
string fmtOdds(double log10p) {
  double e = -log10p;
  if (e < 0.0001) return "certain";
  if (e < 6) { double v = std::pow(10, e); return "1 in " + (v < 10 ? str("%.1f", v) : fmtInt(std::round(v))); }
  double ex = std::floor(e); return str("1 in %.1f×10", std::pow(10, e - ex)) + supNum(int(ex));
}
string ketBits(int b, int n) { if (n <= 0) return "|0⟩"; string s = "|"; for (int i = 0; i < n; i++) s += b >> i & 1 ? '1' : '0'; return s + "⟩"; }
