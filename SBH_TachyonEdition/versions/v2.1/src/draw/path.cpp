#include "draw/path.h"

void Path::move(Vec p) { first = p; open = true; parts.push_back({u32(pts.size()), 0, false}); put(p); }
void Path::line(Vec p) {
  if (!open) { if (parts.empty()) { move(p); return; } move(first); } // after a close, the pen is back at the beginning
  put(p);
}
void Path::close() { if (open && parts.back().count > 0) parts.back().closed = true; open = false; }

void Path::quad(Vec c, Vec p) {
  if (!open) line(parts.empty() ? c : first);
  Vec a = pts.back(); double dd = len(a.x - 2 * c.x + p.x, a.y - 2 * c.y + p.y);
  int n = int(clamp(std::ceil(std::sqrt(dd / (4 * tol))), 1, 64));
  for (int i = 1; i <= n; i++) { double t = double(i) / n, u = 1 - t; put({u * u * a.x + 2 * u * t * c.x + t * t * p.x, u * u * a.y + 2 * u * t * c.y + t * t * p.y}); }
}
void Path::cubic(Vec c, Vec d, Vec p) {
  if (!open) line(parts.empty() ? c : first);
  Vec a = pts.back(); double dd = most(len(a.x - 2 * c.x + d.x, a.y - 2 * c.y + d.y), len(c.x - 2 * d.x + p.x, c.y - 2 * d.y + p.y));
  int n = int(clamp(std::ceil(std::sqrt(0.75 * dd / tol)), 1, 96));
  for (int i = 1; i <= n; i++) {
    double t = double(i) / n, u = 1 - t, k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t;
    put({k0 * a.x + k1 * c.x + k2 * d.x + k3 * p.x, k0 * a.y + k1 * c.y + k2 * d.y + k3 * p.y});
  }
}
void Path::arc(const Mat& m, double cx, double cy, double rx, double ry, double turn, double from, double to, bool back) {
  rx = std::fabs(rx); ry = std::fabs(ry);
  double sweep = to - from;
  if (back) { if (sweep > 0) sweep = std::fmod(sweep, TAU) - TAU; sweep = most(sweep, -TAU); }
  else      { if (sweep < 0) sweep = TAU - std::fmod(-sweep, TAU); sweep = least(sweep, TAU); }
  double big = most(rx, ry) * most(len(m.a, m.b), len(m.c, m.d));
  double step = big > tol ? 2 * std::acos(1 - tol / big) : PI / 2;
  int n = int(clamp(std::ceil(std::fabs(sweep) / step), 3, 720));
  double ct = std::cos(turn), st = std::sin(turn);
  // the next point is the last one turned a little: two multiplications instead of a sine and a cosine
  double ca = std::cos(from), sa = std::sin(from), cd = std::cos(sweep / n), sd = std::sin(sweep / n);
  for (int i = 0; i <= n; i++) {
    double x = ca * rx, y = sa * ry; line(m(cx + x * ct - y * st, cy + x * st + y * ct));
    double t = ca * cd - sa * sd; sa = sa * cd + ca * sd; ca = t;
  }
}
void Path::rect(const Mat& m, double x, double y, double w, double h) { move(m(x, y)); line(m(x + w, y)); line(m(x + w, y + h)); line(m(x, y + h)); close(); }
void Path::append(const Path& p, const Mat& m) {
  for (auto& q : p.parts) { parts.push_back({u32(pts.size()), q.count, q.closed}); for (u32 i = 0; i < q.count; i++) pts.push_back(m(p.pts[q.from + i])); }
  open = false; if (!p.pts.empty()) first = m(p.pts[p.parts.back().from]);
}
void Path::box(double& x0, double& y0, double& x1, double& y1) const {
  x0 = y0 = 1e18; x1 = y1 = -1e18;
  for (auto& p : pts) { x0 = least(x0, p.x); x1 = most(x1, p.x); y0 = least(y0, p.y); y1 = most(y1, p.y); }
}
bool Path::convex() const {
  if (parts.size() != 1 || pts.size() < 3) return false;
  int way = 0, n = int(pts.size()), flips = 0; double lastDx = 0;
  for (int i = 0; i < n; i++) {
    Vec a = pts[i], b = pts[(i + 1) % n], c = pts[(i + 2) % n];
    double cross = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x), dx = b.x - a.x;
    if (cross > 1e-7) { if (way < 0) return false; way = 1; } else if (cross < -1e-7) { if (way > 0) return false; way = -1; }
    if (std::fabs(dx) < 1e-7) continue; // straight up or down, give or take a rounding error: no direction
    if (dx * lastDx < 0) flips++;
    lastDx = dx;
  }
  return flips <= 3; // a star that goes round twice also only turns one way, but it changes direction more often
}
bool Path::plainBox(double& x0, double& y0, double& x1, double& y1) const {
  if (parts.size() != 1 || pts.size() < 4 || pts.size() > 5) return false;
  if (pts.size() == 5 && len(pts[4].x - pts[0].x, pts[4].y - pts[0].y) > 1e-6) return false;
  for (int i = 0; i < 4; i++) { Vec a = pts[i], b = pts[(i + 1) % 4]; bool flat = std::fabs(a.y - b.y) < 1e-6, tall = std::fabs(a.x - b.x) < 1e-6; if (flat == tall) return false; }
  box(x0, y0, x1, y1); return true;
}

// ---- lines with a width ----------------------------------------------------------------------------------------
namespace {
struct Pen {
  const Mat& m; Mat inv; double half; bool even; double px; Cap cap; Join join; double limit; Ribs& out;
  // From a direction along the line (in pixels), half the pen's width to its left. With a squashed matrix the pen is squashed too.
  Vec side(Vec dir) const {
    if (even) { double l = len(dir.x, dir.y), k = half * px / l; return {dir.y * k, -dir.x * k}; }
    Vec u = inv.turn(dir); double l = len(u.x, u.y), k = half / l, s = m.det() < 0 ? -1 : 1; return m.turn({u.y * k * s, -u.x * k * s});
  }
  static Vec unit(Vec v) { double l = len(v.x, v.y); return l > 1e-12 ? Vec{v.x / l, v.y / l} : Vec{}; }
  void rib(Vec l, Vec r, Vec nl, Vec nr) { out.ribs.push_back({l, r, nl, nr}); }

  // the pen turns from direction d0 to d1 at p
  void corner(Vec p, Vec d0, Vec d1) {
    Vec s0 = side(d0), s1 = side(d1), n0 = unit(s0), n1 = unit(s1);
    double cosA = n0.x * n1.x + n0.y * n1.y, cross = d0.x * d1.y - d0.y * d1.x;
    if (cosA > 0.9994) { // almost straight on: one rib is enough
      Vec n = unit(n0 + n1), s = (s0 + s1) * 0.5; rib(p + s, p - s, n, n * -1); return;
    }
    bool left = cross < 0 ? false : true;        // screen y points down: a positive cross turns right, so the left side is outside
    Vec o0 = left ? s0 : s0 * -1, o1 = left ? s1 : s1 * -1, on0 = left ? n0 : n0 * -1, on1 = left ? n1 : n1 * -1;
    // the inner side: both edges meet in one point, as long as the pieces are long enough for it
    double k = 1 / most(0.25, (1 + cosA) / 2); Vec in = (o0 + o1) * (-0.5 * k), nin = unit(on0 + on1) * -1;
    double reach = len(in.x, in.y), room = least(len(d0.x, d0.y), len(d1.x, d1.y)); bool fits = reach <= most(room, len(o0.x, o0.y));
    auto put = [&](Vec o, Vec no, Vec i, Vec ni) { if (left) rib(o, i, no, ni); else rib(i, o, ni, no); };
    // pieces too short for that: end the first piece straight, turn around p itself, and begin the next one straight
    Vec hub = fits ? p + in : p, nhub = fits ? nin : Vec{};
    if (!fits) put(p + o0, on0, p - o0, on0 * -1);
    double miter = 1 / std::sqrt(most(1e-6, (1 + cosA) / 2)); // how much further out the sharp corner is than the edge
    if (join == Join::Miter && miter <= limit) {
      if (!fits) put(p + o0, on0, hub, nhub);
      put(p + (o0 + o1) * (1 / (1 + cosA)), unit(on0 + on1) * least(miter, 2.0), hub, nhub);
      if (!fits) put(p + o1, on1, hub, nhub);
    } else if (join == Join::Round) {
      double r = most(len(o0.x, o0.y), len(o1.x, o1.y)), ang = std::acos(clamp(cosA, -1, 1)), step = r > 0.3 ? 2 * std::acos(1 - 0.2 / most(r, 0.21)) : PI;
      int n = int(clamp(std::ceil(ang / step), 1, 32)); double dir = left ? 1 : -1;
      for (int i = 0; i <= n; i++) {
        double t = double(i) / n, a = ang * t * dir, c = std::cos(a), s = std::sin(a);
        Vec no{on0.x * c - on0.y * s, on0.x * s + on0.y * c}; put(p + no * mix(len(o0.x, o0.y), len(o1.x, o1.y), t), no, hub, nhub);
      }
    } else { put(p + o0, on0, hub, nhub); put(p + o1, on1, hub, nhub); }
    if (!fits) put(p + o1, on1, p - o1, on1 * -1);
  }
  // an end of the line at p, where the line leaves in direction d (begin) or arrives in direction d
  void end(Vec p, Vec d, bool begin) {
    Vec s = side(d), n = unit(s), t = unit(d); double h = len(s.x, s.y);
    if (cap == Cap::Round && h > 0.6) {
      int k = int(clamp(std::ceil(PI / 2 / (2 * std::acos(1 - 0.2 / most(h, 0.25)))), 2, 16));
      // half a circle, cut into ribs from its tip to its full width (or the other way round)
      Vec along = even ? t * h : [&] { Vec u = inv.turn(d); double l = len(u.x, u.y); return m.turn({u.x / l * half, u.y / l * half}); }();
      for (int i = 0; i <= k; i++) {
        double a = PI / 2 * (begin ? double(i) / k : 1 - double(i) / k), c = std::sin(a), b = std::cos(a) * (begin ? -1 : 1);
        rib(p + s * c + along * b, p - s * c + along * b, unit(n * c + t * b), unit(n * -c + t * b));
      }
      return;
    }
    Vec out = cap == Cap::Butt ? Vec{} : even ? t * h : [&] { Vec u = inv.turn(d); double l = len(u.x, u.y); return m.turn({u.x / l * half, u.y / l * half}); }();
    if (begin) out = out * -1;
    // the last pixel fades along the line as well as beside it. The painters see that from "out" pointing outward past the end
    double b = begin ? -1 : 1;
    if (begin) { rib(p + out + s, p + out - s, n + t * b, n * -1 + t * b); }
    else rib(p + out + s, p + out - s, n + t * b, n * -1 + t * b);
  }
  void run(const Vec* v, int n, bool closed) {
    if (n < 2) return;
    u32 from = u32(out.ribs.size());
    if (closed && n > 2) {
      for (int i = 0; i < n; i++) corner(v[i], v[i] - v[(i + n - 1) % n], v[(i + 1) % n] - v[i]);
    } else {
      closed = false; end(v[0], v[1] - v[0], true);
      for (int i = 1; i < n - 1; i++) corner(v[i], v[i] - v[i - 1], v[i + 1] - v[i]);
      end(v[n - 1], v[n - 1] - v[n - 2], false);
    }
    out.runs.push_back({from, u32(out.ribs.size()) - from, closed});
  }
};
}

void outlineOf(const Path& p, const Mat& m, double width, Cap cap, Join join, double miterLimit, const Dash& dash, Ribs& out) {
  static thread_local vector<Vec> v, piece;
  Pen pen{m, m.inverse(), width / 2, m.even(), m.scale(), cap, join, miterLimit, out};
  if (width <= 0 || m.scale() < 1e-9) return;
  for (auto& part : p.parts) {
    v.clear();
    for (u32 i = 0; i < part.count; i++) { Vec q = p.pts[part.from + i]; if (v.empty() || len(q.x - v.back().x, q.y - v.back().y) > 1e-3) v.push_back(q); }
    bool closed = part.closed;
    if (closed && v.size() > 1 && len(v[0].x - v.back().x, v[0].y - v.back().y) <= 1e-3) v.pop_back();
    if (v.size() < 2) { // a line without length still shows its round or square ends
      if (!v.empty() && cap != Cap::Butt && (part.count > 1 || closed)) { Vec q[2] = {v[0] - Vec{1e-2, 0}, v[0] + Vec{1e-2, 0}}; pen.run(q, 2, false); }
      continue;
    }
    if (!dash.n) { pen.run(v.data(), int(v.size()), closed); continue; }
    // dashes: walk along the line and lift the pen in the gaps
    double k = m.scale(), total = 0; for (int i = 0; i < dash.n; i++) total += dash.len[i] * k;
    if (dash.n & 1) total *= 2;
    if (total < 0.5) { pen.run(v.data(), int(v.size()), closed); continue; }
    double at = std::fmod(dash.shift * k, total); if (at < 0) at += total;
    int d = 0; double left = dash.len[0] * k; while (at >= left) { at -= left; d++; left = dash.len[d % dash.n] * k; if (d > 64) break; }
    left -= at;
    if (closed) v.push_back(v[0]);
    piece.clear(); if (!(d & 1)) piece.push_back(v[0]);
    for (size_t i = 1; i < v.size(); i++) {
      Vec a = v[i - 1], b = v[i]; double l = len(b.x - a.x, b.y - a.y), done = 0;
      while (l - done > left) {
        done += left; Vec q = a + (b - a) * (done / l);
        if (!(d & 1)) { piece.push_back(q); if (piece.size() == 2 && len(piece[0].x - q.x, piece[0].y - q.y) < 1e-3) piece[1].x += 1e-2; pen.run(piece.data(), int(piece.size()), false); piece.clear(); }
        else { piece.clear(); piece.push_back(q); }
        d++; left = most(dash.len[d % dash.n] * k, 1e-3);
      }
      left -= l - done; if (!(d & 1)) piece.push_back(b);
    }
    if (!(d & 1) && piece.size() > 1) pen.run(piece.data(), int(piece.size()), false);
  }
}
