// Black holes among themselves. Nothing here follows a script: every hole pulls on every other, and what comes of it, comes of it.
//   pull    a = GM/r² (1 + 3h²/(c²r²)), as in gravity.h, with GM = c²/2 · (both rs), and h = r × v of one as seen from the other. The lighter one
//           does most of the moving, so that both together keep their momentum. Einstein's part leaves no circle closer than 3 rs: from there they plunge
//   waves   carry off the energy P = 8/15 · G³m₁²m₂²/(c⁵r⁴) · (12v² - 11ṙ²) (Peters and Mathews, 1963), here LOSS times as much. So they come
//           closer, circle faster (Kepler), and lose still more: the chirp
//   gas     they gather circles both of them, a little slower than they do. It takes holes that fly past along into a circle, and brakes them there.
//           Around 3 rs it ends, as every disc does. Real pairs need it too: waves alone would take longer than the universe is old
// With more than two, the closest two count as one for the third, and so on (Jacobi's way of taking such a dance apart). Waves and gas act between those.
#pragma once
#include "space/holes.h"

struct Pair { // two holes that will be one, and what goes with it: the wave, the countdown, the sound. a and b are nullptr once one of them is gone
  Hole *a, *b; double on = 0, left = 0; bool here = true, told = false, chirped = false; // on: 0 to 1, fades in and out. left: seconds, as far as one can tell
  double angle = 0, turn = 0, cx = 0, cy = 0, d = 0, f = 0, strong = 0, age = 0; int wave = 0;    // f: 0 to 1, how far they are along. age: seconds since they were announced, up to AHEAD
};
namespace holes {
extern vector<std::unique_ptr<Pair>> pairs;
constexpr double WIDEST = 7, NEAR = 3.4, TOUCH = 0.8;                                // in both radii added up. Inside WIDEST there is gas that circles them both, inside NEAR a merger is certain and gets announced, at TOUCH they are one
void wander(double dt);                                                             // every step: where holes and groups of them drift,
void fall(double dt);                                                               // how they fall around each other,
void watch(double dt);                                                              // and what the player gets to know of it
void coalesce(Pair p);                                                              // the end of it, in holes.cpp
void forget(const Hole* h);                                                         // it is gone
void twins(double x, double y, double m1, double m2, const HoleSpec& o = {});       // two on a circle, just before they are announced
void mirror();                                                                      // left and right change places
void noPairs();
double lossRate(double nu, double d, double s, double inward);                      // what waves take off their speed, per second. nu = m₁m₂/M², s: both radii, inward: how much of the speed is toward each other, squared
double circle(double d, double s);                                                  // the speed that keeps them on a circle
}
