// What the laws are written with. A law is a small class; `laws::put` files it under its name. Its words come from laws.json.
#pragma once
#include "game/game.h"
#include "game/laws.h"
#include "look/pen.h"
#include "look/theme.h"
#include "meta/settings.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/holes.h"
#include "space/particles.h"

namespace laws {
void put(LawId id, std::unique_ptr<Law> law);
void quantum(); void spacetime(); void matter();          // the three files with laws in them
}
inline bool lab() { return game.mode == Mode::Lab; }
inline double catSpeed() { return len(player.vx, player.vy); }
inline void hudLine(Canvas& c, const string& s, double x, double y, Rgb col = hex(0xece7ff), bool formula = false) { pen::word(c, s, x, y, formula ? Font{Type::TextItalic, 18} : Font{Type::HudBold, 14}, col); }
