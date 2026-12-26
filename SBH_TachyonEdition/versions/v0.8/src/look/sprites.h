// Small pictures that are painted once and used thousands of times: glows, bullets, trails, cats.
// They are painted at the size they appear on the screen, so they are sharp on every screen and never larger than needed.
#pragma once
#include "draw/canvas.h"
#include "look/palette.h"

namespace sprites {
extern double zoom;                                            // how many pixels one unit of the world takes right now (set by the camera)
extern string bulletOutline;                                   // "off", "dark" or "light": a setting for better readability
void clear();                                                  // forgets everything (another palette, another setting)
u32 age();                                                     // goes up when they were forgotten: pictures that were kept somewhere are gone then
const Sprite& make(const string& key, int w, int h, const std::function<void(Canvas&)>& paint); // paints it if it isn't there yet
Sprite& slot(u64 key);                                         // the same for callers with a number for a key; empty (w() == 0) the first time

const Sprite& glow(int hue, int size = 64);                    // white-hot in the middle
const Sprite& soft(int hue, int size = 64);                    // just the colour, fading out
const Sprite& soft(Rgb c, double middle = 0.9, double half = 0.25); // any colour
const Sprite& bullet(int hue, int kind, double units);         // an enemy bullet, "units" across. kind: 0 round, 1 long, 2 with a big core, 3 a gear
constexpr double BULLET_RING = 0.23;                           // the bullet's body is that part of the picture's size; the rest is glow
}
void halo(Canvas& c, int hue, double x, double y, double r, double alpha = 1);     // a soft light. The most used effect in the game
void halo(Canvas& c, const Sprite& s, double x, double y, double r, double alpha = 1);
