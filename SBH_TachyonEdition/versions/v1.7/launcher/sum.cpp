#include "launcher/sum.h"

// The recipe is public (FIPS 180-4). Its constants are the first 32 bits of the square and cube roots of the first primes
string sha256(std::string_view s) {
  static u32 K[64], first[8]; static const bool made = [] { int n = 0; for (int p = 2; n < 64; p++) { bool prime = true; for (int d = 2; d * d <= p; d++) prime &= p % d != 0; if (!prime) continue; auto bits = [](long double v) { return u32(std::floor((v - std::floor(v)) * 4294967296.0L)); }; if (n < 8) first[n] = bits(std::sqrt((long double)p)); K[n++] = bits(std::cbrt((long double)p)); } return true; }(); (void)made;
  u32 h[8]; std::copy(first, first + 8, h); auto turn = [](u32 v, int n) { return v >> n | v << (32 - n); };
  auto block = [&](const u8* b) {
    u32 w[64]; for (int i = 0; i < 16; i++) w[i] = u32(b[i * 4]) << 24 | u32(b[i * 4 + 1]) << 16 | u32(b[i * 4 + 2]) << 8 | b[i * 4 + 3];
    for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (turn(w[i - 15], 7) ^ turn(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (turn(w[i - 2], 17) ^ turn(w[i - 2], 19) ^ w[i - 2] >> 10);
    u32 v[8]; std::copy(h, h + 8, v);
    for (int i = 0; i < 64; i++) {
      u32 a = v[7] + (turn(v[4], 6) ^ turn(v[4], 11) ^ turn(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i], b2 = (turn(v[0], 2) ^ turn(v[0], 13) ^ turn(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
      for (int k = 7; k > 0; k--) v[k] = v[k - 1]; v[4] += a; v[0] = a + b2;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
  };
  auto* p = reinterpret_cast<const u8*>(s.data()); size_t n = s.size(), i = 0; for (; i + 64 <= n; i += 64) block(p + i);
  u8 end[128] = {}; size_t rest = n - i, all = rest < 56 ? 64 : 128; std::copy(p + i, p + n, end); end[rest] = 0x80; for (int k = 0; k < 8; k++) end[all - 1 - size_t(k)] = u8(u64(n) * 8 >> (k * 8)); block(end); if (all == 128) block(end + 64);
  string out; for (u32 v : h) for (int k = 28; k >= 0; k -= 4) out += "0123456789abcdef"[v >> k & 15]; return out;
}
