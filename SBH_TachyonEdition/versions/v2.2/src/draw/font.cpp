#include "draw/font.h"
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"

bool Face::load(const string& file) {
  name = file; string d = files::data("fonts/" + file + ".font"); const char *p = d.data(), *end = p + d.size();
  if (d.size() < 40 || d.compare(0, 4, "SBHF")) { logLine("font missing: %s", file.c_str()); return false; }
  p += 4;
  auto take = [&](auto& v) { v = {}; if (p + sizeof v <= end) { std::memcpy(&v, p, sizeof v); p += sizeof v; } };
  for (float* v : {&em, &ascent, &descent, &gap, &xHeight, &capHeight, &underAt, &underWidth}) take(*v);
  u32 n = 0; take(n); glyphs.resize(n);
  for (auto& g : glyphs) { take(g.width); take(g.at); take(g.steps); for (auto& b : g.box) take(b); }
  quick.fill(-1); take(n); letters.resize(n);
  for (auto& [c, g] : letters) { take(c); take(g); if (c < quick.size()) quick[c] = i16(g); }
  take(n); pairs.reserve(n * 2); for (u32 i = 0; i < n; i++) { u32 k; float v; take(k); take(v); pairs[k] = v; }
  take(n); melts.resize(n * 4); for (auto& v : melts) take(v);
  take(n); digits.resize(n); for (auto& [a, b] : digits) { take(a); take(b); }
  take(n); steps.assign(p, std::min<size_t>(n, end - p)); return true;
}
int Face::find(u32 c) const {
  if (c < quick.size()) return quick[c];
  auto it = std::lower_bound(letters.begin(), letters.end(), std::pair<u32, u32>{c, 0}); return it != letters.end() && it->first == c ? int(it->second) : -1;
}
double Face::kern(int a, int b) const { if (pairs.empty()) return 0; auto it = pairs.find(u32(a) << 16 | u32(b)); return it == pairs.end() ? 0 : it->second; }
int Face::joined(int a, int b, int c) const {
  for (size_t i = 0; i < melts.size(); i += 4) if (int(melts[i]) == a && int(melts[i + 1]) == b && (melts[i + 2] == 0xffffffffu ? c == -1 : int(melts[i + 2]) == c)) return int(melts[i + 3]);
  return -1;
}
int Face::evenDigit(int g) const { for (auto& [a, b] : digits) if (int(a) == g) return int(b); return g; }
void Face::outline(int g, const Mat& m, Path& out) const {
  const Glyph& q = glyphs[g]; const char* p = steps.data() + q.at;
  auto point = [&] { i16 v[2]; std::memcpy(v, p, 4); p += 4; return m(v[0], -v[1]); };                 // fonts have y pointing up
  for (int i = 0; i < q.steps; i++) switch (*p++) {
    case 0: out.move(point()); break;
    case 1: out.line(point()); break;
    case 2: { Vec c = point(); Vec e = point(); out.quad(c, e); break; }
    default: out.close();
  }
}

namespace fonts {
static vector<std::unique_ptr<Face>> all;
static vector<const Face*> lists[int(Type::COUNT)];
const vector<const Face*>& list(Type t) { return lists[int(t)]; }
void load() {
  if (!all.empty()) return;
  auto face = [](const char* n) -> const Face* { for (auto& f : all) if (f->name == n) return f.get(); auto f = std::make_unique<Face>(); f->id = int(all.size()); if (!f->load(n)) return nullptr; all.push_back(std::move(f)); return all.back().get(); };
  auto set = [&](Type t, std::initializer_list<const char*> names) { for (auto n : names) if (auto* f = face(n)) lists[int(t)].push_back(f); };
  set(Type::Text, {"text", "math"}); set(Type::TextItalic, {"text-italic", "math"}); set(Type::TextBold, {"text-bold", "math"}); set(Type::TextBoldItalic, {"text-bolditalic", "math"});
  set(Type::Hand, {"hand", "text", "math"}); set(Type::HandBold, {"hand-bold", "text-bold", "math"}); set(Type::Scrawl, {"scrawl", "hand", "text", "math"});
  set(Type::Hud, {"hud", "text", "math"}); set(Type::HudBold, {"hud-bold", "text-bold", "math"});
  set(Type::Mono, {"mono-400", "text", "math"}); set(Type::MonoSemi, {"mono-600", "text", "math"}); set(Type::MonoBold, {"mono-700", "text-bold", "math"});
  set(Type::Title, {"title-700", "text-bolditalic", "math"}); set(Type::TitleBlack, {"title-900", "text-bolditalic", "math"}); set(Type::TitleMedium, {"title-500", "text-bolditalic", "math"});
}
void shape(const Font& f, std::string_view text, double spacing, Line& out) {
  out.letters.clear(); double x = 0; auto& faces = lists[int(f.type)]; if (faces.empty()) { out.width = 0; return; }
  const Face* last = nullptr; int lastG = -1;
  for (size_t i = 0; i < text.size();) {
    u32 c = utf8Next(text, i); if (c < 32 || c == 0x200b || c == 0xfe0e || c == 0xfe0f) { if (c != '\t') { lastG = -1; continue; } c = 32; }
    const Face* face = faces[0]; int g = -1;
    for (auto* q : faces) if ((g = q->find(c)) >= 0) { face = q; break; }
    if (g < 0) g = 0;
    if (f.evenDigits && c >= '0' && c <= '9') g = face->evenDigit(g);
    double k = f.size / face->em;
    if (last == face && lastG >= 0) {
      if (int m = spacing ? -1 : face->joined(lastG, g, -1); m >= 0) { auto& p = out.letters.back(); x = p.x; g = m; out.letters.pop_back(); }
      else x += face->kern(lastG, g) * k;
    }
    out.letters.push_back({face, g, x}); x += face->glyphs[g].width * k + spacing; last = face; lastG = g;
  }
  out.width = x;
}
double width(const Font& f, std::string_view t, double spacing) { static thread_local Line l; shape(f, t, spacing, l); return l.width; }
Height natural(const Font& f) { auto* a = lists[int(f.type)][0]; double k = f.size / a->em; return {a->ascent * k, a->descent * k, a->gap * k}; }
Height square(const Font& f) { auto* a = lists[int(f.type)][0]; double k = f.size / (a->ascent + a->descent); return {a->ascent * k, a->descent * k}; }
}
