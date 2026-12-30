// Gravity, from Einstein's equations. Schwarzschild found in 1916 what they give for a black hole, and nearly everything here
// follows from his answer. rs = 2GM/c² is the radius of the hole itself, r the distance from its middle, f = 1 - rs/r:
//   a thing that flies freely     a = -GM/r² (1 + 3h²/(c²r²)),  h = r × v. Newton's pull, and Einstein's part, which grows with the speed across
//   light                         only Einstein's part is left. So it is bent twice as far as Newton thought
//   a thing that holds against it a = GM / (r² √f). Cats and enemies push off from space and feel this one
//   clocks                        run at √f
//   a hole that turns             takes the space around it along, by ω = 2GJ/(c²r³) (Lense and Thirring, 1918)
//   news                          of a change in any of this travels at c
//   a merged hole                 rings like a bell, and its shape goes with e^(-t/τ) cos ωt (the numbers: Berti, Cardoso and Will, 2006)
// Several holes: their pulls don't simply add up, because gravity has weight itself. The full answer needs a supercomputer, but for holes that
// rest for a moment there is a short one (Brill and Lindquist, 1963). Every hole has a share s = m/2ρ (ρ: the distance, measured so that space
// looks the same in all directions), and the shares are what adds up: S = s1 + s2 + ... Then
//   clocks run at (1 - S)/(1 + S). With one hole that is √f again
//   what holds against it feels the sum of all GM/r², divided by that. So each hole pulls harder because the others are there
//   close to each other they weigh less than apart, m = M / (1 + the others' shares): what is missing is the energy that binds them
// Not in it: what their own movement adds. Bullets and light only feel the lighter masses. Some hole's widths away that is within 1% of the whole answer, very close it isn't. What isn't real is how large and how fast it all is, see holes::facts and mass.h.
#pragma once
#include "space/world.h"

struct Hole;
namespace gravity {
constexpr double C = 1180;                                 // the speed of light, in units a second. Your shots are light, so it is their speed
constexpr double WAVE = 500;                              // the speed of gravitational waves. Really it is C, but then one wave would be wider than the screen, and nobody would see the spiral
struct Body { double x = 0, y = 0, vx = 0, vy = 0, rs = 0, walk = 0, drag = 0, r = 1, M = 0; }; // something heavy, M suns. walk: GM as those feel it who push against it. drag: ω r³. r: nothing comes closer than that
double factor(double rs, double r);                        // how much harder than Newton's the pull on a thing that holds against it is
double spun(double rs, double turns);                      // ω r³ of a hole that turns at this share of the fastest possible (0 to 1)

void clear();
void begin();                                              // every step: first this,
void tell(int id, const Body& now);                        // then every hole that is there says where it is and how heavy,
void end(double dt);                                       // and those that said nothing are gone. Far away that shows later
void mirror();                                             // left and right change places
bool any();

Vec walker(double x, double y, double heavy = 1e99, double times = 1);     // the pull on one that holds against it. Holes of more than `heavy` suns count `times` as much
double fly(double x, double y, float& vx, float& vy, double weight, double dt); // changes the velocity of one that flies freely; gives how fast its clock runs
double shine(double x, double y, float& vx, float& vy, double dt);         // the same for light: it turns, and seen from afar it slows down
double shine(const Body& b, double x, double y, float& vx, float& vy, double dt); // past one star
double clock(double x, double y);                                          // of one that stands there
Vec dragged(double x, double y);                                           // how far space itself carries a thing along, in units a second: turning holes, and waves

// ----- gravitational waves -----
// Two holes that circle each other send out a wave with twice their frequency (the quadrupole formula, Einstein 1918). It moves things across its own way, never along
// it: while it stretches space in one direction, it squeezes it in the other. The strain fades with 1/r.
int wave(double x, double y);                              // begins a source; gives its number
void carry(int id, double x, double y);                    // the source is there now
void swing(int id, double phase, double strong);           // every step: where in its swing the source is, and how strong
bool waving();
Vec ripple(double x, double y);                            // how far a point is moved by all waves now
double height(double x, double y);                          // the same wave as a landscape, the way it is usually drawn: 1 on a high crest, -1 in a deep valley
struct Ring { double w = 0, tau = 0; };
Ring ring(double rs, double turns);                        // how fast a new hole swings, and how soon that dies down
}
