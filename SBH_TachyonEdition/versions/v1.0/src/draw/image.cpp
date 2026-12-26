#include "draw/image.h"
#include "core/files.h"

// Three box blurs in a row look almost exactly like a real (Gaussian) blur, and cost the same for any radius.
Image blurred(const Image& src, double radius) {
  Image a = src, b(src.w, src.h);
  double sigma = radius / 2; if (sigma < 0.3) return a; // a browser's "blur 10" means a sigma of 5
  int size[3]; { double ideal = std::sqrt(12 * sigma * sigma / 3 + 1); int lo = int(ideal); if (!(lo & 1)) lo--; lo = lo < 1 ? 1 : lo; int hi = lo + 2; double n = (12 * sigma * sigma - 3.0 * lo * lo - 12.0 * lo - 9) / (-4.0 * lo - 4); for (int i = 0; i < 3; i++) size[i] = i < std::lround(n) ? lo : hi; }
  auto pass = [](const u32* in, u32* out, int n, int step, int r) { // one row or one column
    int k = r / 2; u32 s[4] = {}; double inv = 1.0 / r;
    auto add = [&](int i, int way) { if (i < 0 || i >= n) return; u32 p = in[size_t(i) * step]; for (int c = 0; c < 4; c++) s[c] += way * (p >> (c * 8) & 255); };
    for (int i = -k; i <= k; i++) add(i, 1);
    for (int i = 0; i < n; i++) {
      u32 p = 0; for (int c = 0; c < 4; c++) p |= u32(s[c] * inv + 0.5) << (c * 8);
      out[size_t(i) * step] = p; add(i - k, -1); add(i + k + 1, 1);
    }
  };
  for (int i = 0; i < 3; i++) {
    for (int y = 0; y < a.h; y++) pass(a.row(y), b.row(y), a.w, 1, size[i]);
    for (int x = 0; x < a.w; x++) pass(b.px.data() + x, a.px.data() + x, a.h, a.w, size[i]);
  }
  return a;
}

// ---- png -------------------------------------------------------------------------------------------------------
namespace {
struct Bits { string out; u32 hold = 0; int n = 0; void put(u32 v, int bits) { hold |= v << n; n += bits; while (n >= 8) { out += char(hold); hold >>= 8; n -= 8; } } void done() { if (n) { out += char(hold); hold = 0; n = 0; } } };
u32 flip(u32 v, int bits) { u32 r = 0; while (bits--) { r = r << 1 | (v & 1); v >>= 1; } return r; }
const u16 LEN[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258}, DIST[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
const u8 LENX[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0}, DISTX[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
void letter(Bits& b, int v) { // the fixed code table of the deflate format
  if (v < 144) b.put(flip(0x30 + v, 8), 8); else if (v < 256) b.put(flip(0x190 + v - 144, 9), 9); else if (v < 280) b.put(flip(v - 256, 7), 7); else b.put(flip(0xc0 + v - 280, 8), 8);
}
void be(string& s, u32 v) { for (int k = 24; k >= 0; k -= 8) s += char(v >> k); }
}

string squeeze(std::string_view s) {
  Bits b; b.out = "\x78\x01"; b.put(1, 1); b.put(1, 2);
  vector<int> head(1 << 15, -1); vector<int> prev(s.size(), -1); size_t n = s.size();
  auto hash = [&](size_t i) { return ((u8(s[i]) << 10) ^ (u8(s[i + 1]) << 5) ^ u8(s[i + 2])) & 32767; };
  for (size_t i = 0; i < n;) {
    int bestLen = 0, bestAt = 0;
    if (i + 3 <= n) for (int j = head[hash(i)], tries = 24; j >= 0 && tries-- && i - j <= 32768; j = prev[j]) {
      int l = 0; while (l < 258 && i + l < n && s[j + l] == s[i + l]) l++;
      if (l > bestLen) { bestLen = l; bestAt = j; if (l == 258) break; }
    }
    int step = 1;
    if (bestLen >= 3) {
      int k = 28; while (LEN[k] > bestLen) k--; letter(b, 257 + k); b.put(bestLen - LEN[k], LENX[k]);
      int d = int(i - bestAt), q = 29; while (DIST[q] > d) q--; b.put(flip(q, 5), 5); b.put(d - DIST[q], DISTX[q]); step = bestLen;
    } else letter(b, u8(s[i]));
    for (int k = 0; k < step; k++, i++) if (i + 3 <= n) { int h = hash(i); prev[i] = head[h]; head[h] = int(i); }
  }
  letter(b, 256); b.done();
  u32 a1 = 1, a2 = 0; for (char c : s) { a1 = (a1 + u8(c)) % 65521; a2 = (a2 + a1) % 65521; }
  be(b.out, a2 << 16 | a1); return b.out;
}

u32 crc32(std::string_view s) {
  static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 v = i; for (int k = 0; k < 8; k++) v = v & 1 ? 0xedb88320u ^ v >> 1 : v >> 1; t[i] = v; }
  u32 c = ~0u; for (char ch : s) c = t[(c ^ u8(ch)) & 255] ^ c >> 8; return ~c;
}
string unsqueeze(std::string_view s, size_t expected) {
  size_t at = s.size() > 2 && (u8(s[0]) & 15) == 8 && ((u8(s[0]) << 8 | u8(s[1])) % 31 == 0) ? 2 : 0; u32 hold = 0; int n = 0; string out; out.reserve(expected);
  auto bit = [&](int k) { while (n < k) { hold |= u32(at < s.size() ? u8(s[at]) : 0) << n; at++; n += 8; } u32 v = hold & ((1u << k) - 1); hold >>= k; n -= k; return v; };
  struct Codes { u16 count[16]{}, sym[288]{}; void make(const u8* len, int k) { std::memset(count, 0, sizeof count); for (int i = 0; i < k; i++) count[len[i]]++; count[0] = 0; u16 o[16]{}; for (int i = 1; i < 15; i++) o[i + 1] = o[i] + count[i]; for (int i = 0; i < k; i++) if (len[i]) sym[o[len[i]]++] = u16(i); } };
  auto read = [&](const Codes& c) { int code = 0, first = 0, index = 0; for (int l = 1; l < 16; l++) { code |= int(bit(1)); int k = c.count[l]; if (code - k < first) return int(c.sym[index + code - first]); index += k; first = (first + k) << 1; code <<= 1; } return 256; };
  for (bool last = false; !last && at <= s.size() + 4;) {
    last = bit(1); u32 kind = bit(2);
    if (kind == 0) { hold = 0; at -= n / 8; n = 0; if (at + 4 > s.size()) break; size_t l = u8(s[at]) | u8(s[at + 1]) << 8; at += 4; l = std::min(l, s.size() - at); out.append(s.substr(at, l)); at += l; continue; }
    if (kind == 3) break;
    Codes lit, dist; u8 len[320]{};
    if (kind == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; lit.make(len, 288); for (int i = 0; i < 30; i++) len[i] = 5; dist.make(len, 30); }
    else {
      int nl = bit(5) + 257, nd = bit(5) + 1, nc = bit(4) + 4; static const u8 order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15}; u8 cl[19]{};
      for (int i = 0; i < nc; i++) cl[order[i]] = u8(bit(3)); Codes c; c.make(cl, 19);
      for (int i = 0; i < nl + nd;) { int v = read(c); if (v < 16) len[i++] = u8(v); else { u8 p = v == 16 && i ? len[i - 1] : 0; int r = v == 16 ? 3 + bit(2) : v == 17 ? 3 + bit(3) : 11 + bit(7); while (r-- && i < nl + nd) len[i++] = p; } }
      lit.make(len, nl); dist.make(len + nl, nd);
    }
    for (;;) {
      if (at > s.size() + 4 || out.size() > expected) return out; // damaged: it would go on forever
      int v = read(lit); if (v < 256) { out += char(v); continue; } if (v == 256 || v > 285) break;
      int l = LEN[v - 257] + bit(LENX[v - 257]), q = read(dist); if (q > 29) break; size_t d = DIST[q] + bit(DISTX[q]); if (d > out.size()) return out;
      for (int i = 0; i < l; i++) out += out[out.size() - d];
    }
  }
  return out;
}

string pngBytes(const Image& img) {
  string raw; raw.reserve(size_t(img.h) * (img.w * 4 + 1));
  for (int y = 0; y < img.h; y++) { raw += char(1); u32 before = 0; const u32* p = img.row(y); // each row as differences to the pixel on its left: much smaller
    for (int x = 0; x < img.w; x++) { u32 v = p[x], a = v >> 24; if (a && a < 255) { u32 q = a << 24; for (int c = 0; c < 3; c++) q |= std::min(255u, ((v >> (c * 8) & 255) * 255 + a / 2) / a) << (c * 8); v = q; } for (int c = 0; c < 4; c++) raw += char((v >> (c * 8)) - (before >> (c * 8))); before = v; } }
  string out = "\x89PNG\r\n\x1a\n";
  auto chunk = [&](string name, const string& body) { be(out, u32(body.size())); string all = name + body; out += all; be(out, crc32(all)); };
  string head; be(head, img.w); be(head, img.h); head += string("\x08\x06\0\0\0", 5);
  chunk("IHDR", head); chunk("IDAT", squeeze(raw)); chunk("IEND", ""); return out;
}
bool savePng(const Image& img, const string& path) { return files::write(path, pngBytes(img)); }
