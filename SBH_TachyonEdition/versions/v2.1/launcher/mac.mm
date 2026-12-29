// What the launcher asks macOS itself, in Apple's own language, Objective-C++. The rest of the Mac's part is in system.cpp
#include "launcher/system.h"
#include <SDL3/SDL.h>
#import <Cocoa/Cocoa.h>
#include <dlfcn.h>

static bool again = false;
@interface Doorbell : NSObject
- (void)ring:(NSAppleEventDescriptor*)event with:(NSAppleEventDescriptor*)reply;
@end
@implementation Doorbell
- (void)ring:(NSAppleEventDescriptor*)event with:(NSAppleEventDescriptor*)reply { again = true; }
@end

namespace windows {
bool shiftHeld() { return [NSEvent modifierFlags] & NSEventModifierFlagShift; }
void dress(SDL_Window* w) { // round corners, like every window on a Mac, and the shadow that belongs to them
  NSWindow* win = (__bridge NSWindow*)SDL_GetPointerProperty(SDL_GetWindowProperties(w), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr); if (!win) return;
  win.opaque = NO; win.backgroundColor = NSColor.clearColor; win.contentView.wantsLayer = YES; win.contentView.layer.cornerRadius = 10; win.contentView.layer.masksToBounds = YES; win.hasShadow = YES; [win invalidateShadow];
  static Doorbell* bell = [Doorbell new]; [[NSAppleEventManager sharedAppleEventManager] setEventHandler:bell andSelector:@selector(ring:with:) forEventClass:kCoreEventClass andEventID:kAEReopenApplication];
}
void dock(bool on) { [NSApp setActivationPolicy:on ? NSApplicationActivationPolicyRegular : NSApplicationActivationPolicyAccessory]; if (on) [NSApp activateIgnoringOtherApps:YES]; }
string place() { // where the app is. macOS runs a downloaded app that was never moved by hand from a hidden copy, and only this function knows the real place
  NSURL* u = NSBundle.mainBundle.bundleURL; void* lib = dlopen("/System/Library/Frameworks/Security.framework/Security", RTLD_LAZY); auto real = lib ? reinterpret_cast<CFURLRef (*)(CFURLRef, CFErrorRef*)>(dlsym(lib, "SecTranslocateCreateOriginalPathForURL")) : nullptr;
  if (real) if (CFURLRef r = real((__bridge CFURLRef)u, nullptr)) u = CFBridgingRelease(r); return u.fileSystemRepresentation;
}
bool called() { bool r = again; again = false; return r; }
}
