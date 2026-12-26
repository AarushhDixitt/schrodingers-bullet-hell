// The camera: which part of the arena is on the screen, how close, how much it shakes. Also the ways between the three kinds
// of places: the arena (units), the picture (pixels), and the menus and the HUD (points: pixels / Windows' zoom).
#pragma once
#include "draw/canvas.h"
#include "space/grid.h"

struct Screen { int sw = 1, sh = 1; double w = 1, h = 1, rs = 1; void set(int pxW, int pxH, double scale) { sw = pxW; sh = pxH; rs = scale; w = pxW / scale; h = pxH / scale; } }; // sw, sh in pixels; w, h in points; rs: pixels per point
extern Screen screen;

struct Camera {
  double x = W / 2, y = H / 2, zoom = 1, baseZoom = 1, rot = 0, trauma = 0, t = 0, shakeX = 0, shakeY = 0; bool free = false;
  struct { bool on = false; double x = 0, y = 0, hw = 0, hh = 0; } window;  // on the title page the arena is seen through a small window: its middle, seen from the middle of the screen, and half its size, in pixels
  void fit();                                                            // baseZoom from the size of the window
  void apply(Canvas& c) const;                                           // from now on, draw in units of the arena
  double nearX(double px) const { return world::wrap ? x + world::dx(px - x) : px; } // with joined edges: the image of a point that is nearest to the camera
  double nearY(double py) const { return world::wrap ? y + world::dy(py - y) : py; }
  Vec toScene(double wx, double wy) const;                               // arena to pixels
  Vec toPoint(double wx, double wy) const { Vec p = toScene(wx, wy); return {p.x / screen.rs, p.y / screen.rs}; }
  Vec fromPoint(double px, double py) const;                             // the way back, for the mouse
  Vec turned(double dx, double dy) const;                                // a direction on the screen as a direction in the arena
  View rect(double pad = 0) const;
  void shake(double amount);
};
extern Camera cam;
