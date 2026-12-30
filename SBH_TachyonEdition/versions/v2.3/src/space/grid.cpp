#include "space/grid.h"
#include "draw/post.h"
#include "space/gravity.h"

namespace grid {
bool on = true; vector<Well> wells;
// x, y: where each point is, as a distance from its place at rest. That keeps the numbers small and the springs simple.
// The outermost points never move, so that no loop has to ask whether it is at the edge.
namespace { constexpr int N = COLS * ROWS; float px[N], py[N], vx[N], vy[N], ax[N], ay[N];
constexpr float PULL = 26, LINK = 520, DAMP = 4.2f;
// calls f(k, dx, dy, distance) for every inner point closer than r. rest: measured from where the point belongs instead of where it is
template <class Fn> void near(double cx, double cy, double r, bool rest, Fn f) {
  if (!on) return;
  auto visit = [&](double x, double y) {
    int j0 = std::max(1, int(std::floor((y - r) / SPACE)) + MORE), j1 = std::min(ROWS - 2, int(std::ceil((y + r) / SPACE)) + MORE), i0 = std::max(1, int(std::floor((x - r) / SPACE)) + MORE), i1 = std::min(COLS - 2, int(std::ceil((x + r) / SPACE)) + MORE);
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { int k = j * COLS + i; double dx = (i - MORE) * SPACE + (rest ? 0 : px[k]) - x, dy = (j - MORE) * SPACE + (rest ? 0 : py[k]) - y, d2 = dx * dx + dy * dy; if (d2 < r * r && d2 > 1e-3) f(k, dx, dy, std::sqrt(d2)); }
  };
  if (!world::wrap) visit(cx, cy); else for (double ox : {-W, 0.0, W}) for (double oy : {-H, 0.0, H}) visit(cx + ox, cy + oy); // with tunnelling it happens in every copy of the arena
}
}
void reset() { for (auto* a : {px, py, vx, vy, ax, ay}) std::fill(a, a + N, 0.f); }

void update(double dt) {
  int steps = dt > 1.0 / 50 ? 2 : 1; float h = float(least(dt, 1.0 / 20) / steps), keep = std::exp(-DAMP * h);
  for (int s = 0; s < steps; s++) {
    // every point is pulled back to its place, and along with its four neighbours
    for (int j = 1; j < ROWS - 1; j++) { const float *x = px + j * COLS, *y = py + j * COLS; float *a = ax + j * COLS, *b = ay + j * COLS;
      for (int i = 1; i < COLS - 1; i++) { a[i] = LINK * (x[i - 1] + x[i + 1] + x[i - COLS] + x[i + COLS] - 4 * x[i]) - PULL * x[i]; b[i] = LINK * (y[i - 1] + y[i + 1] + y[i - COLS] + y[i + COLS] - 4 * y[i]) - PULL * y[i]; } }
    for (int k = 0; k < N; k++) { vx[k] = (vx[k] + ax[k] * h) * keep; vy[k] = (vy[k] + ay[k] * h) * keep; px[k] += vx[k] * h; py[k] += vy[k] * h; }
    for (int k = 0; k < N; k++) if (float m = px[k] * px[k] + py[k] * py[k]; m > 3600) { float q = 60 / std::sqrt(m); px[k] *= q; py[k] *= q; vx[k] *= 0.5f; vy[k] *= 0.5f; } // never further than 60 from home
  }
}
void impulse(double x, double y, double force, double r) { near(x, y, r, false, [&](int k, double dx, double dy, double d) { double f = force * sq(1 - d / r) / d; vx[k] += float(dx * f); vy[k] += float(dy * f); }); }
void attract(double x, double y, double strength, double r, double dt) { near(x, y, r, true, [&](int k, double dx, double dy, double d) { double f = strength * (1 - d / r) / (1 + d * 0.02) * dt / (d + 1); vx[k] -= float(dx * f); vy[k] -= float(dy * f); }); }
void wake(double x, double y, double wx, double wy, double r) { near(x, y, r, false, [&](int k, double, double, double d) { double f = 1 - d / r; vx[k] += float(wx * f); vy[k] += float(wy * f); }); }

// How space is curved around a heavy ball that doesn't turn, as Schwarzschild worked it out in 1916 from Einstein's equations. A
// slice through it has the shape of a funnel, Flamm's paraboloid: at a distance r it is z = 2 sqrt(rs (r - rs)) high outside the
// ball. Inside, for a ball that is equally dense everywhere, it is a piece of a sphere. We look at that sheet from straight above,
// from the height EYE, so what lies deeper looks smaller and is drawn closer to the middle.
// Two things aren't exact: the dents of several masses are added up, and each one ends at its rim, while real ones never do.
namespace {
constexpr double EYE = 320; constexpr int FINE = 5, LONG = 400; // LONG: never more squares than that in a row. FINE: a line near something heavy is drawn in this many pieces per square
struct Dent {
  double x, y, rs, body, rim, k, wobX, wobY, glow, top, deepest = 0, cap = 0;
  explicit Dent(const Well& w) : x(w.x), y(w.y), rs(w.rs), body(most(w.body, w.rs)), rim(w.rim), k(w.k), wobX(w.wobX), wobY(w.wobY), glow(w.glow) { top = flamm(rim); if (body > rs) { cap = std::sqrt(body * body * body / rs); deepest = std::sqrt(1 - rs / body); } }
  double flamm(double r) const { return 2 * std::sqrt(rs * most(0, r - rs)); }
  double depth(double r) const {
    double z = r >= body ? top - flamm(r) : top - flamm(body) + cap * (std::sqrt(most(0, 1 - rs * r * r / (body * body * body))) - deepest);
    return z <= 0 ? 0 : z * z / (z + 2 * rs); // rounds the rim off, so that no line has a corner there
  }
};
vector<Dent> dents;
Vec bend(Vec p, double& moved) { // where a point of the sheet is seen, and how far that is from where it lies (squared), as far as that glows
  Vec to = p;
  for (auto& w : dents) {
    double dx = world::dx(p.x - w.x), dy = world::dy(p.y - w.y), d2 = dx * dx + dy * dy; if (d2 >= w.rim * w.rim) continue;
    double r = std::sqrt(d2); if ((w.wobX || w.wobY) && d2 > 1) r /= 1 + (w.wobX * (dx * dx - dy * dy) + w.wobY * 2 * dx * dy) / d2 * least(1, 9 * w.rs * w.rs / d2); /* far away a hole is round, however its shape swings */ double z = w.depth(r) * w.k, f = z / (EYE + z); to.x -= dx * f; to.y -= dy * f; moved = most(moved, f * f * d2 * w.glow);
  }
  return to;
}
bool close(Vec p) { for (auto& w : dents) if (sq(world::dx(p.x - w.x)) + sq(world::dy(p.y - w.y)) < sq(w.rim + SPACE)) return true; return false; }
// how bright a disturbed line glows, for a disturbance of 0 to 300
double shine(double e) { static const vector<float> level = [] { vector<float> v(302); for (int i = 0; i < 302; i++) v[size_t(i)] = float(std::pow(clamp(std::log(most(i, 1) / 7.0) / std::log(300 / 7.0), 0, 1), 1.4)); return v; }(); e = least(e, 300); size_t i = size_t(e); return level[i] + (level[i + 1] - level[i]) * (e - double(i)); }
}
// Heavy things pull lines into view from outside it. So each side of the part that is drawn moves out until even the strongest
// pull, level with the heavy thing, no longer brings its line inside
static View reach(const View& v) {
  View o = v; double unused = 0; struct { double &side, edge; int way; bool x; } sides[] = {{o.x0, v.x0, -1, true}, {o.x1, v.x1, 1, true}, {o.y0, v.y0, -1, false}, {o.y1, v.y1, 1, false}};
  for (auto& s : sides) {
    for (auto& w : dents) for (int i = 0; i < 40; i++) { double seen = s.x ? bend({s.side, w.y}, unused).x : bend({w.x, s.side}, unused).y; if ((seen - s.edge) * s.way >= 0) break; s.side += s.way * SPACE; }
    if (s.side != s.edge) s.side += s.way * SPACE; // two together pull a little more in between
  }
  return o;
}
// Crests are light, valleys dark. One light falls in from the top left (light), a weaker one from the other side (shade), so that the slopes can be told apart
void swell(GpuCanvas& c, const View& v, Rgb light, Rgb shade, double calm) {
  if (!on || !gravity::waving()) return; constexpr double CELL = 28; int across = int((v.x1 - v.x0) / CELL) + 2, down = int((v.y1 - v.y0) / CELL) + 2; double x0 = std::floor(v.x0 / CELL) * CELL, y0 = std::floor(v.y0 / CELL) * CELL; // the same places every time, or it would flicker as the camera moves
  static vector<float> h; static vector<u32> ink; static vector<Vec> at; int row = across + 2; h.resize(size_t(row * (down + 2))); ink.resize(h.size()); at.resize(h.size()); double top = 0;
  for (int j = 0, k = 0; j < down + 2; j++) for (int i = 0; i < row; i++, k++) { double z = gravity::height(x0 + (i - 1) * CELL, y0 + (j - 1) * CELL); h[size_t(k)] = float(z); top = most(top, std::fabs(z)); }
  if (top < 0.02) return;
  for (int j = 1; j <= down; j++) for (int i = 1; i <= across; i++) { size_t k = size_t(j * row + i); double z = h[k], slope = clamp((h[k + 1] - h[k - 1] + h[k + size_t(row)] - h[k - size_t(row)]) * 1.6, -1, 1), b = z + 0.25 * slope; at[k] = c.m(Vec{x0 + (i - 1) * CELL, y0 + (j - 1) * CELL}); ink[k] = b > 0 ? addLight(mix(shade, light, 0.5 + 0.5 * slope), 0.34 * std::pow(least(b, 1), 1.7) * calm) : premul(Rgb{0, 0, 0}, 0.7 * least(1, -b) * calm); }
  for (int j = 1; j < down; j++) for (int i = 1; i < across; i++) { size_t k = size_t(j * row + i), d = k + size_t(row); if (ink[k] | ink[k + 1] | ink[d] | ink[d + 1]) c.quad(at[k], at[k + 1], at[d + 1], at[d], ink[k], ink[k + 1], ink[d + 1], ink[d]); }
}
void draw(GpuCanvas& c, const View& v, Rgb line, Rgb hotInk, double pixel, double calm) {
  dents.clear(); for (auto w : wells) { if (world::wrap) w.rim = least(w.rim, H / 2); dents.emplace_back(w); } // or it would reach its own copy
  const View all = reach(v); int i0 = int(std::floor(all.x0 / SPACE)) - 1, i1 = std::min(i0 + LONG, int(std::ceil(all.x1 / SPACE)) + 1), j0 = int(std::floor(all.y0 / SPACE)) - 1, j1 = std::min(j0 + LONG, int(std::ceil(all.y1 / SPACE)) + 1); // counted from the arena's corner
  const bool waves = gravity::waving(); static vector<Vec> at; static vector<float> hot; static vector<char> isClose; // 1. where the springs have moved every point, and whether something heavy is near
  const int cols = i1 - i0 + 1; size_t n = size_t(cols) * size_t(j1 - j0 + 1); at.resize(n); hot.resize(n); isClose.resize(n); auto within = [](int a, int size) { return ((a % size) + size) % size; };
  for (int j = j0, k = 0; j <= j1; j++) for (int i = i0; i <= i1; i++, k++) {
    int a = (world::wrap ? within(i, ACROSS) : i) + MORE, b = (world::wrap ? within(j, DOWN) : j) + MORE; Vec p{i * SPACE, j * SPACE}; float e = 0; // with tunnelling: the same point of the next copy of the arena
    if (a >= 0 && b >= 0 && a < COLS && b < ROWS) { int q = b * COLS + a; p.x += px[q]; p.y += py[q]; e = px[q] * px[q] + py[q] * py[q]; }
    if (waves) { Vec o = gravity::ripple(p.x, p.y); p.x += o.x; p.y += o.y; e += float(o.x * o.x + o.y * o.y + 45 * sq(most(0, gravity::height(p.x, p.y)))); } // the same wave that moves everything else
    at[size_t(k)] = p; hot[size_t(k)] = e; isClose[size_t(k)] = !dents.empty() && close(p);
  }
  static vector<Vec> pts, smooth; static vector<double> heat; struct Glow { Vec a, b; double e; }; static vector<Glow> glows; glows.clear(); auto seen = [&](Vec p) { return p.x > v.x0 && p.x < v.x1 && p.y > v.y0 && p.y < v.y1; };
  auto trace = [&](int start, int stride, int n, double width, u32 color) {
    pts.clear(); heat.clear(); size_t k0 = size_t(start), step = size_t(stride);
    auto put = [&](Vec p, double e) { double q = 0; pts.push_back(bend(p, q)); heat.push_back(e + q * 0.07); };
    // 2. points along the bent sheet. In between two of the grid's own points the springs' ripple goes on smoothly (Catmull-Rom)
    for (int m = 0; m <= n; m++) {
      size_t k = k0 + size_t(m) * step; if (isClose[k]) put(at[k], hot[k]); else { pts.push_back(at[k]); heat.push_back(hot[k]); }
      if (m == n || !(isClose[k] || isClose[k + step])) continue;
      Vec b = at[k], d = at[k + step], a = m ? at[k - step] : b * 2 - d, e = m < n - 1 ? at[k + 2 * step] : d * 2 - b;
      for (int i = 1; i < FINE; i++) { double t = double(i) / FINE, t2 = t * t, t3 = t2 * t; put(a * ((-t3 + 2 * t2 - t) / 2) + b * ((3 * t3 - 5 * t2 + 2) / 2) + d * ((-3 * t3 + 4 * t2 + t) / 2) + e * ((t3 - t2) / 2), hot[k] + (hot[k + step] - hot[k]) * t); }
    }
    for (size_t m = 0; m + 1 < pts.size(); m++) if (double e = (heat[m] + heat[m + 1]) / 2; e >= 8 && (seen(pts[m]) || seen(pts[m + 1]))) glows.push_back({pts[m], pts[m + 1], e});
    // 3. a smooth curve through them
    size_t last = pts.size() - 1; smooth.clear(); smooth.push_back(pts[0]);
    for (size_t m = 1; m < last; m++) { Vec a = pts[m - 1], b = pts[m], d = pts[m + 1], from = m == 1 ? a : (a + b) * 0.5, to = (b + d) * 0.5; double turn = std::fabs(a.x + d.x - 2 * b.x) + std::fabs(a.y + d.y - 2 * b.y); if (turn > 1.5) smooth.push_back(from * 0.25 + b * 0.5 + to * 0.25); smooth.push_back(to); }
    smooth.push_back(pts[last]); c.wire(smooth.data(), int(smooth.size()), width, color);
  };
  double lw = 1.15 * pixel; u32 thin = premul(line, 0.45 * calm), thick = premul(line, 0.765 * calm);
  auto fifth = [&](int a, int size) { return (world::wrap ? within(a, size) : a) % 5 == 0; };
  for (bool major : {false, true}) { // every fifth line is stronger
    for (int j = j0; j <= j1; j++) if (fifth(j, DOWN) == major) trace((j - j0) * cols, 1, i1 - i0, major ? lw * 1.6 : lw, major ? thick : thin);
    for (int i = i0; i <= i1; i++) if (fifth(i, ACROSS) == major) trace(i - i0, cols, j1 - j0, major ? lw * 1.6 : lw, major ? thick : thin);
  }
  for (auto& g : glows) { double b = shine(g.e); Vec q[2] = {g.a, g.b}; c.wire(q, 2, lw * (1.2 + 1.1 * b), addLight(hotInk, 0.85 * b)); } // 4. where the lines are disturbed they glow, softly at first
}
}
