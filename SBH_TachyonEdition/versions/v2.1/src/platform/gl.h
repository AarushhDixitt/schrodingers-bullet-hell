// OpenGL: the few functions of the graphics card's driver that the game uses. They have to be looked up while the
// program runs; gl::load does that. Version 3.3 on PCs; the shaders also work with OpenGL ES 3 (phones, browsers).
#pragma once
#include "core/base.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif
#include <SDL3/SDL_opengl.h>
#undef near    // Windows' own headers use up some ordinary words
#undef far
#undef NEAR
#undef FAR
#undef ERROR

#define GL_FUNCTIONS(F) \
  F(CREATESHADER, CreateShader) F(SHADERSOURCE, ShaderSource) F(COMPILESHADER, CompileShader) F(GETSHADERIV, GetShaderiv) F(GETSHADERINFOLOG, GetShaderInfoLog) F(DELETESHADER, DeleteShader) \
  F(CREATEPROGRAM, CreateProgram) F(ATTACHSHADER, AttachShader) F(LINKPROGRAM, LinkProgram) F(GETPROGRAMIV, GetProgramiv) F(GETPROGRAMINFOLOG, GetProgramInfoLog) F(USEPROGRAM, UseProgram) \
  F(GETUNIFORMLOCATION, GetUniformLocation) F(UNIFORM1I, Uniform1i) F(UNIFORM1F, Uniform1f) F(UNIFORM2F, Uniform2f) F(UNIFORM3F, Uniform3f) F(UNIFORM4F, Uniform4f) F(UNIFORM4FV, Uniform4fv) \
  F(GENBUFFERS, GenBuffers) F(BINDBUFFER, BindBuffer) F(BUFFERDATA, BufferData) F(BUFFERSUBDATA, BufferSubData) \
  F(GENVERTEXARRAYS, GenVertexArrays) F(BINDVERTEXARRAY, BindVertexArray) F(ENABLEVERTEXATTRIBARRAY, EnableVertexAttribArray) F(VERTEXATTRIBPOINTER, VertexAttribPointer) F(VERTEXATTRIBIPOINTER, VertexAttribIPointer) \
  F(GENFRAMEBUFFERS, GenFramebuffers) F(BINDFRAMEBUFFER, BindFramebuffer) F(DELETEFRAMEBUFFERS, DeleteFramebuffers) F(FRAMEBUFFERTEXTURE2D, FramebufferTexture2D) F(CHECKFRAMEBUFFERSTATUS, CheckFramebufferStatus) \
  F(GENRENDERBUFFERS, GenRenderbuffers) F(BINDRENDERBUFFER, BindRenderbuffer) F(DELETERENDERBUFFERS, DeleteRenderbuffers) F(RENDERBUFFERSTORAGE, RenderbufferStorage) F(FRAMEBUFFERRENDERBUFFER, FramebufferRenderbuffer) \
  F(BLENDFUNCSEPARATE, BlendFuncSeparate) F(ACTIVETEXTURE, ActiveTexture) F(GENERATEMIPMAP, GenerateMipmap) \
  F(FENCESYNC, FenceSync) F(CLIENTWAITSYNC, ClientWaitSync) F(DELETESYNC, DeleteSync)
// the oldest functions have no ready-made type name
#define GL_OLD(F) \
  F(void, Enable, (GLenum)) F(void, Disable, (GLenum)) F(void, Viewport, (GLint, GLint, GLsizei, GLsizei)) F(void, Scissor, (GLint, GLint, GLsizei, GLsizei)) F(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) F(void, Clear, (GLbitfield)) \
  F(void, GenTextures, (GLsizei, GLuint*)) F(void, BindTexture, (GLenum, GLuint)) F(void, DeleteTextures, (GLsizei, const GLuint*)) F(void, TexParameteri, (GLenum, GLenum, GLint)) F(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)) F(void, TexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*)) F(void, PixelStorei, (GLenum, GLint)) F(void, ReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*)) \
  F(void, DrawArrays, (GLenum, GLint, GLsizei)) F(void, DrawElements, (GLenum, GLsizei, GLenum, const void*)) F(void, ColorMask, (GLboolean, GLboolean, GLboolean, GLboolean)) F(void, StencilFunc, (GLenum, GLint, GLuint)) F(void, StencilOp, (GLenum, GLenum, GLenum)) F(void, StencilMask, (GLuint)) \
  F(const GLubyte*, GetString, (GLenum)) F(void, GetIntegerv, (GLenum, GLint*)) F(GLenum, GetError, (void)) F(void, Finish, (void)) F(void, DepthMask, (GLboolean))

namespace gl {
#define F(TYPE, NAME) extern PFNGL##TYPE##PROC NAME;
GL_FUNCTIONS(F)
#undef F
#define F(RET, NAME, ARGS) extern RET(APIENTRY* NAME) ARGS;
GL_OLD(F)
#undef F
bool load();                                                      // after the window exists. false: the driver is too old
struct Clock { double from; Clock(); ~Clock(); }; extern double spent; // the time between making a Clock and leaving its block goes on this account: seconds spent inside the driver
extern bool es;                                                   // OpenGL ES (phones) instead of OpenGL

struct Program { GLuint id = 0; GLint operator[](const char* name) const { return GetUniformLocation(id, name); } };
Program program(const char* vertex, const char* fragment);        // compiles both; writes to the log what is wrong if it can't
GLuint texture(int w, int h, bool smooth = true, const void* pixels = nullptr);

struct Target { GLuint tex = 0, fb = 0, stencil = 0; int w = 0, h = 0; }; // something to draw into that isn't the window
void resize(Target& t, int w, int h, bool stencil);               // makes it if needed; does nothing if the size is right
void forget(Target& t);                                           // the graphics memory is gone, and it with it
void into(const Target* t, int w = 0, int h = 0);                 // draw into this from now on (nullptr: the window, w x h)
}
