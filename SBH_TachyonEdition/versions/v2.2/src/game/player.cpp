// The cat, part one: moving, sprinting, aiming, shooting, coherence, and where each of the cats flies.
#include "game/game.h"
#include "game/laws.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/settings.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/fields.h"
#include "space/gravity.h"
#include "space/grid.h"
#include "space/holes.h"
#include "space/mass.h"
#include "space/particles.h"

Player player;
namespace {
int lastCat = 0;
// The cats sit on the corners of a cube with as many dimensions as you have split. It turns slowly, each pair of directions at
// its own speed; that is what makes 16 cats look like a real four-dimensional thing.
struct Turn { int i, j; double speed; };
const vector<Turn>& turns(int q) {
  static const auto all = [] {
    vector<vector<Turn>> t = {{}, {}, {{0, 1, 0.55}}, {{0, 2, 0.7}, {1, 2, 0.43}}, {{0, 3, 0.55}, {1, 2, 0.38}, {2, 3, 0.29}}, {{0, 3, 0.5}, {1, 2, 0.36}, {2, 4, 0.31}, {3, 4, 0.47}}};
    for (int n = 6; n <= 8; n++) { vector<Turn> r{{0, n - 1, 0.5}}; for (int k = 0; k < n - 2; k++) r.push_back({k + 1, k + 2, 0.25 + 0.06 * k}); t.push_back(r); }
    return t;
  }();
  return all[size_t(q)];
}
}

Cat Player::makeCat(int bits, double re, double im, string who) const {
  Cat c; c.bits = bits; c.re = re; c.im = im; c.x = x; c.y = y; c.fireT = rnd() / cfg.player.fireRate; c.id = ++lastCat; c.name = who.empty() ? lineage::name() : std::move(who); c.trait = lineage::trait(c.name); return c;
}
void Player::reset(double atX, double atY) {
  Player p; p.x = atX; p.y = atY; p.coh = cfg.coh.max; p.name = name; p.fate = fate; p.rerolls = rerolls; p.evid = evid; p.aim = aim; p.turnT = turnT; p.lastPerfect = lastPerfect; p.liveT = liveT;
  for (auto& g : ghosts) if (g.drone) p.ghosts.push_back(g);
  *this = std::move(p); cats.push_back(makeCat(0, 1, 0, name));
}
int Player::has(const char* t) const { int k = 0; if (!dead) for (auto& c : cats) k += c.trait == t; return k; }
int Player::maxSplits() const { return int(cfg.player.maxQubits) + (boost > 0 ? boostQ : 0) - (run::is("mw") ? 1 : 0); }
double Player::norm() const { double s = 0; for (auto& c : cats) s += c.weight(); return s ? s : 1; }
Vec Player::expected() const { double n = norm(), ex = 0, ey = 0; for (auto& c : cats) { double p = c.weight() / n; ex += p * world::dx(c.x - x); ey += p * world::dy(c.y - y); } return {x + ex, y + ey}; }
bool Player::safe() const { return dead || safeT > 0 || folding > 0 || game.unhurt; }
vector<int> Player::near(double px, double py, double r) const { vector<int> v; if (!dead) for (int i = 0; i < n(); i++) if (cats[size_t(i)].grace <= 0 && world::dist2(cats[size_t(i)].x, cats[size_t(i)].y, px, py) < r * r) v.push_back(i); return v; }
vector<int> Player::onLine(double px, double py, double a, double length, double half) const {
  vector<int> v; if (dead) return v; double c = std::cos(a), s = std::sin(a), R = half + game.hitR();
  for (int i = 0; i < n(); i++) { const Cat& k = cats[size_t(i)]; if (k.grace > 0) continue; double dx = world::dx(k.x - px), dy = world::dy(k.y - py), t = dx * c + dy * s; if (t >= 0 && t <= length && std::abs(dx * s - dy * c) < R) v.push_back(i); }
  return v;
}

// ----- sprint and dash -----
// Pressing gives a small burst. Keep holding and the cats sprint, which drains coherence; let go quickly and the burst
// becomes a big dash. Neither makes them untouchable. More cats cost more.
double Player::dashCost(double k) const { return cfg.dash.cost * (1 + cfg.dash.perQ * splits) * k * (splits ? 1 : 0.5); }
bool Player::dash() {
  why = ""; if (dead || folding > 0 || dashCd > 0 || dashT > 0) { why = "cool"; return false; }
  double cost = dashCost(0.4); if (coh < cost && fridge <= 0) { why = "coh"; game.cohFlash = 0.6; sfx("deny"); return false; }
  burst(cfg.dash.dur, cfg.dash.mul, cost); dashHold = 0; game.stats.dashes++;
  if (game.mode == Mode::Arcade) game.once("dash", settings.sprintMode == "toggle" ? "Press again to stop sprinting. It drains coherence." : "Hold to sprint (drains coherence). Tap to dash.");
  return true;
}
void Player::burst(double seconds, double mul, double cost) {
  double mx = steer.x, my = steer.y, m = len(mx, my); if (m < 0.2) { mx = std::cos(aim); my = std::sin(aim); m = 1; }
  dashDir = {mx / m, my / m}; dashT = dashLong = seconds; dashMul = mul;
  if (cost && fridge <= 0) { coh = most(0, coh - cost); cohWait = most(cohWait, cfg.coh.regenDelay); }
  for (int i = 0; i < std::min(24, n()); i++) fx::spawn(cats[size_t(i)].x, cats[size_t(i)].y, -dashDir.x * 120, -dashDir.y * 120, 0.3, 10, hue(cats[size_t(i)]));
  grid::wake(x, y, dashDir.x * 14 * mul / 3, dashDir.y * 14 * mul / 3, 120); sfx("dash"); rumble(0.2, 50);
}
void Player::sprint(bool held, double dt) {
  auto& D = cfg.dash;
  if (dashHold >= 0) {
    dashHold += dt; double t = dashHold;
    if (!held) { dashHold = -1; if (t < D.tapWin) { burst(D.tapDur, D.tapMul, dashCost(0.6)); dashCd = splits ? D.cd : D.soloCd; } else dashCd = 0.2; }
    else if (t >= D.tapWin) { dashHold = -1; sprinting = true; game.once("sprint", "Sprinting drains coherence. Stop before it runs out."); }
  }
  if (!sprinting) return;
  if (!held || dead || folding > 0) { sprinting = false; dashCd = 0.2; return; }
  if (fridge <= 0) {
    coh -= (splits ? D.drain * (1 + D.perQ * splits) : D.soloDrain) * dt; cohWait = most(cohWait, 0.5);
    if (coh <= 0) { coh = 0; sprinting = false; dashCd = 0.6; game.cohFlash = 0.6; sfx("deny"); return; }
  }
  game.stats.sprintT += dt; if (chance(0.5)) { const Cat& c = looks().pick(cats); fx::spawn(c.x, c.y, -vx * 0.3, -vy * 0.3, 0.25, 6, hue(c)); }
}

// A push, for when only momentum counts: p = v / √(1 - v²/c²) grows by it. However long you push, you never get as fast as light
void Player::pushed(double ax, double ay) {
  constexpr double c2 = gravity::C * gravity::C; double k = 1 / std::sqrt(most(1e-3, 1 - (vx * vx + vy * vy) / c2)), px = vx * k + ax, py = vy * k + ay, q = 1 / std::sqrt(1 + (px * px + py * py) / c2); vx = px * q; vy = py * q;
}

// ----- every step -----
void Player::update(double dt, const Steering& in) {
  if (meas && (meas->t += game.real) >= meas->length) meas.reset();
  if (dead) { respawnT -= dt; if (respawnT <= 0 && game.lives > 0) respawn(); return; }
  auto& P = cfg.player; foresee(); focusing = in.focus; focusK += ((focusing ? 1 : 0) - focusK) * damp(14, dt);
  steer = cam.turned(in.mx, in.my); double mx = steer.x, my = steer.y; bool moving = mx || my;
  double zeno = zenoT > 0 ? mix(0.4, 0.7, sprintK) : 1; zenoT = most(0, zenoT - dt); // being looked at slows you; a sprint half breaks the hold
  sprint(in.sprint, dt); sprintK += ((sprinting && !focusing ? 1 : 0) - sprintK) * damp(10, dt);
  double speed = P.speed * mods.speed * mix(1, P.focusMul, focusK) * mix(1, cfg.dash.sprintMul, sprintK) * (kick > 0 ? 1.05 : 1) * zeno, grip = laws::mul(&Law::grip), k = damp((moving ? P.grip : 9) * grip, dt);
  const bool drift = laws::on(LawId::newton3); double thrust = speed * P.grip * grip; // drift: only a push changes how fast the cats are, and nothing slows them down
  if (drift) pushed(mx * thrust * dt, my * thrust * dt); else { vx += (mx * speed - vx) * k; vy += (my * speed - vy) * k; }
  held = holes::list.empty() ? nullptr : holes::holding(x, y, n(), speed * grip * 0.81);
  if (dashT > 0) { double s = P.speed * mods.speed * dashMul * (held ? mass::HELD_DASH : 1);
    if (drift) { double part = least(dt, dashT) / dashLong * 0.45; pushed(dashDir.x * s * part, dashDir.y * s * part); dashT -= dt; } // a push like any other, and you keep it
    else { vx = dashDir.x * s; vy = dashDir.y * s; if ((dashT -= dt) <= 0) { vx *= 0.45; vy *= 0.45; } } }
  // Every pull on the cats stays a little weaker than their legs, so they can always crawl out of it. The one exception is a
  // big black hole and many cats: it drags them faster than they run, and they have to fold to get away.
  if (fields::anyAcc) {
    Vec o = fields::accel(x, y, Kind::Cat, mass::cats(n())); double a = len(o.x, o.y), cap = speed * P.grip * grip * (held ? mass::heldDrag(held->f.r) : 0.81), f = a > cap ? cap / a : 1;
    if (held && folding <= 0) { learned(string("hole:") + holes::classId(held->f.cls), "hold"); whisper("Too heavy · fold", Hue::red, 0.4); }
    if (drift) pushed(o.x * f * dt, o.y * f * dt); else { vx += o.x * f * dt; vy += o.y * f * dt; }
  }
  if (fields::anyRot) if (double w = fields::spin(x, y, Kind::Cat) * dt) fields::turnBy(*this, w);
  if (fields::anyDrag) { Vec o = fields::drag(x, y); x += o.x * dt; y += o.y * dt; }
  x += vx * dt; y += vy * dt; world::contain(*this, 18);
  if (fields::anySink) { vector<int> in; for (int i = 0; i < n(); i++) if (cats[size_t(i)].grace <= 0 && fields::swallow(cats[size_t(i)].x, cats[size_t(i)].y, Kind::Cat)) in.push_back(i); hit(in, "spaghettified"); if (dead) return; }
  if (std::abs(vx) + std::abs(vy) > 60) grid::wake(x, y, vx * 0.012, vy * 0.012, 70);
  takeAim(in, dt);

  for (double* t : {&splitCd, &foldCd, &dashCd, &safeT, &happyT}) *t = most(0, *t - dt);
  if (boost > 0 && (boost -= dt) <= 0) { if (splits > maxSplits()) measureAll("Boost expired"); boostQ = 0; }
  for (double* t : {&pierce, &fridge, &echo, &kick, &shieldCd}) if (*t > 0) *t -= dt;
  if (mods.zeno) { still = moving ? 0 : still + dt; if (!shield && still > 0.5 && shieldCd <= 0) { shield = true; fx::ring(x, y, 10, 40, 0.4, Hue::fx, 2); sfx("pickup"); } }
  if ((blinkT -= dt) < -0.12) blinkT = 1.5 + rnd() * 3;
  coherence(dt); if (dead) return;

  turnT += dt * (0.75 + 0.08 * std::min(splits, 5));
  bool wasFolding = folding > 0; if (wasFolding) folding -= dt;
  double spread = cfg.spread[splits] * (1 + 0.06 * std::sin(turnT * 1.7)) * mix(1, P.focusSpread, focusK), kk = damp(wasFolding ? 26 : 11, dt);
  for (Cat& c : cats) {
    if (wasFolding) { c.tx = foldTo.x; c.ty = foldTo.y; c.depth = 0; c.scale = 1; } else place(c, spread);
    c.ox += (c.tx - c.ox) * kk; c.oy += (c.ty - c.oy) * kk; c.x = x + c.ox; c.y = y + c.oy; if (world::wrap) { c.x = world::inX(c.x); c.y = world::inY(c.y); }
    c.flash = most(0, c.flash - dt); if (c.grace > 0) c.grace -= dt;
  }
  if (wasFolding && folding <= 0) finishFold();
  if (!wasFolding && game.canFire()) shoot(dt);
  for (Ghost& g : ghosts) if (g.drone) { g.a += dt * 0.8; double r = 64 + 10 * std::sin(g.a * 1.7), d = damp(3, dt); g.ox += (std::cos(g.a) * r - g.ox) * d; g.oy += (std::sin(g.a) * r - g.oy) * d; } // they orbit you
}
void Player::takeAim(const Steering& in, double dt) {
  aimPoint = in.how == Steering::Point;
  if (aimPoint) { Vec w = cam.fromPoint(in.ax, in.ay); aimX = w.x; aimY = w.y; aim = std::atan2(world::dy(w.y - y), world::dx(w.x - x)); return; }
  Vec t; if (in.how == Steering::Dir) { t = cam.turned(in.ax, in.ay); double a = std::atan2(t.y, t.x); aim = in.held ? a : aim + angDiff(aim, a) * damp(30, dt); }
  else if (game.autoTarget(x, y, t)) aim += angDiff(aim, std::atan2(world::dy(t.y - y), world::dx(t.x - x))) * damp(20, dt);
  aimX = x + std::cos(aim) * 400; aimY = y + std::sin(aim) * 400;
}
// Being many costs coherence: more with every cat, and more when enemies are close (the environment "sees" you)
void Player::coherence(double dt) {
  auto& C = cfg.coh;
  if (!splits) { drain = 0; if (cohWait > 0) cohWait -= dt; else coh = least(C.max, coh + C.regen * dt * (fridge > 0 ? 3 : 1)); return; }
  double env = 0, hot = 1;
  for (Enemy* e : game.enemies.list()) {
    if (e->dead || e->spawning) continue; double d2 = world::dist2(e->x, e->y, x, y); if (d2 < C.envR * C.envR) env += C.envPer;
    if (e->kind->aura && d2 < e->kind->aura * e->kind->aura) { hot = 3.5; if ((hotT += dt) > 1) learned("enemy:" + e->kind->id, "drain"); } // inside a decoherer's haze it is hot
  }
  double harvest = mods.harvest ? 1 - least(0.4, 0.06 * drones()) : 1;
  drain = fridge > 0 || (mods.subspace && focusing) ? 0 : (C.drainBase * std::pow(boost > 1e6 ? std::min(n(), 16) : n(), C.drainExp) + least(env, C.envMax)) * laws::mul(&Law::drain) * mods.drain * harvest * hot * std::pow(0.9, has("cold")) * (game.mode == Mode::Arcade ? game.D.drain : 1);
  coh -= drain * dt; cohWait = C.regenDelay;
  if (coh < 30 && game.mode == Mode::Arcade) events::send(Offer{"fold", "coh"});
  if (coh <= 0 && folding <= 0) { coh = 0; if (mods.autoFold && fold()) feed("Protected fold", "cyan", "coherence ran out"); else { measureAll("Decoherence"); game.stats.decohered++; } }
}
// where one corner of the turning cube appears on the floor
void Player::place(Cat& c, double spread) const {
  if (!splits) { c.tx = c.ty = c.depth = 0; c.scale = 1; return; }
  double v[8] = {}, s = 1, depth = 0; for (int q = 0; q < splits; q++) v[q] = c.bits >> q & 1 ? 1 : -1;
  for (auto [i, j, speed] : turns(splits)) { double a = turnT * speed, k = std::cos(a), t = std::sin(a), vi = v[i], vj = v[j]; v[i] = vi * k - vj * t; v[j] = vi * t + vj * k; }
  for (int d = splits - 1; d >= 2; d--) { double f = 3.2 / most(1, 3.2 - v[d] * 0.5); s *= f; depth += v[d]; for (int k = 0; k < d; k++) v[k] *= f; } // perspective, one dimension after the other. With 256 cats a corner can turn up behind the viewer: it stays in front, or its place would be no number at all
  double px = v[0] * spread, py = splits >= 2 ? v[1] * spread : 0;
  if (splits == 1) { double a = turnT * 0.35; py = px * std::sin(a); px *= std::cos(a); }
  if (splits > 5) { double k = std::sqrt(s); px /= k; py /= k; s = std::pow(s, 0.4); } // otherwise 64 cats and more wouldn't fit on the screen
  c.tx = px; c.ty = py; c.depth = depth; c.scale = s;
}
// ----- shooting -----
double Player::mood() const { double k = mods.complement && n() == 1 ? 2 : 1; if (run::is("sd") && !fate.empty()) k *= fated() ? (mods.conspire ? 1.2 : 1) : mods.doomed ? 1.5 : 1; return k; }
void Player::shoot(double dt) {
  double rate = cfg.player.fireRate * mods.fire * (kick > 0 ? 2 : 1) * least(1, std::sqrt(32.0 / n())); // above 32 cats each one fires a little slower
  for (Cat& c : cats) if ((c.fireT -= dt) <= 0) { c.fireT = most(0, c.fireT + 1 / (rate * (c.trait == "owl" ? 1.4 : 1))); shootFrom(c.x, c.y, hue(c), false, c.trait == "sharp" ? 1.5 : 1); }
  for (size_t i = ghosts.size(); i-- > 0;) { Ghost& g = ghosts[i]; g.nameT -= dt; if (!g.drone && !g.stays && (g.life -= dt) <= 0) { ghosts.erase(ghosts.begin() + long(i)); continue; } if ((g.fireT -= dt) <= 0) { g.fireT += (g.drone ? 2 : 1) / rate; shootFrom(x + g.ox, y + g.oy, g.hue, true); } }
}
void Player::shootFrom(double fx, double fy, int h, bool ghost, double own) {
  double a = aim; Vec t;
  if (aimPoint) { double dx = world::dx(aimX - fx), dy = world::dy(aimY - fy); if (dx * dx + dy * dy > 3600) a = std::atan2(dy, dx); }
  if (mods.perCat && !ghost && game.nearestEnemy(fx, fy, 700, t)) { if (game.nearest->boss) t = game.autoAimOf(*game.nearest.get(), fx, fy); a = std::atan2(world::dy(t.y - fy), world::dx(t.x - fx)); }
  a += (rnd() - 0.5) * 0.045; double speed = cfg.player.bulletSpeed * (0.97 + rnd() * 0.06), dmg = cfg.player.bulletDmg * mods.dmg * own * mood();
  for (int k = -mods.spread; k <= mods.spread; k++) { double b = a + k * 0.11, c = std::cos(b), s = std::sin(b); volley::shoot(fx + c * 12, fy + s * 12, c * speed, s * speed, dmg * (k ? 0.6 : 1), h, ghost); }
  if (!ghost) for (Law* l : laws::active) l->onPlayerFire(a, n());
  sound::shot(n());
}
Vec Player::safeSpot() const { // here, unless a black hole or a boss is close; then the nearest clear place
  auto ok = [](double px, double py) { for (auto& h : holes::list) if (world::dist2(px, py, h->x, h->y) <= sq(h->f.r * 5 + 160)) return false; return !(game.boss && world::dist2(px, py, game.boss->x, game.boss->y) < 260 * 260); };
  double px = clamp(x, 80, W - 80), py = clamp(y, 80, H - 80); if (ok(px, py)) return {px, py};
  for (double r = 200; r <= 1600; r += 120) for (int k = 0; k < 16; k++) { double a = k / 16.0 * TAU, qx = clamp(px + std::cos(a) * r, 80, W - 80), qy = clamp(py + std::sin(a) * r, 80, H - 80); if (ok(qx, qy)) return {qx, qy}; }
  return {W / 2, H / 2};
}
void Player::respawn() {
  constexpr double Player::* LASTS[] = {&Player::boost, &Player::pierce, &Player::fridge, &Player::kick, &Player::echo}; double had[5]; for (int i = 0; i < 5; i++) had[i] = this->*LASTS[i]; int q = boostQ; Vec p = safeSpot(); reset(p.x, p.y);
  for (int i = 0; i < 5; i++) if (had[i] > 1e6) this->*LASTS[i] = had[i]; if (boost > 0) boostQ = q; // what the lab gives for good survives
  safeT = cfg.player.invulnRespawn; game.addScore(volley::clear(x, y, 420) * 5); fx::ring(x, y, 10, 180, 0.7, Hue::fx, 4); grid::impulse(x, y, 500, 300); sfx("respawn");
}
