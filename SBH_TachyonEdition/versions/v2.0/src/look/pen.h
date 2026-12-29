// Small helpers for drawing things that are made of dots, circles and single words.
#pragma once
#include "look/sprites.h"

namespace pen {
inline void spot(Canvas& c, double x, double y, double r, Ink col) { c.fillStyle = col; c.dot(x, y, r); }
inline void circle(Canvas& c, double x, double y, double r, Ink col, double w) { c.strokeStyle = col; c.lineWidth = w; c.ring(x, y, r); }
inline void arc(Canvas& c, double x, double y, double r, double from, double to, Ink col, double w) { c.strokeStyle = col; c.lineWidth = w; c.beginPath(); c.arc(x, y, r, from, to); c.stroke(); }
inline void oval(Canvas& c, double x, double y, double rx, double ry, double turn, Ink col, double w) { c.strokeStyle = col; c.lineWidth = w; c.beginPath(); c.ellipse(x, y, rx, ry, turn); c.closePath(); c.stroke(); }
inline void line(Canvas& c, double x0, double y0, double x1, double y1, Ink col, double w) { c.strokeStyle = col; c.lineWidth = w; c.seg(x0, y0, x1, y1); }
inline void word(Canvas& c, std::string_view s, double x, double y, Font f, Ink col, Base base = Base::Line) { c.font = f; c.fillStyle = col; c.align = Align::Center; c.base = base; if (s.size() > 4) c.label(s, x, y); else c.fillText(s, x, y); c.base = Base::Line; c.align = Align::Left; } // centred on x. Real words stay inside the picture, a sign goes where its thing goes
// draws with everything moved to x, y, turned, and k times as large
template <class F> void at(Canvas& c, double x, double y, double turn, double k, F draw) { c.save(); c.translate(x, y); if (turn) c.rotate(turn); if (k != 1) c.scale(k); draw(); c.restore(); }
template <class F> void glowing(Canvas& c, F draw) { Blend was = c.blend; c.blend = Blend::Light; draw(); c.blend = was; }
template <class F> void fainter(Canvas& c, double k, F draw) { double was = c.alpha; c.alpha *= k; draw(); c.alpha = was; }
}
