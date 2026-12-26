#include "sound/score.h"
#include "core/files.h"
#include "core/log.h"
#include "core/text.h"
#include "sound/orchestra.h"
#include <map>

namespace {
const std::map<string, vector<int>> CHORDS = {{"", {0, 4, 7}}, {"m", {0, 3, 7}}, {"dim", {0, 3, 6}}, {"sus4", {0, 5, 7}}, {"maj7", {0, 4, 7, 11}}, {"7", {0, 4, 7, 10}}, {"m7", {0, 3, 7, 10}}, {"7sus4", {0, 5, 7, 10}}, {"add9", {0, 4, 7, 14}}, {"m6", {0, 3, 7, 9}}, {"6", {0, 4, 7, 9}}, {"5", {0, 7}}, {"sus2", {0, 2, 7}}, {"aug", {0, 4, 8}}, {"dim7", {0, 3, 6, 9}}, {"m7b5", {0, 3, 6, 10}}, {"madd9", {0, 3, 7, 14}}};
const std::map<string, vector<int>> SCALES = {{"minor", {0, 2, 3, 5, 7, 8, 10}}, {"dorian", {0, 2, 3, 5, 7, 9, 10}}, {"phrygian", {0, 1, 3, 5, 7, 8, 10}}, {"harm", {0, 2, 3, 5, 7, 8, 11}}, {"lydian", {0, 2, 4, 6, 7, 9, 11}}};
int wrap12(int n) { return (n % 12 + 12) % 12; }
int above(int pitch, int lowest) { return lowest + wrap12(pitch - lowest); }          // that note, in the first octave from `lowest` up
int pitch(const string& s, size_t& i, bool octave = true) {                                                // "F#", "Bb3": reads on from i. Without an octave: 0 to 11
  static const int NOTE[] = {9, 11, 0, 2, 4, 5, 7}; if (i >= s.size() || s[i] < 'A' || s[i] > 'G') { i = s.size(); return 0; } int n = NOTE[s[i++] - 'A']; if (i < s.size() && s[i] == '#') { n++; i++; } else if (i < s.size() && s[i] == 'b') { n--; i++; }
  if (octave && i < s.size() && (isdigit(u8(s[i])) || (s[i] == '-' && i + 1 < s.size()))) { int sign = 1; if (s[i] == '-') { sign = -1; i++; } n += 12 * (sign * (s[i++] - '0') + 1); } return n;
}
vector<string> words(const string& s) { vector<string> out; for (auto& w : split(replaceAll(s, "\n", " "), ' ')) if (!w.empty()) out.push_back(w); return out; }

struct Chord { int at, len, root, bass; vector<int> tones; };
struct Tune { int at, deg, len, gap; };
const vector<Tune>& tune() { static const vector<Tune> T = [] { vector<Tune> t; const Json j = files::json("sound/orchestra.json"); for (auto& n : j["tune"]) t.push_back({n[0].whole(), n[1].whole(), n[2].whole(), n[3].whole()}); return t; }(); return T; }

struct Writer {                                                                        // turns one section into notes
  Score& S; Section& sec; const vector<int>& scale; vector<Chord> chords; vector<std::pair<string, int>> list; const Json* o = nullptr; Strike base; int place = 0; string where;

  int degree(int d) const { int k = (d % 7 + 7) % 7; return S.root + scale[size_t(k)] + 12 * int(std::floor(d / 7.0)); }
  const Chord& chord(int k) const { for (auto& c : chords) if (k >= c.at && k < c.at + c.len) return c; return chords.back(); }
  void readChords(const string& text) {
    int b = 0; for (auto& bar : split(text, '|')) {
      auto cs = words(bar); int len = S.bar / std::max(1, int(cs.size())), i = 0; for (auto& c : cs) {
        int at = b * S.bar + i++ * len; if (c == "%") { chords.back().len += len; continue; } size_t p = 0; int root = wrap12(pitch(c, p, false)); size_t slash = c.find('/'); string kind = c.substr(p, slash == string::npos ? string::npos : slash - p); auto it = CHORDS.find(kind); if (it == CHORDS.end()) { logLine("%s: chord %s?", where.c_str(), c.c_str()); it = CHORDS.begin(); }
        int bass = root; if (slash != string::npos) { size_t q = slash + 1; bass = wrap12(pitch(c, q, false)); } chords.push_back({at, len, root, bass, it->second});
      } b++;
    }
    sec.len = b * S.bar; sec.at.resize(size_t(sec.len));
  }
  Strike* put(int k, const string& name, double note, double len) {
    if (k >= sec.len || k < 0) return nullptr; Strike n = base; size_t dot = name.find('.'); n.who = orchestra::find(name.substr(0, dot)); if (dot != string::npos) n.what = name.substr(dot + 1); n.note = float(note); n.len = float(least(len, sec.len - k)); if (n.who < 0) return nullptr; if (std::find(S.players.begin(), S.players.end(), n.who) == S.players.end()) S.players.push_back(n.who);
    sec.at[size_t(k)].push_back(std::move(n)); return &sec.at[size_t(k)].back();
  }
  double opt(const char* name, double otherwise) const { return (*o)[name].num(otherwise); }
  void melody(const string& text) {
    int k = 0, late = int(opt("late", 0)), up = int(opt("o", 0)), plus = int(opt("plus", 0)); double was = 0, stretch = opt("len", 1);
    for (auto& w : words(text)) {
      if (w == "|") { if (k % S.bar) logLine("%s: a bar ends at step %d", where.c_str(), k); continue; }
      size_t colon = w.find(':'); int len = atoi(w.c_str() + colon + 1); bool accent = w.back() == '!'; vector<double> notes; string names = w.substr(0, colon);
      if (names != "r") for (auto& n : split(names, '+')) { if (isdigit(u8(n[0])) || n[0] == '-') { int d = atoi(n.c_str()); notes.push_back(degree(d - 1) + up); if (plus) notes.push_back(degree(d - 1 + plus) + up); } else { size_t i = 0; notes.push_back(pitch(n, i) + up); } }
      for (double n : notes) for (auto& l : list) if (Strike* e = put(k + late, l.first, n, len * stretch)) { e->from = float(was); if (accent) e->v = float(least(1, base.v * 1.25)); }
      was = notes.empty() ? 0 : notes[0]; k += len;
    }
  }
  void theme() {
    bool second = (*o)["second"].yes(); int late = int(opt("late", 0)); double up = opt("o", 0);
    for (auto& t : tune()) { int n = t.deg; if (second) { if (!t.gap) continue; n += t.gap + (degree(t.deg + t.gap) - degree(t.deg) == 1); } for (auto& l : list) put(t.at + late, l.first, degree(n) + up, t.len); } // the two voices are never a semitone apart
  }
  // A chord for several instruments: the voicing that moves least from the chord before, has every note of the chord, and isn't muddy at the bottom.
  void chordsFor(bool struck, const string& text) {
    vector<string> seats; for (auto& [n, k] : list) for (int i = 0; i < k; i++) seats.push_back(n); size_t N = seats.size(); int lo = int(opt("lo", 48)), hi = int(opt("hi", 76)); double fixed = opt("len", 0); vector<int> last; struct Held { int step = -1; size_t i = 0; }; vector<Held> held(N); string beats; for (char c : text) if (c != ' ' && c != '|') beats += c;
    for (auto& c : chords) {
      vector<int> tones, can, best, v; for (int t : c.tones) tones.push_back((c.root + t) % 12); for (int m = lo; m <= hi; m++) if (std::find(tones.begin(), tones.end(), m % 12) != tones.end()) can.push_back(m); double cost = 1e9;
      auto judge = [&] {
        double x = 0; for (int t : tones) { bool there = false; for (int m : v) there |= m % 12 == t; x += there ? 0 : 9; } for (size_t j = 1; j < v.size(); j++) { int g = v[j] - v[j - 1]; if (g < 3 || (v[j] < 55 && g < 5)) x += 5; if (g > 12) x += 4; }
        if (tones.size() > 3 && v[0] % 12 != tones[0] && v[0] % 12 == tones[3]) x += 8; // a seventh at the bottom growls
        double sum = 0; if (!last.empty()) for (size_t j = 0; j < v.size(); j++) sum += std::abs(v[j] - last[j]); else { for (int m : v) sum += m; sum = std::abs(sum / double(v.size()) - (lo + hi) / 2.0); } if ((x += sum) < cost) { cost = x; best = v; }
      };
      auto go = [&](auto& self, size_t from) -> void { if (v.size() == N) { judge(); return; } for (size_t j = from; j < can.size(); j++) { v.push_back(can[j]); self(self, j + 1); v.pop_back(); } }; go(go, 0); if (best.empty()) { logLine("%s: no room for a chord", where.c_str()); continue; } last = best;
      if (struck) { for (int k = c.at; k < c.at + c.len; k++) { char ch = beats[size_t(k) % beats.size()]; if (ch != '.') for (size_t j = 0; j < N; j++) if (Strike* e = put(k, seats[j], best[N - 1 - j], fixed ? fixed : 1)) e->v = float(base.v * (ch == 'x' ? 1 : (ch - '0') / 9.0)); } continue; }
      for (size_t j = 0; j < N; j++) {
        int m = best[N - 1 - j]; if (held[j].step >= 0 && !fixed) { Strike& h = sec.at[size_t(held[j].step)][held[j].i]; if (h.note == float(m) && h.len + float(c.len) <= float(2 * S.bar)) { h.len += float(c.len); continue; } } // the same note goes on
        if (put(c.at, seats[j], m, c.len * (fixed ? fixed : 1))) held[j] = {c.at, sec.at[size_t(c.at)].size() - 1};
      }
    }
  }
  void pattern(const string& kind, const string& text) {
    string p; for (char c : text) if (c != ' ' && c != '|') p += c; if (p.empty()) return; const bool bass = kind == "bass", hit = kind == "hit", dice = kind == "dice"; int lo = int(opt("lo", bass ? 28 : 48)); double fixed = opt("len", 0);
    for (int k = 0; k < sec.len; k++) {
      char ch = p[size_t(k) % p.size()]; if (ch == '.') continue; double hard = ch == 'x' ? 1 : isdigit(u8(ch)) ? (ch - '0') / 9.0 : 1; if (hit) { for (auto& l : list) if (Strike* e = put(k, l.first, 0, 1)) e->v = float(base.v * hard); continue; }
      const Chord& c = chord(k); double len = fixed ? fixed : bass ? 3 : 1; int end = c.at + c.len - k; if (ch == '=') { len = 1; while (len < end && p[size_t(k + int(len)) % p.size()] == '.') len++; } len = least(len, end + 0.5); // rings no further than its chord
      int N = std::min(int(opt("n", 3)), int(c.tones.size())), low = above(c.root, lo); auto tone = [&](int n) { return low + c.tones[size_t(n % N)] + 12 * (n / N); }; int n = isdigit(u8(ch)) ? ch - '0' : isalpha(u8(ch)) ? std::tolower(ch) - 'a' + 10 : 0;
      for (auto& l : list) if (Strike* e = put(k, l.first, bass ? above(c.bass, lo) : dice ? 0 : tone(n), len)) { if (bass && ch != '0') e->v = float(base.v * hard); if (dice) { e->dice = true; for (int i = 0; i < 6; i++) e->six[i] = float(tone(i)); } }
    }
  }
  void part(const Json& p) {
    static const Json none = Json::object(); string kind = p[0].text(); o = p.size() > 3 ? &p[3] : &none; where = S.id + ", " + sec.name + ", part " + std::to_string(++place); list.clear(); for (auto& w : words(p[1].text())) { auto x = split(w, ':'); list.emplace_back(x[0], x.size() > 1 ? std::max(1, atoi(x[1].c_str())) : 1); }
    base = {}; base.v = float(opt("v", 0.5)); base.at = u8(opt("at", 1)); base.to = u8(opt("to", 9)); base.cats = u8(opt("q", 0)); base.attack = float(opt("a", -1)); base.swell = float(opt("cr", -1)); base.big = (*o)["x"].yes();
    if (kind == "mel") melody(p[2].text()); else if (kind == "theme") theme(); else if (kind == "pad" || kind == "comp") chordsFor(kind == "comp", p[2].text()); else pattern(kind, p[2].text());
  }
};
}

std::shared_ptr<Score> scores::read(const string& id) {
  const Json j = files::json("sound/scores/" + replaceAll(id, ":", "-") + ".json"); if (!j["sec"].size()) return nullptr; auto S = std::make_shared<Score>(); S->id = id; S->bpm = j["bpm"].num(90); S->swing = j["swing"].num(); S->div = j["div"].whole(4); S->bar = j["bar"].whole(16); S->root = j["root"].whole(45); S->loop = j["loop"].whole();
  auto it = SCALES.find(j["scale"].text()); const vector<int>& scale = it == SCALES.end() ? SCALES.at("minor") : it->second; auto& names = j["sec"].keys(); S->sections.resize(names.size());
  for (size_t i = 0; i < names.size(); i++) { const Json& J = j["sec"][names[i]]; Section& sec = S->sections[i]; sec.name = names[i]; Writer w{*S, sec, scale, {}, {}, nullptr, {}, 0, S->id + ", " + sec.name}; w.readChords(J["ch"].text()); for (auto& p : J["p"]) w.part(p); }
  for (auto& f : j["form"]) for (size_t i = 0; i < names.size(); i++) if (names[i] == f.text()) S->form.push_back(int(i));
  for (int ph = 1; ph < 4; ph++) { string k = std::to_string(ph); S->lift[ph] = j["lift"][k].whole(); if (j["jump"].has(k)) for (size_t i = 0; i < S->form.size(); i++) if (names[size_t(S->form[i])] == j["jump"][k].text()) { S->jump[ph] = int(i); break; } }
  return S;
}
