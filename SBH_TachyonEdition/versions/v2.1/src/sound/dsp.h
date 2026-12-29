// The building blocks of every sound: a number that moves by a plan (Curve), a filter, and the basic waves.
// They follow the Web Audio standard, so that a sound made here is the same sound as in the web version.
#pragma once
#include "core/base.h"

constexpr int RATE = 48000;                              // sound pictures per second
constexpr int BLOCK = 256;                               // so many are made at once: 5 thousandths of a second
constexpr int STEP_N = 16;                               // moving numbers (loudness, pitch, filter) are worked out this often, and joined by lines

// A number over time: "be 0.3 at second 2, slide to 0.1 until second 3, then fade toward 0".
struct Curve {
  enum How : u8 { Set, Line, Slide, Toward };            // Line: straight, Slide: by equal factors (for pitch and loudness), Toward: quickly at first, then slower
  struct Point { double t, v; float tau; How how; };
  Point p[6]; u8 n = 0, next = 0; bool fading = false; double t0 = -1e18, v0 = 0, goal = 0, tau = 1;
  Curve(double v = 0) : v0(v) {}
  Curve& set(double t, double v) { return add({t, v, 0, Set}); }
  Curve& line(double t, double v) { return add({t, v, 0, Line}); }
  Curve& slide(double t, double v) { return add({t, v, 0, Slide}); }
  Curve& toward(double t, double v, double tau) { return add({t, v, float(tau), Toward}); }
  double at(double t) {                                  // asked with growing t only
    while (next < n) {
      const Point& q = p[next]; bool ramp = q.how == Line || q.how == Slide;
      if (t < q.t) { if (!ramp || t <= t0) break; double k = (t - t0) / (q.t - t0); return q.how == Line ? v0 + (q.v - v0) * k : v0 * std::pow(q.v / v0, k); }
      double now = value(q.t); fading = false; v0 = q.how == Toward ? now : q.v; t0 = q.t; if (q.how == Toward) { fading = true; goal = q.v; tau = q.tau; } next++;
    }
    return value(t);
  }
  double value(double t) const { return fading ? goal + (v0 - goal) * std::exp(-most(0, t - t0) / tau) : v0; }
  void hold(double t) { double v = at(t); n = next = 0; fading = false; v0 = v; t0 = t; } // forget the plan and stay where it is
  void glide(double t, double v, double tau) { hold(t); toward(t, v, tau); }
  void later(double dt) { for (int i = 0; i < n; i++) p[i].t += dt; }
  bool still() const { return next >= n && (!fading || std::abs(v0 - goal) < 1e-9); }
 private:
  Curve& add(Point q) { if (n < 6) p[n++] = q; return *this; }
};

// A filter with two poles: lets low (or high, or middle) tones through.
struct Filter {
  enum Kind : u8 { None, Low, High, Band, Bell } kind = None; float q = 1, boost = 0; double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; struct State { double x1 = 0, x2 = 0, y1 = 0, y2 = 0; } s[2];
  void tune(double hz) {
    double w = TAU * clamp(hz, 1, RATE / 2.0 - 1) / RATE, c = std::cos(w), sn = std::sin(w), al = kind == Low || kind == High ? sn / 2 * std::pow(10, -q / 20) : sn / (2 * q), a0 = 1 + al;
    switch (kind) {
      case Low: b0 = b2 = (1 - c) / 2; b1 = 1 - c; break;   case High: b0 = b2 = (1 + c) / 2; b1 = -(1 + c); break;   case Band: b0 = al; b1 = 0; b2 = -al; break;
      case Bell: { double A = std::pow(10, boost / 40); b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c / a0; a2 = (1 - al / A) / a0; b0 /= a0; b1 /= a0; b2 /= a0; return; }
      default: return;
    }
    a1 = -2 * c / a0; a2 = (1 - al) / a0; b0 /= a0; b1 /= a0; b2 /= a0;
  }
  void run(float* v, int n, int side = 0) {
    State z = s[side]; for (int i = 0; i < n; i++) { double x = v[i], y = b0 * x + b1 * z.x1 + b2 * z.x2 - a1 * z.y1 - a2 * z.y2; z.x2 = z.x1; z.x1 = x; z.y2 = z.y1; z.y1 = y; v[i] = float(y); } s[side] = z;
  }
};

// Sine, triangle, square and saw, without the overtones that a speaker couldn't play (they would come back as wrong notes).
namespace tones {
constexpr int SIZE = 2048;
enum Wave : u8 { Sine, Triangle, Square, Saw };
void make();                                             // once, at the start
const float* table(Wave w, double hz);                   // one turn of the wave, for a tone this high. SIZE + 1 values
}

struct Block {                                           // a bit of sound for two ears
  alignas(32) float l[BLOCK], r[BLOCK];
  void clear() { std::memset(l, 0, sizeof l); std::memset(r, 0, sizeof r); }
  void add(const Block& o, double from, double to) { float g = float(from), d = float((to - from) / BLOCK); for (int i = 0; i < BLOCK; i++, g += d) { l[i] += o.l[i] * g; r[i] += o.r[i] * g; } }
  void add(const Block& o, double k = 1) { add(o, k, k); }
};
