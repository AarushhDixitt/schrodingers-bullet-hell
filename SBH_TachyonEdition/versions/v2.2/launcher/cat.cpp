#include "launcher/cat.h"
#include "core/files.h"
#include "core/log.h"
#include "core/rng.h"
#include <SDL3/SDL.h>

static GLuint picture(const string& name) {
  string file = files::data("pictures/" + name + ".png"); SDL_Surface* raw = SDL_LoadPNG_IO(SDL_IOFromConstMem(file.data(), file.size()), true); if (!raw) { logLine("%s: %s", name.c_str(), SDL_GetError()); return 0; }
  SDL_Surface* s = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32); SDL_DestroySurface(raw); if (!s) return 0; vector<u32> px(size_t(s->w) * s->h); for (int y = 0; y < s->h; y++) std::memcpy(px.data() + size_t(y) * s->w, static_cast<u8*>(s->pixels) + size_t(y) * s->pitch, size_t(s->w) * 4);
  GLuint t = gl::texture(s->w, s->h, true, px.data()); gl::GenerateMipmap(GL_TEXTURE_2D); gl::TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); SDL_DestroySurface(s); return t;
}
void NeonCat::start() {
  prog = gl::program("void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(p,0.,1.);}", files::data("cat.glsl").c_str()); gl::GenVertexArrays(1, &empty);
  int i = 0; for (const char* n : {"art", "mask", "still"}) tex[i++] = picture(n);
}
void NeonCat::draw(double t, int w, int h, double k) {
  // the part of the picture with the cat in it (in its own pixels) fills the window's right side, below the title bar
  constexpr double X0 = 880, Y0 = -12, X1 = 1690, Y1 = 900; double W = w / k, H = h / k, bar = 34, s = (H - bar) / (Y1 - Y0), left = W * 0.47, ox = left + (W - left - (X1 - X0) * s) / 2 - X0 * s + 6, oy = bar - Y0 * s;
  // now and then one of the four small cats is measured and lights up, and the big one blinks
  static const struct { float x, y, r, g, b; } CATS[4] = {{1183, 282, .27f, .94f, 1}, {1365, 282, 1, .33f, .82f}, {1183, 401, 1, .78f, .3f}, {1365, 401, .7f, .48f, 1}};
  if (t > nextMeasure) { measured = t; which = int(looks().next() * 4) & 3; nextMeasure = t + 2.1 + looks().next() * 1.3; } if (t > nextBlink) { blinked = t; nextBlink = t + 3 + looks().next() * 4; }
  double b = t - blinked, blink = b < 0 ? 0 : b < .06 ? b / .06 : b < .14 ? 1 : b < .22 ? 1 - (b - .14) / .08 : 0; auto& c = CATS[which];
  gl::Disable(GL_BLEND); gl::Disable(GL_SCISSOR_TEST); gl::Disable(GL_STENCIL_TEST); gl::UseProgram(prog.id); gl::BindVertexArray(empty);
  int n = 0; for (const char* name : {"uArt", "uMask", "uSpr"}) { gl::ActiveTexture(GL_TEXTURE0 + GLenum(n)); gl::BindTexture(GL_TEXTURE_2D, tex[n]); gl::Uniform1i(prog[name], n++); } gl::ActiveTexture(GL_TEXTURE0);
  auto set = [&](const char* name, double v) { gl::Uniform1f(prog[name], float(v)); };
  gl::Uniform4f(prog["uSB"], 1133.5f, 118.f, 1435.f, 880.5f); gl::Uniform2f(prog["uRes"], float(w), float(h)); gl::Uniform2f(prog["uOff"], float(ox), float(oy)); set("uSc", s); set("uDpr", k); set("uT", t); set("uBlink", blink); set("uMk", least(1, (t - measured) / 1.15)); gl::Uniform2f(prog["uMp"], c.x, c.y); gl::Uniform3f(prog["uMc"], c.r, c.g, c.b);
  gl::DrawArrays(GL_TRIANGLES, 0, 3);
}
