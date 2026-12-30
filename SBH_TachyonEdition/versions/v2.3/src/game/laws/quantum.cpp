// Laws about measuring, chance and being in several places at once.
#include "game/laws/kit.h"
#include "space/gravity.h"
#include "space/inspiral.h"

namespace {
// ----- entanglement: enemies arrive in pairs, and what hurts one hurts both -----
struct Entangle : Law {
  Ref<Enemy> waiting;
  void start() override { waiting.clear(); }
  void stop() override { waiting.clear(); for (Enemy* e : game.enemies.list()) e->partner.clear(); }
  void onAdd(Enemy& e) override {
    if (e.boss || e.kind->id == "quark" || e.kind->id == "virtual" || e.kind->link != Link::None || e.harmless) return;
    if (waiting && !waiting->dead) { e.partner = waiting; waiting->partner = &e; waiting.clear(); } else waiting = &e;
  }
  void drawUnder(GpuCanvas& c) override {
    pen::glowing(c, [&] { c.lineWidth = 2; for (Enemy* e : game.enemies.list()) {
      Enemy* p = e->partner.get(); if (!p || p->dead || e->dead || e->id > p->id || e->spawning || p->spawning) continue; double lit = most(e->linkFlash, p->linkFlash); c.strokeStyle = ink(lit > 0 ? PAL[Hue::white] : PAL[Hue::gold], least(1, 0.3 + lit * 1.5));
      double x0 = cam.nearX(e->x), y0 = cam.nearY(e->y), dx = world::dx(p->x - e->x), dy = world::dy(p->y - e->y), d = len(dx, dy); if (!d) d = 1; int n = std::max(8, int(d / 14));
      c.beginPath(); for (int k = 0; k <= n; k++) { double f = double(k) / n, w = std::sin(f * TAU * 3 - game.t * 10) * 5 * std::sin(f * PI), x = x0 + dx * f - dy / d * w, y = y0 + dy * f + dx / d * w; if (k) c.lineTo(x, y); else c.moveTo(x, y); } c.stroke();
    } });
  }
};

// ----- h-bar = 1: enemies move in leaps (Game::moveEnemies does that), and everything is made of big pixels -----
struct Planck : Law {
  void start() override { sound::crush(true); }
  void stop() override { sound::crush(false); for (Enemy* e : game.enemies.list()) { if (e->leap.on) { e->x = e->leap.x; e->y = e->leap.y; } e->leap = {}; } }
  void post(Looks& p) override { if (settings.pixelate) p.pixel = most(p.pixel, 7 * screen.rs); }
  void drawUnder(GpuCanvas& c) override { // a dashed ring where an enemy close to the cats is about to land
    for (Enemy* e : game.enemies.list()) {
      auto& L = e->leap; if (e->dead || !L.on || L.gap <= 0) continue; double f = 1 - L.t / L.gap; if (f < 0.45 || world::dist2(L.x, L.y, game.target.x, game.target.y) > 300 * 300) continue;
      warn::ring(c, cam.nearX(L.x), cam.nearY(L.y), most(8, e->r), PAL[e->col], 0.2 + 0.5 * (f - 0.45) / 0.55, {3, 4}, 1.5);
    }
  }
};

// ----- Zeno: what you look at can't move -----
struct Zeno : Law {
  static constexpr double HALF = 0.4, FAR = 1300; Zeno() { parts = Slow; }
  static bool seen(double x, double y) { double dx = world::dx(x - player.x), dy = world::dy(y - player.y), d2 = dx * dx + dy * dy; return d2 <= FAR * FAR && (d2 < 1600 || std::abs(angDiff(player.aim, std::atan2(dy, dx))) < HALF); }
  double slow(Enemy*, double x, double y, Kind k, Enemy* who) override { if (k == Kind::Bullet) return seen(x, y) ? 0 : 1; if (k != Kind::Enemy) return 1; return seen(x, y) ? (who && who->boss ? 0.3 : 0) : 1.6; }
  void drawUnder(GpuCanvas& c) override {
    if (player.dead) return; double x = cam.nearX(player.x), y = cam.nearY(player.y), a = player.aim; Rgb cy = PAL[Hue::cyan];
    c.fillStyle = c.radial(x, y, 20, x, y, FAR, {{0, ink(cy, 0.09)}, {0.6, ink(cy, 0.03)}, {1, ink(cy, 0)}}); c.beginPath(); c.moveTo(x, y); c.arc(x, y, FAR, a - HALF, a + HALF); c.closePath(); c.fill();
    for (double s : {-HALF, HALF}) warn::line(c, x, y, x + std::cos(a + s) * FAR, y + std::sin(a + s) * FAR, cy, 0.35, 1.5, {6, 10});
  }
};

// ----- Schrodinger's enemies: whoever dies goes into a box, and might not be dead -----
struct Undead : Law {
  struct Box { double x, y, t; const EnemyKind* kind; }; vector<Box> boxes; static constexpr double WAIT = 2.4;
  void start() override { boxes.clear(); } void stop() override { boxes.clear(); }
  void onKill(Enemy& e) override { if (!e.boss && !e.zombie && !e.noBox && e.kind->id != "virtual" && e.kind->id != "quark") boxes.push_back({e.x, e.y, 0, e.kind}); }
  void update(double dt) override {
    for (size_t k = boxes.size(); k-- > 0;) {
      boxes[k].t += dt; Box b = boxes[k]; int shot = -1; for (int i = 0; i < shots.n; i++) if (world::dist2(shots[i].x, shots[i].y, b.x, b.y) < 400) { shot = i; break; }
      if (shot < 0 && b.t < WAIT) continue; boxes.erase(boxes.begin() + long(k)); auto says = [&](const char* s, int hue, double size, int dots, double speed) { fx::text(b.x, b.y - 18, s, hue, {.size = size, .serif = true}); fx::burst(b.x, b.y, dots, speed, hue, {.life = 0.5}); };
      if (shot >= 0) { shots.kill(shot); says("observed: |dead⟩", Hue::white, 13, 14, 160); game.addScore(150, b.x, b.y + 14); sfx("pop"); continue; }
      if (chance(0.5)) { says("|dead⟩", Hue::dim, 14, 10, 100); continue; }
      Extra o; o.zombie = true; if (Enemy* z = game.add(b.kind->id, b.x, b.y, o)) z->hp = most(1, std::ceil(z->hp * 0.6)); says("|alive⟩!", Hue::green, 16, 18, 200); sfx("zombie");
    }
  }
  void drawUnder(GpuCanvas& c) override {
    Rgb edge = hex(0xd9c9a8); for (auto& b : boxes) {
      double f = b.t / WAIT, j = f * f * 4, x = cam.nearX(b.x) + rnd(-0.5, 0.5) * j, y = cam.nearY(b.y) + rnd(-0.5, 0.5) * j; c.strokeStyle = edge; c.lineWidth = 2; // it shakes more and more
      c.fillStyle = hex(0x2a2140); c.fillRect(x - 13, y - 9, 26, 22); c.strokeRect(x - 13, y - 9, 26, 22); c.fillStyle = hex(0x3a2f55); c.beginPath(); c.poly({{x - 13, y - 9}, {x - 6, y - 16}, {x + 20, y - 16}, {x + 13, y - 9}}); c.fill(); c.stroke();
      c.beginPath(); c.poly({{x + 13, y + 13}, {x + 20, y + 6}, {x + 20, y - 16}}, false); c.stroke(); pen::word(c, "?", x, y + 2, {Type::HudBold, 14}, hex(0xffcf4a), Base::Middle); pen::arc(c, x, y, 22, -PI / 2, -PI / 2 + TAU * (1 - f), ink(WHITE, 0.4), 2);
    }
  }
};

// ----- your shots are waves: bullets.cpp and fight.cpp ask for this one -----
struct Duality : Law {};

// ----- vacuum fluctuations: pairs pop out of nothing, fly apart and annihilate -----
struct Vacuum : Law {
  double next = 1; void start() override { next = 1; } void stop() override { for (Enemy* e : vector<Enemy*>(game.enemies.list())) if (e->kind->id == "virtual" && !e->dead) game.kill(*e, "clear", true); }
  void update(double dt) override {
    if (rnd() < dt * 8) grid::impulse(rnd(W), rnd(H), rnd(-120, 120), 90); if ((next -= dt) > 0) return; next = rnd(0.55, 1.05) * (lab() ? 1.4 : 1);
    Vec p = game.farPoint(200, 120); Extra o; o.angle = rnd(TAU); Enemy* a = game.add("virtual", p.x, p.y, o); o.angle += PI; o.anti = true; Enemy* b = game.add("virtual", p.x, p.y, o); if (a && b) { a->other = b; b->other = a; } fx::ring(p.x, p.y, 4, 40, 0.35, Hue::white, 2); sfx("pop");
  }
};

// ----- Pauli gates: X mirrors the arena, Z reverses every bullet, Y does both -----
struct Pauli : Law {
  double t = 5; int k = 0; char gate() const { return "XZY"[k % 3]; }
  void start() override { t = 5; k = 0; }
  void update(double dt) override { if ((t -= dt) <= 0) { t = 6.2; apply(gate()); k++; } }
  static void mirror() {
    auto flip = [](auto& o) { o.x = W - o.x; o.vx = -o.vx; }; flip(player); for (auto& b : player.cats) { b.ox = -b.ox; b.x = W - b.x; }
    for (Enemy* e : game.enemies.list()) { flip(*e); e->leap.x = W - e->leap.x; e->leap.lx = W - e->leap.lx; for (auto& p : e->copies) { p.dx = -p.dx; p.a = PI - p.a; } for (size_t i = 1; i < e->past.size(); i += 3) e->past[i] = float(W - e->past[i]); if (e->kind->mirrored) e->kind->mirrored(*e); }
    for (auto& T : game.triads) { flip(*T); T->a = PI - T->a; T->way = -T->way; } for (auto& p : game.pickups) flip(p); for (auto& s : game.spawns) s.x = W - s.x; for (auto& h : holes::list) flip(*h); gravity::mirror(); holes::mirror(); laws::flipBoxes(); laws::flipHoles(); for (auto& b : game.blasts) b.x = W - b.x;
    for (int i = 0; i < bullets.n; i++) { auto& b = bullets[i]; b.x = float(W - b.x); b.vx = -b.vx; } for (int i = 0; i < shots.n; i++) { auto& b = shots[i]; b.x = float(W - b.x); b.vx = -b.vx; } cam.x = W - cam.x; grid::reset();
  }
  static void reverse() { // the phase of every cat flips as well
    for (auto& b : player.cats) if (b.bits & 1) { b.re = -b.re; b.im = -b.im; } else { double r = b.re; b.re = -b.im; b.im = r; }
    for (int i = 0; i < bullets.n; i++) { bullets[i].vx = -bullets[i].vx; bullets[i].vy = -bullets[i].vy; }
  }
  static void apply(char g) {
    if (g != 'Z') mirror(); if (g != 'X') reverse(); game.post.invert = 1; game.post.glitch = 0.9; cam.shake(0.35); sfx("gate");
    banner(string(1, g) + " GATE", g == 'X' ? "Bit flip: the universe is mirrored." : g == 'Z' ? "Phase flip: every bullet reverses." : "Both. Good luck.", 1.1);
  }
  bool hasHud() override { return true; }
  void hud(Canvas& c, double x, double y) override { if (t < 2.2) hudLine(c, str("%c GATE IN %d", gate(), int(std::ceil(t))), x, y, std::sin(game.now * 20) > 0 ? hex(0xff3b55) : hex(0xece7ff)); }
};

// ----- superposed enemies: only one copy of each is real -----
struct Superpos : Law {
  void onAdd(Enemy& e) override {
    if (e.boss || e.kind->id == "quark" || e.kind->id == "virtual" || e.kind->id == "turret") return; e.copies = {{}};
    for (int k = game.wave >= 20 || chance(0.5) ? 2 : 1; k > 0; k--) { double a = rnd(TAU), r = rnd(60, 95); e.copies.push_back({std::cos(a) * r, std::sin(a) * r, a, r}); }
  }
  void update(double dt) override { for (Enemy* e : game.enemies.list()) for (auto& p : e->copies) if (p.r) { p.a += dt * 0.9; p.dx = std::cos(p.a) * p.r; p.dy = std::sin(p.a) * p.r; } }
  void stop() override { for (Enemy* e : game.enemies.list()) e->copies.clear(); }
};

// ----- uncertainty: moving blurs where they are, standing still where they are going -----
// even: random pushes add up like a random walk. With shorter steps there are more of them, so each has to be a little stronger
struct Uncertainty : Law {
  double dx = 0, dp = 0, even = 1; Uncertainty() { parts = Acc | Rot; } void start() override { dx = dp = 0; }
  void update(double dt) override { even = std::sqrt(1 / 120.0 / most(dt, 1e-5)); double v = catSpeed() / cfg.player.speed, k = damp(4, dt); dx += (clamp(v, 0, 1) * 75 - dx) * k; dp += ((1 - clamp(v * 1.5, 0, 1)) * 240 - dp) * k; }
  void acc(Enemy*, double, double, Kind k, Vec& o, double) override { if (k == Kind::Enemy) { o.x += gauss() * dp * 6 * even; o.y += gauss() * dp * 6 * even; } }
  double rot(Enemy*, double, double, Kind k) override { return k == Kind::Bullet ? gauss() * dp * 0.016 * even : 0; }
  bool hasHud() override { return true; }
  void hud(Canvas& c, double x, double y) override { hudLine(c, str("Δx = %.0f   Δp = %.0f", dx, dp), x, y, hex(0xece7ff), true); }
};

// ----- many worlds: lost cats keep fighting for a while (measure.cpp), and two ghosts fight beside you -----
struct ManyWorlds : Law {
  void start() override { for (int k = 0; k < 2; k++) { Ghost g; g.ox = k ? 70 : -70; g.oy = 40; g.life = g.whole = 1e9; g.hue = phaseIndex(k ? TAU / 4 : TAU * 0.75); g.stays = true; player.ghosts.push_back(g); } }
  void stop() override { std::erase_if(player.ghosts, [](Ghost& g) { return g.stays; }); }
};
}
void laws::flipBoxes() { for (auto& b : static_cast<Undead&>(get(LawId::zombie)).boxes) b.x = W - b.x; }
bool laws::boxesLeft() { return on(LawId::zombie) && !static_cast<Undead&>(get(LawId::zombie)).boxes.empty(); }
double laws::blur() { return on(LawId::uncertainty) ? static_cast<Uncertainty&>(get(LawId::uncertainty)).dx : 0; }
void laws::quantum() {
  put(LawId::entangle, std::make_unique<Entangle>()); put(LawId::planck, std::make_unique<Planck>()); put(LawId::zeno, std::make_unique<Zeno>()); put(LawId::zombie, std::make_unique<Undead>()); put(LawId::duality, std::make_unique<Duality>());
  put(LawId::vacuum, std::make_unique<Vacuum>()); put(LawId::pauli, std::make_unique<Pauli>()); put(LawId::superpos, std::make_unique<Superpos>()); put(LawId::uncertainty, std::make_unique<Uncertainty>()); put(LawId::manyworlds, std::make_unique<ManyWorlds>());
}
