// The moving parts of the bosses' cats. Everything is on the 100 x 100 grid of all cats, eyes at (37, 53) and (63, 53), up
// is less. The sprites leave these parts out (they are the "bare" ones), and cats::draw puts them behind and over it, every
// picture anew. A design is a function that fills in a Live; the list of them is at the end.
#include "core/text.h"
#include "look/cats.h"

namespace cats {
namespace {
constexpr Rgb GOLD = hex(0xffcf4a), HOT = hex(0xff5a36), CYAN = hex(0x4cf2ff), PINK = hex(0xff7ad0), DARK = hex(0x0d0a18);
double step(double f, double a, double b) { double q = clamp((f - a) / (b - a), 0, 1); return q * q * (3 - 2 * q); }
void fill(Canvas& c, Paint p) { c.fillStyle = p; c.fill(); }
void line(Canvas& c, Paint p, double w) { c.strokeStyle = p; c.lineWidth = w; c.stroke(); }
void dot(Canvas& c, double x, double y, double r, Ink col) { c.fillStyle = col; c.dot(x, y, r); }
void box(Canvas& c, double x, double y, double w, double h, double r) { c.beginPath(); c.roundRect(x, y, w, h, r); }
template <class F> void both(F f) { f(-1.0); f(1.0); }
// a part that only turns or moves is painted once and kept
template <class F> void stamp(Canvas& c, const string& key, double x, double y, double size, double turn, F paint) {
  const Sprite& s = sprites::make("part:" + key, 96, 96, [&](Canvas& p) { p.join = Join::Round; p.cap = Cap::Round; p.scale(96 / size); p.translate(size / 2, size / 2); paint(p); }); c.save(); c.translate(x, y); if (turn) c.rotate(turn); c.drawImage(s, -size / 2, -size / 2, size, size); c.restore();
}
void lamp(Canvas& c, double x, double y, double r, Rgb col) { stamp(c, str("lamp%d-%d-%d", int(col.r), int(col.g), int(col.b)), x, y, r * 2, 0, [&](Canvas& p) { p.fillStyle = p.radial(0, 0, 0, 0, 0, r, {{0, ink(col)}, {1, ink(col, 0)}}); p.fillRect(-r, -r, 2 * r, 2 * r); }); }
void cog(Canvas& c, double r, int teeth, Ink col) { c.beginPath(); for (int k = 0; k < teeth * 4; k++) { double q = (k + 0.5) / (teeth * 4) * TAU, R = k % 4 < 2 ? r : r * 0.78; k ? c.lineTo(std::cos(q) * R, std::sin(q) * R) : c.moveTo(std::cos(q) * R, std::sin(q) * R); } c.closePath(); c.moveTo(r * 0.3, 0); c.arc(0, 0, r * 0.3); line(c, col, 1.6); }
void digits(Canvas& c, const string& t, double x, double y, double w, double h, double by, Ink col) { // like on a counter: each from seven bars
  static const char* BARS[] = {"abcdef", "bc", "abged", "abgcd", "fgbc", "afgcd", "afgedc", "abc", "abcdefg", "abcdfg"}; static constexpr double L[7][4] = {{0, 0, 1, 0}, {1, 0, 1, 0.5}, {1, 0.5, 1, 1}, {0, 1, 1, 1}, {0, 0.5, 0, 1}, {0, 0, 0, 0.5}, {0, 0.5, 1, 0.5}};
  c.beginPath(); for (size_t i = 0; i < t.size(); i++) for (const char* k = BARS[t[i] - '0']; *k; k++) { auto& l = L[*k - 'a']; double X = x + double(i) * by; c.moveTo(X + l[0] * w, y + l[1] * h); c.lineTo(X + l[2] * w, y + l[3] * h); } line(c, col, 1.3);
}
void spiral(Canvas& c, double x, double y, double r0, double r1, double a0, double a1, int n) { c.beginPath(); for (int k = 0; k <= n; k++) { double f = double(k) / n, q = mix(a0, a1, f), r = mix(r0, r1, f); k ? c.lineTo(x + std::cos(q) * r, y + std::sin(q) * r) : c.moveTo(x + std::cos(q) * r, y + std::sin(q) * r); } }
void eye(Canvas& c, double x, int f, Rgb rgb) {
  c.fillStyle = c.strokeStyle = hex(0xffffff); c.lineWidth = 3.4; c.beginPath();
  if (f == Open) { c.ellipse(x, 53, 6.2, 8.6); c.fill(); c.beginPath(); c.ellipse(x, 53, 2.1, 6.4); fill(c, mix(rgb, BLACK, 0.45)); return; }
  if (f == Blink) { c.moveTo(x - 6, 54); c.lineTo(x + 6, 54); } else if (f == Dead) { c.moveTo(x - 5.5, 48); c.lineTo(x + 5.5, 59); c.moveTo(x + 5.5, 48); c.lineTo(x - 5.5, 59); } else { c.moveTo(x - 6, 56); c.lineTo(x, 49); c.lineTo(x + 6, 56); } c.stroke();
}
void roundOutline(Canvas& c) { c.beginPath(); c.moveTo(26, 30); c.lineTo(22, 10); c.lineTo(40, 24); c.quadraticCurveTo(50, 21, 60, 24); c.lineTo(78, 10); c.lineTo(74, 30); c.bezierCurveTo(92, 44, 90, 84, 50, 84); c.bezierCurveTo(10, 84, 8, 44, 26, 30); c.closePath(); }

// Part: 0 back, 1 behind the cat, 2 over it
using Look = const Vec*;
Live observer() { // the eye follows your aim. With nothing to follow it glances about
  Live L; L.over = true; L.part = [](Canvas& c, int, Rgb, int face, double t, double, Look look) {
    if (face) return; Vec d; c.translate(50, 48); c.scale(0.88); c.translate(-50, -48);
    if (look) d = *look; else { double T = 1.7, k = std::floor(t / T); auto at = [](double j) { double a = luck(j, 1) * TAU, r = luck(j, 2) < 0.25 ? 0 : 1; return Vec{std::cos(a) * r, std::sin(a) * r}; }; Vec p = at(k - 1), q = at(k); double f = step(t / T - k, 0, 0.12); d = {mix(p.x, q.x, f), mix(p.y, q.y, f)}; }
    auto lid = [&] { c.beginPath(); c.ellipse(50, 50, 29, 19.5); }; c.save(); lid(); c.clip(); c.save(); c.translate(d.x * 11, d.y * 5.5);
    stamp(c, "iris", 50, 50, 37, t * 0.7, [](Canvas& p) { // the iris holds every phase
      for (int k = 0; k < 32; k++) { p.beginPath(); p.moveTo(0, 0); p.arc(0, 0, 16.5, k / 32.0 * TAU, (k + 1.1) / 32 * TAU); p.closePath(); fill(p, PAL[k]); }
      p.beginPath(); for (int k = 0; k < 28; k++) { double a = k / 28.0 * TAU, r = k % 2 ? 15 : 12; p.moveTo(std::cos(a) * 6, std::sin(a) * 6); p.lineTo(std::cos(a) * r, std::sin(a) * r); } line(p, ink(0x0c081e, 0.32), 1); p.beginPath(); p.arc(0, 0, 16.5); line(p, DARK, 2.6); });
    c.beginPath(); c.ellipse(50, 50, 4.6 + 1.6 * std::sin(t * 1.3), 13); fill(c, hex(0x05040b)); dot(c, 43.5, 42.5, 3.4, hex(0xffffff)); dot(c, 56.5, 58, 1.7, ink(0xffffff, 0.8)); c.restore();
    c.beginPath(); c.ellipse(50, 27, 34, 11); fill(c, ink(0x140828, 0.3)); c.restore(); lid(); line(c, PINK, 3.6); };
  return L;
}
Live laplace() { // the clock runs on, and now and then it takes a few seconds back, as its boss does
  Live L; L.over = true; L.fit[0] = 0.86; L.fit[2] = 90; L.part = [](Canvas& c, int, Rgb, int, double t, double, Look) {
    double k = std::floor(t / 11), f = t - k * 11, w = k * 4.5 + least(f, 9.5) - 5 * step(f, 9.5, 11), tick = std::floor(w * 2) + step(w * 2 - std::floor(w * 2), 0, 0.3); auto hand = [&](double a, double r0, double r1, Rgb col, double wd) { c.beginPath(); c.moveTo(50 + std::cos(a) * r0, 61 + std::sin(a) * r0); c.lineTo(50 + std::cos(a) * r1, 61 + std::sin(a) * r1); line(c, col, wd); };
    struct { double x, y, r; int n; double d; } works[] = {{39.6, 68.2, 11, 10, 1}, {65, 63, 8, 8, -1.25}}; for (auto& g : works) stamp(c, str("cog%g", g.r), g.x, g.y, g.r * 2 + 3, w * 0.8 * g.d, [&](Canvas& p) { cog(p, g.r, g.n, ink(GOLD, 0.3)); }); // the works, seen through the dial
    hand(2.473 + w * TAU / 60, 0, 12.1, hex(0xffffff), 3.6); hand(0.55 + w * TAU / 7, 0, 18.2, hex(0xffffff), 2.4); hand(1.28 + tick * TAU / 12, -4.6, 16.2, hex(0xff5a4a), 1.1); dot(c, 50, 61, 3.2, GOLD); };
  return L;
}
Live maxwell() {
  Live L; L.behind = L.over = true; L.fit[0] = 0.89; L.fit[2] = 58; L.part = [](Canvas& c, int part, Rgb, int, double t, double, Look) {
    if (part == 1) { // the tail swishes
      double s = std::sin(t * 3.1) * 0.75 + std::sin(t * 5.3) * 0.25, a = 7 + s * 6, b = 66 + s * 1.5; c.beginPath(); c.moveTo(26, 81); c.bezierCurveTo(1 - s * 5, 96, -1 - s * 7, 78, a, b); line(c, HOT, 4); c.translate(a, b); c.rotate(s * 0.75); c.beginPath(); c.poly({{3, -12}, {-7, 1}, {7, 3}}); fill(c, HOT); return;
    } // fast molecules on the hot side, slow ones on the cold side
    static constexpr double FAST[4][3] = {{25, 62, 4}, {23.5, 75, 3}, {31, 70.5, 3.6}, {28.5, 43.5, 1.6}}, SLOW[4][2] = {{76, 62}, {70, 76}, {77, 73}, {67, 70}};
    for (int k = 0; k < 4; k++) { auto at = [&](double q) { return Vec{FAST[k][0] + FAST[k][2] * std::sin(q * (9 + k * 1.7) + k * 2), FAST[k][1] + FAST[k][2] * std::sin(q * (11.3 - k * 1.3) + k)}; }; Vec a = at(t), b = at(t - 0.09); c.beginPath(); c.moveTo(b.x, b.y); c.lineTo(a.x, a.y); line(c, ink(0xffd678, 0.6), 2.2); dot(c, a.x, a.y, 2.3, hex(0xfff3c4)); }
    for (int k = 0; k < 4; k++) { double q = t * 0.8 + k * 1.9; dot(c, SLOW[k][0] + 2 * std::sin(q), SLOW[k][1] + 2 * std::cos(q * 1.3), 2.1, hex(0xd4f0ff)); } };
  return L;
}
Live die() { // it rolls, and every cat lands on its own number. The eyes are the middle row, shut for a one
  Live L; L.over = L.sways = true; L.sway = [](double t, double id, double out[3]) { double f = std::fmod(t, 2.6); if (f > 0.6) return false; double q = f / 0.6; out[0] = 0; out[1] = -3 * std::sin(q * PI); out[2] = 0.2 * std::sin(q * TAU) * (luck(id, std::floor(t / 2.6)) < 0.5 ? -1 : 1); return true; };
  L.part = [](Canvas& c, int, Rgb rgb, int face, double t, double id, Look) {
    double k = std::floor(t / 2.6), f = t - k * 2.6; int n = 1 + int(6 * luck(id * 7 + 1, f < 0.55 ? k * 40 + 1000 + std::floor(f / 0.075) : k)), e = n == 1 && !face ? int(Blink) : face; static constexpr double PIPS[4][3] = {{32, 40.5, 4}, {68, 72.5, 4}, {68, 40.5, 6}, {32, 72.5, 6}};
    for (auto& p : PIPS) if (n >= p[2]) dot(c, p[0], p[1], 3.7, hex(0xf1edff)); eye(c, 36, e, rgb); eye(c, 64, e, rgb); dot(c, 50, 63.6, n % 2 ? 4 : 2.2, hex(0xff3b55)); };
  return L;
}
Live slit() { // one electron at a time: out of the gun, through both slits, and one spot on the screen. The spots add up to fringes
  Live L; L.over = true; L.fit[0] = 0.82; L.fit[2] = 90; L.part = [](Canvas& c, int, Rgb, int, double t, double id, Look) {
    double T = 1.5, k = std::floor(t / T), f = t / T - k; auto P = [](double j) { return std::exp(-j * j / 7); }; auto hit = [&](double q) { double u = luck(id + 3, q) * 4.69; int j = -4; while (j < 4 && (u -= P(j)) > 0) j++; return j; }; const Rgb PALE = hex(0xbefaff), white = hex(0xffffff);
    for (int j = -4; j <= 4; j++) { double e = std::abs(j) > 3 ? 1.9 : 2.4; c.fillStyle = ink(PALE, 0.2 + 0.8 * P(j)); c.fillRect(50 + j * 7.4 - (j < 0 ? e : 2.4), 74.5, e + 2.4, 5.4); }
    auto spot = [&](double q, double age) { double g = 1 - age / 0.95, X = 50 + hit(q) * 7.4; if (g <= 0) return; double was = c.alpha; c.alpha *= g; lamp(c, X, 76.5, 8, PALE); dot(c, X, 76.8, 2.8, white); c.alpha = was; }; if (f > 0.68) spot(k, (f - 0.68) * T); spot(k - 1, (f + 0.32) * T);
    if (f < 0.2) { double y = mix(28, 38, f / 0.2); lamp(c, 50, y, 9, CYAN); dot(c, 50, y, 2.6, white); }
    else if (f < 0.42) { double q = (f - 0.2) / 0.22; both([&](double s) { double X = 50 + s * 13 * q, Y = mix(38, 50, q); lamp(c, X, Y, 7, CYAN); dot(c, X, Y, 1.9, ink(0xffffff, 0.75)); }); }
    else if (f < 0.68) { double q = (f - 0.42) / 0.26; for (double e : {37.0, 63.0}) for (double d : {0.0, 5.0}) if (double r = 3 + q * 16 - d; r > 1) { c.beginPath(); c.arc(e, 60, r, PI * 0.2, PI * 0.8); line(c, ink(0xa0f8ff, 0.9 * (1 - q * 0.6)), 1.6); } } };
  return L;
}
Live threebody() { // two suns chase each other round the figure-eight orbit, a third of a turn apart. The third sun is the cat
  Live L; L.back = L.behind = true; L.fit[0] = 0.72; L.fit[2] = 88; L.part = [](Canvas& c, int part, Rgb, int, double t, double, Look) {
    if (part == 1) { c.beginPath(); for (int k = 0; k < 22; k++) { double a = k / 22.0 * TAU + 0.07, r = least(32 / std::fabs(std::cos(a)), 25 / std::fabs(std::sin(a))) + (k % 2 ? 11 : 18) + 3 * std::sin(t * 4 + k * 2.4); c.moveTo(50 + std::cos(a - 0.09) * 34, 57 + std::sin(a - 0.09) * 34); c.lineTo(50 + std::cos(a) * r, 57 + std::sin(a) * r); c.lineTo(50 + std::cos(a + 0.09) * 34, 57 + std::sin(a + 0.09) * 34); c.closePath(); } fill(c, hex(0xffb02e)); return; }
    auto orbit = [](double q) { return Vec{50 + 45 * std::sin(q), 44 + 40 * std::sin(q) * std::cos(q)}; }; c.beginPath(); for (int k = 0; k <= 48; k++) { Vec p = orbit(k / 48.0 * TAU); k ? c.lineTo(p.x, p.y) : c.moveTo(p.x, p.y); } line(c, ink(WHITE, 0.5), 1.5);
    static constexpr Rgb SUNS[2][2] = {{hex(0xf4fbff), hex(0x6cb8ff)}, {hex(0xffe0c0), hex(0xff5230)}}; // light and colour
    for (int i = 0; i < 2; i++) { Vec p = orbit(t * TAU / 6.5 + i * TAU / 3); stamp(c, str("sun%d", i), p.x, p.y, 40, 0, [&](Canvas& s) {
      Rgb hot = SUNS[i][0], col = SUNS[i][1]; s.fillStyle = s.radial(0, 0, 0, 0, 0, 17, {{0, ink(col, 0.75)}, {1, ink(col, 0)}}); s.fillRect(-17, -17, 34, 34); s.beginPath(); for (int k = 0; k < 12; k++) { double u = (k + 0.5) / 12 * TAU, r = k % 2 ? 14 : 16; s.moveTo(std::cos(u) * 10, std::sin(u) * 10); s.lineTo(std::cos(u) * r, std::sin(u) * r); } line(s, col, 1.5);
      s.beginPath(); s.moveTo(-9, -4); s.lineTo(-9.5, -15); s.lineTo(-2.5, -9.7); s.lineTo(2.5, -9.7); s.lineTo(9.5, -15); s.lineTo(9, -4); s.arc(0, 0, 10.4, -0.4, PI + 0.4); s.closePath(); fill(s, s.radial(-3, -3, 0, 0, 0, 12, {{0, hex(0xffffff)}, {0.4, hot}, {1, col}}));
      for (double e : {-3.8, 3.8}) { s.beginPath(); s.ellipse(e, 0, 1.6, 2.6); fill(s, hex(0x1a0f1e)); } s.beginPath(); s.moveTo(-2, 4); s.quadraticCurveTo(0, 6, 2, 4); line(s, hex(0x1a0f1e), 1); }); } };
  return L;
}
int energy(double t) { static constexpr int N[] = {0, 1, 2, 3, 2, 1}; return N[int(std::floor(most(0, t) / 4)) % 6]; } // the oscillator swings between its springs, wider in a higher state, and it is never quite still in the lowest one
double swing(double t) { auto w = [](int n) { return std::sqrt(2 * n + 1) * 3.1; }; return std::sin(t * 3.6) * mix(w(energy(t - 4)), w(energy(t)), step(std::fmod(most(0, t), 4), 0, 0.6)); }
Live oscillator() {
  Live L; L.back = L.behind = L.over = L.sways = true; L.fit[0] = 0.68; L.fit[2] = 62; L.sway = [](double t, double, double out[3]) { out[0] = swing(t); out[1] = out[2] = 0; return true; };
  L.part = [](Canvas& c, int part, Rgb, int, double t, double, Look) {
    if (part == 0) { // its energy levels, lit up to the state it is in, and the springs
      double d = swing(t); int n = energy(t), i = 0; for (double r : {31.0, 36.5, 42.0}) { c.beginPath(); c.arc(50, 54, r); line(c, ink(0xe45aff, i++ < n ? 0.85 : 0.22), 1.7); }
      both([&](double s) { auto X = [&](double q) { return 50 + s * q; }; double end = 23 + s * d, p = (42.6 - 2.8 - end) / 7; auto spring = [&] { c.beginPath(); c.moveTo(X(46), 57); c.lineTo(X(44), 57); for (int k = 0; k < 8; k++) c.lineTo(X(42.6 - k * p), 57 + (k % 2 ? 4.4 : -4.4)); c.lineTo(X(end), 57); }; spring(); line(c, hex(0x2a0c34), 4.4); line(c, WHITE, 1.9); box(c, s < 0 ? 1.5 : 95, 43, 3.5, 28, 1); fill(c, hex(0x8f86b8)); line(c, WHITE, 1); }); }
    else if (part == 1) for (auto [back, a] : {std::pair{0.14, 0.45}, {0.26, 0.25}}) { c.save(); c.translate((swing(t - back) - swing(t)) * 1.5, 0); roundOutline(c); line(c, ink(0xff78e6, a), 2.4); c.restore(); } // where it just was
    else { int n = energy(t); c.beginPath(); c.moveTo(43.5, 28); c.lineTo(43.5, 38.5); c.moveTo(55, 28); c.lineTo(58, 33.2); c.lineTo(55, 38.5); line(c, hex(0xffffff), 1.9); digits(c, std::to_string(n), n == 1 ? 45.8 : 47.2, 29.8, 4.2, 7.6, 0, hex(0xffffff)); } }; // the state |n⟩, and which one
  return L;
}
Live cyclotron() { // a proton spirals out from behind it, always at the same number of turns a second, and leaves. Then the next one
  Live L; L.behind = true; L.fit[0] = 0.84; L.fit[2] = 54; L.part = [](Canvas& c, int, Rgb, int, double t, double, Look) {
    double f = fract(t / 2.6), a1 = 5.62 + f * TAU * 3, r1 = 34 + 18 * f, back = least(3.42, f * TAU * 3), r0 = r1 - 18 * back / (TAU * 3), end = 1 - step(f, 0.9, 1), X = 50 + std::cos(a1) * r1, Y = 56 + std::sin(a1) * r1;
    for (auto [q, al] : {std::pair{1.0, 0.35}, {0.6, 0.35}, {0.3, 0.6}}) { spiral(c, 50, 56, mix(r1, r0, q), r1, a1 - back * q, a1, 26); line(c, ink(0x4cc8ff, 0.35 * al * end), 4.5); line(c, ink(0xbfeaff, al * end), 2); } c.alpha *= end; lamp(c, X, Y, 11, hex(0x8fdcff)); dot(c, X, Y, 4, hex(0xffffff)); };
  return L;
}
constexpr double PAIR = 2.3;                                       // seconds for one pair of particles
Live bell() {
  Live L; L.behind = L.over = true; L.fit[0] = 0.86; L.fit[2] = 86; L.part = [](Canvas& c, int part, Rgb, int, double t, double id, Look) {
    int k = int(t / PAIR); double f = t / PAIR - k; constexpr Rgb ROSE = hex(0xff60c8); const Rgb white = hex(0xffffff);
    if (part == 1) { // the shackle: once all four pairs of settings are tested it springs open, and the cat shuts it again
      double up = k % 4 == 3 ? step(f, 0.66, 0.74) * (1 - step(f, 0.93, 1)) : 0; c.translate(66, 30 - 7 * up); c.rotate(0.3 * up); c.translate(-66, -30); c.beginPath(); c.moveTo(34, 36); c.lineTo(34, 13); c.bezierCurveTo(34, -9, 66, -9, 66, 13); c.lineTo(66, 36); line(c, ROSE, 10); line(c, hex(0x4a2a6e), 6); line(c, hex(0xe9d4ff), 1.8); return;
    } // the two detectors turn to new angles, a pair of particles flies out, and each one lights up + or -
    auto set = [](int j, int s) { static constexpr double A[2][2] = {{-2.3, -1.2}, {-0.95, -2.1}}; return A[s][s ? (j >> 1) & 1 : j & 1]; }; bool done = f > 0.6, plus = luck(id + 11, k) < 0.5, same = luck(id + 12, k) < std::pow(std::sin((set(k, 0) - set(k, 1)) / 2), 2); int n = k % 4; // a singlet: opposite results at equal angles
    for (int i = 0; i < 4; i++) { box(c, 30.5 + i * 10.3, 73.5, 7.8, 4.6, 1.4); fill(c, i < n || (i == n && done) ? ink(0xffd0ee) : ink(0xffffff, 0.18)); } // the pairs of settings tested so far
    for (int s = 0; s < 2; s++) {
      double a = s ? 91 : 9, q = mix(set(k + 3, s), set(k, s), step(f, 0, 0.2)); Rgb col = s ? ROSE : CYAN; bool p = s && !same ? !plus : plus; c.beginPath(); c.arc(a, 77, 14); fill(c, hex(0x140c24)); line(c, col, 3); if (f > 0.6 && f < 0.75) { c.beginPath(); c.arc(a, 77, 14); fill(c, ink(0xffffff, 0.28)); }
      for (bool m : {true, false}) { c.beginPath(); c.arc(a, 77, 9, PI * (m ? 1.05 : 1.55), PI * (m ? 1.5 : 1.95)); line(c, done && p == m ? ink(col) : ink(WHITE, 0.3), 3); } c.beginPath(); c.moveTo(a, 79); c.lineTo(a + std::cos(q) * 10, 79 + std::sin(q) * 10); line(c, white, 2.2); dot(c, a, 79, 2.4, white);
      if (f > 0.28 && f < 0.6) { double u = 0.5 + (s ? 1 : -1) * 0.5 * (f - 0.28) / 0.32, v = 1 - u, X = v * v * 10 + 2 * u * v * 50 + u * u * 90, Y = v * v * 88 + 2 * u * v * 106 + u * u * 88; lamp(c, X, Y, 8, hex(0xffbef0)); dot(c, X, Y, 2.8, white); }
    } };
  return L;
}
Live apparatus() { // time comes in pairs of turns, and the atom decays in one of the two: which one is up to chance, and different for every cat
  Live L; L.behind = L.over = true; L.fit[0] = 0.8; L.fit[1] = 51; L.fit[2] = 95; L.part = [](Canvas& c, int part, Rgb, int, double t, double id, Look) {
    int k = int(t / 1.8), b = k >> 1, w = luck(id + 5, b) < 0.5 ? 0 : 1; double f = t / 1.8 - k; bool hit = (k & 1) == w; const Rgb WOOD = hex(0xc48e55);
    if (part == 1) { // the hammer falls, and stops just short of the glass
      double q = hit ? 0.24 * step(f, 0.3, 0.46) - 0.36 * step(f, 0.46, 0.53) + 0.12 * step(f, 0.78, 1) + (f > 0.53 && f < 0.7 ? 0.015 * std::sin(f * 110) : 0) : 0; c.translate(90, 44); c.rotate(q); c.beginPath(); c.moveTo(0, 0); c.lineTo(-6, -47); line(c, hex(0x4a2f14), 7.5); line(c, WOOD, 4.4); c.translate(-7.5, -50); c.rotate(-0.14); box(c, -15, -8, 28, 15, 2.5); fill(c, hex(0x8f98b8)); line(c, WHITE, 2); c.fillStyle = ink(0xffffff, 0.35); c.fillRect(-12, -5.5, 22, 3); return;
    }
    int n = 42 + b + ((k & 1) > w || (hit && f > 0.3) ? 1 : 0); double q = -2.6 + 0.07 * std::sin(t * 23) + (hit && f > 0.3 ? 2.1 * std::exp(-(f - 0.3) * 4.5) : 0); c.beginPath(); c.moveTo(50, 45.4); c.lineTo(50 + std::cos(q) * 10, 45.4 + std::sin(q) * 10); line(c, hex(0xd0182a), 1.8); dot(c, 50, 45.4, 1.6, hex(0x2a2140)); // the meter's needle jumps at every decay, and the counter counts it
    digits(c, str("%04d", n % 10000), 38.4, 70.6, 3.8, 6.2, 6.4, hex(0x8cffb0)); if (hit && f > 0.14 && f < 0.32) { double X = mix(-1, 22, (f - 0.14) / 0.18); lamp(c, X, 71.5, 9, hex(0xbeff78)); dot(c, X, 71.5, 2.6, hex(0xffffff)); }
    static constexpr double BUBBLES[5][3] = {{43, 17, 2.6}, {55, 21, 2}, {51, 14, 1.4}, {58, 15, 1.3}, {47, 24, 1.5}}; for (int j = 0; j < 5; j++) { double u = fract(t * (0.22 + j * 0.03) + j * 0.37), a = BUBBLES[j][0], y = 25.5 - u * 14; a += std::sin(t * 2.4 + j * 2) * 1.6 + (50 - a) * most(0, (y - 18) / 9); dot(c, a, y, BUBBLES[j][2] * least(1, (1 - u) * 6, u * 6), hex(0xd4ffdc)); } }; // it simmers
  return L;
}
}
const Live* live(const string& skin) {
  static const std::unordered_map<string, Live> all = {{"observer", observer()}, {"laplace", laplace()}, {"maxwell", maxwell()}, {"die", die()}, {"slit", slit()}, {"threebody", threebody()}, {"oscillator", oscillator()}, {"cyclotron", cyclotron()}, {"bell", bell()}, {"apparatus", apparatus()}};
  auto it = all.find(skin); return it == all.end() ? nullptr : &it->second;
}
}
