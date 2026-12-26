#include "core/log.h"
#include "core/version.h"
#include "core/files.h"
#include <SDL3/SDL.h>
#include <cstdarg>
#include <cstdio>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#ifdef __ANDROID__
#include <android/log.h>
#endif

static SDL_IOStream* out = nullptr;

void logStart(const string& name) {
  string path = files::saveFolder() + name + ".txt";
  SDL_RenamePath(path.c_str(), (files::saveFolder() + name + "-before.txt").c_str());
  out = SDL_IOFromFile(path.c_str(), "w"); logLine("%s", VERSION_NAME.c_str());
}

void logLine(const char* format, ...) {
  char line[1024]; va_list a; va_start(a, format); int n = std::vsnprintf(line, sizeof line - 1, format, a); va_end(a);
  n = std::min(n, int(sizeof line) - 2); line[n] = '\n'; line[n + 1] = 0;
#ifdef __ANDROID__
  __android_log_write(ANDROID_LOG_INFO, "SBH", line); // "adb logcat -s SBH" shows it on a PC
#else
  std::fputs(line, stderr);
#endif
  if (out) { SDL_WriteIO(out, line, n + 1); SDL_FlushIO(out); }
}

#ifdef _WIN32
static LONG WINAPI onCrash(EXCEPTION_POINTERS* e) {
  auto* base = reinterpret_cast<char*>(GetModuleHandleW(nullptr));
  logLine("CRASH: code %08lx at +%llx", e->ExceptionRecord->ExceptionCode, (unsigned long long)(static_cast<char*>(e->ExceptionRecord->ExceptionAddress) - base));
  void* stack[24]; int n = CaptureStackBackTrace(0, 24, stack, nullptr);
  for (int i = 0; i < n; i++) logLine("  +%llx", (unsigned long long)(static_cast<char*>(stack[i]) - base));
  return EXCEPTION_EXECUTE_HANDLER;
}
void watchForCrashes() { SetUnhandledExceptionFilter(onCrash); }
#else
void watchForCrashes() {}
#endif
