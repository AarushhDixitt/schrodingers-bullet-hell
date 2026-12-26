#include "platform/gl.h"
#include "platform/app.h"
#include "core/log.h"
#include <SDL3/SDL.h>

namespace gl {
#define F(TYPE, NAME) PFNGL##TYPE##PROC NAME;
GL_FUNCTIONS(F)
#undef F
#define F(RET, NAME, ARGS) RET(APIENTRY* NAME) ARGS;
GL_OLD(F)
#undef F
bool es = false; void forget(Target& t) { t = {}; }

bool load() {
  bool all = true;
#define F(TYPE, NAME) NAME = reinterpret_cast<PFNGL##TYPE##PROC>(SDL_GL_GetProcAddress("gl" #NAME)); if (!NAME) { logLine("OpenGL has no gl" #NAME); all = false; }
  GL_FUNCTIONS(F)
#undef F
#define F(RET, NAME, ARGS) NAME = reinterpret_cast<RET(APIENTRY*) ARGS>(SDL_GL_GetProcAddress("gl" #NAME)); if (!NAME) { logLine("OpenGL has no gl" #NAME); all = false; }
  GL_OLD(F)
#undef F
  if (all) logLine("graphics: %s, OpenGL %s", GetString(GL_RENDERER), GetString(GL_VERSION));
  return all;
}
Program program(const char* vertex, const char* fragment) {
  const char* head = es ? "#version 300 es\nprecision highp float;precision highp int;\n" : "#version 330 core\n";
  auto part = [&](GLenum kind, const char* text) {
    GLuint s = CreateShader(kind); const char* both[2] = {head, text}; ShaderSource(s, 2, both, nullptr); CompileShader(s);
    GLint ok = 0; GetShaderiv(s, GL_COMPILE_STATUS, &ok); if (!ok) { char why[1024]; GetShaderInfoLog(s, sizeof why, nullptr, why); logLine("shader: %s", why); }
    return s;
  };
  GLuint v = part(GL_VERTEX_SHADER, vertex), f = part(GL_FRAGMENT_SHADER, fragment), p = CreateProgram();
  AttachShader(p, v); AttachShader(p, f); LinkProgram(p); DeleteShader(v); DeleteShader(f);
  GLint ok = 0; GetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { char why[1024]; GetProgramInfoLog(p, sizeof why, nullptr, why); logLine("shader program: %s", why); }
  return {p};
}
GLuint texture(int w, int h, bool smooth, const void* pixels) {
  GLuint t = 0; GenTextures(1, &t); BindTexture(GL_TEXTURE_2D, t);
  for (GLenum side : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) TexParameteri(GL_TEXTURE_2D, side, smooth ? GL_LINEAR : GL_NEAREST);
  for (GLenum side : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) TexParameteri(GL_TEXTURE_2D, side, GL_CLAMP_TO_EDGE);
  TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels); return t;
}
double spent = 0; Clock::Clock() : from(app::seconds()) {} Clock::~Clock() { spent += app::seconds() - from; }
void resize(Target& t, int w, int h, bool stencil) {
  w = std::max(1, w); h = std::max(1, h); if (t.w == w && t.h == h) return;
  if (t.tex) { DeleteTextures(1, &t.tex); DeleteFramebuffers(1, &t.fb); if (t.stencil) DeleteRenderbuffers(1, &t.stencil); }
  t = {texture(w, h), 0, 0, w, h};
  GenFramebuffers(1, &t.fb); BindFramebuffer(GL_FRAMEBUFFER, t.fb); FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
  if (stencil) { GenRenderbuffers(1, &t.stencil); BindRenderbuffer(GL_RENDERBUFFER, t.stencil); RenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, w, h); FramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, t.stencil); }
  if (GLenum s = CheckFramebufferStatus(GL_FRAMEBUFFER); s != GL_FRAMEBUFFER_COMPLETE) logLine("drawing target %dx%d not usable: 0x%x", w, h, s);
}
void into(const Target* t, int w, int h) { BindFramebuffer(GL_FRAMEBUFFER, t ? t->fb : 0); Viewport(0, 0, t ? t->w : w, t ? t->h : h); }
}
