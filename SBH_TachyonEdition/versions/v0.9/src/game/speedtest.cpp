#include "game/speedtest.h"
#include "core/files.h"
#include "core/log.h"
#include "game/attract.h"
#include "game/game.h"
#include "game/pace.h"
#include "screens/screens.h"
#include "space/bullets.h"

namespace speedtest {
struct Scene { const char* name; Mode mode; int wave; const char* variant; int bullets; }; // bullets: keep at least this many flying
static const Scene SCENES[] = {
  {"Title page", Mode::Attract, 1, "campaign", 0}, {"Chapter I", Mode::Arcade, 3, "campaign", 0}, {"Chapter V", Mode::Arcade, 48, "campaign", 0}, {"Chapter X", Mode::Arcade, 98, "campaign", 0},
  {"Boss of chapter I", Mode::Arcade, 10, "campaign", 0}, {"Boss of chapter X", Mode::Arcade, 100, "campaign", 0}, {"Endless, wave 120", Mode::Arcade, 120, "endless", 0}, {"800 bullets", Mode::Arcade, 48, "campaign", 800}, {"4000 bullets", Mode::Arcade, 48, "campaign", 3900}};
bool on = false; static int pictures = 900, scene = -1, done = 0, most = 0; static double many = 0; static string table;
constexpr int AHEAD = 1500, WARM = 30; // the first 25 seconds are played without drawing, until it is busy; then a few pictures for things that are drawn for the first time

static void answer() { // nobody is there to choose: cards go away, and on a page with a choice the first one is taken
  if (announce::reading()) announce::dismiss();
  if (game.state != State::Choice) return;
  for (auto* b : page::root.all("button")) { page::Node* on = b->closest(".screen"); if (!on || on->hidden() || b->hidden() || b->attr("disabled") || !b->click) continue; auto go = b->click; go(); return; }
}
static void next() {
  if (scene >= 0) {
    auto s = pace::sum(std::min(pictures, 1190)); double own = 0; for (int p = 0; p < pace::Driver; p++) own += s.part[p];
    string line = str("%-20s %6.0f a second   middle %6.2f ms   slowest 1%% %6.2f ms   rules %5.2f   menus %5.2f   arena %5.2f   HUD %5.2f   ours %5.2f (at most %5.2f)   driver %5.2f ms   %4.0f calls %4.0fk points   bullets %4.0f, at most %d\n", SCENES[scene].name, s.usual > 0 ? 1000 / s.usual : 0, s.usual, s.slow, s.part[pace::World], s.part[pace::Menus], s.part[pace::Arena], s.part[pace::Over], own, s.own, s.part[pace::Driver], s.calls, s.vertices / 1000, many / pictures, most);
    table += line; logLine("%s", line.substr(0, line.size() - 1).c_str());
  }
  if (++scene >= int(std::size(SCENES))) { on = false; game.cheats = game.unhurt = false; return; }
  auto& s = SCENES[scene]; done = most = 0; many = 0; if (s.mode == Mode::Attract) screens::home(); else screens::play({s.mode, s.wave, {.difficulty = "graduate", .variant = variantOf(s.variant)}}); game.cheats = game.unhurt = true;
  for (int i = 0; i < AHEAD; i++) { answer(); game.frame(1 / 60.0, attract::pilot(1 / 60.0), true); }
}
void start(int n) { on = true; pictures = std::clamp(n, 30, 1190); files::readOnly = true; next(); }
bool tick() {
  if (!on) return false;
  answer(); auto& s = SCENES[scene]; if (s.bullets) while (bullets.n < s.bullets) { double a = rnd() * TAU, x = rnd() * W, y = rnd() * H; volley::fire(x, y, std::cos(a) * 60, std::sin(a) * 60, {.hue = Hue::ice, .life = 6}); }
  if (++done > WARM) { many += bullets.n; most = std::max(most, int(bullets.n)); } if (done >= WARM + pictures) next();
  return on;
}
void finish() { files::readOnly = false; string all = pace::report() + "\n" + table; files::write(files::saveFolder() + "/speed.txt", all); }
}
