// Do the equations in space/gravity give what they should? Each is held against an answer that was worked out another way, and then
// a cat has to get away from every hole. Without a window.
#include "core/files.h"
#include "game/enemy.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/cabinet.h"
#include "meta/mods.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "space/bullets.h"
#include "space/gravity.h"
#include "space/inspiral.h"
#include "space/mass.h"
#include <cstdio>

static int wrong = 0;
static void check(const char* what, bool ok, const string& got) { if (!ok) wrong++; std::printf("%s  %s (%s)\n", ok ? "ok   " : "WRONG", what, got.c_str()); std::fflush(stdout); }
static void begin(vector<string> suspended = {}) {
  game.newRun(Mode::Arcade, 9, {.difficulty = "graduate", .variant = Variant::Endless}); game.state = State::Playing; director.has = false; game.spawns.clear(); game.enemies.clear(); game.triads.clear(); game.blasts.clear(); volley::clear(); weather::clear(); weather::next = 1e9; holes::clear(); laws::set(suspended); player.x = W / 2; player.y = H / 2; player.vx = player.vy = 0; player.safeT = 1e9;
}
static void pass(double seconds, Steering hands = {}) { for (double t = 0; t < seconds - 1e-9; t += 1 / 120.0) { game.enemies.clear(); player.coh = 100; game.step(1 / 120.0, hands); } }
static Hole& hole(double x, double y, double M) { Hole& h = *holes::add(x, y, M, {.arrive = 0, .tag = "lab"}); h.born = 1; return h; }
static void source(double x, double y, double rs, double drag = 0) { gravity::clear(); for (int i = 0; i < 400; i++) { gravity::begin(); gravity::tell(1, {.x = x, .y = y, .rs = rs, .walk = rs * gravity::C * gravity::C / 2, .drag = drag, .r = rs * 1.2, .M = 20}); gravity::end(1 / 60.0); } }

int main() {
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); save::load(); screen.set(1280, 720, 1); cam.fit(); begin();
  const double rs = 17.3, c = gravity::C;

  // light: the angle from the exact integral 2∫du/√(1/b² - u² + rs u³) - π
  for (double b : {60.0, 100.0, 250.0}) {
    double u1 = 1 / b; for (int i = 0; i < 60; i++) u1 = std::sqrt(1 / (b * b) + rs * u1 * u1 * u1); double sum = 0; const int n = 20000; for (int i = 0; i < n; i++) { double q = (i + 0.5) / n * PI / 2, u = u1 * std::sin(q); sum += u1 * std::cos(q) / std::sqrt(most(1e-18, 1 / (b * b) - u * u + rs * u * u * u)) * PI / 2 / n; }
    double exact = 2 * sum - PI; source(0, 0, rs); float vx = float(c), vy = 0; double x = -4000, y = b; while (len(x, y) < 4100) { double p = gravity::shine(x, y, vx, vy, 1 / 120.0); x += vx * p / 120; y += vy * p / 120; } double bent = -std::atan2(vy, vx);
    check("light is bent as far as the exact path", std::fabs(bent / exact - 1) < (b < 80 ? 0.12 : 0.06), str("%.0f units off the middle: %.2f°, exactly %.2f°, Newton %.2f°", b, bent * 180 / PI, exact * 180 / PI, rs / b * 180 / PI));
  }
  { // two holes. Their exact answer slows light down by n = (1 + S)³/(1 - S), and light follows ∇ln n: that path in tiny steps, against the game's
    const double apart = 160, big = 24; auto two = [&](double gap) { gravity::clear(); for (int i = 0; i < 400; i++) { gravity::begin(); for (int k : {0, 1}) gravity::tell(k + 1, {.x = 0, .y = -gap * k, .rs = big, .walk = big * c * c / 2, .r = big * 1.2, .M = 20}); gravity::end(1 / 60.0); } };
    auto game_ = [&](double b) { float vx = float(c), vy = 0; double x = -4000, y = b; while (x < 4000) { double p = gravity::shine(x, y, vx, vy, 1 / 960.0); x += vx * p / 960; y += vy * p / 960; } return -std::atan2(vy, vx) * 180 / PI; };
    double m = big; for (int i = 0; i < 50; i++) m = big / (1 + m / (4 * apart)); // each one's own, lighter mass
    auto exact = [&](double b) { double x = -4000, y = b, a = 0, h = 0.25; while (x < 4000) { auto slope = [&](double x, double y) { double S = 0, gx = 0, gy = 0; for (double q : {0.0, -apart}) { double dy = y - q, r = len(x, dy), s = m / (4 * r); S += s; gx -= s * x / (r * r); gy -= s * dy / (r * r); } double k = 3 / (1 + S) + 1 / (1 - S); return Vec{gx * k, gy * k}; }; Vec g = slope(x + std::cos(a) * h / 2, y + std::sin(a) * h / 2); a += (g.y * std::cos(a) - g.x * std::sin(a)) * h; x += std::cos(a) * h; y += std::sin(a) * h; } return -a * 180 / PI; };
    source(0, 0, big); double first = game_(250), second = game_(250 + apart), alone = exact(250); two(apart); double both = game_(250);
    check("two holes bend light as the exact answer says", std::fabs(both / alone - 1) < 0.02, str("%.2f°, exactly %.2f°, each alone, added up: %.2f°", both, alone, first + second));
    double S = 2 * m / (4 * 0.5 * (80 - m / 2 + std::sqrt(80 * 80 - 80 * m))); check("between two holes the pulls cancel and clocks run at (1 - S)/(1 + S)", len(gravity::walker(0, -80).x, gravity::walker(0, -80).y) < 1e-6 * big * c * c && std::fabs(gravity::clock(0, -80) - (1 - S) / (1 + S)) < 1e-3, str("%.4f, expected %.4f", gravity::clock(0, -80), (1 - S) / (1 + S)));
    double far2 = std::fabs(gravity::walker(3000 > W / 2 ? W / 2 : 3000, -80).x); two(1e-3); two(apart); source(0, 0, big); double far1 = std::fabs(gravity::walker(3000 > W / 2 ? W / 2 : 3000, 0).x); check("together they weigh a little less than apart", far2 < 2 * far1 && far2 > 1.85 * far1, str("%.1f%% less", 100 * (1 - far2 / (2 * far1)))); }
  { // an orbit turns on by itself, as Mercury's does. Compared with u'' = GM/h² - u + 3GMu²/c², in tiny steps
    double GM = rs * c * c / 2, r0 = 300, v0 = 0.8 * std::sqrt(GM / r0), h = r0 * v0; source(0, 0, rs); double x = r0, y = 0; float vx = 0, vy = float(v0); double was = r0, turned = 0, a0 = 0; bool in = true; int turns = 0; const double dt = 1 / 960.0;
    for (int i = 0; i < 200000 && !turns; i++) { double p = gravity::fly(x, y, vx, vy, 1, dt); x += vx * p * dt; y += vy * p * dt; double a = std::atan2(y, x); turned += angDiff(a0, a); a0 = a; double r = len(x, y); if (in && r > was) in = false; else if (!in && r < was) turns++; was = r; }
    double u = 1 / r0, w = 0, q = 0, d = 1e-4; bool out = false; while (true) { double g = GM / (h * h) - u + 3 * GM * u * u / (c * c); w += g * d; u += w * d; q += d; if (!out && w < 0) out = true; if (out && w >= 0) break; }
    check("an orbit turns on by itself, like Mercury's", std::fabs((turned - TAU) / (q - TAU) - 1) < 0.1, str("%.1f° each time round, exactly %.1f°, Newton 0°", (turned - TAU) * 180 / PI, (q - TAU) * 180 / PI));
  }
  { source(0, 0, rs); double k = gravity::clock(1.75 * rs, 0), far = gravity::clock(2000, 0); check("clocks run slower near a hole", std::fabs(k - std::sqrt(1 - 1 / 1.75)) < 1e-6 && far > 0.99, str("%.0f%% at its edge, %.1f%% far away", k * 100, far * 100)); }
  { source(0, 0, rs, gravity::spun(rs, 0.7)); Vec a = gravity::dragged(100, 0), b = gravity::dragged(200, 0); check("a turning hole takes space along", a.y > 0 && std::fabs(a.x) < 1e-9 && std::fabs(a.y / b.y - 4) < 1e-6, str("%.1f units a second at 100, %.1f at 200", a.y, b.y)); }
  { begin(); hole(600, 700, 1000); pass(4); double x = holes::list[0]->x + 1180, y = holes::list[0]->y, before = std::fabs(gravity::walker(x, y).x); holes::forget(holes::list[0].get()); holes::list.clear(); pass(0.9); double still = std::fabs(gravity::walker(x, y).x); pass(0.2); double after = std::fabs(gravity::walker(x, y).x); check("a hole that vanishes is felt until the news arrives", still > before * 0.8 && after == 0, str("%.0f, after 0.9 s %.0f, after 1.1 s %.0f", before, still, after)); }
  { begin(); hole(1000, 700, 6e4); hole(1200, 700, 5.5e4); double radial = 0, across = 0, near = 0, far = 0; for (int i = 0; i < 720; i++) { pass(1 / 120.0); if (!gravity::waving()) continue; Vec a = gravity::ripple(1100 + 400, 700), b = gravity::ripple(1100 + 900, 700); radial = most(radial, std::fabs(a.x)); across = most(across, std::fabs(a.y)); near = across; far = most(far, std::fabs(b.y)); }
    check("a merger's wave moves things across its way, not along", across > 3 && radial < across * 0.25 && far < near * 0.7, str("%.1f units across and %.1f along at 400, %.1f at 900", across, radial, far)); Hole* h = holes::list.empty() ? nullptr : holes::list[0].get(); check("equal holes leave one that turns", h && holes::list.size() == 1 && h->turns > 0.6, h ? str("%.2f of the fastest, %.0f suns", h->turns, h->M) : "none"); }

  // cats: one always gets away, too many don't
  for (double M : {4.0, 20.0, 340.0, 6000.0, 1e5, 4e6}) {
    begin(); Hole& h = hole(700, 700, M); h.life = 1e9; auto flee = [&](int splits, double from) { player.reset(0, 700); player.safeT = 1e9; while (player.splits < splits) { player.splitCd = 0; player.coh = 100; player.boost = 1e9; if (!player.split()) break; } pass(3, {}); h.x = 700; h.y = 700; h.vx = h.vy = h.tvx = h.tvy = 0; h.kickT = 1e9; h.jet = 0; h.jetT = 1e9; pass(0.5); h.x = 700; h.y = 700; player.x = 700 + from; player.y = 700; player.vx = player.vy = 0; double least_ = from; for (int i = 0; i < 480; i++) { h.x = 700; h.y = 700; h.vx = h.vy = 0; pass(1 / 120.0, {.mx = 1}); least_ = least(least_, len(player.x - 700, player.y - 700)); } return Vec{len(player.x - 700, player.y - 700), least_}; };
    Vec one = flee(0, h.f.r + 12); check("one cat gets away from the very edge", one.x > h.f.r * 3 + 200 && one.y > h.f.r, str("%.0f suns: from %.0f to %.0f away in 4 s, never closer than %.0f", M, h.f.r + 12, one.x, one.y));
    double run = cfg.player.speed * mods.speed; for (int n : {16, 4, 2}) { double hold = 0; for (double r = h.f.r; r < 900; r += 2) { player.cats.resize(1); if (holes::holding(700 + r, 700, n, run * 0.81)) hold = r; } std::printf("       %2d cats: held within %.0f (the hole is %.0f wide)\n", n, hold, h.f.r); if (hold <= 0) continue;
      auto run_ = [&](double foldAt) { int q = n == 16 ? 4 : n == 4 ? 2 : 1; player.reset(0, 700); player.safeT = 1e9; while (player.splits < q) { player.splitCd = 0; player.coh = 100; if (!player.split()) break; } holes::list[0]->x = 700; pass(0.6); player.x = 700 + hold * 0.75; player.y = 700; player.vx = player.vy = 0; player.dead = false; for (int i = 0; i < 600; i++) { Hole& k = *holes::list[0]; k.x = 700; k.y = 700; k.vx = k.vy = 0; if (foldAt >= 0 && i / 120.0 >= foldAt && player.splits) { player.foldCd = 0; player.fold(); } pass(1 / 120.0, {.mx = 1}); for (auto& b : player.cats) if (len(b.x - 700, b.y - 700) < k.f.r + 6) return i / 120.0; } return 99.0; };
      double lost = run_(-1), saved = run_(0.7); check("         too many are caught, and folding within 0.7 s saves them", lost > 0.5 && lost < 4 && saved > 90, str("caught after %.1f s; folded: %s", lost, saved > 90 ? "away" : "caught")); }
  }

  for (double M : {20.0, 6000.0, 4e6}) { // two holes side by side pull harder than one, but one cat still gets away
    begin(); hole(700, 700, M); hole(700, 700, M); double r = holes::list[0]->f.r, gap = r * 7; auto hold = [&] { for (int k : {0, 1}) { Hole& h = *holes::list[size_t(k)]; h.x = 700 - k * gap; h.y = 700; h.vx = h.vy = h.tvx = h.tvy = 0; h.kickT = 1e9; h.jetT = 1e9; h.life = 1e9; } }; hold(); for (int i = 0; i < 60; i++) { hold(); pass(1 / 120.0); }
    hold(); player.x = 700 + r + 12; player.y = 700; player.vx = player.vy = 0; double near = r + 12; for (int i = 0; i < 480; i++) { hold(); pass(1 / 120.0, {.mx = 1}); near = least(near, len(player.x - 700, player.y - 700)); }
    check("one cat gets away from two holes side by side", near > r && player.x - 700 > r * 3 + 100, str("%.0f suns each: from %.0f to %.0f away in 4 s, never closer than %.0f", M, r + 12, player.x - 700, near)); }

  { // an elite that falls in is held until the tide has torn off its share, then it gets away
    int freed = 0, fell = 0, tries = 0; double inside = 0; for (double M : {300.0, 6e4, 4e6}) for (auto& kind : enemies::elites()) for (double from : {150.0, 260.0}) if (kind != "titan") { // a titan dies with its other half, wherever that falls in
      begin(); Hole& h = hole(1000, 700, M); player.x = 1900; player.y = 700; game.enemies.clear(); Enemy* e = game.add(kind, 1000 + from, 700 + from * 0.3); if (!e) continue; double in = -1; bool out = false; int id = e->id; tries++;
      for (int i = 0; i < 120 * 12 && !out; i++) { h.x = 1000; h.y = 700; h.vx = h.vy = 0; h.jetT = 1e9; h.jet = 0; player.x = 1900; player.y = 700; player.coh = 100; while (shots.n) shots.kill(0); Enemy* now = nullptr; for (Enemy* q : game.enemies.list()) if (q->id == id) now = q; if (!now) break; if (in < 0 && now->torn > 0) in = i / 120.0; if (now->loose > 0) { out = true; inside = most(inside, i / 120.0 - in); } game.step(1 / 120.0, {}); }
      freed += out; fell += in >= 0; }
    check("elites that fall into a hole lose their share and tear free", fell > tries / 2 && freed == fell && inside < 6, str("%d of %d fell in, %d got free, at most %.1f s after the first bite", fell, tries, freed, inside)); }

  // momentum
  { begin({"newton3"}); player.x = 300; player.y = 300; pass(0.4, {.mx = 1, .my = 0.6}); while (shots.n) shots.kill(0); double v0 = len(player.vx, player.vy); auto had = cfg.player.fireRate; cfg.player.fireRate = 1e-9; for (auto& k : player.cats) k.fireT = 1e9; pass(0.01); v0 = len(player.vx, player.vy); pass(2.5); double v1 = len(player.vx, player.vy); check("nothing slows the cats down but a push", std::fabs(v1 / v0 - 1) < 1e-3, str("%.1f, 2.5 s later %.1f", v0, v1));
    begin({"newton3"}); for (auto& k : player.cats) k.fireT = 1e9; world::wrap = true; pass(30, {.mx = 1}); double top = player.vx; world::wrap = false; cfg.player.fireRate = had; check("and nothing is faster than light", top < c && top > 0.9 * c, str("%.0f of %.0f after pushing for 30 s", top, c)); }
  std::printf("%d wrong\n", wrong); return wrong;
}
