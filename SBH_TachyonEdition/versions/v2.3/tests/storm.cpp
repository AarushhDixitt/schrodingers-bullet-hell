// The storm: the drawing engine's stress test. Hundreds of cats and thousands of bullets, more than the game ever has.
//   test-storm                     in a window
//   test-storm --shot a.png        one picture, no window; also --frames 200 for timing, --many 5 for five times as much
#include "core/files.h"
#include "core/log.h"
#include "core/rng.h"
#include "draw/post.h"
#include "look/art.h"
#include "look/cats.h"
#include "platform/app.h"
#include "space/grid.h"
#include <SDL3/SDL_main.h>
#include <cstdio>

int main(int n, char** arg) {
  string shot; int frames = 0, w = 1920, h = 1080; double many = 1; for (int i = 1; i < n; i++) { string a = arg[i]; if (a == "--shot") shot = arg[++i]; if (a == "--frames") frames = atoi(arg[++i]); if (a == "--many") many = atof(arg[++i]); if (a == "--size") { w = atoi(arg[++i]); h = atoi(arg[++i]); } }
  files::init(); logStart(); fonts::load(); cats::load(); art::load("looks/trails.art", "trail"); buildPalette("off", nullptr);
  app::Options o; o.w = w; o.h = h; o.hidden = !shot.empty() || frames; o.vsync = !frames; if (!app::start(o)) return 1;
  atlas::start(); GpuCanvas c; c.start(); Post post; post.start(); grid::reset();
  struct B { double x, y, a, v; u8 hue, kind; float r; }; vector<B> eb, pb; Rng r("storm");
  int hues[] = {Hue::red, Hue::orange, Hue::pink, Hue::ice, Hue::violet, Hue::coral, Hue::green, Hue::yellow};
  for (int i = 0; i < 800 * many; i++) { double a = i * 2.399963, d = 130 + std::sqrt(i / many) * 26; eb.push_back({W / 2 + std::cos(a) * d * 1.25, H / 2 + std::sin(a) * d * 0.9, a + 0.6, 60, u8(hues[(i / 16) % 8]), u8(i % 7 == 0 ? 3 : i % 5 == 0 ? 1 : i % 3 == 0 ? 2 : 0), float(5 + r() * 4)}); }
  for (int i = 0; i < 600 * many; i++) { double a = r() * TAU; pb.push_back({W / 2 + (r() - 0.5) * 900, H / 2 + (r() - 0.5) * 640, a, 900, u8(int(r() * 4) * 8), 0, 0}); }
  vector<const Sprite*> trail(PHASE_N, nullptr); double t = 0, cpu = 0, world = 0, gpu = 0; int done = 0; bool go = true; gl::Target out;
  while (go) {
    go = app::pump(nullptr); double dt = frames || !shot.empty() ? 1 / 60.0 : app::tick(); t += dt; w = app::w; h = app::h; double t0 = app::seconds();
    grid::wells = {{W / 2 + 420, H / 2 - 210, 25, 25, 650, 1}}; grid::attract(W / 2 + 420, H / 2 - 210, 900, 320, dt); if (std::fmod(t, 0.8) < dt) grid::impulse(W / 2 - 380 + 60 * std::sin(t), H / 2 + 180, 900, 300);
    grid::update(dt); for (auto* v : {&eb, &pb}) for (auto& b : *v) { b.x += std::cos(b.a) * b.v * dt; b.y += std::sin(b.a) * b.v * dt; if (b.x < 300) b.x += 1600; if (b.x > 1900) b.x -= 1600; if (b.y < 200) b.y += 1000; if (b.y > 1200) b.y -= 1000; }
    double t1 = app::seconds();
    double z = least(w / 1300.0, h / 820.0); sprites::zoom = z; c.count = {}; post.begin(w, h); gl::ClearColor(12 / 255.f, 10 / 255.f, 24 / 255.f, 1); gl::Clear(GL_COLOR_BUFFER_BIT);
    c.begin(w, h); c.translate(w / 2.0, h / 2.0); c.scale(z); c.translate(-W / 2, -H / 2); View v{W / 2 - w / 2 / z, H / 2 - h / 2 / z, W / 2 + w / 2 / z, H / 2 + h / 2 / z};
    grid::draw(c, v, {62, 50, 128}, {150, 128, 255}, 1 / z);
    for (auto& b : pb) { const Sprite*& s = trail[b.hue]; if (!s) { int hue = b.hue; s = &sprites::make("t" + std::to_string(hue), int(70 * z), int(24 * z), [&](Canvas& q) { q.scale(q.width / 175.0, q.height / 60.0); if (auto* d = art::find("trail:bolt 0")) d->draw(q, TONES[hue]); }); } double cs = std::cos(b.a), sn = std::sin(b.a); c.sprite(*s, b.x - cs * 23, b.y - sn * 23, 70, 24, 0x00ffffff, cs, sn); }
    int k = 0; for (int i = 0; i < 64; i++) { double a = i * 2.399963, d = 14 + std::sqrt(double(i)) * 13.5; static const char* skins[] = {"classic", "round", "tabby", "goggles", "crown", "loaf", "einstein", "pixel"}; cats::draw(c, (i * 8) % 32, cats::Open, W / 2 + std::cos(a + t * 0.2) * d, H / 2 + std::sin(a + t * 0.2) * d * 0.9, 34, t, i, nullptr, skins[k++ % 8]); }
    for (auto& b : eb) { double size = b.r * 2 / (sprites::BULLET_RING * 2); auto& s = sprites::bullet(b.hue, b.kind, size); if (b.kind == 1) c.sprite(s, b.x, b.y, size, size, 0xffffffffu, std::cos(b.a), std::sin(b.a)); else c.sprite(s, b.x, b.y, size, size, 0xffffffffu); }
    double t1b = app::seconds(); c.flush(); int calls = c.count.calls, verts = c.count.vertices;
    Looks look; look.time = t; look.thresh = 0.3; look.bloom = 1.35; look.ca = 0.0012; look.vignette = 0.6; look.grain = 0.03; look.scan = 0.035; double hx = w / 2.0 + 420 * z, hy = h / 2.0 - 210 * z; look.lenses.push_back({hx, hy, 58 * z, 34 * z});
    if (!shot.empty()) gl::resize(out, w, h, true); const gl::Target* to = shot.empty() ? nullptr : &out; post.finish(look, w, h, to);
    c.begin(w, h); c.crisp = true; double u = h / 720.0; c.font = {Type::HudBold, 26 * u}; c.fillStyle = PAL[Hue::hud]; c.shadowBlur = 10 * u; c.shadowInk = ink(PAL[Hue::hud], 0.8); c.fillText(std::to_string(eb.size()) + " enemy bullets, " + std::to_string(pb.size()) + " shots, 64 cats", 24 * u, 44 * u); c.shadowBlur = 0; c.font = {Type::Hand, 22 * u}; c.fillStyle = ink(PAL[Hue::chalk], 0.8); c.fillText("first picture of the C++ version: |ψ⟩ = α|alive⟩ + β|dead⟩", 24 * u, 74 * u); c.flush();
    if (frames) gl::Finish(); double t3 = app::seconds(); if (done > 5) { world += t1 - t0; cpu += t1b - t1; gpu += t3 - t1b; } done++;
    if (!shot.empty() && done >= std::max(frames, 40)) { Image img(w, h); gl::into(&out); gl::ReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < h / 2; y++) std::swap_ranges(img.row(y), img.row(y) + w, img.row(h - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; savePng(img, shot); go = false; }
    else if (frames && done >= frames) go = false; else app::present();
    if (!go) std::printf("%d x %d, %zu + %zu bullets: world %.2f ms, building the picture %.2f ms, (software) graphics card %.1f ms, %d calls, %d points, atlas %d%%, gl error %u\n", w, h, eb.size(), pb.size(), world / (done - 6) * 1000, cpu / (done - 6) * 1000, gpu / (done - 6) * 1000, calls, verts, atlas::used(), gl::GetError());
  }
  app::stop(); return 0;
}
