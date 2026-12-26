#include "look/cats.h"
#include "draw/soft.h"
#include "look/art.h"

namespace cats {
string skin = "classic"; bool calm = false;
void load() { art::load("looks/cats.art", "cat"); }

static u32 nameOf(const string& skin) { u32 h = 0x811c9dc5; for (char c : skin) h = (h ^ u8(c)) * 0x01000193; return h & 0xffffff; }
const Sprite& sprite(int hue, int face, const string& skin, double units, bool bare) {
  // sizes in steps of a quarter: a cat is at most a quarter larger than it has to be, and zooming doesn't paint a new one all the time
  double px = units * sprites::zoom; int step = 0; double size = 24; while (size < px && step < 14) { size *= 1.25; step++; }
  u64 key = 5ull << 56 | u64(nameOf(skin)) << 24 | u64(hue) << 16 | u64(step) << 8 | u64(face) << 1 | u64(bare); Sprite& s = sprites::slot(key); if (s.w()) return s;
  int n = int(size); SoftCanvas c(n, n); c.scale(n / 192.0, n / 192.0);
  const art::Drawing* d = art::find("cat:" + skin + (bare ? " bare" : " ") + std::to_string(face)); if (!d) d = art::find("cat:classic " + std::to_string(face));
  if (d) d->draw(c, TONES[hue]);
  s.img = std::move(c.img); return s;
}
Idle idle(double t, double id) {
  double T = 3.6 + luck(id, 1) * 1.8, u = t + luck(id, 2) * T, k = std::floor(u / T), f = u - k * T, l = luck(id + 9, k), q = (f - 1.5) / 0.9;
  return {f < 0.13 || (l < 0.3 && f > 0.27 && f < 0.4), l > 0.6 && q > 0 && q < 1 ? (l > 0.8 ? 0.17 : -0.17) * least(1, 4 * q, 4 * (1 - q)) : 0, 0.022 * std::sin(t * 2.4 + id * 1.7)};
}
void draw(Canvas& c, int hue, int face, double x, double y, double s, double t, double id, const Vec* look, const string& skin) {
  const Live* L = live(skin);
  if (t < 0 || calm) { c.drawImage(sprite(hue, face, skin, s), x - s / 2, y - s * 0.52, s, s); return; }
  Idle i = idle(t, id); if (i.blink && !face) face = Blink;
  c.save();
  if (!L) { // it stands on its feet: turn and stretch it from there
    c.translate(x, y + s * 0.3); c.rotate(i.tilt); c.scale(1 - i.breath * 0.6, 1 + i.breath); c.drawImage(sprite(hue, face, skin, s), -s / 2, -s * 0.82, s, s); c.restore(); return;
  }
  Rgb rgb = PAL[hue]; c.translate(x, y - s * 0.02); c.scale(s / 100, s / 100); c.translate(-50, -52); c.join = Join::Round; c.cap = Cap::Round;
  auto part = [&](int k) { c.save(); if (k) { c.translate(L->fit[1], L->fit[2]); c.scale(L->fit[0], L->fit[0]); c.translate(-L->fit[1], -L->fit[2]); } L->part(c, k, rgb, face, t, id, look); c.restore(); };
  if (L->back) part(0);
  double w[3]; if (L->sways && L->sway(t, id, w)) { c.translate(50 + w[0], 54 + w[1]); c.rotate(w[2]); c.translate(-50, -54); }
  if (L->behind) part(1);
  c.drawImage(sprite(hue, face, skin, s, true), 0, 2, 100, 100);
  if (L->over) part(2);
  c.restore();
}
void outline(Canvas& c) {
  c.beginPath(); c.moveTo(24, 82); c.quadraticCurveTo(18, 82, 18, 74); c.lineTo(18, 40); c.lineTo(24, 12); c.lineTo(40, 30); c.lineTo(60, 30);
  c.lineTo(76, 12); c.lineTo(82, 40); c.lineTo(82, 74); c.quadraticCurveTo(82, 82, 74, 82); c.closePath();
}
void face(Canvas& c, Rgb rgb, int f) {
  c.fillStyle = WHITE; c.strokeStyle = WHITE; c.lineWidth = 3.4; c.beginPath();
  if (f == Open) { for (double ex : {37.0, 63.0}) { c.beginPath(); c.ellipse(ex, 53, 6.2, 8.6); c.fillStyle = WHITE; c.fill(); c.beginPath(); c.ellipse(ex, 53, 2.1, 6.4); c.fillStyle = mix(rgb, BLACK, 0.45); c.fill(); } }
  else if (f == Blink) { c.moveTo(31, 54); c.lineTo(43, 54); c.moveTo(57, 54); c.lineTo(69, 54); c.stroke(); }
  else if (f == Dead) { for (double ex : {37.0, 63.0}) { c.moveTo(ex - 5.5, 48); c.lineTo(ex + 5.5, 59); c.moveTo(ex + 5.5, 48); c.lineTo(ex - 5.5, 59); } c.stroke(); }
  else { for (double ex : {37.0, 63.0}) { c.moveTo(ex - 6, 56); c.lineTo(ex, 49); c.lineTo(ex + 6, 56); } c.stroke(); }
  c.beginPath(); c.poly({{47, 63}, {53, 63}, {50, 66.5}}); c.fillStyle = rgb; c.fill();
  c.beginPath(); c.moveTo(50, 66.5); c.quadraticCurveTo(46, 71, 42.5, 69); c.moveTo(50, 66.5); c.quadraticCurveTo(54, 71, 57.5, 69); c.strokeStyle = ink(rgb, 0.9); c.lineWidth = 2; c.stroke();
}
}
