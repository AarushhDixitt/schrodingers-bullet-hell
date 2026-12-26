#include "look/palette.h"

Rgb PAL[Hue::COUNT]; u8 TONES[Hue::COUNT][3]; u32 paletteAge = 1;
static vector<Rgb> stops; static bool flat = false;
static const char* NAMES[] = {"white", "chalk", "dim", "red", "orange", "amber", "yellow", "pink", "ice", "violet", "green", "coral", "blue", "gold", "cyan", "magenta", "grid", "gridHot", "void", "black", "blood", "fx", "mark", "focus", "dot", "hud", "hud2", "power"};
static const Rgb PLAIN[] = {{255, 255, 255}, {236, 231, 255}, {154, 147, 196}, {255, 59, 85}, {255, 138, 40}, {255, 186, 72}, {255, 232, 110}, {255, 96, 200}, {140, 212, 255}, {176, 128, 255}, {96, 255, 156}, {255, 112, 92}, {90, 140, 255}, {255, 207, 74}, {76, 242, 255}, {255, 63, 180}, {62, 50, 128}, {150, 128, 255}, {12, 10, 24}, {0, 0, 0}, {200, 20, 50}};

int hueByName(std::string_view n) { for (int i = 0; i < Hue::COUNT - PHASE_N; i++) if (n == NAMES[i]) return PHASE_N + i; return -1; }
static double turn(double phi) { double u = std::fmod(phi, TAU); if (u < 0) u += TAU; return u / TAU; }
int phaseIndex(double phi) { return int(turn(phi) * PHASE_N + 0.5) % PHASE_N; }
Rgb phaseRgb(double phi) {
  int n = int(stops.size()); double t = turn(phi) * n; int i = int(t + 1e-9) % n; double f = flat ? 0 : t - std::floor(t);
  return mix(stops[i], stops[(i + 1) % n], f * f * (3 - 2 * f));
}

// Modes for colour-blind players. Shapes and outlines carry the meaning too, so the colours are never all there is.
struct Vision { const char* name; Rgb wheel[4]; vector<std::pair<int, Rgb>> named; };
static const vector<Vision>& visions() {
  static const vector<Vision> v = {
    {"deutan", {{86, 180, 233}, {240, 228, 66}, {230, 120, 20}, {204, 121, 167}}, {{Hue::red, {255, 110, 20}}, {Hue::coral, {255, 140, 60}}, {Hue::green, {60, 200, 255}}, {Hue::orange, {255, 190, 40}}, {Hue::pink, {220, 130, 200}}, {Hue::magenta, {204, 121, 167}}, {Hue::cyan, {86, 180, 233}}, {Hue::blood, {230, 90, 0}}}},
    {"protan", {{86, 180, 233}, {240, 228, 66}, {255, 150, 30}, {180, 140, 255}}, {{Hue::red, {255, 170, 0}}, {Hue::coral, {255, 200, 80}}, {Hue::green, {70, 170, 255}}, {Hue::orange, {255, 220, 90}}, {Hue::pink, {200, 160, 255}}, {Hue::magenta, {180, 140, 255}}, {Hue::blood, {255, 150, 0}}}},
    {"tritan", {{0, 220, 200}, {255, 90, 140}, {230, 60, 60}, {150, 150, 255}}, {{Hue::gold, {255, 120, 160}}, {Hue::yellow, {255, 150, 170}}, {Hue::amber, {255, 110, 120}}, {Hue::ice, {0, 210, 190}}, {Hue::blue, {0, 170, 160}}, {Hue::cyan, {0, 220, 200}}, {Hue::violet, {255, 140, 220}}}},
    {"contrast", {{120, 255, 255}, {255, 240, 120}, {255, 110, 220}, {180, 160, 255}}, {{Hue::red, {255, 40, 40}}, {Hue::grid, {40, 34, 80}}, {Hue::chalk, {255, 255, 255}}, {Hue::dim, {200, 196, 230}}}}};
  return v;
}

void buildPalette(const string& mode, const PaletteLook* look) {
  const Vision* v = nullptr; for (auto& q : visions()) if (mode == q.name) v = &q;
  if (look && !look->stops.empty()) stops = look->stops; else if (v) stops.assign(v->wheel, v->wheel + 4); else stops = {{76, 242, 255}, {255, 207, 74}, {255, 63, 180}, {125, 92, 255}};
  flat = look && look->flat;
  for (int i = 0; i < PHASE_N; i++) PAL[i] = phaseRgb(double(i) / PHASE_N * TAU);
  for (int i = 0; i < int(std::size(PLAIN)); i++) PAL[PHASE_N + i] = PLAIN[i];
  if (v) for (auto& [i, c] : v->named) PAL[i] = c;
  // what each job is coloured without a palette
  PAL[Hue::fx] = PAL[Hue::cyan]; PAL[Hue::mark] = PAL[Hue::gold]; PAL[Hue::focus] = PAL[Hue::cyan]; PAL[Hue::dot] = {255, 243, 107}; PAL[Hue::hud] = PLAIN[Hue::cyan - PHASE_N]; PAL[Hue::hud2] = PLAIN[Hue::gold - PHASE_N]; PAL[Hue::power] = PAL[Hue::gold];
  if (look) { bool dot = false; for (auto& [i, c] : look->jobs) { PAL[i] = c; dot |= i == Hue::dot; } if (!dot) for (auto& [i, c] : look->jobs) if (i == Hue::focus) PAL[Hue::dot] = c; }

  // TONES: the palette's own colour that stands out most beside this one, then the one that stands out most beside both.
  // A dark one counts for less, because it is hard to see on the background
  int n = int(stops.size()); auto lit = [](Rgb c) { return clamp((c.r * 0.3 + c.g * 0.59 + c.b * 0.11) / 100, 0.4, 1); };
  for (int ci = 0; ci < Hue::COUNT; ci++) {
    TONES[ci][0] = u8(ci);
    for (int k = 1; k < 3; k++) { double best = -1; int at = 0; for (int s = 0; s < n; s++) { int i = int(std::ceil(double(s) * PHASE_N / n)) % PHASE_N; double gap = 1e9; for (int j = 0; j < k; j++) gap = least(gap, colourGap(PAL[i], PAL[TONES[ci][j]])); gap *= lit(PAL[i]); if (gap > best) { best = gap; at = i; } } TONES[ci][k] = u8(at); }
  }
  paletteAge++;
}
