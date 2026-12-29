// The tools every kind of enemy is made with. A kind needs only what makes it special: a function or two, hung onto its row
// of the table with `kinds::edit("electron").draw = ...`. Moving, shooting and everything else come from enemies.cpp.
#pragma once
#include "game/game.h"
#include "game/laws.h"
#include "look/pen.h"
#include "sound/sound.h"
#include "space/bullets.h"
#include "space/mass.h"
#include "space/particles.h"

namespace kinds {
EnemyKind& edit(const char* id);
void particles(); void people(); void heavy(); void entangled();       // each file fills in its kinds

// A timer of an enemy ran out while it can be seen. Starts it again, with the time shortened by the level.
inline bool due(Enemy& e, double& timer, double dt, double lo, double hi, double pad = 0) { if ((timer -= dt) > 0 || !game.inView(e.x, e.y, pad)) return false; timer = rnd(lo, hi) / game.fireRate; return true; }
inline void aim(Enemy& e, double speed, const Fire& f, int n = 1, double spread = 0) { volley::aimed(e.x, e.y, game.target.x, game.target.y, speed, f, n, spread); }
inline int gaps(double n) { return int(std::round(n / game.D.gap)); }   // rings have fewer bullets when the difficulty wants wider gaps
inline void words(double x, double y, const char* s, int hue, double size = 12, double life = 1.1) { fx::text(x, y, s, hue, {.size = size, .life = life, .serif = true}); }
inline void slowDown(Enemy& e, double rate, double dt) { double k = std::exp(-rate * dt); e.vx *= k; e.vy *= k; }
// counts e.life down; at the end it does its thing and is gone
template <class F> void decays(Enemy& e, double dt, F fn) { if ((e.life -= dt) <= 0) { fn(e); game.kill(e, "decay", true); } }
bool repairing(Enemy& e);                                              // a logical qubit that has just undone a hit
inline void seen(Enemy& e, const char* what) { learned("enemy:" + e.kind->id, what); }
inline void eliteSays(Enemy& e, std::initializer_list<const char*> lines) { game.say(e, *(lines.begin() + rndi(0, int(lines.size()) - 1)), 2.4); }
}
