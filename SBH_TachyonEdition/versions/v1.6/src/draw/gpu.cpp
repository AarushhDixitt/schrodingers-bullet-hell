#include "draw/gpu.h"

namespace {
const char* VERTEX = R"(
layout(location=0) in vec2 at; layout(location=1) in vec2 uv; layout(location=2) in vec4 color; layout(location=3) in uint kind;
uniform vec4 size; out vec2 vuv; out vec4 vcolor; flat out uint vkind;
void main(){ vuv=uv; vcolor=color; vkind=kind; gl_Position=vec4(at*size.xy+size.zw,0.,1.); })";
const char* FRAGMENT = R"(
in vec2 vuv; in vec4 vcolor; flat in uint vkind; uniform sampler2D atlas, ramps; out vec4 color;
void main(){
  uint k=vkind&3u;
  if(k==0u) color=texture(atlas,vuv)*vcolor;
  else { float t=k==1u?vuv.x:length(vuv); color=texture(ramps,vec2((clamp(t,0.,1.)*255.+.5)/256.,(float(vkind>>2u)+.5)/256.))*vcolor; }
})";
GpuCanvas* waiting = nullptr; // whoever has undrawn triangles that use the atlas
}

void GpuCanvas::start() {
  path.tol = spare.tol = 0.2; prog = gl::program(VERTEX, FRAGMENT); uSize = prog["size"];
  gl::UseProgram(prog.id); gl::Uniform1i(prog["atlas"], 0); gl::Uniform1i(prog["ramps"], 1);
  gl::GenVertexArrays(1, &vao); gl::BindVertexArray(vao); gl::GenBuffers(1, &vbo); gl::GenBuffers(1, &ibo);
  gl::BindBuffer(GL_ARRAY_BUFFER, vbo); gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
  for (int i = 0; i < 4; i++) gl::EnableVertexAttribArray(i);
  auto at = [](size_t n) { return reinterpret_cast<const void*>(n); };
  gl::VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), at(0)); gl::VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), at(8));
  gl::VertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), at(16)); gl::VertexAttribIPointer(3, 1, GL_UNSIGNED_INT, sizeof(Vertex), at(20));
  ramps = gl::texture(256, 256); rampRow = 0; rampOf.clear(); verts.clear(); index.clear();
  verts.reserve(1 << 17); index.reserve(1 << 18);
  atlas::beforeEmpty = [] { if (waiting) waiting->flush(); };
}
void GpuCanvas::begin(int w, int h, int target) {
  width = w; height = h; flipHeight = target ? target : h; resetState(); clipsNow.clear(); stencilLevel = 0; now = Blend::Over; gradients.clear();
  gl::Disable(GL_SCISSOR_TEST); gl::Disable(GL_STENCIL_TEST); waiting = this;
}
void GpuCanvas::flush() {
  if (index.empty()) { verts.clear(); return; }
  gl::Clock clock;
  gl::UseProgram(prog.id); gl::Uniform4f(uSize, 2.f / width, -2.f / height, -1.f, 1.f);
  gl::ActiveTexture(GL_TEXTURE1); gl::BindTexture(GL_TEXTURE_2D, ramps); gl::ActiveTexture(GL_TEXTURE0); gl::BindTexture(GL_TEXTURE_2D, atlas::texture);
  gl::Enable(GL_BLEND);
  switch (now) {
    case Blend::Erase: gl::BlendFuncSeparate(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA); break;
    case Blend::Keep:  gl::BlendFuncSeparate(GL_ZERO, GL_SRC_ALPHA, GL_ZERO, GL_SRC_ALPHA); break;
    default:           gl::BlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  }
  gl::BindVertexArray(vao); gl::BindBuffer(GL_ARRAY_BUFFER, vbo); gl::BindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
  gl::BufferData(GL_ARRAY_BUFFER, GLsizeiptr(verts.size() * sizeof(Vertex)), verts.data(), GL_STREAM_DRAW); // a fresh buffer each time: the card may still read the last one
  gl::BufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(index.size() * 4), index.data(), GL_STREAM_DRAW);
  gl::DrawElements(GL_TRIANGLES, GLsizei(index.size()), GL_UNSIGNED_INT, nullptr);
  count.calls++; count.vertices += int(verts.size()); verts.clear(); index.clear();
}
void GpuCanvas::setBlend(Blend b) { if (b == Blend::Light) b = Blend::Over; if (b != now) { flush(); now = b; } } // light and paint go into the same batch
Vertex* GpuCanvas::add(int v, int i) { // the vectors grow without clearing what is written next anyway
  first = u32(verts.size()); size_t at = index.size(); verts.resize(verts.size() + v); index.resize(at + i); idx = index.data() + at; return verts.data() + first;
}

// ---- colours and gradients ---------------------------------------------------------------------------------------
GpuCanvas::Look GpuCanvas::look(const Paint& p) {
  Look l; bool light = blend == Blend::Light;
  if (p.gradient < 0) { l.color = light ? addLight(p.ink.c, p.ink.a * (alpha * fade)) : premul(p.ink.c, p.ink.a * (alpha * fade)); return l; }
  const Gradient& g = gradients[p.gradient]; u32 a = u32(clamp((alpha * fade), 0, 1) * 255 + 0.5); l.color = a | a << 8 | a << 16 | (light ? 0 : a << 24);
  u64 key = 1469598103934665603ull; auto stir = [&](double v) { u64 b; std::memcpy(&b, &v, 8); key = (key ^ b) * 1099511628211ull; key ^= key >> 29; };
  for (auto& s : g.stops) { stir(s.at); stir(s.ink.a); stir(s.ink.c.r); stir(s.ink.c.g); stir(s.ink.c.b); }
  // a round gradient that starts at a ring instead of a point: move its colours outward, so the shader only needs the distance
  double from = g.round && g.r1 > 0 ? g.r0 / g.r1 : 0; stir(from);
  auto it = rampOf.find(key);
  if (it == rampOf.end()) {
    if (rampRow >= 256) { flush(); rampRow = 0; rampOf.clear(); }
    Gradient moved = g; if (from > 0) for (auto& s : moved.stops) s.at = from + s.at * (1 - from);
    u32 row[256]; gradientRow(moved, 1, row); gl::ActiveTexture(GL_TEXTURE1); gl::BindTexture(GL_TEXTURE_2D, ramps); gl::TexSubImage2D(GL_TEXTURE_2D, 0, 0, rampRow, 256, 1, GL_RGBA, GL_UNSIGNED_BYTE, row); gl::ActiveTexture(GL_TEXTURE0);
    it = rampOf.emplace(key, rampRow++).first;
  }
  l.g = &g; l.kind = (g.round ? 2u : 1u) | u32(it->second) << 2;
  Mat inv = m.inverse();
  if (g.round) { double r = g.r1 > 0 ? 1 / g.r1 : 0; l.to = {inv.a * r, inv.b * r, inv.c * r, inv.d * r, (inv.e - g.x1) * r, (inv.f - g.y1) * r}; }
  else { double dx = g.x1 - g.x0, dy = g.y1 - g.y0, dd = dx * dx + dy * dy; if (dd > 0) { dx /= dd; dy /= dd; } l.to = {inv.a * dx + inv.b * dy, 0, inv.c * dx + inv.d * dy, 0, (inv.e - g.x0) * dx + (inv.f - g.y0) * dy, 0}; }
  return l;
}
void GpuCanvas::put(Vertex& v, Vec p, const Look& l, bool faded) {
  v.x = float(p.x); v.y = float(p.y); v.kind = l.kind; v.color = faded ? 0 : l.color;
  if (l.g) { Vec q = l.to(p); v.u = float(q.x); v.v = float(q.y); } else { v.u = atlas::whiteU; v.v = atlas::whiteV; }
}

// ---- filled shapes ---------------------------------------------------------------------------------------------
// Smooth edges: the solid part ends half a pixel inside the outline, and a one-pixel rim around it fades to nothing.
void GpuCanvas::convexFill(const Vec* q, int count, const Look& l) {
  static vector<Vec> p; p.clear(); for (int i = 0; i < count; i++) if (Vec d = p.empty() ? Vec{9, 9} : q[i] - p.back(); len(d.x, d.y) > 1e-3) p.push_back(q[i]); // two corners in the same spot, as in a pill, would fold the shape over itself there
  while (p.size() > 1 && len(p.back().x - p[0].x, p.back().y - p[0].y) <= 1e-3) p.pop_back();
  int n = int(p.size()); if (n < 3) return;
  Vertex* v = add(n * 2, (n - 2) * 3 + n * 6); double area = 0; for (int i = 0; i < n; i++) { Vec a = p[i], b = p[(i + 1) % n]; area += a.x * b.y - a.y * b.x; }
  double way = area > 0 ? 1 : -1; Vec e = p[0] - p[n - 1]; double k = len(e.x, e.y); e = e * (1 / k);
  for (int i = 0; i < n; i++) {
    Vec f = p[(i + 1) % n] - p[i]; k = len(f.x, f.y); f = f * (1 / k);
    Vec o{(e.y + f.y) * way, -(e.x + f.x) * way}; double d = o.x * o.x + o.y * o.y; o = d > 0.5 ? o * (1 / d) : o * 1.0; // to the outside, half a pixel away from both edges
    put(v[i * 2], p[i] - o, l, false); put(v[i * 2 + 1], p[i] + o, l, true); e = f;
  }
  for (int i = 1; i < n - 1; i++) { *idx++ = first; *idx++ = first + i * 2; *idx++ = first + i * 2 + 2; }
  for (int i = 0; i < n; i++) { u32 a = first + i * 2, b = first + ((i + 1) % n) * 2; for (u32 q : {a, a + 1, b + 1, a, b + 1, b}) *idx++ = q; }
}
// Any shape: cut into horizontal bands at every corner and crossing; inside a band it is only a few four-sided pieces.
void GpuCanvas::anyFill(const Path& p, bool evenOdd, const Look& l) {
  struct Edge { Vec a, b; int way; }; static vector<Edge> edges; static vector<double> ys; static vector<Vec> in; static vector<std::pair<double, int>> hit;
  edges.clear(); ys.clear(); in.clear();
  auto winding = [&](Vec q) { int w = 0; for (auto& r : p.parts) for (u32 i = 0; i < r.count; i++) { Vec a = p.pts[r.from + i], b = p.pts[r.from + (i + 1) % r.count]; if ((a.y <= q.y) != (b.y <= q.y)) { double x = a.x + (q.y - a.y) * (b.x - a.x) / (b.y - a.y); if (x > q.x) w += b.y > a.y ? 1 : -1; } } return evenOdd ? w & 1 : w; };
  for (auto& r : p.parts) {
    u32 n = r.count; while (n > 1 && len(p.pts[r.from].x - p.pts[r.from + n - 1].x, p.pts[r.from].y - p.pts[r.from + n - 1].y) < 1e-6) n--; if (n < 3) continue;
    const Vec* q = p.pts.data() + r.from; int longest = 0; double best = -1; for (u32 i = 0; i < n; i++) { Vec d = q[(i + 1) % n] - q[i]; double k = d.x * d.x + d.y * d.y; if (k > best) { best = k; longest = int(i); } }
    if (best < 1e-9) continue;
    // which side is the inside? look just beside the middle of the longest edge
    Vec a = q[longest], d = q[(longest + 1) % n] - a; double k = 1 / std::sqrt(best); Vec o{d.y * k, -d.x * k}, mid = a + d * 0.5; double eps = 0.01;
    bool in1 = winding(mid + o * eps), in2 = winding(mid - o * eps); double way = in1 == in2 ? 0 : in1 ? -1 : 1; // 0: both sides filled, no rim
    Vertex* v = add(int(n) * 2, int(n) * 6); u32 start = u32(in.size()); Vec e = q[0] - q[n - 1]; double el = len(e.x, e.y); e = el > 0 ? e * (1 / el) : Vec{};
    for (u32 i = 0; i < n; i++) {
      Vec f = q[(i + 1) % n] - q[i]; double fl = len(f.x, f.y); f = fl > 0 ? f * (1 / fl) : e;
      Vec g{(e.y + f.y) * way, -(e.x + f.x) * way}; double dd = g.x * g.x + g.y * g.y; if (dd > 0.35) g = g * (1 / dd); // 1/dd: exact miter; very sharp corners stay blunt
      in.push_back(q[i] - g); put(v[i * 2], q[i] - g, l, false); put(v[i * 2 + 1], q[i] + g, l, true); e = f;
      u32 A = first + i * 2, B = first + ((i + 1) % n) * 2; for (u32 z : {A, A + 1, B + 1, A, B + 1, B}) *idx++ = z;
    }
    for (u32 i = 0; i < n; i++) { Vec s = in[start + i], t = in[start + (i + 1) % n]; if (s.y == t.y) continue; if (s.y < t.y) edges.push_back({s, t, 1}); else edges.push_back({t, s, -1}); ys.push_back(s.y); }
  }
  if (edges.empty()) return;
  if (edges.size() < 220) for (size_t i = 0; i < edges.size(); i++) for (size_t j = i + 1; j < edges.size(); j++) { // where edges cross
    auto &a = edges[i], &b = edges[j]; if (a.b.y <= b.a.y || b.b.y <= a.a.y) continue; Vec r = a.b - a.a, s = b.b - b.a; double c = r.x * s.y - r.y * s.x; if (std::fabs(c) < 1e-12) continue; Vec q = b.a - a.a;
    double t = (q.x * s.y - q.y * s.x) / c, u = (q.x * r.y - q.y * r.x) / c; if (t > 1e-6 && t < 1 - 1e-6 && u > 1e-6 && u < 1 - 1e-6) ys.push_back(a.a.y + r.y * t);
  }
  std::sort(ys.begin(), ys.end()); std::sort(edges.begin(), edges.end(), [](auto& a, auto& b) { return a.a.y < b.a.y; });
  size_t from = 0;
  for (size_t i = 0; i + 1 < ys.size(); i++) {
    double y0 = ys[i], y1 = ys[i + 1]; if (y1 - y0 < 1e-7) continue; double mid = (y0 + y1) / 2; hit.clear();
    while (from < edges.size() && edges[from].b.y <= y0) from++;
    for (size_t j = from; j < edges.size() && edges[j].a.y < mid; j++) { auto& e = edges[j]; if (e.b.y > mid) hit.push_back({e.a.x + (mid - e.a.y) * (e.b.x - e.a.x) / (e.b.y - e.a.y), int(j)}); }
    std::sort(hit.begin(), hit.end()); int w = 0;
    for (size_t j = 0; j + 1 < hit.size(); j++) {
      w += edges[hit[j].second].way; if (evenOdd ? j & 1 : w == 0) continue;
      size_t start = j; while (j + 2 < hit.size()) { int next = w + edges[hit[j + 1].second].way; if (evenOdd || next == 0) break; w = next; j++; } // merge neighbours
      auto x = [&](size_t h, double y) { auto& e = edges[hit[h].second]; return e.a.x + (y - e.a.y) * (e.b.x - e.a.x) / (e.b.y - e.a.y); };
      Vertex* v = add(4, 6); put(v[0], {x(start, y0), y0}, l, false); put(v[1], {x(j + 1, y0), y0}, l, false); put(v[2], {x(j + 1, y1), y1}, l, false); put(v[3], {x(start, y1), y1}, l, false);
      for (u32 q : {0, 1, 2, 0, 2, 3}) *idx++ = first + q;
    }
  }
}
void GpuCanvas::doFill(const Path& p, bool evenOdd) {
  if (p.empty() || p.pts.size() < 3 || (alpha * fade) <= 0) return;
  double x0, y0, x1, y1; p.box(x0, y0, x1, y1); if (x1 < 0 || y1 < 0 || x0 > width || y0 > height) return;
  setBlend(blend); Look l = look(fillStyle);
  if (p.plainBox(x0, y0, x1, y1)) { // boxes on whole pixels need no rim
    if (std::fabs(x0 - std::round(x0)) + std::fabs(y0 - std::round(y0)) + std::fabs(x1 - std::round(x1)) + std::fabs(y1 - std::round(y1)) < 0.01) {
      Vertex* v = add(4, 6); Vec q[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}; for (int i = 0; i < 4; i++) put(v[i], q[i], l, false); for (u32 k : {0, 1, 2, 0, 2, 3}) *idx++ = first + k; return;
    }
  }
  int n = int(p.pts.size()); while (n > 1 && p.parts.size() == 1 && len(p.pts[0].x - p.pts[n - 1].x, p.pts[0].y - p.pts[n - 1].y) < 1e-6) n--;
  if (n >= 3 && p.convex()) convexFill(p.pts.data(), n, l); else anyFill(p, evenOdd, l);
}

// ---- lines ---------------------------------------------------------------------------------------------------------
static u32 fadeBy(u32 c, float k) { u32 r = 0; for (int i = 0; i < 32; i += 8) r |= u32((c >> i & 255) * k + 0.5f) << i; return r; }
void GpuCanvas::ribFill(const Ribs& r, const Look& given, float fade) {
  Look l = given; if (fade < 1) l.color = fadeBy(l.color, fade);
  for (auto& run : r.runs) {
    int n = int(run.count), links = run.closed ? n : n - 1; Vertex* v = add(n * 4, links * 18 + (run.closed ? 0 : 12)); const Rib* q = r.ribs.data() + run.from;
    for (int i = 0; i < n; i++, v += 4) { // across the line: nothing, solid, solid, nothing
      const Rib& b = q[i]; put(v[0], b.l + b.nl * 0.5, l, true); put(v[1], b.l - b.nl * 0.5, l, false); put(v[2], b.r - b.nr * 0.5, l, false); put(v[3], b.r + b.nr * 0.5, l, true);
    }
    for (int i = 0; i < links; i++) { u32 a = first + i * 4, b = first + ((i + 1) % n) * 4; for (u32 k = 0; k < 3; k++) for (u32 z : {a + k, b + k, b + k + 1, a + k, b + k + 1, a + k + 1}) *idx++ = z; }
    if (!run.closed) for (u32 a : {first, first + (n - 1) * 4}) for (u32 z : {a, a + 1, a + 2, a, a + 2, a + 3}) *idx++ = z; // the last half pixel at both ends
  }
}
void GpuCanvas::doStroke(const Path& p) {
  if (p.empty() || (alpha * fade) <= 0 || lineWidth <= 0) return;
  double x0, y0, x1, y1; p.box(x0, y0, x1, y1); double k = m.scale(), pad = lineWidth * k * 2 + 2; if (x1 < -pad || y1 < -pad || x0 > width + pad || y0 > height + pad) return;
  setBlend(blend); Look l = look(strokeStyle); ribs.clear();
  double px = lineWidth * k, w = lineWidth; float fade = 1; if (px < 1) { fade = float(px); w = k > 0 ? 1 / k : 0; } // thinner than a pixel: a pixel wide, but fainter
  outlineOf(p, m, w, cap, join, miterLimit, dash, ribs); ribFill(ribs, l, fade);
}

// ---- cutting out ----------------------------------------------------------------------------------------------------
void GpuCanvas::setScissor() {
  double x0 = 0, y0 = 0, x1 = width, y1 = height; bool any = false;
  for (auto& c : clipsNow) if (c.box) { any = true; x0 = most(x0, c.x0); y0 = most(y0, c.y0); x1 = least(x1, c.x1); y1 = least(y1, c.y1); }
  if (!any) { gl::Disable(GL_SCISSOR_TEST); return; }
  int a = int(std::lround(x0)), b = int(std::lround(y0)), c = int(std::lround(x1)), d = int(std::lround(y1)); gl::Enable(GL_SCISSOR_TEST); gl::Scissor(a, flipHeight - d, std::max(0, c - a), std::max(0, d - b));
}
void GpuCanvas::doClip(const Path& p, bool evenOdd) {
  flush(); Clip c{}; c.box = p.plainBox(c.x0, c.y0, c.x1, c.y1); 
  if (!c.box) { // paint the shape into the stencil: only where all shapes so far overlap, their count is reached
    if (!stencilLevel) { gl::StencilMask(255); gl::Clear(GL_STENCIL_BUFFER_BIT); }
    gl::Enable(GL_STENCIL_TEST); gl::ColorMask(0, 0, 0, 0); gl::StencilFunc(GL_EQUAL, stencilLevel, 255); gl::StencilOp(GL_KEEP, GL_KEEP, GL_INCR);
    if (p.pts.size() >= 3) anyFill(p, evenOdd, Look{0xffffffffu}); // a pixel that is hit twice doesn't count twice: after the first time its count is no longer the one asked for
    flush(); stencilLevel++; gl::ColorMask(1, 1, 1, 1); gl::StencilFunc(GL_LEQUAL, stencilLevel, 255); gl::StencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
  }
  clipsNow.push_back(std::move(c)); if (clipsNow.back().box) setScissor();
}
void GpuCanvas::undoClip(int n) {
  flush(); bool boxes = false;
  while (int(clipsNow.size()) > n) { if (clipsNow.back().box) boxes = true; else stencilLevel--; clipsNow.pop_back(); }
  if (boxes) setScissor();
  if (!stencilLevel) gl::Disable(GL_STENCIL_TEST); else gl::StencilFunc(GL_LEQUAL, stencilLevel, 255);
}

// ---- pictures and text ------------------------------------------------------------------------------------------------
void GpuCanvas::sprite(const Place& p, double x, double y, double w, double h, u32 color, double c, double s) {
  if (!p.w) return;
  Vec at = m(x, y), ax = m.turn({c * w / 2, s * w / 2}), ay = m.turn({-s * h / 2, c * h / 2}); float k = 1.f / atlas::side;
  float r = float(std::fabs(ax.x) + std::fabs(ay.x)), q = float(std::fabs(ax.y) + std::fabs(ay.y)); if (at.x + r < 0 || at.y + q < 0 || at.x - r > width || at.y - q > height) return;
  Vertex* v = add(4, 6); float u0 = p.x * k, v0 = p.y * k, u1 = (p.x + p.w) * k, v1 = (p.y + p.h) * k;
  v[0] = {float(at.x - ax.x - ay.x), float(at.y - ax.y - ay.y), u0, v0, color, 0}; v[1] = {float(at.x + ax.x - ay.x), float(at.y + ax.y - ay.y), u1, v0, color, 0};
  v[2] = {float(at.x + ax.x + ay.x), float(at.y + ax.y + ay.y), u1, v1, color, 0}; v[3] = {float(at.x - ax.x + ay.x), float(at.y - ax.y + ay.y), u0, v1, color, 0};
  for (u32 i : {0, 1, 2, 0, 2, 3}) *idx++ = first + i;
}
void GpuCanvas::quad(Vec a, Vec b, Vec c, Vec d, u32 ca, u32 cb, u32 cc, u32 cd) {
  Vertex* v = add(4, 6); float U = atlas::whiteU, V = atlas::whiteV; v[0] = {float(a.x), float(a.y), U, V, ca, 0}; v[1] = {float(b.x), float(b.y), U, V, cb, 0}; v[2] = {float(c.x), float(c.y), U, V, cc, 0}; v[3] = {float(d.x), float(d.y), U, V, cd, 0};
  for (u32 i : {0, 1, 2, 0, 2, 3}) *idx++ = first + i;
}
void GpuCanvas::wire(const Vec* p, int n, double w, u32 color) {
  if (n < 2) return;
  double half = w * m.scale() / 2; if (half < 0.5) { color = fadeBy(color, float(half * 2)); half = 0.5; }
  double in = half - 0.5, out = half + 0.5; float U = atlas::whiteU, V = atlas::whiteV; Vertex* v = add(n * 4, (n - 1) * 18);
  Vec a = m(p[0]), b = m(p[1]), e = b - a; double k = len(e.x, e.y); e = k > 0 ? e * (1 / k) : Vec{1, 0};
  for (int i = 0; i < n; i++, v += 4) {
    Vec f = e; if (i + 1 < n) { b = m(p[i + 1]); f = b - a; k = len(f.x, f.y); f = k > 0 ? f * (1 / k) : e; }
    Vec t = e + f; double d = t.x * t.x + t.y * t.y; Vec o = d > 1 ? Vec{t.y, -t.x} * (2 / d) : Vec{e.y, -e.x}; // across the line, a little longer at bends
    v[0] = {float(a.x + o.x * out), float(a.y + o.y * out), U, V, 0, 0}; v[1] = {float(a.x + o.x * in), float(a.y + o.y * in), U, V, color, 0};
    v[2] = {float(a.x - o.x * in), float(a.y - o.y * in), U, V, color, 0}; v[3] = {float(a.x - o.x * out), float(a.y - o.y * out), U, V, 0, 0}; e = f; a = b;
  }
  for (int i = 0; i < n - 1; i++) { u32 q = first + i * 4; for (u32 s = 0; s < 3; s++) for (u32 z : {q + s, q + s + 4, q + s + 5, q + s, q + s + 5, q + s + 1}) *idx++ = z; }
}
void GpuCanvas::doImage(const Sprite& s, double sx, double sy, double sw, double sh, double x, double y, double w, double h) {
  if ((alpha * fade) <= 0 || s.blank) return;
  setBlend(blend); Place p = atlas::find(s); if (!p.w) return; float k = 1.f / atlas::side;
  Vec q[4] = {m(x, y), m(x + w, y), m(x + w, y + h), m(x, y + h)}; double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18; for (Vec a : q) { x0 = least(x0, a.x); x1 = most(x1, a.x); y0 = least(y0, a.y); y1 = most(y1, a.y); } if (x1 < 0 || y1 < 0 || x0 > width || y0 > height) return;
  u32 a = u32(clamp((alpha * fade), 0, 1) * 255 + 0.5), color = a | a << 8 | a << 16 | (blend == Blend::Light ? 0 : a << 24);
  float u0 = float(p.x + sx) * k, v0 = float(p.y + sy) * k, u1 = float(p.x + sx + sw) * k, v1 = float(p.y + sy + sh) * k; float uv[4][2] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}};
  Vertex* v = add(4, 6); for (int i = 0; i < 4; i++) v[i] = {float(q[i].x), float(q[i].y), uv[i][0], uv[i][1], color, 0}; for (u32 i : {0, 1, 2, 0, 2, 3}) *idx++ = first + i;
}
void GpuCanvas::drawText(Vec at, Look l, double glow) {
  double k = m.scale(), px = font.size * k; bool straight = m.upright() && m.a > 0 && m.d > 0;
  if (px > 160 && !glow) { // very large letters are drawn as shapes, they would fill the atlas
    Path all; all.tol = path.tol; for (auto& q : text.letters) { double f = font.size / q.face->em; Mat g = m; g.translate(at.x + q.x, at.y); g.scale(f, f); q.face->outline(q.glyph, g, all); }
    if (!all.empty()) anyFill(all, false, l);
    return;
  }
  double made = px; if (!crisp || !straight) made = std::pow(1.12, std::ceil(std::log(most(px, 4)) / std::log(1.12))); made = most(1, std::round(made * 4) / 4);
  bool exact = crisp && straight; double s = exact ? 1 : px / made; Mat dir = m; if (k > 0) { dir.a /= k; dir.b /= k; dir.c /= k; dir.d /= k; }
  if (glow < 0 && px > 0) glow *= made / px; float f = 1.f / atlas::side;
  for (auto& q : text.letters) {
    Vec o = m(at.x + q.x, at.y); int sub = 0;
    if (exact) { double fl = std::floor(o.x * 4 + 0.5) / 4; sub = int((fl - std::floor(fl)) * 4 + 0.01); o.x = std::floor(fl); o.y = std::round(o.y); }
    if (o.x < -px * 2 - 60 || o.y < -px * 2 - 60 || o.x > width + px + 60 || o.y > height + px * 2 + 60) continue;
    const atlas::Letter& t = atlas::letter(q.face, q.glyph, made, sub, glow); if (t.blank || !t.place.w) continue;
    Vec a = o + dir.turn({t.x * s, t.y * s}), ax = dir.turn({t.place.w * s, 0}), ay = dir.turn({0, t.place.h * s}); Vec c[4] = {a, a + ax, a + ax + ay, a + ay};
    float u0 = t.place.x * f, v0 = t.place.y * f, u1 = (t.place.x + t.place.w) * f, v1 = (t.place.y + t.place.h) * f; float uv[4][2] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}};
    u32 color = l.color; if (l.g) { u32 row[256]; gradientRow(*l.g, (alpha * fade), row); Vec mid = l.to(a + (ax + ay) * 0.5); color = row[int(clamp(l.g->round ? len(mid.x, mid.y) : mid.x, 0, 1) * 255)]; }
    Vertex* v = add(4, 6); for (int i = 0; i < 4; i++) v[i] = {float(c[i].x), float(c[i].y), uv[i][0], uv[i][1], color, 0}; for (u32 i : {0, 1, 2, 0, 2, 3}) *idx++ = first + i;
  }
}
void GpuCanvas::doText(std::string_view s, double x, double y, bool lines) {
  if ((alpha * fade) <= 0) return;
  setBlend(blend); fonts::shape(font, s, spacing, text); Vec at = textStart(text.width, x, y);
  if (lines && font.size * m.scale() <= 160) { drawText(at, look(strokeStyle), -lineWidth * m.scale()); return; }
  if (lines) { Path all; all.tol = path.tol; for (auto& q : text.letters) { double k = font.size / q.face->em; Mat g = m; g.translate(at.x + q.x, at.y); g.scale(k, k); q.face->outline(q.glyph, g, all); } doStroke(all); return; }
  if (shadowBlur > 0) { Look l = look(Paint(shadowInk)); drawText(at, l, clamp(shadowBlur, 0, 40)); }
  drawText(at, look(fillStyle), 0);
}
