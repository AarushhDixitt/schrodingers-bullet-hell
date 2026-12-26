// The Apparatus: the thought experiment itself. A radioactive source, a Geiger counter, a hammer and a flask of poison, on
// a shelf at the top of the box. It has no deck of moves: its decays come at random, like real ones, and the rest has clocks.
#include "game/bosses/kit.h"

namespace {
constexpr double SRC_X = -170, SRC_Y = 34, GAMMA = 0.25;          // where the source sits on the shelf; how long a gamma ray lasts

class Apparatus : public Fighter {
  double decayT = 1, needle = 0, glow = 0, spike = 0, dead = 0, hammer = -0.9; int count = 0, spikes = -1; bool toldGamma = false, toldHammer = false; // spike: many decays at once. dead: the counter is blind for a moment, and that is when it is weak
  struct Ray { double a, t; }; vector<Ray> rays; struct Slam { double x, y, t, length; bool done = false; }; vector<Slam> slams; double slamT = 1.2;
  struct Cloud { double x, y, vx, vy, r, t; }; vector<Cloud> clouds; double cloudT = 1, poison = 0, brokeAt = 0; bool broken = false;
  struct { bool on = false; int side = 0; double t = 0, length = 1; } verdict; double verdictT = 9, friendT = 4, halfT = 7; Ref<Enemy> friendly; // the friend

  double srcX() const { return b.x + SRC_X; } double srcY() const { return b.y + SRC_Y; } static double warning() { return 0.6 * tele(); }
  void decay() {
    double x = srcX(), y = srcY(), a = toCat(x, y), r = rnd(); count++; needle = glow = 1; sfx("geiger"); auto label = [&](const char* s, int hue, double size) { fx::text(x, y - 30, s, hue, {.size = size, .life = 0.7, .serif = true}); };
    if (r < 0.35) { shot(x, y, a + rnd(-0.5, 0.5), 150, {.hue = Hue::gold, .r = 13, .shape = Core, .life = 1.7, .mine = true}); label("α", Hue::gold, 18); }               // alpha: heavy and slow, and it bursts
    else if (r < 0.8) { volley::fan(x, y, a + rnd(-0.25, 0.25), 5, 0.3, 320, {.hue = Hue::amber, .r = 6, .shape = Long}); label("β⁻", Hue::amber, 16); }                  // beta: fast electrons
    else { rays.push_back({a, 0}); label("γ", Hue::white, 18); if (!toldGamma) { toldGamma = true; announce("gamma", "γ rays flash along the dashed line."); } }          // gamma: light
  }
  bool think(double dt) override {
    double k = speed(); b.x += (W / 2 + std::sin(b.t * 0.24) * 430 - b.x) * damp(1, dt); needle = most(0, needle - dt * 3); glow = most(0, glow - dt * 4);
    // A decay can come at any moment, whatever happened before. So the waiting times are drawn like this:
    double rate = (phase >= 3 ? 1.3 : phase >= 2 ? 1.1 : 1.5 + least(1.1, b.t * 0.02)) * k * (spike > 0 ? 4 : 1); bool blind = dead > 0; dead = most(0, dead - dt);
    if (spike > 0 && (spike -= dt) <= 0) { dead = 2.8; fx::text(srcX(), b.y - 30, "dead time", Hue::green, {.size = 18, .life = 1.4, .serif = true}); sfx("window"); }
    if (!blind && dead <= 0 && (decayT -= dt) <= 0) { decayT = -std::log(1 - rnd() * 0.98) / rate; decay(); }
    if (int n = int(b.t / 9); n != spikes && b.t > 4) { spikes = n; spike = 1.1; game.bossLine("Activity spike."); }
    double soon = warning(); std::erase_if(rays, [&](Ray& r) { r.t += dt; if (r.t > soon && r.t < soon + GAMMA) game.beam(srcX(), srcY(), r.a, 1600, 8, name); return r.t > soon + GAMMA; });
    judge(dt); if (phase >= 2) strike(dt, k); if (phase >= 3) leak(dt); extras(dt); return true;
  }
  void strike(double dt, double k) { // from the second phase the hammer comes down on shadows
    if ((slamT -= dt) <= 0) { slamT = (phase >= 3 ? 3.6 : 2.6) / k; slams.push_back({game.target.x + rnd(-30, 30), game.target.y + rnd(-30, 30), 0, tele() * 0.8}); sfx("charge"); if (!toldHammer) { toldHammer = true; announce("hammer", "The hammer falls on the shadow."); } }
    bool falling = false; for (auto& s : slams) falling |= s.t > s.length * 0.7; hammer += ((falling ? 0.9 : -0.9) - hammer) * damp(10, dt);
    std::erase_if(slams, [&](Slam& s) {
      s.t += dt; if (s.t >= s.length && !s.done) {
        s.done = true; player.hit(player.near(s.x, s.y, 115), name); volley::ring(s.x, s.y, 20, 190, {.hue = Hue::chalk, .r = 7}, rnd(TAU)); fx::ring(s.x, s.y, 20, 180, 0.5, Hue::white, 6); fx::burst(s.x, s.y, 30, 300, {Hue::chalk, Hue::amber}, {.life = 0.6}); grid::impulse(s.x, s.y, 900, 300); cam.shake(0.45); sfx("slam");
      } return s.t > s.length + 0.4;
    });
  }
  void leak(double dt) { // in the last phase the flask breaks: poison spreads, and the walls of the box close in
    if (!broken) { broken = true; brokeAt = b.t; world::boxed = true; banner("THE FLASK IS BROKEN", "Poison is spreading and the walls of the box are closing in.", 2.2); announce("flask"); fx::burst(b.x + 200, b.y + 22, 60, 300, {Hue::green, Hue::white}, {.life = 1}); sfx("glassBig"); }
    double k = clamp((b.t - brokeAt) / 24, 0, 1); auto& B = world::box; B = {240 * k, 0, W - 240 * k, H - 190 * k};
    if ((cloudT -= dt) <= 0 && clouds.size() < 9) { cloudT = 1.7; double a = PI / 2 + rnd(-1.1, 1.1), v = rnd(40, 75); clouds.push_back({b.x + 200, b.y + 40, std::cos(a) * v, std::sin(a) * v, 26, 0}); }
    double slow = std::exp(-0.12 * dt); for (auto& g : clouds) { g.t += dt; g.r = least(150, g.r + dt * 22); g.x += g.vx * dt; g.y += g.vy * dt; g.vx *= slow; g.vy *= slow; double m = g.r * 0.5; if ((g.x < B.x0 + m && g.vx < 0) || (g.x > B.x1 - m && g.vx > 0)) g.vx = -g.vx; if ((g.y > B.y1 - m && g.vy > 0) || (g.y < 260 && g.vy < 0)) g.vy = -g.vy; }
    vector<int> in; if (!player.dead) for (int i = 0; i < player.n(); i++) for (auto& g : clouds) if (auto& c = player.cats[size_t(i)]; sq(c.x - g.x) + sq(c.y - g.y) < sq(g.r * 0.8)) { in.push_back(i); break; }
    if (in.empty()) poison = most(0, poison - dt); else if ((poison += dt) > 1.1 && !player.safe()) { poison = 0; player.hit(in, "poison"); } // more than a second in it, and you are measured
  }
  // The Verdict: half of the box glows, then every cat in that half is measured. Keep a cat on each side, or fold away
  world::Box half(int side) const { auto& B = world::box; double mx = (B.x0 + B.x1) / 2, my = (260 + B.y1) / 2; world::Box h{B.x0, 0, B.x1, B.y1}; (side == 0 ? h.x1 : side == 1 ? h.x0 : side == 2 ? h.y1 : h.y0) = side < 2 ? mx : my; return h; }
  void judge(double dt) {
    if (phase < 2 && game.mode != Mode::Lab) return; auto& V = verdict;
    if (!V.on) { if ((verdictT -= dt) <= 0) { V = {true, rndi(0, 3), 0, 2.4 * tele()}; announce("verdict", "Half the box will be measured. Keep a cat on each side, or fold away."); sfx("charge"); } return; } if ((V.t += dt) < V.length) return;
    world::Box h = half(V.side); vector<int> in; for (int i = 0; i < player.n(); i++) { auto& c = player.cats[size_t(i)]; if (c.grace <= 0 && c.x >= h.x0 && c.x < h.x1 && c.y >= h.y0 && c.y < h.y1) in.push_back(i); } player.hit(in, "verdict");
    fx::ring(player.x, player.y, 10, 200, 0.5, Hue::red, 5); game.post.flashOf(1, 0.3, 0.3, 0.35); cam.shake(0.4); sfx("slam"); V.on = false; verdictT = (phase >= 3 ? 11 : 15) * rnd(0.9, 1.15);
  }
  bool guarded() const { return friendly && !friendly->dead; }
  void extras(double dt) { // on hard difficulties
    if (phase >= 2 && !guarded() && hard("postdoc") && (friendT -= dt) <= 0) { friendT = 26; Vec p = game.farPoint(520, 160); friendly = game.add("friend", p.x, p.y); announce("friend", "Its friend is measuring too. While the friend lives, the box barely feels your shots."); }
    if (hard("reviewer2") && (halfT -= dt) <= 0) {
      halfT = rnd(8, 11); announce("halflife", "Unstable nuclei. Each bursts at a random moment: only the half-life is certain."); double a = toCat(srcX(), srcY());
      for (int k = 0; k < 9; k++) shot(srcX(), srcY(), a + rnd(-0.8, 0.8), rnd(80, 150), {.hue = Hue::green, .r = 11, .shape = Core, .life = 0.4 - std::log(1 - rnd() * 0.97) * 1.4, .pop = true});
    }
  }

 public:
  Apparatus(Enemy& e) : Fighter(e, "apparatus") { b.y = 170; glows = false; }
  double armour() override { return guarded() ? 0.3 : 1; }
  double hit(double x, double y) override { double dx = x - b.x, dy = y - b.y; return sq(dx - SRC_X) + sq(dy - SRC_Y) < 1024 ? 2 : std::abs(dx) < 255 && dy > -60 && dy < 80 ? 1 : 0; }
  bool touches(double x, double y, double r) override { double dy = y - b.y; return std::abs(x - b.x) < 240 + r && dy > -50 - r && dy < 75 + r; }
  const char* window() override { return dead > 0 ? "DEAD TIME" : nullptr; }
  Vec aimPoint(double, double) override { return {srcX(), srcY()}; }
  bool camTop(double& y) override { y = b.y - 80; return true; }
  void cleanup() override { if (broken) { world::boxed = false; world::box = {}; } }
  void onDeath() override {
    clouds.clear(); const int hues[] = {Hue::green, Hue::gold, Hue::white, Hue::amber}; for (int k = 0; k < 80; k++) fx::spawn(b.x + rnd(-250, 250), b.y + rnd(-40, 80), rnd(-500, 500), rnd(-300, 500), rnd(1, 2), rnd(4, 9), looks().pick(hues), fx::Square, 1.2);
    fx::text(b.x, b.y + 140, "THE BOX IS OPEN", Hue::white, {.size = 34, .life = 3, .vy = -12});
  }

  void hud(Canvas& c, double x, double y) override { pen::word(c, dead > 0 ? "COUNTER DEAD · WEAK" : spike > 0 ? "ACTIVITY SPIKE · DEAD TIME NEXT" : str("GEIGER COUNT %d", count), x, y, Font{Type::HudBold, 10}, dead > 0 ? PAL[Hue::green] : hex(0x9a93c4)); }
  void drawUnder(Canvas& c) override {
    for (auto& g : clouds) { c.fillStyle = c.radial(g.x, g.y, 0, g.x, g.y, g.r, {{0, ink(0x60ff8c, 0.28)}, {0.7, ink(0x3cc864, 0.16)}, {1, ink(0x3cc864, 0)}}); c.dot(g.x, g.y, g.r); pen::arc(c, g.x, g.y, g.r * 0.8, g.t, g.t + 2, ink(0x96ffaa, 0.25), 1.5); }
    if (verdict.on) {
      auto& V = verdict; world::Box h = half(V.side); double f = V.t / V.length, w = h.x1 - h.x0, t = h.y1 - h.y0; c.fillStyle = ink(PAL[Hue::red], 0.08 + 0.18 * f + 0.06 * std::sin(b.t * (8 + 20 * f))); c.fillRect(h.x0, h.y0, w, t);
      c.strokeStyle = ink(PAL[Hue::red], 0.8); c.lineWidth = 4; c.setLineDash({16, 12}); c.strokeRect(h.x0, h.y0, w, t); c.setLineDash({}); c.spacing = 3; pen::word(c, str("VERDICT IN %.1f", most(0, V.length - V.t)), h.x0 + w / 2, h.y0 + t / 2, Font{Type::HudBold, 26}, PAL[Hue::red]); c.spacing = 0;
    }
  }
  void draw(Canvas& c) override {
    if (broken) { // the walls of the box
      auto& B = world::box; c.fillStyle = ink(0x3a2a18, 0.92); c.fillRect(-200, -200, B.x0 + 200, H + 400); c.fillRect(B.x1, -200, W - B.x1 + 200, H + 400); c.fillRect(-200, B.y1, W + 400, H - B.y1 + 200); c.strokeStyle = hex(0xc9a36b); c.lineWidth = 4; c.beginPath(); c.poly({{B.x0, -20}, {B.x0, B.y1}, {B.x1, B.y1}, {B.x1, -20}}, false); c.stroke();
      c.strokeStyle = ink(0xc9a36b, 0.35); c.lineWidth = 1.5; c.beginPath(); for (double y = 40; y < B.y1; y += 60) { c.moveTo(B.x0 - 30, y); c.lineTo(B.x0 - 6, y + 12); c.moveTo(B.x1 + 30, y); c.lineTo(B.x1 + 6, y + 12); } c.stroke();
    }
    for (auto& r : rays) warn::beam(c, srcX(), srcY(), r.a, 1600, 6, Rgb{210, 255, 210}, r.t < warning() ? warn::Soon : warn::Live, b.t);
    for (auto& s : slams) { // a shadow, then the head of the hammer comes down
      double f = clamp(s.t / s.length, 0, 1); warn::ring(c, s.x, s.y, 115, Rgb{255, 90, 110}, 0.7); c.fillStyle = ink(BLACK, 0.15 + 0.35 * f); c.beginPath(); c.ellipse(s.x, s.y + 8, 60 * f + 20, 22 * f + 8); c.fill(); if (s.t >= s.length + 0.15) continue;
      double y = s.y - (1 - easeIn(f)) * 700; c.fillStyle = hex(0x7b5a33); c.fillRect(s.x - 8, y - 260, 16, 220); c.fillStyle = hex(0x9aa3b8); c.strokeStyle = hex(0x2a2140); c.lineWidth = 3; c.fillRect(s.x - 60, y - 40, 120, 70); c.strokeRect(s.x - 60, y - 40, 120, 70);
    }
    shelf(c, b.x, b.y, 1, b.t, needle, count); if (b.flash > 0) pen::glowing(c, [&] { pen::fainter(c, 0.16, [&] { c.drawImage(sprites::soft(Hue::white, 64), b.x - 240, b.y - 40, 480, 130); }); });
  }
  void icon(Canvas& c, double t) override { shelf(c, 0, -10, 0.4, t, std::abs(std::sin(t * 3)), int(t * 3) % 10000); }
  void shelf(Canvas& c, double x, double y, double k, double t, double dial, int clicks) const {
    c.save(); c.translate(x, y); c.scale(k); auto box = [&](double x0, double y0, double w, double h, u32 col) { c.fillStyle = hex(col); c.fillRect(x0, y0, w, h); }; box(-270, 62, 540, 16, 0x5a3f22); box(-270, 62, 540, 4, 0x7b5a33);
    halo(c, Hue::green, SRC_X, 30, 70, 0.55 + 0.3 * glow); c.fillStyle = hex(0x3d5a1e); c.beginPath(); c.ellipse(SRC_X, SRC_Y, 30, 26, 0.2); c.closePath(); c.fill(); c.strokeStyle = hex(0xb6ff7a); c.lineWidth = 2.5; c.stroke(); // the radioactive source
    c.fillStyle = hex(0xe8ff8a); for (int i = 0; i < 3; i++) { double a = -PI / 2 + i * TAU / 3 + t * 0.3; c.beginPath(); c.moveTo(SRC_X + std::cos(a) * 5, SRC_Y + std::sin(a) * 5); c.arc(SRC_X, SRC_Y, 18, a - 0.5, a + 0.5); c.closePath(); c.fill(); } pen::spot(c, SRC_X, SRC_Y, 4, hex(0x3d5a1e));
    c.fillStyle = c.linear(0, 18, 0, 46, {{0, hex(0xd9dce6)}, {1, hex(0x6a7184)}}); c.fillRect(-125, 20, 78, 24); c.beginPath(); c.arc(-125, 32, 12, PI / 2, PI * 1.5); c.fill(); // Geiger tube and counter
    c.strokeStyle = hex(0x2a2140); c.lineWidth = 2; c.beginPath(); c.moveTo(-47, 32); c.quadraticCurveTo(-30, 52, -18, 30); c.stroke(); box(-20, -22, 76, 84, 0x2b2448); c.strokeStyle = hex(0x9a93c4); c.strokeRect(-20, -22, 76, 84);
    c.fillStyle = hex(0xe9e3c8); c.beginPath(); c.arc(18, 12, 26, PI, TAU); c.fill(); double a = PI + 0.25 + dial * 2.6; pen::line(c, 18, 12, 18 + std::cos(a) * 22, 12 + std::sin(a) * 22, hex(0xc0182a), 2); pen::word(c, str("%04d", clicks), 18, 44, Font{Type::HudBold, 11}, hex(0x8cffb0));
    pen::at(c, 100, -30, hammer, 1, [&] { box(0, -5, 110, 10, 0x7b5a33); box(96, -24, 34, 48, 0x9aa3b8); c.strokeStyle = hex(0x2a2140); c.lineWidth = 2; c.strokeRect(96, -24, 34, 48); }); pen::spot(c, 100, -30, 8, hex(0x2a2140));
    pen::at(c, 200, 22, 0, 1, [&] { // the flask of poison
      if (broken) { c.strokeStyle = ink(0xdcf0ff, 0.6); c.lineWidth = 2; c.beginPath(); c.poly({{-30, 30}, {-22, 4}, {-12, 18}, {-4, -6}, {6, 14}, {16, 0}, {30, 30}}, false); c.stroke(); return; } double tip = std::sin(t * 2) * 0.08;
      c.fillStyle = ink(0x60ff8c, 0.5); c.beginPath(); c.arc(0, 8, 30, 0.15 + tip, PI - 0.15 + tip); c.closePath(); c.fill(); c.strokeStyle = ink(0xdcf0ff, 0.85); c.lineWidth = 2.5; c.beginPath(); c.arc(0, 8, 32, -PI / 2 + 0.32, -PI / 2 - 0.32 + TAU); c.lineTo(-10, -50); c.lineTo(10, -50); c.closePath(); c.stroke();
      box(-11, -58, 22, 9, 0xc9a36b); for (int i = 0; i < 3; i++) pen::spot(c, -10 + i * 9, 26 - std::fmod(t * 30 + i * 13, 30), 2.5, ink(0xb4ffbe, 0.7)); pen::word(c, "HCN", 0, 2, Font{Type::HudBold, 9}, hex(0xd9ffe0));
    }); c.restore();
  }
};
}
std::shared_ptr<Boss> bosses::apparatus(Enemy& e) { return std::make_shared<Apparatus>(e); }
