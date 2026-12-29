// Laws about bullets and forces between things.
#include "game/laws/kit.h"

namespace {
// ----- perpetual motion: bullets bounce off the walls twice -----
struct Perpetual : Law {
  void onFire(Bullet& b) override { b.bounces = std::max<u8>(b.bounces, 2); b.life = std::min(b.life, 7.f); }
  void drawUnder(GpuCanvas& c) override { if (world::wrap) return; auto& b = world::box; pen::glowing(c, [&] { c.strokeStyle = ink(theme::now.hot, 0.18 + 0.1 * std::sin(game.now * 3)); c.lineWidth = 10; c.strokeRect(b.x0 + 5, b.y0 + 5, b.x1 - b.x0 - 10, b.y1 - b.y0 - 10); }); }
};

// ----- Coulomb: your cats are positive. Red bullets are pushed away, blue ones pulled in -----
struct Coulomb : Law {
  static constexpr double REACH = 430; Coulomb() { steers = true; }
  void onFire(Bullet& b) override { if (!b.charge && !b.neutral) { b.charge = chance(0.55) ? 1 : -1; b.hue = b.charge > 0 ? Hue::red : Hue::ice; } }
  void moveBullets(double dt) override { if (player.dead) return; for (int i = 0; i < bullets.n; i++) { auto& b = bullets[i]; if (!b.charge || b.pace <= 0) continue; double dx = world::dx(b.x - player.x), dy = world::dy(b.y - player.y), d2 = dx * dx + dy * dy; if (d2 > REACH * REACH) continue; double d = std::sqrt(d2), a = 3.4e6 * b.charge / (d2 + 3000) * dt / (d ? d : 1); b.vx += float(dx * a); b.vy += float(dy * a); } }
  void drawUnder(GpuCanvas& c) override { // field lines around the cats
    if (player.dead) return; double x = cam.nearX(player.x), y = cam.nearY(player.y); Rgb col{255, 90, 110};
    pen::glowing(c, [&] { c.strokeStyle = ink(col, 0.22); c.lineWidth = 1.4; c.setLineDash({5, 9}); for (int k = 0; k < 14; k++) { double a = k / 14.0 * TAU + game.now * 0.2, u = std::cos(a), v = std::sin(a); c.seg(x + u * 40, y + v * 40, x + u * 170, y + v * 170); } c.setLineDash({}); pen::circle(c, x, y, REACH, ink(col, 0.35), 1.4); });
  }
};

// ----- conservation of momentum: every shot pushes back, and only a push changes how fast you are (Player::update; how hard you push: grip in laws.json) -----
struct Momentum : Law {
  void onPlayerFire(double a, int n) override { double k = 6.2 / n; player.pushed(-std::cos(a) * k, -std::sin(a) * k); } // twice as many cats fire twice as much, but weigh twice as much too
  void drawUnder(GpuCanvas& c) override { // an arrow for the momentum
    if (player.dead) return; double x = cam.nearX(player.x), y = cam.nearY(player.y), v = len(player.vx, player.vy); if (v < 27) return; double k = 0.45 / (1 + v / 900), vx = player.vx * k, vy = player.vy * k; double a = std::atan2(vy, vx), ex = x + vx, ey = y + vy; Ink gold = ink(Rgb{255, 207, 74}, 0.75); pen::line(c, x, y, ex, ey, gold, 2.5);
    c.fillStyle = gold; c.beginPath(); c.poly({{ex, ey}, {ex - std::cos(a - 0.4) * 12, ey - std::sin(a - 0.4) * 12}, {ex - std::cos(a + 0.4) * 12, ey - std::sin(a + 0.4) * 12}}); c.fill(); pen::word(c, "p", ex + std::cos(a) * 14, ey + std::sin(a) * 14 + 5, {Type::TextItalic, 16}, gold);
  }
};

// ----- Pauli exclusion: bullets push each other apart into crystals -----
// Bullets are first sorted into square cells as wide as the push reaches, so each one only looks at its neighbours.
struct Exclusion : Law {
  static constexpr double R = 46; static constexpr int PAD = 6, COLS = int(W / R) + 2 * PAD, ROWS = int(H / R) + 2 * PAD; vector<int> begin, sorted, cell; vector<std::pair<int, int>> bonds;
  void start() override { bonds.clear(); }
  void update(double dt) override {
    int n = bullets.n; begin.assign(size_t(COLS * ROWS + 1), 0); sorted.resize(size_t(n)); cell.resize(size_t(n)); bonds.clear();
    for (int i = 0; i < n; i++) { auto& b = bullets[i]; int cx = std::clamp(int(std::floor(b.x / R)) + PAD, 1, COLS - 2), cy = std::clamp(int(std::floor(b.y / R)) + PAD, 1, ROWS - 2); cell[size_t(i)] = b.delay > 0 ? -1 : cy * COLS + cx; if (b.delay <= 0) begin[size_t(cell[size_t(i)] + 1)]++; }
    for (size_t k = 1; k < begin.size(); k++) begin[k] += begin[k - 1]; static vector<int> fill; fill = begin; for (int i = 0; i < n; i++) if (int k = cell[size_t(i)]; k >= 0) sorted[size_t(fill[size_t(k)]++)] = i;
    float push = float(2400 * dt); for (int i = 0; i < n; i++) {
      int k = cell[size_t(i)]; if (k < 0) continue; auto& a = bullets[i];
      for (int row = -1; row <= 1; row++) for (int s = begin[size_t(k + row * COLS - 1)], e = begin[size_t(k + row * COLS + 2)]; s < e; s++) { // three cells next to each other are one stretch of the sorted list
        int j = sorted[size_t(s)]; if (j <= i) continue; auto& b = bullets[j]; float dx = b.x - a.x, dy = b.y - a.y, d2 = dx * dx + dy * dy; if (d2 >= float(R * R) || d2 < 1e-4f) continue;
        float d = std::sqrt(d2), f = push * (1 - d / float(R)) / d; a.vx -= dx * f; a.vy -= dy * f; b.vx += dx * f; b.vy += dy * f; if (bonds.size() < 800) bonds.push_back({i, j});
      }
    }
    auto& E = game.enemies.list(); for (size_t i = 0; i < E.size(); i++) for (size_t j = i + 1; j < E.size(); j++) { // enemies of the same kind keep apart too
      Enemy &a = *E[i], &b = *E[j]; if (a.kind != b.kind || a.boss || a.dead || b.dead) continue; double dx = b.x - a.x, dy = b.y - a.y, m = a.r + b.r + 24, d2 = dx * dx + dy * dy; if (d2 >= m * m || d2 < 1e-3) continue; double d = std::sqrt(d2), f = 900 * (1 - d / m) * dt / d; a.vx -= dx * f; a.vy -= dy * f; b.vx += dx * f; b.vy += dy * f;
    }
  }
  void drawUnder(GpuCanvas& c) override { if (bonds.empty()) return; pen::glowing(c, [&] { c.strokeStyle = ink(Rgb{176, 128, 255}, 0.22); c.lineWidth = 1.2; for (auto [i, j] : bonds) { if (i >= bullets.n || j >= bullets.n) continue; auto &a = bullets[i], &b = bullets[j]; double dx = b.x - a.x, dy = b.y - a.y; if (dx * dx + dy * dy > R * R * 1.5) continue; double x = cam.nearX(a.x), y = cam.nearY(a.y); c.seg(x, y, x + dx, y + dy); } }); }
};
}
void laws::matter() { put(LawId::perpetual, std::make_unique<Perpetual>()); put(LawId::coulomb, std::make_unique<Coulomb>()); put(LawId::newton3, std::make_unique<Momentum>()); put(LawId::exclusion, std::make_unique<Exclusion>()); }
