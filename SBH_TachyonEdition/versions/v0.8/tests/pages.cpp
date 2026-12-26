// The page engine on its own: opens one page, writes down where every box is, and takes a picture.
//   test-pages --show setup --size 1280x720 --coarse 0 --dump boxes.txt --shot a.png [--do "#tab-tips"]
#include "core/files.h"
#include "core/jobs.h"
#include "core/log.h"
#include "core/text.h"
#include "draw/gpu.h"
#include "draw/post.h"
#include "game/camera.h"
#include "page/page.h"
#include "platform/app.h"
#include <SDL3/SDL_main.h>
#include <cstdio>
#include <map>

int main(int n, char** arg) {
  std::map<string, string> o; for (int i = 1; i + 1 < n; i += 2) o[arg[i] + 2] = arg[i + 1]; int w = 1280, h = 720; if (o.count("size")) sscanf(o["size"].c_str(), "%dx%d", &w, &h); double zoom = o.count("zoom") ? atof(o["zoom"].c_str()) : 1;
  files::init(); logStart(); fonts::load(); app::Options a; a.w = int(w * zoom); a.h = int(h * zoom); a.hidden = true; a.vsync = false; if (!app::start(a)) return 1; atlas::start(); GpuCanvas c; c.start(); screen.set(int(w * zoom), int(h * zoom), zoom); page::view = {double(w), double(h), o["coarse"] == "1"}; page::view.scale = zoom; // the test's own size, whatever the window became
  vector<string> list; for (auto& f : split(files::data("pages/order.txt"), '\n')) if (!f.empty() && f != "boot") list.push_back("pages/" + f + ".html"); double t0 = app::seconds(); page::start(files::data("pages/style.css"), list); double t1 = app::seconds();
  for (auto& k : page::root.kids) k->hide(k->id != "scr-" + o["show"] && k->id != o["show"]); if (o.count("do")) for (auto& s : split(o["do"], ',')) if (auto* q = page::root.find(s)) q->hide(false); page::update(0.016); double t2 = app::seconds();
  if (o.count("dump")) { string out; std::function<void(page::Node&)> go = [&](page::Node& k) { for (auto& ch : k.kids) if (!ch->isText()) { Vec p = page::corner(*ch); bool on = ch->show != page::Show::None && ch->show != page::Show::Inline && ch->show != page::Show::Contents && ch->style; for (page::Node* q = ch.get(); q; q = q->parent) if (!q->style || q->show == page::Show::None) on = false; out += str("%s|%s|%s|%d %.1f %.1f %.1f %.1f\n", ch->tag.c_str(), ch->id.c_str(), join(ch->classes, ".").c_str(), on, on ? p.x : 0, on ? p.y : 0, on ? ch->w : 0, on ? ch->h : 0); go(*ch); } }; go(page::root); files::write(o["dump"], out); }
  if (o.count("shot")) { int W = int(w * zoom), H = int(h * zoom); gl::Target t; gl::resize(t, W, H, true); for (int i = 0; i < 2; i++) { gl::into(&t); gl::ClearColor(12 / 255.f, 10 / 255.f, 24 / 255.f, 1); gl::Clear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT); c.begin(W, H); page::draw(c); c.flush(); } Image img(W, H); gl::ReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, img.px.data()); for (int y = 0; y < H / 2; y++) std::swap_ranges(img.row(y), img.row(y) + W, img.row(H - 1 - y)); for (auto& p : img.px) p |= 0xff000000u; savePng(img, o["shot"]); double t3 = app::seconds(); for (int i = 0; i < 20; i++) { c.begin(W, H); page::draw(c); } std::printf("%s: load %.0f ms, first layout %.1f ms, one picture %.2f ms, %d calls\n", o["show"].c_str(), 1000 * (t1 - t0), 1000 * (t2 - t1), 50 * (app::seconds() - t3), c.count.calls); }
  app::stop(); return 0;
}
