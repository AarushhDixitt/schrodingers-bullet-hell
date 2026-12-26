#include "draw/soft.h"

namespace {
struct Px { float c[4]; };
inline Px open(u32 v) { return {{float(v & 255), float(v >> 8 & 255), float(v >> 16 & 255), float(v >> 24)}}; }
inline u32 shut(const float* c) { u32 v = 0; for (int i = 0; i < 4; i++) v |= u32(c[i] <= 0 ? 0 : c[i] >= 255 ? 255 : c[i] + 0.5f) << (i * 8); return v; }
}
void SoftCanvas::mixIn(u32& to, u32 color, float k) const {
  Px d = open(to), s = open(color); float a = s.c[3] / 255 * k;
  switch (blend) {
    case Blend::Over:  for (int i = 0; i < 4; i++) d.c[i] = s.c[i] * k + d.c[i] * (1 - a); break;
    case Blend::Light: for (int i = 0; i < 4; i++) d.c[i] += s.c[i] * k; break;
    case Blend::Erase: for (int i = 0; i < 4; i++) d.c[i] *= 1 - a; break;
    case Blend::Keep:  for (int i = 0; i < 4; i++) d.c[i] *= a; break;
  }
  to = shut(d.c);
}
bool SoftCanvas::area(double x0, double y0, double x1, double y1, int o[4]) const {
  if (blend == Blend::Keep) { o[0] = o[1] = 0; o[2] = width; o[3] = height; return true; } // Keep also changes what is outside the shape
  o[0] = int(clamp(std::floor(x0), 0, width)); o[1] = int(clamp(std::floor(y0), 0, height)); o[2] = int(clamp(std::ceil(x1) + 1, 0, width)); o[3] = int(clamp(std::ceil(y1) + 1, 0, height));
  return o[2] > o[0] && o[3] > o[1];
}
void SoftCanvas::paint(const Paint& p, bool evenOdd) {
  const float* mask = masks.empty() ? nullptr : masks.back().data();
  u32 flat = premul(p.ink.c, p.ink.a * (alpha * fade)); u32 row[256]; const Gradient* g = nullptr; Mat inv;
  double dx = 0, dy = 0, dd = 1; 
  if (p.gradient >= 0) { g = &gradients[p.gradient]; gradientRow(*g, (alpha * fade), row); inv = m.inverse(); dx = g->x1 - g->x0; dy = g->y1 - g->y0; dd = dx * dx + dy * dy; if (g->stops.empty()) return; }
  for (int y = 0; y < cover.h; y++) {
    const float* c = cover.row(y + cover.y0, evenOdd); u32* to = img.row(y + cover.y0) + cover.x0; const float* k = mask ? mask + size_t(y + cover.y0) * width + cover.x0 : nullptr;
    for (int x = 0; x < cover.w; x++) {
      float a = k ? c[x] * k[x] : c[x]; if (a <= 0 && blend != Blend::Keep) continue;
      if (!g) { mixIn(to[x], flat, a); continue; }
      Vec q = inv(x + cover.x0 + 0.5, y + cover.y0 + 0.5); double t;
      if (!g->round) t = dd > 0 ? ((q.x - g->x0) * dx + (q.y - g->y0) * dy) / dd : 1;
      else { // which circle between the two goes through this point? (the larger answer of a quadratic equation)
        double dr = g->r1 - g->r0, px = q.x - g->x0, py = q.y - g->y0, A = dd - dr * dr, B = px * dx + py * dy + g->r0 * dr, C = px * px + py * py - g->r0 * g->r0;
        if (std::fabs(A) < 1e-9) t = std::fabs(B) < 1e-9 ? 1 : C / (2 * B);
        else { double D = B * B - A * C; if (D < 0) continue; D = std::sqrt(D); t = A > 0 ? (B + D) / A : (B - D) / A; if (g->r0 + t * dr < 0) { t = A > 0 ? (B - D) / A : (B + D) / A; if (g->r0 + t * dr < 0) continue; } }
      }
      mixIn(to[x], row[int(clamp(t, 0, 1) * 255 + 0.5)], a);
    }
  }
}
void SoftCanvas::shadow(const Paint&, bool evenOdd) { // the same shape, blurred, underneath
  Image s(width, height); 
  for (int y = 0; y < cover.h; y++) { const float* c = cover.row(y + cover.y0, evenOdd); for (int x = 0; x < cover.w; x++) s.row(y + cover.y0)[x + cover.x0] = premul(shadowInk.c, shadowInk.a * (alpha * fade) * c[x]); }
  s = blurred(s, shadowBlur); const float* mask = masks.empty() ? nullptr : masks.back().data();
  for (size_t i = 0; i < s.px.size(); i++) if (s.px[i]) mixIn(img.px[i], s.px[i], mask ? mask[i] : 1);
}
void SoftCanvas::doFill(const Path& p, bool evenOdd) {
  double x0, y0, x1, y1; p.box(x0, y0, x1, y1); int a[4]; if (!area(x0, y0, x1, y1, a)) return;
  cover.begin(a[0], a[1], a[2], a[3]); cover.shape(p); if (shadowBlur > 0) shadow(fillStyle, evenOdd); paint(fillStyle, evenOdd);
}
void SoftCanvas::doStroke(const Path& p) {
  ribs.clear(); outlineOf(p, m, lineWidth, cap, join, miterLimit, dash, ribs); if (ribs.ribs.empty()) return;
  double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18; for (auto& r : ribs.ribs) for (Vec v : {r.l, r.r}) { x0 = least(x0, v.x); x1 = most(x1, v.x); y0 = least(y0, v.y); y1 = most(y1, v.y); }
  int a[4]; if (!area(x0, y0, x1, y1, a)) return;
  cover.begin(a[0], a[1], a[2], a[3]); cover.line(ribs); if (shadowBlur > 0) shadow(strokeStyle, false); paint(strokeStyle, false);
}
void SoftCanvas::doClip(const Path& p, bool evenOdd) {
  vector<float> k(size_t(width) * height, 0.f); double x0, y0, x1, y1; p.box(x0, y0, x1, y1);
  cover.begin(int(clamp(std::floor(x0), 0, width)), int(clamp(std::floor(y0), 0, height)), int(clamp(std::ceil(x1) + 1, 0, width)), int(clamp(std::ceil(y1) + 1, 0, height))); cover.shape(p);
  for (int y = 0; y < cover.h; y++) { const float* c = cover.row(y + cover.y0, evenOdd); size_t at = size_t(y + cover.y0) * width + cover.x0; for (int x = 0; x < cover.w; x++) k[at + x] = c[x] * (masks.empty() ? 1 : masks.back()[at + x]); }
  masks.push_back(std::move(k));
}
void SoftCanvas::doText(std::string_view s, double x, double y, bool lines) {
  fonts::shape(font, s, spacing, text); Vec at = textStart(text.width, x, y); Path all; all.tol = path.tol;
  for (auto& q : text.letters) { double k = font.size / q.face->em; Mat g = m; g.translate(at.x + q.x, at.y); g.scale(k, k); q.face->outline(q.glyph, g, all); }
  if (all.empty()) return;
  if (lines) doStroke(all); else doFill(all, false);
}
void SoftCanvas::doImage(const Sprite& s, double sx, double sy, double sw, double sh, double x, double y, double w, double h) {
  Path p; p.rect(m, x, y, w, h); double x0, y0, x1, y1; p.box(x0, y0, x1, y1); int a[4]; if (!area(x0, y0, x1, y1, a) || !w || !h) return;
  cover.begin(a[0], a[1], a[2], a[3]); cover.shape(p);
  Mat inv = m.inverse(); double kx = sw / w, ky = sh / h; const float* mask = masks.empty() ? nullptr : masks.back().data();
  int n = int(clamp(std::ceil(most(len(inv.a, inv.c) * std::fabs(kx), len(inv.b, inv.d) * std::fabs(ky)) - 0.25), 1, 8)); // made smaller: look at n x n points per pixel
  auto texel = [&](int u, int v) { return u < 0 || v < 0 || u >= s.img.w || v >= s.img.h ? Px{} : open(s.img.row(v)[u]); };
  for (int j = 0; j < cover.h; j++) {
    const float* c = cover.row(j + cover.y0); u32* to = img.row(j + cover.y0) + cover.x0;
    for (int i = 0; i < cover.w; i++) {
      float k = c[i] * (mask ? mask[size_t(j + cover.y0) * width + i + cover.x0] : 1); if (k <= 0) continue; Px sum{};
      for (int q = 0; q < n * n; q++) {
        Vec f = inv(i + cover.x0 + (q % n + 0.5) / n, j + cover.y0 + (q / n + 0.5) / n); double u = sx + (f.x - x) * kx - 0.5, v = sy + (f.y - y) * ky - 0.5; int iu = int(std::floor(u)), iv = int(std::floor(v)); float fu = float(u - iu), fv = float(v - iv);
        Px t[4] = {texel(iu, iv), texel(iu + 1, iv), texel(iu, iv + 1), texel(iu + 1, iv + 1)}; float wgt[4] = {(1 - fu) * (1 - fv), fu * (1 - fv), (1 - fu) * fv, fu * fv};
        for (int e = 0; e < 4; e++) for (int z = 0; z < 4; z++) sum.c[z] += t[e].c[z] * wgt[e];
      }
      for (auto& z : sum.c) z *= float((alpha * fade)) / (n * n);
      mixIn(to[i], shut(sum.c), k);
    }
  }
}
