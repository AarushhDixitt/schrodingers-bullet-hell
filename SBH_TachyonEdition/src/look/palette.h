// The colours of the game.
//
// A cat's colour stands for the phase of its wavefunction, a direction on a wheel. PAL holds 32 places on that wheel
// first and then the named colours, so one small number says which colour something has. Bullets, particles and sprites
// store only that number; when the player picks another palette, everything changes at once.
#pragma once
#include "core/color.h"
#include "core/json.h"

constexpr int PHASE_N = 32;
struct Hue { enum : u8 { white = PHASE_N, chalk, dim, red, orange, amber, yellow, pink, ice, violet, green, coral, blue, gold, cyan, magenta, grid, gridHot, voidd, black, blood,
  // jobs rather than colours: palettes from the cabinet may recolour these
  fx, mark, focus, dot, hud, hud2, power, COUNT }; };

extern Rgb PAL[Hue::COUNT];
extern u8 TONES[Hue::COUNT][3];        // what goes with a colour in a drawing of several colours: itself, and the two that stand out most beside it
int hueByName(std::string_view name);  // "gold" to Hue::gold, -1 if there is none
int phaseIndex(double phi);            // from an angle to one of the 32
Rgb phaseRgb(double phi);              // the exact colour in between

struct PaletteLook {                   // one palette from the cabinet
  string id, name, desc, group; int cost = 0;
  vector<Rgb> stops; bool flat = false; // the colours round the wheel; flat: each keeps its own slice instead of blending into the next
  std::vector<std::pair<int, Rgb>> jobs; // fx, mark, focus, dot, hud, hud2, power
  bool hasBack = false; Rgb back{};     // the colour of its background grid
  Json raw;
};
void buildPalette(const string& visionMode, const PaletteLook* look); // "off", "deutan", "protan", "tritan", "contrast"
extern u32 paletteAge;                 // goes up with every change, so that sprites know they are out of date
