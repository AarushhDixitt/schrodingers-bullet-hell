// Pace: how long every part of a picture takes. The quality setting reads it (on "Auto" the arena is drawn a little smaller
// when the PC can't keep up), F3 shows it as a graph, and --speedtest writes it down.
#pragma once
#include "draw/canvas.h"

namespace pace {
enum Part { World, Menus, Arena, Over, Driver, Parts };    // the rules of the game; the menus' own work; the arena's picture; HUD and menus; handing it all to the graphics card
struct Row { double ms = 0, part[Parts] = {}; int calls = 0, vertices = 0; }; // one picture
struct Sum { double own = 0, usual = 0, slow = 0, worst = 0, part[Parts] = {}, calls = 0, vertices = 0; int n = 0; }; // the middle one, the slowest in a hundred, the slowest of all; own: the most work of our own in one picture; the rest on average

extern bool graph;                                         // F3
void begin(double dt);                                     // a new picture; dt: seconds since the last one
void done(Part p);                                         // everything since the last call was this part
void drawn(int calls, int vertices);
Sum sum(int last = 600);                                   // of the last pictures
string report();                                           // in words, with what the PC is, to send to somebody

double sharpness();                                        // the arena is drawn at this share of the window's width and height (1: every pixel)
double effects();                                          // how many particles, from the same setting (1: all)
void draw(Canvas& c, double w, double h);                  // the graph, in points
}
