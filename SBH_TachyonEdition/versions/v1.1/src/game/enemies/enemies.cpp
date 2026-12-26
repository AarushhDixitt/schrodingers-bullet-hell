// What all enemies share: the table, the two ways of moving, shooting, groups that arrive together, quark triads and links.
#include "core/files.h"
#include "core/text.h"
#include "game/enemies/kinds.h"

namespace enemies {
static vector<std::unique_ptr<EnemyKind>> table; static std::unordered_map<string, EnemyKind*> byId; static vector<string> all, big;
const EnemyKind* kind(std::string_view id) { auto it = byId.find(string(id)); return it == byId.end() ? nullptr : it->second; }
const vector<string>& ids() { return all; }
const vector<string>& elites() { return big; }

void load() {
  Json file = files::json("enemies.json"); const Json& types = std::as_const(file)["types"]; table.clear(); byId.clear(); all.clear(); big.clear(); for (auto& e : std::as_const(file)["elites"]) big.push_back(e.text());
  for (auto& id : types.keys()) {
    const Json& j = types[id]; auto k = std::make_unique<EnemyKind>(); auto& K = *k; K.id = id; K.name = j["info"][0].text(); K.text = j["info"][1].text(); K.hits = j["info"][2].text();
    K.r = j["r"].num(10); K.hp = j["hp"].num(1); K.score = j["score"].num(); K.mass = j["mass"].num(1); K.gridR = j["gridR"].num(); K.iconR = j["iconR"].num(); K.aura = j["aura"].num(); K.lens = j["lens"].num(); K.col = std::max(0, hueByName(j["col"].text("chalk"))); K.arrow = j.has("arrow") ? hueByName(j["arrow"].text()) : -1;
    K.minLevel = j["min"].whole(); K.dense = j["dense"].yes(); K.hideArrow = j["hideArrow"].yes(); K.elite = std::find(big.begin(), big.end(), id) != big.end(); string link = j["linkKind"].text(); K.link = link == "share" ? Link::Share : link == "anchor" ? Link::Anchor : link == "mirror" ? Link::Mirror : link == "bell" ? Link::Bell : Link::None;
    if (const Json& m = j["move"]; m.isObject()) { auto& M = K.move; M.on = true; M.keeps = m.has("keep"); M.speed = M.keeps ? m["speed"].num() : m["chase"].num(); M.acc = m["acc"].num(1); M.wob = m["wob"][0].num(); M.wobF = m["wob"][1].num(); M.zig = m["zig"][0].num(); M.zigF = m["zig"][1].num(); M.far = m["keep"][0].num(); M.near = m["keep"][1].num(); M.strafe = m["strafe"].num(); }
    if (const Json& f = j["fire"]; f.isObject()) { auto& F = K.fire; F.on = true; F.ring = f["pat"].text() == "ring"; F.first0 = f["first"][0].num(); F.first1 = f["first"][1].num(); F.every0 = f["every"][0].num(); F.every1 = f["every"][1].num(); F.speed = f["speed"].num(); F.spread = f["spread"].num(); F.view = f["view"].num(40); F.n = f["n"].whole(1); F.text = f["text"].text(); F.r = f["b"]["r"].num(7); F.kind = f["b"]["kind"].whole(); F.col = std::max(0, hueByName(f["b"]["col"].text("red"))); }
    all.push_back(id); byId[id] = k.get(); table.push_back(std::move(k));
  }
  kinds::particles(); kinds::people(); kinds::heavy(); kinds::entangled();
}

// ----- moving -----
double pace(const Enemy&) { return game.enemySpeed; }
Aim toCat(double x, double y) { double dx = world::dx(game.target.x - x), dy = world::dy(game.target.y - y), d = len(dx, dy); if (!d) d = 1; return {dx / d, dy / d, d}; }
void move(Enemy& e, double dt, bool bounce) {
  e.x += e.vx * dt; e.y += e.vy * dt; world::contain(e, e.r, bounce); auto& w = world::wall;
  if (w.on && !world::wrap && std::abs(e.x - w.x) < w.hw + e.r && !(w.open && e.y > w.d0 && e.y < w.d1)) { int side = e.x < w.x ? -1 : 1; e.x = w.x + side * (w.hw + e.r); e.vx = std::abs(e.vx) * side; }
}
void chase(Enemy& e, double speed, double acc, double dt) { // straight at the cats, some of them on a wobbling or zigzag path
  auto& m = e.kind->move; steer(e, game.target.x, game.target.y, speed * pace(e), acc, dt);
  if (double side = m.wob ? std::sin(e.t * m.wobF + e.ph) * m.wob : m.zig ? (std::sin(e.t * m.zigF + e.ph) > 0 ? m.zig : -m.zig) : 0) { Aim a = toCat(e); e.x -= a.y * side * dt; e.y += a.x * side * dt; }
  move(e, dt);
}
static void keep(Enemy& e, double dt) { // stays at a certain distance and circles
  auto& m = e.kind->move; Aim a = toCat(e); double want = a.d > m.far ? 1 : a.d < m.near ? -1 : 0, sp = m.speed * pace(e), st = m.strafe * e.orb, k = least(1, m.acc * dt);
  e.vx += ((a.x * want - a.y * st) * sp - e.vx) * k; e.vy += ((a.y * want + a.x * st) * sp - e.vy) * k; e.drag = m.acc; move(e, dt);
}

// ----- shooting -----
Vec firePos(const Enemy& e) { if (e.copies.empty()) return {e.x, e.y}; auto& p = e.copies[size_t(rndi(0, int(e.copies.size()) - 1))]; return {e.x + p.dx, e.y + p.dy}; } // with several copies, any of them may shoot
static void shoot(Enemy& e, double dt) {
  auto& f = e.kind->fire; if (e.fire < -1e8) e.fire = rnd(f.first0, f.first1); if (!kinds::due(e, e.fire, dt, f.every0, f.every1, f.view)) return;
  Vec p = firePos(e); Fire b; b.hue = e.kind->fireHue ? e.kind->fireHue() : f.col; b.r = f.r; b.shape = f.kind; if (f.ring) volley::ring(p.x, p.y, f.n, f.speed, b, rnd(TAU)); else volley::aimed(p.x, p.y, game.target.x, game.target.y, f.speed, b, f.n, f.spread);
  if (!f.text.empty()) kinds::words(e.x, e.y - 30, f.text.c_str(), b.hue, 13, 0.7); sfx("eshot");
}
void step(Enemy& e, double dt) { auto& k = *e.kind; if (k.move.on) { if (k.move.keeps) keep(e, dt); else chase(e, e.spd > 0 ? e.spd : k.move.speed, k.move.acc, dt); } if (k.fire.on) shoot(e, dt); if (k.tick) k.tick(e, dt); }

// ----- groups that arrive together -----
void tie(Enemy* a, Enemy* b) { if (a && b) { a->link = b; b->link = a; } }
void spawnSpecial(const string& what, double x, double y) {
  double a = rnd(TAU), c = std::cos(a), s = std::sin(a);
  if (what == "@triad") {
    auto T = std::make_shared<Triad>(); T->x = x; T->y = y; T->a = a; T->crew = 3; for (int k = 0; k < 3; k++) { Extra o; o.slot = k; o.body = T; double b = a + k * TAU / 3; T->members[k] = game.add("quark", x + std::cos(b) * 34, y + std::sin(b) * 34, o); } game.triads.push_back(T);
  } else if (what == "@twins") { Extra o; Enemy* p = game.add("twin", x - c * 55, y - s * 55, o); o.side = -1; tie(p, game.add("twin", x + c * 55, y + s * 55, o)); }
  else if (what == "@shade") { Enemy* p = game.add("shade", x, y); Vec q = game.farPoint(520, 120); tie(p, game.add("anchor", q.x, q.y)); }
  else if (what == "@mirror") { Extra o; o.body = std::make_shared<Body>(Body{x, y, 0, 0, a, 1.2, 2}); Enemy* p = game.add("mirror", x + 150, y, o); o.slot = 1; tie(p, game.add("mirror", x - 150, y, o)); }
  else if (what == "@bell") { double from = std::atan2(y - game.target.y, x - game.target.x); Enemy* p[2]; for (int k = 0; k < 2; k++) { Extra o; o.slot = k; o.angle = from + k * PI; p[k] = game.add("bellpair", game.target.x + std::cos(o.angle) * 420, game.target.y + std::sin(o.angle) * 420, o); } tie(p[0], p[1]); }
}

string called(const EnemyKind& k) { // people keep their capitals
  string n = k.name; if (k.id == "darkmatter") return lower(n); if (k.id == "friend") return n; if (k.id != "higgs" && k.id != "bellpair") n = lower(n); return (n.find_first_of("aeiouAEIOU") == 0 ? "an " : "a ") + n;
}
bool isBody(const string& s) { return startsWith(s, "a ") || startsWith(s, "an ") || startsWith(s, "dark matter") || startsWith(s, "Wigner"); }

// ----- quark triads: kill all three within a few seconds, or the dead ones grow back -----
void updateTriad(Triad& T, double dt) {
  int live = 0; for (auto& m : T.members) live += bool(m); T.crew = live; steer(T, game.target.x, game.target.y, (95 + (3 - live) * 25) * game.enemySpeed, 1.5, dt); double pace = fields::time(T.x, T.y, Kind::Enemy);
  T.x += T.vx * dt * pace; T.y += T.vy * dt * pace; if (world::wrap) { T.x = world::inX(T.x); T.y = world::inY(T.y); } else { T.x = clamp(T.x, 50, W - 50); T.y = clamp(T.y, 50, H - 50); } T.a += T.way * dt * (1.3 + (3 - live) * 0.8); if (T.done) return;
  for (int s = 0; s < 3; s++) {
    if (T.members[s] || T.regen[s] <= 0 || (T.regen[s] -= dt) > 0) continue; double a = T.a + T.way * s * TAU / 3, x = T.x + std::cos(a) * 34, y = T.y + std::sin(a) * 34; Extra o; o.slot = s; for (auto& q : game.triads) if (q.get() == &T) o.body = q;
    if (Enemy* e = game.add("quark", x, y, o)) { T.members[s] = e; fx::burst(x, y, 10, 120, e->col, {.life = 0.4}); } kinds::words(T.x, T.y - 26, "confinement", Hue::white, 11, 0.8); learned("enemy:quark", "confine");
  }
}
void gluon(Canvas& c, double x, double y, double dx, double dy, double t) {
  double d = len(dx, dy); if (!d) d = 1; c.beginPath(); for (int k = 0; k <= 28; k++) { double f = k / 28.0, w = std::sin(f * PI * 5 + t * 14) * 3.5, px = x + dx * f - dy / d * w, py = y + dy * f + dx / d * w; if (k) c.lineTo(px, py); else c.moveTo(px, py); } c.stroke();
}
void drawTriad(const Triad& T, Canvas& c) {
  const Enemy* m[3]; int n = 0; for (auto& e : T.members) if (e) m[n++] = e.get(); if (n < 2) return;
  pen::glowing(c, [&] { c.lineWidth = 2; c.strokeStyle = ink(PAL[Hue::yellow], 0.55); for (int i = 0; i < (n == 2 ? 1 : n); i++) { auto &a = *m[i], &b = *m[(i + 1) % n]; gluon(c, cam.nearX(a.x), cam.nearY(a.y), world::dx(b.x - a.x), world::dy(b.y - a.y), game.t); } });
}
// The thread between two linked enemies is a thin double helix, so that a partner can always be found
void drawLinks(Canvas& c) {
  static const int HUES[] = {Hue::gold, Hue::gold, Hue::violet, Hue::cyan, Hue::pink};
  pen::glowing(c, [&] { for (Enemy* e : game.enemies.list()) {
    Enemy* p = e->link.get(); if (!p || p->dead || e->dead || e->id > p->id || e->spawning || p->spawning) continue; Link kind = e->kind->link != Link::None ? e->kind->link : p->kind->link; Rgb col = PAL[HUES[int(kind)]];
    double x0 = cam.nearX(e->x), y0 = cam.nearY(e->y), dx = world::dx(p->x - e->x), dy = world::dy(p->y - e->y), d = len(dx, dy), lit = most(e->linkFlash, p->linkFlash); if (!d) d = 1; int n = std::clamp(int(d / 12), 10, 120);
    for (int s : {1, -1}) {
      c.strokeStyle = ink(lit > 0 ? PAL[Hue::white] : col, least(1, (0.3 + lit * 1.5) * (s > 0 ? 1 : 0.55))); c.lineWidth = s > 0 ? 2 : 1.3; c.beginPath();
      for (int k = 0; k <= n; k++) { double f = double(k) / n, w = s * std::sin(f * d / 24 - game.t * 6) * 6 * std::sqrt(std::abs(std::sin(f * PI))), px = x0 + dx * f - dy / d * w, py = y0 + dy * f + dx / d * w; if (k) c.lineTo(px, py); else c.moveTo(px, py); } c.stroke();
    }
  } });
}
}
EnemyKind& kinds::edit(const char* id) { return *enemies::byId.at(id); }
