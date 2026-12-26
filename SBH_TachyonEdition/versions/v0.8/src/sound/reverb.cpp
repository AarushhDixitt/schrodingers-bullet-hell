#include "sound/reverb.h"

Fft::Fft(int n) : n(n), turn(size_t(n / 2)), swap(size_t(n)) {
  for (int i = 0; i < n / 2; i++) turn[size_t(i)] = {float(std::cos(TAU * i / n)), float(-std::sin(TAU * i / n))};
  int bits = 0; while ((1 << bits) < n) bits++; for (int i = 0; i < n; i++) { int r = 0; for (int b = 0; b < bits; b++) if (i >> b & 1) r |= 1 << (bits - 1 - b); swap[size_t(i)] = r; }
}
void Fft::run(C* v, bool back) const {
  for (int i = 0; i < n; i++) if (int j = swap[size_t(i)]; i < j) std::swap(v[i], v[j]);
  for (int half = 1; half < n; half *= 2) for (int start = 0, step = n / 2 / half; start < n; start += half * 2) for (int k = 0; k < half; k++) {
    C w = turn[size_t(k * step)]; float wr = w.real(), wi = back ? -w.imag() : w.imag(); C &a = v[start + k], &b = v[start + k + half]; float br = b.real() * wr - b.imag() * wi, bi = b.real() * wi + b.imag() * wr; b = {a.real() - br, a.imag() - bi}; a = {a.real() + br, a.imag() + bi};
  }
  if (back) { float k = 1.0f / float(n); for (int i = 0; i < n; i++) v[i] *= k; }
}

// Both ears are real numbers, so one complex transform can carry the two: left as the real part, right as the imaginary one.
// Afterwards the two are taken apart: L = (X[k] + conj X[-k]) / 2, R = (X[k] - conj X[-k]) / 2i. Only half of each is needed.
static void apart(const vector<Fft::C>& x, int n, Fft::C* L, Fft::C* R) { // n / 2 + 1 values each
  for (int k = 0; k <= n / 2; k++) { auto a = x[size_t(k)], b = std::conj(x[size_t((n - k) % n)]); L[k] = (a + b) * 0.5f; auto d = (a - b) * 0.5f; R[k] = {d.imag(), -d.real()}; }
}
void Reverb::Part::set(const vector<float> h[2], int from, int to, int sz) {
  size = sz; pieces = (to - from + size - 1) / size; fft = std::make_unique<Fft>(size * 2); at = 0; size_t half = size_t(size + 1); room.assign(size_t(pieces), vector<C>(half * 2)); past = room; sum.assign(half * 2, {}); vector<C> x(size_t(size * 2));
  for (int i = 0; i < 2; i++) { last[i].assign(size_t(size), 0); out[i].assign(size_t(size), 0); }
  for (int p = 0; p < pieces; p++) { std::fill(x.begin(), x.end(), C{}); for (int i = 0; i < size; i++) { size_t k = size_t(from + p * size + i); if (int(k) < to && k < h[0].size()) x[size_t(i)] = {h[0][k], h[1][k]}; } fft->run(x.data(), false); apart(x, size * 2, room[size_t(p)].data(), room[size_t(p)].data() + half); }
}
void Reverb::Part::push(const float* l, const float* r) {
  static thread_local vector<C> x; x.resize(size_t(size * 2)); at = (at + pieces - 1) % pieces; for (int i = 0; i < size; i++) { x[size_t(i)] = {last[0][size_t(i)], last[1][size_t(i)]}; x[size_t(size + i)] = {l[i], r[i]}; last[0][size_t(i)] = l[i]; last[1][size_t(i)] = r[i]; }
  fft->run(x.data(), false); auto& to = past[size_t(at)]; apart(x, size * 2, to.data(), to.data() + size + 1); std::fill(sum.begin(), sum.end(), C{});
}
void Reverb::Part::gather(int from, int to) {
  int m = (size + 1) * 2; float* s = reinterpret_cast<float*>(sum.data()); for (int p = from; p < to; p++) { const float *a = reinterpret_cast<const float*>(past[size_t((at + p) % pieces)].data()), *b = reinterpret_cast<const float*>(room[size_t(p)].data()); for (int i = 0; i < m; i++) { float ar = a[i * 2], ai = a[i * 2 + 1], br = b[i * 2], bi = b[i * 2 + 1]; s[i * 2] += ar * br - ai * bi; s[i * 2 + 1] += ar * bi + ai * br; } }
}
void Reverb::Part::finish() {
  static thread_local vector<C> x; int n = size * 2; x.resize(size_t(n)); const C *L = sum.data(), *R = L + size + 1; for (int k = 0; k <= size; k++) { C l = L[k], r = R[k]; x[size_t(k)] = {l.real() - r.imag(), l.imag() + r.real()}; if (k && k < size) x[size_t(n - k)] = {l.real() + r.imag(), r.real() - l.imag()}; }
  fft->run(x.data(), true); for (int i = 0; i < size; i++) { out[0][size_t(i)] = x[size_t(size + i)].real(); out[1][size_t(i)] = x[size_t(size + i)].imag(); }
}

constexpr int BIG = 1024, SPLIT = 2048;                    // a big piece is ready 1024 values after it was heard, so its echoes can begin 2048 after
void Reverb::load(const vector<float>& left, const vector<float>& right) {
  double power = 0; for (auto* c : {&left, &right}) for (float v : *c) power += double(v) * v; power = std::sqrt(power / double(left.size() * 2)); float k = float(0.00125 / most(power, 0.000125) * 44100 / RATE); // a browser makes every room equally loud
  vector<float> h[2] = {left, right}; for (auto& c : h) for (float& v : c) v *= k; int n = int(left.size()); head.set(h, 0, std::min(n, SPLIT), BLOCK); tail.set(h, SPLIT, std::max(n, SPLIT + 1), BIG); for (auto& w : wait) w.assign(BIG, 0); filled = 0; loaded = true;
}
void Reverb::run(const Block& in, Block& out) {
  out.clear(); if (!loaded) return; head.push(in.l, in.r); head.gather(0, head.pieces); head.finish(); for (int i = 0; i < BLOCK; i++) { out.l[i] = head.out[0][size_t(i)]; out.r[i] = head.out[1][size_t(i)]; }
  constexpr int TURNS = BIG / BLOCK; int turn = filled / BLOCK; for (int i = 0; i < BLOCK; i++) { size_t k = size_t(filled + i); out.l[i] += tail.out[0][k]; out.r[i] += tail.out[1][k]; }
  tail.gather(tail.pieces * turn / TURNS, tail.pieces * (turn + 1) / TURNS); std::memcpy(&wait[0][size_t(filled)], in.l, sizeof in.l); std::memcpy(&wait[1][size_t(filled)], in.r, sizeof in.r); filled += BLOCK;
  if (filled == BIG) { filled = 0; tail.finish(); tail.push(wait[0].data(), wait[1].data()); }
}
