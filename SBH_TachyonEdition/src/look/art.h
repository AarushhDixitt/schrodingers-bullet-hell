// Art: drawings that are stored as data. A drawing is a list of canvas commands ("move there, line to there, fill"),
// recorded from the web version by tools/export-v6.mjs. Its colours are written as  k x (a colour of the palette) + rest,
// so the same drawing comes out right in every colour. The files are data/looks/*.art, plain text, easy to look into.
#pragma once
#include "draw/canvas.h"

namespace art {
struct Drawing {
  vector<u8> ops; vector<float> nums; vector<string> words;     // the commands, and the numbers that belong to them, in order
  vector<std::pair<int, std::unique_ptr<Drawing>>> inner;       // pictures inside the picture: width << 16 | height, and what they show
  double extra = 0;                                             // a number behind the name (for trails: how long all pictures take)
  void draw(Canvas& c, const u8 tones[3], double sharp = 1) const; // tones: what colours 0, 1 and 2 of the recording are. sharp: how much finer inner pictures are painted
};
bool load(const string& file, const string& prefix);            // adds everything in it as "prefix:name part"
const Drawing* find(const string& key);
}
