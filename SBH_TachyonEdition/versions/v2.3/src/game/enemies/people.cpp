// Scientists. Each job dresses differently, and no two of them look quite alike: skin, hair and hairstyle come from their number.
#include "core/files.h"
#include "game/enemies/kinds.h"

using namespace enemies; using namespace pen; using namespace kinds;
namespace {
enum Hair { Curly, Spiky, Bun, Bald, Straight, Messy, Ponytail, Beanie, Own }; enum Glasses { NoGlasses, Goggles, RoundOnes, Square };
struct Outfit { const char* job; u32 coat, trim, legs; int glasses, hair; bool beard, hood, bags; u32 tie, cap; };
const Outfit OUTFITS[] = {
  {"physicist", 0xe9e6f7, 0x8f88b8, 0x3a3166, Goggles, Own, false, false, false, 0, 0},                       // a white lab coat and safety goggles
  {"professor", 0x8a5a3a, 0x5e3a22, 0x2a2030, RoundOnes, Bald, true, false, false, 0xff3b55, 0},              // tweed, a beard and a bow tie
  {"postdoc", 0x4b3a8a, 0x2c2160, 0x2a2a3a, Square, Messy, false, true, true, 0, 0},                          // a hoodie, and no sleep
  {"assistant", 0x3fae7a, 0x24704c, 0x24704c, NoGlasses, Ponytail, false, false, false, 0, 0x3fae7a},         // green scrubs and a cap
  {"friend", 0x3a6ccf, 0x203f86, 0x1e2a55, RoundOnes, Beanie, false, false, false, 0, 0xffcf4a},              // blue overalls and a yellow beanie
};
vector<Rgb> skins, hairs; std::unordered_map<string, vector<string>> lines;
const string& oneOf(const char* list) { return looks().pick(lines[list]); }

struct Person { bool charging; double shoot, call, papers, R; };
struct Assistant { double flee, helped; bool heals, runs; };
void turnTo(Enemy& e) { e.face = toCat(e).x >= 0 ? 1 : -1; }

// Walks up to the cats and takes a measurement: every cat inside the ring, or none of them
bool measures(Enemy& e, const char* who) { double x = e.x, y = e.y, r = e.own<Person>().R; return player.measureRegion([=](const Cat& b) { return world::dist2(b.x, b.y, x, y) < r * r; }, x, y, who); }
void physicist(Enemy& e, double dt) {
  auto& P = e.own<Person>(); Aim a = toCat(e); e.face = a.x >= 0 ? 1 : -1; e.st -= dt;
  if (!P.charging) {
    steer(e, game.target.x, game.target.y, 96 * pace(e), 2, dt); move(e, dt); if (a.d < 200 && player.n() > 1 && e.st <= 0) { P.charging = true; e.st = e.st0 = 0.85 * game.tele(); sfx("charge"); }
    if (player.n() == 1 && due(e, P.shoot, dt, 2.4, 3.2)) { volley::aimed(e.x, e.y - 6, game.target.x, game.target.y, 210, {.hue = Hue::ice, .r = 6.5, .shape = ::Long}); sfx("eshot"); seen(e, "photons"); }
  } else {
    slowDown(e, 20, dt); move(e, dt); if (e.st > 0) return; if (measures(e, "NEAR PHYSICIST")) { game.say(e, oneOf("click"), 1.2); seen(e, "measure"); }
    fx::ring(e.x, e.y, 10, P.R, 0.45, Hue::white, 3); fx::burst(e.x, e.y - 8, 14, 260, Hue::white, {.life = 0.3}); P.charging = false; e.st = 3.6;
  }
}
void professor(Enemy& e, double dt) { // slow, enormous measurements; the students do the rest
  auto& P = e.own<Person>(); Aim a = toCat(e); e.face = a.x >= 0 ? 1 : -1; e.st -= dt;
  if (!P.charging) {
    steer(e, game.target.x, game.target.y, 55 * pace(e), 1.5, dt); move(e, dt); if (a.d < 360 && player.n() > 1 && e.st <= 0) { P.charging = true; e.st = e.st0 = 1.5 * game.tele(); sfx("charge"); game.say(e, "Hold still for the camera.", 1.4); }
    if ((P.call -= dt) <= 0) { P.call = 9 / std::sqrt(game.fireRate); int n = 0; for (Enemy* o : game.enemies.list()) n += o->kind->id == "physicist" && !o->dead; if (n < 4) { for (int s : {-1, 1}) game.queue("physicist", e.x + s * 60, e.y + 30); game.say(e, "Students! Measure that cat.", 1.6); seen(e, "summon"); } }
    if (due(e, P.papers, dt, 2.6, 3.4)) { aim(e, 210, {.hue = Hue::chalk, .r = 8, .shape = Gear}, 5, 0.7); sfx("eshot"); }
  } else { slowDown(e, 20, dt); move(e, dt); if (e.st > 0) return; measures(e, "NEAR THE PROFESSOR"); seen(e, "measure"); fx::ring(e.x, e.y, 10, P.R, 0.55, Hue::white, 4); cam.shake(0.2); P.charging = false; e.st = 5; }
}
void assistant(Enemy& e, double dt) { // hides behind its elite and heals it. Alone, it panics and runs
  auto& A = e.own<Assistant>(); Enemy* B = e.other.get(); A.heals = false;
  if (!B || B->dead) {
    if (!A.runs) { A.runs = true; A.flee = 6; game.say(e, oneOf("assistBye"), 1.6, true); seen(e, "flee"); } Aim a = toCat(e); double k = damp(4, dt); e.vx += (-a.x * 250 - e.vx) * k; e.vy += (-a.y * 250 - e.vy) * k; move(e, dt); e.face = e.vx >= 0 ? 1 : -1;
    if ((A.flee -= dt) <= 0) { words(e.x, e.y - 20, "escaped", Hue::green); game.kill(e, "escape", true); } return;
  }
  Aim a = toCat(*B); double back = (B->gridR ? B->gridR : B->r) + 70; steer(e, B->x - a.x * back, B->y - a.y * back, 240 * pace(e), 3, dt); move(e, dt); e.face = a.x >= 0 ? 1 : -1;
  if (world::dist2(B->x, B->y, e.x, e.y) < 280 * 280 && B->hp < B->maxHp) { A.heals = true; B->hp = least(B->maxHp, B->hp + B->maxHp * 0.02 * dt); if ((A.helped += dt) > 2) seen(e, "heal"); }
}
void drawPhysicist(Enemy& e, Canvas& c, double x, double y, const char* item) { c.save(); c.translate(x, y + std::sin(e.t * 9) * 1.2); c.scale(e.face, 1); drawPerson(c, e, item); c.restore(); }
}

void enemies::drawPerson(Canvas& c, Enemy& e, const char* item) {
  const Outfit* L = OUTFITS; for (auto& o : OUTFITS) if (e.kind->id == o.job) L = &o;
  u32 h = 2166136261u; for (char d : std::to_string(e.id)) h = (h ^ u8(d)) * 16777619u; Rgb skin = skins[h % skins.size()], hair = hairs[(h >> 4) % hairs.size()]; int style = L->hair == Own ? int((h >> 9) % 5) : L->hair; auto path = [&](std::initializer_list<Vec> p, bool closed = true) { c.beginPath(); c.poly(p, closed); };
  auto heads = [&](std::initializer_list<std::array<double, 3>> dots) { for (auto& d : dots) c.dot(d[0], d[1], d[2]); }; auto dome = [&](double y, double r) { c.beginPath(); c.arc(0, y, r, PI, TAU); c.fill(); };
  c.fillStyle = hex(L->coat); path({{-8, -2}, {8, -2}, {11, 15}, {-11, 15}}); c.fill(); c.strokeStyle = hex(L->trim); c.lineWidth = 1; c.seg(0, -2, 0, 15); if (!L->hood) { path({{-3, -2}, {0, 4}, {3, -2}}, false); c.stroke(); }  // coat, seam, lapels
  if (L->tie) { c.fillStyle = hex(L->tie); path({{0, 0}, {-3.5, -2.5}, {-3.5, 2.5}}); c.fill(); path({{0, 0}, {3.5, -2.5}, {3.5, 2.5}}); c.fill(); }
  double sw = std::sin(e.t * 9) * 3; c.strokeStyle = hex(L->legs); c.lineWidth = 2.6; c.seg(-4, 15, -4 + sw, 21); c.seg(4, 15, 4 - sw, 21); if (L->hood) { c.fillStyle = hex(L->coat); c.beginPath(); c.arc(0, -10, 10, PI * 0.9, PI * 2.1); c.fill(); } spot(c, 0, -10, 7.5, skin);
  c.fillStyle = hair;
  switch (style) {
    case Curly: heads({{-3, -17, 4}, {2, -18, 4.5}, {6, -15, 3.5}, {-6.5, -14, 3}}); break;
    case Spiky: c.beginPath(); c.moveTo(-7, -13); for (int k = 0; k < 5; k++) { c.lineTo(-6 + k * 3.2, -21 - (k % 2) * 3); c.lineTo(-4.4 + k * 3.2, -15); } c.lineTo(7, -13); c.closePath(); c.fill(); break;
    case Bun: dome(-15, 7); c.dot(-1, -21, 3.6); break;
    case Straight: dome(-13, 8); c.fillRect(-8, -13, 3.5, 11); break;
    case Bald: heads({{-6.5, -11, 2.6}, {-5.5, -7, 2.2}}); spot(c, -1, -15, 2, ink(WHITE, 0.35)); break;
    case Messy: if (hair == hex(0xece7ff)) c.fillStyle = hex(0x2a2238); path({{-8, -12}, {-9, -19}, {-4, -16}, {-2, -22}, {1, -16}, {5, -21}, {6, -15}, {9, -16}, {7, -11}}); c.fill(); break;
    case Ponytail: c.dot(-8, -11, 3.5); c.fillStyle = hex(L->cap); dome(-13, 8); c.fillRect(-8, -14, 16, 2.5); break;
    case Beanie: c.fillStyle = hex(L->cap); dome(-13, 8.2); c.fillRect(-8.5, -14, 17, 3); spot(c, 0, -22, 2.4, WHITE); break;
  }
  if (L->beard) { c.fillStyle = hex(0xcfc8e0); c.beginPath(); c.arc(1.5, -5.5, 6, 0.1, PI - 0.1); c.fill(); }
  Rgb dark = hex(0x1e1838); c.strokeStyle = dark; c.lineWidth = 1.6;
  if (L->glasses == Goggles) for (double x : {1.5, 7.0}) { spot(c, x, -10, 2.8, ink(Rgb{76, 242, 255}, 0.75)); c.ring(x, -10, 2.8); }
  else if (L->glasses == RoundOnes) { spot(c, 1.5, -10, 2.6, ink(WHITE, 0.25)); c.ring(1.5, -10, 2.6); spot(c, 6.8, -10, 2.4, ink(WHITE, 0.25)); c.ring(6.8, -10, 2.4); }
  else if (L->glasses == Square) { c.strokeRect(-1.2, -12.2, 4.6, 4); c.strokeRect(4.6, -12.2, 4.6, 4); } else { c.fillStyle = dark; c.fillRect(1, -11, 2, 2.2); c.fillRect(6, -11, 2, 2.2); }
  if (L->bags) for (double x : {1.2, 6.8}) arc(c, x, -6.8, 2, 0.2, PI - 0.2, ink(Rgb{120, 90, 160}, 0.8), 1);
  if (!std::strcmp(item, "camera")) { c.fillStyle = hex(0x2b2448); c.fillRect(8, -6, 10, 7); spot(c, 14, -2.5, 2.2, WHITE); } else if (!std::strcmp(item, "clipboard")) { c.fillStyle = hex(0xc9a36b); c.fillRect(6, 2, 7, 9); c.fillStyle = WHITE; c.fillRect(7, 4, 5, 6); }
}

void kinds::people() {
  Json file = files::json("enemies.json"); const Json& F = file; skins.clear(); hairs.clear(); for (auto& s : F["skinTones"]) skins.push_back(parseHex(s.text())); for (auto& s : F["hair"]) hairs.push_back(parseHex(s.text())); for (auto l : {"hello", "click", "bye", "assistHello", "assistBye", "friend"}) { lines[l].clear(); for (auto& s : F[l]) lines[l].push_back(s.text()); }

  auto& ph = edit("physicist"); ph.init = [](Enemy& e, const Extra&) { auto& P = e.own<Person>(); P.R = 215; P.shoot = rnd(1.5, 3); game.say(e, oneOf("hello"), 2.2); if (game.mode == Mode::Arcade) game.once("phys", "Physicists measure anything near them. Keep your cats away, or lose the superposition."); }; ph.update = physicist;
  ph.draw = [](Enemy& e, Canvas& c, double x, double y) { auto& P = e.own<Person>(); drawPhysicist(e, c, x, y, P.charging ? "camera" : "clipboard"); if (P.charging) { double k = 1 - e.st / e.st0; warn::ring(c, x, y, P.R * (0.6 + 0.4 * k), PAL[Hue::white], 0.25 + 0.5 * k); } };
  ph.onDeath = [](Enemy& e) { game.say(e, oneOf("bye"), 1.6, true); };

  auto& pr = edit("professor"); pr.init = [](Enemy& e, const Extra&) { auto& P = e.own<Person>(); P = {false, 0, 4, 2.5, 380}; e.st = 2; eliteSays(e, {"Office hours are over.", "You will be my next paper.", "I have tenure. You have nine lives."}); }; pr.update = professor;
  pr.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& P = e.own<Person>(); at(c, x, y, 0, 2.1, [&] { drawPhysicist(e, c, 0, 0, ""); c.fillStyle = hex(0x1e1838); c.fillRect(-10 * e.face - 2, -27, 16, 4); c.fillRect(-3, -31, 6, 4); line(c, 5, -27, 9, -18, hex(0xffcf4a), 1); }); // with a mortarboard
    double k = 1 - e.st / e.st0; if (P.charging) warn::ring(c, x, y, P.R * (0.5 + 0.5 * k), PAL[Hue::white], 0.3 + 0.55 * k, {10, 8}, 2.5); else warn::ring(c, x, y, P.R, PAL[Hue::white], 0.08, {4, 14});
  };

  // Overworked and very productive. When it falls it splits into two junior copies, the way your cats do
  auto& pd = edit("postdoc"); pd.init = [](Enemy& e, const Extra& o) { e.fire = 1.6; e.st = 5; if (o.gen) { e.elite = false; e.r = 16; e.hp = e.maxHp = most(6, std::ceil(e.maxHp * 0.2)); e.score = 400; } else eliteSays(e, {"I will be done by Friday.", "Just one more experiment.", "My contract ends next month."}); };
  pd.tick = [](Enemy& e, double dt) {
    turnTo(e); if (due(e, e.fire, dt, 1.5, 2.1)) { aim(e, 230, {.hue = Hue::chalk, .shape = Gear}, e.gen ? 2 : 4, e.gen ? 0.3 : 0.55); sfx("eshot"); }
    if (!e.gen && due(e, e.st, dt, 5.5, 6.5)) { volley::ring(e.x, e.y, gaps(16), 140, {.hue = Hue::ice, .r = 8, .shape = Gear}, rnd(TAU)); static const char* const NEWS[] = {"Published!", "Preprint out.", "Submitted."}; game.say(e, looks().pick(NEWS), 1.2); seen(e, "publish"); }
  };
  pd.onDeath = [](Enemy& e) { if (e.gen) return; for (int s : {-1, 1}) { Extra o; o.gen = 1; if (Enemy* k = game.add("postdoc", e.x + s * 34, e.y, o)) { k->vx = s * 240; k->vy = rnd(-80, 80); } } words(e.x, e.y - 40, "two junior copies", Hue::chalk, 14, 1.4); seen(e, "split"); };
  pd.draw = [](Enemy& e, Canvas& c, double x, double y) { at(c, x, y, 0, e.gen ? 1.15 : 1.75, [&] { drawPhysicist(e, c, 0, 0, ""); c.fillStyle = hex(0x3a3166); c.fillRect(-14 * e.face - 4, 2, 9, 6); c.fillStyle = ink(Rgb{76, 242, 255}, 0.8); c.fillRect(-14 * e.face - 3, 3, 7, 4); c.fillStyle = hex(0xc98b4a); c.fillRect(10 * e.face - 2, -2, 4, 5); }); }; // a laptop and a coffee

  auto& fr = edit("friend"); fr.init = [](Enemy& e, const Extra&) { game.say(e, oneOf("friend"), 2.2); }; // Wigner's friend: a physicist in a small box, tied to the last boss
  fr.draw = [](Enemy& e, Canvas& c, double x, double y) {
    Rgb g = PAL[Hue::green]; if (Enemy* B = e.summoner.get(); B && !B->dead) warn::line(c, x, y, x + world::dx(B->x - e.x), y + world::dy(B->y - e.y), g, 0.35, 2, {6, 8});
    c.strokeStyle = ink(g, 0.8); c.lineWidth = 2; c.strokeRect(x - 20, y - 26, 40, 46); pen::at(c, x, y + 2, 0, 0.8, [&] { drawPhysicist(e, c, 0, 0, "clipboard"); });
  };
  fr.onDeath = [](Enemy& e) { if (Enemy* B = e.summoner.get(); B && !B->dead) { words(B->x, B->y - 100, "the friend is gone", Hue::green, 18, 1.4); sfx("window"); learned("boss:apparatus", "friendgone"); } };
  auto& as = edit("assistant"); as.init = [](Enemy& e, const Extra&) { // goes to the nearest elite that has nobody yet
    e.harmless = true; double best = 1e18; Enemy* B = nullptr; for (Enemy* o : game.enemies.list()) { if (!o->elite || o->dead || (o->other && !o->other->dead)) continue; double d = world::dist2(o->x, o->y, e.x, e.y); if (d < best) { best = d; B = o; } }
    if (B) { e.other = B; B->other = &e; game.say(e, oneOf("assistHello"), 2); } };
  as.update = assistant;
  as.draw = [](Enemy& e, Canvas& c, double x, double y) {
    auto& A = e.own<Assistant>(); Enemy* B = e.other.get(); Rgb green = PAL[Hue::green];
    if (A.heals && B && !B->dead) { double bx = x + world::dx(B->x - e.x), by = y + world::dy(B->y - e.y); glowing(c, [&] { c.setLineDash({6, 6}); c.dash.shift = -game.t * 40; line(c, x, y, bx, by, ink(green, 0.55), 3); c.setLineDash({}); c.dash.shift = 0; c.fillStyle = ink(green, 0.9); for (int k = 0; k < 3; k++) { double f = fract(game.t * 0.8 + k / 3.0), px = x + (bx - x) * f, py = y + (by - y) * f; c.fillRect(px - 4, py - 1, 8, 2); c.fillRect(px - 1, py - 4, 2, 8); } }); }
    at(c, x, y + 2, 0, 0.78, [&] { drawPhysicist(e, c, 0, 0, ""); }); c.fillStyle = green; c.fillRect(x - 6, y - 1, 12, 3); c.fillRect(x - 1.5, y - 5.5, 3, 12);
  };
  as.onDeath = [](Enemy& e) { auto& A = e.own<Assistant>(); if (A.runs && A.flee > 0) { game.addScore(500, e.x, e.y - 20, "caught"); seen(e, "caught"); } if (Enemy* B = e.other.get()) B->other.clear(); };
}
