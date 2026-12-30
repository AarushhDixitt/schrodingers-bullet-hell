// Laplace's Demon: a clock with horns that shoots where you are going to be. A prediction that misses confuses it.
#include "game/bosses/kit.h"

namespace {
constexpr struct { double length, half, speed; } HANDS[] = {{440, 6, 0.18}, {760, 5, 0.55}, {1000, 4, 1.3}}; // its clock hands are beams

class Laplace : public Fighter {
  double hands[3] = {0, 0, 0}, logistic = 0.4123, rewindT = 0, rewindCd = 3, confused = 0;
  struct Guess { double x, y, t, check; }; vector<Guess> guesses;    // a crosshair. check: when the shots get there (negative: nobody looks)

  bool think(double dt) override {
    if (rewindT > 0) { if ((rewindT -= game.real) <= 0) game.post.rewind = 0; return false; }
    glide(W / 2 + std::sin(b.t * 0.31) * 480, 360 + std::sin(b.t * 0.62) * 160, 1, dt); confused = most(0, confused - dt);
    for (int k = 0; k < 3; k++) hands[k] += dt * HANDS[k].speed * (doing("clockwork") ? 1 : 0.4) * speed();
    std::erase_if(guesses, [&](Guess& g) {
      g.t -= dt; if (g.check >= 0 && (g.check -= dt) < 0 && !player.dead && confused <= 0 && player.near(g.x, g.y, 140).empty()) { confused = 2.6; say(-120, "miscalculated", Hue::gold, 20, 1.4); sfx("window"); }
      return g.t < -0.4 && g.check < 0;
    });
    if (phase >= 2 && (rewindCd -= dt) <= 0 && !doing("clockwork")) { rewindCd = 13; rewind(); return false; } return true;
  }
  void rewind() { // every bullet flies back the way it came
    rewindT = 2.2; game.post.rewind = 1; for (int i = 0; i < bullets.n; i++) { Bullet& s = bullets[i]; s.vx *= -1.15f; s.vy *= -1.15f; s.life = std::max(s.life, 4.0f); }
    b.hp = least(b.maxHp, b.hp + b.maxHp * 0.035); banner("◀◀ REWIND", "Restoring a previous state of the universe", 1.6); sfx("rewind");
  }
  // shots at the place where you will be if you go on like this (way 1), or if you turn back (way -1)
  void predict(int way, int n, double wait, int hue) {
    double t = len(game.target.x - b.x, game.target.y - b.y) / 420, x = game.target.x + player.vx * t * way, y = game.target.y + player.vy * t * way;
    guesses.push_back({x, y, 0.35, way > 0 ? wait + t / game.bulletSpeed : -1});
    for (int k = 0; k < n; k++) shot(b.x, b.y, std::atan2(y - b.y, x - b.x) + (rnd() - 0.5) * 0.05, 420 + k * 25, {.hue = hue, .r = 7, .shape = Long, .life = 6, .delay = wait + k * 0.06});
  }
  template <class F> void beams(F f) const { for (int k = 0; k < 3; k++) { f(hands[k], HANDS[k]); if (k == 2 && phase >= 3) f(hands[k] + PI, HANDS[k]); } } // only the longest has two ends, and only at the very end: one side is always safe

 public:
  Laplace(Enemy& e) : Fighter(e, "laplace") {
    b.y = 340;
    move("predict").fire = [this](double) { predict(1, 5, 0.32 * tele(), Hue::gold); sfx("bossShot"); };
    move("twofold").fire = [this](double) { predict(1, 4, 0.34 * tele(), Hue::gold); predict(-1, 4, 0.34 * tele(), Hue::amber); sfx("bossShot"); };

    auto& k = move("clockwork");
    k.tick = [this](double, double) { if (at >= 0.9 * tele()) beams([&](double a, auto& h) { game.beam(b.x, b.y, a, h.length, h.half, name); }); };
    k.fire = [this](double) { volley::ring(b.x, b.y, 10, 130, {.hue = Hue::amber, .r = 6}, b.t); };
    k.draw = [this](Canvas& c) { beams([&](double a, auto& h) { warn::beam(c, b.x, b.y, a, h.length, h.half, PAL[Hue::gold], at < 0.9 * tele() ? warn::Soon : warn::Live, b.t); }); };

    move("rose").fire = [this](double) {
      int k = looks().pick(vector<int>{3, 4, 5, 7});
      for (int i = 0; i < 72; i++) { double a = i / 72.0 * TAU, r = std::abs(std::cos(k * a)) * 150 + 18; shot(b.x + std::cos(a) * r, b.y + std::sin(a) * r, a, 70 + r * 1.1, {.hue = i % 2 ? Hue::gold : Hue::amber, .r = 6, .life = 7, .delay = 0.6}); }
      say(-120, str("r = cos(%dθ)", k).c_str(), Hue::gold, 20, 1.4); sfx("bossShot");
    };
    move("lissajous").fire = [this](double) { double p = std::sin(at * 3) * 1.4 + PI / 2, q = std::sin(at * 2 + PI / 2) * 1.4 + PI / 2; for (double a : {p, q, p + PI, q + PI}) shot(b.x, b.y, a, 230, {.hue = Hue::yellow, .r = 5.5, .shape = Long, .life = 7}); };
    move("chaos").fire = [this](double) { logistic = 3.99 * logistic * (1 - logistic); for (int k = 0; k < 3; k++) shot(b.x, b.y, logistic * TAU * 2 + k * TAU / 3, 210, {.hue = Hue::orange, .r = 6, .life = 7}); };

    auto& i = move("initial"); // a lattice of shots, every one already aimed at where you will be
    i.start = [this] {
      double wait = 1.35 * tele(), tx = game.target.x, ty = game.target.y, x = tx + player.vx * wait * 0.8, y = ty + player.vy * wait * 0.8; guesses.push_back({x, y, wait + 0.3, -1});
      for (int p = -2; p <= 2; p++) for (int q = -1; q <= 1; q++) { double sx = clamp(tx + p * 260, 40, W - 40), sy = clamp(ty + q * 230, 40, H - 40); if (len(sx - tx, sy - ty) >= 170) shot(sx, sy, std::atan2(y - sy, x - sx), 300, {.hue = Hue::gold, .r = 7, .life = 6, .delay = wait}); }
      sfx("charge");
    };
    i.fire = [this](double) { volley::ring(b.x, b.y, 12, 140, {.hue = Hue::amber, .r = 6}, b.t); };
  }

  double hit(double x, double y) override { return within(x, y, 88) ? 1 : 0; }
  const char* window() override { return confused > 0 && rewindT <= 0 ? "CONFUSED" : nullptr; }
  void cleanup() override { game.post.rewind = 0; }
  void onDeath() override {
    const char* signs[] = {"∫", "∂", "Σ", "π", "ℏ", "ψ", "∇", "λ", "Δ", "ω", "∞", "≈", "θ", "φ"}; const int hues[] = {Hue::gold, Hue::amber, Hue::white};
    for (int k = 0; k < 40; k++) { double a = rnd(TAU), v = rnd(120, 460); fx::text(b.x, b.y, looks().pick(signs), looks().pick(hues), {.size = rnd(16, 34), .life = rnd(1.2, 2.2), .serif = true, .vx = std::cos(a) * v, .vy = std::sin(a) * v, .drag = 1.2}); }
    lastWords("“But… I computed everything.”", Hue::gold);
  }

  void draw(Canvas& c) override {
    for (auto& g : guesses) { double k = clamp(g.t / 0.35, 0, 1), a = 0.25 + 0.5 * (1 - k); Rgb col = PAL[Hue::gold]; warn::line(c, b.x, b.y, g.x, g.y, col, a, 1.4, {4, 7}); pen::circle(c, g.x, g.y, 16 + 10 * k, ink(col, a), 1.4); c.seg(g.x - 26, g.y, g.x + 26, g.y); c.seg(g.x, g.y - 26, g.x, g.y + 26); }
    drawMove(c); clock(c, b.x, b.y, b.t);
    if (rewindT > 0) pen::word(c, "◀◀", b.x, b.y + 120, Font{Type::HudBold, 28}, PAL[Hue::cyan]);
    if (confused > 0) for (int k = 0; k < 3; k++) pen::word(c, "?", b.x + std::cos(b.t * 3 + k * 2.1) * 110, b.y - 100 + std::sin(b.t * 5 + k) * 10, Font{Type::TextItalic, 26}, WHITE, Base::Middle);
  }
  void icon(Canvas& c, double t) override { for (int k = 0; k < 3; k++) hands[k] = t * HANDS[k].speed; pen::at(c, 0, 12, 0, 0.8, [&] { clock(c, 0, 0, t); }); }
  void clock(Canvas& c, double x, double y, double t) {
    static const char* EQUATIONS[] = {"F = ma", "ẍ = −∇V", "δS = 0", "L = T − V", "ṗ = −∂H/∂q", "x(t + dt)", "dS/dt ≥ 0", "∂ρ/∂t + ∇·J = 0", "ω = dθ/dt", "q̇ = ∂H/∂p"}, *HOURS[] = {"XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
    for (int k = 0; k < 10; k++) { double a = k / 10.0 * TAU + t * 0.35, r = 150 + k % 3 * 22; pen::word(c, EQUATIONS[k], x + std::cos(a) * r, y + std::sin(a) * r * 0.62, Font{Type::TextItalic, 17}, ink(PAL[Hue::gold], 0.3), Base::Middle); }
    halo(c, Hue::gold, x, y, 160, 0.4); c.save(); c.translate(x, y); c.fillStyle = hex(0x2a1f10); c.strokeStyle = PAL[Hue::gold]; c.lineWidth = 3;
    for (int s : {-1, 1}) { c.beginPath(); c.moveTo(s * 40, -74); c.quadraticCurveTo(s * 70, -120, s * 96, -138); c.quadraticCurveTo(s * 72, -100, s * 66, -60); c.closePath(); c.fill(); c.stroke(); } // horns
    pen::spot(c, 0, 0, 88, hex(0x17120a)); pen::circle(c, 0, 0, 88, PAL[Hue::gold], 5); c.lineWidth = 2; c.beginPath(); for (int k = 0; k < 60; k++) { double a = k / 60.0 * TAU, r = k % 5 ? 80 : 72; c.moveTo(std::cos(a) * r, std::sin(a) * r); c.lineTo(std::cos(a) * 86, std::sin(a) * 86); } c.stroke();
    for (int k = 0; k < 12; k++) { double a = k / 12.0 * TAU - PI / 2; pen::word(c, HOURS[k], std::cos(a) * 61, std::sin(a) * 61, Font{Type::TextBold, 13}, PAL[Hue::gold], Base::Middle); }
    c.fillStyle = confused > 0 ? (std::sin(t * 20) > 0 ? WHITE : hex(0x9a93c4)) : PAL[rewindT > 0 ? Hue::cyan : phase >= 3 ? Hue::red : Hue::gold]; for (int s : {-1, 1}) { c.beginPath(); c.ellipse(s * 26, -18, 14, 4.5, s * 0.3); c.fill(); } // eyes
    c.cap = Cap::Round; const double L[] = {34, 52, 64}, T[] = {5, 3.5, 1.6}; for (int k = 0; k < 3; k++) pen::line(c, 0, 0, std::cos(hands[k]) * L[k], std::sin(hands[k]) * L[k], WHITE, T[k]);
    pen::spot(c, 0, 0, 6, PAL[Hue::gold]); c.restore();
  }
};
}
std::shared_ptr<Boss> bosses::laplace(Enemy& e) { return std::make_shared<Laplace>(e); }
