#include "launcher/tasks.h"
#include <mutex>
#include <thread>

namespace tasks {
static std::mutex lock; static vector<std::function<void()>> waiting; 
void start(std::function<void()> work) { std::thread(std::move(work)).detach(); }
void later(std::function<void()> fn) { std::lock_guard l(lock); waiting.push_back(std::move(fn)); }
void settle() { vector<std::function<void()>> now; { std::lock_guard l(lock); now.swap(waiting); } for (auto& f : now) f(); }
}
