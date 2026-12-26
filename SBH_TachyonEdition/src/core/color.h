// Colours. An Rgb holds red, green and blue from 0 to 255, like in the web version.
// How see-through something is (alpha, 0 to 1) is always given separately.
#pragma once
#include "core/base.h"

struct Rgb { double r = 0, g = 0, b = 0; bool operator==(const Rgb&) const = default; };

constexpr Rgb WHITE{255, 255, 255}, BLACK{0, 0, 0};

constexpr Rgb hex(u32 v) { return {double(v >> 16 & 255), double(v >> 8 & 255), double(v & 255)}; } // hex(0x4cf2ff)
Rgb parseHex(std::string_view s);                                                                      // "#4cf2ff" or "#fff"
string hexText(Rgb c);
inline Rgb mix(Rgb a, Rgb b, double t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
inline Rgb scale(Rgb c, double k) { return {c.r * k, c.g * k, c.b * k}; }
Rgb hsl(double h, double s, double l); // h in degrees, s and l from 0 to 1
double colourGap(Rgb a, Rgb b);        // how different two colours look, 0 to about 765
Rgb turnHue(Rgb c, double degrees);

// One pixel as the graphics card wants it. "Premultiplied": the colour is already multiplied by its alpha.
// With alpha set to 0 but the colour kept, a pixel only ADDS light. That is how glows work, and why glowing and
// solid things can be drawn together in one go.
inline u32 pack(double r, double g, double b, double a) {
  auto q = [](double v) { return u32(v <= 0 ? 0 : v >= 255 ? 255 : v + 0.5); };
  return q(r) | q(g) << 8 | q(b) << 16 | q(a) << 24;
}
inline u32 premul(Rgb c, double a) { a = clamp(a, 0, 1); return pack(c.r * a, c.g * a, c.b * a, 255 * a); }
inline u32 addLight(Rgb c, double a) { a = clamp(a, 0, 1); return pack(c.r * a, c.g * a, c.b * a, 0); }
