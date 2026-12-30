// What Maxwell's Demon looks like and how it moves (the fight itself is in maxwell.cpp). A puppet: head, hips, hands and feet
// each hang on a spring, so arms, legs, fork and tail follow through by themselves. It scampers up its pole, slides down like
// a firefighter, leans out on the cat's side and peeks round the other. x = 0 is the pole, y is the arena's.
#pragma once
#include "draw/canvas.h"

class DemonPuppet {
 public:
  enum Mode { Work, Aims, Dizzy };                                // Aims: the fork points at the cat. Dizzy: it hangs from one hand while it erases
  explicit DemonPuppet(double y);
  void step(double dt, double y, double cx, double cy, Mode mode, double dx = 0); // y: where it hangs. cx, cy: the cat, seen from the pole. dx: how far the pole has moved
  bool on(double x, double y) const;                              // is that on its head, its trunk or its legs, as they are drawn?
  Vec head() const { return p[Head]; }
  double lowest() const { return most(p[FootA].y, p[FootB].y); }
  double twirling() const { return twirl; }                       // 1..0 while it spins its fork
  void draw(Canvas& c) const;

 private:
  enum Part { Head, Hip, HandA, HandB, FootA, FootB, PARTS };     // hand A holds the pole, hand B the fork
  struct Point : Vec { double vx = 0, vy = 0; };
  struct Pose { Vec at[PARTS]; double fork = 0, roll = 0, slide = 0; bool loose = false; }; // where everything wants to be. slide: 1 on the way down. loose: the feet dangle
  Point p[PARTS]; Mode mode = Work;
  double y, vy = 0, t = 0, side = 1, cycle = 0, lookX = 1, lookY = 0, slide = 0, roll = 0, squash = 0, blink = 1, blinkT = 1, recoil = 0, jab = 0.35, fork = 0.2, forkV = 0, tail = 0, tailV = 0, lift = 0, twirl = 0, twirlT = 2.5;

  void tick(double dt, double y, double cx, double cy);
  Pose climb(double dt); Pose hang() const;
  int catSide() const { return side < 0 ? -1 : 1; }
  void hose(Canvas& c, Vec a, Vec b, double length, double bend, double w, Rgb col) const; // a rubber arm or leg
  void drawFist(Canvas& c, Vec at, int half, bool onPole) const; void drawTail(Canvas& c, int d) const; void drawFork(Canvas& c) const; void drawHead(Canvas& c) const;
};
