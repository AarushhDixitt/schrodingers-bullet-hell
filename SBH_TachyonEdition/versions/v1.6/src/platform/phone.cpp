#include "platform/phone.h"
#include "core/text.h"
#ifdef __ANDROID__
#include "core/log.h"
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
double zoom() { Java j; jmethodID m = j.find("zoom", "()F"); if (!m) return 0; float z = j.env->CallFloatMethod(j.game, m); return j.failed("zoom") ? 0 : z; }
void buzz(const vector<int>& ms) { Java j; jmethodID m = j.find("buzz", "([J)V"); if (!m) return; vector<jlong> t{0}; for (int v : ms) t.push_back(v); jlongArray a = j.env->NewLongArray(jsize(t.size())); j.env->SetLongArrayRegion(a, 0, jsize(t.size()), t.data()); j.env->CallVoidMethod(j.game, m, a); j.failed("buzz"); }
bool keepPicture(const string& file, const string& name) { Java j; jmethodID m = j.find("keepPicture", "(Ljava/lang/String;Ljava/lang/String;)Z"); if (!m) return false; bool ok = j.env->CallBooleanMethod(j.game, m, j.text(file), j.text(name)); return !j.failed("keepPicture") && ok; }
string nameOf(const string& address) { Java j; jmethodID m = j.find("nameOf", "(Ljava/lang/String;)Ljava/lang/String;"); if (!m) return ""; jobject o = j.env->CallObjectMethod(j.game, m, j.text(address)); return j.failed("nameOf") ? "" : j.back(o); }
void speak(const string& text, const string& voice, double volume) { Java j; jmethodID m = j.find("speak", "(Ljava/lang/String;Ljava/lang/String;F)V"); if (!m) return; j.env->CallVoidMethod(j.game, m, j.text(text), j.text(voice), jfloat(volume)); j.failed("speak"); }
vector<string> voices() { Java j; jmethodID m = j.find("voices", "()Ljava/lang/String;"); if (!m) return {}; jobject o = j.env->CallObjectMethod(j.game, m); if (j.failed("voices")) return {}; vector<string> v; for (auto& s : split(j.back(o), '\n')) if (!s.empty()) v.push_back(s); return v; }
}
#else
namespace phone { void buzz(const vector<int>&) {} bool keepPicture(const string&, const string&) { return false; } string nameOf(const string&) { return ""; } void speak(const string&, const string&, double) {} vector<string> voices() { return {}; } double zoom() { return 0; } }
#endif
