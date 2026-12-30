// Black holes that merge: nobody jumps, momentum lasts, waves carry off as much as Peters and Mathews say, the countdown is about right, three of them
// and very unequal ones find each other, also across the edges, and there is time to fold. In the laboratory, without a window.
#include "core/files.h"
#include "core/rng.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/cabinet.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "space/gravity.h"
#include "space/inspiral.h"
#include <cstdio>
#include <map>

static int wrong = 0; static const double dt = 1 / 120.0;
static void check(const char* what, bool ok, const string& got) { if (!ok) wrong++; std::printf("%s  %s (%s)\n", ok ? "ok   " : "WRONG", what, got.c_str()); std::fflush(stdout); }
static void lab(vector<string> suspended = {}) {
  game.newRun(Mode::Lab, 1, {.difficulty = "graduate"}); game.state = State::Playing; game.spawns.clear(); game.enemies.clear(); weather::clear(); weather::next = 1e9; holes::clear(); laws::set(suspended); holes::clear(); player.x = player.y = 100; player.safeT = 1e9; game.stats.mergers = 0;
}
static Hole& hole(double x, double y, double M, double vx = 0, double vy = 0) { Hole& h = *holes::add(x, y, M, {.arrive = 0}); h.born = 1; h.kickT = h.jetT = 1e9; h.vx = h.tvx = vx; h.vy = h.tvy = vy; return h; }
struct Dance { double t = 0, fastest = 0, guess = 0; int left = 0, mergers = 0, outside = 0, stuck = 0; vector<double> warned; };
static Dance run(double longest) { // until they are one, looking at every step
  Dance o; std::map<int, Vec> was; std::map<int, std::pair<double, double>> begun; /* by the wave's number: when, and what the countdown said */ int n = game.stats.mergers;
  while (o.t < longest) {
    struct Was { int wave, a, b; }; vector<Was> before; for (auto& p : holes::pairs) if (p->a && p->b) before.push_back({p->wave, p->a->id, p->b->id}); auto there = [](int id) { for (auto& h : holes::list) if (h->id == id) return true; return false; }; holes::update(dt); o.t += dt;
    for (auto& p : holes::pairs) if (!begun.count(p->wave)) begun[p->wave] = {o.t, p->left};
    for (auto& h : holes::list) { if (auto k = was.find(h->id); k != was.end()) o.fastest = most(o.fastest, world::dist(h->x, h->y, k->second.x, k->second.y) / dt / gravity::C); was[h->id] = {h->x, h->y}; if (!world::wrap && (h->x < 0 || h->x > W || h->y < 0 || h->y > H)) o.outside++; }
    if (game.stats.mergers > n) { n = game.stats.mergers; for (auto [w, a, b] : before) { if (!there(a) && !there(b) && begun.count(w)) { o.warned.push_back(o.t - begun[w].first); o.guess = begun[w].second; } } if (holes::list.size() < 2) break; }
  }
  for (auto& p : holes::pairs) if (p->here && begun.count(p->wave) && o.t - begun[p->wave].first > 25) o.stuck++;
  o.left = int(holes::list.size()); o.mergers = n; return o;
}

int main() {
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); save::load(); screen.set(1280, 720, 1); cam.fit();
  for (auto [m1, m2] : {std::pair{1.8, 1.5}, {30.0, 30.0}, {60.0, 20.0}, {6000.0, 20.0}, {6e4, 5.5e4}, {1e6, 10.0}}) {
    lab(); holes::twins(1100, 700, m1, m2); Dance o = run(40); double w = o.warned.empty() ? 0 : o.warned[0];
    check(str("%g + %g suns become one", m1, m2).c_str(), o.mergers == 1 && o.left == 1 && o.fastest < 0.62 && w > 1.4 && w < 9 && !o.outside && std::fabs(o.guess / w - 1) < 0.25, str("%.1f s after the warning, the countdown began at %.1f, fastest %.2f c", w, o.guess, o.fastest));
  }
  { // two of them alone, without the drift, which pushes from outside. Equal masses give no recoil
    lab(); holes::twins(1100, 700, 30, 30); Hole &a = *holes::list[0], &b = *holes::list[1]; for (Hole* h : {&a, &b}) { h->vx += 40; h->vy -= 25; } double worst = 0;
    for (int i = 0; i < 3000 && holes::list.size() > 1; i++) { holes::fall(dt); if (holes::list.size() > 1) worst = most(worst, len((a.vx + b.vx) / 2 - 40, (a.vy + b.vy) / 2 + 25)); }
    Hole& h = *holes::list[0]; check("both together keep their momentum, and so does the new hole", holes::list.size() == 1 && worst < 0.01 && len(h.vx - 40, h.vy + 25) < 0.5, str("off by %.4f, then %.1f %.1f", worst, h.vx, h.vy));
  }
  { // the rate against the formula for a circle, 32/5 G³ m₁ m₂ M / (c⁵ d⁴) of the speed that turns, half as much as da/dt / a
    double s = 2 * holes::facts(30).r, d = s * 4, GM = holes::RS * s * sq(gravity::C) / 2, want = 5 * 32.0 / 5 * 0.25 * std::pow(GM, 3) / (std::pow(gravity::C, 5) * std::pow(d, 4)), got = holes::lossRate(0.25, d, s, 0); check("waves take as much as the formula says", std::fabs(got / want - 1) < 1e-6, str("%.5f and %.5f a second", got, want));
  }
  { lab(); hole(700, 700, 30); hole(1400, 620, 30); hole(1000, 1100, 60); Dance o = run(60); check("three holes become one", o.left == 1 && o.mergers == 2 && o.fastest < 0.65, str("after %.1f s, fastest %.2f c", o.t, o.fastest)); }
  { lab({"tunnel"}); holes::clear(); hole(2150, 700, 30, 0, -40); hole(120, 700, 30, 0, 40); Dance o = run(30); double x = holes::list[0]->x; check("across the edge", o.left == 1 && o.fastest < 0.62 && x >= 0 && x <= W && (x > 1700 || x < 500), str("at x = %.0f", x)); }
  { lab(); holes::twins(1100, 700, 340, 300); for (int i = 0; i < 2400 && (holes::pairs.empty() || holes::pairs[0]->on < 1); i++) holes::update(dt); auto turn = [] { return holes::pairs.empty() ? 0 : holes::pairs[0]->turn; }; double before = turn(); for (auto& h : holes::list) { h->x = W - h->x; h->vx = -h->vx; } gravity::mirror(); holes::mirror(); for (int i = 0; i < 12; i++) holes::update(dt); double after = turn(); Dance o = run(30); check("a mirrored pair goes on the other way round", before * after < 0 && o.left == 1 && o.fastest < 0.65, str("%.1f, then %.1f a second", before, after)); }
  { lab(); holes::twins(1100, 700, 30, 30, {.life = 1.5}); Dance o = run(20); for (int i = 0; i < 300; i++) holes::update(dt); check("a merger you were told about still happens when its time is up, then the hole leaves", o.mergers == 1 && holes::list.empty(), str("%d merger, %zu holes", o.mergers, holes::list.size())); }
  { lab(); holes::twins(1100, 700, 30, 30); for (int i = 0; i < 180; i++) holes::update(dt); size_t n = holes::pairs.size(); holes::list[1]->fade = 0.5; for (int i = 0; i < 240; i++) holes::update(dt); check("a pair that loses one is forgotten", n == 1 && holes::pairs.empty() && holes::list.size() == 1 && !holes::list[0]->pair, str("%zu, then %zu", n, holes::pairs.size())); }
  { // as they come in a run: the holes of the law, wherever they drift
    vector<double> warned; int merged = 0, possible = 0, stuck = 0; double fastest = 0; auto R = [](double a, double b) { return std::pow(10, rnd(a, b)); };
    for (int k = 0; k < 120; k++) { lab(); vector<double> M = k % 2 ? vector<double>{R(2.3, 3.6), R(0.25, 0.42)} : vector<double>{R(3.8, 4.9), R(1, 1.9), R(0.6, 1)}; for (size_t i = 0; i < M.size(); i++) holes::spawn({.M = M[i], .arrive = 0.1 + double(i)}); possible += int(M.size()) - 1; Dance o = run(45); merged += o.mergers; stuck += o.stuck; fastest = most(fastest, o.fastest); warned.insert(warned.end(), o.warned.begin(), o.warned.end()); }
    std::sort(warned.begin(), warned.end()); double low = warned[size_t(double(warned.size()) * 0.15)], few = warned[warned.size() / 20], mid = warned[warned.size() / 2], high = warned.back();
    check("in a run they find each other, never get stuck, and leave time to fold", merged > possible * 0.4 && !stuck && fastest < 0.75 && warned[0] > 0.9 && low > 1.4 && high < 14, str("%d of %d, the warning at least %.1f s, 5%% under %.1f s, 15%% under %.1f, half under %.1f, at most %.1f; fastest %.2f c", merged, possible, warned[0], few, low, mid, high, fastest));
  }
  { lab(); for (int i = 0; i < 24; i++) holes::add(300 + 320 * (i % 6), 300 + 260 * (i / 6), std::pow(10, rnd(0.3, 4)), {.arrive = 0})->born = 1; double t0 = app::seconds(), slowest = 0; int n = 0; for (; n < 240; n++) { double a = app::seconds(); holes::update(dt); slowest = most(slowest, app::seconds() - a); } check("24 of them at once are quick enough", (app::seconds() - t0) / n < 0.002, str("%.2f ms a step, at most %.2f", (app::seconds() - t0) / n * 1000, slowest * 1000)); }
  lab(); check("a new run starts without them", holes::pairs.empty() && holes::list.empty(), ""); std::printf(wrong ? "%d WRONG\n" : "all as it should be\n", wrong); return wrong != 0;
}
