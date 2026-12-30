// Who hits whom, how much it hurts, and what happens when something dies.
#include "core/files.h"
#include "game/boss.h"
#include "game/game.h"
#include "game/laws.h"
#include "game/waves.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/settings.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/grid.h"
#include "space/holes.h"
#include "space/mass.h"
#include "space/particles.h"

double Game::hitR() const { return cfg.player.hitR * mods.hitR * (mode == Mode::Arcade ? D.hitR : 1); }
bool Game::inView(double x, double y, double pad) const { double a = cam.nearX(x), b = cam.nearY(y); return a > view.x0 - pad && a < view.x1 + pad && b > view.y0 - pad && b < view.y1 + pad; }
int Game::clearBullets(double x, double y, double r, bool points) { int n = volley::clear(x, y, r); if (points && n) addScore(n * 5); return n; }
void Game::say(Enemy& e, const string& text, double seconds, bool detach) { if (mode == Mode::Attract || settings.ctext == "off" || (settings.ctext != "full" && (!speech.empty() || rnd() < 0.6))) return; speech.push_back({detach ? Ref<Enemy>() : Ref<Enemy>(&e), e.x, e.y, text, 0, seconds}); if (speech.size() > 8) speech.erase(speech.begin()); }
Vec Game::farPoint(double from, double margin) {
  for (int k = 0; k < 40; k++) { double x = rnd(margin, W - margin), y = rnd(margin, H - margin); if (world::dist2(x, y, player.x, player.y) > from * from) return {x, y}; }
  return {player.x > W / 2 ? margin * 2 : W - margin * 2, player.y > H / 2 ? margin * 2 : H - margin * 2};
}

// ----- arriving -----
Enemy* Game::add(std::string_view id, double x, double y, const Extra& o) {
  const EnemyKind* k = enemies::kind(id); if (!k) return nullptr;
  Enemy& e = *enemies.add(); e.kind = k; e.x = x; e.y = y; e.r = k->r; e.hp = e.maxHp = std::ceil(k->hp * hpMul); e.score = k->score; e.col = k->col; e.mass = k->mass; e.gridR = k->gridR; e.elite = k->elite; e.ph = rnd() * TAU; e.zombie = o.zombie; e.slot = o.slot; e.gen = o.gen; e.tough = o.tough;
  if (summonBy && !summonBy->dead) e.summoner = summonBy; // what a boss calls is part of it
  if (k->init) k->init(e, o); if (e.zombie) e.col = Hue::green;
  for (Law* l : laws::active) l->onAdd(e);
  if (!e.zombie) { events::send(FirstTime{"enemy:" + k->id}); saw("enemy:" + k->id); }
  return &e;
}
void Game::queue(const string& what, double x, double y, double delay, const Extra& o) {
  auto& q = world::box; Vec p{x, y}; if (world::wrap) p = {world::inX(x), world::inY(y)}; else p = {clamp(x, q.x0 + 40, q.x1 - 40), clamp(y, q.y0 + 40, q.y1 - 40)};
  double dx = world::dx(p.x - player.x), dy = world::dy(p.y - player.y), d = len(dx, dy); // never right on top of the cat
  if (d < 170) { if (!d) d = 1; p = {player.x + dx / d * 170, player.y + dy / d * 170}; if (!world::wrap) p = {clamp(p.x, q.x0 + 40, q.x1 - 40), clamp(p.y, q.y0 + 40, q.y1 - 40)}; }
  spawns.push_back({what, p.x, p.y, 0, 0.75, delay, o, summonBy});
}
Enemy* Game::spawnBoss(const string& id, int cycle, double hp) {
  Enemy& e = *enemies.add(); static const EnemyKind none = [] { EnemyKind k; k.id = "boss"; return k; }(); e.kind = &none; e.x = W / 2; e.y = 300; e.boss = bosses::make(id, e); if (!e.boss) { e.dead = true; return nullptr; }
  e.maxHp = e.hp = std::round(e.maxHp * cfg.boss.hp * (mode == Mode::Arcade ? D.boss : 1) * (1 + 0.35 * cycle) * hp * (mode == Mode::Lab ? 0.7 : 1)); bossHits = 0; bossFrom = {stats.time, stats.splits}; boss = &e; e.boss->start();
  events::send(FirstTime{"boss:" + id}); saw("boss:" + id); fx::ring(e.x, e.y, 20, 600, 1.1, e.col, 8); grid::impulse(e.x, e.y, 900, 600); cam.shake(0.7); Rgb c = PAL[e.col]; post.flashOf(c.r / 255, c.g / 255, c.b / 255, 0.5); sfx("bossIntro"); return &e;
}
void Game::removeBoss() { if (!boss) return; boss->dead = true; boss->boss->cleanup(); boss = nullptr; }
void Game::bossPhase(Enemy& b) {
  int p = ++b.boss->phase; learned("boss:" + b.boss->id, "phase"); hitStop = 0.12; cam.shake(0.6); fx::ring(b.x, b.y, 30, 420, 0.8, b.col, 6); grid::impulse(b.x, b.y, 800, 500); clearBullets(b.x, b.y, 2000, true);
  banner(p == 2 ? "PHASE II" : "PHASE III", b.boss->name + " is getting serious.", 1.6); sfx("bossPhase"); sound::music("boss2", wave);
}
const char* Game::bossWindow(Enemy& b) { return b.boss ? b.boss->window() : nullptr; }

// ----- hurting -----
void Game::damage(Enemy& e, double dmg, double x, double y, bool viaLink) {
  if (e.dead || e.spawning) return;
  if (e.boss && (e.boss->safe || director.phase == Director::BossIntro)) { fx::spawn(x, y, 0, 0, 0.12, 5, Hue::dim); return; }
  if (e.heavy) dmg *= 0.5;
  if (mods.observe && !viaLink && std::abs(angDiff(player.aim, std::atan2(world::dy(e.y - player.y), world::dx(e.x - player.x)))) < 0.22) dmg *= 1.35;
  if (e.boss) { // bosses wear armour, except while their weak window is open
    const char* open = e.boss->window(); dmg *= cfg.boss.armour * (open ? cfg.boss.window : 1) * e.boss->armour(); stats.bossDmg += dmg; if (open) { stats.windowDmg += dmg; learned("boss:" + e.boss->id, "window"); } else if (rnd() < 0.06) fx::text(x, y - 12, "armoured", Hue::dim, {.size = 10, .life = 0.4});
  }
  if (e.kind->armour) { dmg = e.kind->armour(e, dmg, x, y); if (!dmg) return; }
  e.hp -= dmg; e.flash = 0.07; if (!e.boss || rnd() < 0.35) fx::sparks(x, y, e.boss ? 2 : 3, 260, e.col, std::atan2(y - e.y, x - e.x), 1.6, 0.3); sound::hit(bool(e.boss));
  if (e.partner && !viaLink && !e.partner->dead) { Enemy& p = *e.partner.get(); e.linkFlash = p.linkFlash = 0.18; damage(p, dmg, p.x, p.y, true); }
  if (e.link && !viaLink && !e.link->dead) {
    Enemy& p = *e.link.get();
    if (e.kind->link == Link::Share) { e.linkFlash = p.linkFlash = 0.18; damage(p, dmg, p.x, p.y, true); learned("enemy:twin", "share"); }
    else if (e.kind->link == Link::Mirror && p.stunT <= 0.3) { p.stunT = 0.6; e.linkFlash = p.linkFlash = 0.3; learned("enemy:mirror", "freeze"); }
  }
  if (e.hp <= 0) kill(e, "shot");
}
void Game::blastAt(double x, double y, double r, double dmg) { vector<Enemy*> row = enemies.list(); for (Enemy* e : row) if (e->id && !e->dead && !e->spawning && world::dist2(e->x, e->y, x, y) < sq(r + e->r)) damage(*e, dmg, e->x, e->y); }
void Game::kill(Enemy& e, const char* cause, bool silent) {
  if (e.dead) return; e.dead = true; if (e.boss) { bossDeath(e); return; }
  double x = e.x, y = e.y; const string& id = e.kind->id; std::string_view by = cause; if (!e.ghost) stats.killsBy[id]++;
  if (e.kind->onDeath) e.kind->onDeath(e);
  if (!silent) {
    fx::shatter(x, y, e.col, 7 + int(std::lround(e.r / 3)), e.r * 1.1, 200 + e.r * 6); fx::burst(x, y, 10 + e.r, 150 + e.r * 9, {e.col, Hue::white}, {.life = 0.55, .size = 3.4}); fx::ring(x, y, e.r * 0.5, e.r * 3.2, 0.35, e.col, 2.4);
    if (rnd() < 0.7) fx::track(x, y, e.r > 15 ? 4 : 2, {e.col, Hue::white, e.col}, 200 + e.r * 8);
    grid::impulse(x, y, 120 + e.r * 9, 90 + e.r * 4); sound::explode(e.r); cam.shake(e.r > 20 ? 0.25 : 0.04);
  }
  if (by == "blackhole" && ++stats.holeKills >= 20) feat("holes20");
  if (by == "shot" || by == "fold" || by == "blackhole" || by == "chain" || (by == "annihilate" && !silent)) { // it counts
    stats.kills++; mult = most(mult, least(cfg.multMax, mult + cfg.multStep * (1 + 0.25 * player.splits))); stats.bestMult = most(stats.bestMult, mult); addScore(e.score * (e.zombie ? 1.5 : 1), x, y, e.elite ? e.kind->name : "");
    if (!e.zombie) { learned("enemy:" + id, "kill"); counted("enemy:" + id); }
    drop(e); if (mods.emission && !mods.noCool && player.splits > 0 && seeded::g("drop")() < mods.emission) spawnPickup(Pickup::Cool, x, y);
    if (e.elite) eliteDown(e);
    if (e.summoner && !e.summoner->dead && e.summoner.get() == boss) summonHurt(e, *boss);
    if (inFold) foldKills++;
    if (mods.decay && blasts.size() < 40) blasts.push_back({x, y, 0, 80 + e.r * 0.8});
    if (chainDepth < 4) { chainDepth++; if (mods.chain && by != "chain") chainArc(x, y, 2.5 * mods.chain); if (mods.anti && by == "shot" && rnd() < mods.anti) annihilate(x, y, 105, 4); chainDepth--; }
  }
  if (e.partner && !e.partner->dead) { Enemy& p = *e.partner.get(); e.partner.clear(); p.partner.clear(); fx::text(p.x, p.y - 20, "spooky action", Hue::gold, {.size = 12, .serif = true}); kill(p, "chain"); }
  if (e.link && !e.link->dead) { // twins die together; cut an Anchor and what it holds collapses; mirror and Bell partners carry on alone
    Enemy& p = *e.link.get(); Link k = e.kind->link != Link::None ? e.kind->link : p.kind->link; e.link.clear(); p.link.clear();
    if (k == Link::Share) { fx::text(p.x, p.y - 20, "spooky action?", Hue::gold, {.size = 12, .serif = true}); learned("enemy:twin", "together"); kill(p, "chain"); }
    else if (k == Link::Anchor) { fx::text(p.x, p.y - (p.r + 18), "collapsed", Hue::violet, {.size = 16, .life = 1.2, .serif = true}); fx::ring(p.x, p.y, 10, p.r * 4, 0.5, Hue::violet, 4); learned("enemy:" + p.kind->id, "collapse"); learned("enemy:anchor", "cut"); kill(p, "chain"); }
  }
  for (Law* l : laws::active) l->onKill(e);
}
void Game::chainArc(double x, double y, double dmg) { Vec p; if (!nearestEnemy(x, y, 270, p, 60000)) return; zaps.push_back({x, y, p.x, p.y, 0, rnd() * 99}); damage(*nearest.get(), dmg, p.x, p.y, true); }
void Game::eliteDown(Enemy& e) { stats.eliteKills++; feed(e.kind->name + " defeated", "gold", "power-up dropped"); for (int k = 0; k < mods.eliteDrops; k++) spawnPickup(rollPower(), e.x + rnd(-30, 30), e.y + rnd(-30, 30)); fx::ring(e.x, e.y, 10, 260, 0.7, Hue::gold, 6); hitStop = 0.06; cam.shake(0.4); feat("elite:" + e.kind->id); if (stats.eliteKills >= 10) feat("elite10"); }
void Game::summonHurt(Enemy& e, Enemy& b) { // killing what a boss has called takes a slice of its health, straight through the armour
  if (b.dead || director.phase == Director::BossIntro) return;
  const string& id = e.kind->id; double k = id == "friend" ? 0.05 : id == "bellpair" ? 0.02 : 0.015; b.hp = most(0, b.hp - most(1, b.maxHp * k)); b.flash = 0.12; zaps.push_back({e.x, e.y, b.x, b.y, 0, rnd() * 99});
  fx::text(b.x, b.y - b.r - 20, str("−%.0f%%", k * 100), Hue::gold, {.size = 16, .life = 0.9}); learned("boss:" + b.boss->id, "summon"); if (b.hp <= 0) kill(b, "shot");
}
void Game::bossDeath(Enemy& b) {
  b.boss->cleanup(); stats.bossKills++; stats.bosses.push_back(b.boss->id); events::send(BossBeaten{b}); stats.lastWin = stats.windowDmg / most(1e-9, stats.bossDmg); stats.bossDmg = stats.windowDmg = 0; b.boss->onDeath();
  hitStop = 0.25; slowmo(1.6, 0.25); cam.shake(1); double x = b.x, y = b.y; int col = b.col;
  for (int k = 0; k < 6; k++) later(k * 0.14, [=] { fx::burst(x + rnd(-80, 80), y + rnd(-80, 80), 50, 520, {col, Hue::white, Hue::gold}, {.life = 1, .size = 5}); fx::ring(x, y, 20, 300 + k * 80, 0.9, col, 6); sound::explode(60); });
  fx::shatter(x, y, col, 60, 40, 600); fx::track(x, y, 36, {col, Hue::white, Hue::gold, Hue::cyan}, 620); grid::impulse(x, y, 1800, 900); post.flashOf(1, 1, 1, 0.9); post.glitch = 1; clearBullets(x, y, 4000, true); addScore(b.score, x, y - 40, "boss down"); blasts.clear();
  for (int k = 0; k < (mods.noCool ? 1 : 5); k++) { static const Pickup::What GOOD[] = {Pickup::Boost, Pickup::Pierce, Pickup::Fridge}; spawnPickup(k ? Pickup::Cool : seeded::g("power").pick(GOOD), x + rnd(-90, 90), y + rnd(-60, 60)); }
  sfx("bossDeath"); sound::say(replaceAll(b.boss->name, "’", "") + " collapsed.", 2); rumble(1, 600);
}

// ----- blasts -----
void Game::collapseWave(double x, double y) { // Copenhagen: a hit that you survive collapses violently
  double R = 230 * (mods.cascade ? 1.5 : 1); fx::ring(x, y, 10, R, 0.45, Hue::white, 5); grid::impulse(x, y, 700, R); blastAt(x, y, R, 10 + 3 * player.n()); if (mods.cascade) volley::clear(x, y, R * 0.8);
}
void Game::annihilate(double x, double y, double r, double dmg, bool hurtsPlayer) {
  fx::ring(x, y, 6, r, 0.4, Hue::pink, 4); fx::ring(x, y, 4, r * 0.7, 0.3, Hue::white, 3); fx::burst(x, y, 24, 320, {Hue::pink, Hue::white}, {.life = 0.45, .size = 4}); fx::text(x, y - 10, "γ γ", Hue::white, {.size = 16, .life = 0.7, .serif = true});
  grid::impulse(x, y, 400, r * 1.6); cam.shake(0.15); sfx("annihilate"); blastAt(x, y, r, dmg); if (hurtsPlayer) player.hit(player.near(x, y, r), "annihilation");
}
void Game::tickBlasts(double dt) { // vacuum decay: a ring where something died, then the explosion. It doesn't care whose cat is standing there
  for (size_t i = blasts.size(); i-- > 0;) {
    if ((blasts[i].t += dt) < cfg.decay.fuse) continue; Blast b = blasts[i]; blasts.erase(blasts.begin() + long(i));
    fx::ring(b.x, b.y, b.r * 0.3, b.r, 0.3, Hue::red, 5); fx::burst(b.x, b.y, 14, b.r * 2.6, {Hue::red, Hue::gold, Hue::white}, {.life = 0.4, .size = 4}); grid::impulse(b.x, b.y, 300, b.r * 1.5); cam.shake(0.05); sound::explode(14);
    blastAt(b.x, b.y, b.r, cfg.decay.dmg * mods.dmg); player.hit(player.near(b.x, b.y, b.r + hitR() * 0.5), "vacuum decay");
  }
}
void Game::foldBlast(double x, double y, int N, double k0, double dmgK, double hits) {
  double R = (130 + 70 * std::log2(std::max(2, N))) * mods.foldR * std::sqrt(k0), dmg = (4 + 2.6 * N) * mods.foldDmg * k0 * dmgK; inFold = true; foldKills = 0;
  fx::ring(x, y, 10, R, 0.55, Hue::cyan, 7); fx::ring(x, y, 10, R * 0.75, 0.45, Hue::magenta, 4); fx::ring(x, y, 10, R * 1.1, 0.7, Hue::gold, 2); for (int k = 0; k < 4; k++) fx::burst(x, y, 16, R * 2.2, k * 8, {.life = 0.55, .size = 4});
  grid::impulse(x, y, 1100 + N * 40, R * 1.4); post.waves.push_back({x, y, 0, R * 1.3, 0, 0.6, 0.025}); cam.shake(0.3 + N * 0.02); post.ca = most(post.ca, 0.012); sfx("fold", N); sound::meow(N >= 8 ? "big" : "happy");
  if (int n = volley::clear(x, y, R, 1)) addScore(n * 10, x, y - 70, str("%d bullet%s absorbed", n, n == 1 ? "" : "s"));
  vector<Enemy*> row = enemies.list();
  for (Enemy* p : row) {
    Enemy& e = *p; if (e.dead || !e.id || e.spawning) continue; double dx = world::dx(e.x - x), dy = world::dy(e.y - y), d = len(dx, dy); if (d >= R + e.r) continue; double k = 1 - 0.5 * d / (R + e.r); if (!d) d = 1;
    if (!e.boss) { e.vx += dx / d * 600 / most(mass::LIGHT, e.mass); e.vy += dy / d * 600 / most(mass::LIGHT, e.mass); }
    if (e.boss || e.elite || e.kind->armour) { damage(e, dmg * k, e.x, e.y); continue; }
    e.hp -= dmg * k; e.flash = 0.1; if (e.hp <= 0) kill(e, "fold");
  }
  fx::text(x, y - 40, string("Ĥ") + (N > 2 ? "^⊗" + str("%.0f", std::log2(N)) : string()) + str("  fold ×%d", N) + (hits > 1 ? str("   hits ×%.1f", hits) : string()), hits > 2.4 ? Hue::gold : Hue::cyan, {.size = hits > 1 ? 18.0 : 16.0, .life = 0.9, .serif = true}); inFold = false;
  if (foldKills >= 8) feat("chain8"); if (foldKills >= 16) feat("chain16"); if (N >= 16) feat("fold16"); if (N >= 64) feat("fold64");
}
void Game::beam(double x, double y, double a, double length, double half, const string& cause) { player.hit(player.onLine(x, y, a, length, half), cause); }

// ----- aiming -----
Vec Game::aimOf(Enemy& e, double x, double y) { return e.boss ? e.boss->aimPoint(x, y) : Vec{e.x, e.y}; }
Vec Game::autoAimOf(Enemy& e, double x, double y) { return e.boss ? e.boss->autoAim(x, y) : Vec{e.x, e.y}; }
bool Game::nearestEnemy(double x, double y, double r, Vec& where, double bossBias) {
  double bd = r * r; bool found = false;
  for (Enemy* e : enemies.list()) { if (e->dead || e->spawning || e->ghost) continue; Vec p = aimOf(*e, x, y); double d = world::dist2(p.x, p.y, x, y) - (e->boss ? bossBias : 0); if (d < bd) { bd = d; where = p; nearest = e; found = true; } }
  return found;
}
bool Game::autoTarget(double x, double y, Vec& where) { // sticks with its target until another one is clearly better, and aims ahead of moving ones
  Enemy *best = nullptr, *cur = nullptr; double bd = 1e12, cd = 1e12; static const EnemyKind* dark = enemies::kind("darkmatter");
  for (Enemy* e : enemies.list()) { if (e->dead || e->spawning || e->ghost) continue; Vec p = aimOf(*e, x, y); double d = world::dist2(p.x, p.y, x, y) - (e->boss ? 200000 : 0) + (e->kind == dark ? 160000 : 0) - (e->elite ? 60000 : 0); if (d < bd) { bd = d; best = e; } if (e == aimLock.get()) { cur = e; cd = d; } }
  double keep = 0.25 + 0.6 * settings.aimAssist; Enemy* t = cur && (bd > cd * (1 - keep) || cd < 160 * 160) ? cur : best; aimLock = t; if (!t) return false;
  where = autoAimOf(*t, x, y); if (t->boss) return true; double s = world::dist(t->x, t->y, x, y) / cfg.player.bulletSpeed; where.x += t->vx * s; where.y += t->vy * s; return true;
}

// ----- touching -----
namespace buckets {
namespace { constexpr int COLS = int(W / SIZE) + 3, ROWS = int(H / SIZE) + 3; vector<Enemy*> cell[COLS * ROWS]; vector<int> used; // one ring of cells around the arena
int cellOf(int i, int j) { if (world::wrap) { int w = int(std::ceil(W / SIZE)), h = int(std::ceil(H / SIZE)); i = (i % w + w) % w; j = (j % h + h) % h; } if (i < -1 || j < -1 || i > COLS - 2 || j > ROWS - 2) return -1; return (j + 1) * COLS + i + 1; } }
void build() {
  for (int c : used) cell[c].clear(); used.clear();
  for (Enemy* e : game.enemies.list()) {
    if (e->dead || e->boss) continue;
    auto put = [&](double x, double y, double r) { int c0 = -9; for (int j = int(std::floor((y - r) / SIZE)); j <= int(std::floor((y + r) / SIZE)); j++) for (int i = int(std::floor((x - r) / SIZE)); i <= int(std::floor((x + r) / SIZE)); i++) { int c = cellOf(i, j); if (c < 0 || c == c0) continue; auto& v = cell[c]; if (v.empty()) used.push_back(c); if (v.empty() || v.back() != e) v.push_back(e); } };
    double r = most(e->r, e->gridR); if (e->copies.empty()) put(e->x, e->y, r); else for (auto& p : e->copies) put(e->x + p.dx, e->y + p.dy, r);
  }
}
const vector<Enemy*>* at(double x, double y) { int c = cellOf(int(std::floor(x / SIZE)), int(std::floor(y / SIZE))); return c < 0 || cell[c].empty() ? nullptr : &cell[c]; }
}
void Game::collideShots() {
  static const vector<Copy> HERE(1);
  for (auto& b : shots) {
    double x = b.x, y = b.y, br = b.wave ? 6 + b.wide * 0.8 : 3; bool keeps = b.pierce || b.wave, gone = false;
    auto struck = [&](Enemy& e) { if (keeps) { b.last = e.id; if (b.wave && !e.boss) b.dmg *= 0.8f; } else gone = true; };
    if (boss && !boss->dead && b.last != boss->id) { double m = boss->boss->hit(boss->x + world::dx(x - boss->x), boss->y + world::dy(y - boss->y)); if (m > 0) { Enemy& e = *boss; damage(e, b.dmg * m * (b.wave ? 0.7 : 1), x, y); if (m > 1 && rnd() < 0.3) fx::text(x, y - 10, "weak point", Hue::white, {.size = 11, .life = 0.5}); struck(e); } }
    for (double cy = y - br; !gone && cy < y + br + buckets::SIZE; cy += buckets::SIZE) { bool hit = false; for (double cx = x - br; !hit && cx < x + br + buckets::SIZE; cx += buckets::SIZE) {
      auto* cell = buckets::at(least(cx, x + br), least(cy, y + br)); if (!cell) continue;
      for (Enemy* p : *cell) {
        Enemy& e = *p; if (e.dead || !e.id || e.ghost || b.last == e.id) continue;
        if (e.kind->shield && e.kind->shield(e, x, y, b.dmg)) { struck(e); hit = true; break; }
        auto& pts = e.copies.empty() ? HERE : e.copies; int k = -1; for (int i = 0; i < int(pts.size()); i++) if (world::dist2(x, y, e.x + pts[size_t(i)].dx, e.y + pts[size_t(i)].dy) < sq(e.r + br)) { k = i; break; }
        if (k < 0) continue;
        if (e.copies.empty()) damage(e, b.dmg * (b.wave ? 0.7 : 1), x, y);
        else { int n = int(e.copies.size()); if (resolveCopies(e, k, x, y)) { fx::text(e.x, e.y - 18, str("real (1/%d)", n), Hue::white, {.size = 12, .life = 0.8, .serif = true}); damage(e, b.dmg, x, y); } else { fx::burst(x, y, 10, 120, e.col, {.life = 0.35}); sfx("pop"); } }
        struck(e); hit = true; break;
      }
    } if (hit) break; }
    if (gone) b.life = 0;
  }
}
bool Game::resolveCopies(Enemy& e, int k, double x, double y) { // something touched one copy of a superposed enemy: was it the real one?
  int n = int(e.copies.size()); Copy p = e.copies[size_t(k)]; bool real_ = rnd() < 1.0 / n; outcome(real_ ? 1.0 / n : 1 - 1.0 / n); if (real_) { e.x += p.dx; e.y += p.dy; e.copies.clear(); return true; }
  e.copies.erase(e.copies.begin() + k); if (n == 2) { e.x += e.copies[0].dx; e.y += e.copies[0].dy; e.copies.clear(); } fx::text(x, y - 16, "not real", Hue::dim, {.size = 11, .life = 0.6, .serif = true}); return false;
}
void Game::collideCats() {
  Player& P = player; double hr = hitR(), gr = cfg.grazeR * mods.grazeR, odds = cfg.meas.oddsR, reach = 40; bool safe = P.safeT > 0 || P.folding > 0 || unhurt; for (auto& c : P.cats) reach = most(reach, std::abs(c.ox) + std::abs(c.oy) + 40);
  static vector<char> struck; struck.assign(P.cats.size(), 0); vector<int> spent; double far = most(reach, odds), danger = 1e9;
  for (int i = 0; i < bullets.n; i++) {
    Bullet& b = bullets[i]; if (b.delay > 0 || b.faint() || std::abs(world::dx(b.x - P.x)) > far || std::abs(world::dy(b.y - P.y)) > far) continue; bool used = false;
    for (size_t k = 0; k < P.cats.size(); k++) {
      Cat& c = P.cats[k]; double dx = world::dx(b.x - c.x), dy = world::dy(b.y - c.y), d2 = dx * dx + dy * dy; danger = least(danger, d2); if (c.grace > 0) continue; // still flying out of a split
      if (d2 < sq(b.r * 0.78 + hr)) { if (!safe) { struck[k] = 1; used = true; } }
      else if (d2 < sq(b.r + gr) && !b.grazed) { b.grazed = true; stats.grazes++; addScore(8 * mods.graze); P.coh = least(cfg.coh.max, P.coh + 0.6 * mods.graze); P.learn(cfg.evid.graze); fx::sparks(c.x + dx * 0.5, c.y + dy * 0.5, 2, 160, Hue::white, std::atan2(-dy, -dx), 1.2, 0.2); sfx("graze"); }
    }
    if (used) spent.push_back(i);
  }
  // who: the last one that ran into a cat
  bool body = false; string who; auto touched = [&](size_t k, Enemy& e) { struck[k] = 1; who = e.boss ? e.boss->name : enemies::called(*e.kind); body = true; }; if (!safe) { vector<Enemy*> row = enemies.list(); for (Enemy* p : row) {
    Enemy& e = *p; if (e.dead || !e.id || e.spawning || e.harmless || (e.ghost && !e.boss)) continue;
    if (e.boss) { for (size_t k = 0; k < P.cats.size(); k++) if (P.cats[k].grace <= 0 && e.boss->touches(e.x + world::dx(P.cats[k].x - e.x), e.y + world::dy(P.cats[k].y - e.y), hr)) touched(k, e); continue; }
    if (std::abs(world::dx(e.x - P.x)) > reach + 110 || std::abs(world::dy(e.y - P.y)) > reach + 110) continue;
    auto touching = [&](double x, double y, double r) { vector<int> v; for (int k = 0; k < P.n(); k++) { Cat& c = P.cats[size_t(k)]; if (c.grace <= 0 && world::dist2(c.x, c.y, x, y) < sq(r + hr)) v.push_back(k); } return v; };
    if (!e.copies.empty()) { for (int k = 0; k < int(e.copies.size()); k++) { double x = e.x + e.copies[size_t(k)].dx, y = e.y + e.copies[size_t(k)].dy; auto v = touching(x, y, e.r); if (v.empty()) continue; if (resolveCopies(e, k, x, y)) for (int c : v) touched(size_t(c), e); break; } continue; }
    auto v = touching(e.x, e.y, e.r * 0.85); if (v.empty()) continue; for (int c : v) touched(size_t(c), e);
    double dx = world::dx(e.x - P.x), dy = world::dy(e.y - P.y), d = len(dx, dy); if (!d) d = 1; e.vx += dx / d * 500 / most(mass::LIGHT, e.mass); e.vy += dy / d * 500 / most(mass::LIGHT, e.mass); damage(e, 2, e.x, e.y);
  } }
  P.danger = P.n() > 1 && !safe ? clamp(1 - (std::sqrt(danger) - hr) / (odds - hr), 0, 1) : 0; // how close the nearest bullet is, for the odds shown by the cats
  if (spent.empty() && !body) return;
  for (size_t i = spent.size(); i-- > 0;) bullets.kill(spent[i]); // the bullets that did the measuring are used up
  if (P.shield && !spent.empty()) { P.shield = false; P.shieldCd = 6; P.safeT = 0.3; fx::ring(P.x, P.y, 10, 70, 0.4, Hue::cyan, 4); sfx("glass"); return; } // the Zeno guard eats one
  vector<int> set; for (size_t k = 0; k < struck.size() && k < P.cats.size(); k++) if (struck[k]) set.push_back(int(k)); if (!set.empty()) P.measureHit(set, spent.empty() ? who : "bullet");
}

// ----- after a hit -----
void Game::onSurvive(double p) {
  rumble(0.15, 25); events::send(Survived{p}); if (++stats.steady >= 10) feat("steady"); post.ca = most(post.ca, 0.008); post.glitch = most(post.glitch, 0.25); cam.shake(0.2);
  static const char *LUCKY[] = {"Against the odds.", "The universe blinked.", "Very unlikely."}, *FINE[] = {"Alive.", "Still here.", "The dice were kind.", "Not this branch."}; if (p >= 0.5) sound::say(looks().pick(LUCKY), 1); else if (rnd() < 0.3) sound::say(looks().pick(FINE), 0);
}
void Game::onDeath(const string& cause, double x, double y) {
  static const Json words = files::json("text/words.json"); auto word = [&](const char* list) { return words[list][cause].text(); }; string shortly = word("causeShort"); if (shortly.empty()) shortly = cause.empty() ? "bullet" : cause;
  stats.deaths++; stats.steady = 0; stats.lastCause = cause.empty() ? "bullet" : cause; stats.causes[stats.lastCause]++; const Measurement* m = player.meas && player.meas->what == Measurement::Hit && player.meas->out ? player.meas.get() : nullptr; stats.lastCat = m && !m->who.empty() ? m->who : player.name; feed(stats.lastCat + " died", "red", shortly); bool arcade = mode == Mode::Arcade; if (arcade || mode == Mode::Tutorial) lives--; events::send(CatDied{stats.lastCause});
  if (arcade || mode == Mode::Lab) { // say plainly what happened: which cat, what got it, what the odds were, and what is left
    vector<string> say; string how = word("causeText");
    say.push_back(stats.lastCat + " was " + (!how.empty() ? how : (enemies::isBody(cause) ? "run over by " : "hit by ") + shortly)); if (m) say.push_back(m->p >= 0.999 ? "it was the only cat" : !m->decided.empty() ? "it needed " + m->decided + str(" and you were %d", m->n) : "a " + fmtFrac(m->p) + (!m->again ? " chance it was this one" : m->again == 1 ? " chance, your reroll failed" : m->again == 2 ? " chance, both rerolls failed" : " chance, all three rerolls failed"));
    if (arcade) say.push_back(lives <= 0 ? "no lives left" : lives == 1 ? "last life" : str("%d lives left", lives)); banner(arcade && lives <= 0 ? "THE CAT IS DEAD" : "COLLAPSED", join(say, " · "), 2.2, 5);
  }
  mult = 1; fx::burst(x, y, 70, 520, {Hue::red, Hue::white, Hue::magenta}, {.life = 1.1, .size = 5}); fx::shatter(x, y, Hue::red, 18, 18, 420); fx::track(x, y, 10, {Hue::red, Hue::magenta, Hue::white}, 420); fx::ring(x, y, 10, 260, 0.8, Hue::red, 6); fx::text(x, y - 40, "|dead⟩", Hue::red, {.size = 30, .life = 1.8, .serif = true, .vy = -20, .always = true});
  grid::impulse(x, y, 1500, 500); post.flashOf(1, 0.2, 0.3, 0.55); post.glitch = 1; post.ca = 0.02; cam.shake(0.95); hitStop = 0.08; volley::clear(x, y, 340); sfx("death"); sound::meow("sad");
  static const char* SAY[] = {"Collapsed.", "Dead, in this timeline.", "Branch lost.", "Another life."}; if (arcade && lives <= 0) { dyingT = 2.4; sound::say("The cat is dead.", 2); slowmo(2.4, 0.2); } else if (arcade) sound::say(looks().pick(SAY), 1);
}
