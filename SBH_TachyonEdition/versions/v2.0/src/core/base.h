// The small maths that everything else uses: angles, easing, clamping, a repeatable "noise".
//
// House rule for numbers: the rules of the game use `double`, like the web version did, so both give the same results.
// Things that exist by the thousand (bullets, particles, triangles) are stored as `float`, which takes half the memory.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using std::string;
using std::vector;

constexpr double PI = 3.14159265358979323846;
constexpr double TAU = PI * 2;          // a full turn
constexpr double SQRT1_2 = 0.70710678118654752440;

inline double clamp(double v, double lo, double hi) { return v < lo ? lo : v > hi ? hi : v; }
inline double mix(double a, double b, double t) { return a + (b - a) * t; }
constexpr double sq(double v) { return v * v; }
inline double len(double x, double y) { return std::sqrt(x * x + y * y); }
inline double fract(double v) { return v - std::floor(v); }
template <class T> inline int sign(T v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
inline double least(double a, double b) { return a < b ? a : b; }
inline double most(double a, double b) { return a > b ? a : b; }
inline double least(double a, double b, double c) { return least(least(a, b), c); }
inline double most(double a, double b, double c) { return most(most(a, b), c); }

// 0 below a, 1 above b, and a smooth S between them
inline double smoothstep(double a, double b, double v) { double t = clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
// How far to move toward a target this step. Works the same at any frame rate: x += (target - x) * damp(rate, dt)
inline double damp(double rate, double dt) { return 1 - std::exp(-rate * dt); }

inline double easeOut(double t) { return 1 - (1 - t) * (1 - t) * (1 - t); }
inline double easeIn(double t) { return t * t * t; }
inline double easeInOut(double t) { return t < 0.5 ? 4 * t * t * t : 1 - std::pow(-2 * t + 2, 3) / 2; }
inline double easeOutBack(double t) { const double c = 1.70158; return 1 + (c + 1) * std::pow(t - 1, 3) + c * std::pow(t - 1, 2); }

// the shortest way round from angle a to angle b, between -PI and PI
inline double angDiff(double a, double b) { double d = std::fmod(b - a, TAU); if (d > PI) d -= TAU; else if (d < -PI) d += TAU; return d; }
// an angle brought into 0..TAU
inline double wrapAngle(double a) { a = std::fmod(a, TAU); return a < 0 ? a + TAU : a; }

// a wavy line between -1 and 1 that looks random but is the same for the same x (camera shake)
inline double noise1(double x) {
  double i = std::floor(x), f = x - i;
  auto h = [](double n) { return fract(std::sin(n * 127.1 + 311.7) * 43758.5453); };
  return mix(h(i), h(i + 1), f * f * (3 - 2 * f)) * 2 - 1;
}
// "chance", but always the same answer for the same two numbers
inline double luck(double a, double b) { return fract(std::sin(a * 127.1 + b * 311.7 + 7.3) * 43758.5453); }

struct Vec { double x = 0, y = 0; };
inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y}; }
inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y}; }
inline Vec operator*(Vec a, double k) { return {a.x * k, a.y * k}; }
