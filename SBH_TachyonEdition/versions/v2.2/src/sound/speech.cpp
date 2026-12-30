// The announcer: Windows and Android can read text aloud, and Macs (speech.mm). It gets a thread of its own, because it takes its time.
#include "sound/sound.h"
#include "core/base.h"
#ifdef _WIN32
#include <condition_variable>
#include <mutex>
#include <thread>
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <sapi.h>
#include "meta/settings.h"
#include "sound/sound.h"

namespace sound {
static std::mutex lock; static std::condition_variable wake; static string next; static bool closing = false; static std::thread worker;
static const GUID VOICE = {0x96749377, 0x3391, 0x11D2, {0x9E, 0xE3, 0x00, 0xC0, 0x4F, 0x79, 0x73, 0x96}}, IVOICE = {0x6C44DF74, 0x72B9, 0x4992, {0xA1, 0xEC, 0xEF, 0x99, 0x6E, 0x04, 0x22, 0xD4}};
// the voices that are installed: each has a key in the registry, and its name in there
constexpr const wchar_t* PLACE = L"SOFTWARE\\Microsoft\\Speech\\Voices\\Tokens"; static const GUID TOKEN = {0xEF411752, 0x3736, 0x4CB4, {0x9C, 0x8C, 0x8E, 0xF4, 0xCC, 0xB5, 0x8E, 0xFE}}, ITOKEN = {0x14056589, 0xE16C, 0x11D2, {0xBB, 0x90, 0x00, 0xC0, 0x4F, 0x8E, 0xE6, 0xC0}};
struct Installed { string name; std::wstring key; };
static string plain(const wchar_t* w) { char s[512]; WideCharToMultiByte(CP_UTF8, 0, w, -1, s, sizeof s, nullptr, nullptr); return s; }
static vector<Installed> installed() { vector<Installed> v; HKEY all; if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, PLACE, 0, KEY_READ, &all)) return v; wchar_t key[256]; for (DWORD i = 0, n = 256; !RegEnumKeyExW(all, i, key, &n, nullptr, nullptr, nullptr, nullptr); i++, n = 256) { wchar_t name[256] = L""; DWORD bytes = sizeof name; if (!RegGetValueW(all, key, nullptr, RRF_RT_REG_SZ, nullptr, name, &bytes)) v.push_back({plain(name), key}); } RegCloseKey(all); return v; }
vector<string> voices() { vector<string> v; for (auto& i : installed()) v.push_back(i.name); return v; }
static void wear(ISpVoice* v, const string& want) { // the one from the settings, or an English one
  const auto all = installed(); const Installed* best = nullptr; for (auto& i : all) if (i.name == want) best = &i; if (!best) for (auto& i : all) if (i.name.find("English") != string::npos) { best = &i; break; } if (!best) return; ISpObjectToken* t = nullptr; if (FAILED(CoCreateInstance(TOKEN, nullptr, CLSCTX_ALL, ITOKEN, reinterpret_cast<void**>(&t)))) return; if (SUCCEEDED(t->SetId(nullptr, (std::wstring(L"HKEY_LOCAL_MACHINE\\") + PLACE + L"\\" + best->key).c_str(), FALSE))) v->SetVoice(t); t->Release();
}
static void work() {
  if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) return; ISpVoice* v = nullptr; if (FAILED(CoCreateInstance(VOICE, nullptr, CLSCTX_ALL, IVOICE, reinterpret_cast<void**>(&v)))) v = nullptr; string now = "?", want;
  while (true) {
    string text; { std::unique_lock held(lock); wake.wait(held, [] { return closing || !next.empty(); }); if (closing) break; text = std::move(next); next.clear(); want = settings.voiceName; } if (!v) continue; if (want != now) wear(v, now = want);
    string xml = "<pitch middle=\"-3\">"; for (char c : text) if (c == '<') xml += "&lt;"; else if (c == '&') xml += "&amp;"; else xml += c; xml += "</pitch>"; // a little deeper than usual
    int n = MultiByteToWideChar(CP_UTF8, 0, xml.c_str(), -1, nullptr, 0); std::wstring w(size_t(n), 0); MultiByteToWideChar(CP_UTF8, 0, xml.c_str(), -1, w.data(), n); v->SetVolume(USHORT(clamp(settings.vol * 90, 0, 100))); v->Speak(w.c_str(), SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_XML, nullptr);
  }
  if (v) v->Release(); CoUninitialize();
}
void speak(const string& text) { { std::lock_guard held(lock); next = text; } if (!worker.joinable()) worker = std::thread(work); wake.notify_one(); }
void hush() { if (!worker.joinable()) return; { std::lock_guard held(lock); closing = true; } wake.notify_one(); worker.join(); }
}
#elif !defined(__APPLE__)
#include "meta/settings.h"
#include "platform/phone.h"
namespace sound { void speak(const string& text) { phone::speak(text, settings.voiceName, clamp(settings.vol * 0.9, 0, 1)); } void hush() {} vector<string> voices() { return phone::voices(); } } // on Linux nobody speaks yet
#endif
