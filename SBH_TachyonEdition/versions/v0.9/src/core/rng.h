// Randomness. There are two kinds, and mixing them up breaks the daily run:
//
//  * looks():        sparks, shake, names. Truly random, nobody has to agree on it.
//  * seeded::g(..):  anything that decides an outcome. Each topic ("drops", "meas", "boss:8") has its own row of numbers,
//                    made from the day's seed. So the 5th power-up is the same for everyone, no matter who killed what first.
//
// The recipes (sfc32, FNV-1a) are the web version's, so both versions deal the same daily run.
#pragma once
#include "core/base.h"

// FNV-1a: turns a text into a number, always the same one
u32 fnv(std::string_view s);
std::string layered(std::string_view packed, std::string_view by); // letters and digits back to bytes, mixed with a row of random numbers

// one row of random numbers between 0 and 1
class Rng {
 public:
  Rng() : Rng(1) {}
  explicit Rng(u32 seed) { a = seed; b = seed ^ 0x9e3779b9u; c = 0x243f6a88u; d = 1; for (int i = 0; i < 15; i++) next(); }
  explicit Rng(std::string_view text);
  double next();                                             // 0 (included) to 1 (not included)
  double operator()() { return next(); }
  double range(double lo, double hi) { return lo + next() * (hi - lo); }
  int whole(int lo, int hi) { return lo + int(next() * (hi - lo + 1)); } // both ends included
  bool chance(double p) { return next() < p; }
  int index(size_t n) { return int(next() * double(n)); }
  template <class T> const T& pick(const vector<T>& v) { static const T none{}; return v.empty() ? none : v[index(v.size())]; }
  template <class T, size_t N> const T& pick(const T (&v)[N]) { return v[index(N)]; }
  template <class T> void shuffle(vector<T>& v) { for (int i = int(v.size()) - 1; i > 0; i--) std::swap(v[i], v[int(next() * (i + 1))]); }
  int count = 0;                                             // how many numbers were drawn (to continue a daily run)
 private:
  u32 a, b, c, d;
};

Rng& looks();

// short forms for looks()
inline double rnd() { return looks().next(); }
inline double rnd(double hi) { return looks().next() * hi; }
inline double rnd(double lo, double hi) { return looks().range(lo, hi); }
inline int rndi(int lo, int hi) { return looks().whole(lo, hi); }
inline bool chance(double p) { return looks().chance(p); }
double gauss(); // a bell curve around 0

// One of the items, each as likely as its weight says
template <class T, class W> const T& weightedPick(const vector<T>& items, W weight, Rng& r = looks()) {
  double total = 0; for (const T& it : items) total += most(0, weight(it));
  double x = r.next() * total;
  for (const T& it : items) { x -= most(0, weight(it)); if (x <= 0) return it; }
  return items.back();
}

namespace seeded {
void start(string seed);
void stop();
bool on();
const string& seed();
Rng& g(const string& topic);        // the running row for a topic. Without a seed: looks()
Rng fresh(const string& topic);     // a row that starts over every time (what wave 7 holds, however often you ask)
std::unordered_map<string, int> counts();
void replay(const std::unordered_map<string, int>& counts); // back to where a saved run was
}
