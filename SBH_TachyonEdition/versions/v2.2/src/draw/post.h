// After-effects: the finished picture of the arena goes through here on its way to the screen. Bright things get a glow
// around them, black holes bend what is behind them, and laws and hits can tint, pixelate, shake or invert everything.
#pragma once
#include "platform/gl.h"

struct Lens { double x, y, strength, body; };           // in scene pixels. body < 0: a solid thing that isn't bent itself
struct Shade { double x, y, shadow, roll, spin, blue, light, wobX = 0, wobY = 0; }; // a black hole: how wide its shadow is, how its disc lies and turns, orange (0) or blue (1). wob: how far it is out of round, see Hole
struct Ripple { double x, y, r, a; };                   // a ring that runs outward and pushes the picture aside
struct Looks {                                          // how strong each effect is; 0 is off, except where noted
  double bloom = 0.9, thresh = 0.55, ca = 0, glitch = 0, pixel = 0, posterize = 0, invert = 0, vignette = 0.5, grain = 0.03, scan = 0, sat = 1 /* 1 is normal */, rewind = 0, time = 0;
  double flash[4] = {0, 0, 0, 0};                       // red, green, blue (0 to 1), strength
  vector<Lens> lenses; vector<Ripple> ripples; vector<Shade> holes; // at most 8, 4 and 6 count
};
class Post {
 public:
  void start();                                         // also again, after the graphics memory was lost
  void begin(int w, int h);                             // everything drawn from now on goes into the scene
  void finish(const Looks& k, int w, int h, const gl::Target* to = nullptr); // glow and effects, onto the window (w x h)
  gl::Target scene;
 private:
  gl::Program down, blur, comp; GLuint empty = 0; gl::Target half, qa, qb, ea, eb;
};
