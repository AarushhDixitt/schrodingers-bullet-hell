// Everything that flies about when something happens: glowing dots, sparks, rings, debris, curling tracks, small words.
// None of it matters for the rules, so it uses the "looks" kind of randomness.
#pragma once
#include "core/pool.h"
#include "draw/gpu.h"
#include "look/palette.h"
#include "space/world.h"

struct View;
struct Hues { std::array<u8, 6> list{}; int n = 0; Hues(int h) { list[0] = u8(h); n = 1; } Hues(std::initializer_list<int> l) { for (int h : l) if (n < 6) list[size_t(n++)] = u8(h); } int any() const; }; // one colour, or a few to pick from

namespace fx {
enum Shape : u8 { Dot, Spark, Square, Puff };
struct Particle { float x, y, vx, vy, life, whole, size, drag, grav; u8 shape, hue; };
struct Burst { double life = 0.7, size = 5; int shape = Dot; double drag = 2.6, angle = 0, spread = TAU, jitter = 0, vx = 0, vy = 0, grav = 0; };
struct Words { double size = 16, life = 1.1; bool serif = false; double vx = 0, vy = -40; bool always = false; double drag = 1.5; bool pop = true; };

extern Pool<Particle, 6000> particles;
extern double amount;                                      // a setting: fewer or more of everything
extern double gx, gy;                                      // the law of gravity also pulls at sparks
void clear();
void spawn(double x, double y, double vx, double vy, double life, double size, int hue, int shape = Dot, double drag = 2.5, double grav = 0);
void burst(double x, double y, double count, double speed, Hues hues, Burst o = {});
void sparks(double x, double y, double count, double speed, int hue, double angle = 0, double spread = TAU, double life = 0.45);
void ring(double x, double y, double r0, double r1, double life, int hue, double width = 3);
void text(double x, double y, string words, int hue, Words o = {});
void shatter(double x, double y, int hue, int count = 8, double size = 14, double speed = 220);
void track(double x, double y, double count, Hues hues, double speed = 280); // like in a bubble chamber: charged debris curling ever tighter
void update(double dt);
void draw(GpuCanvas& c, const View& v, bool chunky);
void drawWords(GpuCanvas& c);                              // on the HUD's layer, so that they stay crisp
}

// Warnings: every warning in the game is one of these three. Dashed: something is about to happen along here. Solid: it is happening.
namespace warn {
void line(Canvas& c, double x0, double y0, double x1, double y1, Rgb rgb, double a = 0.5, double w = 1.5, std::initializer_list<double> dash = {8, 10});
void ring(Canvas& c, double x, double y, double r, Rgb rgb, double a = 0.5, std::initializer_list<double> dash = {6, 8}, double w = 2);
enum State { Off, Soon, Live };
void beam(Canvas& c, double x, double y, double angle, double length, double half, Rgb rgb, int state, double t); // half: half the width that hurts
}
