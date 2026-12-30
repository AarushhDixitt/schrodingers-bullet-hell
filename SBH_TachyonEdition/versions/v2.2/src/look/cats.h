// The cats. Every design is a recorded drawing (data/looks/cats.art); the bosses' cats also have parts that move, those
// are in cats_live.cpp. A cat blinks, breathes and tilts its head, each one in its own time.
#pragma once
#include "look/sprites.h"

namespace cats {
enum Face { Open, Blink, Dead, Happy };
void load();
extern string skin;                                                 // the design the player wears
extern bool calm;                                                   // no small movements (a setting for sensitive players)
const Sprite& sprite(int hue, int face, const string& skin, double units, bool bare = false); // the picture, painted for the size it will have on screen
struct Idle { bool blink; double tilt, breath; };
Idle idle(double t, double id);
// a cat s across, its middle at x, y. t: the time, or below 0 for the still picture. id tells cats apart, so that they don't
// all blink together. look: where its eye turns, if it follows something
void draw(Canvas& c, int hue, int face, double x, double y, double s, double t = -1, double id = 0, const Vec* look = nullptr, const string& skin = cats::skin);
void outline(Canvas& c);                                            // the head of the box cat as a path, on the 100 x 100 grid all designs share
void face(Canvas& c, Rgb rgb, int face);

struct Live {                                                       // the moving parts of one design
  bool back = false, behind = false, over = false, sways = false;
  std::function<void(Canvas&, int part, Rgb, int face, double t, double id, const Vec* look)> part; // part 0 back, 1 behind, 2 over
  std::function<bool(double t, double id, double out[3])> sway;     // moves the whole cat: right, down, turn
  double fit[3] = {1, 50, 52};                                      // how the design is made smaller to leave room for the parts
};
const Live* live(const string& skin);
}
