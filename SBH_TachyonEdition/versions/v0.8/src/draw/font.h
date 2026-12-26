// Fonts: letters as outlines, how wide they are, and how to line them up into a text. The files are made by tools/fonts.py.
#pragma once
#include "draw/path.h"

struct Glyph { float width = 0; u32 at = 0; u16 steps = 0; i16 box[4]{}; };

class Face { // one font file
 public:
  bool load(const string& name);
  int find(u32 letter) const;                 // -1: this font doesn't have it
  double kern(int left, int right) const;
  int joined(int a, int b, int c) const;      // the glyph that fi or ffi melt into, or -1
  int evenDigit(int g) const;                 // the same digit, all equally wide
  void outline(int g, const Mat& m, Path& out) const;
  string name; int id = 0;
  float em = 1000, ascent = 0, descent = 0, gap = 0, xHeight = 0, capHeight = 0, underAt = 0, underWidth = 0;
  vector<Glyph> glyphs;
 private:
  vector<std::pair<u32, u32>> letters; std::array<i16, 384> quick{};
  std::unordered_map<u32, float> pairs; vector<u32> melts; vector<std::pair<u32, u32>> digits; string steps;
};

// What the game asks for: a kind of lettering. Letters a font lacks come from the next one in its list.
enum class Type : u8 { Text, TextItalic, TextBold, TextBoldItalic, Hand, HandBold, Scrawl, Hud, HudBold, Mono, MonoSemi, MonoBold, Title, TitleBlack, TitleMedium, COUNT };
struct Font { Type type = Type::Text; double size = 16; bool evenDigits = false; };

struct Placed { const Face* face; int glyph; double x; };   // one letter in a line of text, x from the beginning
struct Line { vector<Placed> letters; double width = 0; };

namespace fonts {
void load();
const vector<const Face*>& list(Type t);
void shape(const Font& f, std::string_view text, double spacing, Line& out);   // the work: letters to positions
double width(const Font& f, std::string_view text, double spacing = 0);
struct Height { double up, down, gap; };                                             // above and below the line the letters stand on
Height natural(const Font& f);                                                   // how tall a line of text is
Height square(const Font& f);                                                    // the same, squeezed into exactly one font size
}
