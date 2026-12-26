// A room: every sound that goes in comes back as thousands of echoes. The echoes are given as a recording of what the room
// does to a single click (the impulse). Multiplying in the world of frequencies does all those echoes at once (an FFT).
//
// The first 40 ms of the room are worked out block by block. The long tail comes in larger pieces, because those are cheaper,
// and that work is spread evenly over the blocks in between.
#pragma once
#include "sound/dsp.h"
#include <complex>

class Fft {
 public:
  using C = std::complex<float>;
  explicit Fft(int n);                                   // n: a power of two
  void run(C* v, bool back) const;
  const int n;
 private:
  vector<C> turn; vector<int> swap;
};

class Reverb {
 public:
  void load(const vector<float>& left, const vector<float>& right); // the impulse, for each ear
  void run(const Block& in, Block& out);                 // out is replaced
 private:
  using C = Fft::C;
  struct Part {                                          // the room from one moment to another, in equal pieces
    int size = 0, pieces = 0, at = 0; std::unique_ptr<Fft> fft; vector<vector<C>> room, past; // left and right are the two halves of one complex number
    vector<C> sum; vector<float> last[2], out[2];
    void set(const vector<float> h[2], int from, int to, int size);
    void push(const float* l, const float* r);           // `size` new values
    void gather(int from, int to); void finish();
  };
  Part head, tail; vector<float> wait[2]; int filled = 0; bool loaded = false;
};
