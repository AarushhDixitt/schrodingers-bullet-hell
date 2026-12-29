// The neon cat behind the launcher's pages: three pictures and one shader (data/cat.glsl)
#pragma once
#include "platform/gl.h"

class NeonCat {
 public:
  void start();
  void draw(double t, int w, int h, double scale);   // the whole window, w x h pixels. scale: pixels per point
 private:
  gl::Program prog; GLuint empty = 0, tex[3] = {}; double measured = -9, nextMeasure = 1.4, blinked = -9, nextBlink = 2.6; int which = 0;
};
