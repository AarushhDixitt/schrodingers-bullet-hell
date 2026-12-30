// How the three suns of the Three-Body Problem fly. Everything is Newton's: each pulls the others by GM / r², nothing holds them in the middle, and nothing
// limits their speed. Two things are not: the walls send them back (they lose a tenth of their speed), and before a set piece they glide to where it begins.
#pragma once
#include "space/world.h"
#include <array>
#include <functional>

namespace suns {
struct Star { double x = 0, y = 0, vx = 0, vy = 0; }; using Three = std::array<Star, 3>; using All = std::array<Star*, 3>;
void fly(const All& s, double dt, const std::function<void(Star&)>& wall = {});   // leapfrog: it keeps the energy, so an orbit stays an orbit
double energy(const Three& s);
// Set pieces: where each sun is and how fast, around (0, 0). From there gravity does the rest
const vector<Three>& eight();                                                     // the figure-eight, a start for every moment of it
double round();                                                                  // seconds that one round of it takes
Three line(double a, double way = 1);                                             // all three in a row, the outer two circling the middle one
Three sling(double a = 0);                                                        // two suns pass close to each other, and the third takes their energy along
const vector<Vec>& way();                                                         // its path from the close pass on, a point every 1/40 of a second
constexpr double MIDDLE = H / 2 - 50;                                             // around this height
}
