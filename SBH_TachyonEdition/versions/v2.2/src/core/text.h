// Words and numbers as text. All text in the game is UTF-8, so one letter can take several bytes ("ψ" takes two).
#pragma once
#include "core/base.h"
#include <cstdarg>

string str(const char* format, ...);          // like printf, but gives the text back: str("%d cats", n)
u32 nextChar(const char*& p);                 // reads one letter and moves on; 0 at the end
inline u32 utf8Next(std::string_view s, size_t& i) { // the same for a piece of text that doesn't end in a 0
  u8 a = u8(s[i++]); if (a < 0x80) return a;
  int more = a >= 0xf0 ? 3 : a >= 0xe0 ? 2 : 1; u32 c = a & (0x3f >> more);
  while (more-- && i < s.size() && (u8(s[i]) & 0xc0) == 0x80) c = c << 6 | (u8(s[i++]) & 0x3f);
  return c;
}
void addChar(string& out, u32 codepoint);
int countChars(std::string_view s);
string upper(std::string_view s);             // also for é, ψ and friends
string lower(string s);                       // only A to Z
vector<string> split(std::string_view s, char at);
string trim(std::string_view s);
string replaceAll(string s, std::string_view from, std::string_view to);
inline string shellWord(const string& s) { return "'" + replaceAll(s, "'", "'\\''") + "'"; } // for a command line on Linux or a Mac: whatever is in it, it stays one word
bool startsWith(std::string_view s, std::string_view with);
bool contains(std::string_view s, std::string_view what);
string join(const vector<string>& v, std::string_view between);

// numbers the way the game shows them
string fmtInt(double n);                      // 12,345
string fmtNum(double v, int most = 3);        // the shortest form: 2, 2.5, 0.125
string fmtPct(double p);                      // 0.0123 -> 1.23%
string fmtFrac(double p);                     // 0.125 -> 1/8
string fmtTime(double seconds);               // 1:05
string fmtSplit(double seconds, bool sign = false); // +0.8
string fmtOdds(double log10p);                // 1 in 4,096
string supNum(int n);                         // 10² style digits
string ketBits(int bits, int n);              // |010⟩
