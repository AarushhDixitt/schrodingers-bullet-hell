#include "draw/canvas.h"

void Canvas::restore() {
  if (stack.empty()) return;
  int before = clips; static_cast<CanvasState&>(*this) = stack.back(); stack.pop_back();
  if (clips != before) undoClip(clips);
}
void Canvas::roundRect(double x, double y, double w, double h, double tl, double tr, double br, double bl) {
  if (w < 0) { x += w; w = -w; } if (h < 0) { y += h; h = -h; }
  double k = 1; for (auto [a, l] : {std::pair{tl + tr, w}, {bl + br, w}, {tl + bl, h}, {tr + br, h}}) if (a > l) k = least(k, l / a);
  tl *= k; tr *= k; br *= k; bl *= k;
  auto corner = [&](double cx, double cy, double r, double from) { if (r > 0) path.arc(m, cx, cy, r, r, 0, from, from + PI / 2); else path.line(m(cx, cy)); };
  path.move(m(x + tl, y)); corner(x + w - tr, y + tr, tr, -PI / 2); corner(x + w - br, y + h - br, br, 0); corner(x + bl, y + h - bl, bl, PI / 2); corner(x + tl, y + tl, tl, PI); path.close();
}
void Canvas::arcTo(double x1, double y1, double x2, double y2, double r) {
  Vec p1{x1, y1}; if (!path.hasPoint()) { moveTo(x1, y1); return; }
  Vec p0 = m.inverse()(path.pts.back()), a = p0 - p1, b = Vec{x2, y2} - p1; double la = len(a.x, a.y), lb = len(b.x, b.y);
  if (la < 1e-9 || lb < 1e-9 || r <= 0) { lineTo(x1, y1); return; }
  a = a * (1 / la); b = b * (1 / lb); double cs = a.x * b.x + a.y * b.y, cr = a.x * b.y - a.y * b.x; if (std::fabs(cr) < 1e-6) { lineTo(x1, y1); return; }
  double d = r / std::tan(std::acos(clamp(cs, -1, 1)) / 2); Vec t0 = p1 + a * d, t1 = p1 + b * d, n = cr > 0 ? Vec{-a.y, a.x} : Vec{a.y, -a.x}, c = t0 + n * r;
  arc(c.x, c.y, r, std::atan2(t0.y - c.y, t0.x - c.x), std::atan2(t1.y - c.y, t1.x - c.x), cr > 0);
}
Paint Canvas::linear(double x0, double y0, double x1, double y1, std::initializer_list<Stop> s) { return gradient({false, x0, y0, 0, x1, y1, 0, s}); }
Paint Canvas::radial(double x0, double y0, double r0, double x1, double y1, double r1, std::initializer_list<Stop> s) { return gradient({true, x0, y0, r0, x1, y1, r1, s}); }

Vec Canvas::textStart(double w, double x, double y) const {
  if (align == Align::Center) x -= w / 2; else if (align == Align::Right) x -= w;
  if (base != Base::Line) { auto h = fonts::square(font); y += base == Base::Middle ? (h.up - h.down) / 2 : base == Base::Top ? h.up : -h.down; }
  return {x, y};
}

Vec Canvas::inward(double w, double x, double y) const {
  if (!width) return {}; Vec p = m(x, y), out{p.x - clamp(p.x, 0, width), p.y - clamp(p.y, 0, height)}; // once the thing it names is out of sight, the word leaves too, from where it is
  Vec a = textStart(w, x, y); auto h = fonts::square(font); double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9, gap = 4 * m.scale();
  for (int i = 0; i < 4; i++) { Vec q = m(i & 1 ? a.x + w : a.x, i & 2 ? a.y + h.down : a.y - h.up) - out; x0 = least(x0, q.x); x1 = most(x1, q.x); y0 = least(y0, q.y); y1 = most(y1, q.y); }
  auto push = [gap](double from, double to, double end) { return to - from > end - 2 * gap ? end / 2 - (from + to) / 2 : from < gap ? gap - from : to > end - gap ? end - gap - to : 0; }; // too long for the picture: in the middle
  Vec d{push(x0, x1, width), push(y0, y1, height)}; return d.x || d.y ? m.inverse().turn(d) : d;
}

void gradientRow(const Gradient& g, double alpha, u32 out[256]) {
  auto& s = g.stops; if (s.empty()) { std::memset(out, 0, 1024); return; }
  size_t k = 0;
  for (int i = 0; i < 256; i++) {
    double t = i / 255.0; while (k < s.size() && s[k].at <= t) k++;
    // browsers mix the colours before multiplying them with their alpha; so do we
    if (k == 0) out[i] = premul(s[0].ink.c, s[0].ink.a * alpha); else if (k == s.size()) out[i] = premul(s.back().ink.c, s.back().ink.a * alpha);
    else { auto &a = s[k - 1], &b = s[k]; double f = (t - a.at) / most(1e-9, b.at - a.at); out[i] = premul(mix(a.ink.c, b.ink.c, f), mix(a.ink.a, b.ink.a, f) * alpha); }
  }
}
