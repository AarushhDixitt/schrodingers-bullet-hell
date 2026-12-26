#include "space/grid.h"
#include "draw/post.h"


namespace grid {
bool on = true; vector<Well> wells;
// x, y: where each point is, as a distance from its place at rest. That keeps the numbers small and the springs simple.
// One extra row of points around the grid never moves, so that no loop has to ask whether it is at the edge.
namespace { constexpr int N = COLS * ROWS; float px[N], py[N], vx[N], vy[N], ax[N], ay[N]; Vec at[N]; float hot[N];
constexpr float PULL = 26, LINK = 520, DAMP = 4.2f;
// calls f(k, dx, dy, distance) for every inner point closer than r. rest: measured from where the point belongs instead of where it is
template <class Fn> void near(double cx, double cy, double r, bool rest, Fn f) {
  if (!on) return;
  double rx = r, ry = r; if (world::wrap) { rx = least(r, W / 2 - 1); ry = least(r, H / 2 - 1); } // never visit a point twice
  int j0 = int(std::floor((cy - ry) / SPACE)), j1 = int(std::ceil((cy + ry) / SPACE)), i0 = int(std::floor((cx - rx) / SPACE)), i1 = int(std::ceil((cx + rx) / SPACE));
  if (!world::wrap) { j0 = std::max(j0, 1); i0 = std::max(i0, 1); j1 = std::min(j1, ROWS - 2); i1 = std::min(i1, COLS - 2); }
  for (int jj = j0; jj <= j1; jj++) for (int ii = i0; ii <= i1; ii++) {
    int i = ii, j = jj; if (world::wrap) { i = ((ii % (COLS - 1)) + COLS - 1) % (COLS - 1); j = ((jj % (ROWS - 1)) + ROWS - 1) % (ROWS - 1); if (i < 1 || j < 1) continue; }
    int k = j * COLS + i; double dx = world::dx(i * SPACE + (rest ? 0 : px[k]) - cx), dy = world::dy(j * SPACE + (rest ? 0 : py[k]) - cy), d2 = dx * dx + dy * dy; if (d2 < r * r && d2 > 1e-3) f(k, dx, dy, std::sqrt(d2));
  }
} }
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

void draw(GpuCanvas& c, const View& v, Rgb line, Rgb hotInk, double pixel, double calm) {
  int i0 = std::max(0, int(std::floor(v.x0 / SPACE)) - 1), i1 = std::min(COLS - 1, int(std::ceil(v.x1 / SPACE)) + 1), j0 = std::max(0, int(std::floor(v.y0 / SPACE)) - 1), j1 = std::min(ROWS - 1, int(std::ceil(v.y1 / SPACE)) + 1);
  if (i0 >= i1 || j0 >= j1) return;
  // 1. where every point is drawn: moved by the springs, then drawn in by every well. A well moves a point by
  //    A L² d / (d² + L²): nothing in its middle, nothing far away, most at the distance L
  for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
    int k = j * COLS + i; double sx = i * SPACE + px[k], sy = j * SPACE + py[k], x = sx, y = sy, q = 0;
    double edge = 1; if (!world::wrap && !wells.empty()) { double e = std::min({i, COLS - 1 - i, j, ROWS - 1 - j}) / 5.0; edge = e >= 1 ? 1 : e * e * (3 - 2 * e); } // the arena's own edge stays put
    for (auto& w : wells) {
      double dx = world::dx(sx - w.x), dy = world::dy(sy - w.y), d2 = dx * dx + dy * dy, L2 = w.reach * w.reach; if (d2 > 36 * L2) continue;
      double t = 1 - d2 / (36 * L2), f = w.depth * edge * L2 / (d2 + L2) * t * t; x -= dx * f; y -= dy * f; q = most(q, f * f * d2); // eased to nothing at 6 L, so that the end of a well never shows
    }
    at[k] = {x, y}; hot[k] = float(sq(px[k]) + sq(py[k]) + q * 0.07);
  }
  // 2. the lines, as smooth curves through their points; every fifth one stronger
  static vector<Vec> pts;
  auto curve = [&](int k0, int step, int n, double width, u32 color) {
    pts.clear(); pts.push_back(at[k0]);
    for (int m = 1; m < n; m++) { Vec a = at[k0 + (m - 1) * step], b = at[k0 + m * step], d = at[k0 + (m + 1) * step], from = m == 1 ? a : (a + b) * 0.5, to = (b + d) * 0.5; double bend = std::fabs(a.x + d.x - 2 * b.x) + std::fabs(a.y + d.y - 2 * b.y); if (bend > 1.5) pts.push_back(from * 0.25 + b * 0.5 + to * 0.25); pts.push_back(to); }
    pts.push_back(at[k0 + n * step]); c.wire(pts.data(), int(pts.size()), width, color);
  };
  double lw = 1.15 * pixel; u32 thin = premul(line, 0.5 * calm), thick = premul(line, 0.85 * calm);
  for (bool major : {false, true}) {
    for (int j = j0; j <= j1; j++) if ((j % 5 == 0) == major) curve(j * COLS + i0, 1, i1 - i0, major ? lw * 1.6 : lw, major ? thick : thin);
    for (int i = i0; i <= i1; i++) if ((i % 5 == 0) == major) curve(j0 * COLS + i, COLS, j1 - j0, major ? lw * 1.6 : lw, major ? thick : thin);
  }
  // 3. where the lines are disturbed they glow, softly at first
  static const vector<float> level = [] { vector<float> v(301); for (int e = 0; e <= 300; e++) v[size_t(e)] = float(std::pow(clamp(std::log((e + 0.5) / 7) / std::log(300 / 7.0), 0, 1), 1.4)); return v; }(); // how bright, for a disturbance of 0 to 300
  for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) for (int s = 0; s < 2; s++) {
    if (s ? j >= j1 : i >= i1) continue;
    int k = j * COLS + i, k2 = s ? k + COLS : k + 1; double e = (hot[k] + hot[k2]) / 2; if (e < 9) continue; double b = level[size_t(least(e, 300))]; Vec q[2] = {at[k], at[k2]}; c.wire(q, 2, lw * (1.2 + 1.1 * b), addLight(hotInk, 0.85 * b));
  }
}
}
