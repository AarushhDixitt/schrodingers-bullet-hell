// The HUD: score, lives, the wavefunction panel, messages and everything else that lies on top of the arena during a run.
// All of it is measured in "points", so it has the same size on every screen, and drawn sharp, after the after-effects.
//   hud.cpp       the layout, score, wave, boss bar        psi.cpp      the panel at the bottom left
//   messages.cpp  banners, cards, measurements, 3-2-1      moves.cpp    the four moves, power-ups, words beside the cat
//   log.cpp       the list of news, and the split times    markers.cpp  arrows, names and odds that stick to things
#pragma once
#include "draw/gpu.h"
#include "game/game.h"

namespace hud {
struct Frame {                                             // where everything goes on this screen
  double w = 1, h = 1, l = 0, r = 0, t = 0, b = 0;         // the size of the screen, and its edges without the margin
  double size = 1; bool narrow = false, low = false, small = false; // size: the HUD-size setting. narrow: an upright phone, low: a phone on its side
};
extern Frame at;
struct Box { double x = 0, y = 0, w = 0, h = 0; bool any() const { return w > 0; } Box with(const Box& o) const; };
extern Box boxes[3], bases[3];                             // where the three movable parts are (points): psi, strip, feed; bases: without the player's own offset
extern bool arranging;                                     // the page for moving the parts is open: everything shows something
extern bool hidden;                                        // photo mode: nothing of it is drawn
extern double corner;                                      // the top of the buttons in the bottom right corner on a touch screen, in points
extern Box safe;                                           // x left, y top, w right, h bottom: the edges a phone's notch needs
extern vector<std::function<void(Canvas&, const Frame&)>> extras; // other parts of the program can add something of their own

// lettering
namespace tint { inline constexpr Rgb chalk = hex(0xece7ff), gold = hex(0xffcf4a), cyan = hex(0x4cf2ff), red = hex(0xff3b55), soft = hex(0xd9d3f3), pale = hex(0xd6cff4), green = hex(0x60ff9c), pink = hex(0xff3fb4), plate = {10, 8, 22}, glass = {12, 10, 24}; extern Rgb dim; }
namespace risk { inline constexpr Rgb ok = tint::cyan, low = tint::gold, bad = tint::red; }                                      // coherence and the odds of dying: a warning, so a palette never changes these
Font label(double size, bool bold = false); Font serif(double size, bool bold = false, bool italic = true); Font hand(double size);
void text(Canvas& c, std::string_view s, double x, double y, Font f, Ink col, Align a = Align::Left, double spacing = 0);
vector<string> wrap(Canvas& c, const string& s, double width, Font f, double spacing = 0);
vector<string> wrapTag(Canvas& c, const string& s, double width, Font f, double spacing); // breaks at the dots of "CH. I · WAVE 2"
int paragraph(Canvas& c, const string& s, double x, double y, double width, double line, Font f, Ink col, Align a = Align::Center); // how many lines it took
void faded(Canvas& c, double alpha, const std::function<void()>& draw);

void load();                                               // listens to the news
void reset();                                              // a new run
void draw(GpuCanvas& c);
void setup(GpuCanvas& c);                                  // only the movable parts, for the page that arranges them
double sizeNow();                                          // the scale of the HUD
Box psi(Canvas& c, double l, double b);
bool fateOn();                                             // Superdeterminism: the next hit is decided, and the panel shows it
Box strip(Canvas& c, double b, const Vec* at); void lawChips(Canvas& c, double alpha); void besideCat(Canvas& c); void tickMoves(double dt);
void say(string text, Rgb col, double seconds);           // a few words beside the cat
double keycap(Canvas& c, const string& s, double x, double y, double h, Ink col, bool toLeft = false); double keycapWidth(Canvas& c, const string& s, double h);
string capOf(const char* move);                              // what to press for "split": a key, a controller button, or the sign on the glass
const char* tipFor();                                      // the move the tip is about, for the buttons on the glass
struct Ready { bool split, fold, focus, dash; }; Ready ready();
Box log(Canvas& c, double r, double b, double ceiling); Box splits(Canvas& c, double r, double b); bool splitsShown(); bool logEmpty();
void banner(Canvas& c); void card(Canvas& c); double cardAlpha(); void countdown(Canvas& c); void measurement(Canvas& c);
void markers(Canvas& c); void offscreen(Canvas& c); void danger(Canvas& c); void reticle(Canvas& c); void sticks(Canvas& c); void speech(Canvas& c);
string waveLabel();
}
void drawPickup(Canvas& c, Pickup::What what, double x, double y, double t);
void lightning(Canvas& c, double x0, double y0, double x1, double y1, double seed, double w);
extern vector<std::function<void(GpuCanvas&)>> overArena;   // drawn into the arena, under the cats
