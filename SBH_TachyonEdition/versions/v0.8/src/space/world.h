// The arena: how large it is, and whether its edges are joined.
#pragma once
#include "core/base.h"

constexpr double W = 2200, H = 1400;       // units. A cat is 34 across
constexpr double STEP = 1.0 / 120;         // the longest time the world moves in one go
namespace world {
extern bool wrap;                          // a law can join opposite edges: what leaves on the right comes back on the left
struct Box { double x0 = 0, y0 = 0, x1 = W, y1 = H; };
extern bool boxed; extern Box box;         // a law can also make it smaller. box is always right, boxed tells if it isn't the whole arena
struct Wall { bool on = false; double x = 0, hw = 0, d0 = 0, d1 = 0; bool open = false; };
extern Wall wall;                          // one boss puts a wall with a door in the middle
// the shorter way from one x to another, through the edge if that is shorter
inline double dx(double d) { return wrap ? d - W * std::round(d / W) : d; }
inline double dy(double d) { return wrap ? d - H * std::round(d / H) : d; }
inline double dist2(double ax, double ay, double bx, double by) { double x = dx(ax - bx), y = dy(ay - by); return x * x + y * y; }
inline double dist(double ax, double ay, double bx, double by) { return std::sqrt(dist2(ax, ay, bx, by)); }
inline double inX(double x) { x = std::fmod(x, W); return x < 0 ? x + W : x; }
inline double inY(double y) { y = std::fmod(y, H); return y < 0 ? y + H : y; }
// keeps a body inside, `m` away from the walls; true if it touched one
template <class B> bool contain(B& b, double m, bool bounce = false) {
  if (wrap) { b.x = inX(b.x); b.y = inY(b.y); return false; }
  double x0 = box.x0 + m, x1 = box.x1 - m, y0 = box.y0 + m, y1 = box.y1 - m; bool hit = false;
  if (b.x < x0) { b.x = x0; b.vx = bounce ? std::abs(b.vx) : most(0, b.vx); hit = true; }
  if (b.x > x1) { b.x = x1; b.vx = bounce ? -std::abs(b.vx) : least(0, b.vx); hit = true; }
  if (b.y < y0) { b.y = y0; b.vy = bounce ? std::abs(b.vy) : most(0, b.vy); hit = true; }
  if (b.y > y1) { b.y = y1; b.vy = bounce ? -std::abs(b.vy) : least(0, b.vy); hit = true; }
  return hit;
}
}
