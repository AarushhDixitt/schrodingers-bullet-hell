#include "draw/atlas.h"
#include "core/log.h"
#include "draw/soft.h"

namespace atlas {
int side = 4096; GLuint texture = 0; u32 age = 1; float whiteU = 0, whiteV = 0; void (*beforeEmpty)() = nullptr;
namespace {
struct Shelf { int y, h, x; };                      // sprites stand side by side on shelves, like books
vector<Shelf> shelves; int top = 0;
std::unordered_map<u64, Letter> letters;

bool room(int w, int h, Place& p) {
  Shelf* best = nullptr;
  for (auto& s : shelves) if (s.h >= h && s.x + w <= side && s.h <= h + h / 3 + 4 && (!best || s.h < best->h)) best = &s;
  if (!best) { int tall = (h + 7) & ~7; if (top + tall > side) { for (auto& s : shelves) if (s.h >= h && s.x + w <= side && (!best || s.h < best->h)) best = &s; if (!best) return false; } else { shelves.push_back({top, tall, 0}); top += tall; best = &shelves.back(); } }
  p = {u16(best->x), u16(best->y), u16(w), u16(h), age}; best->x += w; return true;
}
bool put(const Image& img, Place& p) {              // one empty pixel all around, so that neighbours never shine through
  if (img.w + 2 > side || img.h + 2 > side) return false;
  if (!room(img.w + 2, img.h + 2, p)) { if (beforeEmpty) beforeEmpty(); logLine("atlas full, starting over"); clear(); if (!room(img.w + 2, img.h + 2, p)) return false; }
  static thread_local vector<u32> framed; framed.assign(size_t(img.w + 2) * (img.h + 2), 0);
  for (int y = 0; y < img.h; y++) std::memcpy(framed.data() + size_t(y + 1) * (img.w + 2) + 1, img.row(y), size_t(img.w) * 4);
  gl::BindTexture(GL_TEXTURE_2D, texture); gl::TexSubImage2D(GL_TEXTURE_2D, 0, p.x, p.y, img.w + 2, img.h + 2, GL_RGBA, GL_UNSIGNED_BYTE, framed.data());
  p.x++; p.y++; p.w = u16(img.w); p.h = u16(img.h); return true;
}
void white() { Image w(4, 4); w.px.assign(16, 0xffffffffu); Place p; put(w, p); whiteU = float(p.x + 2) / side; whiteV = float(p.y + 2) / side; }
}
void start() { GLint max = 4096; gl::GetIntegerv(GL_MAX_TEXTURE_SIZE, &max); side = std::min(4096, int(max)); texture = gl::texture(side, side); white(); }
void clear() { age++; shelves.clear(); top = 0; letters.clear(); white(); }
int used() { return top * 100 / side; }

const Place& find(const Sprite& s) { if (s.place.age != age) { if (!put(s.img, s.place)) s.place.age = age; } return s.place; }

const Letter& letter(const Face* f, int g, double size, int sub, double glow) {
  int q = int(size * 4 + 0.5), b = int(std::abs(glow) * 4 + 0.5); bool line = glow < 0;
  u64 key = u64(g) | u64(f->id) << 16 | u64(q) << 24 | u64(sub) << 40 | u64(b) << 44 | u64(line) << 60;
  if (auto it = letters.find(key); it != letters.end()) return it->second;
  Letter l{}; auto& box = f->glyphs[g].box; double k = q / 4.0 / f->em; int pad = line ? int(-glow / 2) + 2 : b ? int(glow * 1.6) + 2 : 1;
  if (box[2] <= box[0] || !q) l.blank = true;
  else {
    int x0 = int(std::floor(box[0] * k + sub / 4.0)) - pad, y0 = int(std::floor(-box[3] * k)) - pad, x1 = int(std::ceil(box[2] * k + sub / 4.0)) + pad, y1 = int(std::ceil(-box[1] * k)) + pad;
    SoftCanvas c(x1 - x0, y1 - y0); c.path.tol = 0.06; Mat m{k, 0, 0, k, sub / 4.0 - x0, double(-y0)}; f->outline(g, m, c.path);
    if (line) { c.strokeStyle = ink(WHITE); c.lineWidth = -glow; c.join = Join::Round; c.stroke(); } else { c.fillStyle = ink(WHITE); c.fill(); } l.x = float(x0); l.y = float(y0); if (b && !line) c.img = blurred(c.img, glow);
    put(c.img, l.place); // may empty the atlas and with it this list, so the letter is written down after that
  }
  return letters[key] = l;
}
}
