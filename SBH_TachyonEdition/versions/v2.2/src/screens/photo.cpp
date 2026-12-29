// Photo mode: the moment at which the run was paused, without the HUD. Move, zoom and turn the camera, then save the picture.
#include "core/log.h"
#include "draw/image.h"
#include "game/hud/hud.h"
#include "game/waves.h"
#include "platform/gl.h"
#include "platform/phone.h"
#include "screens/screens.h"
#include "sound/sound.h"
#include <SDL3/SDL_filesystem.h>
#include <ctime>

namespace screens::photo {
bool on = false; static bool bare = false, snap = false; static Camera was; static std::map<u64, Vec> fingers; static double gap = 0; static constexpr u64 MOUSE = ~0ull; // bare: the bar is hidden too. gap: between two fingers

static void zoom(double k) { cam.zoom = clamp(cam.zoom * k, 0.3, 3.5); }
static void pan(double dx, double dy) { Vec d = cam.turned(dx * screen.rs, dy * screen.rs); cam.x -= d.x / cam.zoom; cam.y -= d.y / cam.zoom; } // in points; the arena follows the hand, however the camera is turned
static void turn(double by) { cam.rot += by; }
static void hideBar() { bare = !bare; need("photo-bar").cls("gone", bare); }
void open() {
  if (game.state != State::Paused) return; on = hud::hidden = true; bare = snap = false; fingers.clear(); was = cam; cam.free = true; cam.trauma = cam.shakeX = cam.shakeY = 0; need("scr-pause").hide(); need("photo-bar").hide(false).cls("gone", false); need("b-pausebtn").hide(); if (game.mode == Mode::Lab) need("lab").hide(); hushToasts();
}
void close() { if (!on) return; on = hud::hidden = false; cam = was; need("photo-bar").hide(); need("b-pausebtn").hide(false); if (game.mode == Mode::Lab) need("lab").hide(false); if (game.state == State::Paused) { need("scr-pause").hide(false); page::focus(nullptr); } }
static void reset() { cam.x = was.x; cam.y = was.y; cam.zoom = was.zoom; cam.rot = was.rot; }

bool event(const SDL_Event& e) {
  if (!on) return false; double k = app::window ? SDL_GetWindowPixelDensity(app::window) / screen.rs : 1; auto bar = [](Vec p) { Node* n = page::at(p.x, p.y); return !bare && n && n->closest("#photo-bar"); };
  auto down = [&](u64 id, Vec p) { if (bar(p)) return false; if (bare && p.y > page::view.h - 90) { hideBar(); return true; } fingers[id] = p; gap = 0; return true; };
  auto move = [&](u64 id, Vec p) {
    auto f = fingers.find(id); if (f == fingers.end()) return false; Vec d = p - f->second; f->second = p; if (fingers.size() == 1) { pan(d.x, d.y); return true; }
    Vec a = fingers.begin()->second, b = std::next(fingers.begin())->second; double g = len(a.x - b.x, a.y - b.y); if (gap > 0 && g > 0) zoom(g / gap); gap = g; return true;
  };
  auto up = [&](u64 id) { gap = 0; return fingers.erase(id) > 0; }; auto glass = [&] { return Vec{e.tfinger.x * page::view.w, e.tfinger.y * page::view.h}; };
  switch (e.type) {
    case SDL_EVENT_MOUSE_BUTTON_DOWN: return e.button.which != SDL_TOUCH_MOUSEID && down(MOUSE, {e.button.x * k, e.button.y * k});
    case SDL_EVENT_MOUSE_MOTION: return e.motion.which != SDL_TOUCH_MOUSEID && move(MOUSE, {e.motion.x * k, e.motion.y * k});
    case SDL_EVENT_MOUSE_BUTTON_UP: return up(MOUSE);
    case SDL_EVENT_MOUSE_WHEEL: zoom(e.wheel.y > 0 ? 1.1 : 1 / 1.1); return true;
    case SDL_EVENT_FINGER_DOWN: return down(e.tfinger.fingerID, glass()); case SDL_EVENT_FINGER_MOTION: return move(e.tfinger.fingerID, glass()); case SDL_EVENT_FINGER_UP: case SDL_EVENT_FINGER_CANCELED: return up(e.tfinger.fingerID);
    case SDL_EVENT_KEY_DOWN: switch (e.key.repeat ? SDL_SCANCODE_UNKNOWN : e.key.scancode) {
      case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_P: close(); break; case SDL_SCANCODE_H: hideBar(); break; case SDL_SCANCODE_R: reset(); break; case SDL_SCANCODE_RETURN: case SDL_SCANCODE_F: snap = true; break;
      case SDL_SCANCODE_EQUALS: case SDL_SCANCODE_KP_PLUS: zoom(1.2); break; case SDL_SCANCODE_MINUS: case SDL_SCANCODE_KP_MINUS: zoom(1 / 1.2); break; default: break;
    } return true;
    case SDL_EVENT_KEY_UP: return true;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: switch (e.gbutton.button) { case SDL_GAMEPAD_BUTTON_EAST: case SDL_GAMEPAD_BUTTON_START: close(); break; case SDL_GAMEPAD_BUTTON_SOUTH: snap = true; break; case SDL_GAMEPAD_BUTTON_NORTH: hideBar(); break; case SDL_GAMEPAD_BUTTON_WEST: reset(); break; default: break; } return true;
    default: return false;
  }
}
void tick(double dt) { // held keys, or the sticks of a controller
  if (!on) return; const bool* keys = SDL_GetKeyboardState(nullptr); auto held = [&](SDL_Scancode a, SDL_Scancode b = SDL_SCANCODE_UNKNOWN) { return double(keys[a] || (b && keys[b])); };
  double x = held(SDL_SCANCODE_D, SDL_SCANCODE_RIGHT) - held(SDL_SCANCODE_A, SDL_SCANCODE_LEFT), y = held(SDL_SCANCODE_S, SDL_SCANCODE_DOWN) - held(SDL_SCANCODE_W, SDL_SCANCODE_UP), r = held(SDL_SCANCODE_E) - held(SDL_SCANCODE_Q), z = 0;
  Vec left = input::stick(false), right = input::stick(true); x += left.x; y += left.y; r += right.x; z -= right.y; if (x || y) pan(-x * 650 * dt, -y * 650 * dt); if (r) turn(r * 0.8 * dt); if (z) zoom(std::exp(z * 1.4 * dt));
}

// Called when the arena is drawn and the bar is not: what is in the window now becomes the picture
void capture(GpuCanvas& c) {
  if (!snap) return; snap = false; c.m = Mat(); c.scale(screen.rs); string line = "Schrödinger's Bullet Hell" + (game.mode == Mode::Arcade && director.has ? str(" · wave %d", game.wave) : "") + " · " + plural(std::max(1, player.n()), "cat"); hud::text(c, line, screen.w - 14, screen.h - 14, hud::serif(13), ink(hud::tint::chalk, 0.7), Align::Right); c.flush();
  int w = screen.sw, h = screen.sh; Image img(w, h), raw(w, h); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, raw.px.data()); for (int y = 0; y < h; y++) { const u32* from = raw.row(h - 1 - y); u32* to = img.row(y); for (int x = 0; x < w; x++) to[x] = from[x] | 0xff000000u; }
  if (phone::is || phone::web) { std::time_t t = std::time(nullptr); char name[48]; std::strftime(name, sizeof name, "schrodinger-%Y-%m-%d-%H-%M-%S.png", std::localtime(&t)); const string file = files::saveFolder() + "photo.png"; bool ok = savePng(img, file) && phone::keepPicture(file, name); SDL_RemovePath(file.c_str()); if (!ok || !phone::web || !phone::is) toast(!ok ? "The picture could not be saved." : phone::web ? "The picture is in your downloads." : "Picture saved in your gallery.", 3.5); sfx("choose"); return; }
  const char* pictures = SDL_GetUserFolder(SDL_FOLDER_PICTURES); string folder = pictures ? pictures : files::saveFolder(); if (folder.back() != '/' && folder.back() != '\\') folder += "/"; folder += "Schrodingers Bullet Hell"; SDL_CreateDirectory(folder.c_str());
  std::time_t t = std::time(nullptr); char stamp[32]; std::strftime(stamp, sizeof stamp, "%Y-%m-%d-%H-%M-%S", std::localtime(&t)); bool ok = savePng(img, folder + "/schrodinger-" + stamp + ".png"); toast(ok ? "Picture saved in Pictures, Schrodingers Bullet Hell." : "The picture could not be saved.", 3.5); sfx("choose"); if (!ok) logLine("photo: could not write into %s", folder.c_str());
}
void start() {
  click("p-photo", open); click("ph-in", [] { zoom(1.25); }); click("ph-out", [] { zoom(0.8); }); click("ph-left", [] { turn(-PI / 24); }); click("ph-right", [] { turn(PI / 24); }); click("ph-reset", reset); click("ph-hide", hideBar); click("ph-back", close); click("ph-save", [] { snap = true; });
}
}
