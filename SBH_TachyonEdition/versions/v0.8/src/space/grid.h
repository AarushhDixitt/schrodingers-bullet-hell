// The grid in the background: 45 x 29 points on springs. Explosions push them, black holes pull at them, and heavy things
// stretch the lines toward themselves, like mass bends space.
#pragma once
#include "draw/gpu.h"
#include "space/world.h"

struct View { double x0, y0, x1, y1; };                    // the part of the arena that is on the screen
struct Well { double x, y, reach, depth; };                // something heavy: how far its pull shows, and how strong it is

namespace grid {
constexpr double SPACE = 50; constexpr int COLS = int(W / SPACE) + 1, ROWS = int(H / SPACE) + 1;
extern bool on;                                            // a setting: the lines may stay straight
extern vector<Well> wells;                                 // filled every frame by the holes and the heavy things
void reset();
void update(double dt);
void impulse(double x, double y, double force, double r);  // + pushes away, - pulls in, once
void attract(double x, double y, double strength, double r, double dt); // pulls all the time
void wake(double x, double y, double vx, double vy, double r); // something flies past and takes the lines along
void draw(GpuCanvas& c, const View& v, Rgb line, Rgb hot, double pixel, double calm = 1); // pixel: one screen point in units of the arena
}
