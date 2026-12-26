// The autopilot plays every wave of the campaign a few times and writes down how it went. tools/compare/balance.mjs lets
// the web version's autopilot do the same: if a wave is much easier or harder here, something in it isn't right yet.
//   test-balance 4 1 40 [nobel endless]      times, first and last wave, difficulty and mode
#include "core/files.h"
#include "game/attract.h"
#include "game/game.h"
#include "game/waves.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/cabinet.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "space/bullets.h"
#include <cstdio>

int main(int count, char** words) {
  int times = count > 1 ? atoi(words[1]) : 2, from = count > 2 ? atoi(words[2]) : 1, to = count > 3 ? atoi(words[3]) : 40; string level = count > 4 ? words[4] : "graduate", mode = count > 5 ? words[5] : "campaign";
  files::init(); files::readOnly = true; settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); theme::load(); game.init(); cabinet::load(); save::load(); screen.set(1280, 720, 1); cam.fit();
  bool clear = false; events::on<WaveCleared>([&](const WaveCleared&) { clear = true; });
  for (int n = from; n <= to; n++) for (int k = 0; k < times; k++) {
    game.newRun(Mode::Arcade, n, {.difficulty = level, .variant = variantOf(mode)}); if (game.state != State::Playing) { game.state = State::Playing; director.start(n); } clear = false; double t = 0, seen = 0; int most = 0, frames = 0;
    while (!clear && t < 420) { game.lives = 9; if (announce::reading()) announce::dismiss(); game.frame(1 / 60.0, attract::pilot(1 / 60.0), true); if (game.state != State::Playing) break; t += 1 / 60.0; frames++; seen += bullets.n; most = std::max(most, int(bullets.n)); }
    auto& S = game.stats; std::printf("wave %d %.1f %d %d %d %d %.1f %d %d %.0f\n", n, S.time, S.measurements, S.deaths, S.kills, S.splits, seen / std::max(1, frames), most, int(clear), game.score); std::fflush(stdout);
  }
  return 0;
}
