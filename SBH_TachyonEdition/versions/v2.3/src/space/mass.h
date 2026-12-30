// Mass: every rule for how heavy a thing is and what its weight does. Every enemy and boss has a mass (an electron 0.6, a neutron star
// 20), your cats weigh more the more of them there are, and a bullet weighs what its size suggests. Weight decides five
// things: how hard gravity holds a thing, what a black hole gains by swallowing it, how much it stretches near one, how far
// it bends space, and how hard a neutron star, a quasar or a magnetar pulls.
// What is heavier in reality is heavier here, in the same order. The real numbers go from a neutrino to a quasar, over 70 powers of ten, so they are squeezed:
// 0.6 · (kg / an electron) ^ 0.16 up to a lead nucleus, and from there only ^ 0.0115. The list with every weight in kg is in Cloud Edition, space/07a_mass.js.
// (In empty space heavy and light fall equally fast. Things here move through drag, where heavier does fall faster.)
#pragma once
#include "draw/post.h"
#include "space/fields.h"
#include "space/grid.h"

struct Enemy; struct Hole; class Canvas;
namespace mass {
constexpr double KG = 4;                                    // what one cat weighs on the wavefunction panel
constexpr double HIGGS = 1.6;                               // everything with mass is held this much harder inside a Higgs field
constexpr double MEAL = 0.8;                                // suns a black hole gains per unit of mass it swallows
constexpr double LIGHT = 0.5;                               // a fold or a touch throws everything lighter than this only as far as this, or a neutrino would leave the arena
constexpr double BITE = 0.4, LOOSE = 2.5;                   // an elite loses this share of its health to a hole, then none can hold it for that many seconds
constexpr double HELD_PULL = 2.2, HELD_DASH = 0.4;          // cats a hole can hold are pulled that much harder, and dash only that far
inline double heldDrag(double holeR) { return 1.08 + holeR / 400; } // ... and are dragged in at up to that many times their running speed
double enemy(const Enemy& e, double drag);
double cats(int n);
double holds(double M);                                     // the number of cats a hole of M suns can hold. One cat always gets away
double outruns(int n);                                      // the other way round: the heaviest hole that n cats can outrun
double bullet(double r);
double far(double m);                                       // how far a dense star's pull reaches
struct StarField : Field { StarField() { parts = Acc | Bend | Fly; } double fly(Enemy* me, double x, double y, Kind k, float& vx, float& vy, double w, double dt) override; void acc(Enemy* me, double x, double y, Kind k, Vec& o, double w) override; void bend(Enemy* me, double x, double y, Vec& o) override; }; // neutron stars, quasars, magnetars
void stretched(Canvas& c, double x, double y, double wx, double wy, const std::function<void()>& draw); // draws something pulled long by the tide of a hole nearby
enum Shows { Never, Holes, Dense, All };
bool shows(Shows what);                                     // the setting for how much bending of space is drawn
void wells(vector<Well>& out);                              // dents in the grid
void lenses(vector<Lens>& list);                            // and lenses over the picture, the strongest first
}
