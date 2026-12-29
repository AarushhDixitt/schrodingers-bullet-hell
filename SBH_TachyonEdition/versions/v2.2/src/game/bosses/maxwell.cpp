// Maxwell's Demon: a wall splits the arena. The demon rides on it, lets fast (red) molecules into your half and slow (blue)
// ones into the other, and writes a bit into its memory for each. When the memory is full it has to stop and erase it.
#include "game/bosses/kit.h"
#include "core/text.h"

namespace {
constexpr int MEMORY = 64, LIGHTS = 16; constexpr double DOOR = 220; // bits, and the lights around it that show them; how high the door is

void demonFace(Canvas& c, double x, double y, double k, double look, bool dizzy, double t) {
  c.save(); c.translate(x, y); c.scale(k); c.fillStyle = hex(0x1a0d14); c.strokeStyle = hex(0xffb08a); c.lineWidth = 2;
  for (int d : {-1, 1}) { c.beginPath(); c.moveTo(d * 16, -32); c.quadraticCurveTo(d * 30, -52, d * 38, -62); c.quadraticCurveTo(d * 28, -44, d * 30, -26); c.closePath(); c.fill(); c.stroke(); } // horns
  c.fillStyle = c.linear(-40, 0, 40, 0, {{0, hex(0xff4a3d)}, {0.48, hex(0x7a1f3a)}, {0.52, hex(0x1f3a7a)}, {1, hex(0x4ab0ff)}}); c.dot(0, 0, 40); pen::circle(c, 0, 0, 40, ink(WHITE, 0.55), 2.5); // half hot, half cold
  Rgb dark = hex(0x12091a);
  for (int d : {-1, 1}) {
    c.fillStyle = WHITE; c.beginPath(); c.ellipse(d * 14, -8, 9, 11); c.fill();
    if (dizzy) { c.lineWidth = 2; c.strokeStyle = dark; c.beginPath(); for (int i = 0; i < 18; i++) { double a = i * 0.7 + t * 9 * d, r = i * 0.42, px = d * 14 + std::cos(a) * r, py = -8 + std::sin(a) * r; if (i) c.lineTo(px, py); else c.moveTo(px, py); } c.stroke(); }
    else pen::spot(c, d * 14 + std::cos(look) * 4, -8 + std::sin(look) * 5, 4.2, dark);
  }
  pen::arc(c, 0, 8, 18, 0.25, PI - 0.25, dark, 3); c.fillStyle = WHITE; for (int i = -2; i <= 2; i++) { double yy = 20 - std::abs(i) * 1.6; c.beginPath(); c.poly({{i * 6 - 2.5, yy}, {i * 6 + 2.5, yy}, {i * 6.0, yy + 5}}); c.fill(); } // grin
  c.restore();
}

class Maxwell : public Fighter {
  double wallX = W / 2, wallTo = W / 2, doorY = 640, open = 0, doorT = 3.2, erase = 0, look = 0, partition = 0; bool doorWant = false; // erase: seconds left of erasing
  int bits = 0, catSide = 0; string tape; std::array<int, LIGHTS> lit{}; double heat[2] = {300, 300}, heatT = 0; // how warm the two halves are
  struct Mark { double x, y, t, length; }; vector<Mark> marks;

  static int side() { return player.x >= world::wall.x ? 1 : -1; }
  double anyY() const { return clamp(b.y + rnd(-220, 220), 30, H - 30); }
  void write(char bit) { if (bits % (MEMORY / LIGHTS) == 0 && bits < MEMORY) lit[size_t(bits * LIGHTS / MEMORY)] = bit == '1' ? Hue::red : Hue::ice; bits++; tape += bit; if (tape.size() > 40) tape.erase(0, 1); }
  void more(int n) { string was = tape; while (n-- > 0) write('1'); tape = was; } // heat it only counts
  void molecule(int to, bool hot, double y, double k = 1) {
    double v = (hot ? rnd(235, 295) : rnd(100, 135)) * k * (phase >= 3 ? 1.12 : 1);
    shot(wallX + to * 16, y, (to > 0 ? 0 : PI) + rnd(-1.05, 1.05), v, {.hue = hot ? Hue::red : Hue::ice, .r = hot ? 6.0 : 7.0, .life = hot ? 7.5 : 9, .bounces = 4, .molecule = true}); write(hot ? '1' : '0');
  }
  void setWall() {
    doorY = clamp(b.y < H / 2 ? b.y + 200 : b.y - 200, DOOR / 2 + 30, H - DOOR / 2 - 30);
    world::wall = {true, wallX, 8, doorY - DOOR / 2 * open, doorY + DOOR / 2 * open, open > 0.55};
  }
  void measureHeat(double dt) {
    if ((heatT -= dt) > 0) return; heatT = 0.35; double sum[2] = {0, 0}; int n[2] = {0, 0};
    for (int i = 0; i < bullets.n; i++) if (bullets[i].molecule) { int k = bullets[i].x < wallX ? 0 : 1; sum[k] += sq(bullets[i].vx) + sq(bullets[i].vy); n[k]++; }
    for (int k : {0, 1}) heat[k] += ((n[k] ? 40 + sum[k] / n[k] * 0.0042 : 40) - heat[k]) * 0.5;
  }
  void caught() { // your shots knock molecules out of the air, and it has to write each of them down
    for (int j = 0; j < shots.n; j++) for (int i = bullets.n - 1; i >= 0; i--) {
      Bullet& m = bullets[i]; if (!m.molecule || sq(m.x - shots[j].x) + sq(m.y - shots[j].y) >= sq(m.r + 4)) continue;
      shots[j].life = 0; fx::spawn(m.x, m.y, 0, 0, 0.3, 6, m.hue); bullets.kill(i); if (erase <= 0) write('1'); break;
    }
  }
  void slide(double dt) { // a moving wall shoves molecules ahead of it, and they come off faster
    double old = wallX; wallX += (wallTo - wallX) * damp(1.6, dt); b.x = wallX; double dx = wallX - old; if (std::abs(dx) <= 0.01) return; float s = dx > 0 ? 1 : -1;
    for (int i = 0; i < bullets.n; i++) { Bullet& m = bullets[i]; if ((dx > 0 && m.x > old - 10 && m.x < wallX + 9) || (dx < 0 && m.x < old + 10 && m.x > wallX - 9)) { m.x = float(wallX + s * 10); m.vx = s * std::abs(m.vx) + float(dx / dt * 1.6); } }
  }
  bool think(double dt) override {
    look = toCat(); measureHeat(dt); caught();
    if (erase > 0) { // Landauer: forgetting costs energy, so it cannot fight while it pays
      open += (1 - open) * damp(6, dt); setWall(); if ((erase -= dt) <= 0) { bits = 0; tape.clear(); game.bossLine("Memory clear. Back to work."); } return false;
    }
    b.y += (clamp(player.y + (phase >= 2 ? std::sin(b.t * 0.9) * 170 : 0), 160, H - 160) - b.y) * damp(phase >= 3 ? 1.5 : 1, dt); // rides along the wall, following the cat
    if ((doorT -= dt) <= 0) { doorWant = !doorWant; doorT = doorWant ? 2.6 : rnd(3.4, 4.8); if (doorWant) sfx("door"); }
    open += ((doorWant || (doing("shutter") && std::sin(at * 8) > 0) ? 1 : 0) - open) * damp(9, dt); slide(dt); setWall(); if (bits < MEMORY) return true;
    erase = 4; stop(); wallTo = W / 2; marks.clear(); banner("ERASING MEMORY", str("Forgetting %d bits costs %d kT ln 2. It cannot fight or defend itself while it pays.", MEMORY, MEMORY), 2); sfx("window"); say(-80, "kT ln 2", Hue::ice, 22, 1.6); sfx("erase"); return false;
  }

 public:
  Maxwell(Enemy& e) : Fighter(e, "maxwell") {
    b.y = 420; glows = false; setWall();
    move("effuse").fire = [this](double) { int s = side(); molecule(s, true, anyY()); if (rnd() < 0.3) molecule(-s, false, anyY()); };
    move("blackbody").fire = [this](double) {
      for (int k = 0; k < 22; k++) { double a = k / 22.0 * TAU + b.t, v = rnd(120, 270); shot(b.x + std::cos(a) * 44, b.y + std::sin(a) * 44, a, v, {.hue = v > 240 ? Hue::white : v > 200 ? Hue::orange : Hue::red, .r = 6.5, .life = 7, .bounces = 1}); } more(4); sfx("bossShot");
    };
    auto& p = move("piston");
    p.tick = [this](double, double) { wallTo = at < 3.8 ? W / 2 + side() * (phase >= 3 ? 400 : 330) : W / 2; };
    p.fire = [this](double) { molecule(side(), true, anyY(), 0.85); }; p.end = [this] { wallTo = W / 2; };
    move("shutter").fire = [this](double) { if (open <= 0.6) { reload = 0; return; } int s = side(); shot(wallX + s * 14, rnd(world::wall.d0 + 10, world::wall.d1 - 10), (s > 0 ? 0 : PI) + rnd(-0.7, 0.7), rnd(250, 310), {.hue = Hue::red, .r = 6, .life = 7, .bounces = 3, .molecule = true}); more(1); };
    move("convect").fire = [this](double) { double x = wallX + side() * 380, y = H / 2 + std::sin(at * 1.3) * 300; for (int k = 0; k < 4; k++) { double a = at * 3 + k * PI / 2; shot(x + std::cos(a) * 60, y + std::sin(a) * 60, a + PI / 2, 210, {.hue = Hue::orange, .r = 6, .life = 6.5, .turn = 1.3, .bounces = 3, .molecule = true}); } more(2); };

    auto& s = move("szilard"); // a partition of slow shots across your half, then heat is poured into the part you are in
    s.start = [this] { double x0 = side() > 0 ? wallX + 30 : 30, x1 = side() > 0 ? W - 30 : wallX - 30; partition = clamp(player.y + (player.y > H / 2 ? -150 : 150), 260, H - 260); for (double x = x0; x <= x1; x += 34) volley::fire(x, partition, 0, 0, {.hue = Hue::white, .r = 6, .life = 4.6, .delay = 0.5 * tele()}); sfx("door"); };
    s.fire = [this](double) { if (at >= 1.1) molecule(side(), true, player.y < partition ? rnd(50, partition - 30) : rnd(partition + 30, H - 50)); };

    auto& l = move("landauer"); // the bill: a bit is erased wherever your cats are
    l.start = [this] { marks.clear(); }; l.fire = [this](double) { for (size_t k = 0; k < player.cats.size() && k < 8; k++) marks.push_back({player.cats[k].x, player.cats[k].y, 0, 1.05 * tele()}); sfx("shutter"); };
    l.tick = [this](double dt, double) { std::erase_if(marks, [&](Mark& m) { if ((m.t += dt) < m.length) return false; volley::ring(m.x, m.y, 10, 170, {.hue = Hue::red, .r = 6.5}, rnd(TAU)); player.hit(player.near(m.x, m.y, 34), name); fx::ring(m.x, m.y, 5, 60, 0.3, Hue::red, 3); return true; }); };
    l.draw = [this](Canvas& c) { for (auto& m : marks) { double f = m.t / m.length; warn::ring(c, m.x, m.y, 34 + 40 * (1 - f), PAL[Hue::red], 0.3 + 0.6 * f, {4, 5}); pen::word(c, "1", m.x, m.y + 5, Font{Type::HudBold, 13}, ink(PAL[Hue::red], 0.8)); } };
  }

  void constrain() override { // only the door lets a cat through
    auto& w = world::wall; double m = w.hw + 16; if (w.open && player.y > w.d0 + 12 && player.y < w.d1 - 12) { catSide = side(); return; }
    int s = catSide ? catSide : side(); if ((player.x - w.x) * s < m) { player.x = w.x + s * m; player.vx = s > 0 ? most(0, player.vx) : least(0, player.vx); } catSide = s;
  }
  const char* window() override { return erase > 0 ? "ERASING" : nullptr; }
  bool touches(double x, double y, double r) override { return within(x, y, 38 + r); }
  void cleanup() override { world::wall = {}; }
  void onDeath() override {
    for (int k = 0; k < 50; k++) { double a = rnd(TAU), v = rnd(100, 480); fx::text(b.x, b.y, chance(0.5) ? "0" : "1", k % 2 ? Hue::red : Hue::ice, {.size = rnd(14, 26), .life = rnd(1, 2), .vx = std::cos(a) * v, .vy = std::sin(a) * v, .drag = 1.4}); }
    lastWords("“Information is physical.”", Hue::ice, -120);
  }

  void hud(Canvas& c, double x, double y) override {
    int mine = player.x < wallX ? 0 : 1; bool weak = erase > 0; const double w = 260;
    pen::word(c, str("your side %.0f K   ·   other side %.0f K", heat[mine], heat[1 - mine]), x, y, Font{Type::Text, 16}, hex(0xece7ff));
    pen::word(c, weak ? "ERASING MEMORY · WEAK" : str("DEMON MEMORY %d / %d BITS · SHOOT MOLECULES TO FILL IT", std::min(MEMORY, bits), MEMORY), x, y + 18, Font{Type::HudBold, 10}, weak ? PAL[Hue::cyan] : hex(0x9a93c4));
    c.fillStyle = ink(0xece7ff, 0.12); c.fillRect(x - w / 2, y + 26, w, 4); c.fillStyle = PAL[weak ? Hue::cyan : Hue::red]; c.fillRect(x - w / 2, y + 26, w * least(1, weak ? erase / 4 : double(bits) / MEMORY), 4);
  }
  void drawUnder(Canvas& c) override { // both halves glow in the colour of their temperature
    pen::glowing(c, [&] { for (int k : {0, 1}) { Rgb t = warmth(k); c.fillStyle = c.linear(wallX, 0, k ? W : 0, 0, {{0, ink(t, 0.13)}, {1, ink(t, 0.02)}}); if (k) c.fillRect(wallX, 0, W - wallX, H); else c.fillRect(0, 0, wallX, H); } });
  }
  void lights(Canvas& c) const { // its memory, four bits to a light, from its left ear around to the right one. Forgetting puts them out again, the last one first
    bool weak = erase > 0; double full = weak ? erase / 4 * LIGHTS : double(bits) * LIGHTS / MEMORY; bool nearly = !weak && full >= LIGHTS * 0.75;
    for (int k = 0; k < LIGHTS; k++) {
      double a = (220 - 260.0 * k / (LIGHTS - 1)) * PI / 180, x = b.x + std::cos(a) * 78, y = b.y + std::sin(a) * 78, on = clamp(full - k, 0, 1); int hue = weak ? int(Hue::cyan) : lit[size_t(k)];
      pen::spot(c, x, y, 5.5, hex(0x12091a)); pen::circle(c, x, y, 5.5, ink(0xece7ff, 0.35), 1.2); if (on <= 0) continue;
      halo(c, hue, x, y, 15, on * (nearly ? 0.55 + 0.35 * std::sin(b.t * 9) : 0.5)); pen::spot(c, x, y, 1.5 + 2.7 * on, PAL[hue]);
    }
  }
  Rgb warmth(int k) const { return mix(PAL[Hue::ice], PAL[Hue::red], clamp((heat[k] - 60) / 500, 0, 1)); }
  void draw(Canvas& c) override {
    double half = DOOR / 2, gap = clamp(open, 0, 1), panel = half * (1 - gap), top = doorY - half, low = doorY + half;
    auto wall = [&](double y0, double y1) {
      if (y1 <= y0) return; c.fillStyle = c.linear(wallX - 9, 0, wallX + 9, 0, {{0, warmth(0)}, {0.3, hex(0x1b1428)}, {0.7, hex(0x1b1428)}, {1, warmth(1)}}); c.fillRect(wallX - 9, y0, 18, y1 - y0);
      c.strokeStyle = ink(0xece7ff, 0.25); c.lineWidth = 1; c.beginPath(); for (double y = y0 + 12; y < y1; y += 24) { c.moveTo(wallX - 7, y); c.lineTo(wallX + 7, y - 8); } c.stroke();
    };
    wall(-20, top); wall(low, H + 20); c.fillStyle = hex(0x2b2140); c.strokeStyle = PAL[Hue::gold]; c.lineWidth = 2;
    if (panel > 1) for (double y : {top, low - panel}) { c.fillRect(wallX - 7, y, 14, panel); c.strokeRect(wallX - 7, y, 14, panel); } // the two halves of the door
    if (gap > 0.5) pen::glowing(c, [&] { pen::fainter(c, 0.5 * gap, [&] { c.drawImage(sprites::soft(Hue::gold, 64), wallX - 50, top, 100, DOOR); }); });
    c.strokeStyle = hex(0x8f88b8); c.lineWidth = 3; c.beginPath(); c.moveTo(wallX, b.y); c.lineTo(wallX + (player.x >= wallX ? 30 : -30), (b.y + doorY) / 2); c.lineTo(wallX, doorY > b.y ? top : low); c.stroke(); // its lever
    string memory; if (erase > 0) memory = "kT ln 2 · kT ln 2 · kT ln 2"; else { memory = tape.size() > 22 ? tape.substr(tape.size() - 22) : tape; for (size_t n = memory.size(); n < 22; n++) memory = "·" + memory; }
    pen::word(c, memory, b.x, b.y - 74, Font{Type::HudBold, 12}, erase > 0 ? ink(PAL[Hue::cyan], std::sin(b.t * 30) > 0 ? 1 : 0.3) : ink(0xece7ff, 0.7));
    halo(c, erase > 0 ? Hue::ice : Hue::red, b.x, b.y, 110, 0.35); lights(c); demonFace(c, b.x + (erase > 0 ? std::sin(b.t * 40) * 2 : 0), b.y, 1, look, erase > 0, b.t); drawMove(c);
  }
  void icon(Canvas& c, double t) override { demonFace(c, 0, 6, 1.15, t * 1.3, std::sin(t * 0.5) > 0.85, t); pen::word(c, "0110100111", 0, -64, Font{Type::HudBold, 11}, ink(0xece7ff, 0.7)); }
};
}
std::shared_ptr<Boss> bosses::maxwell(Enemy& e) { return std::make_shared<Maxwell>(e); }
