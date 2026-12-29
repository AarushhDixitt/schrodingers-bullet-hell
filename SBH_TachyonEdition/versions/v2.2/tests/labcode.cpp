// Lab codes: does every setup come back as it was, does a mistake get noticed, and does the laboratory do what the code says?
//   test-labcode [folder for pictures]      prints codes that tools/compare/labcodes.js can check with the other edition's way
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/rng.h"
#include "draw/atlas.h"
#include "game/attract.h"
#include "game/boss.h"
#include "game/hud/hud.h"
#include "game/laws.h"
#include "game/weather.h"
#include "game/waves.h"
#include "look/art.h"
#include "look/cats.h"
#include "look/theme.h"
#include "meta/cabinet.h"
#include "meta/lineage.h"
#include "meta/mods.h"
#include "meta/notes.h"
#include "game/laws.h"
#include "meta/labcode.h"
#include "space/holes.h"
#include "meta/progress.h"
#include "meta/runsave.h"
#include "meta/save.h"
#include "meta/settings.h"
#include "platform/app.h"
#include "platform/input.h"
#include "screens/screens.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include <SDL3/SDL_main.h>
#include <cstdio>
#include <map>

static int wrong = 0; static string folder; static GpuCanvas canvas; static Post post;
static void check(const char* what, bool ok, const string& got = "") { if (!ok) wrong++; std::printf("%s  %s%s\n", ok ? "ok   " : "WRONG", what, got.empty() ? "" : (" (" + got + ")").c_str()); std::fflush(stdout); }
static void picture(const string& name) {
  if (folder.empty()) return; for (int k = 0; k < 30; k++) { screens::tick(1 / 60.0); game.frame(1 / 60.0, {}, false); } int w = int(screen.w), h = int(screen.h); gl::Target t; gl::resize(t, w, h, true); game.render(canvas, post, &t); gl::into(&t); screens::draw(canvas); canvas.flush();
  Image img(w, h); gl::into(&t); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; files::readOnly = false; savePng(img, folder + "/" + name + ".png"); files::readOnly = true;
}
static string line(const labcode::Setup& s) { string t; for (auto& [id, n] : s.things) t += id + "*" + std::to_string(n) + ","; return join(s.laws, ",") + "|" + s.boss + "|" + std::to_string(s.cats) + "|" + join(s.cheats, ",") + "|" + t; }

int main(int count, char** words) {
  if (count > 1) folder = words[1];
  files::init(); files::readOnly = true; logStart(); jobs::start(); settings_file::load(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  app::Options o; o.w = 1280; o.h = 720; o.hidden = true; o.vsync = false; if (!app::start(o)) return 1; atlas::start(); canvas.start(); post.start(); theme::load(); input::load(); hud::load(); game.init(); cabinet::load(); papers::load(); save::load(); cabinet::apply(); notes::start(); records::start(); runsave::start(); sound::start(); screen.set(1280, 720, 1); cam.fit(); screens::start(); game.newRun(Mode::Attract); screens::home();
  const Json L = files::json("text/lab.json"); check("the list knows every law and boss", L["laws"].size() == laws::ids().size() && L["bosses"].size() == bosses::ids().size(), str("%d and %d", int(laws::ids().size()), int(bosses::ids().size()))); for (auto& id : bosses::ids()) { labcode::Setup a, b; a.boss = id; labcode::read(labcode::write(a), b); if (b.boss != id) check(id.c_str(), false); }
  int same = 0, caught = 0, tries = 0; for (int k = 0; k < 400; k++) {
    labcode::Setup a, b; for (auto& l : L["laws"]) if (chance(0.15)) a.laws.push_back(l.text()); if (chance(0.7)) a.boss = L["bosses"][size_t(rndi(0, int(L["bosses"].size()) - 1))].text(); a.cats = chance(0.5) ? rndi(5, 8) : 0; for (auto& c : L["cheats"]) if (chance(0.3)) a.cheats.push_back(c.text()); for (auto& t : L["things"]) if (chance(0.12)) a.things.push_back({t.text(), rndi(1, 16)});
    string c = labcode::write(a); if (k < 40) std::printf("CODE %s %s\n", c.c_str(), line(a).c_str()); string sent = "try this: " + lower(c) + " :)"; same += labcode::read(sent, b) && line(a) == line(b);
    for (int j = 0; j < 20; j++) { string d = c; size_t i = size_t(rndi(5, int(d.size()) - 1)); if (d[i] == '-') continue; char n = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"[rndi(0, 31)]; if (n == d[i]) continue; d[i] = n; tries++; caught += !labcode::read(d, b); }
  } check("every setup comes back, out of the middle of a message too", same == 400, std::to_string(same)); check("one wrong letter is always noticed", caught == tries, str("%d of %d", caught, tries)); labcode::Setup none; check("nonsense is refused", !labcode::read("", none) && !labcode::read("QCAT5-1234", none) && !labcode::read("LAB1-", none) && !labcode::read("LAB1-00000-00000-000", none));

  using namespace screens; play({Mode::Lab, 1, {}}); game.state = State::Playing; auto press = [](const char* box, const char* name) { for (auto& k : page::id(box)->kids) if (!k->isText() && k->words() == name) { k->click(); return; } check(name, false, "no such button"); }; auto walk = [](double s) { for (double t = 0; t < s; t += 1 / 60.0) { player.safeT = 1; game.frame(1 / 60.0, {}, false); } };
  press("lab-anoms", "Quantum Zeno Effect"); press("lab-spawn", "Protons ×3"); press("lab-spawn", "Protons ×3"); press("lab-holes", "Equal pair (merge)"); press("lab-boss", bosses::nameOf("maxwell").c_str()); press("lab-cheats", "64 cats"); press("lab-cheats", "Untouchable"); press("lab-cheats", "Bullet time"); string c = laboratory::code(); std::printf("%s\n", c.c_str()); walk(1);
  page::id("lab-clear")->click(); check("after clearing, nothing called is left in the code", laboratory::code() != c && laboratory::code().size() < c.size(), laboratory::code()); game.newRun(Mode::Lab); laboratory::open(true); game.state = State::Playing; check("a fresh laboratory is empty", laboratory::code() == labcode::write({}) || !laws::active.empty() || game.unhurt, laboratory::code());
  check("the code loads", laboratory::load(c)); int protons = 0; for (auto& q : game.spawns) protons += q.what == "proton"; walk(1.2); check("and everything is there", laws::active.size() == 1 && game.boss && game.boss->boss->id == "maxwell" && holes::list.size() >= 1 && player.n() == 64 && game.unhurt && game.speedup < 1 && protons == 6, str("%d laws, %d holes, %d cats, %d protons", int(laws::active.size()), int(holes::list.size()), player.n(), protons)); check("its own code is the same again", laboratory::code() == c, laboratory::code()); picture("lab");
  check("loading twice doesn't double anything", laboratory::load(c) && laboratory::code() == c); check("an empty one empties it", laboratory::load(labcode::write({})) && laws::active.empty() && !game.unhurt && game.speedup == 1 && !game.boss && player.maxSplits() < 6);
  page::id("lab-clear")->click(); press("lab-events", weather::nameOf("gflip").c_str()); walk(0.2); labcode::Setup flip; labcode::read(laboratory::code(), flip); check("a gravity flip brings its own law, so the code leaves that out", laws::on(LawId::gravity) && flip.laws.empty() && flip.things.size() == 1, laboratory::code()); c = laboratory::code(); laboratory::load(c); walk(0.2); page::id("lab-clear")->click(); check("and nothing of it stays after clearing", !laws::on(LawId::gravity));
  std::printf("%s\n", wrong ? str("%d WRONG", wrong).c_str() : "all as it should be"); sound::stop(); jobs::stop(); app::stop(); return wrong ? 1 : 0;
}
