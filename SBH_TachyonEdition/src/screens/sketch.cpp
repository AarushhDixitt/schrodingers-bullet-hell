// The small moving pictures of the lab notes and the field guide. An enemy or a boss in its picture is a real one, drawn by
// the same code as in the game; it only never enters the arena. Every picture keeps its own, by the name of the subject.
#include "game/boss.h"
#include "look/cats.h"
#include "look/pen.h"
#include "screens/screens.h"
#include "space/particles.h"

void drawPickup(Canvas& c, Pickup::What what, double x, double y, double t);
namespace screens::sketch {
struct Model { string kind, key; Enemy me[3]; double t = 0, seen = -1; bool made = false; };
static Model& model(const string& id) { static std::unordered_map<string, std::unique_ptr<Model>> all; auto& m = all[id]; if (!m) { m = std::make_unique<Model>(); size_t c = id.find(':'); m->kind = id.substr(0, c); m->key = id.substr(c + 1); m->t = looks()() * 9; } return *m; }

static void enemy(Canvas& c, Model& m, double w, double dt) {
  auto* k = enemies::kind(m.key); if (!k || !k->draw) return; bool quark = m.key == "quark", pair = m.key == "virtual"; int n = quark ? 3 : pair ? 2 : 1;
  if (!m.made) { m.made = true; static const int RGB[] = {Hue::red, Hue::green, Hue::blue}; for (int i = 0; i < n; i++) { Enemy& e = m.me[i]; e.id = i + 1; e.kind = k; e.r = k->r; e.mass = k->mass; e.col = quark ? RGB[i] : pair ? (i ? Hue::violet : Hue::white) : k->col; e.vx = 1; e.vy = 0.2; e.ph = looks()() * TAU; } }
  for (int i = 0; i < n; i++) { Enemy& e = m.me[i]; e.t += dt; if (k->pose) k->pose(e, dt); }
  if (quark) { // three of them, held together by gluons
    c.scale(w / 120); for (int i = 0; i < 3; i++) { double a = m.t * 1.3 + i * TAU / 3; m.me[i].x = std::cos(a) * 30; m.me[i].y = std::sin(a) * 30; }
    pen::glowing(c, [&] { c.lineWidth = 2; c.strokeStyle = ink(PAL[Hue::yellow], 0.6); for (int i = 0; i < 3; i++) { Enemy &a = m.me[i], &b = m.me[(i + 1) % 3]; enemies::gluon(c, a.x, a.y, b.x - a.x, b.y - a.y, m.t); } }); for (auto& e : m.me) k->draw(e, c, e.x, e.y); return;
  }
  if (pair) { double gap = 10 + std::fabs(std::sin(m.t * 1.4)) * 14; c.scale(w / 70); for (int i = 0; i < 2; i++) { m.me[i].x = i ? gap : -gap; m.me[i].y = 0; k->draw(m.me[i], c, m.me[i].x, 0); } c.strokeStyle = ink(WHITE, 0.4); c.lineWidth = 1; c.setLineDash({3, 3}); c.seg(-gap + 9, 0, gap - 9, 0); c.setLineDash({}); return; }
  Enemy& e = m.me[0]; pen::glowing(c, [&] { pen::fainter(c, 0.35, [&] { c.drawImage(sprites::soft(e.col, 64), -w * 0.45, -w * 0.45, w * 0.9, w * 0.9); }); }); c.scale(w * 0.3 / most(k->iconR > 0 ? k->iconR : e.r, 11)); k->draw(e, c, 0, m.key == "physicist" ? 3 : 0);
}
static void boss(Canvas& c, Model& m, double w) { Enemy& e = m.me[0]; if (!m.made) { m.made = true; e.boss = bosses::make(m.key, e); } if (!e.boss) return; c.scale(w / 250); e.t = m.t; e.boss->icon(c, m.t); }
static void hole(Canvas& c, const Model& m, double w) {
  c.scale(w / 120); double t = m.t; auto one = [&](double x, double y, double R, bool hot) {
    pen::glowing(c, [&] { pen::fainter(c, 0.55, [&] { c.drawImage(sprites::soft(hot ? Hue::ice : Hue::orange, 64), x - R * 3.2, y - R * 3.2, R * 6.4, R * 6.4); }); pen::oval(c, x, y, R * 2.6, R * 0.75, 0, hot ? ink(Rgb{150, 220, 255}, 0.75) : ink(Rgb{255, 160, 70}, 0.8), R * 0.35); });
    pen::spot(c, x, y, R * 1.1, BLACK); pen::circle(c, x, y, R * 1.18, ink(Rgb{255, 236, 200}, 0.95), 1.4); };
  if (m.key == "merger") { double a = t * 2.2, d = 18 + 6 * std::sin(t * 0.7); one(std::cos(a) * d, std::sin(a) * d * 0.6, 9, false); one(-std::cos(a) * d, -std::sin(a) * d * 0.6, 7, false); for (int k = 0; k < 3; k++) pen::circle(c, 0, 0, std::fmod(t * 40 + k * 18, 54) + 6, ink(Rgb{140, 212, 255}, 0.35), 1.5); return; }
  double R = m.key == "primordial" ? 7 : m.key == "intermediate" ? 15 : m.key == "supermassive" ? 19 : 11; one(0, 0, R, m.key == "primordial"); if (R > 11) pen::glowing(c, [&] { double a = t * 0.4; for (double s : {0.0, PI}) pen::line(c, std::cos(a + s) * R, std::sin(a + s) * R, std::cos(a + s) * 58, std::sin(a + s) * 58, ink(Rgb{170, 210, 255}, 0.5), 2); }); // the heavy ones fire jets
}
static void pickup(Canvas& c, const Model& m, double w) {
  static constexpr const char* KEYS[] = {"cool", "H", "T", "F", "E", "S", "C"}; int what = 0; while (what < 6 && m.key != KEYS[what]) what++; c.scale(w / 46); pen::glowing(c, [&] { pen::fainter(c, 0.3, [&] { c.drawImage(sprites::soft(what ? Hue::gold : Hue::ice, 64), -22, -22, 44, 44); }); }); drawPickup(c, Pickup::What(what), 0, 0, m.t);
}
std::function<void(Canvas&, double, double)> of(const string& id) {
  Model* m = &model(id); return [m](Canvas& c, double w, double h) {
    double dt = m->seen < 0 || cats::calm ? 0 : clamp(page::now - m->seen, 0, 0.05); m->seen = page::now; m->t += dt; double was = sprites::zoom; sprites::zoom = c.m.scale(); c.save(); c.beginPath(); c.rect(0, 0, w, h); c.clip(); c.translate(w / 2, h / 2);
    if (m->kind == "enemy") enemy(c, *m, w, dt); else if (m->kind == "boss") boss(c, *m, w); else if (m->kind == "hole") hole(c, *m, w); else if (m->kind == "pickup") pickup(c, *m, w); c.restore(); sprites::zoom = was; };
}
}
