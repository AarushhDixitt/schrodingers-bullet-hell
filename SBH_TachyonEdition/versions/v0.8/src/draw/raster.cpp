#include "draw/raster.h"

void Coverage::begin(int ax, int ay, int bx, int by) {
  x0 = ax; y0 = ay; w = std::max(0, bx - ax); h = std::max(0, by - ay);
  change.assign(size_t(w + 2) * h, 0.f); out.resize(w + 2);
}
void Coverage::edge(Vec a, Vec b) {
  a.x -= x0; b.x -= x0; a.y -= y0; b.y -= y0;
  if (a.y == b.y || w <= 0) return;
  double way = 1; if (a.y > b.y) { std::swap(a, b); way = -1; }
  if (b.y <= 0 || a.y >= h) return;
  double slope = (b.x - a.x) / (b.y - a.y);
  if (a.y < 0) { a.x -= a.y * slope; a.y = 0; }
  int last = std::min(h - 1, int(std::ceil(b.y)) - 1); double x = a.x;
  for (int y = int(a.y); y <= last; y++) {
    float* r = change.data() + size_t(w + 2) * y;
    double top = most(a.y, y), bot = least(b.y, y + 1), dy = bot - top, xn = x + slope * dy, d = dy * way;
    double xl = clamp(least(x, xn), 0, w), xr = clamp(most(x, xn), 0, w); x = xn;
    int i0 = int(xl), i1 = int(std::ceil(xr));
    if (i1 <= i0 + 1) { double mid = (xl + xr) / 2 - i0; r[i0] += float(d * (1 - mid)); r[i0 + 1] += float(d * mid); continue; }
    // the edge crosses several pixels in this row: a triangle in the first, slices in the middle, a triangle in the last
    double s = 1 / (xr - xl), f0 = xl - i0, a0 = s * (1 - f0) * (1 - f0) / 2, f1 = xr - i1 + 1, am = s * f1 * f1 / 2;
    r[i0] += float(d * a0);
    if (i1 == i0 + 2) r[i0 + 1] += float(d * (1 - a0 - am));
    else {
      double a1 = s * (1.5 - f0); r[i0 + 1] += float(d * (a1 - a0));
      for (int i = i0 + 2; i < i1 - 1; i++) r[i] += float(d * s);
      double a2 = a1 + (i1 - i0 - 3) * s; r[i1 - 1] += float(d * (1 - a2 - am));
    }
    r[i1] += float(d * am);
  }
}
void Coverage::quad(Vec a, Vec b, Vec c, Vec d) {
  double area = (a.x - c.x) * (b.y - d.y) - (b.x - d.x) * (a.y - c.y);
  if (area < 0) std::swap(b, d);
  edge(a, b); edge(b, c); edge(c, d); edge(d, a);
}
void Coverage::line(const Ribs& r) {
  for (auto& run : r.runs) {
    const Rib* q = r.ribs.data() + run.from; u32 n = run.count;
    for (u32 i = 0; i + 1 < n; i++) quad(q[i].l, q[i + 1].l, q[i + 1].r, q[i].r);
    if (run.closed && n > 2) quad(q[n - 1].l, q[0].l, q[0].r, q[n - 1].r);
  }
}
const float* Coverage::row(int y, bool evenOdd) {
  const float* r = change.data() + size_t(w + 2) * (y - y0); float sum = 0;
  for (int i = 0; i < w; i++) {
    sum += r[i]; float v = std::fabs(sum);
    if (evenOdd) { v = std::fmod(v, 2.f); if (v > 1) v = 2 - v; } else if (v > 1) v = 1;
    out[i] = v < 1e-4f ? 0 : v;
  }
  return out.data();
}
