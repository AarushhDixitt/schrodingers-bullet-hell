#include "game/camera.h"
#include "meta/settings.h"

Screen screen; Camera cam;

void Camera::fit() {
  double z = screen.sw >= screen.sh ? least(screen.sw / 1300.0, screen.sh / 820.0) : least(screen.sw / 680.0, screen.sh / 1150.0);
  baseZoom = least(screen.w, screen.h) < 600 ? most(z, 0.66 * screen.rs) : z; // on small screens things never get smaller than two thirds of a point per unit
}
void Camera::apply(Canvas& c) const { c.m = Mat(); c.translate(screen.sw / 2.0 + shakeX, screen.sh / 2.0 + shakeY); if (rot) c.rotate(rot); c.scale(zoom); c.translate(-x, -y); }
Vec Camera::toScene(double wx, double wy) const { double dx = (wx - x) * zoom, dy = (wy - y) * zoom, c = std::cos(rot), s = std::sin(rot); return {screen.sw / 2.0 + shakeX + dx * c - dy * s, screen.sh / 2.0 + shakeY + dx * s + dy * c}; }
Vec Camera::fromPoint(double px, double py) const { double dx = (px * screen.rs - screen.sw / 2.0 - shakeX) / zoom, dy = (py * screen.rs - screen.sh / 2.0 - shakeY) / zoom, c = std::cos(-rot), s = std::sin(-rot); return {x + dx * c - dy * s, y + dx * s + dy * c}; }
Vec Camera::turned(double dx, double dy) const { if (!rot) return {dx, dy}; double c = std::cos(-rot), s = std::sin(-rot); return {dx * c - dy * s, dx * s + dy * c}; }
View Camera::rect(double pad) const {
  double hw = screen.sw / 2.0 / zoom, hh = screen.sh / 2.0 / zoom, c = std::abs(std::cos(rot)), s = std::abs(std::sin(rot)), ex = hw * c + hh * s + pad, ey = hw * s + hh * c + pad;
  return {x - ex, y - ey, x + ex, y + ey};
}
void Camera::shake(double amount) { trauma = least(1, trauma + amount * (settings.shake ? settings.shakeAmt : 0)); }
