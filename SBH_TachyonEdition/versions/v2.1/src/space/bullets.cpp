#include "space/bullets.h"
#include "core/files.h"
#include "core/rng.h"
#include "game/game.h"
#include "game/laws.h"
#include "look/art.h"
#include "look/sprites.h"
#include "meta/mods.h"
#include "meta/settings.h"
#include "space/fields.h"
#include "space/mass.h"
#include "space/particles.h"

Pool<Shot, 3000> shots; Pool<Bullet, 4000> bullets;
namespace volley {
string trail = "bolt";
void clear() { shots.clear(); bullets.clear(); }

// ----- firing -----
void shoot(double x, double y, double vx, double vy, double dmg, int hue, bool ghost) {
  Shot* s = shots.add(); if (!s) return;
  s->x = float(x); s->y = float(y); s->vx = float(vx); s->vy = float(vy); s->life = float(cfg.player.bulletLife * laws::mul(&Law::bulletLife)); s->dmg = float(dmg * (ghost ? 0.6 : 1)); s->hue = u8(hue); s->ghost = ghost; s->last = 0;
  s->pierce = player.pierce > 0 || (mods.pierce && rnd() < mods.pierce); s->bounce = mods.ricochet; s->wave = laws::on(LawId::duality); s->pace = 1;
}
void shootRing(double x, double y, int n, int hue) { double v = cfg.player.bulletSpeed * 0.7; for (int k = 0; k < n; k++) { double a = double(k) / n * TAU; shoot(x, y, std::cos(a) * v, std::sin(a) * v, cfg.player.bulletDmg * mods.dmg * 0.8, hue); } }
Bullet* fire(double x, double y, double vx, double vy, const Fire& f) {
  Bullet* p = bullets.add(); if (!p) return nullptr; Bullet& b = *p; double k = game.bulletSpeed;
  b.x = float(x); b.y = float(y); b.vx = float(vx * k); b.vy = float(vy * k); b.r = float(f.r); b.life = float(f.life); b.hue = u8(f.hue); b.shape = u8(f.shape); b.acc = float(f.acc * k); b.turn = float(f.turn); b.delay = float(f.delay);
  b.top = float(least(1e9, f.top * k)); b.low = float(f.low * k); b.gx = float(f.gx); b.gy = float(f.gy); b.bounces = u8(f.bounces); b.charge = float(f.charge); b.neutral = f.neutral; b.molecule = f.molecule; b.mine = f.mine; b.pop = f.pop; b.doubt = f.doubt;
  b.spring = float(f.spring); b.cx = float(f.cx); b.cy = float(f.cy); b.pace = 1;
  for (Law* l : laws::active) l->onFire(b);
  return p;
}
void ring(double x, double y, int n, double v, const Fire& f, double from) { for (int k = 0; k < n; k++) { double a = from + double(k) / n * TAU; fire(x, y, std::cos(a) * v, std::sin(a) * v, f); } }
void fan(double x, double y, double angle, int n, double spread, double v, const Fire& f) { for (int k = 0; k < n; k++) { double a = n == 1 ? angle : angle - spread / 2 + double(k) / (n - 1) * spread; fire(x, y, std::cos(a) * v, std::sin(a) * v, f); } }
void aimed(double x, double y, double tx, double ty, double v, const Fire& f, int n, double spread) { fan(x, y, std::atan2(world::dy(ty - y), world::dx(tx - x)), n, spread, v, f); }
int clear(double x, double y, double r, double sparkle) {
  int n = 0; for (int i = bullets.n - 1; i >= 0; i--) {
    Bullet& b = bullets[i]; double dx = world::dx(b.x - x), dy = world::dy(b.y - y); if (dx * dx + dy * dy >= r * r) continue;
    if (rnd() < sparkle) fx::spawn(b.x, b.y, dx * 1.5 * sparkle, dy * 1.5 * sparkle - 40, 0.45, 4, b.hue);
    bullets.kill(i); n++;
  }
  return n;
}

// ----- moving -----
// Both kinds go through the same three stages: first everything that changes a bullet's speed or direction, then the laws,
// each once for the whole row, and last the new places and what is in the way there. `pace` is how fast time runs for a
// bullet; where it is 0, the bullet hangs in the air and nothing acts on it.
namespace {
template <class B> void turned(B& b, double a) { float c = float(std::cos(a)), s = float(std::sin(a)), vx = b.vx; b.vx = vx * c - b.vy * s; b.vy = vx * s + b.vy * c; }
template <class B> void push(B& b, Kind k, double w, bool neutral, double dt) {
  if (fields::anyFly) b.pace *= float(fields::fly(b.x, b.y, k, b.vx, b.vy, w, dt * b.pace, neutral));
  if (fields::anyAcc) { Vec o = fields::accel(b.x, b.y, k, w, neutral); b.vx += float(o.x * dt); b.vy += float(o.y * dt); }
  double a = fields::anyRot ? fields::spin(b.x, b.y, k, neutral) : 0; if (k == Kind::Bullet && fields::anyBend) a += fields::turn(b.x, b.y, b.vx, b.vy);
  if (a) turned(b, a * dt);
}
void carried(double& x, double& y, double dt) { if (fields::anyDrag) { Vec o = fields::drag(x, y); x += o.x * dt; y += o.y * dt; } } // where space itself moves
void ends(Bullet b) { // its time is over
  if (b.mine) { ring(b.x, b.y, 9, 170, {.hue = b.hue == Hue::gold ? int(Hue::gold) : int(Hue::orange), .r = 6.5}, rnd() * TAU); fx::ring(b.x, b.y, 6, 70, 0.3, Hue::orange, 3); }
  else if (b.pop) { ring(b.x, b.y, 6, 160, {.hue = b.hue, .r = 6}, rnd() * TAU); fx::ring(b.x, b.y, 6, 60, 0.3, b.hue, 3); }
  else fx::spawn(b.x, b.y, 0, 0, 0.25, b.r * 0.9, b.hue);
}
// guided photons turn toward the nearest enemy
void home(Shot& b, double dt) {
  Vec t; if (!game.nearestEnemy(b.x, b.y, 320, t)) return; Enemy* e = game.nearest.get();
  if (mods.lead && e && !e->boss) { double v = len(b.vx, b.vy), s = world::dist(t.x, t.y, b.x, b.y) / (v ? v : 1); t.x += e->vx * s; t.y += e->vy * s; } // the guiding equation: aim where it is going to be
  double most = 3.4 * mods.homing * dt; turned(b, clamp(angDiff(std::atan2(b.vy, b.vx), std::atan2(world::dy(t.y - b.y), world::dx(t.x - b.x))), -most, most));
}
enum Way { Go, Stay, Gone };
// the arena's edges and one boss's wall. x, y: where it would like to be. `bounces`: how often it may still bounce off
template <class B> Way edges(B& b, double& x, double& y, bool theirs, bool bounce) {
  auto& L = world::wall; auto& q = world::box;
  if (L.on && !world::wrap && ((b.x - L.x) * (x - L.x) <= 0 || std::abs(x - L.x) < L.hw) && !(L.open && y > L.d0 && y < L.d1)) {
    if (!theirs) { fx::sparks(L.x, y, 2, 140, b.hue, b.x < L.x ? PI : 0, 1.4, 0.2); return Gone; }
    int side = b.x < L.x ? -1 : 1; x = L.x + side * (L.hw + 1); b.vx = std::abs(b.vx) * float(side);
  }
  if (world::wrap) { x = world::inX(x); y = world::inY(y); return Go; }
  if (x >= q.x0 && x <= q.x1 && y >= q.y0 && y <= q.y1) return Go;
  if (bounce) {
    if (x < q.x0) { x = 2 * q.x0 - x; b.vx = std::abs(b.vx); } else if (x > q.x1) { x = 2 * q.x1 - x; b.vx = -std::abs(b.vx); }
    if (y < q.y0) { y = 2 * q.y0 - y; b.vy = std::abs(b.vy); } else if (y > q.y1) { y = 2 * q.y1 - y; b.vy = -std::abs(b.vy); }
    return Stay;
  }
  double pad = theirs ? 60 : 20; return x < q.x0 - pad || x > q.x1 + pad || y < q.y0 - pad || y > q.y1 + pad ? Gone : Go;
}
}
void moveShots(double dt) {
  for (int i = 0; i < shots.n;) {
    Shot& b = shots[i]; b.age += float(dt); if ((b.life -= float(dt)) <= 0) { shots.kill(i); continue; }
    b.pace = fields::anySlow ? float(fields::time(b.x, b.y, Kind::Shot)) : 1; if (b.pace > 0) { if (mods.homing && b.age > 0.04) home(b, dt); push(b, Kind::Shot, 1, false, dt); }
    i++;
  }
  for (Law* l : laws::active) if (l->steers) l->moveShots(dt);
  for (int i = 0; i < shots.n;) {
    Shot& b = shots[i]; double x = b.x + b.vx * dt * b.pace, y = b.y + b.vy * dt * b.pace; carried(x, y, dt); if (fields::anySink && fields::swallow(x, y, Kind::Shot)) { shots.kill(i); continue; }
    Way w = edges(b, x, y, false, b.bounce); if (w == Stay) { b.bounce = false; b.life = std::max(b.life, 0.45f); }
    if (w == Gone) { if (!world::wall.on) fx::spawn(clamp(x, world::box.x0, world::box.x1), clamp(y, world::box.y0, world::box.y1), 0, 0, 0.15, 4, b.hue); shots.kill(i); continue; }
    b.x = float(x); b.y = float(y); if (b.wave) b.wide = std::min(46.f, b.wide + float(dt * 120)); i++;
  }
}
void moveBullets(double dt) {
  for (int i = 0; i < bullets.n;) {
    Bullet& b = bullets[i]; if (b.delay > 0) { b.delay -= float(dt); b.pace = 0; i++; continue; }
    b.age += float(dt); if (b.warp > 0) b.warp -= float(dt); if ((b.life -= float(dt)) <= 0) { Bullet old = b; bullets.kill(i); ends(old); continue; }
    b.pace = fields::anySlow ? float(fields::time(b.x, b.y, Kind::Bullet)) : 1; if (b.pace <= 0) { i++; continue; }
    if (b.mine) { double a = std::atan2(b.vy, b.vx); turned(b, clamp(angDiff(a, std::atan2(world::dy(game.target.y - b.y), world::dx(game.target.x - b.x))), -1.6 * dt, 1.6 * dt)); }
    if (b.spring) { b.vx -= float(b.spring * (b.x - b.cx) * dt); b.vy -= float(b.spring * (b.y - b.cy) * dt); }
    if (b.turn) turned(b, b.turn * dt);
    if (b.acc) { double v = len(b.vx, b.vy); if (!v) v = 1; float k = float(clamp(v + b.acc * dt, b.low, b.top) / v); b.vx *= k; b.vy *= k; }
    b.vx += float(b.gx * dt); b.vy += float(b.gy * dt); push(b, Kind::Bullet, mass::bullet(b.r), b.neutral, dt); i++;
  }
  for (Law* l : laws::active) if (l->steers) l->moveBullets(dt);
  for (int i = 0; i < bullets.n;) {
    Bullet& b = bullets[i]; if (b.pace <= 0) { i++; continue; }
    double x = b.x + b.vx * dt * b.pace, y = b.y + b.vy * dt * b.pace; carried(x, y, dt); if (fields::anySink && fields::swallow(x, y, Kind::Bullet)) { bullets.kill(i); continue; }
    Way w = edges(b, x, y, true, b.bounces > 0); if (w == Gone) { bullets.kill(i); continue; } if (w == Stay) b.bounces--;
    b.x = float(x); b.y = float(y); i++;
  }
}

// ----- drawing -----
// A shot's trail is a picture from data/looks/trails.art: 58 units behind the shot, 12 in front, 24 wide, in the colours that
// belong to the cat. Some have several pictures that take turns.
namespace {
constexpr double BACK = 58, WIDE = 70, TALL = 24;
struct TrailLook { string id; int frames = 1; double period = 0; bool over = false, glyph = false; const Sprite* pic[Hue::COUNT][12] = {}; double zoom = 0; u32 age = 0; } look;
void useTrail(const string& id) {
  if (look.id == id && look.zoom == sprites::zoom && look.age == sprites::age()) return;
  static const Json table = files::json("looks/cabinet.json")["trails"]; const Json& t = table[id];
  look = {}; look.id = id; look.zoom = sprites::zoom; look.age = sprites::age(); look.over = t["over"].yes(); look.glyph = t["sprite"].yes(); look.frames = 0;
  while (look.frames < 12 && art::find(str("trail:%s %d", id.c_str(), look.frames))) look.frames++;
  if (auto* d = art::find("trail:" + id + " 0")) look.period = d->extra;
}
const Sprite& trailPicture(int hue, int k) {
  const Sprite*& s = look.pic[hue][k]; if (s) return *s;
  double w = look.glyph ? 26 : WIDE, h = look.glyph ? 26 : TALL, z = clamp(sprites::zoom, 0.5, 4); int bw = int(std::ceil(w * z)), bh = int(std::ceil(h * z)); // bw, bh: its size in pixels
  s = &sprites::make(str("trail %s %d %d %d", look.id.c_str(), hue, k, bw), bw, bh, [&](Canvas& q) { q.scale(q.width / (look.glyph ? 66.0 : 175.0), q.height / (look.glyph ? 66.0 : 60.0)); if (auto* d = art::find(str("trail:%s %d", look.id.c_str(), k))) d->draw(q, TONES[hue]); });
  return *s;
}
}
void drawShots(GpuCanvas& c, const View& v, bool chunky) {
  if (!shots.n) return;
  double bright = clamp(settings.shots, 0.15, 1); useTrail(chunky ? "pixel" : trail); if (!look.frames) useTrail("bolt");
  for (auto& b : shots) {
    double x = cam.nearX(b.x), y = cam.nearY(b.y); if (x < v.x0 - 50 || x > v.x1 + 50 || y < v.y0 - 50 || y > v.y1 + 50) continue;
    double s = len(b.vx, b.vy); if (!s) s = 1; double cs = b.vx / s, sn = b.vy / s;
    if (b.wave) { // duality: a piece of a circular wave that grows
      double w = 6 + b.wide, a = std::atan2(b.vy, b.vx); c.blend = Blend::Light; c.lineWidth = 3; c.strokeStyle = PAL[b.hue]; c.alpha = 0.85 * least(1, b.life * 4) * bright; c.beginPath(); c.arc(x - cs * w, y - sn * w, w, a - 0.75, a + 0.75); c.stroke(); c.alpha = 1; c.blend = Blend::Over; continue;
    }
    u32 tint = look.over ? premul(WHITE, bright) : addLight(WHITE, look.glyph ? least(1, bright * 1.4) : bright);
    if (look.glyph) { c.sprite(trailPicture(b.hue, int(s * 3) & 7), x, y, 26, 26, tint); continue; }
    double grow = clamp(s * least(0.05, b.age) * (b.ghost ? 0.6 : 1) / 59, 0.3, 1); int k = look.period ? int(fract(b.age / look.period) * look.frames) : 0; // a new shot grows to its full size as it leaves the cat
    double back = (WIDE / 2 - BACK) * grow; c.sprite(trailPicture(b.hue, k), x + cs * back, y + sn * back, WIDE * grow, TALL * grow, tint, cs, sn);
  }
}
void drawBullets(GpuCanvas& c, const View& v, bool chunky) {
  double t = game.now; int i = 0;
  for (auto& b : bullets) {
    i++; double x = cam.nearX(b.x), y = cam.nearY(b.y); if (x < v.x0 - 30 || x > v.x1 + 30 || y < v.y0 - 30 || y > v.y1 + 30) continue;
    double a = 1; if (b.delay > 0) a = 0.35 + 0.3 * std::sin(t * 30); if (b.doubt) a *= 0.55; if (b.faint()) a *= 0.3; if (b.life < 0.3f) a *= b.life / 0.3;
    if (chunky) { c.alpha = a; double r = b.r * 1.2; c.fillStyle = PAL[b.hue]; c.fillRect(x - r, y - r, r * 2, r * 2); r /= 2; c.fillStyle = WHITE; c.fillRect(x - r, y - r, r * 2, r * 2); c.alpha = 1; continue; }
    double s = b.r / sprites::BULLET_RING; if (b.shape == Core) s *= 1 + 0.06 * std::sin(t * 14 + i);
    double cs = 1, sn = 0; if (b.shape == Long) { double q = len(b.vx, b.vy); if (q) { cs = b.vx / q; sn = b.vy / q; } } else if (b.shape == Gear) { cs = std::cos(t * 4 + i); sn = std::sin(t * 4 + i); }
    c.sprite(sprites::bullet(b.hue, b.shape, s), x, y, s, s, premul(WHITE, a), cs, sn);
  }
}
}
