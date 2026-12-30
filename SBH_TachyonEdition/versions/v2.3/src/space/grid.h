// The grid in the background: points on springs. Explosions push them, and heavy things bend the lines the way mass bends space.
// It is larger than the arena: space goes on past the border, only the cats can't.
#pragma once
#include "draw/gpu.h"
#include "space/world.h"

struct View { double x0, y0, x1, y1; };                    // the part of the arena that is on the screen
// Something heavy. rs: its Schwarzschild radius, 2GM/c², as large as the game draws it. body: how large the thing itself is; a
// black hole is no larger than rs. rim: where space is flat again. k: 0 to 1 while it comes and goes
// wobX, wobY: out of round, see Hole. glow: how much of the light it gets that its lines have by moving
struct Well { double x, y, rs, body, rim, k, wobX = 0, wobY = 0, glow = 1; };

namespace grid {
constexpr double SPACE = 50; constexpr int ACROSS = int(W / SPACE), DOWN = int(H / SPACE), MORE = 20; // squares of the arena, and rows of springs past each border. Further out nothing ever moves
constexpr int COLS = ACROSS + 1 + 2 * MORE, ROWS = DOWN + 1 + 2 * MORE;
extern bool on;                                            // a setting: the lines may stay straight
extern vector<Well> wells;                                 // filled every frame by the holes and the heavy things
void reset();
void update(double dt);
void impulse(double x, double y, double force, double r);  // + pushes away, - pulls in, once
void attract(double x, double y, double strength, double r, double dt); // pulls all the time
void wake(double x, double y, double vx, double vy, double r); // something flies past and takes the lines along
void swell(GpuCanvas& c, const View& v, Rgb light, Rgb shade, double calm = 1); // gravitational waves as a landscape. After draw(), because the valleys darken the lines
void draw(GpuCanvas& c, const View& v, Rgb line, Rgb hot, double pixel, double calm = 1); // pixel: one screen point in units of the arena
}
