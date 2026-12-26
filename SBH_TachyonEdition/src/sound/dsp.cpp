#include "sound/dsp.h"

namespace tones {
constexpr int LEVELS = 30; static vector<float> tables[4][LEVELS]; // three for every octave from 20 Hz up, each with fewer overtones than the one before
static double topOf(int level) { return 20 * std::exp2((level + 1) / 3.0); }
void make() {
  if (!tables[0][0].empty()) return; vector<double> sine(SIZE); for (int i = 0; i < SIZE; i++) sine[size_t(i)] = std::sin(TAU * i / SIZE); double loud[4] = {1, 1, 1, 1};
  for (int w = 0; w < 4; w++) for (int lv = 0; lv < LEVELS; lv++) {
    int most = w == Sine ? 1 : std::clamp(int(RATE / 2 / topOf(lv)), 1, SIZE / 2 - 1); vector<double> v(SIZE);
    for (int n = 1; n <= most; n++) {
      double b = w == Sine ? 1 : w == Triangle ? (n % 2 ? 8 / (PI * PI * n * n) * ((n - 1) / 2 % 2 ? -1 : 1) : 0) : w == Square ? (n % 2 ? 4 / (PI * n) : 0) : 2 / (PI * n) * (n % 2 ? 1 : -1); if (b == 0) continue; // the recipe of each wave: how loud its n-th overtone is
      for (int i = 0; i < SIZE; i++) v[size_t(i)] += b * sine[size_t(i) * size_t(n) % SIZE];
    }
    if (lv == 0) { double top = 0; for (double x : v) top = std::max(top, x); loud[w] = 1 / top; } // all as loud as the first one, as in a browser
    auto& t = tables[w][lv]; t.resize(SIZE + 1); for (int i = 0; i <= SIZE; i++) t[size_t(i)] = float(v[size_t(i % SIZE)] * loud[w]);
  }
}
const float* table(Wave w, double hz) { int lv = hz <= 20 ? 0 : std::clamp(int(std::log2(hz / 20) * 3), 0, LEVELS - 1); return tables[w][lv].data(); }
}
