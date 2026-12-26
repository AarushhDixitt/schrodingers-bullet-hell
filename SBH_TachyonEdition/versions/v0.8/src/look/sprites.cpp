#include "look/sprites.h"
#include "draw/soft.h"

namespace sprites {
double zoom = 1; string bulletOutline = "off";
static std::unordered_map<string, std::unique_ptr<Sprite>> named;
static std::unordered_map<u64, std::unique_ptr<Sprite>> numbered;
static const Sprite* bullets[Hue::COUNT][4][8];
static u32 madeFor = 0, times = 0;
void clear() { named.clear(); numbered.clear(); std::memset(bullets, 0, sizeof bullets); madeFor = paletteAge; times++; }
static void check() { if (madeFor != paletteAge) clear(); }
u32 age() { check(); return times; }
Sprite& slot(u64 key) { check(); auto& p = numbered[key]; if (!p) p = std::make_unique<Sprite>(); return *p; }
const Sprite& make(const string& key, int w, int h, const std::function<void(Canvas&)>& paint) {
  check(); auto& p = named[key]; if (p) return *p;
  SoftCanvas c(w, h); paint(c); p = std::make_unique<Sprite>(); p->img = std::move(c.img); return *p;
}
static void round(Canvas& c, double r, std::initializer_list<Stop> s) { c.fillStyle = c.radial(r, r, 0, r, r, r, s); c.fillRect(0, 0, r * 2, r * 2); }
static const Sprite& numberedRound(u64 key, int size, std::initializer_list<Stop> s) { Sprite& p = slot(key); if (!p.w()) { SoftCanvas c(size, size); round(c, size / 2.0, s); p.img = std::move(c.img); } return p; }
const Sprite& glow(int ci, int size) { Rgb c = PAL[ci]; return numberedRound(1ull << 56 | u64(ci) << 16 | u64(size), size, {{0, ink(WHITE)}, {0.16, ink(c)}, {0.42, ink(c, 0.32)}, {1, ink(c, 0)}}); }
const Sprite& soft(int ci, int size) { Rgb c = PAL[ci]; return numberedRound(2ull << 56 | u64(ci) << 16 | u64(size), size, {{0, ink(c, 0.9)}, {0.5, ink(c, 0.25)}, {1, ink(c, 0)}}); }
const Sprite& soft(Rgb c, double a, double b) { // in steps of 12, so that a slowly changing colour doesn't make a new picture every frame
  auto q = [](double v) { return std::round(v / 12) * 12; }; c = {q(c.r), q(c.g), q(c.b)};
  u64 key = 3ull << 56 | u64(c.r / 12) << 32 | u64(c.g / 12) << 24 | u64(c.b / 12) << 16 | u64(a * 100) << 8 | u64(b * 100);
  return numberedRound(key, 64, {{0, ink(c, a)}, {0.5, ink(c, b)}, {1, ink(c, 0)}});
}
const Sprite& bullet(int ci, int kind, double units) {
  check(); static const int SIZES[8] = {20, 28, 40, 56, 80, 112, 160, 224}; int k = 0; double px = units * zoom; while (k < 7 && SIZES[k] < px) k++;
  const Sprite*& s = bullets[ci][kind & 3][k]; if (s) return *s;
  Sprite& p = slot(4ull << 56 | u64(ci) << 16 | u64(kind & 3) << 8 | u64(k)); int size = SIZES[k]; SoftCanvas c(size, size); Rgb rgb = PAL[ci]; double r = size / 2.0, R = size * BULLET_RING; kind &= 3;
  round(c, r, {{0.15, ink(rgb, 0.65)}, {0.45, ink(rgb, 0.22)}, {1, ink(rgb, 0)}}); c.translate(r, r);
  auto body = [&] {
    c.beginPath();
    if (kind == 1) c.ellipse(0, 0, R * 1.7, R * 0.75);
    else if (kind == 3) { for (int i = 0; i < 16; i++) { double a = i / 16.0 * TAU, q = (i % 2 ? 0.72 : 1) * R * 1.15; c.lineTo(std::cos(a) * q, std::sin(a) * q); } c.closePath(); }
    else c.arc(0, 0, R);
  };
  if (bulletOutline != "off") { body(); c.lineWidth = size * 0.07; c.strokeStyle = ink(bulletOutline == "dark" ? BLACK : WHITE, 0.95); c.stroke(); }
  body(); c.fillStyle = rgb; c.fill();
  if (!kind || kind == 2) { c.lineWidth = size * 0.02; c.strokeStyle = ink(WHITE, 0.7); c.stroke(); }
  c.beginPath(); if (kind == 1) c.ellipse(0, 0, R * 1.7 * 0.58, R * 0.75 * 0.58); else c.arc(0, 0, R * (kind == 2 ? 0.62 : kind == 3 ? 0.5 : 0.55));
  c.fillStyle = WHITE; c.fill(); p.img = std::move(c.img); s = &p; return p;
}
}
void halo(Canvas& c, const Sprite& s, double x, double y, double r, double a) { Blend b = c.blend; double k = c.alpha; c.blend = Blend::Light; c.alpha = k * a; c.drawImage(s, x - r, y - r, r * 2, r * 2); c.alpha = k; c.blend = b; }
void halo(Canvas& c, int ci, double x, double y, double r, double a) { halo(c, sprites::soft(ci, r > 60 ? 128 : 64), x, y, r, a); }
