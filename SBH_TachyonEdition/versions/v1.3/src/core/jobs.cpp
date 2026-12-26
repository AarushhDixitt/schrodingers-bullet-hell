#include "core/jobs.h"
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
#define SBH_NO_THREADS 1
#endif
#ifndef SBH_NO_THREADS
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#endif

namespace jobs {
#ifdef SBH_NO_THREADS
void start() {}
void stop() {}
void run(std::function<void()> job) { job(); }
int waiting() { return 0; }
void finish() {}
#else
static std::mutex lock;
static std::condition_variable wake, idle;
static std::deque<std::function<void()>> line;
static vector<std::thread> helpers;
static int open = 0;               // in line or being done
static bool closing = false;

static bool doOne(std::unique_lock<std::mutex>& held) { // takes the first job in line and does it
  if (line.empty()) return false;
  auto job = std::move(line.front()); line.pop_front();
  held.unlock(); job(); held.lock();
  if (--open == 0) idle.notify_all();
  return true;
}
void start() {
  if (!helpers.empty()) return;
  closing = false;
  int n = std::clamp(int(std::thread::hardware_concurrency()) - 1, 1, 4);
  for (int i = 0; i < n; i++) helpers.emplace_back([] {
    std::unique_lock held(lock);
    while (true) { wake.wait(held, [] { return closing || !line.empty(); }); if (closing && line.empty()) return; doOne(held); }
  });
}
void stop() {
  { std::lock_guard held(lock); closing = true; line.clear(); }
  wake.notify_all(); for (auto& t : helpers) t.join(); helpers.clear(); open = 0;
}
void run(std::function<void()> job) {
  if (helpers.empty()) { job(); return; }
  { std::lock_guard held(lock); line.push_back(std::move(job)); open++; }
  wake.notify_one();
}
int waiting() { std::lock_guard held(lock); return open; }
void finish() { std::unique_lock held(lock); while (doOne(held)) {} idle.wait(held, [] { return open == 0; }); }
#endif
}
