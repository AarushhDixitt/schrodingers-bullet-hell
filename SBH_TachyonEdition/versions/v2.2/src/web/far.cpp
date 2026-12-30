// The game's end of the browser's sound (see orders.h): the same functions as mixer.cpp, orchestra.cpp and score.cpp, but each
// one only writes an order. The orders of one picture travel together.
#include "core/files.h"
#include "core/log.h"
#include "platform/app.h"
#include "sound/orchestra.h"
#include "sound/player.h"
#include "web/orders.h"
#include <emscripten.h>

EM_JS(int, js_open, (int rate), {
  const Context = window.AudioContext || window.webkitAudioContext; if (!Context || !window.Worker || !window.AudioWorkletNode) return 0;
  let ears; try { ears = new Context({sampleRate: rate, latencyHint: "interactive"}); } catch (e) { ears = new Context(); }
  if (navigator.audioSession) try { navigator.audioSession.type = "playback"; } catch (e) {} // iPhone: music, not a system sound
  const worker = new Worker("sound.js" + (Module.stamp || "")), line = new MessageChannel(); Module.sound = {ears, worker, orders: [], tell() { const o = this.orders; if (o.length) { this.orders = []; worker.postMessage(o); } }};
  worker.onerror = e => console.error("sound: " + e.message);
  worker.postMessage({speaker: line.port1}, [line.port1]);
  ears.audioWorklet.addModule("speaker.js" + (Module.stamp || "")).then(() => {
    const speaker = new AudioWorkletNode(ears, "speaker", {numberOfInputs: 0, outputChannelCount: [2], processorOptions: {rate}});
    speaker.port.postMessage({worker: line.port2}, [line.port2]); speaker.connect(ears.destination); Module.sound.speaker = speaker;
  }).catch(e => console.error("sound: " + e));
  if (ears.state !== "running") ears.resume().catch(() => {}); return 1;
});
EM_JS(void, js_close, (), { const s = Module.sound; if (!s) return; s.worker.terminate(); s.ears.close(); Module.sound = null; });
EM_JS(void, js_order, (int what, double a, int n, const char* text, const void* bytes, int size), {
  const s = Module.sound; if (!s) return; if (!s.orders.length) queueMicrotask(() => s.tell());
  s.orders.push([what, a, n, UTF8ToString(text), size ? HEAPU8.slice(bytes, bytes + size) : null]);
});

Mood mood;
static void order(orders::What what, double a = 0, int n = 0, const string& text = "", const void* bytes = nullptr, size_t size = 0) { js_order(what, a, n, text.c_str(), bytes, int(size)); }

namespace mixer {
bool start() { if (js_open(RATE)) return true; logLine("no sound: this browser has no audio worklets"); return false; }
void stop() { js_close(); }
void prepare() {}
void send(const Voice& v, double in) { order(orders::Play, in, 0, "", &v, sizeof v); }
void release(int tag, double tau) { order(orders::Release, tau, tag); }
void duck(double seconds) { order(orders::Duck, seconds); }
void play(std::shared_ptr<Song> s, double comeIn) {
  if (!s) { order(orders::Music); return; } string own; if (s->tape && !files::read(s->tape->file, own)) logLine("can't read this song: %s", s->tape->file.c_str());
  order(orders::Music, comeIn, s->boss, s->score->id, own.data(), own.size());
}
void follow() { alignas(Mood) static char last[sizeof(Mood)]; if (!std::memcmp(last, &mood, sizeof mood)) return; std::memcpy(last, &mood, sizeof mood); order(orders::Follow, 0, 0, "", last, sizeof last); }
double seconds() { return app::seconds(); }
double load() { return 0; }
}
namespace orchestra {
static int clips = 0;
void load() {}
int count() { return 1; }                                // one number stands for everybody
void fetch(const vector<int>& who) { if (!who.empty()) order(orders::Everybody); }
void read(Recording& r, const string&) { order(orders::Clip, 0, ++clips, r.file); r.number = clips; r.state = 2; }
}
std::shared_ptr<Score> scores::read(const string& id) { auto s = std::make_shared<Score>(); s->id = id; return s; } // its notes are known at the other end
