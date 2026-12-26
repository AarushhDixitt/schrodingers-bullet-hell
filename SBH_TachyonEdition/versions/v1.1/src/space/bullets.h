// The two rows of bullets: yours and theirs. There can be thousands, so they are small plain items without any functions of
// their own; one loop moves them all. What the laws do to them happens in the same pass.
#pragma once
#include "core/pool.h"
#include "draw/gpu.h"
#include "look/palette.h"
#include "space/grid.h"

inline constexpr float FAINT = 0.2f; // seconds that bullets are harmless, and your cats untouchable, when they come out of a wormhole
struct Shot { float x, y, vx, vy, life, dmg, age, wide, pace; int last; u8 hue; bool ghost, pierce, bounce, wave; };      // yours. last: the enemy it hit last. wave: spreads out (duality)

struct Bullet {                                                                                                         // theirs
  float x, y, vx, vy, r, life, acc, turn, delay, top, low, age, gx, gy, cx, cy, spring, charge, own, pace, warp;           // own: its own speed, before the Doppler effect. pace: how fast time runs for it. warp: seconds until it hurts again, after a wormhole
  u8 hue, shape, bounces; bool grazed, neutral, molecule, mine, pop, doubt; bool faint() const { return warp > 0; }                                       // mine: follows you and bursts. doubt: half see-through, it may not be real
};
enum BulletShape : u8 { Round, Long, Core, Gear };

struct Fire {                                                                                                           // how a bullet should be, for bullets::fire
  int hue = Hue::red; double r = 7; int shape = Round; double life = 9, acc = 0, turn = 0, delay = 0, top = 1e9, low = 0, gx = 0, gy = 0; int bounces = 0; double charge = 0;
  bool neutral = false, molecule = false, mine = false, pop = false, doubt = false; double cx = 0, cy = 0, spring = 0;     // spring: how hard it is pulled back to cx, cy
};

extern Pool<Shot, 3000> shots;
extern Pool<Bullet, 4000> bullets;

namespace volley {
void clear();
void shoot(double x, double y, double vx, double vy, double dmg, int hue, bool ghost = false);                           // one of yours
void shootRing(double x, double y, int n, int hue);
Bullet* fire(double x, double y, double vx, double vy, const Fire& f = {});                                             // one of theirs
void ring(double x, double y, int n, double speed, const Fire& f = {}, double from = 0);
void fan(double x, double y, double angle, int n, double spread, double speed, const Fire& f = {});
void aimed(double x, double y, double tx, double ty, double speed, const Fire& f = {}, int n = 1, double spread = 0);
int clear(double x, double y, double r, double sparkle = 0.5);                                                           // wipes out their bullets in a circle; how many
void moveShots(double dt);
void moveBullets(double dt);
void drawShots(GpuCanvas& c, const View& v, bool chunky);
void drawBullets(GpuCanvas& c, const View& v, bool chunky);
extern string trail;                                                                                                    // how your shots look, from the cabinet
}
