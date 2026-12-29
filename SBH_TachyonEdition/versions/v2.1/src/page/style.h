// The style sheet: data/pages/style.css says how everything in the menus looks, in the same language web pages use (CSS).
// This file knows the part of that language our pages need. A rule is a selector ("every .btn inside a .panel") and a list
// of settings. For every element, all rules that fit are laid on top of each other, and the result is a Style.
#pragma once
#include "core/json.h"
#include "draw/canvas.h"

namespace page {
struct Node;

// A length: pixels plus a share of something ("calc(100% - 20px)"), or a formula with min and max in it
struct Len {
  enum Kind : u8 { Auto, Set, Formula, Least, Most, Fit } kind = Auto; float px = 0, part = 0; int formula = -1; // Least, Most: as narrow or as wide as what is inside
  static Len of(double px) { Len l; l.kind = Set; l.px = float(px); return l; }
  bool isAuto() const { return kind == Auto; } bool given() const { return kind == Set || kind == Formula; } bool needsBase() const { return kind == Formula || part != 0; }
  double at(double base) const; bool operator==(const Len&) const = default;
};
struct Sides { Len t = Len::of(0), r = Len::of(0), b = Len::of(0), l = Len::of(0); bool operator==(const Sides&) const = default; };

enum class Show : u8 { None, Block, Inline, InlineBlock, Flex, InlineFlex, Grid, InlineGrid, Contents, Table, Row, Cell, RowGroup, ListItem };
enum class Pos : u8 { Normal, Relative, Absolute, Fixed, Sticky };
enum class Lay : u8 { Auto, Start, Center, End, Stretch, Baseline, Between, Around };
enum class Flow : u8 { Visible, Hidden, Auto };
enum class Wrap : u8 { Normal, No, Pre, PreWrap };

struct Step { double at = 0; bool px = false, placed = false; Rgb c; double a = 1; bool current = false; bool operator==(const Step&) const = default; };        // one colour of a gradient
struct Layer { enum Kind : u8 { Colour, Straight, Round, Turning, Picture } kind = Colour; bool repeats = false, circle = false, local = false, middle = false; double angle = 180, cx = 0.5, cy = 0.5, rx = 0, ry = 0, tileW = 0, tileH = 0, atX = 0, atY = 0; string spin, picture; vector<Step> steps; bool operator==(const Layer&) const = default; };
struct Shade { double x = 0, y = 0, blur = 0, grow = 0; bool inside = false; Ink ink; bool current = false; bool operator==(const Shade& o) const { return x == o.x && y == o.y && blur == o.blur && grow == o.grow && inside == o.inside && ink.c == o.ink.c && ink.a == o.ink.a; } };
struct Edge { double w = 0; bool none = true; u8 dash = 0; Rgb c; double a = 1; bool current = true; bool operator==(const Edge&) const = default; };                // dash: 0 solid, 1 dashed, 2 dotted
struct Move { char what = 'n'; Len x, y; double v = 0, w = 0; bool operator==(const Move&) const = default; };                                                   // t: translate, r: rotate, s: scale, k: skew
struct Track { Len least, most; double share = 0; bool operator==(const Track&) const = default; };                                                              // one column or row of a grid; share: its part of what is left (fr)
struct Tracks { vector<Track> list; bool fill = false, fit = false; Track each; vector<Track> before; bool operator==(const Tracks&) const = default; };                 // fill, fit: as many of `each` as there is room for
struct Span { int from = 0, to = 0, span = 1; string name; bool operator==(const Span&) const = default; };
struct Glide { string what; double time = 0, delay = 0; double curve[4] = {0.25, 0.1, 0.25, 1}; };                                                                 // a change that takes a while (transition)
struct Play { string name; double time = 0, delay = 0; bool forever = false, forwards = false, backwards = false; int count = 1; double curve[4] = {0.25, 0.1, 0.25, 1}; }; // an animation

struct Style {
  // handed down from parent to child
  Rgb color; double alpha = 1; string family; double size = 14; int weight = 400; bool italic = false; double spacing = 0, wordSpace = 0, zoom = 1; double lineK = 0, linePx = -1; Align align = Align::Left; bool evenly = false; bool caps = false, lower = false, smallCaps = false; Wrap wrap = Wrap::Normal; bool anywhere = false; bool visible = true; bool touchable = true; bool evenDigits = false; bool sideways = false; vector<Shade> letterShade; bool bullets = true; string cursor;
  std::shared_ptr<const std::unordered_map<string, string>> vars; double strokeW = -1; string stroke, fillInk, strokeDash, strokeCap, strokeJoin, anchor;
  // its own
  Show show = Show::Inline; Pos pos = Pos::Normal; Len w, h, minW, minH, maxW, maxH; Sides margin, pad; Edge edge[4]; double round[4] = {}; double roundY[4] = {}; bool roundPart[4] = {}; Len inset[4]; int z = 0; bool zSet = false;
  bool column = false, wraps = false, reverse = false; double grow = 0, shrink = 1; Len basis; Lay justify = Lay::Auto, alignItems = Lay::Stretch, alignContent = Lay::Auto, alignSelf = Lay::Auto, justifySelf = Lay::Auto, justifyItems = Lay::Stretch; double gapX = 0, gapY = 0; int order = 0; bool contentBox = false;
  Tracks cols, rows; vector<Track> autoRow, autoCol; bool flowCols = false; vector<vector<string>> areas; Span col, row; string area;
  Flow overX = Flow::Visible, overY = Flow::Visible; bool noBar = false; double opacity = 1; vector<Move> moves; bool moved = false; Len originX, originY; vector<Layer> back; u8 backClip = 0; vector<Shade> shades; vector<Shade> drop; Edge outline; double outlineOff = 0; string mask; bool ringMask = false; vector<std::pair<Len, Len>> cut; bool cutSet = false; // backClip: 0 border, 1 padding, 2 content, 3 the letters
  double up = 0; u8 upTo = 0; u8 line = 0; bool lineDashed = false; Ink lineInk; bool lineCurrent = true; double lineW = 0, lineOff = 2; string content; bool contentSet = false; vector<string> countUp, countNew; vector<Glide> glides; vector<Play> plays; bool collapse = false, ellipsis = false, own = false; Font font; // up, upTo: vertical-align. line: 1 under, 2 through
  bool placed() const { return pos != Pos::Normal; } bool flex() const { return show == Show::Flex || show == Show::InlineFlex; } bool grid() const { return show == Show::Grid || show == Show::InlineGrid; } bool inlineLevel() const { return show == Show::Inline || show == Show::InlineBlock || show == Show::InlineFlex || show == Show::InlineGrid; } bool scrolls() const { return overX == Flow::Auto || overY == Flow::Auto; } bool out() const { return pos == Pos::Absolute || pos == Pos::Fixed; }
  bool context() const { return (zSet && pos != Pos::Normal) || opacity < 1 || moved || pos == Pos::Fixed || own; } // painted as one piece, nothing from outside in between
};
using StylePtr = std::shared_ptr<const Style>;

struct View { double w = 1280, h = 720; bool coarse = false; double st = 0, sb = 0, sl = 0, sr = 0, scale = 1; }; // the screen; coarse: played with fingers; the rest: how much a phone's rounded corners take away; scale: real pixels for each of ours
extern View view;

namespace sheet {
void load(const string& css);
void refresh();                                                    // the screen or a colour changed: works out again which rules count
StylePtr of(Node& n, const StylePtr& parent, const char* pseudo);   // pseudo: "before", "after" or nullptr. null: no such thing here
StylePtr plain(const StylePtr& up);                                 // nothing of its own, only what is handed down
struct Frame { double at; double opacity = -1; bool moves = false, shade = false; vector<Move> move; vector<Shade> shades; double spin = -1; bool curved = false; double curve[4]; }; // one moment of an animation
const vector<Frame>* frames(const string& name, const StylePtr& of);
string value(const Style& s, const string& name);                   // a variable: value(s, "--psi-0")
bool colour(const string& text, Rgb& c, double& a);
bool fits(Node& n, const string& selector);                         // does it match? For finding elements
}
Mat movesOf(const vector<Move>& m, double w, double h); double curveAt(const double c[4], double t);
}
