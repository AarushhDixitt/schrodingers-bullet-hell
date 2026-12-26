// The Double Slit: an electron gun behind a wall with slits. Everything below the wall is an interference pattern: bright
// lanes full of bullets, and dark lanes that are safe. Aim straight at a slit and you know the way, so the pattern is gone.
#include "game/bosses/kit.h"

namespace {
// How bright it is in direction `angle` behind n slits, `apart` from each other and `wide` each, for light of that wavelength
double brightness(double angle, double apart, double wavelength, int n, double wide) {
  double s = std::sin(angle), p = PI * apart * s / wavelength, q = PI * wide * s / wavelength, sp = std::sin(p);
  return (std::abs(sp) < 1e-4 ? 1 : sq(std::sin(n * p) / (n * sp))) * (std::abs(q) < 1e-4 ? 1 : sq(std::sin(q) / q));
}
void drawGun(Canvas& c, double x, double y, double k, double t, bool hurt) {
  c.save(); c.translate(x, y); c.scale(k); halo(c, Hue::cyan, 0, 20, 110, 0.45);
  c.fillStyle = c.linear(-50, 0, 50, 0, {{0, hex(0x1b2a3a)}, {0.5, hex(0x4d6b86)}, {1, hex(0x1b2a3a)}}); c.beginPath(); c.roundRect(-46, -60, 92, 96, 10); c.fill(); c.strokeStyle = PAL[hurt ? Hue::red : Hue::cyan]; c.lineWidth = 2.5; c.stroke();
  c.strokeStyle = ink(PAL[Hue::gold], 0.75); c.lineWidth = 3; for (int i = 0; i < 5; i++) { c.beginPath(); c.ellipse(0, -44 + i * 15, 50, 5, 0, 0, PI); c.stroke(); } // its coil
  c.fillStyle = hex(0x0b1220); c.beginPath(); c.poly({{-24, 36}, {24, 36}, {12, 58}, {-12, 58}}); c.fill(); pen::fainter(c, 0.6 + 0.4 * std::sin(t * 12), [&] { pen::spot(c, 0, 58, 7, WHITE); });
  pen::word(c, "e⁻", 0, -8, Font{Type::TextBold, 15}, hex(0xd6f6ff)); c.restore();
}

class Slit : public Fighter {
  double wallY = 270, wallTo = 270, apart = 170, wave = 64; int slits = 2, watched = -1; bool single = false, told = false, asWave = true, decided = false; // wave: the wavelength
  vector<Vec> dots;                                              // where bullets have reached the screen at the bottom

  vector<double> places() const { if (single) return {b.x}; vector<double> v; for (int k = 0; k < slits; k++) v.push_back(b.x + (k - (slits - 1) / 2.0) * apart); return v; }
  double swing(double later) const { return W / 2 + std::sin((b.t + later) * (phase >= 3 ? 0.42 : 0.28)) * 520; } // where the gun and its slits are, or will be
  double nearestTo(double x) const { double best = 1e9; for (double s : places()) if (std::abs(s - x) < std::abs(best - x)) best = s; return best; }
  double pattern(double angle) const { return brightness(angle, apart, wave, slits, 46); }
  static double pattern1(double angle, double w) { return brightness(angle, 1, w, 1, 120); }
  void fringes(double v, int hue) const { for (int j = 0; j < 96; j++) { double a = -1.25 + 2.5 * j / 95; if (pattern(a) > 0.55) shot(b.x, wallY + 18, PI / 2 + a, v, {.hue = hue, .r = 6, .life = 8}); } }
  void clumps(double v, double wide) const { for (double s : places()) for (int k = 0; k < 7; k++) shot(s, wallY + 18, PI / 2 + gauss() * wide, v, {.hue = Hue::white, .r = 6.5, .shape = Long, .life = 8}); }
  template <class F> void rays(Canvas& c, Rgb col, double k, double from, F light) const { // faint rays: the pattern that is about to be fired
    pen::glowing(c, [&] { c.lineWidth = 3; for (int j = 0; j < 72; j++) { double a = -1.25 + 2.5 * j / 71, I = light(a); if (I < from) continue; c.strokeStyle = ink(col, k * I); c.seg(b.x, wallY + 18, b.x + std::cos(PI / 2 + a) * 1500, wallY + 18 + std::sin(PI / 2 + a) * 1500); } });
  }

  // The wall is solid. Only shots that go through a slit reach the gun: the slit bends them toward it
  void filter(double dt) {
    for (auto& s : shots) {
      if (s.y >= wallY + 16 || s.y - s.vy * dt < wallY + 16) continue;
      if (std::abs(s.x - nearestTo(s.x)) < 42) { double v = len(s.vx, s.vy), a = std::atan2(b.y - s.y, b.x - s.x); s.vx = float(std::cos(a) * v); s.vy = float(std::sin(a) * v); continue; }
      s.life = 0; fx::sparks(s.x, wallY + 18, 2, 140, s.hue, PI / 2, 1.4, 0.2); if (rnd() < 0.05) fx::text(s.x, wallY + 36, "blocked", Hue::dim, {.size = 10, .life = 0.4});
    }
  }
  bool think(double dt) override {
    filter(dt);
    if (phase >= 2 && slits == 2) { slits = 3; apart = 150; banner("DIFFRACTION GRATING", "Three slits now. Narrower bright lanes, and fainter ones in between.", 1.8); }
    if (phase >= 3) wallTo = 400; wallY += (wallTo - wallY) * damp(0.8, dt);
    b.x = swing(0); b.y = wallY - 140; wave = 64 + 18 * std::sin(b.t * 0.55);
    int was = watched; watched = -1; if (!player.dead && phase < 3) { auto S = places(); for (int k = 0; k < int(S.size()); k++) if (watched < 0 && std::abs(angDiff(player.aim, std::atan2(wallY - player.y, S[size_t(k)] - player.x))) < 0.075) watched = k; } // is the cat aiming straight at a slit?
    if (watched >= 0 && was < 0) { sfx("window"); if (!told) { told = true; game.bossLine("You are watching a slit. Which-path information destroys the pattern, and your shots get through."); } }
    for (int i = 0; i < bullets.n && dots.size() < 450; i++) { Bullet& s = bullets[i]; if (s.y > H - 30 && s.y - s.vy * s.pace * dt <= H - 30) dots.push_back({s.x, rnd(2, 26)}); } // the screen fills in
    return true;
  }

 public:
  Slit(Enemy& e) : Fighter(e, "slit") {
    b.y = 130; glows = false; dots.reserve(450);
    auto& f = move("fringes"); f.fire = [this](double) { if (watched >= 0) clumps(230, 0.11); else fringes(240, Hue::cyan); sfx("bossShot"); };
    f.draw = [this](Canvas& c) { if (watched < 0) rays(c, PAL[Hue::cyan], 0.07, 0.2, [&](double a) { return pattern(a); }); };
    move("huygens").fire = [this](double) { for (double s : places()) for (int k = 0; k <= 16; k++) shot(s, wallY + 18, PI * 0.06 + k / 16.0 * PI * 0.88, 170, {.hue = Hue::ice, .r = 6.5, .life = 8}); };
    auto& d = move("diffract"); d.start = [this] { single = true; }; d.end = [this] { single = false; };
    d.fire = [this](double) { for (int k = 0; k < 3; k++) { double a = 0; for (int n = 0; n < 30; n++) { a = rnd(-1.2, 1.2); if (rnd() < pattern1(a, wave)) break; } shot(b.x, wallY + 18, PI / 2 + a, 260, {.hue = Hue::cyan, .r = 6, .life = 8}); } };
    d.draw = [this](Canvas& c) { rays(c, PAL[Hue::cyan], 0.07, 0.2, [&](double a) { return pattern1(a, wave); }); };
    move("photons").fire = [this](double) { aimFrom(nearestTo(game.target.x), wallY + 18, 330, {.hue = Hue::white, .r = 6.5, .shape = Long}, 3, 0.16); sfx("eshot"); };

    auto& p = move("pairs"); p.start = [this] { auto S = places(); bosses::linkedPair(S.front(), wallY + 80, S.back(), wallY + 80, std::atan2(wallY + 80 - game.target.y, S.front() - game.target.x)); };
    p.fire = [this](double) { auto S = places(); for (double s : {S.front(), S.back()}) aimFrom(s, wallY + 18, 300, {.hue = Hue::pink, .r = 6.5, .shape = Long}); };

    auto& e2 = move("eraser"); // until it decides, both possible patterns are shown
    e2.start = [this] { asWave = chance(0.5); decided = false; };
    e2.tick = [this](double, double) { if (!decided && at > 1.4 * tele()) { decided = true; game.bossLine(asWave ? "It chose: a wave." : "It chose: particles."); sfx("window"); } };
    e2.fire = [this](double) { if (!decided) return; if (asWave) fringes(245, Hue::ice); else clumps(240, 0.1); sfx("bossShot"); };
    e2.draw = [this](Canvas& c) {
      if (!decided || asWave) rays(c, PAL[Hue::ice], 0.06, 0.3, [&](double a) { return pattern(a); });
      if (!decided || !asWave) pen::glowing(c, [&] { for (double s : places()) pen::line(c, s, wallY + 18, s, H, ink(PAL[Hue::white], 0.12), 26); });
    };
  }

  void constrain() override { double top = wallY + 42; if (player.y < top) { player.y = top; player.vy = most(0, player.vy); } }
  double hit(double x, double y) override { return y < wallY - 16 && within(x, y, 66) ? 1 : 0; }
  const char* window() override { return watched >= 0 ? "WATCHED" : doing("diffract") && phase >= 3 ? "SINGLE SLIT" : nullptr; }
  bool touches(double, double, double) override { return false; }
  bool camTop(double& y) override { y = b.y - 75; return true; }
  Vec aimPoint(double x, double y) override { double later = std::abs(y - wallY) / cfg.player.bulletSpeed; return {nearestTo(x) + swing(later) - swing(0), wallY - 30}; } // where the slit will be when the shot gets there
  void onDeath() override {
    const int hues[] = {Hue::cyan, Hue::white, Hue::ice}; for (int k = 0; k < 70; k++) { double a = PI / 2 + rnd(-1.3, 1.3), v = rnd(200, 700); fx::spawn(b.x, wallY + 20, std::cos(a) * v, std::sin(a) * v, rnd(0.8, 1.6), rnd(3, 7), looks().pick(hues), fx::Spark, 1.2); }
    fx::text(b.x, wallY + 90, "It went through both slits. And neither.", Hue::cyan, {.size = 22, .life = 2.8, .serif = true, .vy = -14});
  }

  void drawUnder(Canvas& c) override { // the screen at the bottom, and the light from the gun
    c.fillStyle = ink(PAL[Hue::cyan], 0.06); c.fillRect(0, H - 30, W, 30); c.fillStyle = ink(0xa0f0ff, 0.75); for (Vec d : dots) c.fillRect(d.x - 1.5, H - d.y - 1.5, 3, 3); drawMove(c);
    pen::glowing(c, [&] { c.fillStyle = c.linear(0, b.y, 0, wallY, {{0, ink(PAL[Hue::cyan], 0.18)}, {1, ink(PAL[Hue::cyan], 0.02)}}); c.beginPath(); c.poly({{b.x - 14, b.y + 56}, {b.x + 14, b.y + 56}, {b.x + 420, wallY}, {b.x - 420, wallY}}); c.fill(); });
  }
  void draw(Canvas& c) override {
    auto S = places(); drawGun(c, b.x, b.y, 1, b.t, b.flash > 0);
    double x0 = -60; for (size_t k = 0; k <= S.size(); k++) { // the wall, cut by the slits
      double x1 = k < S.size() ? S[k] - 19 : W + 60; if (x1 > x0) { c.fillStyle = c.linear(0, wallY - 16, 0, wallY + 16, {{0, hex(0x2a3a50)}, {0.5, hex(0x101826)}, {1, hex(0x2a3a50)}}); c.fillRect(x0, wallY - 16, x1 - x0, 32); for (int s : {-16, 16}) pen::line(c, x0, wallY + s, x1, wallY + s, ink(PAL[Hue::cyan], 0.8), 2); } if (k < S.size()) x0 = S[k] + 19;
    }
    for (int k = 0; k < int(S.size()); k++) { double x = S[size_t(k)]; halo(c, sprites::glow(Hue::cyan), x, wallY, 30, 0.8); if (k == watched && !single) { pen::oval(c, x, wallY, 34, 18, 0, PAL[Hue::gold], 2.5); pen::word(c, "WATCHED", x, wallY + 40, Font{Type::HudBold, 10}, PAL[Hue::gold]); } }
  }
  void icon(Canvas& c, double t) override {
    drawGun(c, 0, -34, 0.62, t, false); for (Vec s : {Vec{-110, 82}, Vec{-12, 24}, Vec{28, 82}}) { c.fillStyle = hex(0x1a2636); c.fillRect(s.x, 16, s.y, 16); c.strokeStyle = PAL[Hue::cyan]; c.lineWidth = 1.5; c.strokeRect(s.x, 16, s.y, 16); }
    pen::glowing(c, [&] { for (int j = 0; j < 40; j++) { double a = -1.1 + 2.2 * j / 39; pen::line(c, 0, 32, std::cos(PI / 2 + a) * 110, 32 + std::sin(PI / 2 + a) * 110, ink(PAL[Hue::cyan], 0.5 * brightness(a, 3, 1, 2, 1)), 2); } });
  }
};
}
std::shared_ptr<Boss> bosses::slit(Enemy& e) { return std::make_shared<Slit>(e); }
