// The camera, and the picture: everything in the arena from back to front. The HUD is in game/hud/.
#include "game/tutorial.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/hud/hud.h"
#include "game/laws.h"
#include "game/pace.h"
#include "game/waves.h"
#include "game/weather.h"
#include "look/sprites.h"
#include "look/theme.h"
#include "meta/mods.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "space/bullets.h"
#include "space/holes.h"
#include "space/mass.h"
#include "space/particles.h"

// ----- the camera -----
void Game::moveCamera(double dt) {
  Enemy* b = boss && !boss->dead ? boss : nullptr; bool intro = b && director.phase == Director::BossIntro, alive = !player.dead; double px = player.x, py = player.y;
  double tx = intro ? b->x : px, ty = intro ? b->y : py, top = 0;
  if (alive && playing()) { tx += std::cos(player.aim) * 60; ty += std::sin(player.aim) * 40; } // look ahead, to where the cat aims
  bool up = b && !intro && alive && b->boss->camTop(top); if (up) { double hh = screen.sh / 2.0 / cam.zoom; if (ty > top + hh) ty = most(top + hh, py - hh + 90); }
  double z = cam.baseZoom * (b ? (b->boss->camTop(top) && screen.h >= 600 ? 0.84 : 0.9) : 1) * (intro ? 1.05 : 1) * (1 - least(0.1, player.splits * 0.015)) * game.trim.zoom;
  if (b && !intro && alive && settings.bossCam && mode != Mode::Attract) { // a boss fight: both of you in the picture, but never at the cost of the cat
    double dx = world::dx(b->x - px), dy = world::dy(b->y - py), f = 0.42, pad = b->r + 70; tx = px + dx * f + std::cos(player.aim) * 20; ty = py + dy * f + std::sin(player.aim) * 14;
    z = least(z, most(z * 0.72, least(screen.sw / 2.0 / (std::abs(dx) * (1 - f) + pad), screen.sh / 2.0 / (std::abs(dy) * (1 - f) + pad))));
    double mx = most(0, screen.sw / 2.0 / z - 190), my = most(0, screen.sh / 2.0 / z - 150); tx = px + clamp(tx - px, -mx, mx); ty = py + clamp(ty - py, -my, my);
  }
  double lift = mode == Mode::Tutorial && tutorial::top > 0 ? most(0, screen.h / 2 - most(screen.h * 0.3, tutorial::top - (screen.h > screen.w ? 170 : 110))) * screen.sh / screen.h / z : 0; ty += lift; // the tutorial keeps the cats clear of its box
  constexpr double M = 90; auto inside = [](double v, double half, double size, double more = 0) { return half * 2 >= size + 2 * M ? size / 2 + more : clamp(v, half - M, size + M + more - half); }; // the edges of the arena stay at the edges of the screen
  auto& win = cam.window;
  if (win.on) {
    z = cam.baseZoom * 0.95; if (!world::wrap && !cam.rot) { tx = inside(tx, win.hw / z, W); ty = inside(ty, win.hh / z, H); }
    double c = std::cos(cam.rot), s = std::sin(cam.rot); tx -= (win.x * c + win.y * s) / z; ty -= (win.y * c - win.x * s) / z;
  }
  cam.zoom += (z - cam.zoom) * damp(3, dt); double k = damp(5, dt);
  if (world::wrap) { cam.x = world::inX(cam.x + world::dx(tx - cam.x) * k); cam.y = world::inY(cam.y + world::dy(ty - cam.y) * k); }
  else { cam.x += (tx - cam.x) * k; cam.y += (ty - cam.y) * k; if (!cam.free && !cam.rot && !win.on) { cam.x = inside(cam.x, screen.sw / 2.0 / cam.zoom, W); cam.y = inside(cam.y, screen.sh / 2.0 / cam.zoom, H, lift); } }
  cam.trauma = most(0, cam.trauma - dt * 1.4); double sh = cam.trauma * cam.trauma * 26 * screen.rs; cam.t += dt * 22; cam.shakeX = noise1(cam.t) * sh; cam.shakeY = noise1(cam.t + 100) * sh; view = cam.rect();
}
void Game::fadePost(double dt) {
  auto& P = post; auto down = [&](double& v, double rate) { v = most(0, v - dt * rate); }; down(P.glitch, 2.2); down(P.invert, 4); down(P.ca, 0.03); down(P.flash[3], 2.2);
  std::erase_if(P.waves, [&](auto& r) { r.t += dt; r.r = r.most * easeOut(r.t / r.life); return r.t >= r.life; });
}

// ----- the background -----
static void backdrop(GpuCanvas& c, double alpha) {
  struct Star { double x, y, z, s, tw; int hue; };
  static const vector<Star> stars = [] { vector<Star> v; Rng r("stars"); for (int i = 0; i < 190; i++) { double x = r(), y = r(), z = mix(0.04, 0.5, r()), s = mix(0.6, 2.2, r()); bool coloured = r() < 0.25; int hue = int(r() * PHASE_N); v.push_back({x, y, z, s, r() * TAU, coloured ? hue : int(Hue::chalk)}); } return v; }();
  static const double clouds[3][3] = {{0.2, 0.3, 0.9}, {0.75, 0.65, 1.1}, {0.55, 0.15, 0.7}};
  c.save(); c.translate(screen.sw / 2.0, screen.sh / 2.0); if (cam.rot) c.rotate(cam.rot); c.scale(screen.rs); c.blend = Blend::Light; // measured in points, so another zoom never moves a star
  double span = len(screen.w, screen.h) * 1.25, px = cam.x * 0.9, py = cam.y * 0.9; auto in = [&](double v) { return fract(v / span) * span - span / 2; };
  for (int k = 0; k < 3; k++) { auto& n = clouds[k]; double s = span * 0.5 * n[2]; c.alpha = alpha; c.drawImage(sprites::soft(theme::now.clouds[k], 0.065, 0.018), in(n[0] * span - px * 0.05) - s / 2, in(n[1] * span - py * 0.05) - s / 2, s, s); }
  for (auto& s : stars) { double t = game.now, a = clamp(0.25 + 0.3 * std::sin(t * 1.3 + s.tw) * std::sin(t * 0.7 + s.tw * 2) + s.z * 0.6, 0, 1); halo(c, s.hue, in(s.x * span - px * s.z), in(s.y * span - py * s.z), s.s * 2.2, alpha * a); }
  c.restore();
}
static void arena(Canvas& c) {
  double lw = 2.2 * screen.rs / cam.zoom; Rgb col = theme::now.arena; c.lineWidth = lw;
  if (world::wrap) { c.setLineDash({14, 14}); c.strokeStyle = ink(col, 0.45); for (double ox : {-W, 0.0, W}) for (double oy : {-H, 0.0, H}) c.strokeRect(ox, oy, W, H); c.setLineDash({}); return; }
  // space goes on past the border and looks the same there, but the cats can't: the border is a bright line with a soft glow
  c.strokeStyle = ink(col, 0.16); c.lineWidth = lw * 6; c.strokeRect(0, 0, W, H); c.strokeStyle = ink(mix(col, WHITE, 0.3), 0.95); c.lineWidth = lw * 1.3; c.strokeRect(0, 0, W, H);
  c.strokeStyle = ink(0xece7ff, 0.8); c.lineWidth = lw * 1.8; c.beginPath(); for (double x : {0.0, W}) for (double y : {0.0, H}) { double sx = x ? -60 : 60, sy = y ? -60 : 60; c.moveTo(x + sx, y); c.lineTo(x, y); c.lineTo(x, y + sy); } c.stroke(); // brackets in the corners
  c.strokeStyle = ink(col, 0.5); c.lineWidth = lw * 0.7; c.beginPath(); // a ruler, one mark every 100 units
  for (int x = 100; x < W; x += 100) { double l = x % 500 ? 8 : 18; c.moveTo(x, 0); c.lineTo(x, l); c.moveTo(x, H); c.lineTo(x, H - l); }
  for (int y = 100; y < H; y += 100) { double l = y % 500 ? 8 : 18; c.moveTo(0, y); c.lineTo(l, y); c.moveTo(W, y); c.lineTo(W - l, y); }
  c.stroke();
}

// ----- the things in the arena -----
static void drawSpawns(Canvas& c) {
  c.lineWidth = 2;
  for (auto& s : game.spawns) {
    if (s.t < s.delay) continue; double f = clamp((s.t - s.delay) / s.length, 0, 1), x = cam.nearX(s.x), y = cam.nearY(s.y), r = mix(46, 10, easeIn(f)); bool dark = s.what == "darkmatter";
    c.strokeStyle = ink(PAL[dark ? Hue::blue : Hue::white], (dark ? 0.08 : 0.25) + (dark ? 0.2 : 0.6) * f); c.ring(x, y, r);
    c.beginPath(); for (int k = 0; k < 4; k++) { double a = k * PI / 2 + f * 3; c.moveTo(x + std::cos(a) * (r + 4), y + std::sin(a) * (r + 4)); c.lineTo(x + std::cos(a) * (r + 12), y + std::sin(a) * (r + 12)); } c.stroke();
  }
}
void drawPickup(Canvas& c, Pickup::What what, double x, double y, double t) {
  if (what == Pickup::Cool) { // a snowflake: a little coherence
    c.save(); c.translate(x, y); c.rotate(t * 0.8); c.strokeStyle = PAL[Hue::ice]; c.lineWidth = 2; c.cap = Cap::Round; c.beginPath();
    for (int k = 0; k < 6; k++) { double a = k * TAU / 6, bx = std::cos(a) * 6, by = std::sin(a) * 6; c.moveTo(0, 0); c.lineTo(std::cos(a) * 10, std::sin(a) * 10); for (double d : {0.9, -0.9}) { c.moveTo(bx, by); c.lineTo(bx + std::cos(a + d) * 4, by + std::sin(a + d) * 4); } }
    c.stroke(); c.restore(); return;
  }
  static const char* GLYPH[] = {"", "Ĥ⁺", "T", "mK", "∅", "π", "+1"}; double s = 15 + std::sin(t * 6) * 1.5; bool plain = what == Pickup::Fridge || what == Pickup::Life; Rgb col = PAL[Hue::power];
  halo(c, Hue::power, x, y, 32); c.fillStyle = ink(Rgb{21, 17, 40}, 0.92); c.strokeStyle = col; c.lineWidth = 2; c.beginPath(); c.roundRect(x - s, y - s, s * 2, s * 2, 6); c.fill(); c.stroke();
  c.base = Base::Middle; c.align = Align::Center; c.font = {plain ? Type::TextBold : Type::TextBoldItalic, plain ? 15.0 : 19.0}; c.fillStyle = col; c.fillText(GLYPH[what], x, y + 1); c.base = Base::Line; c.align = Align::Left;
}
void lightning(Canvas& c, double x0, double y0, double x1, double y1, double seed, double w) {
  double dx = x1 - x0, dy = y1 - y0, l = len(dx, dy); if (!l) l = 1; double nx = -dy / l, ny = dx / l; int n = std::max(6, int(l / 40)); c.beginPath(); c.moveTo(x0, y0);
  for (int k = 1; k < n; k++) { double f = double(k) / n, j = std::fmod(std::sin(seed * 12.9898 + k * 78.233) * 43758.5453, 1) * 2 - 1; c.lineTo(x0 + dx * f + nx * j * 26 * w, y0 + dy * f + ny * j * 26 * w); }
  c.lineTo(x1, y1); c.stroke();
}
static void drawEnemy(Canvas& c, Enemy& e, const View& v, double blur) {
  double x = cam.nearX(e.x), y = cam.nearY(e.y), t = game.now;
  if (laws::on(LawId::slowlight)) { warn::ring(c, x, y, e.r + 3, PAL[Hue::chalk], 0.18, {2, 4}, 1); Vec p; bool nowhere = false; laws::seenLate(e, p, nowhere); if (nowhere) return; x = cam.nearX(p.x); y = cam.nearY(p.y); } // you see where it was; a faint ring marks the truth
  if (x < v.x0 - 140 || x > v.x1 + 140 || y < v.y0 - 140 || y > v.y1 + 140) return;
  auto body = [&](double bx, double by) { e.kind->draw(e, c, bx, by); };
  if (!e.copies.empty()) for (auto& p : e.copies) { c.fade = 0.55; body(x + p.dx, y + p.dy); c.fade = 0.8; c.font = {Type::TextItalic, 11}; c.fillStyle = PAL[Hue::chalk]; c.align = Align::Center; c.fillText("1/" + std::to_string(e.copies.size()), x + p.dx, y + p.dy - e.r - 8); c.align = Align::Left; c.fade = 1; }
  else if (blur > 6) { double seed = e.id * 7.13 + std::floor(t * 10); auto j = [&](double k, double m) { return std::fmod(std::sin(seed * k * 12.9898) * m, 1) * blur * 1.6; }; c.fade = 0.32; for (int k = 0; k < 4; k++) body(x + (k ? j(k + 1, 43758.5453) : 0), y + (k ? j(k + 3, 12543.123) : 0)); c.fade = 1; } // uncertain where it is
  else mass::stretched(c, x, y, e.x, e.y, [&] { body(x, y); });
  if (e.flash > 0) halo(c, sprites::glow(Hue::white), x, y, e.r * 1.6, least(1, e.flash * 14));
  auto mark = [&](Ink col, double w, double r, std::initializer_list<double> dash = {}) { c.strokeStyle = col; c.lineWidth = w; c.setLineDash(dash); c.ring(x, y, r); c.setLineDash({}); };
  if (e.frozen) mark(ink(0x4cf2ff, 0.75), 1.5, e.r + 7, {3, 4});
  if (e.zombie) mark(ink(0x60ff9c, 0.6), 1.2, e.r + 4);
  if (e.heavy) mark(ink(0xffe86e, 0.75), 2.2, e.r + 5);
  if (e.firstT > 0 && !e.spawning) { // never seen before: a ring and its name, for a moment
    e.firstT -= game.real; double k = clamp(e.firstT / 1.6, 0, 1), r = e.r + 10 + (1 - k) * 8; c.alpha = least(1, k * 2.5); mark(ink(0xffcf4a, 0.95), 2.2, r, {5, 4});
    c.font = {Type::HudBold, 13.7}; c.spacing = 1.6; c.align = Align::Center; c.fillStyle = hex(0xffcf4a); c.label(upper(e.kind->name), x, y - r - 9); c.spacing = 0; c.align = Align::Left; c.alpha = 1;
  }
}
static void drawEnemies(GpuCanvas& c, const View& v) {
  for (auto& T : game.triads) enemies::drawTriad(*T, c); enemies::drawLinks(c); double blur = laws::blur();
  for (Enemy* e : game.enemies.list()) {
    if (e->dead) continue;
    if (e->boss) { e->boss->draw(c); if (e->flash > 0 && e->boss->glows) halo(c, Hue::white, e->x, e->y, e->r * 1.4, 0.5); } else drawEnemy(c, *e, v, blur);
  }
  if (game.zaps.empty()) return;
  c.blend = Blend::Light; c.strokeStyle = ink(Rgb{200, 230, 255}, 0.9); c.lineWidth = 2.5;
  for (auto& z : game.zaps) { c.alpha = 1 - z.t / 0.22; double x = cam.nearX(z.x0), y = cam.nearY(z.y0); lightning(c, x, y, x + world::dx(z.x1 - z.x0), y + world::dy(z.y1 - z.y0), z.seed, 0.5); }
  c.alpha = 1; c.blend = Blend::Over;
}
static void drawBlasts(Canvas& c) { // the ring is exactly what the explosion will reach, and it fills up until it goes off
  for (auto& b : game.blasts) { double k = clamp(b.t / cfg.decay.fuse, 0, 1), x = cam.nearX(b.x), y = cam.nearY(b.y); c.alpha = 0.1 + 0.16 * k; c.fillStyle = PAL[Hue::red]; c.dot(x, y, b.r * k); c.alpha = 1; warn::ring(c, x, y, b.r, PAL[Hue::red], 0.55 + 0.35 * k, {8, 7}, 2); }
}
static void drawPaths(Canvas& c) { // Pilot-Wave: you can see where every bullet nearby is going
  c.strokeStyle = ink(Rgb{140, 212, 255}, 0.28); c.lineWidth = 1.2; c.setLineDash({3, 5}); c.beginPath();
  for (auto& b : bullets) { if (world::dist2(b.x, b.y, player.x, player.y) > 480 * 480) continue; double x = cam.nearX(b.x), y = cam.nearY(b.y); c.moveTo(x, y); c.lineTo(x + b.vx * 0.8, y + b.vy * 0.8); }
  c.stroke(); c.setLineDash({});
}

// ----- the after-effects -----
Looks Game::effects() {
  double fx = settings.fx; Looks o; o.time = std::fmod(now, 1000); o.thresh = 0.3; o.bloom = 1.35; o.ca = 0.0012 + post.ca; o.glitch = post.glitch; o.invert = post.invert; o.rewind = post.rewind; o.vignette = 0.6; o.grain = 0.03; o.scan = 0.035; std::copy(post.flash, post.flash + 4, o.flash);
  for (auto& r : post.waves) { Vec p = cam.toScene(cam.nearX(r.x), cam.nearY(r.y)); o.ripples.push_back({p.x, p.y, r.r * cam.zoom, r.a * (1 - r.t / r.life)}); }
  for (Law* l : laws::active) l->post(o); holes::post(o); weather::post(o); mass::lenses(o.lenses);
  o.bloom *= 0.35 + 0.65 * fx; o.ca *= fx; o.grain *= fx; o.scan *= fx; o.vignette *= 0.5 + 0.5 * fx;
  if (!settings.flashes) { o.flash[3] = least(0.18, o.flash[3]); o.glitch = least(o.glitch, 0.2); o.invert = least(o.invert, 0.25); }
  o.sat = state == State::Over || dyingT > 0 ? 0.35 : state == State::Paused ? 0.45 : player.meas && player.meas->what != Measurement::Region ? 0.7 : 1;
  if (state == State::Title) { o.vignette = 0.45; o.flash[3] = least(0.16, o.flash[3]); o.glitch = least(o.glitch, 0.2); } // text is beside it: no strong flashes
  return o;
}

vector<std::function<void(GpuCanvas&)>> overArena;

void Game::render(GpuCanvas& c, Post& p, const gl::Target* to) {
  static double calm = 0; bool busy = settings.calmBg && playing() && mode != Mode::Attract && (bullets.n > 24 || (boss && !boss->dead)); calm += (busy - calm) * least(1, real * 2.5); // a quieter background while there are bullets to read
  const Screen window = screen; const Camera eye = cam; if (double k = pace::sharpness(); k < 1) { screen.set(std::max(1, int(window.sw * k)), std::max(1, int(window.sh * k)), window.rs * k); cam.zoom *= k; cam.shakeX *= k; cam.shakeY *= k; auto& m = cam.window; m.x *= k; m.y *= k; m.hw *= k; m.hh *= k; } // a lower quality: the arena is drawn smaller, then stretched. The HUD stays sharp
  Rgb bg = theme::now.bg; p.begin(screen.sw, screen.sh); gl::ClearColor(float(bg.r / 255), float(bg.g / 255), float(bg.b / 255), 1); gl::Clear(GL_COLOR_BUFFER_BIT); c.begin(screen.sw, screen.sh); c.crisp = false;
  sprites::zoom = cam.zoom; backdrop(c, 1 - 0.7 * calm); cam.apply(c); View v = cam.rect(60); bool chunky = laws::on(LawId::planck) && settings.pixelate; double px = screen.rs / cam.zoom;
  grid::draw(c, v, theme::now.grid, theme::now.hot, px, 1 - 0.6 * calm); grid::swell(c, v, {40, 150, 255}, {150, 40, 255}, 1 - 0.5 * calm);
  arena(c); for (Law* l : laws::active) l->drawUnder(c); weather::drawUnder(c); if (boss && !boss->dead) boss->boss->drawUnder(c); holes::draw(c); drawBlasts(c);
  for (auto& k : pickups) if (double left = k.life - k.t; !(left < 3 && std::sin(now * (left < 1.2 ? 26 : 12)) > 0)) drawPickup(c, k.what, cam.nearX(k.x), cam.nearY(k.y), now); // they blink before they go
  drawSpawns(c); volley::drawShots(c, v, chunky); drawEnemies(c, v); fx::draw(c, v, chunky); weather::drawMid(c); if (run::is("pw") && !player.dead) drawPaths(c); for (auto& f : overArena) f(c);
  player.draw(c); volley::drawBullets(c, v, chunky); c.flush();
  Looks look = effects(); for (auto& h : look.holes) h.light = 1 - 0.25 * calm; p.finish(look, window.sw, window.sh, to); screen = window; cam = eye; sprites::zoom = cam.zoom; pace::done(pace::Arena); c.begin(screen.sw, screen.sh, to ? to->h : 0); c.crisp = true; hud::draw(c); c.flush();
}
