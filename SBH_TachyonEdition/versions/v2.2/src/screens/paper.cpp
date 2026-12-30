// One page about the run that just ended, as a paper: what was done, what came out, and what Reviewer 2 thinks of it.
#include "look/cats.h"
#include "meta/paper.h"
#include "screens/screens.h"

namespace screens::sheet {
static string styled(const string& s) { // *italic* and **bold**
  string out; bool bold = false, slant = false; for (size_t i = 0; i < s.size(); i++) if (s[i] != '*') out += s[i] == '<' ? "&lt;" : s[i] == '&' ? "&amp;" : string(1, s[i]); else if (i + 1 < s.size() && s[i + 1] == '*') { out += bold ? "</b>" : "<b>"; bold = !bold; i++; } else { out += slant ? "</i>" : "<i>"; slant = !slant; } return out;
}
static void fill() {
  auto& P = paper::sheet; need("s1-id").say(P.number); need("s1-title").say(P.title); string by; auto& A = P.authors; for (size_t i = 0; i < A.size(); i++) by += (i ? i + 1 == A.size() ? " and " : ", " : "") + safe(A[i]) + (i ? "" : "<sup>1</sup>"); if (A.size() > 1) by += "<sup>2</sup>";
  need("s1-by").html(by + "<small><sup>1</sup>Inside the box" + (A.size() > 1 ? " <sup>2</sup>" + safe(P.last) : "") + "</small>"); need("s1-stamp").cls("ok", P.won).say(P.verdict);
  Node &left = need("s1-left").clear(), &right = need("s1-right").clear(); for (auto& p : P.parts) { if (p.id == "abstract") { need("s1-abs").html("<b>" + safe(p.head) + "</b> " + safe(p.text)); continue; } Node& to = p.id == "intro" || p.id == "methods" ? left : right; to.add(el("h3", "", safe(p.head))); to.add(el("p", "", safe(p.text))); }
  left.add(el("figure", "", "<canvas></canvas><figcaption>" + safe(P.figure) + "</figcaption>")); Node& cat = *left.find("canvas"); cat.alive = true;
  cat.paint = [](Canvas& c, double w, double h) { // on squared paper with a ruler, as if that helped
    c.strokeStyle = ink(0xece7ff, 0.08); c.lineWidth = 1; c.beginPath(); for (double x = w / 2 - 8 * 14; x <= w / 2 + 8 * 14; x += 14) { c.moveTo(x, 4); c.lineTo(x, h - 14); } for (double y = 4; y < h - 12; y += 14) { c.moveTo(w / 2 - 112, y); c.lineTo(w / 2 + 112, y); } c.stroke();
    double was = sprites::zoom; sprites::zoom = c.m.scale(); cats::draw(c, paper::sheet.hue, paper::sheet.won ? cats::Happy : cats::Open, w / 2, h / 2 - 4, least(76, h - 26), cats::calm ? -1 : page::now, 1); sprites::zoom = was;
    c.strokeStyle = ink(0xece7ff, 0.55); c.beginPath(); c.moveTo(w / 2 - 56, h - 6); c.lineTo(w / 2 + 56, h - 6); for (int s : {-56, 56}) { c.moveTo(w / 2 + s, h - 10); c.lineTo(w / 2 + s, h - 2); } c.stroke();
  };
  string refs; int n = 0; for (auto& r : P.refs) refs += str("<li><span>[%d]</span> ", ++n) + styled(r) + "</li>"; right.add(el("h3", "", "References")); right.add(el("ol", "s1-refs", refs));
  Node& rev = need("s1-rev").clear(); for (auto& c : P.comments) rev.add(el("li", "", safe(c))); vector<Node*> lines; for (auto& k : rev.kids) lines.push_back(k.get()); handwrite(lines);
}
void open(const string& from) { fill(); screens::show("scr-paper", from); page::focus(&need("b-paper-back")); }
void start() { click("b-paper-back", [] { hide("scr-paper"); }); }
}
