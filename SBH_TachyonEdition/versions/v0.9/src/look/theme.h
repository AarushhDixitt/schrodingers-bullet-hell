// The colours of the background: every chapter has its own. They fade into each other.
#pragma once
#include "look/palette.h"

struct ThemeColours { string id, name; Rgb bg, grid, hot, arena; Rgb clouds[3]; };
struct Varnished { const string& with; };
namespace theme {
extern ThemeColours now;
const vector<ThemeColours>& all();
void load();
void useBack(const PaletteLook* look);            // a palette from the cabinet can bring its own background
void set(const ThemeColours& to, double seconds = 3);
void chapter(int n, double seconds = 3.5);        // 0 for the first
void endless(int wave, double seconds = 3);
bool gloss(); void update(double dt);
}
