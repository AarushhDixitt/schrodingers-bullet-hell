#include "game/pace.h"
#include "core/version.h"
#include "game/hud/hud.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/gl.h"
#include <array>

namespace pace {
constexpr int KEEP = 1200; static std::array<Row, KEEP> rows; static int head = 0, filled = 0; // the last 1200 pictures, in a ring
bool graph = false; static double since = 0;
static Row& now() { return rows[size_t(head)]; }

// ----- Auto: smaller when slow, bigger again when there is room -----
static double share = 1, mean = 1 / 60.0, patience = 8; static double slow = 0, fine = 0;
static void adapt(double dt) {
  if (settings.quality != "auto" || dt > 0.2) { share = 1; slow = fine = 0; return; }
  mean += (dt - mean) * 0.05; double due = most(1 / app::refresh, 1 / 120.0); // a screen may be faster than 120 pictures a second, but nobody has to keep up with that
  if (mean > due * 1.4) { fine = 0; if ((slow += dt) > 2.5 && share > 0.55) { share = most(0.55, share * 0.88); slow = 0; patience = least(120, patience * 1.6); } } // went up too early? then wait longer the next time
  else { slow = 0; if (mean < due * 1.1 && share < 1 && (fine += dt) > patience) { share = least(1, share * 1.12); fine = 0; } }
}
double sharpness() {
  double px = double(app::w) * app::h; auto upTo = [&](double most, double part) { return least(part, std::sqrt(most / px)); };
  return settings.quality == "medium" ? upTo(1.9e6, 0.8) : settings.quality == "low" ? upTo(0.95e6, 0.6) : settings.quality == "high" ? 1 : share;
}
double effects() { return settings.quality == "low" ? 0.5 : settings.quality == "medium" ? 0.75 : settings.quality == "high" ? 1 : clamp(0.35 + share * 0.65, 0.5, 1); }

// ----- measuring -----
void begin(double dt) { head = (head + 1) % KEEP; filled = std::min(filled + 1, KEEP); now() = {}; now().ms = dt * 1000; adapt(dt); since = app::seconds(); gl::spent = 0; }
void done(Part p) { double t = app::seconds(), card = gl::spent; now().part[p] += (t - since - card) * 1000; now().part[Driver] += card * 1000; since = t; gl::spent = 0; }
void drawn(int calls, int vertices) { now().calls = calls; now().vertices = vertices; }
Sum sum(int last) {
  Sum s; vector<double> ms; int n = std::min(last, filled - 1); // the picture that is being made now isn't finished
  for (int i = 1; i <= n; i++) { auto& r = rows[size_t((head - i + KEEP) % KEEP)]; ms.push_back(r.ms); for (int p = 0; p < Parts; p++) s.part[p] += r.part[p] / n; double own = 0; for (int p = 0; p < Driver; p++) own += r.part[p]; s.own = most(s.own, own); s.calls += double(r.calls) / n; s.vertices += double(r.vertices) / n; }
  if (ms.empty()) return s; std::sort(ms.begin(), ms.end()); s.n = n; s.usual = ms[ms.size() / 2]; s.slow = ms[ms.size() * 99 / 100]; s.worst = ms.back(); return s;
}
string report() {
  Sum s = sum(KEEP); auto own = [&](Part p) { return s.part[p]; }; auto card = [](GLenum what) { auto* t = reinterpret_cast<const char*>(gl::GetString(what)); return string(t ? t : "?"); };
  return "Schrödinger's Bullet Hell, " + string(VERSION_NAME) + "\n" + "Graphics: " + card(GL_RENDERER) + ", OpenGL " + card(GL_VERSION) + "\n"
    + str("Window: %d x %d at %.0f%%, screen %.0f Hz, arena drawn at %.0f%% (quality: %s), waiting for the screen: %s\n", app::w, app::h, app::scale * 100, app::refresh, sharpness() * 100, settings.quality.c_str(), settings.vsync ? "yes" : "no")
    + str("Last %d pictures: usually %.1f ms (%.0f a second), the slowest in a hundred %.1f ms, the slowest %.1f ms\n", s.n, s.usual, s.usual > 0 ? 1000 / s.usual : 0, s.slow, s.worst)
    + str("Of that, rules %.2f ms, menus %.2f ms, drawing the arena %.2f ms, drawing HUD and menus %.2f ms, handing it over %.2f ms; %.0f calls, %.0f points\n", own(World), own(Menus), own(Arena), own(Over), own(Driver), s.calls, s.vertices);
}

// ----- the graph -----
void draw(Canvas& c, double w, double h) {
  const Ink inks[] = {ink(hud::tint::cyan), ink(hud::tint::green), ink(hud::tint::gold), ink(hud::tint::pink), ink(hud::tint::soft)}; static const char* names[] = {"rules", "menus", "arena", "HUD", "card"};
  constexpr int SHOW = 200; double gw = 240, gh = 60, x = 12, y = h - gh - 88, due = 1000 / app::refresh, k = gh / (due * 2); (void)w; Sum s = sum(120);
  c.fillStyle = ink(Rgb{8, 7, 18}, 0.82); c.beginPath(); c.roundRect(x - 6, y - 22, gw + 12, gh + 88, 6); c.fill();
  c.fillStyle = ink(hud::tint::chalk, 0.16); c.fillRect(x, y + gh - due * k, gw, 1);
  for (int i = 1; i < std::min(SHOW, filled); i++) { // the newest on the right. Grey: the whole picture with waiting; coloured: what we did ourselves
    auto& r = rows[size_t((head - i + KEEP) % KEEP)]; double bw = gw / SHOW, bx = x + gw - i * bw, up = least(gh, r.ms * k); c.fillStyle = ink(r.ms > due * 1.5 ? hud::tint::red : hud::tint::chalk, 0.3); c.fillRect(bx, y + gh - up, bw, up);
    double at = 0; for (int p = 0; p < Parts; p++) { double len = least(gh - at, r.part[p] * k); if (len <= 0) continue; c.fillStyle = inks[p]; c.fillRect(bx, y + gh - at - len, bw, len); at += len; }
  }
  hud::text(c, str("%.0f a second, %.1f ms, slowest %.1f ms", s.usual > 0 ? 1000 / s.usual : 0, s.usual, s.worst), x, y - 8, hud::label(10), ink(hud::tint::chalk));
  for (int p = 0; p < Parts; p++) hud::text(c, str("%s %.2f", names[p], s.part[p]), x + (p % 2) * 122, y + gh + 14 + (p / 2) * 14, hud::label(10), inks[p]);
  hud::text(c, str("%.0f calls, %.0fk points, arena %.0f%%", s.calls, s.vertices / 1000, sharpness() * 100), x, y + gh + 56, hud::label(10), ink(hud::tint::soft));
}
}
