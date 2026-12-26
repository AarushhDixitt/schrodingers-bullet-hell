// The atlas: one big texture that all sprites and letters share. Because everything comes from the same texture, the
// graphics card can draw a whole screen of different things in one go.
//
// If it is ever full, it is emptied and filled again with what is needed from then on. Every sprite remembers in which
// "age" of the atlas it was placed, so nobody has to be told.
#pragma once
#include "draw/canvas.h"
#include "platform/gl.h"

namespace atlas {
void start();
extern int side;                                   // the texture is side x side pixels
extern GLuint texture;
extern u32 age;
extern float whiteU, whiteV;                       // a spot that is plain white: shapes without a picture use it
extern void (*beforeEmpty)();                      // called before everything is thrown away (what waits must be drawn first)

const Place& find(const Sprite& s);                // puts it in if it isn't there
// a letter, size pixels tall, moved right by sub/4 of a pixel, blurred by "glow" pixels. glow < 0: only its outline, drawn with a line that many pixels wide
struct Letter { Place place; float x, y; bool blank; }; // x, y: from the letter's origin to the picture's top left
const Letter& letter(const Face* f, int glyph, double size, int sub, double glow = 0);
void clear();
int used();                                         // in percent
}
