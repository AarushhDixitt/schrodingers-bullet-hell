// The pages as a tree: a page holds panels, a panel holds rows, a row holds buttons, and so on. A Node is one of them, or a
// piece of text. They come from the files in data/pages, or are put together in the code with el().
#pragma once
#include "page/style.h"

namespace page {
struct Svg;
struct Bit { double x = 0, y = 0, w = 0; string text; double k = 1; };                 // a piece of text on one line. y: the line the letters stand on. k: smaller or larger than usual
struct Box { double x = 0, y = 0, w = 0, h = 0; bool first = true, last = true; };     // the frame of something that runs through several lines
struct Glided { string what; double from = 0, start = 0, time = 0; double curve[4]; Rgb c; double a = 0; vector<Move> moves; };

struct Node {
  string tag, id, text, inlineStyle; vector<string> classes; vector<std::pair<string, string>> attrs; vector<std::unique_ptr<Node>> kids; Node* parent = nullptr;
  std::unique_ptr<Node> before, after; vector<Node*> flow;                              // flow: what is really laid out inside: ::before, the visible children, ::after
  StylePtr style; Show show = Show::None; bool shown = false;                            // shown: it and everything around it is on the screen

  // what happens to it
  std::function<void()> click; std::function<void()> input; std::function<void(bool)> hovered; std::function<void(Canvas&, double, double)> paint; std::function<bool(const string&)> key; std::function<void(double, double, int)> drag; // input: its value changed. paint: a picture of its own. drag: x, y inside it and 0 down, 1 move, 2 up
  bool hover = false, pressed = false, focus = false, focusShown = false, checked = false; double value = 0, least = 0, most = 100, step = 1; string typed; size_t caret = 0; bool alive = false; // alive: its picture changes all the time

  // where it is. x, y: from the corner of the box around it (its parent in the layout), w and h with border and padding
  double x = 0, y = 0, w = 0, h = 0, scrollX = 0, scrollY = 0, insideW = 0, insideH = 0, baseline = -1, marginT = 0, marginB = 0, barW = 0, barH = 0, padL = 0, padT = 0, padR = 0, padB = 0; Node* around = nullptr; Mat inM; double seenWin[4] = {-1e9, -1e9, 1e9, 1e9}; bool seenCut = false; vector<Bit> bits; vector<Box> boxes; // around: what x and y count from. inM, seenWin: where its inside was last painted, and through which window
  double mostW = -1, leastW = -1; double gotW = -1, gotH = -1, forW = -1, forH = -1; int pass = 0, sizePass = 0; std::shared_ptr<Svg> svg; vector<Glided> glides; double playing = -1; string played; double glideW = 0, scrollTo = -1, scrollSpeed = 0;

  bool isText() const { return tag.empty(); } bool has(std::string_view c) const { for (auto& k : classes) if (k == c) return true; return false; }
  const string* attr(std::string_view name) const { for (auto& a : attrs) if (a.first == name) return &a.second; return nullptr; } string get(std::string_view name) const { auto* a = attr(name); return a ? *a : ""; }
  Node& set(const string& name, const string& value = ""); Node& drop(const string& name); Node& cls(const string& c, bool on = true); Node& look(const string& css); Node& look(const string& name, const string& value);
  bool hidden() const { return attr("hidden") != nullptr; } Node& hide(bool h = true) { if (h != hidden()) h ? set("hidden") : drop("hidden"); return *this; }
  Node& clear(); Node& add(std::unique_ptr<Node> n); Node& html(const string& markup); Node& say(const string& words); string words() const; // say: plain text, nothing in it means anything
  Node* find(const string& selector); vector<Node*> all(const string& selector); Node* closest(const string& selector); int place() const; void remove();
  Node& on(std::function<void()> f) { click = std::move(f); return *this; }
};
using Made = std::unique_ptr<Node>;
Made el(const string& tag, const string& cls = "", const string& markup = "");      // el("p", "note", "Hello <b>cat</b>")
vector<Made> parse(const string& markup);
void touch(bool sizes = true);                                                        // something changed: look at the styles again
string safe(const string& words);                                                    // words that may hold < or &, made ready for markup
}
