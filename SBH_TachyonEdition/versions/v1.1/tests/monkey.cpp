// Presses everything at random, for hours of game time in a few minutes, to find what breaks. Best built with the compiler's
// memory checks on.   test-monkey 1 20000 [430 932] [lab]   seed, pictures, size of the window (as a phone), where to begin
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/rng.h"
#include "draw/atlas.h"
#include "game/attract.h"
#include "game/hud/hud.h"
#include "game/waves.h"
#include "look/art.h"
#include "look/cats.h"
#include "meta/cabinet.h"
#include "meta/notes.h"
#include "meta/progress.h"
#include "meta/runsave.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "screens/screens.h"
#include "sound/sound.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <random>

static void controls(page::Node& n, vector<page::Node*>& out) {
  for (auto& k : n.kids) if (!k->isText() && k->style && k->show != page::Show::None) { if ((k->click || k->input || k->drag || k->tag == "button" || k->tag == "summary") && !k->attr("disabled") && k->id != "b-close" && !k->attr("data-url") && k->w > 1) out.push_back(k.get()); controls(*k, out); }
}
int main(int count, char** words) {
  unsigned seed = count > 1 ? unsigned(atoi(words[1])) : 1; int pictures = count > 2 ? atoi(words[2]) : 5000, w = count > 4 ? atoi(words[3]) : 1280, h = count > 4 ? atoi(words[4]) : 720; bool phone = count > 4; string place = count > 3 ? words[count - 1] : ""; std::mt19937 dice(seed); auto pick = [&](int n) { return int(dice() % unsigned(std::max(1, n))); };
  files::init(); logStart(); watchForCrashes(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); app::Options o; o.w = w; o.h = h; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1;
  atlas::start(); GpuCanvas canvas; canvas.start(); Post post; post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); medals::settle(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(w, h, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();
  if (place == "lab") screens::play({Mode::Lab, 1, {}}); if (place == "tutorial") screens::play({Mode::Tutorial, 1, {}}); input::touch = phone; std::map<int, int> modes; int presses = 0; string last;
  for (int f = 0; f < pictures && !screens::quit; f++) {
    double dt = 1 / 60.0; SDL_Event e; while (SDL_PollEvent(&e)) {} input::touch = phone; screen.set(w, h, 1); cam.fit(); modes[int(game.mode)]++;
    if (pick(12) == 0) { // a press on something that is there
      page::Node* top = nullptr; for (auto& k : page::root.kids) if (k->style && k->show != page::Show::None && k->has("screen")) top = k.get(); vector<page::Node*> all; controls(top ? *top : page::root, all);
      if (!all.empty() && (top || pick(3) == 0)) { page::Node& n = *all[size_t(pick(int(all.size())))]; last = n.tag + "#" + n.id + " " + n.words().substr(0, 30); presses++; std::fprintf(stderr, "%d %s\n", f, last.c_str()); if (n.get("type") == "range") { n.value = n.least + (n.most - n.least) * pick(100) / 99.0; if (n.input) n.input(); page::touch(); } else if (n.drag && !n.click) { for (int s = 0; s < 3; s++) n.drag(pick(300), pick(200), s); } else page::press(&n); }
    }
    if (pick(40) == 0) { static const SDL_Scancode KEYS[] = {SDL_SCANCODE_ESCAPE, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_RETURN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_DOWN, SDL_SCANCODE_TAB, SDL_SCANCODE_M, SDL_SCANCODE_P}; SDL_Event k{}; k.type = SDL_EVENT_KEY_DOWN; k.key.scancode = KEYS[pick(10)]; std::fprintf(stderr, "%d key %s\n", f, SDL_GetScancodeName(k.key.scancode)); if (!screens::event(k)) input::event(k); k.type = SDL_EVENT_KEY_UP; if (!screens::event(k)) input::event(k); }
    if (pick(6) == 0) input::press(Act(int(Act::Split) + pick(4)));
    input::poll(); if (input::take(Act::Pause) && !screens::open()) screens::pause(); bool demo = game.mode == Mode::Attract; Steering hands = attract::pilot(dt); hands.split = input::take(Act::Split); hands.fold = input::take(Act::Fold); hands.dash = input::take(Act::Dash); if (announce::reading()) announce::dismiss();
    if (game.playing() && pick(2000) == 0) game.lives = pick(3); game.frame(dt, hands, demo); screens::tick(dt); save::tick(dt); notes::tick(dt); if (f % 15 == 0) { game.render(canvas, post, nullptr); screens::photo::capture(canvas); screens::draw(canvas); canvas.flush(); }
  }
  std::fprintf(stderr, "done: %d pictures, %d presses; title %d, runs %d, lab %d, tutorial %d\n", pictures, presses, modes[0], modes[1], modes[2], modes[3]); screens::leave(); sound::stop(); jobs::stop(); app::stop(); return 0;
}
