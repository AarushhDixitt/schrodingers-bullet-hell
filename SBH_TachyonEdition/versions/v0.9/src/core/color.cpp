#include "core/color.h"
#include <cstdio>

Rgb parseHex(std::string_view s) {
  if (!s.empty() && s[0] == '#') s.remove_prefix(1);
  auto d = [](char c) { return c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0'; };
  if (s.size() == 3 || s.size() == 4) return {d(s[0]) * 17.0, d(s[1]) * 17.0, d(s[2]) * 17.0};
  if (s.size() < 6) return {};
  return {d(s[0]) * 16.0 + d(s[1]), d(s[2]) * 16.0 + d(s[3]), d(s[4]) * 16.0 + d(s[5])};
}

string hexText(Rgb c) {
  char out[8]; auto q = [](double v) { return int(clamp(std::round(v), 0, 255)); };
  std::snprintf(out, sizeof out, "#%02x%02x%02x", q(c.r), q(c.g), q(c.b));
  return out;
}

Rgb hsl(double h, double s, double l) {
  h = std::fmod(std::fmod(h, 360) + 360, 360);
  double c = (1 - std::abs(2 * l - 1)) * s, x = c * (1 - std::abs(std::fmod(h / 60, 2) - 1)), m = l - c / 2;
  double r = 0, g = 0, b = 0;
  if (h < 60) { r = c; g = x; } else if (h < 120) { r = x; g = c; } else if (h < 180) { g = c; b = x; }
  else if (h < 240) { g = x; b = c; } else if (h < 300) { r = x; b = c; } else { r = c; b = x; }
  return {(r + m) * 255, (g + m) * 255, (b + m) * 255};
}

double colourGap(Rgb a, Rgb b) {
  double m = (a.r + b.r) / 2, r = sq(a.r - b.r), g = sq(a.g - b.g), l = sq(a.b - b.b);
  return std::sqrt((2 + m / 256) * r + 4 * g + (2 + (255 - m) / 256) * l);
}

Rgb turnHue(Rgb c, double deg) {
  double r = c.r / 255, g = c.g / 255, b = c.b / 255, hi = most(r, g, b), lo = least(r, g, b), l = (hi + lo) / 2, d = hi - lo;
  if (d == 0) return c;
  double s = l > 0.5 ? d / (2 - hi - lo) : d / (hi + lo);
  double h = hi == r ? (g - b) / d + (g < b ? 6 : 0) : hi == g ? (b - r) / d + 2 : (r - g) / d + 4;
  return hsl(h * 60 + deg, s, l);
}
