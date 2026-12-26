// Coverage: how much of every pixel a shape covers, from 0 to 1. This is what gives smooth edges without a graphics card.
//
// How it works: every edge of the shape writes down, for each pixel it crosses, how much the covered area changes there.
// Adding those changes up from left to right then gives the coverage of every pixel in the row. One pass, exact areas.
#pragma once
#include "draw/path.h"

class Coverage {
 public:
  void begin(int x0, int y0, int x1, int y1);         // the area to look at, in pixels (x1, y1 not included)
  void edge(Vec a, Vec b);
  void shape(const Path& p) { for (auto& q : p.parts) if (q.count > 1) { for (u32 i = 1; i < q.count; i++) edge(p.pts[q.from + i - 1], p.pts[q.from + i]); edge(p.pts[q.from + q.count - 1], p.pts[q.from]); } }
  void line(const Ribs& r);                           // the outline of a line; overlaps count once
  const float* row(int y, bool evenOdd = false);      // width numbers, for y between y0 and y1
  int x0 = 0, y0 = 0, w = 0, h = 0;
 private:
  void quad(Vec a, Vec b, Vec c, Vec d);
  vector<float> change, out;
  vector<int> lo, hi;                                 // which part of each row has anything in it
};
