// The mixer: up to 400 voices play at once, each goes into some buses, the buses go through rooms and filters, and what
// comes out at the end goes to the speakers. All of it runs on a thread of its own, so a slow picture never makes the sound
// stutter. The game only leaves notes for it (`mixer::send`), and never waits.
#pragma once
#include "sound/dsp.h"
#include <atomic>

struct Recording { string file; double note = 0, start = 0, length = 0, loop0 = 0, loop1 = 0, cents = 0, skip = 0; string kind; int rate = RATE; vector<i16> v; std::atomic<int> state{0}; int number = 0; }; // state: 0 not read, 1 being read, 2 ready, 3 broken. number: its name in the browser version (src/web/orders.h)

enum class Bus : u8 { Effects, Demo, Room, DemoRoom, Echo, DemoEcho, Kit, Band, Hall, BandEcho }; // the last four belong to a song. Demo: the fight behind the title page, which is kept quiet
struct Sway { enum What : u8 { None, Pitch, Tone, Loud } what = None; float hz = 5; Curve depth; }; // a slow wave that moves something: vibrato, a filter that opens and closes
struct Voice {
  enum Source : u8 { Tone, Noise, Record } source = Tone; tones::Wave wave = tones::Sine; const Recording* rec = nullptr;
  double start = 0, stop = 1e18, pos = 0, rate = 1, phase = 0, phase2 = 0, cents = 0; bool twin = false, loops = false;   // twin: a second wave, as much out of tune the other way. pos: where in the recording, in seconds
  Curve pitch, loud, cutoff; Filter filter; Sway sway;                                   // loud: from silence to silence
  float pan = 0; bool panned = false; struct { Bus to; float k; } sends[4]; u8 nSends = 0; u8 band = 0; int tag = 0;        // band: which song it belongs to. tag: a name, to stop it later
  double born = 0; bool on = false, tuned = false;
  Voice& to(Bus b, double k = 1) { if (k > 0 && nSends < 4) sends[nSends++] = {b, float(k)}; return *this; }
  void later(double dt) { start += dt; stop += dt; pitch.later(dt); loud.later(dt); cutoff.later(dt); sway.depth.later(dt); }
};

struct Song;                                             // see player.h
struct Mood {                                            // what the music and the mix follow. The game writes it, the sound thread reads it
  std::atomic<int> level{0}, bossPhase{0}, cats{0}; std::atomic<bool> live{false}, paused{false}, fight{false};           // live: a run is being played. fight: ... and not only the demo
  std::atomic<float> tempo{1}, pan{0}, vol{0.8f}, music{0.5f}, effects{0.9f}, musicMix{1}, effectsMix{1}; std::atomic<bool> crush{false};
};
extern Mood mood;

namespace mixer {
bool start(); void stop();                               // the loudspeakers. false: there are none
void prepare();                                          // everything but the loudspeakers (start does it too)
void send(const Voice& v, double in = 0);                // plays it, so many seconds from now
void release(int tag, double tau);                       // fades out every voice with that tag
void duck(double seconds);                               // the music goes dull for a moment
void play(std::shared_ptr<Song> s, double comeIn);       // hands over to another song (null: silence)
void render(float* out, int frames);                     // left, right, left, right. Called by the sound thread, or by a test
void follow();                                           // the mood may have changed: only the browser version has to be told
double seconds();                                        // the sound's own clock
double load();                                           // how much of its time the sound thread needs, 0 to 1

// for the sound thread only
Voice* add(Voice v);                                     // times are on the sound's clock
}
