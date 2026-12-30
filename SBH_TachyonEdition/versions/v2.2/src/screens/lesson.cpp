// The tutorial's box: what to do, why, and afterwards what happened, with a Next button. It is part of the page, so the words
// wrap, follow the text size and have real buttons. What it says comes from game/tutorial.cpp.
#include "game/hud/hud.h"
#include "game/tutorial.h"
#include "screens/screens.h"

namespace screens::lesson {
static string was; // what it says right now
void tick() {
  tutorial::Lesson l = open() ? tutorial::Lesson{} : tutorial::lesson(); Node& box = need("tut"); if (!l.on) { if (!was.empty()) { was.clear(); box.hide(); } tutorial::top = 0; return; }
  string key = input::touch ? "" : input::pad ? "Y" : "Enter", now = str("%d %d %d %d %.2f %.0f %.0f", l.at, l.ok, l.skip, input::touch, hud::sizeNow(), page::view.w, page::view.h) + "|" + l.say + "|" + l.why + "|" + l.cap + "|" + l.how + "|" + key; if (now == was) return; was = now;
  box.hide(false).cls("ok", l.ok).look("--hud", str("%.2f", hud::sizeNow())); need("tut-name").say(l.name); Node& dots = need("tut-dots"); dots.clear(); for (int i = 0; i < l.of; i++) dots.add(el("i", i < l.at || (i == l.at && l.ok) ? "ok" : i == l.at ? "on" : ""));
  need("tut-cap").hide(l.cap.empty()).say(l.cap); need("tut-how").hide(l.how.empty()).say(l.how); need("tut-say").say(l.say); need("tut-why").say(l.why);
  need("tut-b").hide(!l.ok && !l.skip); need("tut-again").hide(!l.ok); need("tut-nt").say(l.skip ? "Skip this one" : l.last ? "Finish" : "Next"); need("tut-nk").hide(key.empty()).say(key); page::layoutNow(); tutorial::top = page::corner(box).y;
}
bool event(const SDL_Event& e) { // Enter, or Y on a controller, is Next
  if (!tutorial::lesson().on || open()) return false; if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.gbutton.button == SDL_GAMEPAD_BUTTON_NORTH) tutorial::next(); // and it stays what else it is
  if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat || (e.key.scancode != SDL_SCANCODE_RETURN && e.key.scancode != SDL_SCANCODE_KP_ENTER)) return false; input::watch(e); tutorial::next(); return true;
}
void start() { need("tut").hide(); need("tut-next").on([] { tutorial::next(); }); need("tut-again").on([] { tutorial::again(); }); }
}
