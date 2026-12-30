// The Harmonic Oscillator: a ball on two springs. Every bullet it fires hangs on a spring too: it flies out, stops, and
// comes back through the place it was fired from, all of them at the same moment. That is what harmonic means.
#include "game/bosses/kit.h"

namespace {
constexpr double SPRING = sq(TAU / 5.6), MIDDLE = H / 2, SOON = 1.4; // a bullet on this spring is back after 2.8 seconds. SOON: how long before that a dot shows where

void drawSpring(Canvas& c, double x0, double y0, double x1, double y1, int coils, double wide) {
  double dx = x1 - x0, dy = y1 - y0, l = len(dx, dy); if (!l) l = 1; double nx = -dy / l, ny = dx / l; int n = coils * 2; c.beginPath(); c.moveTo(x0, y0);
  for (int k = 1; k < n; k++) { double f = double(k) / n, s = k % 2 ? wide : -wide; c.lineTo(x0 + dx * f + nx * s, y0 + dy * f + ny * s); } c.lineTo(x1, y1); c.stroke();
}
void drawOrb(Canvas& c, double x, double y, int level, double t, double k = 1, bool hurt = false, double quiet = 1) { // quiet: how bright what surrounds the orb is
  halo(c, Hue::magenta, x, y, 110 * k, 0.5 * quiet);
  pen::glowing(c, [&] { for (int n = 0; n <= level; n++) pen::circle(c, x, y, (40 + 22 * std::sqrt(2 * n + 1)) * k * (1 + 0.04 * std::sin(t * 3 + n)), ink(PAL[Hue::pink], (0.5 - n * 0.06) * quiet), 2.2 * k); }); // a wave at level n has n + 1 bright rings
  c.fillStyle = c.radial(x - 10 * k, y - 10 * k, 3 * k, x, y, 34 * k, {{0, WHITE}, {0.5, hex(hurt ? 0xff8ab0 : 0xff3fb4)}, {1, hex(0x5a0f45)}}); c.dot(x, y, 34 * k); pen::word(c, str("|%d⟩", level), x, y + 6 * k, Font{Type::TextBold, 17 * k}, WHITE);
}

class Oscillator : public Fighter {
  double swing = 300, ph = 0, axis = 0.15, last = 1; int level = 2; // how far it swings, where in the swing it is, which way it swings

  Fire hung(Fire f, double k = SPRING) const { return onSpring(f, b.x, b.y, k); }
  void shell(int n, double v, double from, Fire f) const { volley::ring(b.x, b.y, n, v, f, from); }
  bool think(double dt) override {
    swing += ((phase >= 3 ? 520 : phase >= 2 ? 420 : 330) - swing) * damp(0.4, dt); ph += dt * 0.62 * speed(); axis += dt * 0.11; double s = std::cos(ph);
    b.x = W / 2 + std::cos(axis) * s * swing + std::sin(b.t * 23) * 2.5; // it never quite rests: the uncertainty principle
    b.y = MIDDLE + std::sin(axis) * s * swing * 0.7 + (phase >= 3 ? std::sin(2 * ph) * 170 : 0) + std::cos(b.t * 19) * 2.5;
    if (phase >= 2 && s * last < 0) aim(300, {.hue = Hue::white, .r = 6.5, .shape = Long}, 5, 0.5); last = s; return true; // driven at resonance: it fires each time it whips through the middle
  }

  // Where bullets are about to come back together, and in how many seconds. Worked out from the bullets themselves: on a spring
  // the distance follows r cos(wt) + v/w sin(wt), so it is zero again at wt = atan2(r, -v/w). Only real shells count (10 to 24 bullets):
  // the Travelling Wave fires three times from the same points at a cat that stands still, and that is no meeting
  struct Home { float x, y; int n; double in; };
  static vector<Home> homes() {
    vector<Home> all; for (int i = 0; i < bullets.n; i++) {
      const Bullet& m = bullets[i]; if (!m.spring) continue; double dx = m.x - m.cx, dy = m.y - m.cy, r = len(dx, dy), w = std::sqrt(m.spring), v = r > 0.5 ? (dx * m.vx + dy * m.vy) / r : len(m.vx, m.vy), in = std::atan2(r, -v / w) / w; if (in > m.life - 0.1) continue; in += most(0, m.delay);
      auto h = std::find_if(all.begin(), all.end(), [&](const Home& q) { return q.x == m.cx && q.y == m.cy; }); if (h == all.end()) all.push_back({m.cx, m.cy, 1, in}); else { h->n++; h->in = least(h->in, in); }
    } std::erase_if(all, [](const Home& h) { return h.n < 6 || h.in > SOON; }); return all;
  }
  static void drawHomes(Canvas& c) { // a dot, and a ring that closes on it in the last moment
    for (auto& h : homes()) { double k = 1 - h.in / SOON, a = least(1, k * 3); pen::spot(c, h.x, h.y, 8, ink(0x12091a, 0.75 * a)); pen::spot(c, h.x, h.y, 5, ink(WHITE, a)); warn::ring(c, h.x, h.y, 12 + 42 * (1 - k), PAL[Hue::pink], (0.4 + 0.6 * k) * a, {}, 2.4); }
  }

 public:
  Oscillator(Enemy& e) : Fighter(e, "oscillator") {
    b.y = MIDDLE; glows = false;
    move("breathe").fire = [this](double) { int k = int(at / 0.8); for (int j = 0; j < 20; j++) shot(b.x, b.y, j / 20.0 * TAU + k * 0.16, j % 2 ? 200 : 300, hung({.hue = j % 2 ? Hue::pink : Hue::magenta, .r = 6.5, .life = 8.4})); sfx("bossShot"); };
    move("ladder").fire = [this](double) { // one shell for every energy level
      level = std::min(phase >= 3 ? 6 : 5, level + 1); for (int n = 0; n <= level; n++) shell(10 + n * 2, 92 * std::sqrt(2 * n + 1), n * 0.4, hung({.hue = n % 2 ? Hue::violet : Hue::pink, .r = 6, .life = 7}));
      say(-110, str("E = (%d + ½) ℏω", level).c_str(), Hue::pink, 18, 1.4); sfx("bossShot");
    };
    move("wave").fire = [this](double) { // two strings of bullets, and a wave running along each
      const double K = sq(TAU / 2.4), w = std::sqrt(K), kx = TAU / 520, A = 115;
      for (int off : {-235, 235}) { double y = clamp(player.y + off, 90, H - 90); for (double x = 50; x < W - 40; x += 66) { double d = at - kx * x; volley::fire(x, y + A * std::sin(d), 0, A * w * std::cos(d), onSpring({.hue = Hue::violet, .r = 6.5, .life = 6.5, .delay = 0.55 * tele()}, x, y, K)); } } sfx("charge");
    };
    move("collapse").fire = [this](double) { double R = 300 + int(at / 1.3) % 3 * 80; for (int j = 0; j < 24; j++) { double a = j / 24.0 * TAU; volley::fire(b.x + std::cos(a) * R, b.y + std::sin(a) * R, 0, 0, hung({.hue = Hue::pink, .r = 6.5, .life = 5.5, .delay = 0.5 * tele()}, SPRING * 0.8)); } };
    move("coherent").fire = [this](double) { // every shot on the same spring: the packet keeps its shape and swings through the ball to the far side
      double a = toCat(), x = b.x + std::cos(a) * 330, y = b.y + std::sin(a) * 330; for (int j = 0; j < 26; j++) volley::fire(x + gauss() * 34, y + gauss() * 34, 0, 0, hung({.hue = j % 2 ? Hue::pink : Hue::white, .r = 6.5, .life = 8, .delay = 0.5 * tele()})); say(-110, "|α⟩", Hue::pink, 22, 1.2); sfx("charge");
    };
    move("anharmonic").fire = [this](double) { // the levels crowd together, and the top one breaks free
      for (int n = 0; n <= 4; n++) { bool free = n == 4; double v = (150 * std::sqrt(1 - sq(1 - (n + 1) / 6.0)) + 40) * (free ? 1.6 : 1); Fire f{.hue = free ? Hue::white : n % 2 ? Hue::violet : Hue::pink, .r = 6, .life = 7}; shell(12 + n * 2, v, n * 0.5, free ? f : hung(f)); } sfx("bossShot");
    };
  }
  vector<Vec> expects(double in) override { vector<Vec> v; for (auto& h : homes()) if (h.in <= in) v.push_back({h.x, h.y}); return v; }
  bool turning() const { return std::abs(std::cos(ph)) > 0.88; } // at either end of its swing it almost stops
  const char* window() override { return turning() ? "TURNING POINT" : nullptr; }
  void onDeath() override { for (int k = 0; k < 6; k++) fx::ring(b.x, b.y, 10, 120 + k * 70, 0.8 + k * 0.1, k % 2 ? Hue::pink : Hue::violet, 4); lastWords("Ground state reached. Permanently.", Hue::pink, -120); }

  void drawUnder(Canvas& c) override { // the potential well it lives in, with its energy levels. All of this only decorates, and its bullets fill the arena, so it stays faint
    double cs = std::cos(axis), sn = std::sin(axis), L = swing + 260; auto at_ = [&](double s, double v) { return Vec{W / 2 + cs * s + sn * (v - 140), MIDDLE + sn * s * 0.7 - cs * (v - 140)}; }; Rgb pink = PAL[Hue::pink];
    c.strokeStyle = ink(pink, 0.07); c.lineWidth = 2; c.beginPath(); for (int k = -30; k <= 30; k++) { double s = k / 30.0 * L; Vec p = at_(s, sq(s / L) * 260); if (k > -30) c.lineTo(p.x, p.y); else c.moveTo(p.x, p.y); } c.stroke();
    for (int n = 0; n <= 5; n++) { double v = (n + 0.5) / 6 * 260, s = std::sqrt(v / 260) * L; Vec p = at_(-s, v), q = at_(s, v); c.strokeStyle = ink(pink, n == std::min(5, level) ? 0.16 : 0.05); c.seg(p.x, p.y, q.x, q.y); }
  }
  void draw(Canvas& c) override {
    double cs = std::cos(axis), sn = std::sin(axis) * 0.7, L = swing + 260, s = std::cos(ph); Vec ends[] = {{W / 2 - cs * L, MIDDLE - sn * L}, {W / 2 + cs * L, MIDDLE + sn * L}};
    c.strokeStyle = ink(0xaaa0d7, 0.26); c.lineWidth = 2.5; for (Vec p : ends) drawSpring(c, p.x, p.y, b.x, b.y, 14, 12); for (Vec p : ends) { pen::spot(c, p.x, p.y, 12, hex(0x2a2140)); pen::circle(c, p.x, p.y, 12, ink(0xaaa0d7, 0.3), 2.5); }
    for (int d : {-1, 1}) warn::ring(c, W / 2 + cs * d * swing, MIDDLE + sn * d * swing, 62, WHITE, turning() && s * d > 0 ? 0.9 : 0.25, {5, 7}); // the turning points
    drawHomes(c); drawMove(c); drawOrb(c, b.x, b.y, level, b.t, 1, b.flash > 0, 0.35); if (turning()) halo(c, Hue::white, b.x, b.y, 90, 0.5);
  }
  void icon(Canvas& c, double t) override { double x = std::cos(t * 1.4) * 40; c.strokeStyle = ink(0xece7ff, 0.7); c.lineWidth = 2; drawSpring(c, -118, 0, x, 0, 8, 7); drawSpring(c, x, 0, 118, 0, 8, 7); drawOrb(c, x, 0, 2, t, 0.62); }
};
}
std::shared_ptr<Boss> bosses::oscillator(Enemy& e) { return std::make_shared<Oscillator>(e); }
