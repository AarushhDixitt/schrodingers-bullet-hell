// Paths and matrices: the shapes that both painters (soft.h and gpu.h) fill and draw lines along.
//
// A path here is already flattened: curves have been cut into short straight pieces, small enough that nobody can see
// it, and every point has already been moved to where it goes on the target (Mat). So the painters only know straight lines.
#pragma once
#include "core/base.h"

// Where a drawing goes: moved, turned, scaled. Same six numbers as a browser's canvas.
struct Mat {
  double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
  Vec operator()(double x, double y) const { return {a * x + c * y + e, b * x + d * y + f}; }
  Vec operator()(Vec p) const { return (*this)(p.x, p.y); }
  Vec turn(Vec p) const { return {a * p.x + c * p.y, b * p.x + d * p.y}; } // a direction: without the move
  double det() const { return a * d - b * c; }
  double scale() const { return std::sqrt(std::fabs(det())); }             // how many pixels one unit becomes
  bool upright() const { return std::fabs(b) < 1e-9 && std::fabs(c) < 1e-9; }
  bool even() const { return std::fabs(a - d) < 1e-6 * std::fabs(a) + 1e-9 && std::fabs(b + c) < 1e-6 * std::fabs(a) + 1e-9; } // same scale both ways
  Mat inverse() const { double k = det(); k = k ? 1 / k : 0; return {d * k, -b * k, -c * k, a * k, (c * f - d * e) * k, (b * e - a * f) * k}; }
  Mat& translate(double x, double y) { e += a * x + c * y; f += b * x + d * y; return *this; }
  Mat& rotate(double t) { double s = std::sin(t), k = std::cos(t); *this = {a * k + c * s, b * k + d * s, c * k - a * s, d * k - b * s, e, f}; return *this; }
  Mat& scale(double x, double y) { a *= x; b *= x; c *= y; d *= y; return *this; }
};
inline Mat operator*(const Mat& m, const Mat& n) { // first n, then m
  return {m.a * n.a + m.c * n.b, m.b * n.a + m.d * n.b, m.a * n.c + m.c * n.d, m.b * n.c + m.d * n.d, m.a * n.e + m.c * n.f + m.e, m.b * n.e + m.d * n.f + m.f};
}

class Path {
 public:
  struct Part { u32 from, count; bool closed; }; // one line without lifting the pen
  vector<Vec> pts;
  vector<Part> parts;
  double tol = 0.15;  // how far a flattened curve may be from the real one, in pixels

  void clear() { pts.clear(); parts.clear(); open = false; }
  bool empty() const { return parts.empty(); }
  bool hasPoint() const { return !pts.empty(); }
  void move(Vec p);
  void line(Vec p);
  void quad(Vec c, Vec p);
  void cubic(Vec c1, Vec c2, Vec p);
  void close();
  // part of an ellipse, moved by m. Joined to what came before by a straight line, like on a canvas
  void arc(const Mat& m, double cx, double cy, double rx, double ry, double turn, double from, double to, bool backwards = false);
  void rect(const Mat& m, double x, double y, double w, double h);
  void append(const Path& p, const Mat& m);
  void box(double& x0, double& y0, double& x1, double& y1) const;
  bool convex() const;  // one part, and it only ever turns one way
  bool plainBox(double& x0, double& y0, double& x1, double& y1) const; // an upright rectangle, nothing else
 private:
  bool open = false;    // is the pen on the paper
  Vec first{};          // where the current part began
  void put(Vec p) { pts.push_back(p); parts.back().count++; }
};

// The shape of a line that is w wide. Each "rib" is a cross-section: left edge and right edge, one after the other.
enum class Cap : u8 { Butt, Round, Square };
enum class Join : u8 { Miter, Round, Bevel };
struct Dash { double len[6]{}; int n = 0; double shift = 0; };
struct Rib { Vec l, r; Vec nl, nr; };           // both edges and which way is "out" at each of them (one pixel long)
struct RibRun { u32 from, count; bool closed; }; // ribs that belong together
struct Ribs { vector<Rib> ribs; vector<RibRun> runs; void clear() { ribs.clear(); runs.clear(); } };
// width in the units of m, dashes too. The path itself is in pixels already.
void outlineOf(const Path& p, const Mat& m, double width, Cap cap, Join join, double miterLimit, const Dash& dash, Ribs& out);
