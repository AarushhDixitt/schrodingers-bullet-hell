#include "platform/phone.h"
#include "core/text.h"
#ifdef __ANDROID__
#include "core/log.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <jni.h>

// Each function here calls the one with the same name in android/java/.../Game.java
namespace phone {
namespace {
struct Java {
  JNIEnv* env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv()); jobject game = static_cast<jobject>(SDL_GetAndroidActivity()); jclass kind = game ? env->GetObjectClass(game) : nullptr; bool room = env && env->PushLocalFrame(16) == 0;
  ~Java() { if (room) env->PopLocalFrame(nullptr); if (kind) env->DeleteLocalRef(kind); if (game) env->DeleteLocalRef(game); }
  jmethodID find(const char* name, const char* shape) { jmethodID m = kind ? env->GetMethodID(kind, name, shape) : nullptr; failed(name); return m; }
  bool failed(const char* name) { if (!env->ExceptionCheck()) return false; env->ExceptionClear(); logLine("phone: %s went wrong", name); return true; }
  jstring text(const string& s) { // by way of its bytes: Java's own shortcut can't take every letter
    jbyteArray b = env->NewByteArray(jsize(s.size())); env->SetByteArrayRegion(b, 0, jsize(s.size()), reinterpret_cast<const jbyte*>(s.data())); jclass c = env->FindClass("java/lang/String"); return static_cast<jstring>(env->NewObject(c, env->GetMethodID(c, "<init>", "([BLjava/lang/String;)V"), b, env->NewStringUTF("UTF-8")));
  }
  string back(jobject o) { if (!o) return ""; auto* s = static_cast<jstring>(o); const char* p = env->GetStringUTFChars(s, nullptr); string out = p ? p : ""; if (p) env->ReleaseStringUTFChars(s, p); return out; }
};
}
void look() {} bool notch(double*) { return false; } bool buzzes() { return true; }
void copy(const string& text, std::function<void()> done) { if (SDL_SetClipboardText(text.c_str())) done(); } void askCode(const string&, const string&, std::function<void(const string&)>) {} void visit(const string& url) { SDL_OpenURL(url.c_str()); }
double zoom() { Java j; jmethodID m = j.find("zoom", "()F"); if (!m) return 0; float z = j.env->CallFloatMethod(j.game, m); return j.failed("zoom") ? 0 : z; }
void buzz(const vector<int>& ms) { Java j; jmethodID m = j.find("buzz", "([J)V"); if (!m) return; vector<jlong> t{0}; for (int v : ms) t.push_back(v); jlongArray a = j.env->NewLongArray(jsize(t.size())); j.env->SetLongArrayRegion(a, 0, jsize(t.size()), t.data()); j.env->CallVoidMethod(j.game, m, a); j.failed("buzz"); }
bool keepPicture(const string& file, const string& name) { Java j; jmethodID m = j.find("keepPicture", "(Ljava/lang/String;Ljava/lang/String;)Z"); if (!m) return false; bool ok = j.env->CallBooleanMethod(j.game, m, j.text(file), j.text(name)); return !j.failed("keepPicture") && ok; }
string nameOf(const string& address) { Java j; jmethodID m = j.find("nameOf", "(Ljava/lang/String;)Ljava/lang/String;"); if (!m) return ""; jobject o = j.env->CallObjectMethod(j.game, m, j.text(address)); return j.failed("nameOf") ? "" : j.back(o); }
void speak(const string& text, const string& voice, double volume) { Java j; jmethodID m = j.find("speak", "(Ljava/lang/String;Ljava/lang/String;F)V"); if (!m) return; j.env->CallVoidMethod(j.game, m, j.text(text), j.text(voice), jfloat(volume)); j.failed("speak"); }
vector<string> voices() { Java j; jmethodID m = j.find("voices", "()Ljava/lang/String;"); if (!m) return {}; jobject o = j.env->CallObjectMethod(j.game, m); if (j.failed("voices")) return {}; vector<string> v; for (auto& s : split(j.back(o), '\n')) if (!s.empty()) v.push_back(s); return v; }
}
#elif defined(__EMSCRIPTEN__)
#include "core/files.h"
#include <emscripten.h>

// The browser's side of it. Text that comes back was put into the program's memory by stringToNewUTF8 and is ours to free.
EM_JS(int, js_touch, (), { return matchMedia("(pointer: coarse)").matches || (navigator.maxTouchPoints > 1 && !matchMedia("(any-pointer: fine)").matches) ? 1 : 0; });
EM_JS(void, js_notch, (double* to), {
  let probe = document.getElementById("notch"); if (!probe) return; const s = getComputedStyle(probe);
  [s.paddingLeft, s.paddingTop, s.paddingRight, s.paddingBottom].forEach((v, i) => { HEAPF64[(to >> 3) + i] = parseFloat(v) || 0; });
});
EM_JS(void, js_buzz, (const int* ms, int n), { if (navigator.vibrate) navigator.vibrate(Array.from(HEAP32.subarray(ms >> 2, (ms >> 2) + n))); });
// A browser lets a page share, save, copy and paste only right after a press on something of its own. So these open a slip of
// paper over the game with a real button on it (slip, in tools/web/page.html), whenever the short way is refused.
EM_JS(void, js_keep, (const unsigned char* bytes, int n, const char* name), {
  const file = new File([HEAPU8.slice(bytes, bytes + n)], UTF8ToString(name), {type: "image/png"}), url = URL.createObjectURL(file), touch = matchMedia("(pointer: coarse)").matches;
  const save = () => { const a = document.createElement("a"); a.href = url; a.download = file.name; a.click(); };
  if (!touch) { save(); setTimeout(() => URL.revokeObjectURL(url), 60000); return; }
  const share = navigator.canShare && navigator.canShare({files: [file]});
  slip({title: "Your picture", say: "Hold the picture to save it" + (share ? ", or press Share." : "."), picture: url, button: share ? "Share" : "Save", press: () => { if (share) navigator.share({files: [file]}).catch(() => {}); else save(); }, closed: () => URL.revokeObjectURL(url)});
});
EM_JS(void, js_copy, (const char* text), {
  const t = UTF8ToString(text), ask = () => slip({title: "Copy this", text: t, button: "Copy", press: async box => { try { await navigator.clipboard.writeText(t); } catch (e) { box.select(); document.execCommand("copy"); } _copied(); return true; }});
  if (!navigator.clipboard) ask(); else navigator.clipboard.writeText(t).then(() => _copied(), ask);
});
EM_JS(void, js_ask, (const char* title, const char* say), { slip({title: UTF8ToString(title), say: UTF8ToString(say), text: "", button: "Use this code", press: box => { const t = stringToNewUTF8(box.value.trim()); _code_given(t); _free(t); return true; }}); });
EM_JS(void, js_visit, (const char* url), { const to = UTF8ToString(url), page = window.open(to, "_blank"); if (page) page.opener = null; else slip({title: "Open this page", link: to}); });
EM_JS(int, js_buzzes, (), { return navigator.vibrate ? 1 : 0; });
EM_JS(void, js_speak, (const char* text, const char* voice, double volume), {
  if (!window.speechSynthesis) return; const say = new SpeechSynthesisUtterance(UTF8ToString(text)), want = UTF8ToString(voice), all = speechSynthesis.getVoices();
  say.voice = all.find(v => v.name === want) || all.find(v => v.lang.startsWith("en")) || null; say.volume = volume; say.pitch = 0.8; speechSynthesis.cancel(); speechSynthesis.speak(say);
});
EM_JS(char*, js_voices, (), { return stringToNewUTF8(window.speechSynthesis ? speechSynthesis.getVoices().map(v => v.name).join("\n") : ""); });

static std::function<void(const string&)> given;
static std::function<void()> copied_;
extern "C" EMSCRIPTEN_KEEPALIVE void copied() { if (copied_) copied_(); }
extern "C" EMSCRIPTEN_KEEPALIVE void code_given(const char* text) { if (given) given(text); }

namespace phone {
void look() { is = js_touch(); }
bool buzzes() { return js_buzzes(); }
void copy(const string& text, std::function<void()> done) { copied_ = std::move(done); js_copy(text.c_str()); }
void askCode(const string& title, const string& say, std::function<void(const string&)> done) { given = std::move(done); js_ask(title.c_str(), say.c_str()); }
void visit(const string& url) { js_visit(url.c_str()); }
bool notch(double* edges) { js_notch(edges); return true; }
double zoom() { return 0; }
void buzz(const vector<int>& ms) { js_buzz(ms.data(), int(ms.size())); }
bool keepPicture(const string& file, const string& name) { string b; if (!files::read(file, b)) return false; js_keep(reinterpret_cast<const unsigned char*>(b.data()), int(b.size()), name.c_str()); return true; }
string nameOf(const string& address) { return address.substr(address.find_last_of('/') + 1); }
void speak(const string& text, const string& voice, double volume) { js_speak(text.c_str(), voice.c_str(), volume); }
vector<string> voices() { char* t = js_voices(); vector<string> v; for (auto& s : split(t, '\n')) if (!s.empty()) v.push_back(s); free(t); return v; }
}
#else
#include <SDL3/SDL.h>
namespace phone { void look() {} bool notch(double*) { return false; } bool buzzes() { return false; } void copy(const string& text, std::function<void()> done) { if (SDL_SetClipboardText(text.c_str())) done(); } void askCode(const string&, const string&, std::function<void(const string&)>) {} void visit(const string& url) { SDL_OpenURL(url.c_str()); } void buzz(const vector<int>&) {} bool keepPicture(const string&, const string&) { return false; } string nameOf(const string&) { return ""; } void speak(const string&, const string&, double) {} vector<string> voices() { return {}; } double zoom() { return 0; } }
#endif
