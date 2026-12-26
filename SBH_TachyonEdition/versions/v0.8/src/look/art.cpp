#include "look/art.h"
#include "core/files.h"
#include "core/log.h"
#include "draw/soft.h"
#include "look/palette.h"

namespace art {
static std::unordered_map<string, std::unique_ptr<Drawing>> all;

namespace {
struct Reader { const char *p, *end;
  bool line(std::string_view& out) { if (p >= end) return false; const char* e = static_cast<const char*>(std::memchr(p, '\n', end - p)); if (!e) e = end; out = {p, size_t(e - p)}; p = e + 1; return true; } };
// reads all numbers of a line. Only the simple forms that the exporter writes, which makes it a good deal faster than strtod
void numbers(std::string_view s, vector<float>& out) {
  for (size_t i = 0; i < s.size();) {
    if (s[i] == ' ') { i++; continue; }
    bool neg = s[i] == '-'; i += neg; double v = 0, k = 1; bool dot = false; size_t at = i;
    for (; i < s.size() && s[i] != ' '; i++) { if (s[i] == '.') { dot = true; continue; } if (s[i] < '0' || s[i] > '9') return; v = v * 10 + (s[i] - '0'); if (dot) k *= 0.1; }
    if (i == at) return;
    out.push_back(float((neg ? -v : v) * k));
  }
}
void read(Reader& r, Drawing& d) {
  std::string_view l;
  for (;;) {
    const char* before = r.p; if (!r.line(l)) return;
    if (l.empty()) continue;
    if (l[0] == '=') { r.p = before; return; }                   // the next drawing begins
    if (l[0] == '.') return;                                     // the end of a picture inside the picture
    std::string_view rest = l.size() > 2 ? l.substr(2) : std::string_view();
    d.ops.push_back(u8(l[0]));
    switch (l[0]) {
      case 't': { size_t a = rest.find(' '), b = rest.find(' ', a + 1); numbers(rest.substr(0, b), d.nums); d.words.emplace_back(rest.substr(b + 1)); break; }
      case 'N': { size_t a = rest.find(' '); numbers(rest.substr(0, a), d.nums); d.words.emplace_back(rest.substr(a + 1)); break; }
      case 'F': case 'G':                                         // a colour, or L / R for a gradient
        if (rest[0] == 'L' || rest[0] == 'R') { d.ops.back() = u8(rest[0] == 'L' ? (l[0] == 'F' ? 1 : 2) : (l[0] == 'F' ? 3 : 4)); rest = rest.substr(2); }
        numbers(rest, d.nums); break;
      case 'i': { size_t at = d.nums.size(); numbers(rest, d.nums); int n = int(d.nums[at]), w = int(d.nums[at + n + 1]), h = int(d.nums[at + n + 2]); auto q = std::make_unique<Drawing>(); read(r, *q); d.inner.push_back({w << 16 | h, std::move(q)}); break; }
      default: numbers(rest, d.nums);
    }
  }
}
}
bool load(const string& file, const string& prefix) {
  string text = files::data(file); if (text.empty()) return false;
  Reader r{text.data(), text.data() + text.size()}; std::string_view l; int n = 0;
  while (r.line(l)) if (!l.empty() && l[0] == '=') {
    // "= name part" or "= name part number"
    std::string_view s = l.substr(2); size_t a = s.find(' '), b = a == s.npos ? s.npos : s.find(' ', a + 1); auto d = std::make_unique<Drawing>();
    if (b != s.npos) { vector<float> v; numbers(s.substr(b + 1), v); if (!v.empty()) d->extra = v[0]; }
    read(r, *d); all[prefix + ":" + string(s.substr(0, b))] = std::move(d); n++;
  }
  logLine("%s: %d drawings", file.c_str(), n); return n > 0;
}
const Drawing* find(const string& k) { auto it = all.find(k); return it == all.end() ? nullptr : it->second.get(); }

void Drawing::draw(Canvas& c, const u8 tones[3], double sharp) const {
  const float* n = nums.data(); size_t word = 0, pic = 0; const Mat start = c.m;
  auto next = [&] { return double(*n++); };
  auto colour = [&]() -> Ink { int j = int(next()); double k = next(); Rgb rest{next(), next(), next()}; double a = next(); if (j < 0) return {rest, a}; Rgb p = PAL[j < 3 ? tones[j] : j]; return {{clamp(p.r * k + rest.r, 0, 255), clamp(p.g * k + rest.g, 0, 255), clamp(p.b * k + rest.b, 0, 255)}, a}; };
  auto blend = [&](bool round) { Gradient g; g.round = round; if (round) { g.x0 = next(); g.y0 = next(); g.r0 = next(); g.x1 = next(); g.y1 = next(); g.r1 = next(); } else { g.x0 = next(); g.y0 = next(); g.x1 = next(); g.y1 = next(); } int k = int(next()); while (k--) { double at = next(); g.stops.push_back({at, colour()}); } return c.gradient(std::move(g)); };
  for (u8 op : ops) switch (op) {
    case 's': c.save(); break;
    case 'r': c.restore(); break;
    case 'T': { double x = next(); c.translate(x, next()); break; }
    case 'R': c.rotate(next()); break;
    case 'S': { double x = next(); c.scale(x, next()); break; }
    case 'X': { Mat q{next(), next(), next(), next(), next(), next()}; c.m = c.m * q; break; }
    case 'Y': { Mat q{next(), next(), next(), next(), next(), next()}; c.m = start * q; break; }
    case 'b': c.beginPath(); break;
    case 'z': c.closePath(); break;
    case 'm': { double x = next(); c.moveTo(x, next()); break; }
    case 'l': { double x = next(); c.lineTo(x, next()); break; }
    case 'q': { double a = next(), b = next(), x = next(); c.quadraticCurveTo(a, b, x, next()); break; }
    case 'c': { double a = next(), b = next(), d = next(), e = next(), x = next(); c.bezierCurveTo(a, b, d, e, x, next()); break; }
    case 'a': { double x = next(), y = next(), r = next(), f = next(), t = next(); c.arc(x, y, r, f, t, next() != 0); break; }
    case 'e': { double x = next(), y = next(), a = next(), b = next(), q = next(), f = next(), t = next(); c.ellipse(x, y, a, b, q, f, t, next() != 0); break; }
    case 'k': { double x = next(), y = next(), w = next(); c.rect(x, y, w, next()); break; }
    case 'K': { double x = next(), y = next(), w = next(), h = next(), a = next(), b = next(), d = next(); c.roundRect(x, y, w, h, a, b, d, next()); break; }
    case 'h': { double x = next(), y = next(), w = next(); c.fillRect(x, y, w, next()); break; }
    case 'f': c.fill(next() != 0); break;
    case 'o': c.stroke(); break;
    case 'p': c.clip(next() != 0); break;
    case 'D': { int k = int(next()); c.dash.n = 0; while (k--) { double v = next(); if (c.dash.n < 6) c.dash.len[c.dash.n++] = v; } break; }
    case 'F': c.fillStyle = colour(); break;
    case 'G': c.strokeStyle = colour(); break;
    case 1: c.fillStyle = blend(false); break;
    case 2: c.strokeStyle = blend(false); break;
    case 3: c.fillStyle = blend(true); break;
    case 4: c.strokeStyle = blend(true); break;
    case 'w': c.lineWidth = next(); break;
    case 'A': c.alpha = next(); break;
    case 'B': c.blend = Blend(int(next())); break;
    case 'C': c.cap = Cap(int(next())); break;
    case 'J': c.join = Join(int(next())); break;
    case 'N': { double size = next(); const string& f = words[word++]; c.font = {f == "Qhud" ? Type::HudBold : f == "Qhand" ? Type::HandBold : f == "Qmono" ? Type::MonoSemi : Type::TextBold, size}; break; }
    case 'H': c.align = Align(int(next())); break;
    case 'V': c.base = Base(int(next())); break;
    case 'U': c.shadowBlur = next(); break;
    case 'W': c.shadowInk = colour(); break;
    case 't': { double x = next(), y = next(); c.fillText(words[word++], x, y); break; }
    case 'i': {                                                   // a picture made for this one: paint it on its own, then put it in
      int k = int(next()); double a[8]{}; for (int i = 0; i < k; i++) a[i] = next(); double w = next(), h = next(); auto& in = inner[pic++].second;
      double s = c.m.scale() * (k == 2 ? 1 : k == 4 ? a[2] / w : a[6] / a[2]) * sharp; s = clamp(s, 0.25, 4);
      SoftCanvas q(int(std::ceil(w * s)), int(std::ceil(h * s))); q.scale(q.width / w, q.height / h); in->draw(q, tones, 1); Sprite p; p.img = std::move(q.img); double sx = p.img.w / w, sy = p.img.h / h;
      if (k == 2) c.drawImage(p, a[0], a[1], w, h); else if (k == 4) c.drawImage(p, a[0], a[1], a[2], a[3]); else c.drawImage(p, a[0] * sx, a[1] * sy, a[2] * sx, a[3] * sy, a[4], a[5], a[6], a[7]);
      break;
    }
    default: break;
  }
}
}
