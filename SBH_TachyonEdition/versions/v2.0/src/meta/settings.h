// What the player can change in the settings. The names are the web version's, so its save files fit.
// To add one: add it here and to the list in settings.cpp; the settings page shows whatever data/text/settings.json lists.
#pragma once
#include "core/json.h"

struct Settings {
  // sound
  bool sound = true, music = true, voice = true;
  double vol = 0.85, musicVol = 0.6, sfxVol = 0.9;
  string musicPick = "auto", titleSong = "menu", announcer = "some", voiceName;
  bool uiSounds = true;
  // picture
  bool shake = true, flashes = true, slowmo = true, calmBg = true, gridWarp = true, camRotate = true, pixelate = true, bossCam = true;
  double shakeAmt = 1, fx = 1, shots = 0.55;
  string theme = "auto", bulletOutline = "dark", cb = "off", bend = "all", quality = "auto";
  bool highVis = true, bigDots = false, vsync = true, fullscreen = true;
  // words and panels
  bool popups = true, hints = true, fps = false, strip = true, odds = true, splits = false, hudMinimal = false, countdown = true;
  string ctext = "min";
  double textSize = 1, hudScale = 1, hudPsi = 1, hudStrip = 1, hudFeed = 1;
  // controls
  bool autoAim = false, lefty = false, vibrate = true, uiHaptics = true, btnLabels = false;
  double aimAssist = 0.6, vibAmt = 1, btnSize = 1;
  string focusMode = "hold", sprintMode = "hold";
  Json keys, pad, btnPos, btnSizes, hudPos, alpha, panels;      // own key bindings, and where the player moved things to
  Json layouts;                                                 // the HUD and the buttons, once for "portrait" and once for "landscape". What is above is the one in use
};
extern Settings settings;

namespace settings_file {
void load();
void save();
double get(const string& name);                       // for the settings page: any switch or slider by its name
string text(const string& name);
void set(const string& name, const Json& value);
bool turned(bool portrait);                          // the screen stands upright or lies on its side: brings the layout made for it. True if it is another one than before
}
