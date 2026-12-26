// Opens every page of the lab notes and changes the size of the window while it is open. Nothing may overlap, and a long name
// may not push the picture away.   test-notes
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/rng.h"
#include "core/text.h"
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

using namespace screens;
int main(int, char**) {
  int w = 1280, h = 720, views = 0, wrong = 0;
  files::init(); logStart(); watchForCrashes(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr); app::Options o; o.w = w; o.h = h; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1;
  atlas::start(); GpuCanvas canvas; canvas.start(); Post post; post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); medals::settle(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(w, h, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();
  Json& seen = save::d["obs"]; const Json all = files::json("text/notes.json"); for (auto& k : all["notes"].keys()) { Json& r = seen[k]; r["s"] = r["c"] = r["h"] = 1.7e12; r["at"] = "Experiment VII, wave 27"; for (auto& o : all["notes"][k]["obs"].keys()) r["o"][o] = 1.7e12; } // everything is known
  auto frame = [&] { SDL_Event e; while (SDL_PollEvent(&e)) {} screen.set(w, h, 1); cam.fit(); screens::tick(1 / 60.0); page::layoutNow(); }; boot::on = false;
    int sizes[][2] = {{1280, 720}, {430, 932}, {932, 430}, {320, 568}, {640, 900}, {700, 1000}, {901, 700}, {1000, 500}, {1920, 1080}, {375, 667}, {800, 600}}; lab_notes::open("scr-title"); vector<string> ids; for (auto& k : all["notes"].keys()) ids.push_back(k); auto sectionOf = [&](const string& id) { string kind = id.substr(0, id.find(':')); return kind == "law" ? "laws" : kind == "boss" ? "bosses" : kind == "event" ? "weather" : kind == "hole" ? "holes" : ""; };
    for (size_t q = 0; q < ids.size(); q++) { string sec = sectionOf(ids[q]); if (sec.empty()) { sec = "matter"; for (auto& k : enemies::elites()) if ("enemy:" + k == ids[q]) sec = "elites"; }
      size_t from = q % 11; w = sizes[from][0]; h = sizes[from][1]; frame(); lab_notes::open("scr-title", sec, ids[q]); for (size_t z = 0; z < 11; z++) { auto& S = sizes[(from + z) % 11]; w = S[0]; h = S[1]; frame(); frame();
        page::Node& pane = need("nb-pane"); auto at = [&](page::Node* n) { double y = 0, x = 0; for (page::Node* p = n; p && p != &pane; p = p->around) { y += p->y; x += p->x; } return Vec{x, y}; }; string bad; auto pages = pane.all(".spread > .npage"); page::Node *nav = pane.find(".pnav"), *t = pane.find(".ptitle"), *fig = pane.find("figure");
        if (pages.size() == 2 && w <= 900 && at(pages[0]).y + pages[0]->h > at(pages[1]).y + 1) bad += "pages overlap; "; for (auto* n : pages) if (n->insideH > n->h + 1 && !n->style->scrolls()) bad += str("page too short by %.0f; ", n->insideH - n->h); if (nav && !pages.empty() && at(pages.back()).y + pages.back()->h > at(nav).y + 1) bad += "runs over the buttons; ";
        if (t && fig) { double widest = 0; for (auto* o : t->all(".w")) widest = std::max(widest, o->w); if (at(t).x + widest > at(fig).x + 1) bad += str("title over the picture by %.0f; ", at(t).x + widest - at(fig).x); if (at(fig).x + fig->w > at(pages[0]).x + pages[0]->w) bad += "picture off the page; "; }
        views++; if (!bad.empty()) wrong++, std::fprintf(stderr, "BAD %s %dx%d %s\n", ids[q].c_str(), w, h, bad.c_str()); } }
  std::printf("%d views, %d wrong\n", views, wrong); screens::leave(); sound::stop(); jobs::stop(); app::stop(); return wrong > 0;
}
